#include "app_endpoint.hpp"
#include <algorithm>
namespace mc {
bool parse_endpoint(const std::string& input,Endpoint& out){
    if(input.empty()||input.size()>260)return false;
    auto colon=input.find(':');
    auto host=input.substr(0,colon);
    if(host.empty()||host.size()>253)return false;
    size_t segment=0;bool leading=true,previous_hyphen=false;
    for(char c:host){
        if(c=='.'){
            if(leading||previous_hyphen)return false;
            leading=true;previous_hyphen=false;segment=0;continue;
        }
        if(!((c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='-'))return false;
        if((leading&&c=='-')||++segment>63)return false;
        leading=false;previous_hyphen=(c=='-');
    }
    if(leading||previous_hyphen)return false;
    uint32_t port=25565;
    if(colon!=std::string::npos){
        const auto text=input.substr(colon+1);if(text.empty()||text.size()>5)return false;
        port=0;for(char c:text){if(c<'0'||c>'9')return false;port=port*10+unsigned(c-'0');}
        if(!port||port>65535)return false;
    }
    out={host,static_cast<uint16_t>(port),colon!=std::string::npos};return true;
}
bool parse_fixture_endpoint(const std::string& raw,Endpoint& out){
    if(raw.empty()||raw.size()>260)return false;
    auto line=raw;if(!line.empty()&&line.back()=='\n'){line.pop_back();if(!line.empty()&&line.back()=='\r')line.pop_back();}
    Endpoint candidate;if(!parse_endpoint(line,candidate))return false;
    unsigned octets[4]={};size_t at=0;
    for(unsigned i=0;i<4;++i){
        size_t start=at;unsigned n=0;
        while(at<candidate.host.size()&&candidate.host[at]>='0'&&candidate.host[at]<='9'){
            n=n*10+unsigned(candidate.host[at++]-'0');if(n>255||at-start>3)return false;
        }
        if(at==start||(at-start>1&&candidate.host[start]=='0'))return false;
        octets[i]=n;
        if(i<3){if(at>=candidate.host.size()||candidate.host[at++]!='.')return false;}
        else if(at!=candidate.host.size())return false;
    }
    if(!(octets[0]==10||octets[0]==127||(octets[0]==172&&octets[1]>=16&&octets[1]<=31)||(octets[0]==192&&octets[1]==168)))return false;
    out=candidate;return true;
}
std::string printable_preview(const std::string& in,size_t max_bytes){
    max_bytes=std::min<size_t>(max_bytes,1024);std::string out;out.reserve(std::min(max_bytes,in.size()));
    for(unsigned char c:in){if(out.size()==max_bytes)break;out.push_back(c>=32&&c<=126?char(c):'?');}
    return out;
}
}
