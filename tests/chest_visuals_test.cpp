#include "chest_visuals.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <cmath>
using namespace mc;
struct Ctx {FullVanillaMaterials* mats;ChestVisualCatalog* chest;};
static BlockStyle style(BlockState s,void* p){return static_cast<Ctx*>(p)->mats->style(s&~chest_visual_marker);}
static const std::vector<AtlasGeometryElement>* geom(BlockState s,void* p){
 auto& c=*static_cast<Ctx*>(p);
 if(auto* base=c.chest->base(s))return base;
 return FullVanillaMaterials::geometry_cb(s&~chest_visual_marker,c.mats);
}
int main(int argc,char**argv){
 assert(argc==2);FullVanillaMaterials mats;std::ifstream in(argv[1],std::ios::binary);assert(mats.load(in,779));
 ChestVisualCatalog catalog;assert(catalog.bind(mats));assert(catalog.size()>=200);
 constexpr BlockState chest=5543;const auto* model=catalog.find(chest);assert(model&&model->block_type==245);
 ChestTransitions transitions;BlockEvent779 event{{1,2,3},1,1,245};
 assert(transitions.event(catalog,chest,event,10));assert(transitions.update(10,false).empty());
 assert(transitions.update(10,true).size()==1);
 auto wanted=transitions.for_section({0,0,0});assert(wanted.size()==1);
 assert(transitions.openness(wanted[0],10)==0.&&transitions.openness(wanted[0],270)==1.);
 World world;std::array<BlockState,SECTION_VOLUME> states{};states[section_index(1,2,3)]=chest;assert(world.put_section({0,0,0},states.data()));
 auto snapshot=capture_section_mesh(world,{0,0,0});Ctx ctx{&mats,&catalog};
 auto original=build_compact_mesh(snapshot,mats.atlas(),48000,style,&ctx,nullptr,nullptr,0,geom,&ctx);
 assert(original.stats.complete&&original.vertices.size()>0);
 assert(mark_chest_snapshot(snapshot,wanted));assert(world.block(1,2,3)==chest);
 auto base=build_compact_mesh(snapshot,mats.atlas(),48000,style,&ctx,nullptr,nullptr,0,geom,&ctx);
 assert(base.stats.complete&&base.vertices.size()<original.vertices.size());
 auto shut=catalog.build(wanted[0],0.,{1,2,0}),opened=catalog.build(wanted[0],1.,{1,2,0});
 assert(shut.stats.complete&&opened.stats.complete&&shut.vertices.size()==opened.vertices.size());
 assert(base.vertices.size()+shut.vertices.size()==original.vertices.size());
 bool differs=false;for(size_t i=0;i<shut.vertices.size();i++)differs|=std::abs(shut.vertices[i].y-opened.vertices[i].y)>.01;assert(differs);
 event.value=0;assert(transitions.event(catalog,chest,event,271));
 assert(transitions.update(400,true).empty());assert(transitions.update(531,true).size()==1);
 assert(transitions.for_section({0,0,0}).empty());
 auto restored=capture_section_mesh(world,{0,0,0});assert(restored.states.size()==snapshot.states.size());
 transitions.erase_retired({});assert(!transitions.pending());
 event.value=1;event.block_type=0;assert(!transitions.event(catalog,chest,event,600));
 printf("Chest event id/target, %zu supported owner states, base+lid exact face count, immutable marker and restoration PASS\n",catalog.size());
}
