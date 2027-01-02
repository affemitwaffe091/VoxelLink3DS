#include "full_vanilla_materials.hpp"
#include "indexed_quads.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace mc;
static const std::vector<AtlasGeometryElement>* geometry(BlockState id,void* p){return id==1?static_cast<std::vector<AtlasGeometryElement>*>(p):nullptr;}
int main(int argc,char** argv){
 TextureAtlas a;assert(a.initialize());auto tex=diagnostic_tile(1);assert(a.insert(1,tex.data(),tex.size()));
 AtlasGeometryElement e;e.precise_pos=true;e.overhang=true;e.from_q4={0,0,0};e.to_q4={256,256,256};e.faces[3].tile=1;e.faces[3].uv={0,0,16,16};e.shade=false;
 e.transformed.resize(24);auto* p=e.transformed.data()+12;
 p[0]={-53,128,128};p[1]={128,128,-53};p[2]={309,128,128};p[3]={128,128,309};
 std::vector<AtlasGeometryElement> elems{e};World w;assert(w.set_block(0,0,0,1));
 auto m=build_compact_mesh(capture_section_mesh(w,{0,0,0}),a,48000,nullptr,nullptr,nullptr,nullptr,0,geometry,&elems);
 assert(m.stats.complete&&m.vertices.size()==6);std::array<CompactVertex,4> four{};
 assert(index_quad(m.vertices.data(),four));bool negative=false,over=false;
 for(auto v:four){assert(v.pad==2&&v.y==128);negative|=v.x<0||v.z<0;over|=v.x>256||v.z>256;AlignedShortVertex q{};assert(precise_aligned_short_vertex(v,q)&&q.x==v.x&&q.z==v.z);assert(!aligned_short_vertex(v,q));}
 assert(negative&&over);
 AlignedShortVertex q{};for(int n:{-257,4353}){CompactVertex v{std::int16_t(n),0,0,255,255,255,255,0,0,2};assert(!precise_aligned_short_vertex(v,q));}
 if(argc==2){FullVanillaMaterials full;std::ifstream in(argv[1],std::ios::binary);assert(full.load(in,779));std::size_t n=0,rotated=0,overhang=0;unsigned max_elements=0;std::size_t dynamic=0,invisible=0;
   for(BlockState state=0;state<full.stats().states;state++){
    if(!full.has_asset(state))continue;
    if(full.invisible_model(state)){assert(!full.is_air(state)&&!full.style(state).visible&&!full.style(state).occludes&&!FullVanillaMaterials::geometry_cb(state,&full));++invisible;continue;}
    auto* g=FullVanillaMaterials::geometry_cb(state,&full);if(!g)continue;
    bool turns=false,overs=false;for(auto& x:*g){turns|=!x.transformed.empty();overs|=x.overhang;}const bool proxy=full.approximate_dynamic(state);if(proxy){assert(!full.style(state).occludes&&(g->size()>=1&&g->size()<=3));++dynamic;}if(!turns&&!overs&&!proxy)continue;
    if(!proxy){rotated+=turns;overhang+=overs;}max_elements=std::max(max_elements,unsigned(g->size()));
    // Verify every newly extended asset model emits valid GPU vertices;
    // placing at a section edge catches signed/overflow mishandling.
    World one;assert(one.set_block(15,15,15,state));auto mesh=build_compact_mesh(capture_section_mesh(one,{0,0,0}),full.atlas(),48000,FullVanillaMaterials::style_cb,&full,FullVanillaMaterials::tile_cb,&full,0,FullVanillaMaterials::geometry_cb,&full,FullVanillaMaterials::alpha_cb,&full,FullVanillaMaterials::tint_cb,&full,FullVanillaMaterials::uv_cb,&full);
    assert(mesh.stats.complete&&mesh.stats.quads&&mesh.vertices.size()%6==0);
    for(size_t i=0;i<mesh.vertices.size();i+=6){assert(index_quad(mesh.vertices.data()+i,four));for(auto v:four)assert(precise_aligned_short_vertex(v,q));}
    if(!proxy)++n;
   }
   assert(dynamic==full.stats().approximate_dynamic&&invisible==full.stats().invisible_model);printf("exact empty multipart nonair invisible states %zu PASS\n",invisible);printf("separately tagged static block-entity approximation states %zu PASS\n",dynamic);
   printf("private full material transformed/overhang models %zu states (rotation %zu, overhang %zu), max %u elements PASS\n",n,rotated,overhang,max_elements);
 }
 puts("PASS signed rotated face positions, indexed vertex bounds, legacy alignment rejects new units");
}
