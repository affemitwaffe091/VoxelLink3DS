#include "compact_atlas.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
TexturedVertex compact_to_float(CompactVertex c) noexcept{
 const float scale=c.pad==1?1.f/16.f:1.f;
 return {float(c.x)*scale,float(c.y)*scale,float(c.z)*scale,c.r/255.f,c.g/255.f,c.b/255.f,c.a/255.f,c.u/32767.f,c.v/32767.f};
}
namespace {
std::uint8_t byte(float x){return static_cast<std::uint8_t>(std::lround(255*std::clamp(std::isfinite(x)?x:0.f,0.f,1.f)));}
std::int16_t uv(float x){return static_cast<std::int16_t>(std::lround(32767*std::clamp(x,0.f,1.f)));}
bool reserve_quad(std::vector<CompactVertex>& d,std::size_t cap){
 if(d.size()>cap||cap-d.size()<6)return false;
 if(d.capacity()-d.size()<6)d.reserve(std::min(cap,std::max(d.size()+6,d.capacity()?d.capacity()*2:std::size_t(256))));
 return true;
}
constexpr std::size_t border_offset(int x,int y,int z){return (std::size_t(y+1)*18+std::size_t(z+1))*18+std::size_t(x+1);}
}
CompactMesh build_compact_mesh(const MeshSnapshot& s,const TextureAtlas& atlas,std::size_t max,
 BlockStyleResolver style,void* sc,FaceTileResolver tile,void* tc,std::uint32_t fallback,
 AtlasGeometryResolver geometry,void* gc,AtlasAlphaResolver alpha,void* ac){
 CompactMesh result;max=std::min(max,std::size_t(48000));
 struct Style{BlockStyleResolver fn;void* ctx;AtlasGeometryResolver geo;void* gc;} st{style,sc,geometry,gc};
 auto resolve=[](BlockState state,void* ctx){
   auto& a=*static_cast<Style*>(ctx);auto r=a.fn?a.fn(state,a.ctx):placeholder_style(state);
   if(!a.fn)r.r=r.g=r.b=1;
   r.merge=false;
   // An explicit model replaces normal cube emission; retain only the caller's
   // occlusion property. Non-full models must be declared non-occluding.
   if(a.geo&&a.geo(state,a.gc))r.visible=false;
   return r;
 };
 struct Out{CompactMesh* m;const TextureAtlas* a;std::size_t max;FaceTileResolver t;void* c;std::uint32_t fallback;} out{&result,&atlas,max,tile,tc,fallback};
 auto emit=[](BlockState state,int axis,int dir,unsigned w,unsigned h,const MeshVertex* v,void* ctx){
   auto& o=*static_cast<Out*>(ctx);AtlasRect rect;auto id=o.t?o.t(state,axis,dir,o.c):state;
   if(w!=1||h!=1||(!o.a->find(id,rect)&&!o.a->find(o.fallback,rect)))return false;
   auto& d=o.m->vertices;if(!reserve_quad(d,o.max))return false;
   float u[]={rect.u0,rect.u1,rect.u1,rect.u0},t[]={1-rect.v1,1-rect.v1,1-rect.v0,1-rect.v0};
   const int pos[]={0,1,2,0,2,3},neg[]={0,2,1,0,3,2};auto* order=dir>0?pos:neg;
   for(int i=0;i<6;++i){auto a=v[i];auto k=order[i];d.push_back({std::int16_t(a.x),std::int16_t(a.y),std::int16_t(a.z),byte(a.r),byte(a.g),byte(a.b),byte(a.a),uv(u[k]),uv(t[k]),0});}
   return true;
 };
 result.stats=visit_snapshot_quads_local(s,max,resolve,&st,emit,&out);
 if(result.stats.complete&&geometry&&s.valid()){
   auto& d=result.vertices;
   const std::size_t normal_opaque=result.stats.opaque_vertices,normal_total=d.size();
   // Two grouped passes. A final rotation moves new opaque/cutout faces
   // before previously generated blended cube vertices without a copy.
   for(int pass=0;pass<2&&result.stats.complete;++pass){
     for(int y=0;y<16&&result.stats.complete;++y)for(int z=0;z<16&&result.stats.complete;++z)for(int x=0;x<16&&result.stats.complete;++x){
       auto state=s.states[border_offset(x,y,z)];auto* elements=geometry(state,gc);
       if(!elements)continue;
       auto material=style?style(state,sc):placeholder_style(state);
       if(!style)material.r=material.g=material.b=1;
       if(!material.visible)continue;
       if(elements->empty()||elements->size()>64){result.stats.complete=false;break;}
       for(const auto& e:*elements){
         bool valid=true;for(int a=0;a<3;++a)if(e.from[a]>=e.to[a]||e.to[a]>16)valid=false;
         if(!valid){result.stats.complete=false;break;}
         for(int axis=0;axis<3&&result.stats.complete;++axis)for(int dir:{-1,1}){
           const auto& face=e.faces[axis*2+(dir>0)];
           if(!face.tile)continue;
           bool blended=material.blended||material.a<1.f||(alpha&&alpha(face.tile,ac)==AtlasAlpha::blended);
           if(blended!=(pass==1))continue;
           if(face.cull&&(dir<0?e.from[axis]==0:e.to[axis]==16)){
             int p[]={x,y,z};p[axis]+=dir;
             auto n=s.states[border_offset(p[0],p[1],p[2])];
             auto ns=style?style(n,sc):placeholder_style(n);
             if(ns.occludes)continue;
           }
           AtlasRect rect;
           if(!atlas.find(face.tile,rect)||*std::max_element(face.uv.begin(),face.uv.end())>16||!reserve_quad(d,max)){result.stats.complete=false;break;}
           int u=(axis+1)%3,v=(axis+2)%3;
           const int origin[]={x*16,y*16,z*16};
           int q[4][3]{};
           for(auto& p:q)p[axis]=dir>0?e.to[axis]:e.from[axis];
           q[0][u]=q[3][u]=e.from[u];q[1][u]=q[2][u]=e.to[u];
           q[0][v]=q[1][v]=e.from[v];q[2][v]=q[3][v]=e.to[v];
           auto texu=[&](unsigned a){return rect.u0+(rect.u1-rect.u0)*a/16.f;};
           auto texv=[&](unsigned a){return 1.f-(rect.v0+(rect.v1-rect.v0)*a/16.f);};
           const float us[]={texu(face.uv[0]),texu(face.uv[2]),texu(face.uv[2]),texu(face.uv[0])};
           const float vs[]={texv(face.uv[3]),texv(face.uv[3]),texv(face.uv[1]),texv(face.uv[1])};
           const int pos[]={0,1,2,0,2,3},neg[]={0,2,1,0,3,2};auto* order=dir>0?pos:neg;
           const float shade=axis==1?(dir==1?1.f:.55f):(axis==0?.75f:.86f);
           for(int i=0;i<6;++i){auto k=order[i];auto* p=q[k];d.push_back({
             std::int16_t(origin[0]+p[0]),std::int16_t(origin[1]+p[1]),std::int16_t(origin[2]+p[2]),
             byte(material.r*shade),byte(material.g*shade),byte(material.b*shade),byte(material.a),uv(us[k]),uv(vs[k]),1});}
           ++result.stats.faces;++result.stats.quads;
         }
       }
     }
     if(pass==0&&result.stats.complete){result.stats.opaque_vertices=normal_opaque+d.size()-normal_total;
       std::rotate(d.begin()+normal_opaque,d.begin()+normal_total,d.end());}
   }
 }
 if(!result.stats.complete){result.stats.opaque_vertices=0;std::vector<CompactVertex>().swap(result.vertices);}
 return result;
}
}
