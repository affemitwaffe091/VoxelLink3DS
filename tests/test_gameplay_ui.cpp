#include "gameplay_ui.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
int main(){
    // Full and diagonal Circle Pad travel must not rotate the camera,
    // including the A + movement combination used to sneak.
    WorldQuery flat{};
    flat.block=[](void*,int32_t,int32_t y,int32_t){
        return y==0?BlockCell{1,true,true,true}:BlockCell{0,true,false,false};
    };
    for(int x:{-156,0,156})for(int y:{-156,0,156})for(bool sneak:{false,true}){
        if(!x&&!y)continue;
        DeviceInput pad{};pad.circle_x=x;pad.circle_y=y;pad.a=sneak;
        auto move=normalize_device_input(pad,{},.05);
        assert(move.yaw_delta==0&&move.pitch_delta==0&&move.sneak==sneak);
        Gameplay player;assert(player.spawn({.5,1,.5},24,-13));
        for(int tick=0;tick<20;++tick)assert(player.update(.05,move,flat)==1);
        auto state=player.player();
        assert(state.yaw==24&&state.pitch==-13);
        assert(std::hypot(state.position.x-.5,state.position.z-.5)>.1);
    }
    DeviceInput sticks{};sticks.look_x=120;sticks.look_y=90;
    auto look=normalize_device_input(sticks,{},.05);
    assert(!look.forward&&!look.strafe&&look.yaw_delta>0&&look.pitch_delta<0);
    sticks.circle_y=156;sticks.circle_x=-100;
    auto together=normalize_device_input(sticks,{},.05);
    assert(together.forward==1&&together.strafe<0);
    assert(together.yaw_delta==look.yaw_delta&&together.pitch_delta==look.pitch_delta);
    DeviceInput buttons{};buttons.b=true;
    auto jump=normalize_device_input(buttons,{},.05);
    assert(jump.jump&&!jump.sprint&&!jump.sneak);
    buttons.a=true;buttons.b=false;
    auto sneak=normalize_device_input(buttons,{},.05);
    assert(!sneak.jump&&!sneak.sprint&&sneak.sneak);
    puts("PASS independent movement, C-Stick, jump and sneak");
    InputProfile p{};assert(parse_input_profile("VLINPUT1 20 180 90 1 1",p)&&p.deadzone==20&&p.invert_y);
    auto good=serialize_input_profile(p);assert(!good.empty()&&!parse_input_profile("VLINPUT1 100 180 90 1 1",p)&&serialize_input_profile(p)==good);
    assert(!parse_input_profile("VLINPUT1 20 180 90 1 1 trailing",p));
    DeviceInput d{};d.circle_y=156;d.circle_x=18;d.look_y=-156;d.a=true;d.look_x=156;
    auto input=normalize_device_input(d,p,.1);
    assert(input.forward==1&&input.strafe==0&&std::abs(input.yaw_delta-18)<.0001f&&std::abs(input.pitch_delta+9)<.0001f&&!input.sprint&&input.jump&&!input.sneak);
    InputProfile advanced{};
    auto& layout=advanced.layout;assert(layout.valid());
    const uint32_t untouched=(1u<<3)|(1u<<20)|(1u<<31);
    assert(layout.remap(untouched)==untouched);
    assert(layout.assign(11,12));
    assert(layout.remap(play_buttons[12])==play_buttons[11]);
    assert(layout.remap(play_buttons[11])==play_buttons[12]);
    assert(layout.remap(play_buttons[12]|play_buttons[11]|untouched)==(play_buttons[12]|play_buttons[11]|untouched));
    auto original=layout.touch[0];
    assert(layout.edit(0,{8,8,136,54})&&!layout.edit(0,{160,8,140,54}));
    assert(layout.touch[0].w==136&&layout.touch[0].x==original.x);
    layout.sprint_toggle=true;layout.sneak_toggle=true;layout.german=true;layout.extension_shortcuts[0]=29;
    ActionToggle t;t.update(true,true,true,true,layout);assert(t.sprint&&t.sneak);
    t.update(false,false,false,false,layout);assert(t.sprint&&t.sneak);
    t.update(true,true,true,true,layout);assert(!t.sprint&&!t.sneak);
    InputProfile roundtrip{};auto advanced_text=serialize_input_profile(advanced);
    assert(parse_input_profile(advanced_text,roundtrip)&&serialize_input_profile(roundtrip)==advanced_text);
    assert(roundtrip.layout.german&&roundtrip.layout.sneak_toggle&&roundtrip.layout.bindings[11]==12&&roundtrip.layout.extension_shortcuts[0]==29);
    auto old=advanced_text;old.replace(0,8,"VLINPUT2");
    for(int i=0;i<8;i++)old.erase(old.rfind(' '));
    assert(parse_input_profile(old,roundtrip)&&roundtrip.layout.extension_shortcuts==default_extension_shortcuts);
    auto malformed=advanced;malformed.layout.extension_shortcuts[0]=0;assert(serialize_input_profile(malformed).empty());
    malformed=advanced;malformed.layout.bindings[0]=1;assert(serialize_input_profile(malformed).empty());
    malformed=advanced;malformed.layout.touch[0].x=-1;assert(serialize_input_profile(malformed).empty());
    Gameplay g;g.spawn({.5,1,.5});
    auto view=inventory_view(g,false);assert(view.count==9&&view.cells[0].selected&&!view.cells[0].known);
    assert(touch_cell(view,319,239)->slot==44&&touch_cell(view,320,239)==nullptr);
    assert(g.server_player_inventory_slot(36,{7,4,true}));
    view=inventory_view(g,false);assert(view.cells[0].known&&view.cells[0].item.count==4&&!view.cells[1].known);
    ItemStack slots[46]{};slots[0]={3,1,true};slots[1]={2,4,true};slots[36]={1,1,true};
    assert(g.open_container(0,0,46)&&g.container_snapshot(0,0,slots,46));
    view=inventory_view(g,true);assert(view.count==46&&view.crafting_preview);
    auto hit=touch_cell(view,170,24);assert(hit&&hit->slot==1&&hit->item.count==4&&hit->actionable);
    hit=touch_cell(view,247,36);assert(hit&&hit->kind==UiCellKind::craft_output&&hit->slot==0&&!hit->actionable);
    hit=touch_cell(view,25,91);assert(hit&&hit->slot==9&&hit->actionable);
    assert(touch_cell(view,18,24)->slot==5&&touch_cell(view,18,24)->actionable==g.menu_slot_actionable(5));
    assert(touch_cell(view,91,49)->slot==45&&touch_cell(view,91,49)->actionable==g.menu_slot_actionable(45));
    for(size_t i=0;i<view.count;++i){const auto& c=view.cells[i];assert(touch_cell(view,c.x+c.w/2,c.y+c.h/2)==&c);}
    assert(inventory_focus_move(view,0,1,0)==1);
    assert(g.open_container(6,0,90,54));ItemStack large[90]{};large[89]={17,4,true};
    assert(g.container_snapshot(6,0,large,90));view=inventory_view(g,true);
    assert(view.count==90&&view.pages==1&&view.chest_rows==6);
    for(size_t i=0;i<view.count;++i){const auto& c=view.cells[i];assert(c.y+c.h<=208&&touch_cell(view,c.x+c.w/2,c.y+c.h/2)==&c);}
    assert(view.cells[89].item.count==4&&view.cells[89].kind==UiCellKind::hotbar);
    assert(g.open_container(3,0,2));view=inventory_view(g,true);
    assert(view.remote_menu&&!view.crafting_preview&&touch_cell(view,8,2)==nullptr&&!touch_cell(view,8,31)->actionable);
    auto text=inventory_console(g,true);assert(text.find("SERVER CONTAINER")!=std::string::npos&&text.find("Server changed: close and reopen")!=std::string::npos);
    // Unknown menu with actual authoritative snapshot remains inspect-only.
    ItemStack unknown[2]{};assert(g.container_snapshot(3,0,unknown,2));
    text=inventory_console(g,true);assert(text.find("Inspect only")!=std::string::npos&&!touch_cell(inventory_view(g,true),8,31)->actionable);
    size_t lines=1,line=0;for(char ch:text){if(ch=='\n'){assert(line<40);line=0;++lines;}else ++line;}assert(lines==29&&line<40);
    ItemStack chest[90]{};chest[89]={17,4,true};assert(g.open_container(5,2,90)&&g.container_snapshot(5,2,chest,90));
    view=inventory_view(g,true,2);assert(view.page==2&&view.pages==3&&view.count==18);
    hit=touch_cell(view,8+8*34,31+34);assert(hit&&hit->slot==89&&hit->item.count==4&&!hit->actionable);
    struct StationCase{uint32_t type;size_t count;Workstation station;};
    for(auto c:{StationCase{13,46,Workstation::crafting},{15,39,Workstation::furnace},{9,39,Workstation::anvil},{22,40,Workstation::smithing},{12,41,Workstation::brewing},{25,38,Workstation::stonecutter}}){
        assert(g.open_container(9,0,c.count,0,c.type));ItemStack items[46]{};
        assert(g.container_snapshot(9,0,items,c.count));
        view=inventory_view(g,true);
        assert(view.station==c.station&&view.pages==1&&view.count==c.count);
        for(size_t i=0;i<view.count;++i){
            const auto& cell=view.cells[i];int x=cell.x+cell.w/2,y=cell.y+cell.h/2;
            assert(cell.y+cell.h<=208&&touch_cell(view,x,y)==&cell&&menu_hit_slot(g,0,x,y)==cell.slot);
        }
    }
    assert(g.open_container(9,0,41,5,16));ItemStack hopper[41]{};
    assert(g.container_snapshot(9,0,hopper,41));view=inventory_view(g,true);
    assert(view.count==41&&view.storage_slots==5&&view.chest_rows==1);
    for(size_t i=0;i<view.count;++i){const auto& cell=view.cells[i];assert(cell.w>0&&cell.h>0&&menu_hit_slot(g,0,cell.x+cell.w/2,cell.y+cell.h/2)==cell.slot);}
    assert(open_chat_keyboard(g)==ChatKeyboardResult::unavailable);
    std::puts("PASS configurable normalization, bounded transactional profile, exact inventory hitbox, authoritative read-only crafting preview, native keyboard host fallback");
}
