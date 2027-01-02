#pragma once
#include "component_hash.hpp"
#include "chat_utf8.hpp"
#include <string_view>
namespace mc {
// Exact HashOps UTF-16LE string identity. The caller must pass the original
// decoded text, not a sanitized/truncated reader projection.
inline bool book_text_hash(std::string_view text,uint32_t& result){
    if(text.size()>131072)return false;
    size_t units=0,pos=0;uint32_t cp=0;
    while(pos<text.size()){if(!chat_utf8_next(text,pos,cp))return false;units+=cp>0xffff?2:1;if(units>65535)return false;}
    ComponentHash h;h.byte(12);h.le32(uint32_t(units));pos=0;
    auto unit=[&](uint16_t v){h.byte(uint8_t(v));h.byte(uint8_t(v>>8));};
    while(pos<text.size()){if(!chat_utf8_next(text,pos,cp))return false;if(cp>0xffff){cp-=0x10000;unit(uint16_t(0xd800+(cp>>10)));unit(uint16_t(0xdc00+(cp&1023)));}else unit(uint16_t(cp));}
    result=h.value();return true;
}
inline bool book_filterable_hash(std::string_view raw,const std::string_view* filtered,uint32_t& result){
    uint32_t hash=0;if(!book_text_hash(raw,hash))return false;
    std::vector<std::pair<uint32_t,uint32_t>> fields{{ComponentHash::ascii("raw"),hash}};
    if(filtered){if(!book_text_hash(*filtered,hash))return false;fields.emplace_back(ComponentHash::ascii("filtered"),hash);}
    return ComponentHash::map(std::move(fields),result);
}
inline bool writable_book_hash(const std::vector<uint32_t>& page_hashes,uint32_t& result){
    if(page_hashes.size()>100)return false;
    if(page_hashes.empty())return ComponentHash::map({},result);
    return ComponentHash::map({{ComponentHash::ascii("pages"),ComponentHash::list(page_hashes)}},result);
}
inline bool written_literal_book_hash(uint32_t title_hash,std::string_view author,uint32_t generation,const std::vector<uint32_t>& page_hashes,bool resolved,uint32_t& result){
    if(generation>3||page_hashes.size()>100)return false;
    uint32_t author_hash=0;if(!book_text_hash(author,author_hash))return false;
    std::vector<std::pair<uint32_t,uint32_t>> fields{{ComponentHash::ascii("title"),title_hash},{ComponentHash::ascii("author"),author_hash}};
    if(generation)fields.emplace_back(ComponentHash::ascii("generation"),ComponentHash::integer(generation));
    if(!page_hashes.empty())fields.emplace_back(ComponentHash::ascii("pages"),ComponentHash::list(page_hashes));
    if(resolved){ComponentHash h;h.byte(13);h.byte(1);fields.emplace_back(ComponentHash::ascii("resolved"),h.value());}
    return ComponentHash::map(std::move(fields),result);
}
}
