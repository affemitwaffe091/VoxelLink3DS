#include "block_emission.hpp"
#include <string_view>
namespace mc {
namespace {
bool u32(std::istream& in,uint32_t& v){
    v=0;for(unsigned i=0;i<4;++i){int c=in.get();if(c<0)return false;v|=uint32_t(c)<<(i*8);}
    return true;
}
}
bool BlockEmissionTable::load(std::istream& in,uint32_t expected,bool verified){
    if(!verified){states_.clear();return false;}
    char magic[4]{};uint32_t protocol=0,count=0;
    if(!in.read(magic,4)||std::string_view(magic,4)!="VLE1"||!u32(in,protocol)||!u32(in,count)||protocol!=expected||count==0||count>65536)return false;
    std::vector<uint8_t> next(count);
    if(!in.read(reinterpret_cast<char*>(next.data()),count)||in.get()!=std::char_traits<char>::eof()||in.bad())return false;
    for(uint8_t v:next)if(v>15&&v!=255)return false;
    states_.swap(next);return true;
}
bool BlockEmissionTable::emission(BlockState state,uint8_t& out)const{
    if(state>=states_.size()||states_[state]>15)return false;
    out=states_[state];return true;
}
}
