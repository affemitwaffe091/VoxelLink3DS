#pragma once
#include "textured_mesh.hpp"
#ifdef __3DS__
#include <3ds.h>
#include <citro3d.h>
namespace mc {
// Optional single immutable textured VBO/atlas draw object. All operations
// occur on the graphics owner thread; initialize/release outside active frame.
// Explicit release required before C3D_Fini. If another renderer continues,
// supply its live shader to release() to avoid stale bound shader state.
class PicaAtlasMesh {
public:
    PicaAtlasMesh()=default;
    PicaAtlasMesh(const PicaAtlasMesh&)=delete;
    PicaAtlasMesh& operator=(const PicaAtlasMesh&)=delete;
    bool initialize(const TextureAtlas& atlas,const TexturedMesh& mesh);
    void draw(const C3D_Mtx& mvp,bool transparent=false);
    void release(shaderProgram_s* next_live_program=nullptr);
    std::size_t mesh_bytes() const noexcept {return count_*sizeof(TexturedVertex);}
private:
    DVLB_s* shader_=nullptr;
    shaderProgram_s program_{};
    bool program_live_=false,texture_live_=false,bound_=false;
    int projection_=-1;
    C3D_Tex texture_{};
    void* vbo_=nullptr;
    std::size_t count_=0,opaque_=0;
};
}
#endif
