#include "indexed_quads.hpp"
#include "bench_worlds.hpp"
#include "mesh_empty.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include <chrono>
#include <set>
#include <tuple>
using namespace mc;
static BlockStyle style(BlockState state,void*){
 switch(state){
 case 0:return {0,0,0,0,false,false,false};
 case 1:return {.31f,.65f,.23f,1,true,true,true};
 case 2:return {.49f,.31f,.16f,1,true,true,true};
 case 3:return {.48f,.50f,.53f,1,true,true,true};
 case 4:return {.26f,.58f,.20f,1,true,false,false};
 case 5:return {.45f,.28f,.13f,1,true,true,true};
 case 6:return {.68f,.57f,.43f,1,true,true,true};
 case 7:return {.40f,.60f,.80f,1,true,false,false,true};
 case 8:return {.65f,.43f,.25f,1,true,false,false};
 case 9:return {.54f,.56f,.58f,1,true,false,false};
 default:return placeholder_style(state,nullptr);
 }
}
static AtlasAlpha alpha(std::uint32_t t,void*){return t==4?AtlasAlpha::cutout:t==7?AtlasAlpha::blended:AtlasAlpha::opaque;}
static const std::vector<AtlasGeometryElement>* geometry(std::uint32_t id,void*){
 static auto make=[](unsigned state){std::vector<AtlasGeometryElement> v;
 auto box=[&](std::array<uint8_t,3> lo,std::array<uint8_t,3> hi){AtlasGeometryElement e;e.from=lo;e.to=hi;for(auto& f:e.faces){f.tile=state;f.uv={0,0,16,16};}v.push_back(e);};
 box({0,0,0},{16,8,16});if(state==9)box({0,8,8},{16,16,16});return v;};
 static auto slab=make(8),stairs=make(9);
 return id==8?&slab:id==9?&stairs:nullptr;
}
static bool eq(CompactVertex a,CompactVertex b){
 auto x=compact_to_float(a),y=compact_to_float(b);
 return x.x==y.x&&x.y==y.y&&x.z==y.z&&x.r==y.r&&x.g==y.g&&x.b==y.b&&x.a==y.a&&x.u==y.u&&x.v==y.v;
}
static bool cyclic(const CompactVertex* a,const CompactVertex* b){
 for(unsigned shift=0;shift<3;++shift)if(eq(a[0],b[shift])&&eq(a[1],b[(shift+1)%3])&&eq(a[2],b[(shift+2)%3]))return true;
 return false;
}
int main(int argc,char** argv){
 const bool weld=argc==2&&std::strcmp(argv[1],"--weld-study")==0;
 const bool pool_sizes=argc==2&&std::strcmp(argv[1],"--pool-sizes")==0;
 std::vector<uint16_t> idx(shared_quad_index_bytes/2);
 assert(fill_shared_quad_indices(idx.data(),idx.size()));
 assert(!fill_shared_quad_indices(idx.data(),idx.size()+6));
 assert(idx.back()==31999);
 TextureAtlas atlas;assert(atlas.initialize());
 for(unsigned id=0;id<10;++id){auto pixels=diagnostic_tile(id);assert(atlas.insert(id,pixels.data(),pixels.size()));}
 std::size_t verified=0;
 for(unsigned radius:{4u,6u,8u})for(unsigned scene=0;scene<6;++scene){
  auto k=BenchWorld(scene);
  auto plan=bench_positions(radius);World world(12u*1024u*1024u,8192);
  std::array<BlockState,SECTION_VOLUME> data{};
  for(auto p:plan){generate_bench_section(k,p,data);assert(world.put_section(p,data.data()));}
  size_t quads=0,sections=0,blend=0,invalid=0,custom=0,unique=0;
  auto t0=std::chrono::steady_clock::now();
  for(auto p:plan){
   if(definitely_empty_section_mesh(world,p,style,nullptr,geometry,nullptr))continue;
   auto m=build_compact_mesh(capture_section_mesh(world,p),atlas,48000,style,nullptr,nullptr,nullptr,0,geometry,nullptr,alpha,nullptr);
   if(!m.stats.complete){++invalid;continue;}
   if(m.vertices.empty())continue;
   if(pool_sizes&&radius==8)printf("SIZE,%s,%d,%d,%d,%zu\n",bench_world_name(k),p.x,p.y,p.z,m.vertices.size()/6*96);
   ++sections;quads+=m.vertices.size()/6;blend+=(m.vertices.size()-m.stats.opaque_vertices)/6;
   assert(can_index_quads(m));
   if(weld){
    using Key=std::tuple<int,int,int,unsigned,unsigned,unsigned,unsigned,int,int>;
    std::set<Key> opaque,blended;
    for(size_t n=0;n<m.vertices.size();++n){
      auto c=m.vertices[n];int scale=c.pad==1?1:16;
      Key key{int(c.x)*scale,int(c.y)*scale,int(c.z)*scale,c.r,c.g,c.b,c.a,c.u,c.v};
      auto& set=n<m.stats.opaque_vertices?opaque:blended;set.insert(key);
    }
    unique+=opaque.size()+blended.size();
   }
   for(std::size_t i=0;i<m.vertices.size();i+=6){
    std::array<CompactVertex,4> four{};
    assert(index_quad(m.vertices.data()+i,four));
    // Independent expansion of shared index buffer, preserve cyclic winding.
    CompactVertex reconstructed[6];auto base=i/6*4;
    for(unsigned j=0;j<6;++j)reconstructed[j]=four[idx[i+j]-base];
    assert(cyclic(m.vertices.data()+i,reconstructed)&&cyclic(m.vertices.data()+i+3,reconstructed+3));
    if(four[0].pad)++custom;
    ++verified;
   }
  }
  auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
  auto base=quads*6*sizeof(TexturedVertex),indexed=indexed_float_bytes(quads*6)+shared_quad_index_bytes;
  if(weld)printf("weld %s r%u: unique=%zu of %zu, paired24 shared=%zu per-section-weld=%zu diff=%.2f%%\n",bench_world_name(k),radius,unique,quads*4,quads*96+96000,unique*24+quads*12,100.0*(double(quads*96+96000)-double(unique*24+quads*12))/double(quads*96+96000));
  printf("%s,r%u,nonempty=%zu,quads=%zu,blended=%zu,custom=%zu,incomplete=%zu,base=%zu,indexed=%zu,save=%.2f%%,budget8=%d/%d,budget12=%d/%d,budget16=%d/%d,hostms=%.1f\n",
    bench_world_name(k),radius,sections,quads,blend,custom,invalid,base,indexed,base?100.0*(double(base)-double(indexed))/base:0.0,
    base<=8u*1024*1024,indexed<=8u*1024*1024,
    base<=12u*1024*1024,indexed<=12u*1024*1024,
    base<=16u*1024*1024,indexed<=16u*1024*1024,ms);
 }
 CompactVertex invalid[6]{};invalid[3].x=7;std::array<CompactVertex,4> out{};
 assert(!index_quad(invalid,out));
 printf("PASS %zu equivalent quads, exact per-corner attributes, original winding and all passes\n",verified);
}
