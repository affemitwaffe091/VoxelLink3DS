#pragma once
#include "wire.hpp"
#include <string>
#include <string_view>
#include <vector>
namespace mc {
struct ServerLink779 {
    uint8_t known_type=255; // actual enum0..9 or custom literal label
    std::string label,url; // inert display text; no opening/sending
};
struct ServerLinks779 {
    std::vector<ServerLink779> entries;
    unsigned omitted=0;
    uint64_t revision=0;
};
using LinkComponentDecoder779=bool(*)(const Bytes&,size_t&,std::string&);
// Optional server-controlled URLs are presented only as text. Do not retain
// active schemes, userinfo, control characters, empty authority or unsafe bytes.
inline bool display_server_https779(std::string_view url){
    if(url.size()>2048||url.size()<=8||url.substr(0,8)!="https://")return false;
    for(unsigned char c:url)if(c<=32||c>=127||c=='\\'||c=='"'||c=='<'||c=='>')return false;
    const auto end=url.find_first_of("/?#",8);
    const auto authority=url.substr(8,end==std::string_view::npos?end:end-8);
    if(authority.empty()||authority.find('@')!=std::string_view::npos||authority.find('%')!=std::string_view::npos)return false;
    // Do not infer identity or navigate. Only ordinary ASCII DNS/IP/port text.
    for(unsigned char c:authority)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'||c==':'||c=='['||c==']'))return false;
    return authority.find_first_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")!=std::string_view::npos;
}
inline bool decode_server_links779(const Bytes& data,ServerLinks779& out,LinkComponentDecoder779 component){
    if(!component||data.size()>128*1024)return false;
    static constexpr const char* labels[]={"Report a bug","Community guidelines","Support","Server status","Feedback","Community","Website","Forums","News","Announcements"};
    size_t pos=0;uint32_t count=0;if(get_var(data,pos,count)!=Read::ok||count>32)return false;
    ServerLinks779 next;next.entries.reserve(count);
    for(uint32_t i=0;i<count;++i){
        if(pos>=data.size()||data[pos]>1)return false;
        const bool known=data[pos++]!=0;ServerLink779 row;
        if(known){uint32_t type;if(get_var(data,pos,type)!=Read::ok||type>=10)return false;row.known_type=uint8_t(type);row.label=labels[type];}
        else {if(!component(data,pos,row.label)||row.label.empty()||row.label.size()>1024)return false;}
        uint32_t length;if(get_var(data,pos,length)!=Read::ok||length>32767||length>data.size()-pos)return false;
        const std::string_view url(reinterpret_cast<const char*>(data.data()+pos),length);pos+=length;
        if(!display_server_https779(url)){++next.omitted;continue;}
        row.url.assign(url);next.entries.push_back(std::move(row));
    }
    if(pos!=data.size())return false;
    out=std::move(next);return true;
}
}
