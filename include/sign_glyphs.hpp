#pragma once
#include "block_entity_visuals.hpp"
#include "mesh.hpp"
#include "atlas_geometry.hpp"
#include "visual_glyphs.hpp"
#include <istream>
namespace mc {
class SignGlyphCatalog {
public:
 bool load(std::istream&,std::uint32_t expected_protocol);
 bool ready()const{return ready_;}
 const std::array<std::uint8_t,8>& glyph(unsigned c)const{return rows_[c>=32&&c<=126?c-32:unsigned('?'-32)];}
 unsigned advance(unsigned c)const;
 // Verified sign state facing, horizontal normal angle (0 south,4 west).
 int facing(BlockState state)const;
private:
 struct State{std::uint16_t id;std::uint8_t direction;};
 std::array<std::array<std::uint8_t,8>,95> rows_{};
 std::vector<State> states_;bool ready_=false;
};
struct SignGlyphMesh {std::vector<MeshVertex> vertices;bool supported=false,partial=false;};
// Actual owner material board plane, per-cell origin camera-relative before
// float conversion. This helper emits flat glyph geometry, never interprets
// text/actions. Exact renderer state ownership remains caller's responsibility.
SignGlyphMesh build_sign_glyph_mesh(const SignGlyphCatalog&,BlockState,const SignVisual&,bool back,
 const std::vector<AtlasGeometryElement>&,double origin_x,double origin_y,double origin_z,std::size_t max_vertices=4800,VisualGlyphLookup lookup=nullptr,const void* glyph_context=nullptr);
}
