#pragma once
#include "block_entity_visuals.hpp"
#include "vanilla_blockstate_names.hpp"
#include <cassert>
#include <cstring>
using namespace mc;
namespace piston_fixture {
using B=std::vector<uint8_t>;
void u32(B& b,uint32_t v){for(int i=3;i>=0;--i)b.push_back(uint8_t(v>>(i*8)));}
void str(B& b,std::string_view s){b.push_back(uint8_t(s.size()>>8));b.push_back(uint8_t(s.size()));b.insert(b.end(),s.begin(),s.end());}
void field(B& b,uint8_t type,std::string_view name){b.push_back(type);str(b,name);}
B tag(std::string_view name,const std::vector<PistonStateProperty>& props,bool has_props,unsigned facing,float progress,bool extending,bool source){B b{10};field(b,10,"blockState");field(b,8,"Name");str(b,name);if(has_props){field(b,10,"Properties");for(const auto& p:props){field(b,8,p.key);str(b,p.value);}b.push_back(0);}b.push_back(0);field(b,3,"facing");u32(b,facing);field(b,5,"progress");uint32_t raw;std::memcpy(&raw,&progress,4);u32(b,raw);field(b,1,"extending");b.push_back(extending);field(b,1,"source");b.push_back(source);b.push_back(0);return b;}
bool resolve(std::string_view name,const std::vector<PistonStateProperty>& properties,bool def,uint32_t& id,const void*){if(def)return canonical_default_blockstate_779(name,id);std::vector<BlockStatePropertyView> v;for(const auto& p:properties)v.push_back({p.key,p.value});return canonical_blockstate_id_779(name,v,id);}
std::string_view prop(uint32_t state,std::string_view name){CanonicalBlockState779 s;assert(canonical_blockstate_779(state,s));for(const auto& p:s.properties)if(p.key==name)return p.value;return {};}
}
