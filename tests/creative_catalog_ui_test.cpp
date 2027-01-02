#include "creative_catalog_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
struct Receipt {unsigned count=0;GameplayEvent event{};};
bool emit(void* c,const GameplayEvent& e){auto& r=*static_cast<Receipt*>(c);r.count++;r.event=e;return true;}
std::string name(const ItemStack& item){return item.item==2?"Stone":item.item==10?"Tool":"Unknown";}
int main(){
    Gameplay g;Receipt receipt;g.set_emitter(emit,&receipt);assert(g.spawn({.5,1,.5}));
    std::array<ItemStack,46> contents{};contents[36]={10,1,true};
    assert(g.open_container(0,1,46)&&g.container_snapshot(0,1,contents.data(),46));
    g.set_stack_limit_query([](void*,uint32_t item)->uint32_t{return item==2?64:item==10?1:0;});
    CreativeCatalogUi ui;assert(!ui.open(g,1,2,32,name));
    MovementTuning mode{};mode.abilities_known=true;mode.creative=true;mode.may_fly=true;assert(g.set_movement_tuning(mode));
    assert(ui.open(g,1,2,32,name)&&ui.rows.size()==3&&ui.rows[1]==2);
    ui.select(1);const auto before=receipt.count;
    assert(ui.prepare(g)&&ui.confirm&&receipt.count==before&&ui.desired.count==64&&ui.before.item==10);
    assert(!ui.apply(g,2,2)&&receipt.count==before);ui.back();
    assert(ui.prepare(g));assert(g.container_slot(0,2,36,{2,7,true}));
    assert(!ui.apply(g,1,2)&&receipt.count==before&&!ui.confirm);
    assert(ui.prepare(g)&&ui.apply(g,1,2));
    assert(receipt.count==before+1&&receipt.event.kind==EventKind::creative_set_slot&&receipt.event.slot==36&&receipt.event.slot_item.count==64);
    // Actual Vanilla may suppress an exact predicted slot update. This is
    // not an acknowledgement: review shows projected and requires a distinct
    // second explicit action, with exact equality checked at submission.
    assert(ui.prepare(g)&&ui.before_projected&&ui.confirm);ui.back();
    assert(ui.prepare(g)&&ui.before_projected);
    assert(g.container_slot(0,3,36,{2,63,true}));assert(!ui.apply(g,1,2)&&receipt.count==before+1);
    assert(g.container_slot(0,4,36,{2,64,true}));
    assert(ui.prepare(g));ui.back();assert(!ui.confirm&&receipt.count==before+1);
    ui.filter="Tool";assert(ui.rebuild(g,32,name)&&ui.rows.size()==1&&ui.rows[0]==10);ui.toggle_count();
    assert(ui.prepare(g)&&ui.desired.count==1);mode.creative=false;assert(g.set_movement_tuning(mode));assert(!ui.apply(g,1,2));
    // A destructive replacement review must reject a newly observed patch,
    // even if count/item or a component CRC happen to be unchanged.
    ItemStack base{10,1,false};base.trim_present=true;base.trim_hash_known=true;base.trim_material=1;base.trim_pattern=2;base.trim_hash=55;
    assert(CreativeCatalogUi::same(base,base));auto different=base;different.trim_material=3;assert(!CreativeCatalogUi::same(base,different));
    auto book=std::make_shared<BookContent>();book->editable=true;book->pages={"A"};base={10,1,false};base.book=book;base.book_hash_known=true;base.book_hash=42;
    assert(CreativeCatalogUi::same(base,base));different=base;auto changed_book=std::make_shared<BookContent>(*book);changed_book->pages={"B"};different.book=changed_book;assert(!CreativeCatalogUi::same(base,different));
    base={10,1,false};base.use_cooldown_present=true;base.use_cooldown_hash_known=true;base.use_cooldown_seconds=2;base.use_cooldown_group="minecraft:test";base.use_cooldown_hash=1;
    assert(CreativeCatalogUi::same(base,base));different=base;different.use_cooldown_seconds=3;assert(!CreativeCatalogUi::same(base,different));
    base={10,1,false};base.potion_present=true;base.potion_hash_known=true;base.potion_color_present=true;base.potion_color=0xff;assert(CreativeCatalogUi::same(base,base));different=base;different.potion_color=0x100;assert(!CreativeCatalogUi::same(base,different));
    base={1,1,false};auto lodestone=std::make_shared<LodestoneTarget>();lodestone->target_known=true;lodestone->dimension="minecraft:overworld";lodestone->pos={12,-54,-21};base.lodestone=lodestone;base.lodestone_hash_known=true;base.lodestone_hash=0xe050a221;
    assert(CreativeCatalogUi::same(base,base));different=base;auto moved=std::make_shared<LodestoneTarget>(*lodestone);moved->pos.x=13;different.lodestone=moved;assert(!CreativeCatalogUi::same(base,different));
    puts("Creative catalog only observed creative mode, exact registry items, explicit stale-safe slot confirmation PASS");
}
