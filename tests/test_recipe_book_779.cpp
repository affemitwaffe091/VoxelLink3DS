#include "recipe_book_779.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace mc;
namespace {
std::vector<uint8_t> hex(const std::string& s){std::vector<uint8_t>b;for(size_t i=0;i<s.size();i+=2)b.push_back(uint8_t(std::stoul(s.substr(i,2),nullptr,16)));return b;}
struct Fixture {std::vector<GameplayEvent> events;};
bool emit(void* c,const GameplayEvent& e){static_cast<Fixture*>(c)->events.push_back(e);return true;}
BlockCell cell(void*,int32_t,int32_t y,int32_t){return y==0?BlockCell{1,true,true,true}:BlockCell{0,true,false,false};}
size_t shape(void*,uint32_t,Box* b,size_t n){if(n)*b={0,0,0,1,1,1};return n?1:0;}
bool template_test(void*,const std::vector<uint8_t>& b,size_t& pos,ItemStack& out){if(pos+6>b.size()||b[pos]!=75||b[pos+1]!=4||b[pos+2]!=1||b[pos+3]!=0||b[pos+4]!=3||b[pos+5]!=7)return false;pos+=6;out={75,4,false};return true;}
}
int main(){
 auto add=hex("022a000104af01054b04000004a1030000010103af01b101032b0102010204af0104af01054b04000004a1030803000001");
 std::vector<ServerRecipeEntry> rows;bool replace=false;assert(decode_recipe_book_add779(add,rows,replace)&&replace&&rows.size()==2);
 assert(rows[0].id==42&&rows[0].type==0&&rows[0].ingredients[0].icon.item==175&&rows[0].result.icon.item==75&&rows[0].result.icon.count==4&&rows[0].station==417&&rows[0].group==-1&&rows[0].flags==3);
 assert(rows[1].id==43&&rows[1].type==1&&rows[1].width==2&&rows[1].height==1&&rows[1].group==7&&rows[1].category==3);
 for(size_t n=0;n<add.size();++n){auto short_packet=std::vector<uint8_t>(add.begin(),add.begin()+n);assert(!decode_recipe_book_add779(short_packet,rows,replace)&&replace&&rows.size()==2);}
 auto bad=add;bad[bad.size()-1]=2;assert(!decode_recipe_book_add779(bad,rows,replace));bad=add;bad[1]=43;assert(!decode_recipe_book_add779(bad,rows,replace));
 assert(!decode_recipe_book_add779(hex("812001"),rows,replace));
 auto ghost=hex("07000104af01054b04000004a103");int32_t window=0;ServerRecipeEntry display;
 assert(decode_ghost_recipe779(ghost,window,display)&&window==7&&display.id==UINT32_MAX&&display.result.icon.count==4);
 assert(decode_ghost_recipe779(hex("0700010603af01b101054b04000004a103"),window,display)&&display.ingredients[0].alternatives==std::vector<uint32_t>({175,177}));
 assert(decode_ghost_recipe779(hex("07000106000e6d696e6563726166743a6c6f6773054b04000004a103"),window,display)&&display.ingredients[0].tags[0]=="minecraft:logs"&&display.ingredients[0].approximate);
 assert(decode_ghost_recipe779(hex("07000104af01054b040100030704a103"),window,display,template_test)&&!display.result.icon.complete&&display.result.approximate);
 assert(!decode_ghost_recipe779(hex("07000104af01054b040100030704a103"),window,display));
 assert(!decode_ghost_recipe779(hex("070001020202020202020202020204af01054b04000004a103"),window,display));
 assert(decode_ghost_recipe779(hex("070204af0101054b04000004a303c8013eb33333"),window,display)&&display.type==2&&display.ingredients.size()==2&&display.ingredients[1].approximate);
 std::vector<uint32_t> remove;assert(decode_recipe_book_remove779(hex("022a2b"),remove)&&remove==std::vector<uint32_t>({42,43}));assert(!decode_recipe_book_remove779(hex("022a2a"),remove));
 Fixture f;Gameplay g;g.set_emitter(emit,&f);assert(g.spawn({.5,1,.5}));
 std::array<ItemStack,46> slots{};assert(g.open_container(0,0,46)&&g.container_snapshot(0,0,slots.data(),46,{}));auto revision=g.server_recipe_revision();
 assert(g.update_server_recipes(rows,true)&&g.server_recipe_revision()!=revision&&g.server_recipe_ids()==std::vector<uint32_t>({42,43}));
 assert(g.server_recipe_by_id(42)->id==42&&g.server_recipe(1)->id==43&&!g.server_recipe_by_id(999));
 auto large=rows[1];large.id=44;large.width=3;large.height=3;large.ingredients.resize(9);assert(g.update_server_recipes({large},false)&&g.server_recipe_count()==2&&!g.request_place_recipe(44));
 assert(g.request_place_recipe(42,true)&&g.recipe_place_pending()&&f.events.back().kind==EventKind::place_recipe&&f.events.back().value==42&&f.events.back().container==0&&f.events.back().mode==1);
 assert(!g.request_place_recipe(43)&&!g.menu_slot_actionable(1)&&!g.request_click(1,0,0)&&!g.slots()[0].count);
 assert(decode_ghost_recipe779(ghost,window,display)&&!g.server_ghost_recipe(7,display)&&g.server_ghost_recipe(0,display)&&!g.recipe_place_pending()&&g.ghost_recipe()->result.icon.count==4);
 assert(g.request_place_recipe(43)&&!g.ghost_recipe());assert(g.container_slot(0,1,0,{75,4,true})&&!g.recipe_place_pending()&&g.slots()[0].count==4);
 assert(g.remove_server_recipes({42})&&!g.server_recipe_by_id(42)&&g.server_recipe_count()==1);
 assert(g.request_place_recipe(43));WorldQuery w{nullptr,cell,shape};for(int i=0;i<100;++i)g.update(.05,{},w);assert(!g.recipe_place_pending()&&g.recipe_place_timed_out());
 assert(g.request_place_recipe(43)&&!g.recipe_place_timed_out());assert(g.server_close_container(0)&&!g.recipe_place_pending());assert(g.open_container(3,0,46,0,13)&&g.container_snapshot(3,0,slots.data(),46,{})&&g.server_recipe_count()==2&&g.server_recipe_by_id(44));
 assert(g.open_container(19,0,39,0,15)&&g.recipe_book_type()==1);
 assert(g.open_container(20,0,39,0,11)&&g.recipe_book_type()==2);
 assert(g.open_container(21,0,39,0,23)&&g.recipe_book_type()==3);
 assert(g.open_container(22,0,45,9,0)&&g.recipe_book_type()==-1);
 assert(g.open_container(0,0,46)&&g.recipe_book_type()==0);
 assert(g.open_container(23,0,46,0,13)&&g.recipe_book_type()==0);
 std::puts("PASS exact Vanilla recipe book, bounded transactional parser, real unlocked menu placement and ghost handling; no fabricated result");
}
