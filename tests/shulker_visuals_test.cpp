#include "chest_visuals.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <cmath>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==2);FullVanillaMaterials mats;std::ifstream in(argv[1],std::ios::binary);assert(mats.load(in,779));
 ChestVisualCatalog catalog;assert(catalog.bind(mats));unsigned shulkers=0;
 for(unsigned id=17674;id<17776;++id)if(auto* m=catalog.find(id);m&&m->shulker)++shulkers;
 assert(shulkers==102);
 assert(has_container_visual_marker(0x80000001u)&&strip_container_visual_marker(0x80000001u)==1);
 assert(!has_container_visual_marker(0xf0000123u)&&strip_container_visual_marker(0xf0000123u)==0xf0000123u);
 for(unsigned state=17674;state<17680;++state){
  const auto* model=catalog.find(state);assert(model&&model->shulker&&model->base.size()==1&&model->lid.size()==1&&model->block_type==745);
  ChestTransitions t;BlockEvent779 event{{1,2,3},1,2,745};
  assert(!t.event(catalog,state,event,10));event.value=1;assert(t.event(catalog,state,event,10));assert(t.update(10,true).size()==1);
  auto instances=t.for_section({0,0,0});assert(instances.size()==1);
  assert(t.openness(instances[0],10)==0&&t.openness(instances[0],510)==1);
  event.value=2;assert(t.event(catalog,state,event,520)&&t.openness(instances[0],520)==1);
  auto closed=catalog.build(instances[0],0,{1,2,0});auto opened=catalog.build(instances[0],1,{1,2,0});
  assert(closed.stats.complete&&opened.stats.complete&&closed.vertices.size()==opened.vertices.size()&&closed.vertices.size()>=30);
  const unsigned face=model->facing,axis=face<2?1:face<4?2:0;const float expected=(face&1)?.5f:-.5f;
  bool rotated=false;
  for(size_t n=0;n<closed.vertices.size();++n){
    const auto& a=closed.vertices[n];const auto& b=opened.vertices[n];float delta[]={b.x-a.x,b.y-a.y,b.z-a.z};
    assert(std::abs(delta[axis]-expected)<.0001);
    for(unsigned i=0;i<3;i++)if(i!=axis&&std::abs(delta[i])>.1f)rotated=true;
  }
  assert(rotated);
  event.value=0;assert(t.event(catalog,state,event,521));assert(t.update(800,true).empty());assert(t.update(1021,true).size()==1);t.erase_retired({});assert(!t.pending());
 }
 printf("Actual 102 authorized shulker visual states; six-axis lid shift/rotation and exact action lifecycle, alias namespace separation PASS\n");
}
