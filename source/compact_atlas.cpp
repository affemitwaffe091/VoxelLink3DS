#include "compact_atlas.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
TexturedVertex compact_to_float(CompactVertex c) noexcept{
 const float scale=c.pad==2?1.f/256.f:c.pad==1?1.f/16.f:1.f;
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
 AtlasGeometryResolver geometry,void* gc,AtlasAlphaResolver alpha,void* ac,AtlasTintResolver tint,void* tint_ctx,AtlasUVResolver uv_resolve,void* uv_ctx,unsigned lod_merge,const BiomeTintTable* biomes,AtlasBiomeKindResolver kind,void* kind_ctx){
 CompactMesh result;max=std::min(max,std::size_t(48000));
 if(lod_merge!=1&&lod_merge!=2&&lod_merge!=4){result.stats.complete=false;return result;}
 struct Style{BlockStyleResolver fn;void* ctx;AtlasGeometryResolver geo;void* gc;const TextureAtlas* atlas;FaceTileResolver tile;void* tc;AtlasAlphaResolver alpha;void* ac;unsigned merge;} st{style,sc,geometry,gc,&atlas,tile,tc,alpha,ac,lod_merge};
 auto resolve=[](BlockState state,void* ctx){
   auto& a=*static_cast<Style*>(ctx);auto r=a.fn?a.fn(state,a.ctx):placeholder_style(state);
   if(!a.fn)r.r=r.g=r.b=1;
   // Far LOD keeps exact original face coverage, only coalesces same-state
   // opaque full cubes. Texture repetition becomes stretch on this tier.
   // If the caller cannot certify every face tile opaque, keep full detail.
   r.merge=a.merge>1&&a.fn&&a.alpha&&r.merge&&r.occludes&&r.a>=1.f&&!r.blended;
   if(r.merge)for(int axis=0;axis<3;++axis)for(int dir:{-1,1}){
       AtlasRect rect;const auto id=a.tile?a.tile(state,axis,dir,a.tc):state;
       if(!a.atlas->find(id,rect)||a.alpha(id,a.ac)!=AtlasAlpha::opaque)r.merge=false;
   }
   // An explicit model replaces normal cube emission; retain only the caller's
   // occlusion property. Non-full models must be declared non-occluding.
   if(a.geo&&a.geo(state,a.gc)){r.visible=false;r.merge=false;}
   return r;
 };
 struct Color {const MeshSnapshot* s;const BiomeTintTable* b;AtlasBiomeKindResolver kind;void* kc;AtlasTintResolver tint;void* tc;} color{&s,biomes,kind,kind_ctx,tint,tint_ctx};
 auto face_color=[](BlockState state,int x,int y,int z,int axis,int dir,void* ctx)->std::uint32_t{
   auto& c=*static_cast<Color*>(ctx);auto rgb=c.tint?c.tint(state,axis,dir,c.tc):AtlasFaceTint{255,255,255};
   auto k=c.kind(state,axis,dir,255,c.kc);BiomeRGB actual;
   if(c.b->color(c.s->light,x,y,z,k,actual))rgb=actual;
   return (std::uint32_t(k)<<24)|(std::uint32_t(rgb[0])<<16)|(std::uint32_t(rgb[1])<<8)|rgb[2];
 };
 const bool biome_enabled=biomes&&kind;
 struct Out{CompactMesh* m;const TextureAtlas* a;std::size_t max;FaceTileResolver t;void* c;std::uint32_t fallback;AtlasTintResolver tint;void* tint_ctx;AtlasUVResolver uv_resolve;void* uv_ctx;} out{&result,&atlas,max,tile,tc,fallback,biome_enabled?nullptr:tint,tint_ctx,uv_resolve,uv_ctx};
 auto emit=[](BlockState state,int axis,int dir,unsigned w,unsigned h,const MeshVertex* v,void* ctx){
   auto& o=*static_cast<Out*>(ctx);AtlasRect rect;auto id=o.t?o.t(state,axis,dir,o.c):state;
   if(!w||!h||(!o.a->find(id,rect)&&!o.a->find(o.fallback,rect)))return false;
   auto& d=o.m->vertices;if(!reserve_quad(d,o.max))return false;
   float u[]={rect.u0,rect.u1,rect.u1,rect.u0},t[]={1-rect.v1,1-rect.v1,1-rect.v0,1-rect.v0};
   const int pos[]={0,1,2,0,2,3},neg[]={0,2,1,0,3,2};auto* order=dir>0?pos:neg;
   auto c=o.tint?o.tint(state,axis,dir,o.tint_ctx):AtlasFaceTint{255,255,255};
   auto code=o.uv_resolve?o.uv_resolve(state,axis,dir,o.uv_ctx):std::uint8_t(0xe4);
   for(int i=0;i<6;++i){auto a=v[i];auto k=(code>>(2*order[i]))&3u;d.push_back({std::int16_t(a.x),std::int16_t(a.y),std::int16_t(a.z),byte(a.r*(c[0]/255.f)),byte(a.g*(c[1]/255.f)),byte(a.b*(c[2]/255.f)),byte(a.a),uv(u[k]),uv(t[k]),0});}
   return true;
 };
 result.stats=visit_snapshot_quads_local(s,max,resolve,&st,emit,&out,lod_merge,biome_enabled?+face_color:nullptr,&color);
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
       FluidSurface surface{};
       if(!s.fluid_cells.empty()&&elements->size()==1){
         auto query=[](int x,int y,int z,void* ctx)->FluidCell{
           const auto& snap=*static_cast<const MeshSnapshot*>(ctx);
           if(x< -1||x>16||y< -1||y>16||z< -1||z>16)return {};
           return snap.fluid_cells[border_offset(x,y,z)];
         };
         // Verified pure water/lava static asset only. Complex/waterlogged is held.
         auto cell=s.fluid_cells[border_offset(x,y,z)];
         if(cell.kind==FluidKind::water||cell.kind==FluidKind::lava)
           surface=sample_fluid_surface(query,const_cast<MeshSnapshot*>(&s),x,y,z);
       }

       for(const auto& e:*elements){
         const bool dynamic=surface.complete()&&e.precise_pos&&!e.overhang&&e.transformed.empty()&&
           e.from_q4[0]==0&&e.from_q4[1]==0&&e.from_q4[2]==0&&e.to_q4[0]==256&&e.to_q4[2]==256&&e.to_q4[1]>0&&e.to_q4[1]<=256;
         const int units=e.precise_pos?256:16;
         const int lo[]={e.precise_pos?e.from_q4[0]:e.from[0],e.precise_pos?e.from_q4[1]:e.from[1],e.precise_pos?e.from_q4[2]:e.from[2]};
         const int hi[]={e.precise_pos?e.to_q4[0]:e.to[0],dynamic?256:e.precise_pos?e.to_q4[1]:e.to[1],e.precise_pos?e.to_q4[2]:e.to[2]};
         bool valid=true;unsigned flat_axes=0;for(int a=0;a<3;++a){if(lo[a]>hi[a]||lo[a]<(e.overhang&&e.precise_pos?-256:0)||hi[a]>(e.overhang&&e.precise_pos?512:units))valid=false;flat_axes+=lo[a]==hi[a];}
         if(flat_axes>1||(!e.transformed.empty()&&(!e.precise_pos||e.transformed.size()!=24)))valid=false;
         if(!valid){result.stats.complete=false;break;}
         for(int axis=0;axis<3&&result.stats.complete;++axis)for(int dir:{-1,1}){
           const auto& face=e.faces[axis*2+(dir>0)];
           if(!face.tile)continue;
           if(dynamic&&!(surface.visible_faces&(1u<<(axis*2+(dir>0)))))continue;
           if(lo[(axis+1)%3]==hi[(axis+1)%3]||lo[(axis+2)%3]==hi[(axis+2)%3])continue;
           bool blended=material.blended||material.a<1.f||(face.alpha_override==255?(alpha&&alpha(face.tile,ac)==AtlasAlpha::blended):face.alpha_override==2);
           if(blended!=(pass==1))continue;
           if(!dynamic&&e.transformed.empty()&&face.cull&&(dir<0?lo[axis]==0:hi[axis]==units)){
             int p[]={x,y,z};p[axis]+=dir;
             auto n=s.states[border_offset(p[0],p[1],p[2])];
             auto ns=style?style(n,sc):placeholder_style(n);
             if(ns.occludes||(face.self_cull&&n==state))continue;
           }
           AtlasRect rect;
           if(!atlas.find(face.tile,rect)||*std::max_element(face.uv.begin(),face.uv.end())>16||!reserve_quad(d,max)){result.stats.complete=false;break;}
           int u=(axis+1)%3,v=(axis+2)%3;
           const int origin[]={x*units,y*units,z*units};
           int q[4][3]{};
           for(auto& p:q)p[axis]=dir>0?hi[axis]:lo[axis];
           q[0][u]=q[3][u]=lo[u];q[1][u]=q[2][u]=hi[u];
           q[0][v]=q[1][v]=lo[v];q[2][v]=q[3][v]=hi[v];
           if(!e.transformed.empty())for(unsigned k=0;k<4;++k)for(unsigned j=0;j<3;++j)q[k][j]=e.transformed[(axis*2+(dir>0))*4+k][j];
           if(dynamic)for(auto& p:q)if(p[1]==256){
             const unsigned corner=p[2]==0?(p[0]==0?0:1):(p[0]==0?3:2);
             p[1]=int(std::lround(256.f*surface.heights[corner]));
           }
           auto coord=[&](unsigned i){return face.precise_uv?face.uv_q4[i]/256.f:face.uv[i]/16.f;};
           auto texu=[&](unsigned i){return rect.u0+(rect.u1-rect.u0)*coord(i);};
           auto texv=[&](unsigned i){return 1.f-(rect.v0+(rect.v1-rect.v0)*coord(i));};
           const float us[]={texu(0),texu(2),texu(2),texu(0)};
           const float vs[]={texv(3),texv(3),texv(1),texv(1)};
           const int pos[]={0,1,2,0,2,3},neg[]={0,2,1,0,3,2};auto* order=dir>0?pos:neg;
           float shade=e.shade?(axis==1?(dir==1?1.f:.55f):(axis==0?.75f:.86f)):1.f;
           if(s.light.valid())shade*=face_light(s.light,x,y,z,axis,dir);
           auto c=tint?tint(state,axis,dir,tint_ctx):AtlasFaceTint{255,255,255};
           if(face.tint_index==1)c={145,194,88};
           else if(face.tint_index==2)c={65,112,220};
           if(biome_enabled){BiomeRGB actual;auto k=kind(state,axis,dir,face.tint_index,kind_ctx);if(biomes->color(s.light,x,y,z,k,actual))c=actual;}
           for(int i=0;i<6;++i){auto k=order[i];auto* p=q[k];d.push_back({
             std::int16_t(origin[0]+p[0]),std::int16_t(origin[1]+p[1]),std::int16_t(origin[2]+p[2]),
             byte(material.r*shade*(c[0]/255.f)),byte(material.g*shade*(c[1]/255.f)),byte(material.b*shade*(c[2]/255.f)),byte(material.a),uv(us[(face.uv_corners>>(2*k))&3u]),uv(vs[(face.uv_corners>>(2*k))&3u]),std::int16_t(e.precise_pos?2:1)});}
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
