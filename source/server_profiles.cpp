#include "server_profiles.hpp"
#include <algorithm>
#include <array>
#include <sstream>
#include <cstdio>
#include <cerrno>
#include <fstream>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
namespace mc {
bool valid_server_display_name(const std::string& name){
    return name.empty()||(name.size()<=28&&name.front()!=' '&&name.back()!=' '&&
        std::all_of(name.begin(),name.end(),[](unsigned char c){return c>=32&&c<=126;}));
}
namespace {
std::string encode_display_name(const std::string& name){
    if(name.empty())return "-";
    constexpr char hex[]="0123456789abcdef";std::string result;result.reserve(name.size()*2);
    for(unsigned char c:name){result+=hex[c>>4];result+=hex[c&15];}return result;
}
bool decode_display_name(const std::string& token,std::string& name){
    if(token=="-"){name.clear();return true;}
    if(token.empty()||token.size()>56||token.size()%2)return false;
    auto digit=[](char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;};
    std::string next;next.reserve(token.size()/2);
    for(size_t i=0;i<token.size();i+=2){int a=digit(token[i]),b=digit(token[i+1]);if(a<0||b<0)return false;next+=char(a*16+b);}
    if(!valid_server_display_name(next))return false;
    name=std::move(next);return true;
}

constexpr size_t max_lines=32,max_line=400,max_bytes=16*1024;
bool slug(const std::string& s){
    return !s.empty()&&s.size()<=32&&std::all_of(s.begin(),s.end(),[](char c){
        return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_';
    });
}
bool record(const std::string& line,ServerProfile& out,int version){
    std::array<std::string,6> t{};const size_t fields=size_t(version+3);
    size_t off=0;
    for(size_t i=0;i<fields;++i){
        auto end=line.find(' ',off);
        if(i+1<fields&&end==line.npos)return false;
        if(i+1==fields&&end!=line.npos)return false;
        t[i]=line.substr(off,end==line.npos?end:end-off);
        if(t[i].empty())return false;
        off=end==line.npos?line.size():end+1;
    }
    if(!slug(t[0]))return false;
    ServerEdition edition;
    if(t[1]=="java")edition=ServerEdition::java;
    else if(t[1]=="bedrock")edition=ServerEdition::bedrock;
    else return false;
    ServerPurpose purpose;
    if(t[2]=="fixture")purpose=ServerPurpose::fixture;
    else if(t[2]=="normal")purpose=ServerPurpose::normal;
    else return false;
    Endpoint ep;
    auto endpoint=t[3];
    if(endpoint.find(':')==endpoint.npos&&edition==ServerEdition::bedrock)endpoint+=":19132";
    if(!(purpose==ServerPurpose::fixture?parse_fixture_endpoint(endpoint,ep):parse_endpoint(endpoint,ep)))return false;
    bool assume=false;
    if(version>=2){if(t[4]=="vanilla779"){if(edition!=ServerEdition::java||purpose!=ServerPurpose::normal)return false;assume=true;}
        else if(t[4]!="unknown")return false;}
    std::string name;if(version>=3&&!decode_display_name(t[5],name))return false;
    out={std::move(t[0]),edition,purpose,std::move(ep),assume,std::move(name)};return true;
}
enum class Line { ok,done,error };
Line bounded_line(std::istream& in,std::string& line,size_t& total){
    line.clear();
    for(;;){
        int c=in.get();
        if(c==std::char_traits<char>::eof())return in.eof()&&!in.bad()&&line.empty()?Line::done:Line::error;
        if(++total>max_bytes)return Line::error;
        if(c=='\n')return Line::ok;
        if(c<32||c>126||line.size()>=max_line)return Line::error;
        line.push_back(char(c));
    }
}
}
bool ServerProfiles::load(std::istream& in){
    std::vector<ServerProfile> next;std::string line;size_t total=0;
    if(bounded_line(in,line,total)!=Line::ok||(line!="VLP1"&&line!="VLP2"&&line!="VLP3"))return false;
    const int version=line.back()-'0';
    for(;;){
        if(bounded_line(in,line,total)!=Line::ok)return false;
        if(line=="END"){
            if(bounded_line(in,line,total)!=Line::done)return false;
            entries_.swap(next);return true;
        }
        ServerProfile p;
        if(next.size()>=max_lines||!record(line,p,version)||std::any_of(next.begin(),next.end(),[&](const ServerProfile& e){return e.id==p.id;}))return false;
        next.push_back(std::move(p));
    }
}
bool ServerProfiles::write(std::ostream& out)const {
    out<<"VLP3\n";
    for(const auto& p:entries_)out<<p.id<<' '<<(p.edition==ServerEdition::java?"java":"bedrock")<<' '
      <<(p.purpose==ServerPurpose::fixture?"fixture":"normal")<<' '<<endpoint_text(p.endpoint)<<' '<<(p.assume_vanilla_779?"vanilla779":"unknown")<<' '<<encode_display_name(p.display_name)<<'\n';
    out<<"END\n";return bool(out);
}
const ServerProfile* ServerProfiles::find(const std::string& id)const{
    auto it=std::find_if(entries_.begin(),entries_.end(),[&](const ServerProfile& p){return p.id==id;});
    return it==entries_.end()?nullptr:&*it;
}
bool ServerProfiles::erase(const std::string& id){
    auto it=std::find_if(entries_.begin(),entries_.end(),[&](const ServerProfile& p){return p.id==id;});
    if(it==entries_.end())return false;
    entries_.erase(it);return true;
}
bool ServerProfiles::upsert(const ServerProfile& profile){
    if(!valid_server_display_name(profile.display_name))return false;
    if((profile.edition!=ServerEdition::java&&profile.edition!=ServerEdition::bedrock)||
       (profile.purpose!=ServerPurpose::fixture&&profile.purpose!=ServerPurpose::normal))return false;
    const auto line=profile.id+" "+(profile.edition==ServerEdition::java?"java":"bedrock")+" "+(profile.purpose==ServerPurpose::fixture?"fixture":"normal")+" "+endpoint_text(profile.endpoint)+" "+(profile.assume_vanilla_779?"vanilla779":"unknown")+" "+encode_display_name(profile.display_name);
    ServerProfile checked;if(!record(line,checked,3))return false;
    auto it=std::find_if(entries_.begin(),entries_.end(),[&](const ServerProfile& p){return p.id==checked.id;});
    if(it!=entries_.end())*it=std::move(checked);
    else{if(entries_.size()>=max_lines)return false;entries_.push_back(std::move(checked));}
    return true;
}
namespace {
enum class FileState{missing,valid,invalid};
bool path_ok(const std::string& path){return !path.empty()&&path.size()<=236&&path.find('\0')==path.npos;}
FileState state(const std::string& path){
    struct stat s{};
#ifdef __3DS__
    const int rc=stat(path.c_str(),&s);
#else
    const int rc=lstat(path.c_str(),&s);
#endif
    if(rc!=0)return errno==ENOENT?FileState::missing:FileState::invalid;
    return S_ISREG(s.st_mode)?FileState::valid:FileState::invalid;
}
std::string bytes_for(const ServerProfiles& p){std::ostringstream o;return p.write(o)?o.str():std::string{};}
struct Journal{FileState state=FileState::invalid;uint64_t gen=0;ServerProfiles profiles;};
Journal read_journal(const std::string& path){
    Journal j;j.state=state(path);if(j.state!=FileState::valid)return j;
    j.state=FileState::invalid;std::ifstream in(path,std::ios::binary);size_t total=0;std::string header;
    if(bounded_line(in,header,total)!=Line::ok||header.rfind("VLPJ1 ",0)!=0||header.size()<7||header.size()>26)return j;
    uint64_t gen=0;for(size_t i=6;i<header.size();++i){char c=header[i];if(c<'0'||c>'9'||gen>(UINT64_MAX-unsigned(c-'0'))/10)return j;gen=gen*10+unsigned(c-'0');}
    if(!gen||!j.profiles.load(in))return j;
    j.gen=gen;j.state=FileState::valid;return j;
}
int latest(const Journal (&j)[2]){
    if(j[0].state!=FileState::valid)return j[1].state==FileState::valid?1:-1;
    return j[1].state==FileState::valid&&j[1].gen>j[0].gen?1:0;
}
}
bool ServerProfiles::load_local(const std::string& path,bool& missing){
    missing=false;if(!path_ok(path))return false;
    Journal j[2]={read_journal(path+".a"),read_journal(path+".b")};const int current=latest(j);
    if(current>=0){*this=std::move(j[current].profiles);return true;}
    const auto f=state(path);
    if(f==FileState::missing){missing=j[0].state==FileState::missing&&j[1].state==FileState::missing;return false;}
    if(f!=FileState::valid)return false;
    std::ifstream in(path,std::ios::binary);return load(in);
}
bool ServerProfiles::save_local(const std::string& path)const{
    if(!path_ok(path))return false;
    const auto bytes=bytes_for(*this);if(bytes.empty()||bytes.size()>max_bytes)return false;
    const std::string names[]={path+".a",path+".b"};
    Journal j[2]={read_journal(names[0]),read_journal(names[1])};const int current=latest(j);
    if(current>=0&&bytes_for(j[current].profiles)==bytes)return true;
    if(current<0){const auto f=state(path);ServerProfiles legacy;
        if(f==FileState::invalid)return false;
        if(f==FileState::valid){std::ifstream in(path,std::ios::binary);if(!legacy.load(in))return false;if(bytes_for(legacy)==bytes)return true;}
    }
    const int next=current<0?(j[0].state==FileState::missing?0:1):1-current;
    if(j[next].state==FileState::invalid)return false;
    uint64_t gen=current<0?1:j[current].gen+1;if(!gen)return false;
    const std::string record="VLPJ1 "+std::to_string(gen)+"\n"+bytes;
    int flags=O_WRONLY|(j[next].state==FileState::missing?(O_CREAT|O_EXCL):O_TRUNC);
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
    const int fd=open(names[next].c_str(),flags,0600);if(fd<0)return false;auto* f=fdopen(fd,"wb");if(!f){close(fd);return false;}
    bool ok=std::fwrite(record.data(),1,record.size(),f)==record.size()&&std::fflush(f)==0;
    if(std::fclose(f)!=0)ok=false;
    const auto rb=read_journal(names[next]);return ok&&rb.state==FileState::valid&&rb.gen==gen&&bytes_for(rb.profiles)==bytes;
}
}
