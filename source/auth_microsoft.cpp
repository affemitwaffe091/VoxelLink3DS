#include "auth_microsoft.hpp"
#include "auth_panel.hpp"
#include "auth_trust.hpp"
#include <cstring>
#if defined(VOXELLINK_MS_LOCAL_FIXTURE) && defined(__3DS__)
#error Microsoft fixture endpoints cannot be built for 3DS
#endif
#if defined(VOXELLINK_MS_IDENTITY) || defined(VOXELLINK_MS_LOCAL_FIXTURE)
#include <curl/curl.h>
#include <cstdio>
#include <limits>
#include <string_view>
#include <memory>
#include <new>
#endif
namespace mc {
namespace {
void wipe(void* ptr,size_t n) noexcept {
    volatile unsigned char* p=static_cast<volatile unsigned char*>(ptr);
    while(n--) *p++=0;
}
#if defined(VOXELLINK_MS_IDENTITY) || defined(VOXELLINK_MS_LOCAL_FIXTURE)
#ifdef VOXELLINK_MS_LOCAL_FIXTURE
constexpr const char* configured_id="f1c71000-dead-beef-ffff-000000000001";
#elif defined(VOXELLINK_MS_CLIENT_ID)
constexpr const char* configured_id=VOXELLINK_MS_CLIENT_ID;
#else
constexpr const char* configured_id="";
#endif
// Bounded flat protocol JSON. Never copy/return bearer or ID token fields.
struct Field { std::string_view key, value; bool string; };
class Flat {
    std::array<Field,24> fields_{};
    size_t count_=0, i_=0;
    std::string_view input_;
    void ws(){while(i_<input_.size() && (input_[i_]==' '||input_[i_]=='\r'||input_[i_]=='\n'||input_[i_]=='\t'))++i_;}
    bool take(char c){ws();if(i_<input_.size()&&input_[i_]==c){++i_;return true;}return false;}
    static bool hex(char c){return(c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F');}
    bool quoted(std::string_view& out){
        if(!take('"'))return false;
        size_t begin=i_;
        while(i_<input_.size()){
            unsigned char c=input_[i_++];
            if(c=='"'){out=input_.substr(begin,i_-begin-1);return true;}
            if(c<32)return false;
            if(c=='\\'){
                if(i_==input_.size())return false;
                c=input_[i_++];
                if(c=='u'){for(int n=0;n<4;++n)if(i_==input_.size()||!hex(input_[i_++]))return false;}
                else if(c!='"'&&c!='\\'&&c!='/'&&c!='b'&&c!='f'&&c!='n'&&c!='r'&&c!='t')return false;
            }
        }
        return false;
    }
public:
    bool parse(std::string_view s){
        input_=s;count_=i_=0;
        if(!take('{'))return false;
        if(take('}')){ws();return i_==s.size();}
        do{
            if(count_==fields_.size())return false;
            auto& f=fields_[count_];f={};
            if(!quoted(f.key)||f.key.empty()||f.key.size()>64||f.key.find('\\')!=std::string_view::npos||!take(':'))return false;
            for(size_t n=0;n<count_;++n)if(fields_[n].key==f.key)return false;
            ws();f.string=i_<s.size()&&s[i_]=='"';
            if(f.string){if(!quoted(f.value))return false;}
            else{
                size_t start=i_;
                while(i_<s.size()&&s[i_]>='0'&&s[i_]<='9')++i_;
                if(i_==start||i_-start>9||(i_-start>1&&s[start]=='0'))return false;
                f.value=s.substr(start,i_-start);
            }
            ++count_;
            if(take('}')){ws();return i_==s.size();}
        }while(take(','));
        return false;
    }
    std::string_view str(std::string_view key) const {for(size_t n=0;n<count_;++n)if(fields_[n].key==key&&fields_[n].string)return fields_[n].value;return {};}
    uint32_t number(std::string_view key) const {for(size_t n=0;n<count_;++n)if(fields_[n].key==key&&!fields_[n].string){uint32_t x=0;for(char c:fields_[n].value)x=x*10+uint32_t(c-'0');return x;}return 0;}
};
struct SecretBuffer {
    std::array<char,32768> bytes{};
    size_t length=0;
    ~SecretBuffer(){wipe(bytes.data(),bytes.size());}
    bool put(std::string_view s){if(s.size()>bytes.size()-length)return false;std::memcpy(bytes.data()+length,s.data(),s.size());length+=s.size();return true;}
    bool encode(std::string_view s){
        constexpr char hex[]="0123456789ABCDEF";
        for(unsigned char c:s){
            if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~'){if(!put({reinterpret_cast<const char*>(&c),1}))return false;}
            else {const char t[3]={'%',hex[c>>4],hex[c&15]};if(!put({t,3}))return false;}
        }
        return true;
    }
    std::string_view view()const{return {bytes.data(),length};}
};
size_t accept(char* data,size_t n,size_t m,void* context) {
    auto& out=*static_cast<SecretBuffer*>(context);
    if(n&&m>std::numeric_limits<size_t>::max()/n)return 0;
    const size_t count=n*m;return out.put({data,count})?count:0;
}
bool printable_secret(std::string_view s) {
    if(s.empty()||s.size()>4096)return false;
    for(unsigned char c:s)if(c<33||c>126||c=='\\'||c=='"')return false;
    return true;
}
AuthReply transport(const char* url,const char* ca,SecretBuffer& body, SecretBuffer& response, long& status) {
    AuthReply reply;
    CURL* easy=curl_easy_init();
    if(!easy)return reply;
    curl_slist* headers=curl_slist_append(nullptr,"Content-Type: application/x-www-form-urlencoded");
    const bool ready=headers&&
        curl_easy_setopt(easy,CURLOPT_URL,url)==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_PROTOCOLS_STR,"https")==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_FOLLOWLOCATION,0L)==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_PROXY,"")==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_SSL_VERIFYPEER,1L)==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_SSL_VERIFYHOST,2L)==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_SSLVERSION,CURL_SSLVERSION_TLSv1_2)==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_CAINFO,ca)==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_HTTPHEADER,headers)==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_POST,1L)==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_POSTFIELDS,body.bytes.data())==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_POSTFIELDSIZE,static_cast<long>(body.length))==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_NOSIGNAL,1L)==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_CONNECTTIMEOUT_MS,4000L)==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_TIMEOUT_MS,10000L)==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_WRITEFUNCTION,accept)==CURLE_OK&&
        curl_easy_setopt(easy,CURLOPT_WRITEDATA,&response)==CURLE_OK;
    if(ready) {
        const CURLcode result=curl_easy_perform(easy);
        if(result==CURLE_OK){
            reply.security=AuthSecurity::verified_https;
            char* mime=nullptr;
            if(curl_easy_getinfo(easy,CURLINFO_RESPONSE_CODE,&status)!=CURLE_OK||
               curl_easy_getinfo(easy,CURLINFO_CONTENT_TYPE,&mime)!=CURLE_OK||!mime||
               (std::string_view(mime)!="application/json"&&std::string_view(mime).substr(0,17)!="application/json;"))status=0;
        }else if(result==CURLE_PEER_FAILED_VERIFICATION||result==CURLE_SSL_CONNECT_ERROR||result==CURLE_SSL_CACERT_BADFILE)reply.security=AuthSecurity::rejected;
        else if(result==CURLE_OPERATION_TIMEDOUT||result==CURLE_COULDNT_CONNECT||result==CURLE_COULDNT_RESOLVE_HOST)reply.code=AuthReplyCode::temporary;
    }
    curl_slist_free_all(headers);curl_easy_cleanup(easy);
    return reply;
}
#endif
}
MicrosoftIdentityTransport::MicrosoftIdentityTransport(const char* ca,bool verified,int64_t unix_seconds) noexcept {
    if(ca&&std::strlen(ca)<ca_.size()&&*ca&&auth_wall_clock_plausible(unix_seconds)){
        std::memcpy(ca_.data(),ca,std::strlen(ca));
        registration_verified_=verified;
#if defined(VOXELLINK_MS_IDENTITY) && !defined(VOXELLINK_MS_LOCAL_FIXTURE)
        registration_verified_ &= verify_reviewed_ca_bundle(ca_.data());
#endif
    }
}
MicrosoftIdentityTransport::~MicrosoftIdentityTransport(){discard(generation_);}
void MicrosoftIdentityTransport::discard(uint64_t generation) noexcept {
    if(generation_&&generation!=generation_)return;
    wipe(device_secret_.data(),device_secret_.size());device_length_=0;generation_=0;
}
bool MicrosoftIdentityTransport::approved_registration(std::string_view id) const {
#if defined(VOXELLINK_MS_IDENTITY) || defined(VOXELLINK_MS_LOCAL_FIXTURE)
    return registration_verified_&&!id.empty()&&id==configured_id
#ifdef VOXELLINK_MS_LOCAL_FIXTURE
        &&fixture_port_
#endif
        ;
#else
    (void)id;return false;
#endif
}
AuthReply MicrosoftIdentityTransport::exchange(const AuthRequest& request) {
#if defined(VOXELLINK_MS_IDENTITY) || defined(VOXELLINK_MS_LOCAL_FIXTURE)
    // Restrict to identity-only local flow and dedicated registration; no refresh,
    // service token, game join or arbitrary scopes/endpoints can be requested.
    if(!approved_registration(request.client_id)||request.goal!=AuthGoal::microsoft_identity_only||
        request.allow_refresh||!request.generation||(generation_&&generation_!=request.generation)||
        (request.step!=AuthStep::device_start&&request.step!=AuthStep::device_poll))return {};
    generation_=request.generation;
#if defined(VOXELLINK_MS_IDENTITY) && !defined(VOXELLINK_MS_LOCAL_FIXTURE)
    if(!verify_reviewed_ca_bundle(ca_.data())) {AuthReply reply;reply.security=AuthSecurity::rejected;return reply;}
#endif
    std::unique_ptr<SecretBuffer> body_store(new(std::nothrow) SecretBuffer), response_store(new(std::nothrow) SecretBuffer);
    if(!body_store||!response_store)return {};
    auto& body=*body_store; auto& response=*response_store;
    const bool start=request.step==AuthStep::device_start;
    if(!body.put("client_id=")||!body.encode(request.client_id))return {};
    if(start){
        if(device_length_||!body.put("&scope=openid"))return {};
    }else{
        if(!device_length_||!body.put("&grant_type=urn%3Aietf%3Aparams%3Aoauth%3Agrant-type%3Adevice_code&device_code=")||!body.encode({device_secret_.data(),device_length_}))return {};
    }
#ifdef VOXELLINK_MS_LOCAL_FIXTURE
    char local[96];
    const int n=std::snprintf(local,sizeof local,"https://localhost:%u/oauth2/v2.0/%s",unsigned(fixture_port_),start?"devicecode":"token");
    if(n<=0||size_t(n)>=sizeof local)return {};
    const char* url=local;
#else
    const char* url=start?"https://login.microsoftonline.com/consumers/oauth2/v2.0/devicecode":"https://login.microsoftonline.com/consumers/oauth2/v2.0/token";
#endif
    long status=0;
    auto reply=transport(url,ca_.data(),body,response,status);
    if(reply.security!=AuthSecurity::verified_https)return reply;
    Flat json;
    if(!json.parse(response.view()))return reply;
    if(status==400){
        auto error=json.str("error");
        if(error=="authorization_pending")reply.code=AuthReplyCode::pending;
        else if(error=="slow_down")reply.code=AuthReplyCode::slow_down;
        else if(error=="authorization_declined")reply.code=AuthReplyCode::declined;
        else if(error=="expired_token")reply.code=AuthReplyCode::expired;
        else if(error=="unauthorized_client")reply.code=AuthReplyCode::not_provisioned;
        return reply;
    }
    if(status!=200)return reply;
    if(start){
        auto secret=json.str("device_code"), code=json.str("user_code");
        reply.uri=auth_verification_uri(json.str("verification_uri"));
        if(!printable_secret(secret)||code.empty()||code.size()>=reply.user_code.size()||
           reply.uri==AuthVerificationUri::invalid)return reply;
        reply.expires_in_s=json.number("expires_in");reply.interval_s=json.number("interval");
        if(!reply.expires_in_s||!reply.interval_s)return reply;
        std::memcpy(device_secret_.data(),secret.data(),secret.size());device_length_=secret.size();
        std::memcpy(reply.user_code.data(),code.data(),code.size());
    } else {
        // Only acknowledge successful issuer response, not identity claims. Do
        // not copy, return, decode, persist or use the issued credential.
        if(json.str("token_type")!="Bearer"||json.str("access_token").empty()||
           json.str("id_token").empty()||!json.number("expires_in"))return reply;
        discard(generation_);
    }
    reply.code=AuthReplyCode::ok;return reply;
#else
    (void)request;return {};
#endif
}
}
