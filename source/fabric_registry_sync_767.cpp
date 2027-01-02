#include "fabric_registry_sync_767.hpp"
#include <algorithm>
#include <limits>
#include <set>
namespace mc { namespace {
struct Reader {
 const std::vector<uint8_t>& b;size_t p=0;
 bool var(uint32_t& v){v=0;for(unsigned i=0;i<5;i++){if(p==b.size())return false;uint8_t x=b[p++];if(i==4&&(x&0xf0))return false;v|=uint32_t(x&127)<<(7*i);if(!(x&128))return i==0||(x&127)!=0;}return false;}
 bool count(uint32_t& v,uint32_t max,bool nonzero=false){return var(v)&&v<=max&&(!nonzero||v);}
 bool word(std::string& s,bool ns){uint32_t n;if(!count(n,ns?128:384)||n>b.size()-p||(!ns&&!n))return false;s.assign(reinterpret_cast<const char*>(b.data()+p),n);p+=n;
  if(ns&&s.empty())s="minecraft";
  for(char c:s)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||(!ns&&c=='/')))return false;
  return true;}
};
bool decode(const std::vector<uint8_t>& bytes,std::vector<FabricTable767>& result){
 Reader r{bytes};uint32_t groups;size_t total=0;std::set<std::string> registry_names,group_names;
 if(!r.count(groups,128,true))return false;
 for(uint32_t g=0;g<groups;g++){std::string ns;uint32_t count;if(!r.word(ns,true)||!group_names.insert(ns).second||!r.count(count,FabricRegistrySync767::table_max,true)||count>FabricRegistrySync767::table_max-result.size())return false;
  for(uint32_t t=0;t<count;t++){std::string path;uint32_t nsg;if(!r.word(path,false)||!r.count(nsg,128))return false;FabricTable767 table{ns+":"+path,{}};
   if(!registry_names.insert(table.registry).second)return false;
   int64_t last=0;std::set<std::string> namespaces;
   for(uint32_t n=0;n<nsg;n++){std::string en;uint32_t bulks;if(!r.word(en,true)||!namespaces.insert(en).second||!r.count(bulks,FabricRegistrySync767::entry_max,true))return false;
    for(uint32_t k=0;k<bulks;k++){uint32_t diff,num;if(!r.var(diff)||!r.count(num,FabricRegistrySync767::entry_max,true)||num>FabricRegistrySync767::entry_max-total)return false;
     const int64_t signed_diff=diff<=INT32_MAX?int64_t(diff):int64_t(diff)-0x100000000LL;
     const int64_t start=last+signed_diff;
     if(start<0||start+num-1>1048575)return false;
     for(uint32_t j=0;j<num;j++){std::string ep;if(!r.word(ep,false))return false;ep=en+":"+ep;table.entries.push_back({uint32_t(start+j),std::move(ep)});}
     total+=num;last=start+num-1;
    }
   }
   // Sort names in-place first instead of holding a second name set: large
   // modpacks must not duplicate every allocated identifier at configuration.
   std::sort(table.entries.begin(),table.entries.end(),[](auto&a,auto&b){return a.name<b.name;});
   for(size_t i=1;i<table.entries.size();i++)if(table.entries[i-1].name==table.entries[i].name)return false;
   std::sort(table.entries.begin(),table.entries.end(),[](auto&a,auto&b){return a.raw<b.raw;});
   for(size_t i=1;i<table.entries.size();i++)if(table.entries[i-1].raw==table.entries[i].raw)return false;
   result.push_back(std::move(table));
  }
 }
 return r.p==bytes.size();
}
}
void FabricRegistrySync767::clear(){generation_=0;complete_=rejected_=false;fragments_=0;std::vector<uint8_t>().swap(bytes_);std::vector<FabricTable767>().swap(tables_);}
void FabricRegistrySync767::begin(uint64_t gen){clear();generation_=gen;}
FabricFragment767 FabricRegistrySync767::receive(uint64_t gen,const uint8_t* data,size_t size){
 if(!gen||gen!=generation_)return FabricFragment767::stale;
 auto reject=[&](){rejected_=true;complete_=false;std::vector<uint8_t>().swap(bytes_);tables_.clear();return FabricFragment767::rejected;};
 if(complete_||rejected_||size>fragment_max||size>total_max-bytes_.size()||++fragments_>128||(size&&!data))return reject();
 if(size){bytes_.insert(bytes_.end(),data,data+size);return FabricFragment767::more;}
 std::vector<FabricTable767> tmp;if(!decode(bytes_,tmp))return reject();std::vector<uint8_t>().swap(bytes_);tables_=std::move(tmp);complete_=true;return FabricFragment767::complete;
}
void NativeRegistryRemap767::clear(){generation_=0;std::vector<Map>().swap(maps_);}
bool NativeRegistryRemap767::install(uint64_t gen,const FabricRegistrySync767& sync,const NativeRegistryFacts767& facts){
 if(!gen||ready(gen)||!sync.completed(gen)||!facts.entry)return false;
 std::vector<Map> tmp;size_t total_states=0;
 for(const auto& t:sync.tables()){Map m;m.registry=t.registry;bool stateful=t.registry=="minecraft:block"||t.registry=="minecraft:fluid";uint32_t state_raw=0;
  for(auto& e:t.entries){uint32_t local;if(!facts.entry(facts.context,t.registry,e.name,local))return false;m.inbound.push_back({e.raw,local});m.outbound.push_back({local,e.raw});
   if(stateful){std::vector<uint32_t> states;if(!facts.states||!facts.states(facts.context,t.registry,e.name,states)||states.empty()||states.size()>262144-total_states)return false;total_states+=states.size();for(uint32_t s:states){m.state_in.push_back({state_raw,s});m.state_out.push_back({s,state_raw++});}}
  }
  auto unique_sort=[](std::vector<Pair>& p){std::sort(p.begin(),p.end(),[](auto&a,auto&b){return a.key<b.key;});return std::adjacent_find(p.begin(),p.end(),[](auto&a,auto&b){return a.key==b.key;})==p.end();};
  if(!unique_sort(m.outbound)||!unique_sort(m.state_out))return false;
  tmp.push_back(std::move(m));
 }
 maps_=std::move(tmp);generation_=gen;return true;
}
bool NativeRegistryRemap767::has_registry(uint64_t gen,std::string_view registry)const{
 return ready(gen)&&std::any_of(maps_.begin(),maps_.end(),[&](const auto& m){return m.registry==registry;});
}
RegistryMappingView NativeRegistryRemap767::view(uint64_t gen)const{
 if(!ready(gen))return {767};
 return {767,this,gen,
  [](const void* self,uint64_t g){return static_cast<const NativeRegistryRemap767*>(self)->ready(g);},
  [](const void* self,uint64_t g,std::string_view r){return static_cast<const NativeRegistryRemap767*>(self)->has_registry(g,r);},
  [](const void* self,uint64_t g,std::string_view r,uint32_t x,uint32_t& y,bool state,bool out){return static_cast<const NativeRegistryRemap767*>(self)->lookup(g,r,x,y,state,out);}};
}
bool NativeRegistryRemap767::lookup(uint64_t gen,std::string_view reg,uint32_t k,uint32_t& v,bool state,bool out)const{
 if(!ready(gen))return false;
 for(auto&m:maps_)if(m.registry==reg){const auto& a=state?(out?m.state_out:m.state_in):(out?m.outbound:m.inbound);auto i=std::lower_bound(a.begin(),a.end(),k,[](auto&p,uint32_t x){return p.key<x;});if(i==a.end()||i->key!=k)return false;v=i->value;return true;}
 return false;
}
bool NativeRegistryRemap767::inbound(uint64_t g,std::string_view r,uint32_t w,uint32_t& l)const{return lookup(g,r,w,l,false,false);}
bool NativeRegistryRemap767::outbound(uint64_t g,std::string_view r,uint32_t l,uint32_t& w)const{return lookup(g,r,l,w,false,true);}
bool NativeRegistryRemap767::state_inbound(uint64_t g,std::string_view r,uint32_t w,uint32_t& l)const{return lookup(g,r,w,l,true,false);}
bool NativeRegistryRemap767::state_outbound(uint64_t g,std::string_view r,uint32_t l,uint32_t& w)const{return lookup(g,r,l,w,true,true);}
}
