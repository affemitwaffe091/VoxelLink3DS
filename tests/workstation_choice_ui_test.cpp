#include "workstation_choice_ui.hpp"
#include "inventory_layout.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
struct Receipt{unsigned n=0;GameplayEvent event;};
bool emit(void* c,const GameplayEvent& e){auto& r=*static_cast<Receipt*>(c);r.n++;r.event=e;return true;}
int main(){
    Gameplay g;Receipt receipt;g.set_emitter(emit,&receipt);assert(g.spawn({.5,1,.5}));
    std::array<ItemStack,37> beacon{};beacon[0]={2,1};
    g.set_recipe_tag_query([](void*,const std::string& tag,uint32_t item){return tag=="minecraft:beacon_payment_items"?(item==2?1:0):-1;});
    assert(g.open_container(17,1,37,0,10)&&g.container_snapshot(17,1,beacon.data(),37));
    assert(g.container_property(17,0,2)&&g.container_property(17,1,0)&&g.container_property(17,2,0));
    WorkstationChoiceUi ui;assert(ui.open(g,1,2)&&ui.kind==WorkstationChoiceKind::beacon&&ui.beacon_level==2);
    unsigned n=receipt.n;ui.choose_beacon(4);assert(ui.beacon_primary==-1);
    ui.input(g,WorkstationChoiceKey::touch,40,80);assert(ui.beacon_primary==10&&receipt.n==n);
    ui.choose_secondary(2);assert(ui.beacon_secondary==-1&&ui.beacon_can_submit(g));
    ui.input(g,WorkstationChoiceKey::accept);assert(!ui.visible&&ui.submitted&&receipt.n==n+1&&receipt.event.kind==EventKind::beacon_effect&&receipt.event.value==10);
    assert(g.slots()[0].count==1&&g.beacon_pending());
    assert(g.container_slot(17,2,0,{}));
    assert(ui.open(g,1,2));ui.choose_beacon(0);assert(!ui.beacon_can_submit(g));ui.input(g,WorkstationChoiceKey::accept);assert(ui.visible&&receipt.n==n+1);
    assert(!ui.valid(g,1,3));
    auto bn=[](void*,uint32_t id,std::string& name){if(id==42){name="minecraft:stripe_bottom";return true;}if(id==17){name="minecraft:cross";return true;}return false;};
    auto bt=[](void*,const std::string& tag,std::vector<uint32_t>& out){if(tag=="minecraft:no_item_required"){out={42,17};return true;}return false;};
    std::array<ItemStack,40> loom{};loom[0]={1442,2};loom[1]={1237,2};
    assert(g.open_container(18,1,40,0,19)&&g.container_snapshot(18,1,loom.data(),40));
    g.set_banner_queries(bn,bt);n=receipt.n;
    assert(ui.open(g,1,2)&&ui.kind==WorkstationChoiceKind::loom&&ui.loom_rows.size()==2);
    ui.input(g,WorkstationChoiceKey::touch,40,65);assert(ui.loom_selected==1&&receipt.n==n);
    ui.input(g,WorkstationChoiceKey::accept);assert(ui.submitted&&!ui.visible&&receipt.n==n+1&&receipt.event.kind==EventKind::menu_button&&receipt.event.value==1);
    assert(workstation(g)==Workstation::loom&&inventory_page_count(g)==1);
    for(size_t i=0;i<g.slot_count();++i){auto rect=menu_slot_rect(g,i,0);assert(menu_hit_slot(g,0,rect.x+rect.w/2,rect.y+rect.h/2)==int(i));}
    assert(workstation_result_slot(Workstation::loom,3)&&workstation_result_slot(Workstation::cartography,2)&&!workstation_result_slot(Workstation::beacon,0));
    g.set_recipe_catalog({},{{{1},{},{367,2}},{{1},{},{366,1}},{{74},{},{500,1}}});
    std::array<ItemStack,38> stone{};stone[0]={1,1};
    assert(g.open_container(19,1,38,0,25)&&g.container_snapshot(19,1,stone.data(),38));
    assert(ui.open(g,1,2)&&ui.stonecut_rows.size()==2);n=receipt.n;
    ui.input(g,WorkstationChoiceKey::touch,245,40);assert(ui.stonecut_selected==1&&receipt.n==n);
    assert(g.container_slot(19,2,0,{74,1}));
    ui.input(g,WorkstationChoiceKey::accept);assert(ui.visible&&!ui.submitted&&receipt.n==n&&ui.stonecut_rows.size()==1);
    ui.input(g,WorkstationChoiceKey::touch,240,221);assert(!ui.visible&&ui.submitted&&receipt.n==n+1&&receipt.event.kind==EventKind::menu_button&&receipt.event.value==0);
    puts("Beacon tier/payment explicit UI, Loom server ordered pattern selection, actual events and precise slot layouts PASS");
}
