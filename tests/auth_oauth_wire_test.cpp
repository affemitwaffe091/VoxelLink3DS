// Host-only synthetic Microsoft OAuth wire fixture. This is intentionally not
// a production AuthTransport: fixed loopback destination and fixed synthetic
// noncredentials only. No official authorization endpoint or actual tokens.
#if defined(__3DS__)
#error OAuth wire fixture is host-only and cannot enter console builds
#endif
#include "auth.hpp"
#include <curl/curl.h>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

using namespace mc;
namespace {
constexpr char fixture_id[] = "f1c71000-dead-beef-ffff-000000000001";
constexpr char device_value[] = "fixture-device-noncredential";
constexpr char access_value[] = "fixture-access-noncredential";
constexpr char refresh_value[] = "fixture-refresh-noncredential";
constexpr char rotated_value[] = "fixture-refresh-rotated-noncredential";
constexpr size_t max_body = 4096;

template<size_t N> void set(std::array<char,N>& out, std::string_view value) {
    assert(value.size() < N);
    out = {};
    std::memcpy(out.data(), value.data(), value.size());
}

// Only a strict bounded flat-object parser for the locally generated fixture.
// Production parser and server contracts require a separate reviewed provider.
struct Field { std::string key, value; bool numeric; };
class FixtureJson {
    std::string_view text_;
    size_t i_ = 0;
    std::vector<Field> fields_;
    void ws() {
        while (i_<text_.size() && (text_[i_]==' ' || text_[i_]=='\r' ||
               text_[i_]=='\n' || text_[i_]=='\t')) ++i_;
    }
    bool take(char c) {
        ws();
        if (i_==text_.size() || text_[i_]!=c) return false;
        ++i_; return true;
    }
    bool string(std::string& value) {
        if (!take('"')) return false;
        while (i_ < text_.size()) {
            char c = text_[i_++];
            if (c=='"') return true;
            if (static_cast<unsigned char>(c)<32 || value.size()>=256) return false;
            if (c=='\\') {
                if (i_==text_.size()) return false;
                c=text_[i_++];
                if (c!='"' && c!='\\' && c!='/') return false;
            }
            value.push_back(c);
        }
        return false;
    }
public:
    bool parse(std::string_view text) {
        fields_.clear(); text_=text; i_=0;
        if (text.size()>max_body || !take('{')) return false;
        if (take('}')) { ws(); return i_==text_.size(); }
        do {
            Field field;
            if (fields_.size()>=12 || !string(field.key) || field.key.empty() ||
                field.key.size()>48 || !take(':')) return false;
            for (const auto& seen : fields_) if (seen.key==field.key) return false;
            ws(); field.numeric = i_<text_.size() && text_[i_]!='"';
            if (!field.numeric) {
                if (!string(field.value)) return false;
            } else {
                while (i_<text_.size() && text_[i_]>='0' && text_[i_]<='9') {
                    if (field.value.size()>=7) return false;
                    field.value.push_back(text_[i_++]);
                }
                if (field.value.empty() || (field.value.size()>1 && field.value[0]=='0')) return false;
            }
            fields_.push_back(std::move(field));
            if (take('}')) { ws(); return i_==text_.size(); }
        } while (take(','));
        return false;
    }
    std::string_view str(std::string_view key) const {
        for (const auto& f : fields_) if (f.key==key && !f.numeric) return f.value;
        return {};
    }
    uint32_t number(std::string_view key) const {
        for (const auto& f : fields_) if (f.key==key && f.numeric) {
            uint32_t n=0; for(char c : f.value) n=n*10+static_cast<uint32_t>(c-'0'); return n;
        }
        return 0;
    }
};
std::string form(std::initializer_list<std::pair<std::string_view,std::string_view>> values) {
    std::string result;
    auto encode=[&](std::string_view s) {
        constexpr char hex[]="0123456789ABCDEF";
        for(unsigned char c : s) {
            if ((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||
                c=='-'||c=='_'||c=='.'||c=='~') result.push_back(static_cast<char>(c));
            else { result.push_back('%'); result.push_back(hex[c>>4]); result.push_back(hex[c&15]); }
        }
    };
    for(const auto& item : values) {
        if(!result.empty()) result.push_back('&');
        encode(item.first); result.push_back('='); encode(item.second);
    }
    return result;
}
struct Response {
    std::string body;
    bool overflow = false;
    AuthSecurity security = AuthSecurity::no_connection;
    long status = 0;
};
size_t receive(char* data,size_t n,size_t m,void* context) {
    auto& out=*static_cast<Response*>(context);
    if(n && m>std::numeric_limits<size_t>::max()/n) {out.overflow=true;return 0;}
    const size_t count=n*m;
    if(count>max_body-out.body.size()) {out.overflow=true;return 0;}
    out.body.append(data,count); return count;
}
Response post(uint16_t port, const char* ca, bool device, std::string body) {
    Response out;
    assert(port && ca && *ca && body.size()<=2048);
    const std::string url="https://localhost:"+std::to_string(port)+
        (device ? "/oauth2/v2.0/devicecode" : "/oauth2/v2.0/token");
    CURL* easy=curl_easy_init();
    if(!easy) return out;
    curl_slist* headers=curl_slist_append(nullptr,"Content-Type: application/x-www-form-urlencoded");
    const bool configured=headers &&
        curl_easy_setopt(easy,CURLOPT_URL,url.c_str())==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_PROTOCOLS_STR,"https")==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_PROXY,"")==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_FOLLOWLOCATION,0L)==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_SSL_VERIFYPEER,1L)==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_SSL_VERIFYHOST,2L)==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_SSLVERSION,CURL_SSLVERSION_TLSv1_2)==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_CAINFO,ca)==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_HTTPHEADER,headers)==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_POST,1L)==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_POSTFIELDS,body.c_str())==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_POSTFIELDSIZE,static_cast<long>(body.size()))==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_NOSIGNAL,1L)==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_CONNECTTIMEOUT_MS,2000L)==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_TIMEOUT_MS,5000L)==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_WRITEFUNCTION,receive)==CURLE_OK &&
        curl_easy_setopt(easy,CURLOPT_WRITEDATA,&out)==CURLE_OK;
    if(configured) {
        const CURLcode r=curl_easy_perform(easy);
        if(r==CURLE_OK) {
            char* mime=nullptr;
            out.security=AuthSecurity::verified_https;
            if(curl_easy_getinfo(easy,CURLINFO_RESPONSE_CODE,&out.status)!=CURLE_OK ||
               curl_easy_getinfo(easy,CURLINFO_CONTENT_TYPE,&mime)!=CURLE_OK ||
               !mime || std::string_view(mime)!="application/json")
                out.status=0;
        } else if(r==CURLE_PEER_FAILED_VERIFICATION || r==CURLE_SSL_CONNECT_ERROR ||
                  r==CURLE_SSL_CACERT_BADFILE) out.security=AuthSecurity::rejected;
        else if(out.overflow) {out.security=AuthSecurity::verified_https;out.status=0;}
    }
    curl_slist_free_all(headers); curl_easy_cleanup(easy);
    return out;
}
AuthReply ok() {
    AuthReply reply;reply.code=AuthReplyCode::ok;
    reply.security=AuthSecurity::verified_https; return reply;
}
class LocalFixtureTransport final : public AuthTransport {
    uint16_t port_;
    const char* ca_;
    bool approval_, device_ = false, access_ = false, refreshed_ = false;
    uint64_t generation_ = 0;
public:
    unsigned requests=0, discards=0;
    LocalFixtureTransport(uint16_t port,const char* ca,bool approved) :
        port_(port),ca_(ca),approval_(approved) {}
    bool approved_registration(std::string_view id) const override {
        return approval_ && id==fixture_id;
    }
    void discard(uint64_t generation) noexcept override {
        assert(generation==generation_ || !generation_);
        device_=access_=refreshed_=false;
        generation_=0; ++discards;
    }
    AuthReply exchange(const AuthRequest& request) override {
        if (!approved_registration(request.client_id) || !request.allow_refresh ||
            !request.generation || (generation_ && generation_!=request.generation)) return {};
        generation_=request.generation;
        const auto step=request.step;
        if(step==AuthStep::xbox_user || step==AuthStep::xbox_service ||
            step==AuthStep::minecraft_token || step==AuthStep::ownership || step==AuthStep::profile) {
            // Typed dummy stages, NOT wire implementations of Xbox/Minecraft.
            if(!access_) return {};
            auto reply=ok();
            if(step==AuthStep::minecraft_token) reply.expires_in_s=60;
            if(step==AuthStep::ownership) reply.owns_java=true;
            if(step==AuthStep::profile) {
                set(reply.profile.uuid,"00000000000000000000000000000001");
                set(reply.profile.name,"FixtureUser");
            }
            return reply;
        }
        if(step==AuthStep::session_join) return {}; // No join wire fixture.
        std::string body;
        if(step==AuthStep::device_start && !device_)
            body=form({{"client_id",request.client_id},{"scope","fixture.scope offline_access"}});
        else if(step==AuthStep::device_poll && device_ && !access_)
            body=form({{"client_id",request.client_id},{"grant_type","urn:ietf:params:oauth:grant-type:device_code"},
                       {"device_code",device_value}});
        else if(step==AuthStep::microsoft_refresh && access_ && !refreshed_)
            body=form({{"client_id",request.client_id},{"grant_type","refresh_token"},
                       {"refresh_token",refresh_value},{"scope","fixture.scope offline_access"}});
        else return {};
        ++requests;
        const auto http=post(port_,ca_,step==AuthStep::device_start,std::move(body));
        AuthReply reply;
        reply.security=http.security;
        if(http.security!=AuthSecurity::verified_https) {
            if(http.security==AuthSecurity::no_connection) reply.code=AuthReplyCode::temporary;
            return reply;
        }
        FixtureJson json;
        if(!json.parse(http.body)) return reply;
        if(http.status==400) {
            const auto code=json.str("error");
            if(code=="authorization_pending") reply.code=AuthReplyCode::pending;
            else if(code=="slow_down") reply.code=AuthReplyCode::slow_down;
            else if(code=="authorization_declined") reply.code=AuthReplyCode::declined;
            else if(code=="expired_token") reply.code=AuthReplyCode::expired;
            return reply;
        }
        if(http.status!=200) return reply;
        if(step==AuthStep::device_start) {
            if(json.str("device_code")!=device_value ||
               json.str("user_code")!="TEST-123" ||
               json.str("verification_uri")!=AuthPrompt::verification_uri) return reply;
            reply.expires_in_s=json.number("expires_in");reply.interval_s=json.number("interval");
            if(!reply.expires_in_s || !reply.interval_s) return reply;
            set(reply.user_code,json.str("user_code"));device_=true;
        } else {
            const auto expected=step==AuthStep::microsoft_refresh ? rotated_value : refresh_value;
            if(json.str("token_type")!="Bearer" || json.str("access_token")!=access_value ||
               json.str("refresh_token")!=expected || !json.number("expires_in")) return reply;
            access_=true;refreshed_ |= step==AuthStep::microsoft_refresh;
        }
        reply.code=AuthReplyCode::ok;return reply;
    }
};
}
int main(int argc,char** argv) {
    assert(argc==4);
    assert(curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK);
    const auto port=static_cast<uint16_t>(std::strtoul(argv[2],nullptr,10));
    assert(port);
    FixtureJson parser;
    assert(!parser.parse("{\"x\":1,\"x\":2}"));
    assert(!parser.parse("{\"x\":01}"));
    assert(!parser.parse("{\"x\":1} trailing"));
    assert(!parser.parse("{\"x\":\"unterminated}"));
    assert(form({{"a","b c+d"}})=="a=b%20c%2Bd");
    AuthConfig config;set(config.client_id,fixture_id);config.allow_refresh=true;
    {
        LocalFixtureTransport t(port,argv[1],false); AuthFlow flow(t);
        assert(!flow.begin(config,100,true) && !t.requests);
    }
    {
        LocalFixtureTransport t(port,argv[3],true); AuthFlow flow(t);
        assert(flow.begin(config,100,true));flow.tick(100);
        assert(flow.error()==AuthError::tls_rejected && t.requests==1 && t.discards==1);
    }
    {
        LocalFixtureTransport t(port,argv[1],true); AuthFlow flow(t);
        assert(flow.begin(config,100,true));flow.tick(100);
        assert(flow.prompt() && t.requests==1);flow.tick(104);assert(t.requests==1);
        flow.tick(105);assert(flow.next_action_s()==110 && t.requests==2);
        flow.tick(110);assert(flow.next_action_s()==120 && t.requests==3);
        flow.tick(119);assert(t.requests==3);
        flow.tick(120);for(int i=0;i<5;++i) flow.tick(120);
        assert(flow.status()==AuthStatus::ready && t.requests==4);
        flow.tick(180);for(int i=0;i<5;++i) flow.tick(180);
        assert(flow.status()==AuthStatus::ready && t.requests==5);
        flow.cancel();assert(t.discards==1 && !flow.profile());
    }
    curl_global_cleanup();
    std::cout<<"Synthetic OAuth HTTPS wire fixture: PASS (start, pending, slow-down, expiry/refresh, TLS rejection)\n";
}
