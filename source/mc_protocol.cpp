#include "chat_utf8.hpp"
#include "mc_protocol.hpp"
#include "version_mapping.hpp"
#include <new>
#include <algorithm>
#include <cmath>
#include <set>
#include <cstring>
#include <cstdio>
#include <zlib.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <poll.h>
#include <chrono>
#include <sys/socket.h>
#include <unistd.h>
namespace mc {
namespace {
constexpr size_t buffer_limit=2*max_frame+16;
struct R {
    const uint8_t *d; size_t n,p=0;
    explicit R(const Bytes& b):d(b.data()),n(b.size()){}
    R(const uint8_t*a,size_t len):d(a),n(len){}
    size_t left()const{return n-p;}
    bool skip(size_t k){if(k>left())return false;p+=k;return true;}
    bool byte(uint8_t&v){if(!left())return false;v=d[p++];return true;}
    bool be(unsigned k,uint64_t&v){
        if(k>8||k>left())return false;
        v=0;for(unsigned i=0;i<k;i++)v=(v<<8)|d[p++];return true;
    }
    bool var(uint32_t& v){
        uint32_t x=0;for(unsigned i=0;i<5;i++){uint8_t b;if(!byte(b)||(i==4&&(b&0xf0)))return false;x|=uint32_t(b&127)<<(7*i);if(!(b&128)){v=x;return true;}}return false;
    }
    bool count(uint32_t& v,uint32_t cap){return var(v)&&v<=cap;}
    bool str(std::string& s,uint32_t limit=32767){uint32_t k;if(!count(k,limit)||k>left())return false;s.assign(reinterpret_cast<const char*>(d+p),k);p+=k;return true;}
    bool nbtstr(std::string& s){uint64_t k;if(!be(2,k)||k>left())return false;s.assign(reinterpret_cast<const char*>(d+p),size_t(k));p+=size_t(k);return true;}
    bool boolean(bool& val){uint8_t x;if(!byte(x)||x>1)return false;val=x!=0;return true;}
    template<class T> bool floating(T& v){
        static_assert(sizeof(T)==4||sizeof(T)==8,"floating wire width");
        uint64_t u;if(!be(sizeof(T),u))return false;
        if constexpr(sizeof(T)==4){uint32_t x=uint32_t(u);std::memcpy(&v,&x,4);}else std::memcpy(&v,&u,8);
        return std::isfinite(v);
    }
    bool done()const{return p==n;}
};
void be(Bytes& b,uint64_t v,unsigned k){for(unsigned i=k;i>0;--i)b.push_back(uint8_t(v>>(8*(i-1))));}
template<class T> void fp(Bytes& b,T v){static_assert(sizeof(T)==4||sizeof(T)==8,"float");if constexpr(sizeof(T)==4){uint32_t w=0;std::memcpy(&w,&v,4);be(b,w,4);}else{uint64_t w=0;std::memcpy(&w,&v,8);be(b,w,8);}}
bool nbt_payload(R& r,uint8_t t,unsigned depth,size_t& budget,int32_t* min_y=nullptr,int32_t* height=nullptr) {
    if(depth>32||!budget--)return false;
    if(t>=1&&t<=6){const unsigned sizes[]={0,1,2,4,8,4,8};return r.skip(sizes[t]);}
    uint64_t k=0;
    if(t==7||t==11||t==12){if(!r.be(4,k)||k>0x7fffffffu)return false;size_t width=t==7?1:t==11?4:8;return k<=r.left()/width&&r.skip(size_t(k)*width);}
    if(t==8){return r.be(2,k)&&r.skip(size_t(k));}
    if(t==9){uint8_t sub;if(!r.byte(sub)||!r.be(4,k)||k>budget||sub>12||(!sub&&k))return false;
        for(uint64_t i=0;i<k;i++)if(!nbt_payload(r,sub,depth+1,budget))return false;
        return true;
    }
    if(t==10){while(true){uint8_t sub;if(!r.byte(sub)||sub>12)return false;if(!sub)return true;std::string name;if(!r.nbtstr(name))return false;
        if(depth==0&&sub==3&&(name=="min_y"||name=="height")&&min_y&&height){
            uint64_t v;if(!r.be(4,v))return false;int32_t q;uint32_t w=uint32_t(v);std::memcpy(&q,&w,4);if(name=="min_y")*min_y=q;else *height=q;if(!budget--)return false;
        }else if(!nbt_payload(r,sub,depth+1,budget))return false;
    }}
    return false;
}
bool nbt(R&r,int32_t*min_y=nullptr,int32_t*height=nullptr){uint8_t tag;if(!r.byte(tag)||tag>12)return false;if(tag==0)return true;size_t budget=131072;return nbt_payload(r,tag,0,budget,min_y,height);}
void qualify(std::string& id){
    if(!id.empty()&&id.find(':')==std::string::npos)id.insert(0,"minecraft:");
}
bool identifier(const std::string& s){
    auto sep=s.find(':');if(sep==std::string::npos||sep==0||sep+1>=s.size())return false;
    for(size_t i=0;i<s.size();++i){char c=s[i];if(i==sep)continue;
        if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||(i>sep&&c=='/')))return false;
    }return true;
}
bool valid_name(const std::string&s){if(s.empty()||s.size()>16)return false;for(unsigned char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'))return false;return true;}
bool local_host(const std::string&s){return s=="127.0.0.1"||s=="localhost";}
bool private_numeric_host(const std::string& s){
    in_addr a{};
    if(s.empty()||s.size()>15||inet_pton(AF_INET,s.c_str(),&a)!=1)return false;
    const uint32_t v=ntohl(a.s_addr);
    return (v>>24)==127||(v>>24)==10||(v>>20)==0xac1||(v>>16)==0xc0a8;
}
constexpr const char fixture_status[]="{\"version\":{\"name\":\"Synthetic 26.4.1 fixture\",\"protocol\":779},\"players\":{\"max\":1,\"online\":0},\"description\":{\"text\":\"Loopback test only\"}}";
bool palette(R&r,unsigned minbits,unsigned maxind,size_t count,std::vector<uint32_t>* out,bool explicit_words=false){
    uint8_t bits;if(!r.byte(bits)||bits>31)return false;
    if(out)out->resize(count);
    if(!bits){
        uint32_t id;if(!r.count(id,0x7fffffff))return false;
        uint32_t words;if(explicit_words&&(!r.count(words,0)||words))return false;
        if(out)std::fill(out->begin(),out->end(),id);
        return true;
    }
    std::vector<uint32_t> lookup;
    if(bits<=maxind){bits=uint8_t(std::max<unsigned>(bits,minbits));uint32_t size;
        if(!r.count(size,1u<<bits)||!size)return false;
        lookup.resize(size);for(auto& x:lookup)if(!r.count(x,0x7fffffff))return false;
    }
    const size_t perword=64/bits, words=(count+perword-1)/perword;
    uint32_t encoded_words;if(explicit_words&&(!r.count(encoded_words,4096)||encoded_words!=words))return false;
    if(words>r.left()/8)return false;
    // A discarded direct palette has no table indexes to validate. For
    // indirect palettes still inspect every actual value for bounds.
    if(!out&&lookup.empty())return r.skip(words*8);
    const uint64_t mask=(uint64_t(1)<<bits)-1;
    size_t pos=0;for(size_t i=0;i<words;i++){uint64_t w;if(!r.be(8,w))return false;
        for(size_t j=0;j<perword&&pos<count;j++,pos++){
            uint32_t v=uint32_t((w>>(j*bits))&mask);
            if(!lookup.empty()){if(v>=lookup.size())return false;v=lookup[v];}
            if(out)(*out)[pos]=v;
        }
    }
    return true;
}
bool decode_body(const uint8_t* d,size_t n,int threshold,uint32_t&id,Bytes&payload){
    R r(d,n); Bytes inflated;
    if(threshold>=0){
        uint32_t size;if(!r.count(size,max_frame))return false;
        if(size){
            if(size<uint32_t(threshold)||!r.left())return false;
            inflated.resize(size);
            z_stream z{};z.next_in=const_cast<Bytef*>(r.d+r.p);z.avail_in=uInt(r.left());z.next_out=inflated.data();z.avail_out=uInt(size);
            if(inflateInit(&z)!=Z_OK)return false;
            int rc=inflate(&z,Z_FINISH);bool exact=rc==Z_STREAM_END&&z.total_out==size&&z.avail_in==0;inflateEnd(&z);
            if(!exact)return false;
            r=R(inflated);
        }else if(r.left()>=size_t(threshold))return false;
    }
    if(!r.count(id,0x7fffffff))return false;
    payload.assign(r.d+r.p,r.d+r.n);return true;
}
}
void Protocol::retire_cookies(){
    for(auto& row:session_cookies_){volatile uint8_t* data=row.second.data();for(size_t i=0;i<row.second.size();++i)data[i]=0;}
    session_cookies_.clear();session_cookie_bytes_=0;
}
bool Protocol::cookie_request(const Bytes& bytes,uint32_t response_id){
    R r(bytes);std::string key;
    if(!r.str(key,512)||!r.done())return fail("invalid cookie request");
    std::string canonical=key;qualify(canonical);if(!identifier(canonical))return fail("invalid cookie key");
    auto it=session_cookies_.find(canonical);Bytes response;
    if(!put_string(response,key,512))return fail("invalid cookie response key");
    response.push_back(it!=session_cookies_.end()?1:0);
    if(it!=session_cookies_.end()){put_var(response,uint32_t(it->second.size()));response.insert(response.end(),it->second.begin(),it->second.end());}
    const bool queued=queue(response_id,response);
    volatile uint8_t* data=response.data();for(size_t i=0;i<response.size();++i)data[i]=0;
    return queued;
}
bool Protocol::offer_conduct(const Bytes& bytes){
    R r(bytes);std::string text;
    if(phase_!=State::config||!r.str(text,98301)||text.empty()||!r.done())return fail("invalid code of conduct");
    size_t pos=0,units=0;
    while(pos<text.size()){
        uint32_t cp=0;if(!chat_utf8_next(text,pos,cp))return fail("invalid conduct text encoding");
        if((cp<32&&cp!=9&&cp!=10&&cp!=13)||cp==127||(cp>=0x80&&cp<0xa0)||cp==0x61c||cp==0x200e||cp==0x200f||
           (cp>=0x202a&&cp<=0x202e)||(cp>=0x2066&&cp<=0x2069)||cp==0xfeff||
           (cp>=0xfdd0&&cp<=0xfdef)||(cp&0xffff)>=0xfffe)return fail("unsupported conduct text controls");
        units+=cp>0xffff?2:1;if(units>32767)return fail("conduct text limit");
    }
    if(conduct_.revision&&conduct_.text==text)return true;
    if(conduct_revision_==UINT64_MAX)return fail("conduct revision exhausted");
    conduct_={++conduct_revision_,std::move(text)};return true;
}
bool Protocol::accept_conduct(uint64_t revision){
    if(phase_!=State::config||!revision||revision!=conduct_.revision)return false;
    if(!queue(9,{}))return false;
    conduct_={};return finish_pack_configuration();
}
bool Protocol::transfer_offer(const Bytes& bytes){
    R r(bytes);std::string host;uint32_t port;
    if(!r.str(host,253)||host.empty()||!r.count(port,65535)||!port||!r.done())return fail("invalid server transfer destination");
    // Match native DNS/IPv4 endpoint capability: no URL, embedded port,
    // username, whitespace, slash or unsupported IPv6.
    size_t label=0;bool hyphen=false;
    for(unsigned char c:host){
        if(c=='.'){if(!label||hyphen)return fail("invalid server transfer destination");label=0;hyphen=false;continue;}
        const bool valid=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-';
        if(!valid||(!label&&c=='-')||++label>63)return fail("invalid server transfer destination");
        hyphen=c=='-';
    }
    if(!label||hyphen||!on_transfer||!on_transfer(host,static_cast<uint16_t>(port)))return fail("server transfer requires explicit approval");
    return true;
}
bool Protocol::store_cookie(const Bytes& bytes){
    constexpr size_t max_cookies=32,max_cookie_bytes=64*1024;
    R r(bytes);std::string key;uint32_t size;
    if(!r.str(key,512)||!r.count(size,5120)||size!=r.left())return fail("invalid session cookie");
    qualify(key);if(!identifier(key))return fail("invalid cookie key");
    auto previous=session_cookies_.find(key);const size_t old=previous==session_cookies_.end()?0:previous->second.size();
    if((previous==session_cookies_.end()&&session_cookies_.size()>=max_cookies)||session_cookie_bytes_-old+size>max_cookie_bytes)return fail("session cookie limit");
    Bytes copy(r.d+r.p,r.d+r.p+size);
    if(previous!=session_cookies_.end()){volatile uint8_t* data=previous->second.data();for(size_t i=0;i<old;++i)data[i]=0;}
    session_cookies_.insert_or_assign(std::move(key),std::move(copy));session_cookie_bytes_=session_cookie_bytes_-old+size;return true;
}
bool Protocol::fail(const char*msg){phase_=State::failed;error_=msg;tx_.clear();online_.reset();retire_cookies();conduct_={};
#ifdef VOXELLINK_TRANSPORT_CRYPTO
    crypto_=Crypto779{};encrypted_=false;
#endif
    return false;}
void Protocol::close(){registry_mapping_={};require_native_remap_=false;deferred_tags_.clear();deferred_tag_bytes_=0;std::vector<PackState> retired;pack_stack_.pop(nullptr,retired);pack_review_=false;config_finish_pending_=false;phase_=State::closed;rx_.clear();tx_.clear();online_.reset();retire_cookies();conduct_={};registry_tags_.clear();enabled_features_.clear();
#ifdef VOXELLINK_TRANSPORT_CRYPTO
    crypto_=Crypto779{};encrypted_=false;
#endif
}
bool Protocol::queue(uint32_t id,const Bytes& payload){
    if((wire_protocol_==767||wire_protocol_==777||wire_protocol_==774)&&(phase_==State::config||phase_==State::play)){
        uint32_t wire_id;if(!wire_packet_id(wire_protocol_,phase_==State::config?PacketDomain::configuration:PacketDomain::play,PacketDirection::serverbound,id,wire_id))return fail("unsupported version packet");
        id=wire_id;
    }
    if(id>0x7fffffff||payload.size()>max_frame-5)return fail("send size");
    Bytes body;put_var(body,id);body.insert(body.end(),payload.begin(),payload.end());
    Bytes wire;
    if(threshold_>=0){
        if(body.size()>=size_t(threshold_)){
            put_var(wire,uint32_t(body.size()));
            uLongf cap=compressBound(uLong(body.size()));
            size_t prefix=wire.size();wire.resize(prefix+cap);
            if(compress2(wire.data()+prefix,&cap,body.data(),uLong(body.size()),Z_DEFAULT_COMPRESSION)!=Z_OK)return fail("compression");
            wire.resize(prefix+cap);
        }else{wire.push_back(0);wire.insert(wire.end(),body.begin(),body.end());}
    }else wire=std::move(body);
    if(wire.empty()||wire.size()>max_frame||tx_.size()+wire.size()+5>buffer_limit)return fail("send limit");
    Bytes encoded;put_var(encoded,uint32_t(wire.size()));encoded.insert(encoded.end(),wire.begin(),wire.end());
#ifdef VOXELLINK_TRANSPORT_CRYPTO
    if(encrypted_&&!crypto_.encrypt(encoded))return fail("transport encrypt");
#endif
    tx_.insert(tx_.end(),encoded.begin(),encoded.end());return true;
}
bool Protocol::begin_status(const std::string& host,uint16_t port,bool ping){
    if(phase_!=State::idle||!port)return false;
    auto b=status_handshake(protocol_version,host,port);
    if(b.empty())return fail("invalid host");
    tx_=std::move(b);endpoint_host_=host;endpoint_port_=port;phase_=State::status;status_ping_=ping;status_started_=std::chrono::steady_clock::now();return true;
}
bool Protocol::begin_local_login(const std::string& host,uint16_t port,const std::string& name,const std::array<uint8_t,16>&uuid){
    if(phase_!=State::idle||!local_host(host)||!port||!valid_name(name))return fail("local fixture login only; approved online auth required");
    return begin_fixture_wire(host,port,name,uuid);
}
// Bounded status JSON scanner. The version object must be unique at the
// root and both values exact. Unknown fields are scanned structurally,
// never searched as text (a description cannot fake the version).
bool parse_server_status(std::string_view input,ServerStatus& result){
    if(input.size()>262144)return false;
    ServerStatus candidate;
    struct Scan{
        std::string_view s;size_t p=0,nodes=0;ServerStatus& out;
        void space(){while(p<s.size()&&(s[p]==' '||s[p]=='\t'||s[p]=='\r'||s[p]=='\n'))++p;}
        bool take(char c){space();if(p==s.size()||s[p]!=c)return false;++p;return true;}
        bool str(std::string* out=nullptr,size_t cap=128){
            if(!take('"'))return false;
            if(out)out->clear();
            while(p<s.size()){
                unsigned char c=s[p++];if(c=='"')return true;if(c<32)return false;
                if(c=='\\'){
                    if(p==s.size())return false;
                    char e=s[p++];if(e=='u'){for(int i=0;i<4;i++){if(p==s.size())return false;char h=s[p++];if(!((h>='0'&&h<='9')||(h>='a'&&h<='f')||(h>='A'&&h<='F')))return false;}if(out)return false;}
                    else if(std::string_view("\"\\/bfnrt").find(e)==std::string_view::npos)return false;
                    else if(out)return false; // exact version keys/value, fail closed on escaped aliases
                }else if(out){if(out->size()>=cap)return false;out->push_back(char(c));}
            }return false;
        }
        bool number(std::string* out=nullptr){
            space();size_t begin=p;if(p<s.size()&&s[p]=='-')++p;
            if(p==s.size()||s[p]<'0'||s[p]>'9')return false;
            if(s[p++]!='0')while(p<s.size()&&s[p]>='0'&&s[p]<='9')++p;
            if(p<s.size()&&s[p]=='.'){++p;size_t d=p;while(p<s.size()&&s[p]>='0'&&s[p]<='9')++p;if(p==d)return false;}
            if(p<s.size()&&(s[p]=='e'||s[p]=='E')){++p;if(p<s.size()&&(s[p]=='+'||s[p]=='-'))++p;size_t d=p;while(p<s.size()&&s[p]>='0'&&s[p]<='9')++p;if(p==d)return false;}
            if(out){if(p-begin>32)return false;out->assign(s.substr(begin,p-begin));}return true;
        }
        bool value(unsigned depth){
            if(depth>32||++nodes>16384)return false;
            space();if(p==s.size())return false;
            if(s[p]=='"')return str();
            if(s[p]=='{'||s[p]=='['){char open=s[p++],end=open=='{'?'}':']';if(take(end))return true;
                do{if(open=='{'&&(!str()||!take(':')))return false;if(!value(depth+1))return false;if(take(end))return true;}while(take(','));return false;}
            for(const char* x:{"true","false","null"}){std::string_view lit(x);if(s.compare(p,lit.size(),lit)==0){p+=lit.size();return true;}}
            return number();
        }
        bool integer(int32_t& v){
            std::string raw;if(!number(&raw)||raw.find_first_of(".eE")!=std::string::npos||raw.size()>11)return false;
            bool neg=raw[0]=='-';int64_t n=0;
            for(size_t i=neg?1:0;i<raw.size();++i){n=n*10+(raw[i]-'0');if(n>2147483648ll)return false;}
            n=neg?-n:n;if(n<INT32_MIN||n>INT32_MAX)return false;v=int32_t(n);return true;
        }
        bool players(){
            if(!take('{'))return false;
            if(take('}'))return true;
            bool seen_on=false,seen_max=false;
            do{std::string key;if(!str(&key)||!take(':'))return false;
                if(key=="online"){if(seen_on||!integer(out.online)||out.online<0)return false;seen_on=true;}
                else if(key=="max"){if(seen_max||!integer(out.max_players)||out.max_players<0)return false;seen_max=true;}
                else if(!value(1))return false;
                if(take('}'))return true;
            }while(take(','));return false;
        }
        bool display_string(std::string& display){
            if(!take('"'))return false;
            while(p<s.size()){
                unsigned char c=s[p++];if(c=='"')return true;if(c<32)return false;
                if(c=='\\'){
                    if(p==s.size())return false;
                    auto esc=s[p++];
                    if(esc=='u'){
                        unsigned code=0;
                        for(int i=0;i<4;i++){if(p==s.size())return false;char h=s[p++];int d=h>='0'&&h<='9'?h-'0':h>='a'&&h<='f'?h-'a'+10:h>='A'&&h<='F'?h-'A'+10:-1;if(d<0)return false;code=code*16+unsigned(d);}
                        c=code>=32&&code<127?static_cast<unsigned char>(code):'?';
                    }else if(esc=='"'||esc=='\\'||esc=='/')c=static_cast<unsigned char>(esc);
                    else if(std::string_view("bfnrt").find(esc)!=std::string_view::npos)c=' ';
                    else return false;
                }
                if(display.size()<512)display.push_back(char(c));
            }return false;
        }
        bool component(std::string& display,unsigned depth){
            if(depth>16||++nodes>16384)return false;
            space();if(p==s.size())return false;
            if(s[p]=='"')return display_string(display);
            if(s[p]=='['){++p;if(take(']'))return true;do{if(!component(display,depth+1))return false;if(take(']'))return true;}while(take(','));return false;}
            if(s[p]!='{')return value(depth+1);
            ++p;if(take('}'))return true;
            std::string text,translation,extra,args;bool seen_text=false,seen_translation=false;
            do{std::string key;if(!str(&key)||!take(':'))return false;
                if(key=="text"){if(seen_text||!display_string(text))return false;seen_text=true;}
                else if(key=="translate"){if(seen_translation||!display_string(translation))return false;seen_translation=true;}
                else if(key=="extra"||key=="with"){if(!component(key=="extra"?extra:args,depth+1))return false;}
                else if(!value(depth+1))return false;
                if(take('}')){
                    const auto merged=(seen_text?text:translation)+args+extra;
                    if(display.size()<512)display.append(merged,0,std::min<size_t>(merged.size(),512-display.size()));
                    return true;
                }
            }while(take(','));return false;
        }
        bool description(){return component(out.description,1);}
        bool favicon(){
            size_t start=p;std::string value;
            if(!str(&value,90000)){p=start;return this->value(1);}
            constexpr std::string_view prefix="data:image/png;base64,";
            if(value.compare(0,prefix.size(),prefix)!=0)return true;
            const auto code=std::string_view(value).substr(prefix.size());
            if(code.empty()||code.size()%4||code.size()>87384)return true;
            auto digit=[](char c){if(c>='A'&&c<='Z')return int(c-'A');if(c>='a'&&c<='z')return int(c-'a'+26);if(c>='0'&&c<='9')return int(c-'0'+52);if(c=='+')return 62;if(c=='/')return 63;return -1;};
            Bytes png;png.reserve(code.size()/4*3);
            for(size_t j=0;j<code.size();j+=4){
                int a=digit(code[j]),b=digit(code[j+1]),c=digit(code[j+2]),d=digit(code[j+3]);
                if(a<0||b<0)return true;
                png.push_back(uint8_t((a<<2)|(b>>4)));
                if(c<0){if(j+4!=code.size()||code[j+2]!='='||code[j+3]!='='||(b&15))return true;break;}
                png.push_back(uint8_t((b<<4)|(c>>2)));
                if(d<0){if(j+4!=code.size()||code[j+3]!='='||(c&3))return true;break;}
                png.push_back(uint8_t((c<<6)|d));
            }
            constexpr uint8_t header[]={137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,64,0,0,0,64};
            if(png.size()>=33&&png.size()<=65536&&std::equal(std::begin(header),std::end(header),png.begin()))
                out.favicon_png=std::move(png);
            return true;
        }
        bool version(){
            if(!take('{')||take('}'))return false;
            bool name=false,protocol=false;
            do{std::string key,raw;if(!str(&key)||!take(':'))return false;
                if(key=="name"){
                    // Proxies advertise a range here. Only the numeric protocol selects the codec.
                    if(name)return false;
                    {size_t at=p;if(!str(&out.version_name)){p=at;out.version_name.clear();if(!str())return false;}}
                    name=true;
                }
                else if(key=="protocol"){if(protocol||!integer(out.protocol))return false;protocol=true;}
                else if(!value(1))return false;
                if(take('}'))return name&&protocol;
            }while(take(','));return false;
        }
    } scan{input,0,0,candidate};
    if(!scan.take('{')||scan.take('}'))return false;
    bool seen=false,players=false,description=false,favicon=false;
    do{
        std::string key;
        if(!scan.str(&key)||!scan.take(':'))return false;
        if(key=="version"){if(seen||!scan.version())return false;seen=true;}
        else if(key=="players"){if(players||!scan.players())return false;players=true;}
        else if(key=="description"){if(description||!scan.description())return false;description=true;}
        else if(key=="favicon"){if(favicon||!scan.favicon())return false;favicon=true;}
        else if(!scan.value(1))return false;
        if(scan.take('}')){scan.space();if(!seen||scan.p!=input.size())return false;result=std::move(candidate);return true;}
    }while(scan.take(','));
    return false;
}
namespace {
void append_reason(std::string& out,const std::string& text){
    for(unsigned char c:text){if(out.size()>=256)break;out.push_back(c>=32&&c<=126?char(c):' ');}
}
bool nbt_reason(R& r,uint8_t type,unsigned depth,size_t& budget,std::string& out){
    if(depth>16||!budget--)return false;
    if(type==8){std::string value;if(!r.nbtstr(value))return false;append_reason(out,value);return true;}
    if(type==9){uint8_t item;uint64_t count;if(!r.byte(item)||!r.be(4,count)||item>12||count>budget||(!item&&count))return false;
        for(uint64_t i=0;i<count;++i)if(!nbt_reason(r,item,depth+1,budget,out))return false;
        return true;
    }
    if(type==10){for(;;){uint8_t t;std::string name;if(!r.byte(t)||t>12)return false;if(!t)return true;
        if(!r.nbtstr(name))return false;
        if(name=="text"||name=="translate"||name=="extra"||name=="with"){
            if(!nbt_reason(r,t,depth+1,budget,out))return false;
        }else if(!nbt_payload(r,t,depth+1,budget))return false;
    }}
    return nbt_payload(r,type,depth+1,budget);
}
std::string disconnect_reason(const Bytes& data,bool login){
    if(data.empty()||data.size()>32768)return {};
    R r(data);std::string text;
    if(login){
        std::string json;if(!r.str(json,32768)||!r.done())return {};
        ServerStatus info;
        if(parse_server_status("{\"version\":{\"protocol\":779,\"name\":\"disconnect\"},\"description\":"+json+"}",info))append_reason(text,info.description);
    }else{
        uint8_t tag;size_t budget=2048;
        if(!r.byte(tag)||tag==0||tag>12||!nbt_reason(r,tag,0,budget,text)||!r.done())return {};
    }
    return text;
}
}
bool Protocol::status_protocol_matches()const{
    ServerStatus info;
    return phase_==State::status_done&&server_status(info)&&version_capability(uint32_t(info.protocol)).playable();
}
bool Protocol::finish_status_timeout(){
    if(phase_!=State::status)return false;
    const auto now=std::chrono::steady_clock::now();
    if(status_wait_pong_&&now-status_ping_started_>=std::chrono::seconds(3)){phase_=State::status_done;return true;}
    if(!status_wait_pong_&&now-status_started_>=std::chrono::seconds(10))return fail("status response timeout");
    return true;
}
bool Protocol::verified_fixture() const {
    return phase_==State::status_done&&endpoint_port_&&private_numeric_host(endpoint_host_)&&status_==fixture_status;
}
bool Protocol::begin_fixture_login(const Protocol& status){
    if(phase_!=State::idle||!status.verified_fixture())return fail("explicit verified synthetic fixture required");
    std::array<uint8_t,16> id{};id[15]=1;
    return begin_fixture_wire(status.endpoint_host_,status.endpoint_port_,"VoxelFixture",id);
}
bool Protocol::begin_fixture_wire(const std::string& host,uint16_t port,const std::string& name,const std::array<uint8_t,16>& uuid){
    fixture_session_=true;return begin_login_wire(host,port,name,uuid);
}
bool Protocol::begin_login_wire(const std::string& host,uint16_t port,const std::string& name,const std::array<uint8_t,16>& uuid){
    endpoint_host_=host;endpoint_port_=port;fixture_username_=name;fixture_uuid_=uuid;
    Bytes b;put_var(b,wire_protocol_);if(!put_string(b,host,255))return false;be(b,port,2);put_var(b,2);
    phase_=State::login;if(!queue(0,b))return false;b.clear();put_string(b,name,16);b.insert(b.end(),uuid.begin(),uuid.end());return queue(0,b);
}
bool Protocol::begin_online_login(const std::string& host,uint16_t port,OnlineJoin779& provider,bool local,uint32_t protocol){
#ifndef VOXELLINK_TRANSPORT_CRYPTO
    (void)host;(void)port;(void)provider;(void)local;(void)protocol;return fail("online encryption unavailable in this build");
#else
    if(phase_!=State::idle||!local||!port||host.empty()||host.size()>255||
       std::any_of(host.begin(),host.end(),[](unsigned char c){return c<33||c>126;}))return fail("explicit valid online endpoint required");
    const auto adapter=version_capability(protocol);
    bool playable=adapter.playable()&&adapter.wire_abi==779;
#if defined(VOXELLINK_ADAPTER_QA) && !defined(__3DS__)
    // Host-only neutral loopback transport qualification; not public
    // admission or a playable adapter until all gameplay layouts are ported.
    playable|=(protocol==767||protocol==777||protocol==774)&&adapter.adapter_state==AdapterState::partial&&host=="127.0.0.1";
#endif
    if(!playable)return fail("unsupported native Java protocol adapter");
    wire_protocol_=adapter.protocol;
    auto attempt=std::unique_ptr<OnlineAttempt>(new(std::nothrow) OnlineAttempt);
    if(!attempt)return fail("online session allocation failed");
    attempt->provider=&provider;
    if(!provider.online_profile(attempt->profile,attempt->epoch)||!attempt->epoch)return fail("approved gameplay sign-in required");
    const auto& profile=attempt->profile;
    if(profile.uuid.back()||profile.name.back())return fail("invalid approved profile");
    const std::string name(profile.name.data());
    if(!valid_name(name))return fail("invalid approved profile");
    auto nibble=[](char c){if(c>='0'&&c<='9')return int(c-'0');if(c>='a'&&c<='f')return int(c-'a'+10);if(c>='A'&&c<='F')return int(c-'A'+10);return -1;};
    std::array<uint8_t,16> uuid{};
    for(size_t i=0;i<uuid.size();++i){int hi=nibble(profile.uuid[2*i]),lo=nibble(profile.uuid[2*i+1]);if(hi<0||lo<0)return fail("invalid approved profile");uuid[i]=uint8_t(hi*16+lo);}
    if(std::all_of(uuid.begin(),uuid.end(),[](uint8_t b){return b==0;}))return fail("invalid approved profile");
    online_=std::move(attempt);
    return begin_login_wire(host,port,name,uuid);
#endif
}
bool Protocol::poll_online_join(){
    if(!online_)return true;
    AuthProfile profile{};uint64_t epoch=0;
    if(!online_->provider->online_profile(profile,epoch)||epoch!=online_->epoch||
       profile.uuid!=online_->profile.uuid||profile.name!=online_->profile.name)return fail("gameplay authorization expired or cancelled");
    if(!online_->ticket){
        if(!online_->chat_ticket)return true;
        auto& a=*online_;ChatSignResult779 signed_chat;
        auto result=a.provider->chat_signature_result(a.chat_ticket,signed_chat);
        if(result==AuthJoinReceipt::pending&&std::chrono::steady_clock::now()<a.chat_deadline)return true;
        a.provider->cancel_chat_signature(a.chat_ticket);a.chat_ticket=0;
        if(result!=AuthJoinReceipt::accepted||phase_!=State::play||a.chat_invalid){
            a.chat_status="Chat signing failed; not sent";return true;
        }
        const bool command=!a.chat_command.empty();
        Bytes b;if(!put_string(b,command?a.chat_command:a.chat_request.text,chat_max_bytes))return fail("signed chat text");
        be(b,a.chat_request.stamp,8);be(b,signed_chat.salt,8);
        if(command){
            put_var(b,1);if(!put_string(b,a.chat_argument,16))return fail("signed command argument name");
        }else b.push_back(1); // optional signature present
        b.insert(b.end(),signed_chat.signature.begin(),signed_chat.signature.end());put_var(b,a.pending_offset);
        b.insert(b.end(),a.pending_bits.begin(),a.pending_bits.end());if(wire_protocol_!=767)b.push_back(a.pending_checksum);
        if(!queue(command?8:9,b))return false;
        a.seen_offset-=a.pending_offset;++a.chat_index;a.chat_request={};a.chat_command.clear();a.chat_argument.clear();
        a.chat_status=command?"Signed command sent":"Signed message sent";
        return true;
    }
    if(std::chrono::steady_clock::now()>=online_->deadline)return fail("session authorization timed out");
    auto result=online_->provider->session_join_result(online_->ticket);
    if(result==AuthJoinReceipt::pending)return true;
    if(result!=AuthJoinReceipt::accepted){
        const auto d=online_->provider->session_join_diagnostic(online_->ticket);
        char message[112];
        const char* cause=!d.dispatched?"not dispatched":d.reason==AuthJoin::wait?"temporarily unavailable":d.reason==AuthJoin::not_ready?"account not ready":d.reason==AuthJoin::invalid_request?"invalid request":"refused";
        if(d.http>=100&&d.http<=599)std::snprintf(message,sizeof message,"Session authorization %s (HTTP %u)",cause,unsigned(d.http));
        else if(d.detail==AuthDetail::network)std::snprintf(message,sizeof message,"Session authorization %s (network)",cause);
        else if(d.detail==AuthDetail::tls)std::snprintf(message,sizeof message,"Session authorization %s (TLS)",cause);
        else std::snprintf(message,sizeof message,"Session authorization %s",cause);
        return fail(message);
    }
    // Accepted, epoch-bound provider receipt only. Queue the original
    // ephemeral response before processing any further login messages.
    OnlineChatCertificate779 cert;
    if(online_->provider->online_chat_certificate(online_->epoch,cert)){
        if(!cert.expires_at_ms||cert.expires_at_ms>uint64_t(INT64_MAX)||cert.public_key_der.empty()||cert.public_key_der.size()>1024||
           cert.signature.empty()||cert.signature.size()>4096||
           std::all_of(cert.session_uuid.begin(),cert.session_uuid.end(),[](uint8_t b){return b==0;}))return fail("invalid public chat session certificate");
        online_->certificate=std::move(cert);online_->certificate_known=true;
    }
    online_->provider->cancel_session_join(online_->ticket);online_->ticket=0;
    // Receipt and public certificate were acquired under provider locks,
    // separately from this thread. Recheck the epoch after release before
    // publishing the key response (logout can race receipt acquisition).
    AuthProfile current{};uint64_t current_epoch=0;
    if(!online_->provider->online_profile(current,current_epoch)||current_epoch!=online_->epoch||
       current.uuid!=online_->profile.uuid||current.name!=online_->profile.name)return fail("gameplay authorization cancelled");
    online_->authorized=true;
    Bytes response=std::move(online_->response);
    if(!queue(1,response))return false;
#ifdef VOXELLINK_TRANSPORT_CRYPTO
    if(wire_protocol_==767||wire_protocol_==777||wire_protocol_==774)encrypted_=true; // legacy switch follows plaintext key response
#endif
    return true;
}
Bytes Protocol::take_outbound(){Bytes out;out.swap(tx_);return out;}
bool Protocol::feed(const uint8_t* data,size_t n){size_t processed=0;return feed_bounded(data,n,size_t(-1),processed);}
bool Protocol::feed_bounded(const uint8_t* data,size_t n,size_t packet_budget,size_t& processed,bool yield_after_chunk){
    processed=0;
    if((n&&!data)||phase_==State::failed||phase_==State::closed||phase_==State::idle)return false;
    if(waiting_online_join()){if(n)return fail("unexpected input before session authorization");return true;}
    if(n>buffer_limit-rx_.size())return fail("receive limit");
    if(n){
#ifdef VOXELLINK_TRANSPORT_CRYPTO
        if(encrypted_){Bytes plain(data,data+n);if(!crypto_.decrypt(plain))return fail("transport decrypt");rx_.insert(rx_.end(),plain.begin(),plain.end());}
        else
#endif
        rx_.insert(rx_.end(),data,data+n);
    }
    size_t pos=0;
    while(pos<rx_.size()&&processed<packet_budget){
        size_t body=pos;uint32_t len;Read rr=get_var(rx_,body,len);
        if(rr==Read::incomplete)break;
        if(rr!=Read::ok||!len||len>max_frame)return fail("invalid frame size");
        if(len>rx_.size()-body)break;
        uint32_t id;Bytes payload;
        if(!decode_body(rx_.data()+body,len,threshold_,id,payload))return fail("invalid packet/compression");
        pos=body+len;
        if((wire_protocol_==767||wire_protocol_==777||wire_protocol_==774)&&(phase_==State::config||phase_==State::play)){
            uint32_t canonical;if(!canonical_packet_id(wire_protocol_,phase_==State::config?PacketDomain::configuration:PacketDomain::play,PacketDirection::clientbound,id,canonical))return fail("unknown version packet");
            id=canonical;
        }

        #ifdef VOXELLINK_TRANSPORT_CRYPTO
        const bool before=encrypted_;
#endif
        const bool chunk=phase_==State::play&&id==47;
        if(!handle(id,payload))return false;
        ++processed;
        if(waiting_online_join()){
            if(pos!=rx_.size())return fail("unexpected input before session authorization");
            break;
        }
#ifdef VOXELLINK_TRANSPORT_CRYPTO
        if(!before&&encrypted_&&pos<rx_.size()){
            Bytes plain(rx_.begin()+pos,rx_.end());if(!crypto_.decrypt(plain))return fail("transport decrypt transition");
            std::copy(plain.begin(),plain.end(),rx_.begin()+pos);
        }
#endif
        if(yield_after_chunk&&chunk)break;
    }
    if(pos)rx_.erase(rx_.begin(),rx_.begin()+pos);
    return true;
}
bool Protocol::apply_options(uint8_t options){
    #ifdef VOXELLINK_TRANSPORT_CRYPTO
    if(options&~3u)return fail("unsupported login option");
    if(options&1){if(!crypto_.ready()||encrypted_||(online_&&!online_->authorized))return fail("missing or duplicate encryption setup");encrypted_=true;}
#else
    if(options&~2u)return fail("encryption/authentication or unsupported login option");
#endif
    if(options&2){if(pending_threshold_<0)return fail("missing compression setup");threshold_=pending_threshold_;pending_threshold_=-1;}
    return true;
}
bool encode_client_information779(const ClientPreferences779& p,Bytes& out){
    if((p.locale!="en_us"&&p.locale!="de_de")||p.view_distance<2||p.view_distance>12||p.chat_visibility>2||
       (p.skin_parts&0x80)||p.main_hand>1||p.particles>2)return false;
    Bytes info;if(!put_string(info,p.locale,16))return false;
    info.push_back(p.view_distance);put_var(info,p.chat_visibility);info.push_back(p.chat_colors?1:0);
    info.push_back(p.skin_parts);put_var(info,p.main_hand);info.push_back(p.text_filtering?1:0);
    info.push_back(p.allows_listing?1:0);put_var(info,p.particles);
    out=std::move(info);return true;
}
bool Protocol::set_client_preferences(const ClientPreferences779& p){
    Bytes info;if(!encode_client_information779(p,info))return false;
    if(wire_protocol_==767)info.pop_back(); // older client information has no particle option
    if(phase_==State::config&&!queue(0,info))return false;
    if(phase_==State::play&&!queue(14,info))return false;
    preferences_=p;return true;
}
bool Protocol::config_hello(){
    Bytes info;if(!encode_client_information779(preferences_,info))return false;
    if(wire_protocol_==767)info.pop_back();
    if(!queue(0,info))return false;
    Bytes brand;put_string(brand,"minecraft:brand",128);put_string(brand,"VoxelLink3DS",128);
    if(!queue(2,brand))return false;
    if(wire_protocol_==767)return true; // Fabric negotiation only through verified channels, no guessed mod list
    Bytes mods;put_string(mods,"minecraft:mod_list",128);put_var(mods,0);return queue(2,mods);
}
bool Protocol::decode_registry(const Bytes& b){
    R r(b);std::string registry;uint32_t count;
    if(!r.str(registry,512)||!r.count(count,65536))return false;
    qualify(registry);
    std::vector<std::string> names;names.reserve(count);
    std::vector<std::pair<uint32_t,Bytes>> dialog_entries;size_t dialog_bytes=0;
    std::vector<Dimension> dims;if(registry=="minecraft:dimension_type")dims.reserve(count);
    for(uint32_t i=0;i<count;i++){std::string key;bool data;if(!r.str(key,512)||!r.boolean(data))return false;qualify(key);names.push_back(std::move(key));
        Dimension d;const size_t start=r.p;if(data&&!nbt(r,&d.min_y,&d.height))return false;
        if(registry=="minecraft:dialog"&&data&&dialog_entries.size()<128&&r.p>=start&&r.p-start<=65536&&r.p-start<=256*1024-dialog_bytes){
            dialog_entries.emplace_back(i,Bytes(b.begin()+start,b.begin()+r.p));dialog_bytes+=r.p-start;
        }
        if(registry=="minecraft:dimension_type")dims.push_back(d);}
    if(!r.done())return false;
    if(validate_registry&&!validate_registry(registry,names))return false;
    if(registry=="minecraft:dimension_type")dimensions_=std::move(dims);
    if(registry=="minecraft:world_clock"){world_clock_count_=count;world_metadata_.clock_updates.clear();}
    if(on_registry)on_registry(registry,names);
    if(registry=="minecraft:dialog"&&on_dialog_registry)on_dialog_registry(dialog_entries);
    return true;
}
bool Protocol::decode_features(const Bytes& b){
    R r(b);uint32_t count;if(!r.count(count,1024))return false;
    std::vector<std::string> features;features.reserve(count);
    size_t names=0;std::set<std::string> seen;
    for(uint32_t i=0;i<count;++i){std::string id;
        if(!r.str(id,512))return false;
        qualify(id);
        if(!identifier(id)||!seen.insert(id).second)return false;
        names+=id.size();if(names>128*1024)return false;
        features.push_back(std::move(id));
    }if(!r.done())return false;
    enabled_features_.swap(features);return true;
}
bool Protocol::require_native_registry_mapping(){
    if(wire_protocol_!=767||phase_!=State::login||require_native_remap_)return false;
    require_native_remap_=true;return true;
}
bool Protocol::install_registry_mapping(RegistryMappingView view){
    if(phase_!=State::config||wire_protocol_!=767||!require_native_remap_||registry_mapping_.context||view.protocol!=767||
       !view.context||!view.generation||!view.valid())return false;
    registry_mapping_=view;
    auto pending=std::move(deferred_tags_);deferred_tag_bytes_=0;
    for(const auto& tags:pending)if(!decode_tags(tags))return false;
    return true;
}
bool Protocol::decode_tags(const Bytes& b){
    if(require_native_remap_&&!registry_mapping_.context){
        if(phase_!=State::config||deferred_tags_.size()>=4||b.size()>2*1024*1024-deferred_tag_bytes_)return fail("Fabric registry tags arrived before bounded remap admission");
        deferred_tag_bytes_+=b.size();deferred_tags_.push_back(b);return true;
    }

    R r(b);uint32_t registries,count,n,entry;size_t names=0,tags=0,entries=0;
    if(!r.count(registries,128))return fail("Bad tag registry count (max 128)");
    RegistryTags779 next;
    for(uint32_t i=0;i<registries;++i){
        std::string registry;
        if(!r.str(registry,512))return fail("Malformed tag registry string");
        qualify(registry);
        if(!identifier(registry))return fail("Invalid tag registry ID");
        if(next.count(registry))return fail("Duplicate tag registry");
        if(!r.count(count,32768))return fail("Bad tag count (max 32768)");
        names+=registry.size();tags+=count;
        if(tags>32768)return fail("Tag total over 32768");
        if(names>512*1024)return fail("Tag names over 512 KiB");
        auto& table=next[registry];std::set<std::string> seen_tags;
        RegistryDomain domain{};const bool normalize=(wire_protocol_==767||wire_protocol_==777||wire_protocol_==774)&&registry_domain_for_name(registry,domain);
        for(uint32_t j=0;j<count;++j){
            std::string tag;
            if(!r.str(tag,512))return fail("Malformed tag string");
            qualify(tag);
            if(!identifier(tag))return fail("Invalid tag ID");
            if(!seen_tags.insert(tag).second)return fail("Duplicate tag ID");
            if(!r.count(n,65536))return fail("Bad tag member count (max 65536)");
            names+=tag.size();entries+=n;
            if(entries>262144)return fail("Tag members over 262144");
            if(names>512*1024)return fail("Tag names over 512 KiB");
            auto& ids=table[tag];ids.reserve(n);bool unresolved=false;
            for(uint32_t k=0;k<n;++k){
                if(!r.count(entry,0x7fffffffu))return fail("Invalid tag member number");
                if(normalize){
                    uint32_t canonical;
                    // Legacy tags distinguish still and flowing registry
                    // entries; canonical fluid family combines them, while
                    // block-state geometry separately retains actual levels.
                    if(domain==RegistryDomain::fluid&&!registry_mapping().remapped(domain)&&entry>=1&&entry<=4)canonical=entry<=2?1:2;
                    else if(!registry_mapping().inbound(domain,entry,canonical)){
                        if(wire_protocol_==767&&(domain==RegistryDomain::entity_type||domain==RegistryDomain::data_component_type||domain==RegistryDomain::block_entity_type)){unresolved=true;continue;}
                        return fail("Unmapped static version tag member");
                    }
                    entry=canonical;
                }
                if(normalize&&domain==RegistryDomain::fluid&&std::find(ids.begin(),ids.end(),entry)!=ids.end())continue;
                ids.push_back(entry);
            }
            if(unresolved)table.erase(tag); // unknown tag, never claim complete membership
        }
    }
    if(!r.done())return fail("Trailing bytes after tags");
    // Exact server registry ordinal memberships. No local static registry
    // equivalence is inferred, and tags never enable unimplemented behavior.
    // A packet replaces each mentioned registry's tags; an omitted registry
    // remains unchanged. Validate aggregate bounds before committing any.
    size_t registry_count=next.size();
    for(const auto& old:registry_tags_)if(!next.count(old.first)){
        ++registry_count;names+=old.first.size();tags+=old.second.size();
        for(const auto& row:old.second){names+=row.first.size();entries+=row.second.size();}
    }
    if(registry_count>128||tags>32768||entries>262144||names>512*1024)return false;
    for(auto& row:next)registry_tags_.insert_or_assign(row.first,std::move(row.second));
    ++tags_revision_;if(on_tags)on_tags(registry_tags_);return true;
}
namespace {
bool death_location(R& r,bool present,WorldMetadata779& metadata){
    if(!present)return true;
    std::string dimension;uint64_t packed;
    if(!r.str(dimension,512)||!r.be(8,packed))return false;
    qualify(dimension);if(!identifier(dimension))return false;
    auto sign=[](uint64_t v,unsigned bits){const uint64_t mask=(uint64_t(1)<<bits)-1;v&=mask;return v&(uint64_t(1)<<(bits-1))?int32_t(int64_t(v)-int64_t(uint64_t(1)<<bits)):int32_t(v);};
    metadata.last_death_dimension=std::move(dimension);metadata.last_death_x=sign(packed>>38,26);
    metadata.last_death_z=sign(packed>>12,26);metadata.last_death_y=sign(packed,12);metadata.last_death_known=true;
    return true;
}
void commit_death_location(WorldMetadata779& metadata,WorldMetadata779& observed){
    metadata.last_death_known=observed.last_death_known;metadata.last_death_dimension=std::move(observed.last_death_dimension);
    metadata.last_death_x=observed.last_death_x;metadata.last_death_y=observed.last_death_y;metadata.last_death_z=observed.last_death_z;
}
}
bool Protocol::decode_join(const Bytes& b){
    R r(b);uint64_t value;bool flag;uint32_t count;std::string name;
    if(!r.be(4,value)||!r.boolean(flag)||!r.count(count,1024))return false;
    const uint32_t entity_bits=uint32_t(value);int32_t local_entity_id;std::memcpy(&local_entity_id,&entity_bits,4);if(local_entity_id<0)return false;
    for(uint32_t i=0;i<count;i++)if(!r.str(name,512))return false;
    uint32_t radius;
    uint32_t simulation;
    if(!r.count(count,0x7fffffff)||!r.count(radius,0x7fffffff)||!r.count(simulation,0x7fffffff))return false;
    for(int i=0;i<3;i++)if(!r.boolean(flag))return false;
    uint32_t dim;if(!r.count(dim,65535)||dim>=dimensions_.size()||!r.str(name,512))return false;
    Dimension d=dimensions_[dim];
    std::string dimension_name=name;
    if(d.min_y%16||d.height<=0||d.height%16||d.height>1024||d.min_y<-4096||d.min_y>4096)return false;
    // Remaining CommonPlayerSpawnInfo fields 779: game type, previous optional VarInt,
    // flat flag, optional death location, portal cooldown, sea level, online/secure-chat flags.
    uint32_t game_mode;
    if((wire_protocol_==767||wire_protocol_==777||wire_protocol_==774)&&!r.skip(8))return false;
    if(wire_protocol_==767||wire_protocol_==774){
        uint8_t mode,previous;if(!r.byte(mode)||mode>3||!r.byte(previous)||(previous>3&&previous!=255)||!r.boolean(flag))return false;
        game_mode=mode;
    }else if(!r.count(game_mode,3)||!r.count(count,5)||(wire_protocol_==777&&!r.boolean(flag)))return false;
    if(!r.boolean(flag)||!r.boolean(flag))return false;
    WorldMetadata779 death;if(!death_location(r,flag,death))return false;
    bool online=false,secure=false;
    if(!r.var(count)||(wire_protocol_!=767&&!r.var(count)))return false;
    if(wire_protocol_==767||wire_protocol_==774){
#ifdef VOXELLINK_TRANSPORT_CRYPTO
        online=online_&&online_->authorized&&encrypted_; // authenticated legacy key exchange, not absent wire flag
#endif
    }else if(!r.boolean(online))return false;
    if(!r.boolean(secure)||!r.done())return false;
    if(online_){
#ifdef VOXELLINK_TRANSPORT_CRYPTO
        if(!online||!online_->authorized||!encrypted_)return fail("online Join requires authenticated encryption");
        if(secure&&!online_->certificate_known)return fail("secure profile certificate unavailable");
        if(online_->certificate_known&&!online_->certificate_sent){
            const auto& cert=online_->certificate;Bytes update(cert.session_uuid.begin(),cert.session_uuid.end());
            be(update,cert.expires_at_ms,8);put_var(update,uint32_t(cert.public_key_der.size()));
            update.insert(update.end(),cert.public_key_der.begin(),cert.public_key_der.end());put_var(update,uint32_t(cert.signature.size()));
            update.insert(update.end(),cert.signature.begin(),cert.signature.end());
            if(!queue(10,update))return false;
            online_->certificate_sent=true;
        }
#else
        return false;
#endif
    }else if(online||secure)return false;
    active_dimension_=d;dimension_name_=std::move(dimension_name);advertised_radius_=radius;joined_=true;
    world_metadata_={};world_metadata_.game_mode_known=true;world_metadata_.game_mode=uint8_t(game_mode);world_metadata_.local_entity_known=true;world_metadata_.local_entity_id=local_entity_id;
    world_metadata_.simulation_known=true;world_metadata_.simulation_distance=simulation;world_metadata_.online_mode=online;world_metadata_.secure_chat=secure;commit_death_location(world_metadata_,death);return true;
}
namespace {
int32_t signed_field(uint64_t value,unsigned width){
    const uint64_t mask=(uint64_t(1)<<width)-1;
    value&=mask;
    return value&(uint64_t(1)<<(width-1))?int32_t(int64_t(value)-int64_t(uint64_t(1)<<width)):int32_t(value);
}
bool varlong(R&r,uint64_t& v){
    v=0;
    for(unsigned i=0;i<10;i++){uint8_t b;if(!r.byte(b)||(i==9&&(b&0xfe)))return false;v|=uint64_t(b&127)<<(7*i);if(!(b&128))return true;}
    return false;
}
}
bool Protocol::decode_updates(uint32_t id,const Bytes& b){
    if(!joined_)return false;
    R r(b);uint64_t packed;uint32_t count;
    if(id==39){
        uint64_t x,z;if(!r.be(4,z)||!r.be(4,x)||!r.done())return false;
        int32_t sx;int32_t sz;uint32_t xx=uint32_t(x),zz=uint32_t(z);std::memcpy(&sx,&xx,4);std::memcpy(&sz,&zz,4);
        if(sx<-1875000||sx>1875000||sz<-1875000||sz>1875000)return false;
        if(on_forget)on_forget(sx,sz);
        return true;
    }
    if(!r.be(8,packed))return false;
    auto valid=[&](int32_t x,int32_t y,int32_t z){return x>=-30000000&&x<=30000000&&z>=-30000000&&z<=30000000&&y>=active_dimension_.min_y&&y<active_dimension_.min_y+active_dimension_.height;};
    if(id==9){
        int32_t x=signed_field(packed>>38,26),y=signed_field(packed,12),z=signed_field(packed>>12,26);
        if(!valid(x,y,z)||!r.count(count,0x7fffffff)||!r.done())return false;
        uint32_t state=count;if((wire_protocol_==767||wire_protocol_==777||wire_protocol_==774)&&!registry_mapping().inbound(RegistryDomain::block_state,count,state))return false;
        if(on_block)on_block(x,y,z,state);
        return true;
    }
    // Section position packs signed X/Z/Y into 22/22/20 bits; update low 12 bits are local X/Z/Y.
    int32_t sx=signed_field(packed>>42,22),sz=signed_field(packed>>20,22),sy=signed_field(packed,20);
    if(!r.count(count,4096)||!count||sx<-1875000||sx>1875000||sz<-1875000||sz>1875000||sy<active_dimension_.min_y/16||sy>=(active_dimension_.min_y+active_dimension_.height)/16)return false;
    struct Update{int32_t x,y,z;uint32_t state;};std::vector<Update> updates;updates.reserve(count);
    for(uint32_t i=0;i<count;i++){uint64_t v;if(!varlong(r,v)||(v>>12)>0x7fffffff)return false;Update u{sx*16+int32_t((v>>8)&15),sy*16+int32_t(v&15),sz*16+int32_t((v>>4)&15),uint32_t(v>>12)};if(!valid(u.x,u.y,u.z))return false;if((wire_protocol_==767||wire_protocol_==777||wire_protocol_==774)&&!registry_mapping().inbound(RegistryDomain::block_state,u.state,u.state))return false;updates.push_back(u);}
    if(!r.done())return false;
    if(on_block)for(auto u:updates)on_block(u.x,u.y,u.z,u.state);
    return true;
}
bool Protocol::decode_respawn(const Bytes& b){
    if(!joined_)return false;
    R r(b);uint32_t dim,n;std::string name;bool flag;
    if(!r.count(dim,65535)||dim>=dimensions_.size()||!r.str(name,512))return false;
    Dimension d=dimensions_[dim];
    std::string dimension_name=name;
    if(d.min_y%16||d.height<=0||d.height%16||d.height>1024||d.min_y<-4096||d.min_y>4096)return false;
    uint32_t game_mode;
    if((wire_protocol_==767||wire_protocol_==777||wire_protocol_==774)&&!r.skip(8))return false;
    if(wire_protocol_==767||wire_protocol_==774){
        uint8_t mode,previous;if(!r.byte(mode)||mode>3||!r.byte(previous)||(previous>3&&previous!=255)||!r.boolean(flag))return false;
        game_mode=mode;
    }else if(!r.count(game_mode,3)||!r.count(n,5)||(wire_protocol_==777&&!r.boolean(flag)))return false;
    if(!r.boolean(flag)||!r.boolean(flag))return false;
    WorldMetadata779 death;if(!death_location(r,flag,death))return false;
    uint8_t keep;if(!r.var(n)||(wire_protocol_!=767&&!r.var(n))||!r.byte(keep)||(keep&~3u)||!r.done())return false;
    active_dimension_=d;dimension_name_=std::move(dimension_name);
    auto difficulty=world_metadata_.difficulty;auto difficulty_known=world_metadata_.difficulty_known;auto locked=world_metadata_.difficulty_locked;
    auto simulation=world_metadata_.simulation_distance;auto simulation_known=world_metadata_.simulation_known;
    auto prior=std::move(world_metadata_);world_metadata_={};
    world_metadata_.local_entity_known=prior.local_entity_known;world_metadata_.local_entity_id=prior.local_entity_id;
    world_metadata_.online_mode=prior.online_mode;world_metadata_.secure_chat=prior.secure_chat;
    world_metadata_.ticking_known=prior.ticking_known;world_metadata_.tick_rate=prior.tick_rate;world_metadata_.frozen=prior.frozen;
    world_metadata_.tick_steps_known=prior.tick_steps_known;world_metadata_.tick_steps=prior.tick_steps;
    world_metadata_.immediate_respawn_known=prior.immediate_respawn_known;world_metadata_.immediate_respawn=prior.immediate_respawn;
    world_metadata_.limited_crafting_known=prior.limited_crafting_known;world_metadata_.limited_crafting=prior.limited_crafting;
    world_metadata_.game_rules=std::move(prior.game_rules);
    world_metadata_.difficulty=difficulty;world_metadata_.difficulty_known=difficulty_known;world_metadata_.difficulty_locked=locked;
    world_metadata_.simulation_distance=simulation;world_metadata_.simulation_known=simulation_known;world_metadata_.game_mode=uint8_t(game_mode);world_metadata_.game_mode_known=true;commit_death_location(world_metadata_,death);
    if(on_respawn)on_respawn(keep);
    else if(on_world_reset)on_world_reset(false);
    return true;
}
bool Protocol::decode_world_metadata(uint32_t id,const Bytes& b){
    if(!joined_)return false;
    R r(b);uint32_t n=0,k=0;uint64_t w=0;
    auto& m=world_metadata_;
    if(id==11){bool locked;if(!r.count(n,3)||!r.boolean(locked)||!r.done())return false;
        m.difficulty=uint8_t(n);m.difficulty_known=true;m.difficulty_locked=locked;return true;
    }
    if(id==40){uint8_t event;float v;if(!r.byte(event)||event>13||!r.floating(v)||!r.done())return false;
        if(event==1||event==2){m.raining_known=true;m.raining=event==1;}
        else if(event==3){if(v<0||v>3||std::floor(v)!=v)return false;m.game_mode_known=true;m.game_mode=uint8_t(v);}
        else if(event==7||event==8){if(v<0||v>1)return false;if(event==7){m.rain_known=true;m.rain_level=v;}else{m.thunder_known=true;m.thunder_level=v;}}
        else if(event==11||event==12){if(v!=0&&v!=1)return false;
            if(event==11){m.immediate_respawn_known=true;m.immediate_respawn=v==1;}else{m.limited_crafting_known=true;m.limited_crafting=v==1;}}
        // Observe server policy without automatically triggering respawn or crafting.
        // Other known events are observed via on_packet; UI effects remain optional.
        return true;
    }
    if(id==131){float rate;bool frozen;if(!r.floating(rate)||rate<=0||rate>10000||!r.boolean(frozen)||!r.done())return false;
        m.tick_rate=rate;m.frozen=frozen;m.ticking_known=true;return true;}
    if(id==132){if(!r.count(n,0x7fffffffu)||!r.done())return false;m.tick_steps=n;m.tick_steps_known=true;return true;}
    if(id==41){if(!r.count(n,512))return false;std::map<std::string,std::string> updates;size_t bytes=0;
        for(uint32_t i=0;i<n;++i){std::string key,val;if(!r.str(key,512)||!identifier(key)||!r.str(val,1024)||!updates.emplace(key,val).second)return false;bytes+=key.size()+val.size();if(bytes>65536)return false;}
        if(!r.done())return false;
        auto next=m.game_rules;for(auto& u:updates)next.insert_or_assign(u.first,std::move(u.second));bytes=0;
        for(const auto& u:next)bytes+=u.first.size()+u.second.size();
        if(next.size()>512||bytes>65536)return false;
        m.game_rules.swap(next);return true;}
    if(id==97){if(!r.var(n)||!r.var(k)||!r.done())return false;
        int32_t x=signed_field(n,32),z=signed_field(k,32);
        if(x<-1875000||x>1875000||z<-1875000||z>1875000)return false;
        m.center_x=x;m.center_z=z;m.center_known=true;return true;
    }
    if(id==98||id==114){if(!r.count(n,0x7fffffffu)||!r.done())return false;
        if(id==98)advertised_radius_=n;else{m.simulation_distance=n;m.simulation_known=true;}return true;
    }
    if(id==100){std::string dim;float yaw,pitch;
        if(wire_protocol_==767){dim=dimension_name_;pitch=0;if(!r.be(8,w)||!r.floating(yaw)||!r.done())return false;}
        else if(!r.str(dim,512)||dim.empty()||!r.be(8,w)||!r.floating(yaw)||!r.floating(pitch)||!r.done())return false;
        m.spawn_dimension=std::move(dim);m.spawn_x=signed_field(w>>38,26);m.spawn_z=signed_field(w>>12,26);m.spawn_y=signed_field(w,12);
        m.spawn_yaw=yaw;m.spawn_pitch=pitch;m.spawn_known=true;return true;
    }
    if(id==116&&wire_protocol_==767){
        uint64_t day;if(!r.be(8,w)||!r.be(8,day)||!r.done())return false;
        int64_t signed_day;std::memcpy(&signed_day,&day,8);if(signed_day==INT64_MIN)return false;
        std::memcpy(&m.game_time,&w,8);m.legacy_day_time=signed_day<0?-signed_day:signed_day;
        m.time_known=true;m.legacy_day_time_known=true;m.legacy_tick_day_time=signed_day>=0;return true;
    }
    if(id==116&&wire_protocol_==774){
        uint64_t day;bool tick;
        if(!r.be(8,w)||!r.be(8,day)||!r.boolean(tick)||!r.done())return false;
        std::memcpy(&m.game_time,&w,8);std::memcpy(&m.legacy_day_time,&day,8);
        m.time_known=true;m.legacy_day_time_known=true;m.legacy_tick_day_time=tick;return true;
    }
    if(id==116){if(!r.be(8,w)||!r.count(n,1024)||n>world_clock_count_)return false;
        std::vector<WorldClock779> updates;updates.reserve(n);
        for(uint32_t i=0;i<n;++i){WorldClock779 v;uint64_t ticks;
            if(!r.count(v.id,0x7fffffffu)||v.id>=world_clock_count_||!varlong(r,ticks)||!r.floating(v.partial_tick)||!r.floating(v.rate))return false;
            std::memcpy(&v.ticks,&ticks,8);if(std::any_of(updates.begin(),updates.end(),[&](const WorldClock779& x){return x.id==v.id;}))return false;
            updates.push_back(v);
        }if(!r.done())return false;
        // Update is a map of changed clock values. Keep previous unmentioned clocks.
        auto next=m.clock_updates;for(auto v:updates){auto it=std::find_if(next.begin(),next.end(),[&](const WorldClock779& x){return x.id==v.id;});
            if(it==next.end()){if(next.size()>=1024)return false;next.push_back(v);}else *it=v;}
        m.clock_updates.swap(next);std::memcpy(&m.game_time,&w,8);m.time_known=true;return true;
    }
    auto next=m.border;
    auto center=[&](){return r.floating(next.x)&&r.floating(next.z)&&std::abs(next.x)<=30000000&&std::abs(next.z)<=30000000;};
    auto size=[&](double& value){return r.floating(value)&&value>=0&&value<=60000000;};
    auto duration=[&](){return varlong(r,next.lerp_ms)&&next.lerp_ms<=uint64_t(INT64_MAX);};
    if(id==45||id==91){if(!center())return false;next.center_known=true;}
    if(id==45||id==92){if(!size(next.old_size)||!size(next.new_size)||!duration())return false;next.size_known=true;}
    if(id==93){if(!size(next.new_size))return false;next.old_size=next.new_size;next.lerp_ms=0;next.size_known=true;}
    if(id==45){if(!r.count(next.absolute_max,0x7fffffffu)||!r.count(next.warning_blocks,0x7fffffffu)||!r.count(next.warning_seconds,0x7fffffffu))return false;
        next.limits_known=next.warning_blocks_known=next.warning_time_known=true;}
    if(id==94){if(!r.count(next.warning_seconds,0x7fffffffu))return false;next.warning_time_known=true;}
    if(id==95){if(!r.count(next.warning_blocks,0x7fffffffu))return false;next.warning_blocks_known=true;}
    if(!r.done())return false;
    m.border=next;return true;
}
// Bit masks are byte arrays in 779, with low-order bit first. Validate
// section range, disjoint empty/data masks and exact 2048-byte arrays.
static bool light_data(R& r,size_t sections,std::vector<SectionLightPatch>& out,bool legacy_words=false){
    uint32_t n=0,k=0;uint8_t v=0;
    std::array<std::vector<uint8_t>,4> masks;
    for(auto& mask:masks){
        // 1.21.1/1.21.11 FriendlyByteBuf.writeBitSet serializes a BE long[] with
        // VarInt word count. Modern 26.4.x uses a little-order byte array.
        if(legacy_words){
            if(!r.count(n,uint32_t((sections+63)/64)))return false;
            mask.assign((sections+7)/8,0);
            for(size_t w=0;w<n;++w){
                uint64_t word;if(!r.be(8,word))return false;
                for(size_t bit=0;bit<64;++bit)if(word&(uint64_t(1)<<bit)){
                    const size_t index=w*64+bit;if(index>=sections)return false;
                    mask[index/8]|=uint8_t(1u<<(index%8));
                }
            }
            continue;
        }
        if(!r.count(n,uint32_t((sections+7)/8)))return false;
        mask.resize(n);
        for(size_t i=0;i<n;++i){if(!r.byte(v))return false;
            if(i*8+8>sections&&(v>>(sections-i*8)))return false;
            mask[i]=v;
        }
    }
    std::vector<SectionLightPatch> next(sections);
    for(size_t channel=0;channel<2;++channel){
        auto bit=[&](size_t mask,size_t i){return i/8<masks[mask].size()&&(masks[mask][i/8]&(1u<<(i%8)));};
        size_t expected=0;
        for(size_t i=0;i<sections;++i){
            bool data=bit(channel,i),zero=bit(channel+2,i);
            if(data&&zero)return false;
            auto& plane=channel==0?next[i].sky:next[i].block;
            if(data){plane.kind=LightKind::data;++expected;}
            if(zero)plane.kind=LightKind::zero;
        }
        if(!r.count(k,uint32_t(sections))||k!=expected)return false;
        for(size_t i=0;i<sections;++i){
            auto& plane=channel==0?next[i].sky:next[i].block;
            if(plane.kind!=LightKind::data)continue;
            if(!r.count(n,2048)||n!=2048||n>r.left())return false;
            plane.bytes.assign(r.d+r.p,r.d+r.p+n);
            if(!r.skip(n))return false;
        }
    }
    out.swap(next);return true;
}
bool Protocol::decode_light_update(const Bytes& b){
    if(!joined_)return false;
    R r(b);uint32_t x,z;std::vector<SectionLightPatch> lighting;
    if(!r.var(x)||!r.var(z)||!light_data(r,size_t(active_dimension_.height/16)+2,lighting,wire_protocol_==767||wire_protocol_==774)||!r.done())return false;
    int32_t sx,sz;std::memcpy(&sx,&x,4);std::memcpy(&sz,&z,4);
    if(sx<-1875000||sx>1875000||sz<-1875000||sz>1875000)return false;
    if(on_light)on_light(sx,sz,min_section_y()-1,lighting);
    ++light_updates_;return true;
}
// Both 779 optional chunk compound and required incremental compound use
// unnamed NBT wire tags. End tag0 means absent only in the chunk form.
static bool block_entity_tag(R& r, BlockEntity779& entity, bool optional, size_t& remaining_budget){
    if(!r.left()||(r.d[r.p]!=10&&(!optional||r.d[r.p]!=0)))return false;
    size_t start=r.p;if(!nbt(r))return false;
    if(r.d[start]==0)return true;
    const size_t length=r.p-start;
    if(length>65536||length>remaining_budget){entity.tag_retained=false;return true;}
    entity.tag.assign(r.d+start,r.d+r.p);remaining_budget-=length;return true;
}
bool Protocol::decode_block_entity_update(const Bytes& b){
    if(!joined_)return false;
    R r(b);uint64_t packed;BlockEntity779 record;size_t budget=65536;
    if(!r.be(8,packed)||!r.count(record.type,0x7fffffffu)||!block_entity_tag(r,record,false,budget)||!r.done())return false;
    record.x=signed_field(packed>>38,26);record.y=signed_field(packed,12);record.z=signed_field(packed>>12,26);
    if(record.x<-30000000||record.x>30000000||record.z<-30000000||record.z>30000000||
       record.y<active_dimension_.min_y||record.y>=active_dimension_.min_y+active_dimension_.height)return false;
    uint32_t canonical;if(!registry_mapping().inbound(RegistryDomain::block_entity_type,record.type,canonical))return true;
    record.type=canonical;if(on_block_entity)on_block_entity(record);
    return true;
}
// 26.4.1 wire biomes use Strategy.createForBiomes: 16x16x16 cells,
// indirect palette widths 1..8 (unlike the separate 4x4x4 noise-biome
// strategy). Singleton containers hid the previous wire alignment defect.
static bool decode_biome_section(uint32_t protocol,R& r,SectionBiomes& values,std::vector<uint32_t>& scratch){
    if(protocol==767||protocol==777||protocol==774){
        // Exact 26.3 and 1.21.11 Strategy.createForBiomes: 4x4x4, indirect 1..3.
        // Replicate each received coarse cell to canonical per-block layout.
        if(!palette(r,1,3,64,&scratch,protocol==767))return false;
        std::array<uint32_t,64> coarse{};std::copy_n(scratch.begin(),64,coarse.begin());scratch.resize(SECTION_VOLUME);
        for(unsigned y=0;y<16;++y)for(unsigned z=0;z<16;++z)for(unsigned x=0;x<16;++x)
            scratch[y*256+z*16+x]=coarse[(y/4)*16+(z/4)*4+x/4];
        return values.assign(scratch.data(),scratch.size());
    }
    return (protocol==778||protocol==779)&&palette(r,1,8,SECTION_VOLUME,&scratch)&&values.assign(scratch.data(),scratch.size());
}
static bool decode_section(uint32_t protocol,R& r,std::vector<uint32_t>& states,SectionBiomes& biomes,std::vector<uint32_t>& scratch,RegistryMappingView mapping={},std::string* diagnostic=nullptr){
    mapping.protocol=protocol;
    auto reject=[&](const std::string& reason){if(diagnostic)*diagnostic=reason;return false;};
    uint64_t blocks,fluid;
    // Official 1.21.1/1.21.11 BlockCounter adds both non-air blocks and nonempty
    // fluids to nonEmptyBlockCount. A waterlogged/full-fluid section may
    // legitimately exceed 4096 (actual spawn witness max 7680); the count
    // does not change the fixed 4096-state palette. Later codecs differ.
    if(!r.be(2,blocks)||blocks>((protocol==767||protocol==774)?8192:4096))return reject("block count");
    if(protocol!=767&&protocol!=774&&(!r.be(2,fluid)||fluid>4096))return reject("fluid count");
    if(!palette(r,4,8,4096,&states,protocol==767))return reject("block palette");
    if(!decode_biome_section(protocol,r,biomes,scratch))return reject("biome palette");
    if(protocol==767||protocol==777||protocol==774)for(auto& state:states){uint32_t translated;if(!mapping.inbound(RegistryDomain::block_state,state,translated))return reject("unmapped state "+std::to_string(state));state=translated;}
    return true;
}
bool decode_version_section(uint32_t protocol,const Bytes& data,size_t& offset,std::vector<uint32_t>& states,SectionBiomes& biomes){
    if(offset>=data.size()||data.size()-offset>max_frame)return false;
    R r(data.data()+offset,data.size()-offset);
    std::vector<uint32_t> next,scratch;SectionBiomes next_biomes;
    if(!decode_section(protocol,r,next,next_biomes,scratch))return false;
    states=std::move(next);biomes=std::move(next_biomes);offset+=r.p;return true;
}
bool Protocol::decode_biome_update(const Bytes& b){
    if(!joined_)return false;
    R r(b);uint32_t count,n;const size_t sections=size_t(active_dimension_.height/16);
    if(!r.count(count,1024))return false;
    struct Column {int32_t x,z;std::vector<SectionBiomes> values;};
    std::vector<Column> columns;columns.reserve(count);std::set<std::pair<int32_t,int32_t>> seen;
    size_t staged=0;constexpr size_t stage_budget=4u*1024u*1024u;std::vector<uint32_t> scratch;
    for(uint32_t i=0;i<count;++i){
        uint64_t packed;if(!r.be(8,packed)||!r.count(n,max_frame)||n>r.left())return false;
        int32_t x=signed_field(packed,32),z=signed_field(packed>>32,32);
        if(x<-1875000||x>1875000||z<-1875000||z>1875000||!seen.emplace(x,z).second)return false;
        R payload(r.d+r.p,n);r.skip(n);Column col{x,z,{}};col.values.resize(sections);
        for(auto& values:col.values){
            if(!decode_biome_section(wire_protocol_,payload,values,scratch))return false;
            const size_t cost=values.bytes();if(cost>stage_budget-staged)return false;staged+=cost;
        }if(!payload.done())return false;
        columns.push_back(std::move(col));
    }if(!r.done())return false;
    // Standalone updates publish only biome data, never fabricate a block section or count a column received.
    if(on_biomes)for(const auto& col:columns)for(size_t i=0;i<sections;++i)on_biomes({col.x,min_section_y()+int32_t(i),col.z},col.values[i]);
    return true;
}
bool Protocol::decode_chunk(const Bytes& b){
    if(!joined_)return fail("chunk before world join");
    R r(b);uint64_t vx,vz;uint32_t k,n;
    if(!r.be(4,vx)||!r.be(4,vz))return fail("chunk coordinates");
    const int32_t x=signed_field(vx,32),z=signed_field(vz,32);
    if(x<-1875000||x>1875000||z<-1875000||z>1875000)return fail("chunk coordinates range");
    auto reject=[&](const std::string& stage){
        const auto message="chunk "+std::to_string(x)+","+std::to_string(z)+" "+stage+" (offset "+std::to_string(r.p)+"/"+std::to_string(b.size())+")";return fail(message.c_str());
    };
    if(wire_protocol_==767){if(!r.left()||r.d[r.p]!=10||!nbt(r))return reject("heightmaps");}
    else{if(!r.count(k,256))return reject("heightmap count");for(uint32_t i=0;i<k;i++){if(!r.count(n,255)||!r.count(n,256)||!r.skip(size_t(n)*8))return reject("heightmap data");}}
    if(!r.count(n,max_frame)||n>r.left())return reject("section length");
    R sections(r.d+r.p,n);r.skip(n);
    const size_t num_sections=size_t(active_dimension_.height/16);
    std::vector<std::vector<uint32_t>> states(num_sections);
    std::vector<SectionBiomes> biomes(num_sections);std::vector<uint32_t> biome_scratch;
    std::string section_error;
    for(size_t i=0;i<num_sections;i++)if(!decode_section(wire_protocol_,sections,states[i],biomes[i],biome_scratch,registry_mapping(),&section_error))
        return reject("section "+std::to_string(min_section_y()+int32_t(i))+" "+section_error+" @"+std::to_string(sections.p));
    if(!sections.done())return reject("trailing sections "+std::to_string(sections.left()));
    if(!r.count(k,16384))return reject("block entity count");
    std::vector<BlockEntity779> entities;entities.reserve(std::min<uint32_t>(k,4096));size_t tag_budget=256*1024;bool entities_complete=k<=4096;
    // At most one block entity per position per column. A fixed 256*height
    // bitset bounds duplicate checking independently of retained metadata.
    std::vector<uint8_t> seen(k?size_t(active_dimension_.height)*32:0,0);
    for(uint32_t i=0;i<k;++i){
        uint8_t xz;uint64_t yy;BlockEntity779 e;
        if(!r.byte(xz)||!r.be(2,yy)||!r.count(e.type,0x7fffffffu))return reject("block entity header");
        e.x=x*16+int32_t(xz>>4);e.z=z*16+int32_t(xz&15);e.y=signed_field(yy,16);
        if(e.y<active_dimension_.min_y||e.y>=active_dimension_.min_y+active_dimension_.height)return reject("block entity position");
        size_t key=size_t(e.y-active_dimension_.min_y)*256+xz;if(seen[key/8]&(1u<<(key%8)))return reject("duplicate block entity");
        seen[key/8]|=uint8_t(1u<<(key%8));
        if(!block_entity_tag(r,e,true,tag_budget))return reject("block entity NBT");
        uint32_t canonical;if(!registry_mapping().inbound(RegistryDomain::block_entity_type,e.type,canonical)){entities_complete=false;continue;}
        e.type=canonical;if(i<4096)entities.push_back(std::move(e));
    }
    std::vector<SectionLightPatch> lighting;
    if(!light_data(r,num_sections+2,lighting,wire_protocol_==767||wire_protocol_==774))return reject("lighting");
    if(!r.done())return reject("trailing bytes");
    for(size_t i=0;i<num_sections;i++){
        int32_t y=min_section_y()+int32_t(i);
        if(on_section)on_section(x,y,z,states[i].data(),4096);
        if(on_biomes)on_biomes({x,y,z},biomes[i]);
    }
    if(on_light)on_light(x,z,min_section_y()-1,lighting);
    if(on_block_entities)on_block_entities(x,z,entities,entities_complete);
    sections_received_+=num_sections;
    if(on_column)on_column(x,z,num_sections);
    return true;
}
bool Protocol::set_chunk_batch_rate(float rate){
    if(!std::isfinite(rate)||rate<0.25f||rate>4.0f)return false;
    chunk_batch_rate_=rate;return true;
}
bool Protocol::enable_pack_review(uint64_t generation){
    if(phase_!=State::login||pack_review_)return false;
    std::vector<PackState> retired;
    if(!pack_stack_.begin(generation,retired))return false;
    pack_generation_=generation;pack_review_=true;return true;
}
std::vector<PackState> Protocol::pending_packs()const{
    std::vector<PackState> out;for(const auto& p:pack_stack_.entries())
        if(p.stage==PackStage::offered||p.stage==PackStage::accepted||p.stage==PackStage::verified_local)out.push_back(p);
    return out;
}
bool Protocol::finish_pack_configuration(){
    if(config_finish_pending_&&phase_==State::config&&!conduct_.revision&&pending_packs().empty()){
        if(validate_configuration_complete&&!validate_configuration_complete())return fail("Native Fabric configuration not qualified");
        if(require_native_remap_&&(!registry_mapping_.context||!registry_mapping_.valid()||!deferred_tags_.empty()))return fail("Fabric registry mapping absent at configuration finish");
        config_finish_pending_=false;if(!queue(3,{}))return false;phase_=State::play;
    }
    return true;
}
bool Protocol::accept_pack(const PackTicket& ticket){
    if(!pack_review_||(phase_!=State::config&&phase_!=State::play))return false;
    PackReply reply;if(!pack_stack_.decide(ticket,true,reply))return false;
    return queue(phase_==State::config?6:50,pack_reply_body(reply));
}
bool Protocol::downloaded_pack(const PackTicket& ticket,const LocalResourcePack& pack){
    if(!pack_review_||(phase_!=State::config&&phase_!=State::play))return false;
    PackReply reply;if(!pack_stack_.verified_local(ticket,pack,reply))return false;
    return queue(phase_==State::config?6:50,pack_reply_body(reply));
}
bool Protocol::applied_pack(const PackTicket& ticket,const std::string& digest,uint64_t generation){
    if(!pack_review_||(phase_!=State::config&&phase_!=State::play))return false;
    PackReply reply;if(!pack_stack_.applied(ticket,digest,generation,reply))return false;
    return queue(phase_==State::config?6:50,pack_reply_body(reply))&&finish_pack_configuration();
}
bool Protocol::failed_pack(const PackTicket& ticket,PackResponse779 code){
    if(!pack_review_||(phase_!=State::config&&phase_!=State::play))return false;
    bool required=false;
    for(const auto& p:pack_stack_.entries())if(p.ticket.id==ticket.id&&p.ticket.revision==ticket.revision&&p.ticket.session_generation==ticket.session_generation)required=p.offer.required;
    PackReply reply;if(!pack_stack_.fail(ticket,code,reply))return false;
    if(required)required_pack_unsupported_=true;
    if(!queue(phase_==State::config?6:50,pack_reply_body(reply)))return false;
    std::vector<PackState> retired;pack_stack_.pop(&ticket.id,retired);return finish_pack_configuration();
}
bool Protocol::decline_pack(const PackTicket& ticket){
    if(!pack_review_||(phase_!=State::config&&phase_!=State::play))return false;
    bool required=false;
    for(const auto& p:pack_stack_.entries())if(p.ticket.id==ticket.id&&p.ticket.revision==ticket.revision&&p.ticket.session_generation==ticket.session_generation){required=p.offer.required;break;}
    PackReply reply;if(!pack_stack_.decide(ticket,false,reply))return false;
    if(!queue(phase_==State::config?6:50,pack_reply_body(reply)))return false;
    if(required)required_pack_unsupported_=true;else ++optional_packs_declined_;
    std::vector<PackState> retired;pack_stack_.pop(&ticket.id,retired);return finish_pack_configuration();
}
bool Protocol::decline_pending_packs(){
    for(const auto& p:pending_packs()){
        if(p.stage==PackStage::offered){if(!decline_pack(p.ticket))return false;}
        else if(!failed_pack(p.ticket,PackResponse779::discarded))return false;
    }
    return true;
}
bool Protocol::resource_pack(uint32_t id,const Bytes& b){
    R r(b);bool present=false;
    const bool pop=phase_==State::config?id==8:id==82;
    if(pop){
        std::array<uint8_t,16> key{};
        if(!r.boolean(present)||(present&&!r.skip(16))||!r.done())return fail("invalid resource pack pop");
        if(present)std::copy(b.begin()+1,b.end(),key.begin());
        std::vector<PackState> retired;pack_stack_.pop(present?&key:nullptr,retired);return finish_pack_configuration();
    }
    std::string url,hash;bool required=false;
    if(!r.skip(16)||!r.str(url,32767)||!r.str(hash,40)||!r.boolean(required)||!r.boolean(present)||(present&&!nbt(r))||!r.done())return fail("invalid resource pack offer");
    if(pack_review_){
        ResourcePackOffer offer;std::copy_n(b.begin(),16,offer.id.begin());offer.url=std::move(url);offer.sha1=std::move(hash);offer.required=required;offer.session_generation=pack_generation_;
        PackTicket ticket;std::vector<PackState> retired;
        if(pack_stack_.offer(offer,ticket,retired))return true;
        // Bounded queue/URL refusal: send explicit decline, never silently accept.
        Bytes out(b.begin(),b.begin()+16);put_var(out,1);
        if(!queue(phase_==State::config?6:50,out))return false;
        if(required)required_pack_unsupported_=true;else ++optional_packs_declined_;
        return true;
    }
    // Historical default: no owner review capability. Optional decline, required
    // unsupported. No external URL fetch or success acknowledgement.
    if(required){required_pack_unsupported_=true;return fail("required server resource pack unsupported");}
    Bytes out(b.begin(),b.begin()+16);put_var(out,1);
    if(!queue(phase_==State::config?6:50,out))return false;
    ++optional_packs_declined_;return true;
}
bool Protocol::handle(uint32_t id,const Bytes& b){
    State entered=phase_;
    R r(b);
    if(phase_==State::status){
        if(!status_wait_pong_){
            if(id!=0||!r.str(status_,262144)||!r.done())return fail("bad status response");
            if(status_ping_){
                status_ping_started_=std::chrono::steady_clock::now();
                status_nonce_=uint64_t(status_ping_started_.time_since_epoch().count());
                Bytes ping;be(ping,status_nonce_,8);if(!queue(1,ping))return false;
                status_wait_pong_=true;
            }else phase_=State::status_done;
        }else{
            uint64_t nonce;if(id!=1||!r.be(8,nonce)||!r.done()||nonce!=status_nonce_)return fail("bad status pong");
            status_latency_ms_=int(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-status_ping_started_).count());
            phase_=State::status_done;
        }
    }else if(phase_==State::login){
        if(id==0){const auto reason=disconnect_reason(b,true);return fail(reason.empty()?"server disconnected in login":("Server: "+reason).c_str());}
        if(id==1){
#ifdef VOXELLINK_TRANSPORT_CRYPTO
            if(wire_protocol_==767||wire_protocol_==777||wire_protocol_==774){
                std::string server_id;uint32_t n=0;bool auth=false;
                if(crypto_.ready()||!online_||online_->authorized||online_->ticket||!r.str(server_id,20)||!r.count(n,1024)||!n||n>r.left())return fail("invalid legacy key challenge");
                Bytes key(r.d+r.p,r.d+r.p+n);r.skip(n);
                if(!r.count(n,4)||n!=4||n>r.left())return fail("invalid legacy nonce");
                Bytes nonce(r.d+r.p,r.d+r.p+n);r.skip(n);
                if(!r.boolean(auth)||!auth||!r.done())return fail("legacy login requires normal online authentication");
                LegacyKeyResponse reply;
                if(!crypto_.prepare_legacy(key,server_id,nonce,reply))return fail("legacy key exchange failed");
                Bytes out;put_var(out,uint32_t(reply.encrypted_secret.size()));out.insert(out.end(),reply.encrypted_secret.begin(),reply.encrypted_secret.end());
                put_var(out,uint32_t(reply.encrypted_challenge.size()));out.insert(out.end(),reply.encrypted_challenge.begin(),reply.encrypted_challenge.end());
                uint64_t ticket=0;const bool requested=online_->provider->request_session_join(online_->profile,online_->epoch,reply.session_digest,ticket,true,AuthSessionDigest::legacy_signed_hex);
                std::fill(reply.session_digest.begin(),reply.session_digest.end(),'\0');online_->ticket=ticket;
                if(!requested||!ticket)return fail("legacy session authorization unavailable");
                online_->response=std::move(out);online_->deadline=std::chrono::steady_clock::now()+std::chrono::seconds(40);
                return true;
            }
            uint64_t salt;std::string server_id;uint32_t k;bool auth;
            if(crypto_.ready()||!r.be(8,salt)||!r.str(server_id,64)||!r.count(k,512)||k>r.left())return fail("invalid key challenge");
            Bytes key(r.d+r.p,r.d+r.p+k);r.skip(k);
            if(!r.boolean(auth)||!r.done())return fail("invalid key challenge");
            if(online_){if(!auth||online_->authorized||online_->ticket)return fail("online server authentication required");}
            else if(auth||!fixture_session_||server_id!="fixture")return fail("approved online session authorization required");
            KeyResponse779 response;
            if(!crypto_.prepare(key,server_id,fixture_username_,salt,auth,response,wire_protocol_))return fail("key exchange failed");
            Bytes out;put_var(out,uint32_t(response.public_key_der.size()));out.insert(out.end(),response.public_key_der.begin(),response.public_key_der.end());out.insert(out.end(),response.integrity.begin(),response.integrity.end());
            if(online_){
                uint64_t ticket=0;
                bool requested=online_->provider->request_session_join(online_->profile,online_->epoch,response.session_digest,ticket,true,AuthSessionDigest::protocol779_base32hex);
                std::fill(response.session_digest.begin(),response.session_digest.end(),'\0');
                online_->ticket=ticket;
                if(!requested||!ticket)return fail("session authorization unavailable");
                online_->response=std::move(out);
                online_->deadline=std::chrono::steady_clock::now()+std::chrono::seconds(40);
            }else if(!queue(1,out))return false;
#else
            return fail("online encryption requires approved auth provider");
#endif
        }
        else if(id==3){uint32_t n;if(!r.count(n,max_frame)||!r.done())return fail("invalid compression setup");if(wire_protocol_==767||wire_protocol_==777||wire_protocol_==774)threshold_=int(n);else pending_threshold_=int(n);}
        else if(id==6){if(wire_protocol_==767||wire_protocol_==777||wire_protocol_==774)return fail("unexpected modern options in legacy login");uint8_t opt;if(!r.byte(opt)||!r.done())return fail("unsupported login option");if(!queue(5,{})||!apply_options(opt))return false;}
        else if(id==2){
#ifdef VOXELLINK_TRANSPORT_CRYPTO
            if(online_&&(!online_->authorized||!encrypted_))return fail("online login requires authorized encrypted transport");
#endif
            uint32_t n;std::string name,a;bool sign;uint8_t opt;
            if(r.left()<16||!std::equal(fixture_uuid_.begin(),fixture_uuid_.end(),r.d+r.p)||!r.skip(16)||!r.str(name,16)||name!=fixture_username_||!r.count(n,64))return fail("server profile identity mismatch");
            for(uint32_t i=0;i<n;i++)if(!r.str(a,32767)||!r.str(a,32767)||!r.boolean(sign)||(sign&&!r.str(a,32767)))return fail("invalid profile properties");
            if(wire_protocol_!=767&&wire_protocol_!=774&&!r.skip(16))return fail("unsupported login profile");
            if(wire_protocol_==767||wire_protocol_==777||wire_protocol_==774){if((wire_protocol_==767&&!r.boolean(sign))||!r.done()||!queue(3,{}))return fail("invalid legacy login profile");}
            else if(!r.byte(opt)||!r.done()||!queue(3,{})||!apply_options(opt))return fail("unsupported login profile/options");
            phase_=State::config;if(!config_hello())return false;
        }else if(id==4){uint32_t tid;std::string channel;if(!r.count(tid,0x7fffffff)||!r.str(channel,512))return fail("bad query");Bytes out;put_var(out,tid);out.push_back(0);if(!queue(2,out))return false;}
        else if(id==5)return cookie_request(b,4);
        else return fail("unknown login packet");
    }else if(phase_==State::config){
        if(id==2){const auto reason=disconnect_reason(b,false);return fail(reason.empty()?"server disconnected in configuration":("Server: "+reason).c_str());}
        if(id==1){std::string channel;if(!r.str(channel,256)||!identifier(channel)||r.left()>1024*1024)return fail("invalid configuration custom payload");}
        if(id==3){if(!b.empty()||config_finish_pending_)return fail("bad finish config");config_finish_pending_=true;if(!finish_pack_configuration())return false;}
        else if(id==4||id==5){if(b.size()!=(id==4?8u:4u)||!queue(id,b))return fail("bad config keepalive/ping");}
        else if(id==7){if(!decode_registry(b))return fail("invalid registry data");}
        else if(id==13){if(!decode_features(b))return fail("invalid enabled features");}
        else if(id==14){if(!decode_tags(b))return false;}
        else if(id==15){uint32_t n;std::string s;if(!r.count(n,4096))return fail("bad known packs");for(uint32_t i=0;i<n;i++)for(int j=0;j<3;j++)if(!r.str(s,512))return fail("bad known pack");if(!r.done()||!queue(7,Bytes{0}))return fail("bad known packs");}
        else if(id==0)return cookie_request(b,1);
        else if(id==8||id==9){if(!resource_pack(id,b))return false;}
        else if(id==11)return store_cookie(b);
        else if(id==12)return transfer_offer(b);
        else if(id==20)return offer_conduct(b);
    }else if(phase_==State::play){
        if(id==33){const auto reason=disconnect_reason(b,false);return fail(reason.empty()?"server disconnected in play":("Server: "+reason).c_str());}
        if(id==25){std::string channel;if(!r.str(channel,256)||!identifier(channel)||r.left()>1024*1024)return fail("invalid play custom payload");}
        if(id==46||id==63){if(b.size()!=(id==46?8u:4u)||!queue(id==46?28:45,b))return fail("bad play keepalive/ping");}
        else if(id==12){uint32_t n;if(!r.count(n,4096)||!r.done())return fail("bad batch size");Bytes out;fp(out,chunk_batch_rate_);if(!queue(11,out))return false;}
        else if(id==51){if(!decode_join(b)){if(phase_==State::failed)return false;return fail("invalid join/dimension");}}
        else if(id==47){if(!decode_chunk(b))return false;}
        else if(id==50){if(!decode_light_update(b))return fail("invalid light update");}
        else if(id==14){if(!decode_biome_update(b))return fail("invalid biome update");}
        else if(id==138){if(!decode_tags(b))return false;}
        else if(id==9||id==39||id==87){if(!decode_updates(id,b))return fail("invalid world update");}
        else if(id==7){if(!decode_block_entity_update(b))return fail("invalid block entity update");}
        else if(id==85){if(!decode_respawn(b))return fail("unsupported or invalid respawn");}
        else if(id==11||id==40||id==41||id==45||(id>=91&&id<=95)||id==97||id==98||id==100||id==114||id==116||id==131||id==132){if(!decode_world_metadata(id,b))return fail("invalid world metadata");}
        else if(id==121){if(!b.empty()||!decline_pending_packs()||!queue(16,{}))return fail("invalid reconfiguration");phase_=State::config;registry_mapping_={};deferred_tags_.clear();deferred_tag_bytes_=0;dimensions_.clear();dimension_name_.clear();world_metadata_={};world_clock_count_=0;registry_tags_.clear();enabled_features_.clear();++tags_revision_;joined_=false;if(on_world_reset)on_world_reset(true);}
        else if(id==67&&online_){
            uint32_t global,index;bool present=false;
            if((wire_protocol_!=767&&!r.count(global,INT32_MAX))||!r.skip(16)||!r.count(index,INT32_MAX)||!r.boolean(present)||(present&&r.left()<256))online_->chat_invalid=true;
        }
        else if(id==82||id==83){if(!resource_pack(id,b))return false;}
        else if(id==22)return cookie_request(b,21);
        else if(id==123)return store_cookie(b);
        else if(id==0&&!b.empty())return fail("bad bundle delimiter");
        else if(id==133)return transfer_offer(b);
    }else return fail("unexpected protocol packet");
    if(on_packet)on_packet(entered,id,b);
    return true;
}
bool Protocol::send_custom_payload(State phase,const std::string& channel,const Bytes& payload){
    if(phase_!=phase||(phase!=State::config&&phase!=State::play)||channel.size()>256||!identifier(channel)||payload.size()>(wire_protocol_==767?32767u:1024u*1024u))return false;
    Bytes b;if(!put_string(b,channel,256))return false;b.insert(b.end(),payload.begin(),payload.end());
    return queue(phase==State::config?2:p779::server_custom_payload,b);
}
bool Protocol::send_signed_chat(const std::string& text,uint64_t stamp){return begin_chat_sign(text,stamp,{},{});}
bool Protocol::send_signed_command(const std::string& command,const std::string& argument,const std::string& text,uint64_t stamp){
    if(command.size()<2||!valid_chat_utf8(command)||command[0]!='/'||argument.empty()||argument.size()>16||text.empty()||command.size()<=text.size()||
       command.compare(command.size()-text.size(),text.size(),text)!=0||command[command.size()-text.size()-1]!=' ')return false;
    for(unsigned char c:argument)if(c<33||c>126)return false;
    return begin_chat_sign(text,stamp,command.substr(1),argument);
}
bool Protocol::begin_chat_sign(const std::string& text,uint64_t stamp,const std::string& command,const std::string& argument){
    if(phase_!=State::play||!signed_chat_ready()||!valid_chat_utf8(text)||(command.empty()&&text[0]=='/')||!stamp||online_->chat_index>=INT32_MAX)return false;
    auto& a=*online_;ChatSignRequest779 request;request.session_uuid=a.certificate.session_uuid;request.index=a.chat_index;request.stamp=stamp;request.text=text;request.command_argument=!command.empty();
    a.pending_bits={};uint32_t checksum=1;
    for(size_t i=0;i<20;++i){size_t at=(a.seen_tail+i)%20;if(!a.visible[at])continue;
        a.pending_bits[i/8]|=uint8_t(1u<<(i%8));const auto& sig=a.seen[at];request.last_seen.push_back(sig);
        uint32_t h=1;for(auto byte:sig)h=h*31+uint32_t(int32_t(int8_t(byte)));checksum=checksum*31+h;
    }
    a.pending_checksum=uint8_t(checksum);if(!a.pending_checksum)a.pending_checksum=1;
    a.pending_offset=a.seen_offset;
    uint64_t ticket=0;if(!a.provider->request_chat_signature(a.epoch,request,ticket)||!ticket)return false;
    a.chat_request=std::move(request);a.chat_command=command;a.chat_argument=argument;a.chat_ticket=ticket;a.chat_deadline=std::chrono::steady_clock::now()+std::chrono::seconds(15);a.chat_status="Signing chat";return true;
}
void Protocol::acknowledge_chat(const ChatSignature779& sig,bool visible){
    if(!online_)return;
    auto& a=*online_;
    if(a.have_last&&a.last_signature==sig)return;
    a.have_last=true;a.last_signature=sig;a.seen[a.seen_tail]=sig;a.visible[a.seen_tail]=visible;a.seen_tail=(a.seen_tail+1)%20;++a.seen_offset;
    if(a.seen_offset>64&&!a.chat_ticket){Bytes b;put_var(b,a.seen_offset);if(queue(6,b))a.seen_offset=0;}
}
std::string Protocol::take_chat_status(){if(!online_)return {};std::string out;out.swap(online_->chat_status);return out;}
bool Protocol::send_play_packet(uint32_t id,const Bytes& b){return phase_==State::play&&queue(id,b);}
bool Protocol::send_rotation(float yaw,float pitch,bool grounded,bool collision){
    if(!std::isfinite(yaw)||!std::isfinite(pitch))return false;
    Bytes b;fp(b,yaw);fp(b,pitch);b.push_back(uint8_t(grounded)|(wire_protocol_==767?0:uint8_t(collision)<<1));return send_play_packet(32,b);
}
bool Protocol::send_move(double x,double y,double z,float yaw,float pitch,bool grounded,bool collision){
    if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||!std::isfinite(yaw)||!std::isfinite(pitch)||std::abs(x)>3e7||std::abs(z)>3e7)return false;
    Bytes b;fp(b,x);fp(b,y);fp(b,z);fp(b,yaw);fp(b,pitch);b.push_back(uint8_t(grounded)|(wire_protocol_==767?0:uint8_t(collision)<<1));return send_play_packet(p779::server_move,b);
}
bool Protocol::send_teleport_confirm(uint32_t id,double x,double y,double z,float yaw,float pitch){
    if(id>0x7fffffff||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||!std::isfinite(yaw)||!std::isfinite(pitch)||std::abs(x)>3e7||std::abs(z)>3e7)return false;
    Bytes b;put_var(b,id);if(wire_protocol_!=767&&wire_protocol_!=774){fp(b,x);fp(b,y);fp(b,z);fp(b,yaw);fp(b,pitch);}
    return send_play_packet(p779::server_teleport,b);
}
bool Protocol::send_player_loaded(){return wire_protocol_==767?phase_==State::play&&joined_:send_play_packet(p779::server_loaded,{});}
bool Protocol::send_tick_end(){return wire_protocol_==767?phase_==State::play&&joined_:send_play_packet(13,{});}
bool Protocol::send_player_input(bool f,bool b,bool l,bool r,bool j,bool s,bool sprint,bool riding){
    if(wire_protocol_==767){
        if(!joined_||!world_metadata_.local_entity_known)return false;
        const auto cmd=[&](uint32_t ordinal){Bytes out;put_var(out,uint32_t(world_metadata_.local_entity_id));put_var(out,ordinal);put_var(out,0);return send_play_packet(42,out);};
        if(s!=legacy_sneak_){if(!cmd(s?0:1))return false;legacy_sneak_=s;}
        if(sprint!=legacy_sprint_){if(!cmd(sprint?3:4))return false;legacy_sprint_=sprint;}
        if(!riding)return true;
        Bytes out;fp(out,float(int(l)-int(r)));fp(out,float(int(f)-int(b)));out.push_back(uint8_t(j)|(uint8_t(s)<<1));return send_play_packet(43,out);
    }
    return send_play_packet(43,Bytes{uint8_t(unsigned(f)|(unsigned(b)<<1)|(unsigned(l)<<2)|(unsigned(r)<<3)|(unsigned(j)<<4)|(unsigned(s)<<5)|(unsigned(sprint)<<6))});}
