#include "inventory_modal_controller.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
struct Receipt{unsigned n=0;GameplayEvent event;};
bool emit(void* c,const GameplayEvent& e){auto& r=*static_cast<Receipt*>(c);r.n++;r.event=e;return true;}
std::string name(const ItemStack& item){return "Item "+std::to_string(item.item);}
int main(){
    Gameplay g;Receipt receipt;g.set_emitter(emit,&receipt);assert(g.spawn({.5,1,.5}));
    std::array<ItemStack,46> contents{};assert(g.open_container(0,1,46)&&g.container_snapshot(0,1,contents.data(),46));
    g.set_stack_limit_query([](void*,uint32_t item)->uint32_t{return item==2?64:0;});
    MovementTuning mode{};mode.abilities_known=true;mode.creative=true;mode.may_fly=true;assert(g.set_movement_tuning(mode));
    InventoryModalController modal;assert(modal.open_if_requested(g,{InventoryModalKey::select},1,2,32,name)&&modal.kind()==InventoryModalKind::creative);
    assert(!modal.valid(g,1,3));unsigned n=receipt.n;
    modal.step(g,{InventoryModalKey::accept},1,3,32,name);assert(!modal.visible()&&receipt.n==n);
    assert(modal.open_if_requested(g,{InventoryModalKey::touch,40,222},1,2,32,name));
    std::vector<uint16_t> fb(320*240+2,13);modal.draw(fb.data()+1,g,{},nullptr,nullptr);assert(fb.front()==13&&fb.back()==13);
    modal.step(g,{InventoryModalKey::cancel},1,2,32,name);assert(!modal.visible()&&receipt.n==n);
    std::array<ItemStack,37> beacon{};beacon[0]={2,1};
    g.set_recipe_tag_query([](void*,const std::string& tag,uint32_t item){return tag=="minecraft:beacon_payment_items"?(item==2?1:0):-1;});
    assert(g.open_container(17,1,37,0,10)&&g.container_snapshot(17,1,beacon.data(),37));
    assert(g.container_property(17,0,2)&&g.container_property(17,1,0)&&g.container_property(17,2,0));
    assert(modal.open_if_requested(g,{InventoryModalKey::touch,220,48},1,2,32,name)&&modal.kind()==InventoryModalKind::workstation);
    modal.step(g,{InventoryModalKey::touch,40,80},1,2,32,name);assert(receipt.n==n);
    modal.step(g,{InventoryModalKey::accept},1,2,32,name);assert(!modal.visible()&&modal.submitted()&&receipt.n==n+1&&receipt.event.kind==EventKind::beacon_effect);
    Gameplay recipe_game;Receipt recipe_receipt;recipe_game.set_emitter(emit,&recipe_receipt);assert(recipe_game.spawn({.5,1,.5}));
    assert(recipe_game.open_container(0,1,46)&&recipe_game.container_snapshot(0,1,contents.data(),46));
    ServerRecipeEntry recipe{};recipe.id=123;recipe.flags=2;recipe.type=1;recipe.width=1;recipe.height=1;recipe.result.icon={2,1,true};ServerRecipeSlot ingredient{};ingredient.icon={3,1,true};recipe.ingredients={ingredient};
    assert(recipe_game.update_server_recipes({recipe},true));InventoryModalController recipe_modal;
    assert(recipe_modal.open_if_requested(recipe_game,{InventoryModalKey::select},1,2,32,name)&&recipe_modal.kind()==InventoryModalKind::server_recipes);
    assert(recipe_modal.take_viewed_recipe()==UINT32_MAX);
    recipe_modal.step(recipe_game,{InventoryModalKey::none},1,2,32,name);assert(recipe_modal.take_viewed_recipe()==UINT32_MAX);
    recipe_modal.step(recipe_game,{InventoryModalKey::touch,40,44},1,2,32,name);assert(recipe_modal.take_viewed_recipe()==123);
    recipe_modal.recipe_viewed(123);recipe_modal.step(recipe_game,{InventoryModalKey::touch,40,44},1,2,32,name);assert(recipe_modal.take_viewed_recipe()==UINT32_MAX);
    puts("Unified inventory modal routing, exact world/session invalidation, framebuffer guards and deliberate workstation request PASS");
}
