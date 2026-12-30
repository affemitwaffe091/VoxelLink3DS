#include "biome_tints.hpp"
namespace mc {
namespace {
constexpr uint32_t absent=0x1000000;
bool color_value(std::string_view token,uint32_t& out){
    if(token=="-"){out=absent;return true;}
    if(token.size()!=6)return false;
    uint32_t value=0;
    for(char c:token){
        unsigned digit=c>='0'&&c<='9'?unsigned(c-'0'):c>='a'&&c<='f'?unsigned(c-'a'+10):16;
        if(digit>=16)return false;
        value=(value<<4)|digit;
    }
    out=value;return true;
}
bool line_read(std::istream& in,std::string& line,size_t& total){
    line.clear();for(;;){int ch=in.get();if(ch=='\n')return ++total<=128*1024;
        if(ch<32||ch>126||line.size()>=256||++total>128*1024)return false;
        line.push_back(char(ch));
    }
}
}
bool BiomeTintTable::load(std::istream& in,uint32_t expected){
    std::map<std::string,Colors,std::less<>> next;std::string line;size_t total=0;
    if(!line_read(in,line,total))return false;
    const size_t count=line=="VBT1 "+std::to_string(expected)?5:line=="VBT2 "+std::to_string(expected)?7:0;
    if(count==0)return false;
    while(line_read(in,line,total)){
        if(line=="END"){
            if(in.get()!=std::char_traits<char>::eof()||in.bad())return false;
            named_.swap(next);bound_.clear();generation_=0;return true;
        }
        if(next.size()>=512)return false;
        const auto sep=line.find(' ');if(sep==line.npos)return false;
        auto name=line.substr(0,sep);if(!valid_mod_id(name))return false;
        Colors c{};c.rgb.fill(absent);size_t start=sep+1;
        for(size_t i=0;i<count;++i){
            auto end=line.find(' ',start);
            if((i+1==count)!=(end==line.npos)||!color_value(std::string_view(line).substr(start,end==line.npos?end:end-start),c.rgb[i]))return false;
            if(end!=line.npos)start=end+1;
        }
        if(!next.emplace(std::move(name),c).second)return false;
    }
    return false;
}
bool BiomeTintTable::bind(const ModRegistry& registry,bool verified){
    bound_.clear();generation_=0;if(!verified||named_.empty())return false;
    for(const auto& row:named_){
        auto entry=registry.find_name("minecraft:worldgen/biome",row.first);
        if(entry)bound_.emplace(entry->id,row.second);
    }
    generation_=registry.generation();return !bound_.empty();
}
BiomeEnvironment BiomeTintTable::environment(const WorldLighting& lighting,int32_t x,int32_t y,int32_t z)const{
    BiomeEnvironment env{};
    uint32_t biome=0;
    const auto pos=section_position(x,y,z);
    if(!lighting.biome(pos,unsigned(x-pos.x*16),unsigned(y-pos.y*16),unsigned(z-pos.z*16),biome))return env;
    env.known_sky=color(biome,BiomeTintKind::sky,env.sky);
    env.known_fog=color(biome,BiomeTintKind::fog,env.fog);
    env.known_water_fog=color(biome,BiomeTintKind::water_fog,env.water_fog);
    return env;
}

}
