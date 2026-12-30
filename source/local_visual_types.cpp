#include "local_visual_types.hpp"
#include <sstream>
#include <limits>
namespace mc {
namespace {
bool bounded_line(std::istream& in,std::string& line){
    line.clear();
    for(size_t n=0;n<=256;++n){int c=in.get();if(c=='\n')return true;if(c==EOF||n==256)return false;line.push_back(char(c));}
    return false;
}
}
bool LocalVisualTypes::load(std::istream& in,uint32_t protocol,bool verified){
    if(!verified||!protocol)return false;
    std::string line;if(!bounded_line(in,line)||line!="VRS1 "+std::to_string(protocol))return false;
    std::vector<ModEntry> entities,blocks;size_t bytes=line.size()+1;bool ended=false;
    while(bounded_line(in,line)){
        if(line.size()>256||bytes>65536-line.size()-1)return false;
        bytes+=line.size()+1;
        if(line=="END"){ended=true;break;}
        std::istringstream row(line);std::string registry,id,name,extra;
        if(!(row>>registry>>id>>name)||row>>extra||id.empty()||id.size()>5||!valid_mod_id(name))return false;
        uint32_t n=0;for(char c:id){if(c<'0'||c>'9')return false;n=n*10+unsigned(c-'0');}
        if(n>65535)return false;
        auto* list=registry=="minecraft:entity_type"?&entities:registry=="minecraft:block_entity_type"?&blocks:nullptr;
        if(!list||list->size()>=1024)return false;
        list->push_back({n,std::move(name)});
    }
    if(!ended||in.peek()!=EOF||in.bad()||entities.empty()||blocks.empty())return false;
    ModRegistry next;
    if(!next.replace("minecraft:entity_type",entities)||!next.replace("minecraft:block_entity_type",blocks))return false;
    types_=std::move(next);return true;
}
const char* LocalVisualTypes::name(std::string_view registry,uint32_t id)const{
    const auto* t=types_.find_id(registry,id);return t?t->name.c_str():nullptr;
}
}
