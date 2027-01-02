#include "dns_srv.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <random>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <poll.h>
#include <unistd.h>
#ifdef __3DS__
#include <3ds.h>
#endif
namespace mc {
namespace {
using Bytes=std::vector<uint8_t>;
void word(Bytes& b,uint16_t x){b.push_back(uint8_t(x>>8));b.push_back(uint8_t(x));}
bool word(const Bytes& b,size_t& pos,uint16_t& x){if(pos+2>b.size())return false;x=uint16_t(b[pos])<<8|b[pos+1];pos+=2;return true;}
bool name_char(unsigned char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_';}
std::string lowercase(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=char(c+32);return s;}
bool query_name(const std::string& server,std::string& out){
    Endpoint checked;if(!parse_endpoint(server,checked)||checked.host!=server||server.size()>230)return false;
    in_addr dummy{};if(inet_pton(AF_INET,server.c_str(),&dummy)==1||server=="localhost")return false;
    out="_minecraft._tcp."+lowercase(server);return true;
}
bool write_name(const std::string& s,Bytes& b){
    size_t pos=0;while(pos<s.size()){
        size_t end=s.find('.',pos);if(end==s.npos)end=s.size();
        size_t len=end-pos;if(!len||len>63)return false;b.push_back(uint8_t(len));
        for(size_t i=pos;i<end;++i){if(!name_char(s[i]))return false;b.push_back(uint8_t(s[i]));}
        pos=end+1;
    }b.push_back(0);return true;
}
bool read_name(const Bytes& b,size_t& pos,std::string& out){
    // RFC1035 compression: packet offsets must stay in the message; bounded
    // jump count and total label length prevent loops and amplification.
    out.clear();size_t i=pos;bool jumped=false;unsigned jumps=0,labels=0;
    for(;;){
        if(i>=b.size()||labels++>128)return false;
        uint8_t n=b[i++];if((n&0xc0)==0xc0){
            if(i>=b.size()||++jumps>16)return false;
            const size_t offset=(size_t(n&63)<<8)|b[i++];if(offset>=i-2)return false;
            if(!jumped){pos=i;jumped=true;}i=offset;continue;
        }
        if(n&0xc0)return false;
        if(!n){if(!jumped)pos=i;return true;}
        if(n>63||i+n>b.size()||out.size()+(out.empty()?0:1)+n>253)return false;
        if(!out.empty())out.push_back('.');
        for(size_t j=0;j<n;++j){if(!name_char(b[i+j]))return false;out.push_back(char(b[i+j]));}i+=n;
    }
}
std::vector<in_addr> nameservers(){
    std::vector<in_addr> out;
#ifdef __3DS__
    std::array<SOCU_DNSTableEntry,14> table{};socklen_t n=sizeof(table);
    if(SOCU_GetNetworkOpt(SOL_CONFIG,NETOPT_DNS_TABLE,table.data(),&n)==0&&n<=sizeof(table))
        for(size_t i=0;i<n/sizeof(table[0])&&out.size()<2;++i)
            if(table[i].family==AF_INET&&table[i].ip.s_addr)out.push_back(table[i].ip);
#else
    std::ifstream f("/etc/resolv.conf");std::string line;
    while(out.size()<2&&std::getline(f,line)){
        if(line.rfind("nameserver",0)!=0)continue;
        const auto start=line.find_first_not_of(" 	",10);if(start==line.npos)continue;
        const auto end=line.find_first_of(" 	#",start);const auto raw=line.substr(start,end-start);
        in_addr a{};if(inet_pton(AF_INET,raw.c_str(),&a)==1&&a.s_addr)out.push_back(a);
    }
#endif
    return out;
}
bool entropy(uint32_t& v){
#ifdef __3DS__
    if(R_FAILED(psInit()))return false;
    const auto r=PS_GenerateRandomBytes(&v,sizeof(v));psExit();return R_SUCCEEDED(r);
#else
    std::random_device random;v=random();return true;
#endif
}
}
bool build_srv_query(const std::string& server,uint16_t transaction,std::vector<uint8_t>& out){
    std::string query;if(!query_name(server,query))return false;
    Bytes b;word(b,transaction);word(b,0x0100);word(b,1);word(b,0);word(b,0);word(b,0);
    if(!write_name(query,b))return false;
    word(b,33);word(b,1);out=std::move(b);return true;
}
SrvResult parse_srv_response(const std::vector<uint8_t>& b,const std::string& server,uint16_t transaction,std::vector<SrvRecord>& records){
    records.clear();std::string expected;if(!query_name(server,expected)||b.size()<12||b.size()>4096)return SrvResult::malformed;
    size_t pos=0;uint16_t id,flags,qd,an,ns,ar;
    if(!word(b,pos,id)||!word(b,pos,flags)||!word(b,pos,qd)||!word(b,pos,an)||!word(b,pos,ns)||!word(b,pos,ar)||id!=transaction||
       !(flags&0x8000)||(flags&0x7800)||(flags&0x0200)||qd!=1||an>64||ns>64||ar>64)return SrvResult::malformed;
    std::string query;uint16_t type,cls;
    if(!read_name(b,pos,query)||lowercase(query)!=expected||!word(b,pos,type)||!word(b,pos,cls)||type!=33||cls!=1)return SrvResult::malformed;
    if((flags&15)==3)return SrvResult::absent;
    if(flags&15)return SrvResult::unavailable;
    std::vector<SrvRecord> result;bool refused=false;
    for(unsigned i=0;i<unsigned(an)+ns+ar;++i){
        std::string owner;uint16_t len;
        if(!read_name(b,pos,owner)||!word(b,pos,type)||!word(b,pos,cls)||pos+4>b.size())return SrvResult::malformed;
        pos+=4;if(!word(b,pos,len)||pos+len>b.size())return SrvResult::malformed;
        const size_t end=pos+len;
        if(i<an&&type==33&&cls==1&&lowercase(owner)==expected){
            SrvRecord r;if(!word(b,pos,r.priority)||!word(b,pos,r.weight)||!word(b,pos,r.port)||!read_name(b,pos,r.target)||pos!=end)return SrvResult::malformed;
            if(r.target.empty()){refused=true;continue;}
            Endpoint check;if(!r.port||!parse_endpoint(r.target,check)||check.host!=r.target)return SrvResult::malformed;
            if(result.size()>=16)return SrvResult::malformed;
            result.push_back(std::move(r));
        }
        pos=end;
    }
    if(pos!=b.size())return SrvResult::malformed;
    if(refused)return result.empty()?SrvResult::refused:SrvResult::malformed;
    records=std::move(result);return records.empty()?SrvResult::absent:SrvResult::found;
}
bool choose_srv(const std::vector<SrvRecord>& records,uint32_t random,Endpoint& out){
    if(records.empty()||records.size()>16)return false;
    uint16_t priority=65535;for(const auto& r:records)priority=std::min(priority,r.priority);
    uint32_t total=0,count=0;
    for(const auto& r:records)if(r.priority==priority){if(!r.port||r.target.empty())return false;total+=r.weight;++count;}
    uint32_t choice=random%(total?total:count);
    for(const auto& r:records)if(r.priority==priority){
        const unsigned weight=total?r.weight:1;if(choice<weight){out={r.target,r.port};return true;}choice-=weight;
    }
    return false;
}
SrvResult resolve_minecraft_srv(const Endpoint& requested,Endpoint& transport,int timeout_ms){
    transport=requested;if(requested.explicit_port||requested.port!=25565||timeout_ms<=0||timeout_ms>3000)return SrvResult::absent;
    std::string query;if(!query_name(requested.host,query))return SrvResult::absent;
    uint32_t random;if(!entropy(random))return SrvResult::unavailable;
    Bytes request;if(!build_srv_query(requested.host,uint16_t(random),request))return SrvResult::malformed;
    const auto servers=nameservers();
    auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(timeout_ms);
    for(size_t i=0;i<servers.size();++i){
        int fd=socket(AF_INET,SOCK_DGRAM,0);if(fd<0)continue;
        sockaddr_in remote{};remote.sin_family=AF_INET;remote.sin_addr=servers[i];remote.sin_port=htons(53);
        const int remaining=int(std::chrono::duration_cast<std::chrono::milliseconds>(deadline-std::chrono::steady_clock::now()).count());
        if(remaining<=0){close(fd);break;}
        const int slice=remaining/int(servers.size()-i);
        if(connect(fd,reinterpret_cast<sockaddr*>(&remote),sizeof(remote))==0&&send(fd,request.data(),request.size(),0)==ssize_t(request.size())){
            pollfd ready{fd,POLLIN,0};if(poll(&ready,1,slice)>0&&(ready.revents&POLLIN)){
                Bytes answer(4097);auto n=recv(fd,answer.data(),answer.size(),0);close(fd);fd=-1;
                if(n>0&&n<=4096){
                    answer.resize(size_t(n));std::vector<SrvRecord> records;
                    const auto status=parse_srv_response(answer,requested.host,uint16_t(random),records);
                    if(status==SrvResult::found)return choose_srv(records,random>>16,transport)?status:SrvResult::malformed;
                    if(status==SrvResult::absent||status==SrvResult::refused)return status;
                }
            }
        }
        if(fd>=0)close(fd);
    }
    return SrvResult::unavailable;
}
}
