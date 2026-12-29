#include "gameplay_ui.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
int main(){
    InputProfile p{};assert(parse_input_profile("VLINPUT1 20 180 90 1 1",p)&&p.deadzone==20&&p.invert_y);
    auto good=serialize_input_profile(p);assert(!good.empty()&&!parse_input_profile("VLINPUT1 100 180 90 1 1",p)&&serialize_input_profile(p)==good);
    assert(!parse_input_profile("VLINPUT1 20 180 90 1 1 trailing",p));
    DeviceInput d{};d.circle_y=156;d.circle_x=18;d.look_y=-156;d.a=true;d.right=true;
    auto input=normalize_device_input(d,p,.1);
    assert(input.forward==1&&input.strafe==0&&std::abs(input.yaw_delta-18)<.0001f&&std::abs(input.pitch_delta+9)<.0001f&&input.sprint&&!input.jump);
    Gameplay g;g.spawn({.5,1,.5});
    auto view=inventory_view(g,false);assert(view.count==9&&view.cells[0].selected&&!view.cells[0].known);
    assert(touch_cell(view,319,239)->slot==44&&touch_cell(view,320,239)==nullptr);
    ItemStack slots[46]{};slots[0]={3,1,true};slots[1]={2,4,true};slots[36]={1,1,true};
    assert(g.open_container(0,0,46)&&g.container_snapshot(0,0,slots,46));
    view=inventory_view(g,true);assert(view.count==41&&view.crafting_preview);
    auto hit=touch_cell(view,8,2);assert(hit&&hit->slot==1&&hit->item.count==4&&!hit->actionable);
    hit=touch_cell(view,45,2);assert(hit&&hit->kind==UiCellKind::craft_output&&hit->slot==0&&!hit->actionable);
    hit=touch_cell(view,8,31);assert(hit&&hit->slot==9&&hit->actionable);
    assert(g.open_container(3,0,2));view=inventory_view(g,true);
    assert(view.crafting_preview&&touch_cell(view,8,2)->known&&!touch_cell(view,8,31)->actionable);
    auto text=inventory_console(g,true);assert(text.find("Craft")!=std::string::npos&&text.find("preview only")!=std::string::npos);
    size_t lines=1,line=0;for(char ch:text){if(ch=='\n'){assert(line<40);line=0;++lines;}else ++line;}assert(lines==29&&line<40);
    assert(open_chat_keyboard(g)==ChatKeyboardResult::unavailable);
    std::puts("PASS configurable normalization, bounded transactional profile, exact inventory hitbox, authoritative read-only crafting preview, native keyboard host fallback");
}
