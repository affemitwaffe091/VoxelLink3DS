#pragma once
#include "entity_nametag.hpp"
#include "block_actor_visuals.hpp"
namespace mc {
struct TextDisplayVisual {std::string_view text;ActorTransform transform;uint32_t line_width=200,background=0x40000000;uint8_t opacity=255,style=0;bool partial=false;};
// Parsed plain text from the type-bound server TextDisplay metadata only.
bool observed_text_display779(const EntitySurvival779*,const EntityState&,Vec3 camera,TextDisplayVisual&);
struct TextDisplayMesh {std::vector<MeshVertex> vertices;bool supported=false,partial=false,see_through=false;};
TextDisplayMesh build_text_display(const TextDisplayVisual&,const NameGlyphs&,Vec3 camera,
                                    VisualGlyphLookup=nullptr,const void* glyph_context=nullptr,size_t max_vertices=1800);
}
