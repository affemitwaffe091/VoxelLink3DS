#pragma once
#include "compact_atlas.hpp"
#include "indexed_quads.hpp"
#include "mesh_admission.hpp"
#include "animated_atlas.hpp"
#ifdef __3DS__
#include <3ds.h>
#include <citro3d.h>
#include <map>
namespace mc {
// One texture and shader for all section VBOs. Owner thread only. Upload,
// clear, erase and release MUST be outside frame; all retirements fenced.
enum class AtlasVertexPath { compact, float32, float_indexed, paired_color_indexed, paired_position_indexed, aligned_short_indexed, aligned_precise_indexed };
// Explicit diagnostics only: keep compact and sampling production policy separate.
enum class AtlasSampleProbe { normal, solid_replace, atlas_center_replace, atlas_uv_replace };
class SharedAtlasPica {
public:
 SharedAtlasPica()=default;
 SharedAtlasPica(const SharedAtlasPica&)=delete;
 SharedAtlasPica& operator=(const SharedAtlasPica&)=delete;
 bool initialize(const TextureAtlas&,AtlasVertexPath path=AtlasVertexPath::compact,bool sample_texture=true,bool bind_without_sample=false,AtlasSampleProbe probe=AtlasSampleProbe::normal,std::size_t mesh_cap=8u*1024u*1024u);
 // The caller must establish actual previous queue completion before upload,
 // erase, clear or release. A VBlank wait alone is NOT retirement.
 bool upload(SectionPos,const CompactMesh&);
 // Existing tile only. Caller must supply actual owner queue completion.
 // cache_failure requires renderer retirement/reinitialization before draw.
 TexturePatchStatus patch_animated_tile(const TextureAtlas&,uint32_t,const uint8_t*,size_t,bool owner_queue_idle);
 bool has(SectionPos p)const{return buffers_.find(p)!=buffers_.end();}
 // Queue-completed owner only. Optional within-section back-to-front order;
 // allocation refusal preserves the original transparent draw and coverage.
 bool order_transparent(SectionPos,Vec3 direction,bool owner_queue_idle);
 bool needs_transparent_order(SectionPos,Vec3 direction)const noexcept;
 bool erase(SectionPos);
 void clear();
 // One pass configures shared state; draw_section only changes VBO/matrix.
 // Caller must not change Citro3D state between these calls.
 bool begin_pass(bool transparent);
 // Set only from observed clock; defaults to the exact prior daytime shade.
 void sky_daylight(float factor)noexcept;
 void distance_fog(bool enabled,float start,float end,uint32_t rgba)noexcept;
 bool draw_section(SectionPos,const C3D_Mtx& section_relative_mvp);
 // Query before computing a per-section model matrix. Zero means no submitted
 // primitives for this pass; source count preserves the geometric workload.
 std::size_t pass_source_vertices(SectionPos p,bool transparent) const noexcept;
 void draw(SectionPos,const C3D_Mtx& section_relative_mvp,bool transparent=false);
 void release(shaderProgram_s* fallback=nullptr);
 std::size_t mesh_cap()const{return mesh_cap_;}
 std::size_t vertex_bytes()const{return bytes_;}
 std::size_t mesh_bytes()const{return bytes_+shared_index_bytes()+alpha_index_bytes_;}
 std::size_t vertex_stride()const{return path_==AtlasVertexPath::compact?sizeof(CompactVertex):path_==AtlasVertexPath::paired_color_indexed?sizeof(PairedColorVertex):path_==AtlasVertexPath::paired_position_indexed?sizeof(PairedPositionVertex):(path_==AtlasVertexPath::aligned_short_indexed||path_==AtlasVertexPath::aligned_precise_indexed)?sizeof(AlignedShortVertex):sizeof(TexturedVertex);}
 std::size_t shared_index_bytes()const{return indices_?shared_quad_index_bytes:0;}
 std::size_t sorted_index_bytes()const{return alpha_index_bytes_;}
 std::size_t mesh_storage_bytes(std::size_t source_vertices)const{return indexed()?source_vertices/6*4*vertex_stride():source_vertices*vertex_stride();}
 std::size_t texture_bytes()const{return texture_live_?texture_.size:0;}
 std::size_t section_count()const{return buffers_.size();}
 static constexpr std::size_t section_cap(){return max_resident_mesh_sections;}
 const std::map<SectionPos,std::size_t> section_sizes()const;
private:
 bool indexed()const{return path_==AtlasVertexPath::float_indexed||path_==AtlasVertexPath::paired_color_indexed||path_==AtlasVertexPath::paired_position_indexed||path_==AtlasVertexPath::aligned_short_indexed||path_==AtlasVertexPath::aligned_precise_indexed;}
 struct Buffer{void* ptr=nullptr;std::size_t capacity=0,count=0,opaque=0;
  uint16_t* sorted=nullptr;std::size_t sorted_bytes=0;Vec3 sorted_direction{};bool sorted_valid=false;};
 void retire_order(Buffer&) noexcept;
 std::map<SectionPos,Buffer> buffers_;
 std::size_t bytes_=0,alpha_index_bytes_=0,mesh_cap_=8u*1024u*1024u;std::uint16_t* indices_=nullptr;
 AtlasVertexPath path_=AtlasVertexPath::compact;bool sample_texture_=true,bind_without_sample_=false;
 AtlasSampleProbe probe_=AtlasSampleProbe::normal;float probe_u_=0,probe_v_=0;
 const TextureAtlas* source_atlas_=nullptr;
 DVLB_s* shader_=nullptr;shaderProgram_s program_{};C3D_Tex texture_{},fog_texture_{};
 bool fog_live_=false,fog_enabled_=false;int fog_uniform_=-1;
 float fog_scale_=0,fog_bias_=0;uint32_t fog_color_=0;
 bool pass_ready_=false,transparent_=false;
 bool program_live_=false,texture_live_=false,bound_=false;int projection_=-1,daylight_=-1;float day_loss_=0;
};
}
#endif
