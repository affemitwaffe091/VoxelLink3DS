#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
namespace mc {
// Bounded UTF-8 scalar decoding. Invalid input consumes one byte, replacing
// with '?'; no locale dependence, surrogate, overlong or malformed scalar.
inline char32_t ui_next(std::string_view text,size_t& pos){
    if(pos>=text.size())return 0;
    const auto first=uint8_t(text[pos++]);if(first<0x80)return first;
    unsigned n=0;uint32_t value=0,minimum=0;
    if((first&0xe0)==0xc0){n=1;value=first&31;minimum=0x80;}
    else if((first&0xf0)==0xe0){n=2;value=first&15;minimum=0x800;}
    else if((first&0xf8)==0xf0){n=3;value=first&7;minimum=0x10000;}
    else return '?';
    if(n>text.size()-pos)return '?';
    size_t cursor=pos;
    for(unsigned i=0;i<n;++i){auto c=uint8_t(text[cursor++]);if((c&0xc0)!=0x80)return '?';value=(value<<6)|(c&63);}
    if(value<minimum||value>0x10ffff||(value>=0xd800&&value<=0xdfff))return '?';
    pos=cursor;return char32_t(value);
}
// Preserve ordinary Unicode display text, while replacing invalid scalars,
// control characters and bidi overrides that can spoof a server/UI label.
inline bool ui_visible_scalar(char32_t c){
    return c>=32&&!(c>=0x7f&&c<=0x9f)&&!(c>=0x2028&&c<=0x202e)&&!(c>=0x2066&&c<=0x2069)&&c!=0x200e&&c!=0x200f;
}
inline std::string ui_encode_scalar(char32_t cp){
    if(cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))return {};
    std::string out;
    if(cp<0x80)out+=char(cp);
    else if(cp<0x800){out+=char(0xc0|(cp>>6));out+=char(0x80|(cp&63));}
    else if(cp<0x10000){out+=char(0xe0|(cp>>12));out+=char(0x80|((cp>>6)&63));out+=char(0x80|(cp&63));}
    else{out+=char(0xf0|(cp>>18));out+=char(0x80|((cp>>12)&63));out+=char(0x80|((cp>>6)&63));out+=char(0x80|(cp&63));}
    return out;
}
inline std::string ui_safe_line(std::string_view s,size_t maximum=1024){
    maximum=maximum>4096?4096:maximum;std::string out;out.reserve(s.size()<maximum?s.size():maximum);
    for(size_t p=0,count=0;p<s.size()&&count<maximum;++count){
        size_t begin=p;const auto c=ui_next(s,p);
        if(!ui_visible_scalar(c)||c=='?')out+='?';else out.append(s.substr(begin,p-begin));
    }
    return out;
}
inline std::string ui_safe_multiline(std::string_view s,size_t maximum=1024){
    maximum=maximum>4096?4096:maximum;std::string out;
    for(size_t p=0,count=0;p<s.size()&&count<maximum;++count){
        const auto begin=p;const auto cp=ui_next(s,p);
        if(cp=='\r'&&p<s.size()&&s[p]=='\n')continue;
        if(cp=='\n'||cp=='\r')out+='\n';
        else if(cp=='\t')out+=' ';
        else if(!ui_visible_scalar(cp)||cp=='?')out+='?';
        else out.append(s.substr(begin,p-begin));
    }
    return out;
}
inline size_t ui_utf16_units(std::string_view s){
    size_t units=0;for(size_t p=0;p<s.size();){const auto cp=ui_next(s,p);units+=cp>0xffff?2:1;}return units;
}
inline size_t ui_length(std::string_view s){
    size_t pos=0,count=0;
    while(pos<s.size()){ui_next(s,pos);++count;}return count;
}
inline std::string_view ui_prefix(std::string_view s,size_t glyphs){
    size_t pos=0;
    while(pos<s.size()&&glyphs){ui_next(s,pos);--glyphs;}return s.substr(0,pos);
}
inline std::string ui_ellipsize(std::string_view s,size_t glyphs){
    if(ui_length(s)<=glyphs)return std::string(s);
    if(glyphs<=3)return std::string(ui_prefix(s,glyphs));
    return std::string(ui_prefix(s,glyphs-3))+"...";
}
}
