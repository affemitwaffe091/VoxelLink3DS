#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
#include <algorithm>
namespace mc {
// Independent CRC32C encoding of factual 779 HashOps neutral wire witnesses.
class ComponentHash {
    uint32_t crc_=0xffffffffu;
public:
    void byte(uint8_t v){crc_^=v;for(unsigned i=0;i<8;++i)crc_=(crc_>>1)^((crc_&1)?0x82f63b78u:0u);}
    void le32(uint32_t v){for(unsigned i=0;i<4;++i)byte(uint8_t(v>>(8*i)));}
    uint32_t value()const{return ~crc_;}
    static uint32_t integer(uint32_t v){ComponentHash h;h.byte(8);h.le32(v);return h.value();}
    static uint32_t ascii(std::string_view s){ComponentHash h;h.byte(12);h.le32(uint32_t(s.size()));for(unsigned char c:s){h.byte(c);h.byte(0);}return h.value();}
    static uint32_t list(const std::vector<uint32_t>& rows){ComponentHash h;h.byte(4);for(auto row:rows)h.le32(row);h.byte(5);return h.value();}
    static bool armor_trim(std::string_view material,std::string_view pattern,uint32_t& result){
        for(auto key:{material,pattern}){if(key.empty()||key.size()>192||key.find(':')==std::string_view::npos)return false;for(char c:key)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c=='/'||c==':'))return false;}
        return map({{ascii("material"),ascii(material)},{ascii("pattern"),ascii(pattern)}},result);
    }
    static bool banner_layers(const std::vector<std::pair<std::string_view,uint8_t>>& layers,uint32_t& result){
        static constexpr std::string_view dyes[]={"white","orange","magenta","light_blue","yellow","lime","pink","gray","light_gray","cyan","purple","blue","brown","green","red","black"};
        if(layers.size()>16)return false;
        std::vector<uint32_t> hashes;hashes.reserve(layers.size());
        for(const auto& layer:layers){
            if(layer.first.empty()||layer.first.size()>192||layer.second>=16||layer.first.find(':')==std::string_view::npos)return false;
            for(char c:layer.first)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c=='/'||c==':'))return false;
            uint32_t hash=0;if(!map({{ascii("pattern"),ascii(layer.first)},{ascii("color"),ascii(dyes[layer.second])}},hash))return false;
            hashes.push_back(hash);
        }
        result=list(hashes);return true;
    }
    static bool map(std::vector<std::pair<uint32_t,uint32_t>> rows,uint32_t& result){
        std::sort(rows.begin(),rows.end());for(size_t i=1;i<rows.size();++i)if(rows[i-1].first==rows[i].first)return false;
        ComponentHash h;h.byte(2);for(auto row:rows){h.le32(row.first);h.le32(row.second);}h.byte(3);result=h.value();return true;
    }
};
}
