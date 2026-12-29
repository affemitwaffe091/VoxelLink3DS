#include "pica_atlas.hpp"
#ifdef __3DS__
#include "atlas_shader_shbin.h"
#include <cstring>
namespace mc {
bool PicaAtlasMesh::initialize(const TextureAtlas& atlas,const TexturedMesh& mesh) {
    constexpr std::size_t cap=8u*1024u*1024u;
    if(shader_||program_live_||texture_live_||vbo_||!mesh.stats.complete||
       !atlas.side()||mesh.vertices.empty()||mesh.vertices.size()>cap/sizeof(TexturedVertex)||
       mesh.vertices.size()>65532||mesh.stats.opaque_vertices>mesh.vertices.size()||
       mesh.vertices.size()%6||mesh.stats.opaque_vertices%6) return false;
    shader_=DVLB_ParseFile(reinterpret_cast<u32*>(const_cast<u8*>(atlas_shader_shbin)),atlas_shader_shbin_size);
    if(!shader_||shader_->numDVLE<1){release();return false;}
    if(R_FAILED(shaderProgramInit(&program_))){release();return false;}
    program_live_=true;
    if(R_FAILED(shaderProgramSetVsh(&program_,&shader_->DVLE[0]))){release();return false;}
    projection_=shaderInstanceGetUniformLocation(program_.vertexShader,"projection");
    if(projection_<0){release();return false;}
    if(!C3D_TexInit(&texture_,atlas.side(),atlas.side(),GPU_RGBA8)){release();return false;}
    texture_live_=true;
    if(!pack_pica_atlas_rgba8(atlas,static_cast<std::uint8_t*>(texture_.data),texture_.size)){
        release();return false;
    }
    C3D_TexSetFilter(&texture_,GPU_NEAREST,GPU_NEAREST);
    C3D_TexSetWrap(&texture_,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
    C3D_TexFlush(&texture_);
    vbo_=linearAlloc(mesh.vertices.size()*sizeof(TexturedVertex));
    if(!vbo_){release();return false;}
    count_=mesh.vertices.size();opaque_=mesh.stats.opaque_vertices;
    std::memcpy(vbo_,mesh.vertices.data(),mesh_bytes());
    if(R_FAILED(GSPGPU_FlushDataCache(vbo_,mesh_bytes()))){release();return false;}
    return true;
}
void PicaAtlasMesh::draw(const C3D_Mtx& mvp,bool transparent) {
    if(!vbo_||!texture_live_||!program_live_)return;
    const auto first=transparent?opaque_:0;
    const auto count=transparent?count_-opaque_:opaque_;
    if(!count)return;
    C3D_BindProgram(&program_);bound_=true;
    auto* attr=C3D_GetAttrInfo();AttrInfo_Init(attr);
    AttrInfo_AddLoader(attr,0,GPU_FLOAT,3);AttrInfo_AddLoader(attr,1,GPU_FLOAT,4);AttrInfo_AddLoader(attr,2,GPU_FLOAT,2);
    auto* buf=C3D_GetBufInfo();BufInfo_Init(buf);BufInfo_Add(buf,vbo_,sizeof(TexturedVertex),3,0x210);
    C3D_TexBind(0,&texture_);
    for(int i=0;i<6;++i) C3D_TexEnvInit(C3D_GetTexEnv(i));
    auto* env=C3D_GetTexEnv(0);
    C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR);
    C3D_TexEnvFunc(env,C3D_Both,GPU_MODULATE);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_DepthTest(true,GPU_GREATER,transparent?GPU_WRITE_COLOR:GPU_WRITE_ALL);
    if(transparent) C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ONE_MINUS_SRC_ALPHA);
    else C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,projection_,&mvp);
    C3D_DrawArrays(GPU_TRIANGLES,static_cast<int>(first),static_cast<int>(count));
}
void PicaAtlasMesh::release(shaderProgram_s* next_live_program) {
    // Must run outside frame. All resources are our own. Do not free until
    // GPU is quiescent; when mixing pipelines rebind the surviving shader.
    if(bound_){
        C3D_FrameSync();
        if(next_live_program){C3D_BindProgram(next_live_program);C3D_FrameSync();}
    }
    if(vbo_)linearFree(vbo_);
    if(texture_live_)C3D_TexDelete(&texture_);
    if(program_live_)shaderProgramFree(&program_);
    if(shader_)DVLB_Free(shader_);
    vbo_=nullptr;shader_=nullptr;texture_live_=program_live_=bound_=false;count_=opaque_=0;projection_=-1;
}
}
#endif
