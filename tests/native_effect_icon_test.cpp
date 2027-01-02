#include "native_effect_icon_projection.hpp"
#include "effect_icon_catalog.hpp"
#include "mod_texture.hpp"
#include <memory>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <iterator>
#include <algorithm>
static bool load(const std::vector<uint8_t>& v,mc::EffectIconCatalog& c){std::istringstream s(std::string(v.begin(),v.end()),std::ios::binary);return c.load(s,779);}
int main(int argc,char** argv){assert(argc==3);std::string root=argv[2];mc::NativeAssetArchive arc;mc::ResourceProgress p;assert(arc.open_verified(argv[1],779,p));std::vector<uint8_t> v;mc::NativeEffectIconReport r;assert(mc::project_native_effect_icons(arc,779,p,v,r)&&r.represented==41&&!r.resampled&&r.bytes==53228);std::ifstream original(root+"/owner-oracle.vme",std::ios::binary);std::vector<uint8_t> oracle((std::istreambuf_iterator<char>(original)),{});assert(oracle==v);mc::EffectIconCatalog catalog;assert(load(v,catalog)&&catalog.size()==41);for(unsigned i=0;i<41;++i)assert(catalog.lookup_name(mc::canonical_mob_effect_name_779(i))==catalog.lookup_canonical_id(i));assert(!catalog.lookup_name("demo:speed")&&!catalog.lookup_canonical_id(41));auto speed=*catalog.lookup_name("minecraft:speed"),freezing=*catalog.lookup_name("minecraft:freezing");mc::LocalResourcePack upper,animated;std::ifstream a(root+"/override.zip",std::ios::binary),b(root+"/animated.zip",std::ios::binary);assert(upper.load(a,"",true)&&animated.load(b,"",true)&&arc.set_resource_layers({&upper}));assert(mc::project_native_effect_icons(arc,779,p,v,r)&&r.resampled==1&&load(v,catalog));auto* changed=catalog.lookup_name("minecraft:speed");assert(changed&&*changed!=speed&&(*changed)[0]==19&&(*changed)[1]==180&&(*changed)[3]==230&&*catalog.lookup_name("minecraft:freezing")==freezing);auto saved=v;assert(arc.set_resource_layers({&animated})&&!mc::project_native_effect_icons(arc,779,p,v,r)&&v==saved);p.cancel.store(true);assert(!mc::project_native_effect_icons(arc,779,p,v,r)&&v==saved);v.push_back(1);assert(!load(v,catalog)&&catalog.size()==41);std::puts("Exact 41 owner-local effect icons, selected replacement resample, animated refusal, cancellation and transactional parser PASS");}
