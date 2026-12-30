#include "shared_atlas_pica.hpp"
#ifdef __3DS__
#include "compact_shader_shbin.h"
#include "atlas_shader_shbin.h"
#include "paired_color_shader_shbin.h"
#include "paired_position_shader_shbin.h"
#include "aligned_short_shader_shbin.h"
#include "aligned_precise_shader_shbin.h"
#include <cstring>
namespace mc {
bool SharedAtlasPica::initialize(const TextureAtlas& a,AtlasVertexPath path,bool sample_texture,bool bind_without_sample,AtlasSampleProbe probe,std::size_t mesh_cap){
 constexpr std::size_t mib=1024u*1024u;
 if(shader_||!a.side()||(mesh_cap!=8*mib&&mesh_cap!=12*mib&&mesh_cap!=16*mib&&mesh_cap!=24*mib&&mesh_cap!=32*mib&&mesh_cap!=48*mib))return false;
 mesh_cap_=mesh_cap;
 if(probe!=AtlasSampleProbe::normal&&(!sample_texture||path!=AtlasVertexPath::float32))return false;
 path_=path;sample_texture_=sample_texture;bind_without_sample_=bind_without_sample;probe_=probe;
 if(probe==AtlasSampleProbe::atlas_center_replace){
   AtlasRect center;
   if(!a.find(0,center))return false;
   probe_u_=(center.u0+center.u1)*.5f;probe_v_=1.f-(center.v0+center.v1)*.5f;
 }
 const u8* blob=path==AtlasVertexPath::compact?compact_shader_shbin:path==AtlasVertexPath::paired_color_indexed?paired_color_shader_shbin:path==AtlasVertexPath::paired_position_indexed?paired_position_shader_shbin:path==AtlasVertexPath::aligned_short_indexed?aligned_short_shader_shbin:path==AtlasVertexPath::aligned_precise_indexed?aligned_precise_shader_shbin:atlas_shader_shbin;
 auto blob_size=path==AtlasVertexPath::compact?compact_shader_shbin_size:path==AtlasVertexPath::paired_color_indexed?paired_color_shader_shbin_size:path==AtlasVertexPath::paired_position_indexed?paired_position_shader_shbin_size:path==AtlasVertexPath::aligned_short_indexed?aligned_short_shader_shbin_size:path==AtlasVertexPath::aligned_precise_indexed?aligned_precise_shader_shbin_size:atlas_shader_shbin_size;
 shader_=DVLB_ParseFile(reinterpret_cast<u32*>(const_cast<u8*>(blob)),blob_size);
 if(!shader_||shader_->numDVLE<1){release();return false;}
 if(R_FAILED(shaderProgramInit(&program_))){release();return false;}program_live_=true;
 if(R_FAILED(shaderProgramSetVsh(&program_,&shader_->DVLE[0]))){release();return false;}
 projection_=shaderInstanceGetUniformLocation(program_.vertexShader,"projection");
 if(projection_<0||!C3D_TexInit(&texture_,a.side(),a.side(),GPU_RGBA8)){release();return false;}
 texture_live_=true;
 if(probe==AtlasSampleProbe::solid_replace){
   // Opaque magenta in all texels, including padding. Independent of atlas
   // layout and finite UV selection; ABGR bytes for GPU_RGBA8.
   auto* dst=static_cast<std::uint8_t*>(texture_.data);
   for(std::size_t i=0;i<texture_.size;i+=4){dst[i]=255;dst[i+1]=255;dst[i+2]=0;dst[i+3]=255;}
 }else if(!pack_pica_atlas_rgba8(a,static_cast<std::uint8_t*>(texture_.data),texture_.size)){release();return false;}
 C3D_TexSetFilter(&texture_,GPU_NEAREST,GPU_NEAREST);C3D_TexSetWrap(&texture_,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);C3D_TexFlush(&texture_);
 if(indexed()){
   if(shared_quad_index_bytes+4u*1024u*1024u>linearSpaceFree()){release();return false;}
   indices_=static_cast<std::uint16_t*>(linearAlloc(shared_quad_index_bytes));
   if(!indices_||!fill_shared_quad_indices(indices_,shared_quad_index_bytes/sizeof(std::uint16_t))||
      R_FAILED(GSPGPU_FlushDataCache(indices_,shared_quad_index_bytes))){release();return false;}
 }
 return true;
}
bool SharedAtlasPica::upload(SectionPos p,const CompactMesh& m){

 if(!texture_live_||!m.stats.complete||m.vertices.size()>48000||m.vertices.size()%6||m.stats.opaque_vertices>m.vertices.size()||m.stats.opaque_vertices%6||!World::valid_position(p))return false;
 if(path_==AtlasVertexPath::compact)for(auto v:m.vertices)if(v.pad)return false;
 if(indexed()&&!can_index_quads(m))return false;
 if(path_==AtlasVertexPath::paired_position_indexed){PairedPositionVertex check{};for(auto v:m.vertices)if(!pair_position_vertex(v,check))return false;}
 if(path_==AtlasVertexPath::aligned_short_indexed){AlignedShortVertex check{};for(auto v:m.vertices)if(!aligned_short_vertex(v,check))return false;}
 if(path_==AtlasVertexPath::aligned_precise_indexed){AlignedShortVertex check{};for(auto v:m.vertices)if(!precise_aligned_short_vertex(v,check))return false;}
 auto size=mesh_storage_bytes(m.vertices.size());auto it=buffers_.find(p);
 if(!size){erase(p);return true;}
 if(!mesh_section_admissible(buffers_.size(),it!=buffers_.end()))return false;
 // Retirement is a caller-owned queue-completion precondition.
 auto copy=[&](void* target){
   if(path_==AtlasVertexPath::compact)std::memcpy(target,m.vertices.data(),size);
   else if(path_==AtlasVertexPath::aligned_precise_indexed){
     auto* dst=static_cast<AlignedShortVertex*>(target);std::array<CompactVertex,4> corners{};
     for(std::size_t i=0;i<m.vertices.size();i+=6){index_quad(m.vertices.data()+i,corners);for(auto c:corners){precise_aligned_short_vertex(c,*dst);++dst;}}
   }else if(path_==AtlasVertexPath::aligned_short_indexed){
     auto* dst=static_cast<AlignedShortVertex*>(target);std::array<CompactVertex,4> corners{};
     for(std::size_t i=0;i<m.vertices.size();i+=6){index_quad(m.vertices.data()+i,corners);for(auto c:corners){aligned_short_vertex(c,*dst);++dst;}}
   }else if(path_==AtlasVertexPath::paired_position_indexed){
     auto* dst=static_cast<PairedPositionVertex*>(target);std::array<CompactVertex,4> corners{};
     for(std::size_t i=0;i<m.vertices.size();i+=6){index_quad(m.vertices.data()+i,corners);for(auto c:corners){pair_position_vertex(c,*dst);++dst;}}
   }else if(path_==AtlasVertexPath::paired_color_indexed){
     auto* dst=static_cast<PairedColorVertex*>(target);std::array<CompactVertex,4> corners{};
     for(std::size_t i=0;i<m.vertices.size();i+=6){index_quad(m.vertices.data()+i,corners);for(auto c:corners)*dst++=pair_color_vertex(c);}
   }else if(path_==AtlasVertexPath::float_indexed){
     auto* dst=static_cast<TexturedVertex*>(target);std::array<CompactVertex,4> corners{};
     for(std::size_t i=0;i<m.vertices.size();i+=6){index_quad(m.vertices.data()+i,corners);for(auto c:corners)*dst++=compact_to_float(c);}
   }else{auto* dst=static_cast<TexturedVertex*>(target);for(auto c:m.vertices){
     auto v=compact_to_float(c);
     if(probe_==AtlasSampleProbe::atlas_center_replace){v.u=probe_u_;v.v=probe_v_;}
     if(probe_==AtlasSampleProbe::solid_replace){v.u=.5f;v.v=.5f;}
     *dst++=v;
   }}
 };
 if(it!=buffers_.end()&&it->second.capacity>=size){
   copy(it->second.ptr);
   if(R_FAILED(GSPGPU_FlushDataCache(it->second.ptr,size))){bytes_-=it->second.capacity;linearFree(it->second.ptr);buffers_.erase(it);return false;}
   it->second.count=m.vertices.size();it->second.opaque=m.stats.opaque_vertices;return true;
 }
 // Charge old + new during replacement; never temporarily exceed cap.
 if(!mesh_linear_admissible(size,mesh_bytes(),mesh_cap_,linearSpaceFree()))return false;
 auto* mem=linearAlloc(size);if(!mem)return false;
 copy(mem);
 if(R_FAILED(GSPGPU_FlushDataCache(mem,size))){linearFree(mem);return false;}
 if(it!=buffers_.end()){bytes_-=it->second.capacity;linearFree(it->second.ptr);it->second={mem,size,m.vertices.size(),m.stats.opaque_vertices};}
 else buffers_.emplace(p,Buffer{mem,size,m.vertices.size(),m.stats.opaque_vertices});
 bytes_+=size;return true;
}
bool SharedAtlasPica::erase(SectionPos p){auto it=buffers_.find(p);if(it==buffers_.end())return false;bytes_-=it->second.capacity;linearFree(it->second.ptr);buffers_.erase(it);return true;}
void SharedAtlasPica::clear(){if(buffers_.empty())return;for(auto& it:buffers_)linearFree(it.second.ptr);buffers_.clear();bytes_=0;}
const std::map<SectionPos,std::size_t> SharedAtlasPica::section_sizes()const{std::map<SectionPos,std::size_t> r;for(auto& b:buffers_)r.emplace(b.first,b.second.capacity);return r;}
bool SharedAtlasPica::begin_pass(bool transparent){
 pass_ready_=false;
 if(!texture_live_)return false;
 C3D_BindProgram(&program_);bound_=true;
 auto* attr=C3D_GetAttrInfo();AttrInfo_Init(attr);
 const bool aligned=path_==AtlasVertexPath::aligned_short_indexed||path_==AtlasVertexPath::aligned_precise_indexed;
 const bool packed=path_==AtlasVertexPath::compact||aligned;
 if(AttrInfo_AddLoader(attr,0,packed?GPU_SHORT:GPU_FLOAT,aligned?4:path_==AtlasVertexPath::paired_position_indexed?2:3)<0||AttrInfo_AddLoader(attr,1,packed?GPU_UNSIGNED_BYTE:GPU_FLOAT,(path_==AtlasVertexPath::paired_color_indexed||path_==AtlasVertexPath::paired_position_indexed)?2:4)<0||AttrInfo_AddLoader(attr,2,packed?GPU_SHORT:GPU_FLOAT,2)<0)return false;
 if(sample_texture_||bind_without_sample_)C3D_TexBind(0,&texture_);
 for(int i=0;i<6;++i)C3D_TexEnvInit(C3D_GetTexEnv(i));
 auto* env=C3D_GetTexEnv(0);C3D_TexEnvSrc(env,C3D_Both,sample_texture_?GPU_TEXTURE0:GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR);C3D_TexEnvFunc(env,C3D_Both,sample_texture_&&probe_==AtlasSampleProbe::normal?GPU_MODULATE:GPU_REPLACE);
 // Opaque and cutout share depth-writing pass: discarded alpha texels
 // never occlude geometry behind foliage. Blended pass retains no depth write.
 C3D_AlphaTest(sample_texture_,GPU_GREATER,transparent?0:127);
 C3D_CullFace(GPU_CULL_NONE);C3D_DepthTest(true,GPU_GREATER,transparent?GPU_WRITE_COLOR:GPU_WRITE_ALL);
 if(transparent)C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ONE_MINUS_SRC_ALPHA);
 else C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
 transparent_=transparent;pass_ready_=true;return true;
}
std::size_t SharedAtlasPica::pass_source_vertices(SectionPos p,bool transparent)const noexcept{
 const auto it=buffers_.find(p);if(it==buffers_.end())return 0;
 return transparent?it->second.count-it->second.opaque:it->second.opaque;
}
bool SharedAtlasPica::draw_section(SectionPos p,const C3D_Mtx& mvp){
 if(!pass_ready_||!texture_live_)return false;
 auto it=buffers_.find(p);if(it==buffers_.end())return false;
 auto& m=it->second;
 auto start=transparent_?m.opaque:0,count=transparent_?m.count-m.opaque:m.opaque;if(!count)return false;
 auto* buf=C3D_GetBufInfo();BufInfo_Init(buf);
 const bool use_indices=indexed();
 // Each pass begins on a quad boundary. Four homogeneous float vertices per quad ensure
 // the transparent base remains aligned and indices can be reused from 0.
 auto* base=static_cast<std::uint8_t*>(m.ptr)+(use_indices?mesh_storage_bytes(start):0);
 if(BufInfo_Add(buf,base,vertex_stride(),3,0x210)<0)return false;
 C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,projection_,&mvp);
 if(use_indices)C3D_DrawElements(GPU_TRIANGLES,count,C3D_UNSIGNED_SHORT,indices_);
 else C3D_DrawArrays(GPU_TRIANGLES,start,count);
 return true;
}
void SharedAtlasPica::draw(SectionPos p,const C3D_Mtx& mvp,bool transparent){
 if(begin_pass(transparent))draw_section(p,mvp);
}
void SharedAtlasPica::release(shaderProgram_s* fallback){pass_ready_=false;clear();if(indices_){linearFree(indices_);indices_=nullptr;}if(bound_&&fallback){C3D_AlphaTest(false,GPU_ALWAYS,0);C3D_BindProgram(fallback);}if(texture_live_)C3D_TexDelete(&texture_);if(program_live_)shaderProgramFree(&program_);if(shader_)DVLB_Free(shader_);shader_=nullptr;bound_=program_live_=texture_live_=false;projection_=-1;}
}
#endif
