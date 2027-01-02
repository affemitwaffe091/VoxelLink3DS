#include "dynamic_textured_batch.hpp"
#include <cmath>
#include <cstring>
namespace mc {
bool validate_dynamic_textured_mesh(const TexturedMesh& m,size_t capacity){
 if(!capacity||capacity>8192||!m.stats.complete||m.vertices.size()>capacity||m.vertices.size()%6||m.stats.opaque_vertices>m.vertices.size()||m.stats.opaque_vertices%6||m.stats.quads!=m.vertices.size()/6)return false;
 for(auto& v:m.vertices){
  for(float x:{v.x,v.y,v.z})if(!std::isfinite(x)||std::abs(x)>128)return false;
  for(float x:{v.r,v.g,v.b,v.a,v.u,v.v})if(!std::isfinite(x)||x<0||x>1)return false;
 }
 return true;
}
}
#ifdef __3DS__
#include "atlas_shader_shbin.h"
namespace mc {
bool DynamicTexturedBatchPica::initialize(const TextureAtlas& a,size_t capacity,bool idle){
 if(!idle||shader_||program_live_||texture_live_||vbo_||!capacity||capacity>8192||a.side()<32||a.side()>1024)return false;
 const auto bytes=capacity*sizeof(TexturedVertex);
 const auto texture_bytes=size_t(a.side())*a.side()*4;
 if(bytes+texture_bytes+4*1024*1024>linearSpaceFree())return false;
 shader_=DVLB_ParseFile(reinterpret_cast<u32*>(const_cast<u8*>(atlas_shader_shbin)),atlas_shader_shbin_size);
 if(!shader_||shader_->numDVLE<1){release(true);return false;}
 if(R_FAILED(shaderProgramInit(&program_))){release(true);return false;}program_live_=true;
 if(R_FAILED(shaderProgramSetVsh(&program_,&shader_->DVLE[0]))){release(true);return false;}
 projection_=shaderInstanceGetUniformLocation(program_.vertexShader,"projection");
 if(projection_<0||!C3D_TexInit(&texture_,a.side(),a.side(),GPU_RGBA8)){release(true);return false;}
 texture_live_=true;side_=a.side();
 if(!pack_pica_atlas_rgba8(a,static_cast<uint8_t*>(texture_.data),texture_.size)||R_FAILED(GSPGPU_FlushDataCache(texture_.data,texture_.size))){release(true);return false;}
 C3D_TexSetFilter(&texture_,GPU_NEAREST,GPU_NEAREST);C3D_TexSetWrap(&texture_,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
 vbo_=linearAlloc(bytes);if(!vbo_){release(true);return false;}
 cap_=capacity;usable_=true;return true;
}
bool DynamicTexturedBatchPica::upload(const TexturedMesh& m,const TextureAtlas* a,bool idle,const TexturedMesh* viewmodel){
 if(!idle||!usable_||!validate_dynamic_textured_mesh(m,cap_)||(viewmodel&&(m.vertices.size()+viewmodel->vertices.size()>cap_||!validate_dynamic_textured_mesh(*viewmodel,cap_)))||(a&&(a->side()!=side_||a->pixels().size()!=texture_.size)))return false;
 if(a){
  if(!pack_pica_atlas_rgba8(*a,static_cast<uint8_t*>(texture_.data),texture_.size))return false;
  if(R_FAILED(GSPGPU_FlushDataCache(texture_.data,texture_.size))){usable_=false;return false;}
 }
 const size_t bytes=m.vertices.size()*sizeof(TexturedVertex);
 const size_t view_bytes=viewmodel?viewmodel->vertices.size()*sizeof(TexturedVertex):0;
 if(bytes)std::memcpy(vbo_,m.vertices.data(),bytes);
 if(view_bytes)std::memcpy(static_cast<uint8_t*>(vbo_)+bytes,viewmodel->vertices.data(),view_bytes);
 if(bytes+view_bytes&&R_FAILED(GSPGPU_FlushDataCache(vbo_,bytes+view_bytes))){usable_=false;return false;}
 count_=m.vertices.size();opaque_=m.stats.opaque_vertices;view_count_=viewmodel?viewmodel->vertices.size():0;
 view_opaque_=viewmodel?viewmodel->stats.opaque_vertices:0;return true;
}
bool DynamicTexturedBatchPica::draw(const C3D_Mtx& mvp,bool transparent){
 return draw_range(mvp,transparent?opaque_:0,transparent?count_-opaque_:opaque_,transparent,false);
}
bool DynamicTexturedBatchPica::draw_viewmodel(const C3D_Mtx& mvp,bool transparent){
 return draw_range(mvp,count_+(transparent?view_opaque_:0),transparent?view_count_-view_opaque_:view_opaque_,transparent,true);
}
bool DynamicTexturedBatchPica::draw_viewmodel_additive(const C3D_Mtx& mvp){
 return draw_range(mvp,count_+view_opaque_,view_count_-view_opaque_,true,true,true);
}
bool DynamicTexturedBatchPica::draw_range(const C3D_Mtx& mvp,size_t begin,size_t n,bool transparent,bool viewmodel,bool additive){
 if(!usable_||!n||begin+n>count_+view_count_)return false;
 C3D_BindProgram(&program_);bound_=true;auto* attr=C3D_GetAttrInfo();AttrInfo_Init(attr);
 if(AttrInfo_AddLoader(attr,0,GPU_FLOAT,3)<0||AttrInfo_AddLoader(attr,1,GPU_FLOAT,4)<0||AttrInfo_AddLoader(attr,2,GPU_FLOAT,2)<0)return false;
 auto* buf=C3D_GetBufInfo();BufInfo_Init(buf);if(BufInfo_Add(buf,vbo_,sizeof(TexturedVertex),3,0x210)<0)return false;
 C3D_TexBind(0,&texture_);
 for(int i=0;i<6;i++)C3D_TexEnvInit(C3D_GetTexEnv(i));
 auto* env=C3D_GetTexEnv(0);C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR);C3D_TexEnvFunc(env,C3D_Both,GPU_MODULATE);
 C3D_CullFace(GPU_CULL_NONE);C3D_AlphaTest(true,GPU_GREATER,transparent?0:127);C3D_DepthTest(!viewmodel,viewmodel?GPU_ALWAYS:GPU_GREATER,(transparent||viewmodel)?GPU_WRITE_COLOR:GPU_WRITE_ALL);
 if(additive)C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE,GPU_ZERO,GPU_ONE);
 else if(transparent)C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ONE_MINUS_SRC_ALPHA);
 else C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
 C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,projection_,&mvp);C3D_DrawArrays(GPU_TRIANGLES,int(begin),int(n));return true;
}
bool DynamicTexturedBatchPica::release(bool idle,shaderProgram_s* fallback){
 if(!idle||(bound_&&!fallback))return false;
 usable_=false;if(bound_){C3D_AlphaTest(false,GPU_ALWAYS,0);C3D_BindProgram(fallback);}
 if(vbo_)linearFree(vbo_);
 if(texture_live_)C3D_TexDelete(&texture_);
 if(program_live_)shaderProgramFree(&program_);
 if(shader_)DVLB_Free(shader_);
 shader_=nullptr;vbo_=nullptr;program_live_=texture_live_=bound_=false;cap_=count_=opaque_=view_count_=view_opaque_=side_=0;projection_=-1;return true;
}
}
#endif
