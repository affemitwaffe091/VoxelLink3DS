#include "vanilla_blockstate_names.hpp"
#include <algorithm>
#include <iterator>
#include <utility>
namespace mc { namespace {
struct StateBlock{uint16_t first,count;const char* name;const char* properties;};constexpr StateBlock blocks[]={
#include "vanilla_block_ids_779.inc"
};
constexpr uint16_t defaults[]={
#include "vanilla_block_defaults_779.inc"
};
static_assert(std::size(blocks)==1311&&std::size(blocks)==std::size(defaults));
const StateBlock* block_name(std::string_view name){if(name.empty()||name.size()>192)return nullptr;for(auto& b:blocks)if(name==b.name)return &b;return nullptr;}
const StateBlock* block_id(uint32_t id){auto it=std::upper_bound(std::begin(blocks),std::end(blocks),id,[](uint32_t n,const StateBlock& b){return n<b.first;});if(it==std::begin(blocks))return nullptr;--it;return id-it->first<it->count?it:nullptr;}
size_t choices(std::string_view values){return values.empty()?0:1+size_t(std::count(values.begin(),values.end(),'|'));}
std::string_view value_at(std::string_view values,size_t index){for(;index>0;--index){auto p=values.find('|');if(p==values.npos)return {};values.remove_prefix(p+1);}auto p=values.find('|');return values.substr(0,p);}
}
bool canonical_blockstate_779(uint32_t id,CanonicalBlockState779& out){auto* b=block_id(id);if(!b)return false;CanonicalBlockState779 next;next.name=b->name;unsigned local=id-b->first;std::string_view properties(b->properties);
 while(!properties.empty()){auto sep=properties.rfind(';');auto term=sep==properties.npos?properties:properties.substr(sep+1);auto eq=term.find('=');if(eq==term.npos||!eq||next.properties.size()>=16)return false;auto values=term.substr(eq+1);auto n=choices(values);if(!n)return false;auto v=value_at(values,local%n);if(v.empty())return false;local/=unsigned(n);next.properties.push_back({term.substr(0,eq),v});properties=sep==properties.npos?std::string_view{}:properties.substr(0,sep);}
 if(local)return false;
 std::reverse(next.properties.begin(),next.properties.end());out=std::move(next);return true;}
bool canonical_blockstate_id_779(std::string_view name,const std::vector<BlockStatePropertyView>& input,uint32_t& id){auto* b=block_name(name);if(!b||input.size()>16)return false;unsigned local=0,product=1,used=0;std::string_view properties(b->properties);
 while(!properties.empty()){auto sep=properties.find(';');auto term=properties.substr(0,sep);auto eq=term.find('=');if(eq==term.npos||!eq)return false;auto key=term.substr(0,eq),values=term.substr(eq+1);size_t n=choices(values);if(!n||n>b->count||product>b->count/n)return false;size_t matches=0,index=0;for(auto& p:input)if(p.key==key){++matches;for(index=0;index<n;++index)if(p.value==value_at(values,index))break;if(index==n)return false;}if(matches!=1)return false;++used;local=unsigned(local*n+index);product*=unsigned(n);properties=sep==properties.npos?std::string_view{}:properties.substr(sep+1);}
 if(used!=input.size()||product!=b->count||local>=b->count)return false;
 id=b->first+local;return true;}
bool canonical_default_blockstate_779(std::string_view name,uint32_t& id){auto* b=block_name(name);if(!b)return false;auto n=defaults[size_t(b-blocks)];if(n<b->first||unsigned(n-b->first)>=b->count)return false;id=n;return true;}
}