SocketSession::~SocketSession(){close();}
void SocketSession::close(){if(fd_>=0){::close(fd_);fd_=-1;}pending_.clear();sent_=0;local_transport_=false;online_transport_=false;fixture_host_.clear();fixture_port_=0;dialed_host_.clear();dialed_port_=0;}
bool SocketSession::connect_local(uint16_t port,int timeout_ms){if(!connect("127.0.0.1",port,timeout_ms))return false;local_transport_=true;fixture_host_="127.0.0.1";fixture_port_=port;return true;}
bool SocketSession::connect_fixture(const Protocol& status,int timeout_ms){
    if(!status.verified_fixture()){close();error_="verified synthetic fixture required";return false;}
    if(!connect(status.endpoint_host_,status.endpoint_port_,timeout_ms))return false;
    local_transport_=true;fixture_host_=status.endpoint_host_;fixture_port_=status.endpoint_port_;return true;
}
bool SocketSession::connect_online(Protocol& protocol,int timeout_ms,const std::string& tcp_host,uint16_t tcp_port){
    if(!protocol.online_session()||protocol.state()!=State::login||!protocol.poll_online_join()){
        close();error_="approved online profile required";return false;
    }
    if((tcp_host.empty())!=(tcp_port==0)){error_="invalid resolved endpoint";return false;}
    if(!connect(tcp_host.empty()?protocol.endpoint_host_:tcp_host,tcp_port?tcp_port:protocol.endpoint_port_,timeout_ms))return false;
    return activate_online(protocol);
}
bool SocketSession::adopt_connected(SocketSession& source,const std::string& host,uint16_t port){
    if(&source==this||!port||source.fd_<0||source.local_transport_||source.online_transport_||!source.pending_.empty()||
       source.dialed_host_!=host||source.dialed_port_!=port)return false;
    close();fd_=source.fd_;source.fd_=-1;dialed_host_=std::move(source.dialed_host_);dialed_port_=source.dialed_port_;
    source.close();received_=sent_bytes_=0;error_.clear();return true;
}
bool SocketSession::activate_online(Protocol& protocol){
    if(fd_<0||local_transport_||online_transport_||!protocol.online_session()||protocol.state()!=State::login||!protocol.poll_online_join()){
        close();error_="approved online profile required";return false;
    }
    online_transport_=true;fixture_host_=protocol.endpoint_host_;fixture_port_=protocol.endpoint_port_;
    online_phase_=State::login;online_pack_pending_=false;online_pack_revision_=0;online_conduct_revision_=0;online_phase_start_=online_last_receive_=std::chrono::steady_clock::now();return true;
}
bool SocketSession::connect(const std::string& host,uint16_t port,int timeout_ms,const std::atomic<bool>* cancel){
    close();error_.clear();received_=sent_bytes_=0;if(host.empty()||host.size()>255||!port||timeout_ms<=0||timeout_ms>10000){error_="invalid endpoint";return false;}
    if(cancel&&cancel->load(std::memory_order_acquire)){error_="Connection cancelled";return false;}
    addrinfo hints{};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;addrinfo* addresses=nullptr;
    auto service=std::to_string(port);int rc=getaddrinfo(host.c_str(),service.c_str(),&hints,&addresses);
    if(rc||!addresses){error_="host resolution failed";return false;}
    if(cancel&&cancel->load(std::memory_order_acquire)){freeaddrinfo(addresses);error_="Connection cancelled";return false;}
    // Attempt only the first resolved address, so total TCP timeout stays bounded.
    int fd=socket(addresses->ai_family,addresses->ai_socktype,addresses->ai_protocol);
    if(fd<0){freeaddrinfo(addresses);error_="socket failed";return false;}
    if(fcntl(fd,F_SETFL,O_NONBLOCK)<0){freeaddrinfo(addresses);::close(fd);error_="nonblocking setup failed";return false;}
    const auto expected=*reinterpret_cast<const sockaddr_in*>(addresses->ai_addr);
    rc=::connect(fd,addresses->ai_addr,addresses->ai_addrlen);
    const int connect_error=rc?errno:0;
    freeaddrinfo(addresses);
    auto fail_connect=[&](const std::string& stage,int result,int err) {
        error_=stage+" rc="+std::to_string(result)+" errno="+std::to_string(err);
        ::close(fd);return false;
    };
    if(rc!=0&&connect_error!=EINPROGRESS&&connect_error!=EWOULDBLOCK&&connect_error!=EALREADY&&connect_error!=EINTR)
        return fail_connect("connect failed",rc,connect_error);
    if(rc!=0) {
        using Clock=std::chrono::steady_clock;
        const auto deadline=Clock::now()+std::chrono::milliseconds(timeout_ms);
        for(;;) {
            const auto left=std::chrono::duration_cast<std::chrono::milliseconds>(deadline-Clock::now()).count();
            if(left<=0)return fail_connect("TCP connect timeout",0,0);
            if(cancel&&cancel->load(std::memory_order_acquire))return fail_connect("Connection cancelled",0,0);
            pollfd ready{fd,POLLOUT,0};
            const int polled=poll(&ready,1,static_cast<int>(cancel?std::min<decltype(left)>(left,100):left));
            const int poll_error=polled<0?errno:0;
            if(polled<0&&poll_error==EINTR)continue;
            if(!polled&&cancel)continue;
            if(polled<=0)return fail_connect(polled==0?"TCP connect timeout":"TCP poll failed",polled,poll_error);
            if(ready.revents&POLLNVAL)return fail_connect("TCP poll invalid socket",ready.revents,0);
            // Confirm actual connection and endpoint. SO_ERROR values/availability
            // differ between SOC and host stacks; don't reject an established peer
            // solely because a socket option is unavailable.
            sockaddr_in peer{};socklen_t n=sizeof(peer);
            const int peer_rc=getpeername(fd,reinterpret_cast<sockaddr*>(&peer),&n);
            const int peer_error=peer_rc?errno:0;
            if(peer_rc==0&&n>=sizeof(sockaddr_in)&&peer.sin_family==AF_INET&&
               peer.sin_addr.s_addr==expected.sin_addr.s_addr&&peer.sin_port==expected.sin_port)break;
            if(peer_rc==0)return fail_connect("TCP peer endpoint mismatch",int(n),0);
            int err=0;socklen_t sz=sizeof(err);
            const int option_rc=getsockopt(fd,SOL_SOCKET,SO_ERROR,&err,&sz);
            const int option_error=option_rc?errno:0;
            error_="TCP peer unconfirmed events="+std::to_string(ready.revents)+
                " peer="+std::to_string(peer_rc)+"/"+std::to_string(peer_error)+
                " SO_ERROR="+std::to_string(option_rc)+"/"+std::to_string(option_error)+"/"+std::to_string(err);
            ::close(fd);return false;
        }
    }
    if(cancel&&cancel->load(std::memory_order_acquire))return fail_connect("Connection cancelled",0,0);
    fd_=fd;dialed_host_=host;dialed_port_=port;return true;
}
bool SocketSession::pump(Protocol& protocol){
    if(fd_<0)return false;
    if(protocol.state()==State::status&&!protocol.finish_status_timeout()){error_=protocol.error();close();return false;}
    if(protocol.state()!=State::status&&protocol.state()!=State::status_done){
        const bool endpoint_matches=protocol.endpoint_port_==fixture_port_&&
            (protocol.endpoint_host_==fixture_host_||(local_transport_&&fixture_host_=="127.0.0.1"&&protocol.endpoint_host_=="localhost"));
        if(!endpoint_matches||(!((local_transport_&&protocol.fixture_session_&&!protocol.online_session())||
             (online_transport_&&protocol.online_session()&&!protocol.fixture_session_)))){error_="matched authorized session transport required";close();return false;}
        if(online_transport_&&protocol.waiting_online_join()){
            // A server awaiting the key response must not send further bytes.
            // Non-consuming one-byte peek detects EOF/half-close even when
            // POLLHUP is not surfaced by the native socket backend.
            uint8_t ignored=0;auto k=recv(fd_,&ignored,1,MSG_PEEK|MSG_DONTWAIT);
            if(k>=0||(errno!=EAGAIN&&errno!=EWOULDBLOCK&&errno!=EINTR)){
                error_=k==0?"peer closed during session authorization":k>0?"unexpected data during session authorization":"authorization socket failed";
                protocol.close();close();return false;
            }
        }
        if(!protocol.poll_online_join()){error_=protocol.error();close();return false;}
        if(online_transport_){
            auto now=std::chrono::steady_clock::now();
            if(protocol.state()!=online_phase_){online_phase_=protocol.state();online_phase_start_=now;}
            // Explicit connect is the only reconnect path. Bound stalled login,
            // config and Join, and established sessions without server traffic.
            const auto packs=protocol.pending_packs();
            const bool pack_pending=!packs.empty();
            const uint64_t revision=pack_pending?packs.front().ticket.revision:0;
            const auto conduct_revision=protocol.pending_conduct().revision;
            const bool consent_pending=pack_pending||conduct_revision!=0;
            if(online_pack_pending_!=pack_pending||online_pack_revision_!=revision||online_conduct_revision_!=conduct_revision){online_phase_start_=now;if(!consent_pending)online_last_receive_=now;}
            online_conduct_revision_=conduct_revision;
            online_pack_pending_=pack_pending;online_pack_revision_=revision;
            // Keep processing server keepalives while consent/download is open.
            // Some servers send no other traffic until the pack response; do
            // not expire their ordinary 90s receive watchdog during consent.
            if((!protocol.dimension_joined()&&now-online_phase_start_>=std::chrono::seconds(consent_pending?240:60))||
               (!consent_pending&&now-online_last_receive_>=std::chrono::seconds(90))||
               (consent_pending&&now-online_phase_start_>=std::chrono::seconds(240))){
                error_="online connection timed out";protocol.close();close();return false;
            }
        }
        if(protocol.waiting_online_join())return true;
    }
    // Keep unsent bytes in exact wire order. On AGAIN or partial send,
    // return without consuming new inbound packets; the next pump retries
    // the same suffix. Never require a new UI frame to send a just-decoded
    // mandatory ACK when the socket can already accept it.
    auto collect=[&](){
        auto more=protocol.take_outbound();
        if(more.size()>buffer_limit-(pending_.size()-sent_)){error_="socket queue limit";close();return false;}
        if(sent_){pending_.erase(pending_.begin(),pending_.begin()+sent_);sent_=0;}
        pending_.insert(pending_.end(),more.begin(),more.end());return true;
    };
    auto write_once=[&](){
        if(pending_.empty())return true;
#ifdef MSG_NOSIGNAL
        constexpr int sendflags=MSG_NOSIGNAL;
#else
        constexpr int sendflags=0;
#endif
        auto k=send(fd_,pending_.data()+sent_,pending_.size()-sent_,sendflags);
        if(k>0){sent_+=size_t(k);sent_bytes_+=size_t(k);}
        else if(k<0&&errno!=EAGAIN&&errno!=EWOULDBLOCK&&errno!=EINTR){error_="send failed";close();return false;}
        return true;
    };
    if(!collect()||!write_once())return false;
    if(queued_send_bytes())return true;
    // At most one extra nonblocking send attempt after any decode in this
    // pump. Leave subsequent packet/receipt work to the next owner update.
    auto after_decode=[&](){
        if(!collect())return -1;
        if(!queued_send_bytes())return 0;
        return write_once()?1:-1;
    };
    size_t remaining=8,processed=0;
    const size_t before_sections=protocol.sections_received();
    if(!protocol.feed_bounded(nullptr,0,remaining,processed,true)){error_=protocol.error();close();return false;}
    remaining-=processed;
    int response=after_decode();if(response<0)return false;if(response>0||protocol.waiting_online_join())return true;
    if(protocol.sections_received()!=before_sections)return true;
    if(protocol.state()==State::status_done){close();return true;}
    uint8_t data[8192];
    for(int i=0;i<8&&remaining;i++){
        auto k=recv(fd_,data,sizeof(data),0);
        if(k>0){
            received_+=size_t(k);if(online_transport_)online_last_receive_=std::chrono::steady_clock::now();
            if(!protocol.feed_bounded(data,size_t(k),remaining,processed,true)){error_=protocol.error();close();return false;}
            remaining-=processed;
            response=after_decode();if(response<0)return false;if(response>0||protocol.waiting_online_join())return true;
            if(protocol.sections_received()!=before_sections)return true;
            if(protocol.state()==State::status_done){close();return true;}
        }
        else if(k==0){if(protocol.state()==State::status&&protocol.status_wait_pong_){protocol.phase_=State::status_done;close();return true;}error_="peer closed";close();return false;}
        else if(errno!=EAGAIN&&errno!=EWOULDBLOCK&&errno!=EINTR){error_="receive failed";close();return false;}
        else break;
    }
    return true;
}
}
