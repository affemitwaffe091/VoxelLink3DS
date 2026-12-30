#pragma once
#include "compact_atlas.hpp"
#include <array>
namespace mc {
// Original synthetic scene materials shared between native renderer and host oracle.
inline BlockStyle bench_style(BlockState state,void*){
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
inline AtlasAlpha bench_alpha(uint32_t tile,void*){return tile==4?AtlasAlpha::cutout:tile==7?AtlasAlpha::blended:AtlasAlpha::opaque;}
inline const std::vector<AtlasGeometryElement>* bench_geometry(uint32_t id,void*){
 static const auto make=[](unsigned state){std::vector<AtlasGeometryElement> v;
   auto box=[&](std::array<uint8_t,3> lo,std::array<uint8_t,3> hi){AtlasGeometryElement e;e.from=lo;e.to=hi;for(auto& f:e.faces){f.tile=state;f.uv={0,0,16,16};}v.push_back(e);};
   box({0,0,0},{16,8,16});if(state==9)box({0,8,8},{16,16,16});return v;};
 static const auto slab=make(8),stairs=make(9);
 return id==8?&slab:id==9?&stairs:nullptr;
}
inline bool bench_atlas(TextureAtlas& atlas){
 if(!atlas.initialize())return false;
 for(unsigned id=0;id<10;++id){auto tile=diagnostic_tile(id);
   if(id==4)for(unsigned i=0;i<256;++i)if((i*17u+i/16u)%5==0)tile[i*4+3]=0;
   if(id==7)for(unsigned i=0;i<256;++i)tile[i*4+3]=144;
   if(!atlas.insert(id,tile.data(),tile.size()))return false;
 }
 return true;
}
}
