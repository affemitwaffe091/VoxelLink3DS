#pragma once
#include "compact_atlas.hpp"
#ifdef __3DS__
#include <3ds.h>
#include <citro3d.h>
#include <map>
namespace mc {
// One texture and shader for all section VBOs. Owner thread only. Upload,
// clear, erase and release MUST be outside frame; all retirements fenced.
enum class AtlasVertexPath { compact, float32 };
// Explicit diagnostics only: keep compact and sampling production policy separate.
enum class AtlasSampleProbe { normal, solid_replace, atlas_center_replace, atlas_uv_replace };
class SharedAtlasPica {
public:
 SharedAtlasPica()=default;
 SharedAtlasPica(const SharedAtlasPica&)=delete;
 SharedAtlasPica& operator=(const SharedAtlasPica&)=delete;
 bool initialize(const TextureAtlas&,AtlasVertexPath path=AtlasVertexPath::compact,bool sample_texture=true,bool bind_without_sample=false,AtlasSampleProbe probe=AtlasSampleProbe::normal);
 // The caller must establish actual previous queue completion before upload,
 // erase, clear or release. A VBlank wait alone is NOT retirement.
 bool upload(SectionPos,const CompactMesh&);
 bool has(SectionPos p)const{return buffers_.find(p)!=buffers_.end();}
 bool erase(SectionPos);
 void clear();
 // One pass configures shared state; draw_section only changes VBO/matrix.
 // Caller must not change Citro3D state between these calls.
 bool begin_pass(bool transparent);
 bool draw_section(SectionPos,const C3D_Mtx& section_relative_mvp);
 void draw(SectionPos,const C3D_Mtx& section_relative_mvp,bool transparent=false);
 void release(shaderProgram_s* fallback=nullptr);
 std::size_t mesh_bytes()const{return bytes_;}
 std::size_t vertex_stride()const{return path_==AtlasVertexPath::compact?sizeof(CompactVertex):sizeof(TexturedVertex);}
 std::size_t texture_bytes()const{return texture_live_?texture_.size:0;}
 std::size_t section_count()const{return buffers_.size();}
 const std::map<SectionPos,std::size_t> section_sizes()const;
private:
 struct Buffer{void* ptr=nullptr;std::size_t capacity=0,count=0,opaque=0;};
 std::map<SectionPos,Buffer> buffers_;
 std::size_t bytes_=0;
 AtlasVertexPath path_=AtlasVertexPath::compact;bool sample_texture_=true,bind_without_sample_=false;
 AtlasSampleProbe probe_=AtlasSampleProbe::normal;float probe_u_=0,probe_v_=0;
 DVLB_s* shader_=nullptr;shaderProgram_s program_{};C3D_Tex texture_{};
 bool pass_ready_=false,transparent_=false;
 bool program_live_=false,texture_live_=false,bound_=false;int projection_=-1;
};
}
#endif
