#include "recipe_book_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
struct Receipt{unsigned n=0;GameplayEvent event;};
bool emit(void* c,const GameplayEvent& e){auto& r=*static_cast<Receipt*>(c);r.n++;r.event=e;return true;}
std::string naming(const ItemStack& item){return item.item==5?"Planks":item.item==6?"Stone":"Other";}
ServerRecipeEntry recipe(uint32_t id,uint32_t item,uint8_t width=1){
    ServerRecipeEntry e{};e.id=id;e.type=1;e.width=width;e.height=1;e.result.icon={item,4,true};
    ServerRecipeSlot slot{};slot.icon={2,1,true};slot.alternatives={2,3};
    e.ingredients.assign(width,slot);return e;
}
int main(){
    Gameplay g;Receipt receipt;g.set_emitter(emit,&receipt);assert(g.spawn({.5,1,.5}));
    std::array<ItemStack,46> contents{};assert(g.open_container(0,1,46)&&g.container_snapshot(0,1,contents.data(),46));
    assert(g.update_server_recipes({recipe(52,5),recipe(20,6),recipe(62,5,3)},true));
    RecipeBookUi ui;assert(ui.open(g,naming)&&ui.rows.size()==2); // 3x1 excluded in player grid.
    ui.filter="planks";assert(ui.rebuild(g,naming)&&ui.rows==std::vector<uint32_t>{52});
    unsigned n=receipt.n;auto entry=ui.current(g);assert(entry&&entry->id==52&&ui.cycle(*entry,0)&&ui.ingredient_item(entry->ingredients[0],0)==3);
    assert(ui.review(g,true)&&ui.confirm&&receipt.n==n);
    assert(g.remove_server_recipes({52})&&ui.sync(g,naming)&&!ui.confirm&&ui.rows.empty()&&!ui.submit(g)&&receipt.n==n);
    assert(g.update_server_recipes({recipe(52,5)},false)&&ui.sync(g,naming)&&ui.rows.size()==1);
    assert(ui.review(g,false));assert(g.container_slot(0,2,9,{2,1,true}));assert(!ui.submit(g)&&receipt.n==n);
    assert(ui.review(g,true)&&ui.submit(g)&&ui.submitted&&!ui.visible&&receipt.n==n+1);
    assert(receipt.event.kind==EventKind::place_recipe&&receipt.event.value==52&&receipt.event.mode==1&&g.recipe_place_pending());
    assert(g.slots()[0].count==0); // Client has not fabricated a crafting result.
    assert(ui.open(g,naming)&&!ui.can_fill(g));ServerRecipeEntry ghost=recipe(UINT32_MAX,5);assert(g.server_ghost_recipe(0,ghost));assert(ui.can_fill(g));
    assert(ui.open(g,naming)&&ui.ghost_view&&!ui.can_fill(g)&&ui.current(g)&&ui.current(g)->id==UINT32_MAX);
    assert(!ui.review(g,true)&&receipt.n==n+1);ui.show_list();assert(ui.can_fill(g));
    puts("Server recipe book exact unlocked IDs, variants, stale review protection, max request and no local grant PASS");
}
