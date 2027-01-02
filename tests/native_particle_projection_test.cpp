#include "native_particle_projection.hpp"
#include "particle_sprite_catalog.hpp"
#include <cassert>
#include <sstream>
#include <fstream>
#include <cstdio>
static bool load(const std::vector<uint8_t>& v,mc::ParticleSpriteCatalog& a){std::istringstream s(std::string(v.begin(),v.end()),std::ios::binary);return a.load(s,779);}
int main(int argc,char** argv){assert(argc==3);mc::NativeAssetArchive arc;mc::ResourceProgress p;assert(arc.open_verified(argv[1],779,p));std::vector<uint8_t> v,layer;mc::NativeParticleReport r;assert(mc::project_native_particle_sprites(arc,779,p,v,r)&&r.represented==115&&r.unsupported==13);mc::ParticleSpriteCatalog a;assert(load(v,a)&&a.count()==115);uint16_t first,last;assert(a.frame(0,0,first)&&a.frame(0,1,last)&&first==last&&!a.frame(1,0,first));mc::LocalResourcePack pack;std::ifstream zip(argv[2],std::ios::binary);assert(pack.load(zip,"",true)&&arc.set_resource_layers({&pack}));assert(mc::project_native_particle_sprites(arc,779,p,layer,r)&&load(layer,a)&&a.frame(0,0,first)&&!a.frame(1,0,last)&&a.tiles()[first][0]==17&&a.tiles()[first][1]==191);layer.push_back(1);assert(!load(layer,a)&&a.count()==115);printf("Exact owner 115 particle sprite types, 13 dynamic/non-declared fallback, %u frames (%llu bytes), local sprite priority PASS\n",r.tiles,(unsigned long long)r.bytes);}
