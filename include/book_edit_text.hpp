#pragma once
#include "chat_utf8.hpp"
#include <string>
#include <vector>
namespace mc {
inline bool valid_book_page(std::string_view text){
    if(text.size()>3072)return false;
    size_t units=0,pos=0;
    while(pos<text.size()){
        uint32_t cp=0;if(!chat_utf8_next(text,pos,cp))return false;
        if((cp<32&&cp!=9&&cp!=10&&cp!=13)||cp==127||(cp>=0x80&&cp<0xa0)||cp==0xa7||cp==0x61c||cp==0x200e||cp==0x200f||(cp>=0x2028&&cp<=0x202e)||(cp>=0x2066&&cp<=0x2069)||cp==0xfeff||(cp>=0xfdd0&&cp<=0xfdef)||(cp&0xffff)>=0xfffe)return false;
        units+=cp>0xffff?2:1;if(units>1024)return false;
    }
    return true;
}
inline bool valid_book_edit(const std::vector<std::string>& pages,std::string_view title){
    if(pages.size()>100||(!title.empty()&&!valid_chat_utf8(title,32)))return false;
    size_t bytes=title.size();for(const auto& page:pages){if(!valid_book_page(page))return false;bytes+=page.size();if(bytes>32768)return false;}
    return true;
}
}
