#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>
namespace mc {
constexpr size_t chat_max_units=256,chat_max_bytes=chat_max_units*3;
// Decode a standard UTF-8 scalar, never reinterpret bytes as Latin-1 or
// modified UTF-8. Preserve caller bytes for protocol and signature.
inline bool chat_utf8_next(std::string_view text,size_t& pos,uint32_t& cp){
    if(pos>=text.size())return false;
    size_t i=pos;const unsigned lead=static_cast<uint8_t>(text[i++]);unsigned tail=0;uint32_t value=lead;
    if(lead<0x80){}
    else if(lead>=0xc2&&lead<=0xdf){tail=1;value=lead&31;}
    else if(lead>=0xe0&&lead<=0xef){tail=2;value=lead&15;}
    else if(lead>=0xf0&&lead<=0xf4){tail=3;value=lead&7;}
    else return false;
    if(tail>text.size()-i)return false;
    for(unsigned n=0;n<tail;++n){const unsigned b=static_cast<uint8_t>(text[i++]);if((b&0xc0)!=0x80)return false;value=(value<<6)|(b&63);}
    if((tail==1&&value<0x80)||(tail==2&&value<0x800)||(tail==3&&value<0x10000)||
       value>0x10ffff||(value>=0xd800&&value<=0xdfff))return false;
    cp=value;pos=i;return true;
}
inline bool valid_chat_utf8(std::string_view text,size_t max_units=chat_max_units,bool allow_empty=false){
    if(max_units>1024||(!allow_empty&&text.empty())||text.size()>max_units*3)return false;
    size_t units=0,pos=0;
    while(pos<text.size()){
        uint32_t cp=0;if(!chat_utf8_next(text,pos,cp))return false;
        // No console controls, legacy formatting controls, bidi spoofing
        // controls, line separators or Unicode noncharacters.
        if(cp<32||cp==127||(cp>=0x80&&cp<0xa0)||cp==0xa7||cp==0x61c||cp==0x200e||cp==0x200f||
           (cp>=0x2028&&cp<=0x202e)||(cp>=0x2066&&cp<=0x2069)||cp==0xfeff||
           (cp>=0xfdd0&&cp<=0xfdef)||(cp&0xffff)>=0xfffe)return false;
        units+=cp>0xffff?2:1;if(units>max_units)return false;
    }
    return true;
}
// Brigadier offsets are Java UTF-16 code units, not bytes. Never split a
// supplementary scalar/surrogate pair or alter original encoded text.
inline bool chat_utf16_offset(std::string_view text,size_t units,size_t& out){
    size_t pos=0,seen=0;
    while(seen<units&&pos<text.size()){
        uint32_t cp=0;if(!chat_utf8_next(text,pos,cp))return false;
        seen+=cp>0xffff?2:1;
    }
    if(seen!=units)return false;
    out=pos;return true;
}
}
