#include "chat_utf8.hpp"
#include "auth_minecraft.hpp"
#include "auth_native_utc.hpp"
#include "auth_panel.hpp"
#include "online_join779.hpp"
#include "auth_trust.hpp"
#include <cstring>
#include <new>
#include <ctime>
#if defined(VOXELLINK_MC_LOCAL_FIXTURE) && defined(__3DS__)
#error Never build synthetic authentication endpoints for hardware.
#endif
#if defined(VOXELLINK_MC_AUTH) || defined(VOXELLINK_MC_LOCAL_FIXTURE)
#ifdef __3DS__
#include <sys/select.h>
#endif
#include <curl/curl.h>
#include <algorithm>
#include <cstdio>
#include <limits>
#ifdef __3DS__
#include <3ds.h>
#include "account_save.hpp"
#include <mbedtls/pk.h>
#include <mbedtls/sha256.h>
#else
#include <openssl/pem.h>
#include <openssl/rand.h>
#include <openssl/evp.h>
#endif
#endif
namespace mc {namespace {
void wipe(void* ptr,size_t n)noexcept{volatile unsigned char* p=static_cast<volatile unsigned char*>(ptr);while(n--)*p++=0;}
constexpr size_t secret_capacity=16384;
struct Secret {
    std::array<char,secret_capacity> bytes{};size_t len=0;
    ~Secret(){clear();}
    void clear(){wipe(bytes.data(),bytes.size());len=0;}
    std::string_view view()const{return {bytes.data(),len};}
    bool set(std::string_view value){
        if(value.empty()||value.size()>=bytes.size())return false;
        for(unsigned char c:value)if(c<33||c>126||c=='\\'||c=='"')return false;
        clear();std::memcpy(bytes.data(),value.data(),value.size());len=value.size();return true;
    }
};
#if defined(VOXELLINK_MC_AUTH) || defined(VOXELLINK_MC_LOCAL_FIXTURE)
#ifdef VOXELLINK_MC_LOCAL_FIXTURE
constexpr std::string_view configured_id="f1c71000-dead-beef-ffff-000000000001";
#elif defined(VOXELLINK_MS_CLIENT_ID)
constexpr std::string_view configured_id=VOXELLINK_MS_CLIENT_ID;
#else
constexpr std::string_view configured_id="";
#endif
// Bounded view-only JSON tree. Credentials never copied into general strings.
// Supports nested arrays/objects, rejects duplicate keys, trailing bytes, bad
// escapes and depth/record overflow. Selected security strings must be plain.
class Json {
public:
    enum class Kind:uint8_t{object,array,string,number,literal};
    struct Node{std::string_view key,value;Kind kind=Kind::literal;int first=-1,next=-1;};
    static constexpr int bad=-1;
private:
    std::array<Node,1024> nodes_{};size_t count_=0,pos_=0;std::string_view text_;
    void ws(){while(pos_<text_.size()&&(text_[pos_]==' '||text_[pos_]=='\n'||text_[pos_]=='\r'||text_[pos_]=='\t'))++pos_;}
    bool take(char c){ws();if(pos_<text_.size()&&text_[pos_]==c){++pos_;return true;}return false;}
    static bool hex(char c){return(c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F');}
    bool quote(std::string_view& out){
        if(!take('"'))return false;
        size_t start=pos_;
        while(pos_<text_.size()){
            unsigned char c=text_[pos_++];if(c=='"'){out=text_.substr(start,pos_-start-1);return true;}if(c<32)return false;
            if(c=='\\'){if(pos_==text_.size())return false;c=text_[pos_++];if(c=='u'){for(int i=0;i<4;++i)if(pos_==text_.size()||!hex(text_[pos_++]))return false;}
                else if(c!='"'&&c!='\\'&&c!='/'&&c!='b'&&c!='f'&&c!='n'&&c!='r'&&c!='t')return false;}
        }return false;
    }
    bool number(std::string_view& out){ws();const size_t start=pos_;if(pos_<text_.size()&&text_[pos_]=='-')++pos_;auto digits=[&](){auto a=pos_;while(pos_<text_.size()&&text_[pos_]>='0'&&text_[pos_]<='9')++pos_;return pos_!=a;};
        if(pos_==text_.size())return false;
        if(text_[pos_]=='0')++pos_;else if(!digits())return false;
        if(pos_<text_.size()&&text_[pos_]=='.'){++pos_;if(!digits())return false;}
        if(pos_<text_.size()&&(text_[pos_]=='e'||text_[pos_]=='E')){++pos_;if(pos_<text_.size()&&(text_[pos_]=='+'||text_[pos_]=='-'))++pos_;if(!digits())return false;}
        out=text_.substr(start,pos_-start);return out.size()<=64;}
    int parse_value(std::string_view key,unsigned depth){
        ws();if(depth>16||pos_==text_.size()||count_>=nodes_.size())return bad;
        const int index=int(count_++);auto& n=nodes_[size_t(index)];n={};n.key=key;char c=text_[pos_];
        if(c=='{'||c=='['){++pos_;const bool object=c=='{';n.kind=object?Kind::object:Kind::array;const char end=object?'}':']';if(take(end))return index;int previous=bad;
            do{std::string_view child_key;if(object){if(!quote(child_key)||child_key.empty()||child_key.size()>128||child_key.find('\\')!=std::string_view::npos||!take(':'))return bad;for(int e=n.first;e!=bad;e=nodes_[size_t(e)].next)if(nodes_[size_t(e)].key==child_key)return bad;}
                const int child=parse_value(child_key,depth+1);if(child==bad)return bad;if(previous==bad)n.first=child;else nodes_[size_t(previous)].next=child;previous=child;
                if(take(end))return index;
            }while(take(','));return bad;}
        if(c=='"'){n.kind=Kind::string;return quote(n.value)?index:bad;}
        if(c=='-'||(c>='0'&&c<='9')){n.kind=Kind::number;return number(n.value)?index:bad;}
        for(auto literal:{std::string_view("true"),std::string_view("false"),std::string_view("null")})if(text_.substr(pos_,literal.size())==literal){pos_+=literal.size();n.kind=Kind::literal;n.value=literal;return index;}
        return bad;
    }
public:
    bool parse(std::string_view text){text_=text;count_=pos_=0;int root=parse_value({},0);ws();return root==0&&pos_==text.size()&&nodes_[0].kind==Kind::object;}
    int get(int obj,std::string_view key)const{if(obj<0||nodes_[size_t(obj)].kind!=Kind::object)return bad;for(int n=nodes_[size_t(obj)].first;n!=bad;n=nodes_[size_t(n)].next)if(nodes_[size_t(n)].key==key)return n;return bad;}
    int first(int arr)const{return arr>=0&&nodes_[size_t(arr)].kind==Kind::array?nodes_[size_t(arr)].first:bad;}
    int next(int n)const{return n>=0?nodes_[size_t(n)].next:bad;}
    bool array(int n)const{return n>=0&&nodes_[size_t(n)].kind==Kind::array;}
    std::string_view str(int obj,std::string_view key)const{int e=get(obj,key);if(e<0)return {};auto& n=nodes_[size_t(e)];return n.kind==Kind::string&&n.value.find('\\')==std::string_view::npos?n.value:std::string_view{};}
    std::string_view raw_string(int obj,std::string_view key)const{int e=get(obj,key);return e>=0&&nodes_[size_t(e)].kind==Kind::string?nodes_[size_t(e)].value:std::string_view{};}
    uint32_t uint_node(int e)const{if(e<0)return 0;auto& n=nodes_[size_t(e)];if(n.kind!=Kind::number||n.value.empty()||n.value.size()>10)return 0;uint32_t x=0;for(char c:n.value){if(c<'0'||c>'9'||x>(UINT32_MAX-uint32_t(c-'0'))/10)return 0;x=x*10+uint32_t(c-'0');}return x;}
    uint32_t uint(int obj,std::string_view key)const{return uint_node(get(obj,key));}
};
uint32_t aadsts(const Json& j){
    int a=j.get(0,"error_codes");unsigned count=0;
    for(int e=j.first(a);e>=0&&count<8;e=j.next(e),++count){
        const auto n=j.uint_node(e);
        switch(n){case 500011:case 50020:case 65001:case 65004:case 700011:case 700016:case 7000218:case 700025:case 70011:case 70012:case 70016:case 70019:case 70020:case 7000215:case 7000222:case 90002:case 50194:return n;default:break;}
    }return 0;
}
struct Buffer {
    std::array<char,65536> bytes{};size_t len=0;
    ~Buffer(){wipe(bytes.data(),bytes.size());}
    bool put(std::string_view s){if(s.size()>bytes.size()-len)return false;std::memcpy(bytes.data()+len,s.data(),s.size());len+=s.size();return true;}
    bool form(std::string_view value){constexpr char hex[]="0123456789ABCDEF";for(unsigned char c:value){if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~'){char t=char(c);if(!put({&t,1}))return false;}else{const char t[3]={'%',hex[c>>4],hex[c&15]};if(!put({t,3}))return false;}}return true;}
    std::string_view view()const{return {bytes.data(),len};}
};
// These fields use ASCII. Accept JSON's equivalent escaped forms without
// copying private key text into untracked temporary strings.
struct CertificateText {
    std::array<unsigned char,16384> bytes{};
    size_t len=0;
    ~CertificateText(){wipe(bytes.data(),bytes.size());}
    std::string_view view()const{return {reinterpret_cast<const char*>(bytes.data()),len};}
};
bool decode_certificate_text(std::string_view value,CertificateText& out){
    if(value.empty())return false;
    auto hex=[](char c){
        if(c>='0'&&c<='9')return c-'0';
        if(c>='a'&&c<='f')return c-'a'+10;
        if(c>='A'&&c<='F')return c-'A'+10;
        return -1;
    };
    for(size_t i=0;i<value.size();++i){
        unsigned int c=static_cast<unsigned char>(value[i]);
        if(c=='\\'){
            if(++i==value.size())return false;
            c=static_cast<unsigned char>(value[i]);
            if(c=='n')c='\n';
            else if(c=='r')c='\r';
            else if(c=='u'){
                if(value.size()-i<=4)return false;
                c=0;
                for(int digit=0;digit<4;++digit){
                    const int part=hex(value[++i]);
                    if(part<0)return false;
                    c=c*16+unsigned(part);
                }
            }else if(c!='/')return false;
        }
        if((c!='\n'&&c!='\r'&&(c<32||c>126))||out.len>=out.bytes.size()-1)return false;
        out.bytes[out.len++]=static_cast<unsigned char>(c);
    }
    return out.len!=0;
}
// Certificate timestamps use UTC or a numeric ISO-8601 offset.
bool iso_ms(std::string_view v,uint64_t& result){
    if(v.size()<20||v.size()>35||v[4]!='-'||v[7]!='-'||v[10]!='T'||v[13]!=':'||v[16]!=':')return false;
    auto number=[&](size_t p,size_t n){
        int value=0;
        for(size_t i=0;i<n;++i){
            const char c=v[p+i];
            if(c<'0'||c>'9')return -1;
            value=value*10+c-'0';
        }
        return value;
    };
    const int y=number(0,4),m=number(5,2),d=number(8,2),h=number(11,2),mi=number(14,2),s=number(17,2);
    if(y<2024||y>2099||m<1||m>12||d<1||h<0||h>23||mi<0||mi>59||s<0||s>59)return false;
    auto leap=[](int a){return a%4==0&&(a%100!=0||a%400==0);};
    constexpr int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(d>days[m-1]+(m==2&&leap(y)))return false;

    size_t pos=19;
    int64_t fraction=0;
    if(v[pos]=='.'){
        const size_t start=++pos;
        while(pos<v.size()&&v[pos]>='0'&&v[pos]<='9'){
            if(pos-start>=9)return false;
            if(pos-start<3)fraction=fraction*10+(v[pos]-'0');
            ++pos;
        }
        if(pos==start)return false;
        for(size_t digits=pos-start;digits<3;++digits)fraction*=10;
    }
    int offset=0;
    if(pos+1==v.size()&&v[pos]=='Z'){
        offset=0;
    }else{
        if(pos+6!=v.size()||(v[pos]!='+'&&v[pos]!='-')||v[pos+3]!=':')return false;
        const int hours=number(pos+1,2),minutes=number(pos+4,2);
        if(hours<0||hours>18||minutes<0||minutes>59||(hours==18&&minutes))return false;
        offset=(hours*60+minutes)*60*(v[pos]=='-'?-1:1);
    }
    int64_t count=0;
    for(int a=1970;a<y;++a)count+=365+leap(a);
    for(int a=1;a<m;++a)count+=days[a-1]+(a==2&&leap(y));
    count+=d-1;
    result=uint64_t((count*86400+h*3600+mi*60+s-offset)*1000+fraction);
    return true;
}
bool decode_base64(std::string_view s,std::vector<uint8_t>& out){
    if(s.empty()||s.size()>4096||s.size()%4)return false;
    auto digit=[](char c){if(c>='A'&&c<='Z')return int(c-'A');if(c>='a'&&c<='z')return int(c-'a'+26);if(c>='0'&&c<='9')return int(c-'0'+52);if(c=='+')return 62;if(c=='/')return 63;return -1;};
    auto& v=out;v.clear();v.reserve(s.size()/4*3);
    for(size_t i=0;i<s.size();i+=4){int a=digit(s[i]),b=digit(s[i+1]),c=digit(s[i+2]),d=digit(s[i+3]);if(a<0||b<0)return false;v.push_back(uint8_t(a<<2|b>>4));if(c<0){if(i+4!=s.size()||s[i+2]!='='||s[i+3]!='='||(b&15))return false;break;}v.push_back(uint8_t(b<<4|c>>2));if(d<0){if(i+4!=s.size()||s[i+3]!='='||(c&3))return false;break;}v.push_back(uint8_t(c<<6|d));}
    if(v.empty()||v.size()>4096)return false;
    return true;
}
struct CertificateDer {
    std::vector<uint8_t> bytes;
    ~CertificateDer(){if(!bytes.empty())wipe(bytes.data(),bytes.size());}
};
bool decode_key_der(std::string_view text,bool private_key,CertificateDer& out){
    const std::string_view label=private_key?"PRIVATE KEY":"PUBLIC KEY";
    if(text.substr(0,11)!="-----BEGIN ")return false;
    const auto header=text.find_first_of("\r\n");
    if(header==std::string_view::npos)return false;
    auto type=text.substr(11,header-11);
    if(type.size()<5||type.substr(type.size()-5)!="-----")return false;
    type.remove_suffix(5);
    if(type.substr(0,4)=="RSA ")type.remove_prefix(4);
    if(type!=label)return false;
    const auto marker=text.find("-----END ",header);
    if(marker==std::string_view::npos)return false;
    auto end=text.substr(marker+9);
    while(!end.empty()&&(end.back()=='\r'||end.back()=='\n'))end.remove_suffix(1);
    if(end!=text.substr(11,header-11))return false;

    CertificateText encoded;
    for(char c:text.substr(header,marker-header)){
        if(c=='\r'||c=='\n')continue;
        if(encoded.len>=4096)return false;
        encoded.bytes[encoded.len++]=static_cast<unsigned char>(c);
    }
    return decode_base64(encoded.view(),out.bytes);
}
bool keypair_der(const CertificateDer& prv,const CertificateDer& pub,std::vector<uint8_t>& der){
#ifdef __3DS__
    mbedtls_pk_context private_key,public_key;
    mbedtls_pk_init(&private_key);
    mbedtls_pk_init(&public_key);
    bool ok=mbedtls_pk_parse_key(&private_key,prv.bytes.data(),prv.bytes.size(),nullptr,0)==0&&
        mbedtls_pk_parse_public_key(&public_key,pub.bytes.data(),pub.bytes.size())==0&&
        mbedtls_pk_can_do(&private_key,MBEDTLS_PK_RSA)&&mbedtls_pk_can_do(&public_key,MBEDTLS_PK_RSA)&&
        mbedtls_pk_get_bitlen(&private_key)==2048&&mbedtls_pk_get_bitlen(&public_key)==2048&&
        mbedtls_pk_check_pair(&public_key,&private_key)==0;
    std::array<unsigned char,1024> buf{};
    const int size=ok?mbedtls_pk_write_pubkey_der(&public_key,buf.data(),buf.size()):-1;
    ok=size>0&&size_t(size)<=buf.size();
    if(ok)der.assign(buf.end()-size,buf.end());
    mbedtls_pk_free(&private_key);
    mbedtls_pk_free(&public_key);
    return ok;
#else
    const auto* private_data=prv.bytes.data();
    const auto* public_data=pub.bytes.data();
    EVP_PKEY* private_key=d2i_AutoPrivateKey(nullptr,&private_data,long(prv.bytes.size()));
    EVP_PKEY* public_key=d2i_PUBKEY(nullptr,&public_data,long(pub.bytes.size()));
    if(!public_key){
        public_data=pub.bytes.data();
        public_key=d2i_PublicKey(EVP_PKEY_RSA,nullptr,&public_data,long(pub.bytes.size()));
    }
    bool ok=private_key&&public_key&&private_data==prv.bytes.data()+prv.bytes.size()&&
        public_data==pub.bytes.data()+pub.bytes.size()&&
        EVP_PKEY_base_id(private_key)==EVP_PKEY_RSA&&EVP_PKEY_base_id(public_key)==EVP_PKEY_RSA&&
        EVP_PKEY_bits(private_key)==2048&&EVP_PKEY_bits(public_key)==2048&&
        EVP_PKEY_eq(private_key,public_key)==1;
    EVP_PKEY_CTX* ctx=private_key?EVP_PKEY_CTX_new(private_key,nullptr):nullptr;
    ok=ok&&ctx&&EVP_PKEY_private_check(ctx)==1;
    const int size=ok?i2d_PUBKEY(public_key,nullptr):-1;
    ok=size>0&&size<=1024;
    if(ok){
        der.resize(size_t(size));
        unsigned char* out=der.data();
        ok=i2d_PUBKEY(public_key,&out)==size;
    }
    EVP_PKEY_CTX_free(ctx);
    EVP_PKEY_free(private_key);
    EVP_PKEY_free(public_key);
    return ok;
#endif
}
bool random_session(std::array<uint8_t,16>& uuid){
#ifdef __3DS__
    if(R_FAILED(PS_GenerateRandomBytes(uuid.data(),uuid.size())))return false;
#else
    if(RAND_bytes(uuid.data(),int(uuid.size()))!=1)return false;
#endif
    uuid[6]=uint8_t((uuid[6]&15)|0x40);uuid[8]=uint8_t((uuid[8]&63)|0x80);return true;
}
size_t accept(char* data,size_t n,size_t m,void* context){if(n&&m>std::numeric_limits<size_t>::max()/n)return 0;const size_t count=n*m;return static_cast<Buffer*>(context)->put({data,count})?count:0;}
bool clock_ok(){auto now=std::time(nullptr);if(!auth_wall_clock_plausible(int64_t(now)))return false;
#ifdef __3DS__
 return auth_native_utc_valid(int64_t(now));
#else
 return true;
#endif
}
struct Result{AuthReply reply{};long http=0;bool json=false;};
Result https(const char* url,const char* ca,Buffer& body,Buffer& response,bool post,bool form,bool xbox,const Secret* bearer){
    Result result;CURL* easy=curl_easy_init();if(!easy)return result;
    curl_slist* headers=nullptr;
    auto header=[&](const char* value){auto* h=curl_slist_append(headers,value);if(!h)return false;headers=h;return true;};
    bool ready=header("Accept: application/json")&&(!post||header(form?"Content-Type: application/x-www-form-urlencoded":"Content-Type: application/json"))&&(!xbox||header("x-xbl-contract-version: 1"));
    // Avoid logs, redirects, proxy or any credential forwarding. The header
    // copy is securely erased before free; libcurl internal buffers are valid
    // only within the request lifetime (no persistent connection/cache).
    if(bearer){std::unique_ptr<Buffer> auth(new(std::nothrow) Buffer);ready=ready&&auth&&auth->put("Authorization: Bearer ")&&auth->put(bearer->view())&&auth->put(std::string_view("\0",1))&&header(auth->bytes.data());}
    ready=ready&&curl_easy_setopt(easy,CURLOPT_URL,url)==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_PROTOCOLS_STR,"https")==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_PROXY,"")==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_FOLLOWLOCATION,0L)==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_SSL_VERIFYPEER,1L)==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_SSL_VERIFYHOST,2L)==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_SSLVERSION,CURL_SSLVERSION_TLSv1_2)==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_CAINFO,ca)==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_HTTPHEADER,headers)==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_NOSIGNAL,1L)==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_CONNECTTIMEOUT_MS,4000L)==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_TIMEOUT_MS,10000L)==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_WRITEFUNCTION,accept)==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_WRITEDATA,&response)==CURLE_OK;
    if(post)ready=ready&&curl_easy_setopt(easy,CURLOPT_POST,1L)==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_POSTFIELDS,body.bytes.data())==CURLE_OK&&curl_easy_setopt(easy,CURLOPT_POSTFIELDSIZE,long(body.len))==CURLE_OK;
    if(ready){auto r=curl_easy_perform(easy);if(r==CURLE_OK){result.reply.security=AuthSecurity::verified_https;
        if(curl_easy_getinfo(easy,CURLINFO_RESPONSE_CODE,&result.http)!=CURLE_OK)result.http=0;
        if(result.http!=204){char* mime=nullptr;
            if(curl_easy_getinfo(easy,CURLINFO_CONTENT_TYPE,&mime)==CURLE_OK&&mime){
                const std::string_view type(mime);const auto base=type.substr(0,type.find(';'));
                result.json=base=="application/json"||(result.http>=400&&base=="application/problem+json");
            }
        }
    }else if(r==CURLE_PEER_FAILED_VERIFICATION||r==CURLE_SSL_CONNECT_ERROR||r==CURLE_SSL_CACERT_BADFILE){result.reply.security=AuthSecurity::rejected;result.reply.detail=AuthDetail::tls;}
    else if(r==CURLE_OPERATION_TIMEDOUT||r==CURLE_COULDNT_CONNECT||r==CURLE_COULDNT_RESOLVE_HOST||r==CURLE_RECV_ERROR||r==CURLE_SEND_ERROR){result.reply.code=AuthReplyCode::temporary;result.reply.detail=AuthDetail::network;}}
    curl_easy_cleanup(easy);for(auto* p=headers;p;p=p->next)if(p->data)wipe(p->data,std::strlen(p->data));curl_slist_free_all(headers);return result;
}
// Official Microsoft / Xbox endpoints; Mojang discovery confirms Xbox login
// and game session join. Ownership/profile candidate uses approved service host
// and strictly verified successful bearer-bound response, no external token.
const char* endpoint(AuthStep step){switch(step){
case AuthStep::device_start:return "https://login.microsoftonline.com/consumers/oauth2/v2.0/devicecode";
case AuthStep::device_poll:case AuthStep::microsoft_refresh:return "https://login.microsoftonline.com/consumers/oauth2/v2.0/token";
case AuthStep::xbox_user:return "https://user.auth.xboxlive.com/user/authenticate";
case AuthStep::xbox_service:return "https://xsts.auth.xboxlive.com/xsts/authorize";
case AuthStep::minecraft_token:return "https://api.minecraftservices.com/authentication/login_with_xbox";
case AuthStep::ownership:return "https://api.minecraftservices.com/entitlements/mcstore";
case AuthStep::profile:return "https://api.minecraftservices.com/minecraft/profile";
case AuthStep::session_join:return "https://sessionserver.mojang.com/session/minecraft/join";
case AuthStep::profile_certificate:return "https://api.minecraftservices.com/player/certificates";
}return nullptr;}
bool uhs_ok(std::string_view s){if(s.empty()||s.size()>64)return false;for(char c:s)if(c<'0'||c>'9')return false;return true;}
bool scope_present(std::string_view scope,std::string_view wanted){size_t pos=0;while(pos<scope.size()){auto n=scope.find(' ',pos);if(n==std::string_view::npos)n=scope.size();auto word=scope.substr(pos,n-pos);if(word.size()==wanted.size()&&std::equal(word.begin(),word.end(),wanted.begin(),[](char a,char b){return (a>='A'&&a<='Z'?a+32:a)==(b>='A'&&b<='Z'?b+32:b);}))return true;pos=n+1;}return false;}
#endif
}
struct MinecraftAuthTransport::Store {
    Secret device,access,refresh,xbox,xsts,uhs,game;
    AuthProfile profile{};uint64_t generation=0;AuthStep expected=AuthStep::device_start;
    // Only the provider holds private key bytes. Public certificate is bounded.
    std::array<unsigned char,16384> private_der{};size_t private_length=0;
    OnlineChatCertificate779 certificate{};
    void clear_cert(){wipe(private_der.data(),private_der.size());private_length=0;certificate={};}
    void clear(){device.clear();access.clear();refresh.clear();xbox.clear();xsts.clear();uhs.clear();game.clear();clear_cert();wipe(&profile,sizeof profile);generation=0;expected=AuthStep::device_start;}
};
MinecraftAuthTransport::MinecraftAuthTransport(const char* ca,bool approved,int64_t now)noexcept:store_(new(std::nothrow) Store){
    if(!store_||!ca||!*ca||std::strlen(ca)>=ca_.size()||!auth_wall_clock_plausible(now))return;
    std::memcpy(ca_.data(),ca,std::strlen(ca));registration_verified_=approved;
#if defined(VOXELLINK_MC_AUTH) && !defined(VOXELLINK_MC_LOCAL_FIXTURE)
    registration_verified_ &= verify_reviewed_ca_bundle(ca_.data());
#endif
}
MinecraftAuthTransport::~MinecraftAuthTransport(){if(store_)store_->clear();}
bool MinecraftAuthTransport::approved_registration(std::string_view id)const{
#if defined(VOXELLINK_MC_AUTH) || defined(VOXELLINK_MC_LOCAL_FIXTURE)
    return store_&&registration_verified_&&!configured_id.empty()&&id==configured_id
#ifdef VOXELLINK_MC_LOCAL_FIXTURE
       &&fixture_port_
#endif
       ;
#else
    (void)id;return false;
#endif
}
bool MinecraftAuthTransport::public_chat_certificate(OnlineChatCertificate779& out)const{
    out={};
#if defined(VOXELLINK_MC_AUTH) || defined(VOXELLINK_MC_LOCAL_FIXTURE)
    if(!store_||!store_->private_length||!clock_ok()||store_->certificate.expires_at_ms<=uint64_t(std::time(nullptr))*1000||store_->certificate.public_key_der.empty()||store_->certificate.signature.empty()||std::all_of(store_->certificate.session_uuid.begin(),store_->certificate.session_uuid.end(),[](uint8_t x){return !x;}))return false;
    out=store_->certificate;return true;
#else
    return false;
#endif
}
bool MinecraftAuthTransport::sign_chat(const ChatSignRequest779& r,ChatSignResult779& out){
    out={};
#if defined(VOXELLINK_MC_AUTH) || defined(VOXELLINK_MC_LOCAL_FIXTURE)
    OnlineChatCertificate779 cert;
    if(!public_chat_certificate(cert)||cert.session_uuid!=r.session_uuid||r.index>INT32_MAX||!valid_chat_utf8(r.text)||(!r.command_argument&&r.text[0]=='/')||
       r.last_seen.size()>20||r.stamp/1000+120<uint64_t(std::time(nullptr))||r.stamp/1000>uint64_t(std::time(nullptr))+120)return false;
    auto hex=[](char c){if(c>='0'&&c<='9')return int(c-'0');if(c>='a'&&c<='f')return int(c-'a'+10);if(c>='A'&&c<='F')return int(c-'A'+10);return -1;};
    std::vector<uint8_t> data;
    auto be=[&](uint64_t n,unsigned count){while(count)data.push_back(uint8_t(n>>(8*--count)));};
    be(1,4);
    for(size_t i=0;i<16;++i){int hi=hex(store_->profile.uuid[2*i]),lo=hex(store_->profile.uuid[2*i+1]);if(hi<0||lo<0)return false;data.push_back(uint8_t(hi*16+lo));}
    data.insert(data.end(),r.session_uuid.begin(),r.session_uuid.end());be(r.index,4);
    std::array<uint8_t,8> salt{};
#ifdef __3DS__
    if(R_FAILED(PS_GenerateRandomBytes(salt.data(),salt.size())))return false;
#else
    if(RAND_bytes(salt.data(),int(salt.size()))!=1)return false;
#endif
    for(auto byte:salt)out.salt=(out.salt<<8)|byte;
    be(out.salt,8);be(r.stamp/1000,8);be(r.text.size(),4);data.insert(data.end(),r.text.begin(),r.text.end());be(r.last_seen.size(),4);
    for(const auto& sig:r.last_seen)data.insert(data.end(),sig.begin(),sig.end());
#ifdef __3DS__
    mbedtls_pk_context key;mbedtls_pk_init(&key);unsigned char hash[32]{};size_t len=0;
    auto rng=[](void*,unsigned char* p,size_t n)->int{return R_SUCCEEDED(PS_GenerateRandomBytes(p,n))?0:-1;};
    bool ok=mbedtls_sha256_ret(data.data(),data.size(),hash,0)==0&&mbedtls_pk_parse_key(&key,store_->private_der.data(),store_->private_length,nullptr,0)==0&&
       mbedtls_pk_can_do(&key,MBEDTLS_PK_RSA)&&mbedtls_pk_get_len(&key)==out.signature.size()&&
       mbedtls_pk_sign(&key,MBEDTLS_MD_SHA256,hash,sizeof(hash),out.signature.data(),&len,rng,nullptr)==0&&len==out.signature.size();
    mbedtls_pk_free(&key);
#else
    const unsigned char* ptr=store_->private_der.data();
    EVP_PKEY* key=d2i_AutoPrivateKey(nullptr,&ptr,store_->private_length);EVP_MD_CTX* ctx=EVP_MD_CTX_new();size_t len=out.signature.size();
    bool ok=key&&ctx&&EVP_PKEY_base_id(key)==EVP_PKEY_RSA&&EVP_PKEY_size(key)==int(out.signature.size())&&
        EVP_DigestSignInit(ctx,nullptr,EVP_sha256(),nullptr,key)==1&&EVP_DigestSign(ctx,out.signature.data(),&len,data.data(),data.size())==1&&len==out.signature.size();
    EVP_MD_CTX_free(ctx);EVP_PKEY_free(key);
#endif
    if(!ok)out={};
    return ok;
#else
    (void)r;return false;
#endif
}
void MinecraftAuthTransport::discard(uint64_t generation)noexcept{if(store_&&(!store_->generation||store_->generation==generation))store_->clear();}
bool MinecraftAuthTransport::has_saved_account()const{
#ifdef __3DS__
    return account::saved();
#else
    return false;
#endif
}
AuthReply MinecraftAuthTransport::exchange(const AuthRequest& request){
#if defined(VOXELLINK_MC_AUTH) || defined(VOXELLINK_MC_LOCAL_FIXTURE)
    if(!approved_registration(request.client_id)||request.goal!=AuthGoal::gameplay||!request.generation)return {};
    auto& s=*store_;auto step=request.step;
#ifdef __3DS__
    if(!s.generation&&step==AuthStep::microsoft_refresh&&request.allow_refresh&&account::saved()){
        std::unique_ptr<Secret> cached(new(std::nothrow) Secret);
        if(!cached||!account::read(cached->bytes.data(),cached->bytes.size(),cached->len)||!s.refresh.set(cached->view()))return {};
        s.generation=request.generation;s.expected=step;
    }
#endif
    if((s.generation&&s.generation!=request.generation)||(!s.generation&&step!=AuthStep::device_start)||((step!=s.expected)&&!(step==AuthStep::microsoft_refresh&&s.expected==AuthStep::session_join&&request.allow_refresh)))return {};
    if(!clock_ok()){AuthReply r;r.security=AuthSecurity::rejected;return r;}
#if defined(VOXELLINK_MC_AUTH) && !defined(VOXELLINK_MC_LOCAL_FIXTURE)
    if(!verify_reviewed_ca_bundle(ca_.data())){AuthReply r;r.security=AuthSecurity::rejected;return r;}
#endif
    s.generation=request.generation;
    std::unique_ptr<Buffer> body(new(std::nothrow) Buffer),response(new(std::nothrow) Buffer);
    if(!body||!response)return {};
    bool form=false,post=true,xbox=false;const Secret* bearer=nullptr;
    auto field=[&](std::string_view key,std::string_view value){return body->put(key)&&body->form(value);};
    auto app=[&](){return field("client_id=",request.client_id);};
    switch(step){
        case AuthStep::device_start:form=true;if(!app()||!body->put("&scope=XboxLive.signin")||(request.allow_refresh&&!body->put("%20offline_access")))return {};break;
        case AuthStep::device_poll:form=true;if(s.device.len==0||!app()||!body->put("&grant_type=urn%3Aietf%3Aparams%3Aoauth%3Agrant-type%3Adevice_code")||!field("&device_code=",s.device.view()))return {};break;
        case AuthStep::microsoft_refresh:form=true;if(!request.allow_refresh||!s.refresh.len||!app()||!body->put("&grant_type=refresh_token")||!field("&refresh_token=",s.refresh.view())||!body->put("&scope=XboxLive.signin%20offline_access"))return {};break;
        case AuthStep::xbox_user:xbox=true;if(!s.access.len||!body->put("{\"RelyingParty\":\"http://auth.xboxlive.com\",\"TokenType\":\"JWT\",\"Properties\":{\"AuthMethod\":\"RPS\",\"SiteName\":\"user.auth.xboxlive.com\",\"RpsTicket\":\"d=")||!body->put(s.access.view())||!body->put("\"}}"))return {};break;
        case AuthStep::xbox_service:xbox=true;if(!s.xbox.len||!body->put("{\"Properties\":{\"SandboxId\":\"RETAIL\",\"UserTokens\":[\"")||!body->put(s.xbox.view())||!body->put("\"]},\"RelyingParty\":\"rp://api.minecraftservices.com/\",\"TokenType\":\"JWT\"}"))return {};break;
        case AuthStep::minecraft_token:if(!s.uhs.len||!s.xsts.len||!body->put("{\"identityToken\":\"XBL3.0 x=")||!body->put(s.uhs.view())||!body->put(";")||!body->put(s.xsts.view())||!body->put("\"}"))return {};break;
        case AuthStep::ownership:case AuthStep::profile:post=false;bearer=&s.game;if(!s.game.len)return {};break;
        case AuthStep::profile_certificate:bearer=&s.game;if(!s.game.len||!s.profile.uuid[0])return {};break;
        case AuthStep::session_join:{auto hash=request.server_hash;if(!s.game.len||!s.profile.uuid[0]||!s.private_length||s.certificate.expires_at_ms<=uint64_t(std::time(nullptr))*1000||hash.empty()||hash.size()>41)return {};
            if(request.digest_format==AuthSessionDigest::protocol779_base32hex){if(hash.size()!=40)return {};for(char c:hash)if(!((c>='0'&&c<='9')||(c>='A'&&c<='V')))return {};}
            else {auto digits=hash;if(digits.front()=='-')digits.remove_prefix(1);if(digits.empty()||digits.size()>40)return {};for(char c:digits)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return {};}
            if(!body->put("{\"accessToken\":\"")||!body->put(s.game.view())||!body->put("\",\"selectedProfile\":\"")||!body->put(s.profile.uuid.data())||!body->put("\",\"serverId\":\"")||!body->put(hash)||!body->put("\"}"))return {};
            break;}
    }
    const char* url=endpoint(step);
#ifdef VOXELLINK_MC_LOCAL_FIXTURE
    char local[96];int n=std::snprintf(local,sizeof local,"https://localhost:%u/stage/%u",unsigned(fixture_port_),unsigned(step));if(n<=0||size_t(n)>=sizeof local)return {};url=local;
#endif
    auto result=https(url,ca_.data(),*body,*response,post,form,xbox,bearer);auto reply=result.reply;
    if(result.http>=100&&result.http<=599)reply.http_status=uint16_t(result.http);
    if(reply.security!=AuthSecurity::verified_https)return reply;
    reply.detail=result.json?AuthDetail::http_status:AuthDetail::non_json_response;
    if(step==AuthStep::session_join&&result.http==204&&response->len==0){s.certificate.session_uuid={};if(!random_session(s.certificate.session_uuid))return reply;reply.code=AuthReplyCode::ok;reply.detail=AuthDetail::none;return reply;}
    // Preserve the HTTP status for all verified responses; never accept a non-JSON success.
    if(result.http>=200&&result.http<300&&!result.json){reply.detail=AuthDetail::non_json_response;return reply;}
    if(result.http==429||result.http>=500){reply.code=AuthReplyCode::temporary;return reply;}
    const bool microsoft=step==AuthStep::device_start||step==AuthStep::device_poll||step==AuthStep::microsoft_refresh;
    if(microsoft&&(result.http==400||result.http==401||result.http==403)){
        std::unique_ptr<Json> j(new(std::nothrow) Json);
        if(result.json&&j&&j->parse(response->view())){
            reply.aadsts_code=aadsts(*j);
            const auto error=j->str(0,"error");
#ifdef __3DS__
            if(step==AuthStep::microsoft_refresh&&(error=="invalid_grant"||error=="expired_token"))account::forget();
#endif
            if(step==AuthStep::device_poll&&error=="authorization_pending")reply.code=AuthReplyCode::pending;
            else if(step==AuthStep::device_poll&&error=="slow_down")reply.code=AuthReplyCode::slow_down;
            else if(error=="authorization_declined"||error=="access_denied")reply.code=AuthReplyCode::declined;
            else if(step!=AuthStep::device_start&&(error=="expired_token"||error=="invalid_grant"))reply.code=AuthReplyCode::expired;
            else if(error=="unauthorized_client"||error=="invalid_client"||error=="invalid_scope")reply.code=AuthReplyCode::not_provisioned;
        }
        // No issued code can expire during device-start. Preserve exact HTTP
        // status and fail closed as a registration/service rejection.
        if(reply.code==AuthReplyCode::invalid){
            if(result.http==403)reply.code=AuthReplyCode::restricted;
            else if(result.http==401)reply.code=step==AuthStep::device_start?AuthReplyCode::not_provisioned:AuthReplyCode::expired;
        }
        return reply;
    }
    if(step==AuthStep::xbox_service&&(result.http==401||result.http==403)){
        // Official Xbox GDK delegated XSTS XErr categories only. No raw
        // Identity, Message, account ID, URL or unrecognized code escapes.
        std::unique_ptr<Json> j(new(std::nothrow) Json);
        if(result.json&&j&&j->parse(response->view())){
            switch(j->uint(0,"XErr")){
                case 0x8015dc03:case 0x8015dc05:case 0x8015dc09:case 0x8015dc0a:
                case 0x8015dc0b:case 0x8015dc0c:case 0x8015dc0d:case 0x8015dc0e:
                case 0x8015dc0f:case 0x8015dc10:case 0x8015dc13:
                    reply.detail=AuthDetail::xbox_account_restricted;break;
                case 0x8015dc12:reply.detail=AuthDetail::xbox_policy_restricted;break;
                case 0x8015dc1f:case 0x8015dc22:case 0x8015dc26:case 0x8015dc27:
                    reply.detail=AuthDetail::xbox_token_rejected;break;
                case 0x8015dc31:case 0x8015dc32:reply.detail=AuthDetail::xbox_service_unavailable;break;
                default:break;
            }
        }
        reply.code=AuthReplyCode::restricted;return reply; // fail closed; explicit future retry
    }
    if(result.http==401){reply.code=AuthReplyCode::expired;return reply;}
    if(result.http==403){
        reply.code=AuthReplyCode::restricted;
        // The published Minecraft discovery defines endpoints, not a
        // stable denial-code dictionary. Do not infer the reason from
        // free-form text or undocumented codes.
        if(step==AuthStep::minecraft_token){
            reply.detail=result.json?AuthDetail::minecraft_exchange_forbidden:AuthDetail::non_json_response;
            std::unique_ptr<Json> j(new(std::nothrow) Json);
            if(result.json&&j&&j->parse(response->view())){
                // Conditional exact public diagnostic literal only. Not a
                // documented service error-code dictionary. Never expose
                // server-provided strings or accept substring matches.
                constexpr std::string_view literal="invalid app registration";
                constexpr std::string_view full="invalid app registration, see https://aka.ms/AppRegInfo for more information";
                auto exact=[](std::string_view value,std::string_view expected){
                    return value.size()==expected.size()&&std::equal(value.begin(),value.end(),expected.begin(),[](char a,char b){
                        auto lower=[](char c){return c>='A'&&c<='Z'?c+32:c;};return lower(a)==lower(b);
                    });
                };
                for(auto field:{"error","errorMessage","errorType"}){
                    auto value=j->str(0,field);
                    if(exact(value,literal)||exact(value,full)){
                        reply.detail=AuthDetail::minecraft_app_registration_invalid;break;
                    }
                }
            }else if(result.json){reply.detail=AuthDetail::invalid_json;}
        }
        else if(step==AuthStep::ownership||step==AuthStep::profile||step==AuthStep::profile_certificate||step==AuthStep::session_join)reply.detail=AuthDetail::minecraft_service_forbidden;
        return reply;
    }
    if(result.http==404&&(step==AuthStep::ownership||step==AuthStep::profile)){reply.code=AuthReplyCode::not_owned;return reply;}
    std::unique_ptr<Json> j(new(std::nothrow) Json);if(!result.json||!j||!j->parse(response->view())){reply.detail=AuthDetail::invalid_json;return reply;}
    if(result.http!=200)return reply;
    reply.detail=AuthDetail::invalid_schema;
    switch(step){
        case AuthStep::device_start:{auto code=j->str(0,"user_code");reply.uri=auth_verification_uri(j->str(0,"verification_uri"));if(code.empty()||code.size()>=reply.user_code.size()||reply.uri==AuthVerificationUri::invalid||!s.device.set(j->str(0,"device_code")))return reply;
            reply.expires_in_s=j->uint(0,"expires_in");reply.interval_s=j->uint(0,"interval");if(!reply.expires_in_s||!reply.interval_s)return reply;std::memcpy(reply.user_code.data(),code.data(),code.size());s.expected=AuthStep::device_poll;break;}
        case AuthStep::device_poll:case AuthStep::microsoft_refresh:{auto scope=j->str(0,"scope");if(j->str(0,"token_type")!="Bearer"||!j->uint(0,"expires_in")||!scope_present(scope,"XboxLive.signin")||!s.access.set(j->str(0,"access_token")))return reply;
            if(request.allow_refresh){auto token=j->str(0,"refresh_token");if(!token.empty()){if(!s.refresh.set(token))return reply;}else if(step==AuthStep::device_poll||!s.refresh.len)return reply;}else s.refresh.clear();
#ifdef __3DS__
            if(step==AuthStep::microsoft_refresh&&request.allow_refresh)account::store(s.refresh.view());
#endif
            s.device.clear();s.xbox.clear();s.xsts.clear();s.uhs.clear();s.game.clear();s.clear_cert();s.expected=AuthStep::xbox_user;break;}
        case AuthStep::xbox_user:case AuthStep::xbox_service:{auto xui=j->first(j->get(j->get(0,"DisplayClaims"),"xui"));auto uhs=j->str(xui,"uhs");if(!uhs_ok(uhs)||j->next(xui)!=Json::bad||j->str(0,"NotAfter").empty())return reply;
            if(step==AuthStep::xbox_user){if(!s.xbox.set(j->str(0,"Token"))||!s.uhs.set(uhs))return reply;s.access.clear();s.expected=AuthStep::xbox_service;}
            else {if(uhs!=s.uhs.view()||!s.xsts.set(j->str(0,"Token")))return reply;s.xbox.clear();s.expected=AuthStep::minecraft_token;}break;}
        case AuthStep::minecraft_token:if(j->str(0,"token_type")!="Bearer"||!(reply.expires_in_s=j->uint(0,"expires_in"))||!s.game.set(j->str(0,"access_token")))return reply;s.xsts.clear();s.uhs.clear();s.expected=AuthStep::ownership;break;
        case AuthStep::ownership:{int arr=j->get(0,"items");if(!j->array(arr))return reply;bool owned=false;for(int e=j->first(arr);e!=Json::bad;e=j->next(e)){auto name=j->str(e,"name");owned|=name=="game_minecraft"||name=="product_minecraft";}if(!owned){reply.code=AuthReplyCode::not_owned;return reply;}reply.owns_java=true;s.expected=AuthStep::profile;break;}
        case AuthStep::profile:{auto id=j->str(0,"id"),name=j->str(0,"name");if(id.size()!=32||name.size()<3||name.size()>16)return reply;bool nonzero=false;for(char c:id){if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return reply;nonzero|=c!='0';}if(!nonzero)return reply;for(char c:name)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'))return reply;
            if(s.profile.uuid[0]&&std::string_view(s.profile.uuid.data())!=id)return reply;
            s.profile={};std::memcpy(s.profile.uuid.data(),id.data(),id.size());std::memcpy(s.profile.name.data(),name.data(),name.size());reply.profile=s.profile;s.expected=AuthStep::profile_certificate;break;}
        case AuthStep::profile_certificate:{
            // Factual schema: installed official authlib 13.0.85 public
            // KeyPairResponse annotations use publicKeySignatureV2.
            uint64_t expires=0,refresh_after=0;
            const uint64_t now=uint64_t(std::time(nullptr))*1000;
            reply.detail=AuthDetail::certificate_time;
            if(!iso_ms(j->str(0,"expiresAt"),expires)||!iso_ms(j->str(0,"refreshedAfter"),refresh_after)||
               expires<=now||expires-now>7ull*24*60*60*1000||refresh_after>=expires)return reply;

            const int keys=j->get(0,"keyPair");
            auto field=std::unique_ptr<CertificateText>(new(std::nothrow) CertificateText);
            CertificateDer prv,pub;
            OnlineChatCertificate779 cert{};
            reply.detail=AuthDetail::certificate_key;
            if(!field||!decode_certificate_text(j->raw_string(keys,"privateKey"),*field)||
               !decode_key_der(field->view(),true,prv))return reply;
            wipe(field->bytes.data(),field->len);
            field->len=0;
            if(!decode_certificate_text(j->raw_string(keys,"publicKey"),*field)||
               !decode_key_der(field->view(),false,pub)||!keypair_der(prv,pub,cert.public_key_der))return reply;

            field->len=0;
            reply.detail=AuthDetail::certificate_signature;
            if(!decode_certificate_text(j->raw_string(0,"publicKeySignatureV2"),*field)||
               !decode_base64(field->view(),cert.signature))return reply;

            cert.expires_at_ms=expires;
#if defined(VOXELLINK_MC_AUTH) && !defined(VOXELLINK_MC_LOCAL_FIXTURE)
            // Official discovery.minecraftservices.com/minecraft/client,
            // Authentication.getPublicKeys points to this exact public URL.
            // Separate credential-free GET, no bearer, redirects, proxy or
            // logging. If unavailable, gameplay can continue but identity
            // remains explicitly unverified rather than inventing trust.
            {
                auto root_request=std::unique_ptr<Buffer>(new(std::nothrow) Buffer);
                auto root_response=std::unique_ptr<Buffer>(new(std::nothrow) Buffer);
                auto roots=std::unique_ptr<Json>(new(std::nothrow) Json);
                if(root_request&&root_response&&roots){
                    const auto fetched=https("https://api.minecraftservices.com/publickeys",ca_.data(),*root_request,*root_response,false,false,false,nullptr);
                    if(fetched.reply.security==AuthSecurity::verified_https&&fetched.http==200&&fetched.json&&roots->parse(root_response->view())){
                        const int keyset=roots->get(0,"playerCertificateKeys");
                        if(roots->array(keyset)){
                            bool valid=true;
                            for(int e=roots->first(keyset);e!=Json::bad;e=roots->next(e)){
                                std::vector<uint8_t> der;
                                if(cert.player_certificate_roots.size()>=4||!decode_base64(roots->str(e,"publicKey"),der)||der.size()>1024){valid=false;break;}
                                cert.player_certificate_roots.push_back(std::move(der));
                            }
                            if(!valid)cert.player_certificate_roots.clear();
                        }
                    }
                }
            }
#endif

            s.clear_cert();
            std::copy(prv.bytes.begin(),prv.bytes.end(),s.private_der.begin());
            s.private_length=prv.bytes.size();
            s.certificate=std::move(cert);
#ifdef __3DS__
            if(request.allow_refresh&&!account::saved())account::store(s.refresh.view());
            if(request.allow_refresh&&account::saved())account::remember_profile(s.profile.name.data());
#endif
            reply.expires_in_s=uint32_t((expires-now)/1000);if(!reply.expires_in_s)return reply;s.expected=AuthStep::session_join;break;
        }
        case AuthStep::session_join:return reply; // only actual empty 204 accepted
    }
    reply.code=AuthReplyCode::ok;reply.detail=AuthDetail::none;return reply;
#else
    (void)request;return {};
#endif
}
}
