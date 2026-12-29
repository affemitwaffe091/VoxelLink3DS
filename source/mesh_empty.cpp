#include "mesh_empty.hpp"
namespace mc {
bool definitely_empty_section_mesh(const World& world,SectionPos p,BlockStyleResolver style,void* sc,AtlasGeometryResolver geometry,void* gc){
 const auto* center=world.section(p);if(!center||!style)return false;
 struct Context{BlockStyleResolver style;void* sc;AtlasGeometryResolver geo;void* gc;} ctx{style,sc,geometry,gc};
 auto invisible=[](BlockState state,void* c){
   auto& a=*static_cast<Context*>(c);
   return !a.style(state,a.sc).visible&&!(a.geo&&a.geo(state,a.gc));
 };
 if(center->all_palette_states(invisible,&ctx))return true;
 auto solid=[](BlockState state,void* c){
   auto& a=*static_cast<Context*>(c);auto s=a.style(state,a.sc);
   return s.visible&&s.occludes&&s.a>=1.f&&!s.blended&&!(a.geo&&a.geo(state,a.gc));
 };
 if(!center->all_palette_states(solid,&ctx))return false;
 auto occludes=[](BlockState state,void* c){
   auto& a=*static_cast<Context*>(c);return a.style(state,a.sc).occludes;
 };
 for(int axis=0;axis<3;++axis)for(int dir:{-1,1}){
   int q[]={p.x,p.y,p.z};q[axis]+=dir;
   const auto* n=world.section({q[0],q[1],q[2]});if(!n)return false;
   if(n->all_palette_states(occludes,&ctx))continue;
   // A mixed neighbor only needs a completely occluding shared face.
   int u=(axis+1)%3,v=(axis+2)%3;
   unsigned block[3]{};block[axis]=dir<0?15:0;
   for(unsigned j=0;j<16;++j)for(unsigned i=0;i<16;++i){
     block[u]=i;block[v]=j;
     if(!occludes(n->get(block[0],block[1],block[2]),&ctx))return false;
   }
 }
 return true;
}
}
