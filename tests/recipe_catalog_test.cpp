#include "recipe_catalog.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace mc;
static void p16(std::vector<uint8_t>&v,unsigned n){v.push_back(uint8_t(n>>8));v.push_back(uint8_t(n));}
static void p32(std::vector<uint8_t>&v,unsigned n){p16(v,n>>16);p16(v,n);}
static void recipe(std::vector<uint8_t>&v,int out,int count,int w,int h,std::array<uint16_t,9> sets){p16(v,out);p16(v,count);v.push_back(w);v.push_back(h);for(auto s:sets)p16(v,s);}
static std::array<uint8_t,32> digest(const char*hex){std::string h=hex;assert(h.size()==64);std::array<uint8_t,32> out{};for(size_t i=0;i<32;++i){auto n=[](char c){assert((c>='0'&&c<='9')||(c>='a'&&c<='f'));return c<='9'?c-'0':c-'a'+10;};out[i]=uint8_t(n(h[i*2])*16+n(h[i*2+1]));}return out;}
static std::vector<uint8_t> read(const char*p){std::ifstream f(p,std::ios::binary);assert(f);return {(std::istreambuf_iterator<char>(f)),{}};}
static bool emit(void*,const GameplayEvent&){return true;}
int main(int argc,char**argv){
 std::array<uint8_t,32> d{};d[0]=1;std::vector<uint8_t> v{'V','R','C','1'};p32(v,779);v.insert(v.end(),d.begin(),d.end());p32(v,3);p32(v,1);p32(v,3);
 p16(v,2);p16(v,1);p16(v,2);p16(v,1);p16(v,1);p16(v,1);p16(v,3); // overlapping sets
 p16(v,3);p16(v,4);
 recipe(v,10,2,2,1,{1,2});
 recipe(v,11,1,0,0,{1,2}); // shapeless, requires exact bipartite assignment
 recipe(v,12,1,1,1,{3}); // returns item 4
 RecipeCatalog r;
 assert(r.load(v.data(),v.size(),779,d)&&r.count()==3);
 RecipeGuideEntry guide{};uint32_t choice=0;
 assert(r.guide_count(true)==3&&r.guide_count(false)==3&&r.guide(0,false,guide));
 assert(guide.result.item==10&&guide.width==2&&guide.height==1&&guide.ingredients[0].item==1&&guide.ingredients[0].alternatives==2);
 assert(r.guide_choice(0,false,0,1,choice)&&choice==2&&!r.guide_choice(0,false,0,2,choice));
 assert(!r.load(v.data(),v.size()-1,779,d)&&r.count()==3);
 std::array<ItemStack,9> grid{},remaining{};
 grid[4]={1,1};grid[5]={2,1};assert(r.project(grid,{10,2},remaining));
 assert(!r.project(grid,{10,1},remaining));
 assert(r.project(grid,{11,1},remaining)); // matching sets [1,2] and [1] not greedy
 grid[4]={2,1};assert(!r.project(grid,{11,1},remaining));
 std::array<ItemStack,4> small{},small_rem{};small[3]={3,1};assert(r.project_grid(small,{12,1},small_rem)&&small_rem[3].item==4);
 small[3].count=2;assert(!r.project_grid(small,{12,1},small_rem)); // remainder overflow unmodeled
 Gameplay g;g.set_emitter(emit);g.set_stack_limit_query([](void*,uint32_t)->uint32_t{return 64;});r.bind(g);
 assert(g.recipe_guide_count(false)==3&&g.recipe_guide(1,true,guide)&&guide.result.item==11);
 assert(g.spawn({0,0,0}));std::array<ItemStack,46> slots{};slots[0]={10,2};slots[1]={2,2};slots[2]={1,2};
 assert(g.open_container(0,1,46)&&g.container_snapshot(0,1,slots.data(),46));
 assert(g.request_click(0,0,0)&&g.cursor().count==2);
 assert(g.request_click(0,0,0)&&g.cursor().count==4&&!g.slots()[1].count&&!g.slots()[2].count);
 slots={};slots[0]={12,1};slots[1]={3,1};assert(g.container_snapshot(0,2,slots.data(),46));
 assert(g.request_click(0,0,0)&&g.cursor().item==12&&g.slots()[1].item==4);
 assert(!g.container_slot(0,1,1,{4,1})); // stale update
 assert(g.container_slot(0,3,1,{4,1})&&g.container_known());
 std::puts("PASS shaped/mirror/translation, overlap-tag shapeless matching, component and remainder guards, repeated result merge and 2x2 remainder");
 if(argc==3){
  auto data=read(argv[1]);auto src=digest(argv[2]);
  assert(r.load(data.data(),data.size(),779,src)&&r.count()==1206);
  assert(r.guide_count(true)==1206&&r.guide_count(false)>100&&r.guide_count(false)<1206);
  for(size_t i=0;i<r.guide_count(false);++i){assert(r.guide(i,false,guide)&&guide.width<=2&&guide.height<=2);}
  std::printf("PASS local manual recipe guide: %zu 2x2 / %zu 3x3 factual recipes\n",r.guide_count(false),r.guide_count(true));
  small={{{75,1},{77,1},{77,1},{75,1}}};assert(r.project_grid(small,{417,1},small_rem)); // mixed planks
  small={{{1559,1},{1559,1},{1559,1},{1559,1}}};assert(r.project_grid(small,{855,1},small_rem));
  for(auto i:small_rem)assert(i.item==1294&&i.count==1); // real default crafting remainder
  grid={{{1158,1},{1158,1},{1158,1},{1241,3},{1172,1},{1241,3},{1089,2},{1089,2},{1089,2}}};
  assert(r.project(grid,{1242,1},remaining));assert(remaining[0].item==1151&&remaining[1].item==1151&&remaining[2].item==1151);
  grid[0].count=2;assert(!r.project(grid,{1242,1},remaining));
  std::puts("PASS exact official 1206 simple recipe catalog, mixed variants, honey block bottles and cake buckets");
 }
}
