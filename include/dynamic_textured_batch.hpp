#pragma once
#include "textured_mesh.hpp"
namespace mc {
// Validates complete CPU batch before changing any GPU resources.
bool validate_dynamic_textured_mesh(const TexturedMesh&,std::size_t capacity);
}
#ifdef __3DS__
#include <3ds.h>
#include <citro3d.h>
namespace mc {
// Optional separate owner-only textured atlas/VBO for banner/actor batches.
// Never call init/upload/release in active frame or without actual queue idle.
// No VBlank-only fence, no raw GPU commands, no terrain atlas mutation.
class DynamicTexturedBatchPica {
public:
 DynamicTexturedBatchPica()=default;
 DynamicTexturedBatchPica(const DynamicTexturedBatchPica&)=delete;
 DynamicTexturedBatchPica& operator=(const DynamicTexturedBatchPica&)=delete;
 bool initialize(const TextureAtlas&,std::size_t capacity,bool owner_queue_idle);
 // Optional replacement atlas of same dimensions, otherwise existing texture.
 // On failure after a write, usable() becomes false until release+initialize.
 bool upload(const TexturedMesh&,const TextureAtlas* replacement,bool owner_queue_idle,const TexturedMesh* viewmodel=nullptr);
 bool draw(const C3D_Mtx&,bool transparent);
 bool draw_viewmodel(const C3D_Mtx&,bool transparent);
 // Original celestial sheets use opaque black as additive zero, not alpha.
 bool draw_viewmodel_additive(const C3D_Mtx&);
 bool release(bool owner_queue_idle,shaderProgram_s* fallback=nullptr);
 bool usable()const{return usable_;}
 std::size_t vertices()const{return count_;}
private:
 DVLB_s* shader_=nullptr;shaderProgram_s program_{};C3D_Tex texture_{};
 void* vbo_=nullptr;std::size_t cap_=0,count_=0,opaque_=0,view_count_=0,view_opaque_=0;unsigned side_=0;
 bool program_live_=false,texture_live_=false,bound_=false,usable_=false;
 int projection_=-1;
 bool draw_range(const C3D_Mtx&,size_t begin,size_t count,bool transparent,bool viewmodel,bool additive=false);
};
}
#endif
