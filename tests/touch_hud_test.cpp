#include "touch_hud.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    TouchHud run;
    run.visible=true;
    auto sprint=[&](uint64_t time,float forward,bool sneak=false){
        Input m{};m.forward=forward;m.sneak=sneak;run.movement(m,time);return m.sprint;
    };
    assert(!sprint(0,1)&&!sprint(24,.5f)&&!sprint(45,1)&&!sprint(61,0));
    assert(sprint(207,1)&&sprint(1100,.8f)&&!sprint(1250,1,true));
    assert(!sprint(1300,1)&&!sprint(1400,0)&&!sprint(1610,1));
    run.hide();run.visible=true;
    assert(!sprint(1640,1)&&!sprint(1660,0)&&sprint(1700,1)&&!sprint(1720,0));
    InventoryFocus cursor;cursor.open(false,8);assert(cursor.index==35);
    cursor.open(true,0);assert(cursor.index==36);
    cursor.move(1,0,41);cursor.move(1,0,41);assert(cursor.index==40);
    cursor.move(0,1,41);assert(cursor.index==3);
    for(int count:{1,8,18,35,36,41})for(int index=0;index<41;index++)
        for(int dx=-1;dx<=1;dx++)for(int dy=-1;dy<=1;dy++){
            cursor.index=index;cursor.move(dx,dy,count);
            assert(cursor.index>=0&&cursor.index<count);
        }
    puts("PASS double-forward sprint, modal reset, inventory and crafting focus bounds");
    TouchHud hud;
    assert(!hud.tap(195,28)&&!hud.tap(275,28)&&!hud.tap(232,85));
    hud.visible=true;
    int hits=0;
    for(int y=0;y<240;y++)for(int x=0;x<320;x++){
        auto probe=hud;
        const bool right=x>=169&&x<312;
        const bool mode=TouchHud::touch_toggle.contains(x,y);
        const bool sprint=right&&y>=8&&y<58;
        const bool sneak=right&&y>=64&&y<114;
        if(probe.tap(x,y))++hits;
        assert(probe.sprint==sprint&&probe.sneak==sneak&&probe.touch_controls==mode);
        assert(probe.view==(TouchHud::view_toggle.contains(x,y)?Perspective::rear:Perspective::first));
    }
    assert(hits==143*50*2+46*26+44*26);
    assert(hud.tap(86,21)&&hud.view==Perspective::rear);
    assert(hud.tap(86,21)&&hud.view==Perspective::front);
    assert(hud.tap(86,21)&&hud.view==Perspective::first);
    TouchHud touch;touch.visible=true;assert(touch.tap(130,20)&&touch.touch_controls);
    auto m=touch.touch_input(true,true,82,10,.05);assert(m.consumed&&m.action==TouchControl::move&&m.motion.forward>.9f);
    m=touch.touch_input(true,false,150,35,.05);assert(m.motion.strafe>.9f);
    assert(!touch.touch_input(false,false,0,0,.05).consumed);
    m=touch.touch_input(true,true,306,35,.1);assert(m.action==TouchControl::look&&m.motion.yaw_delta>11);
    m=touch.touch_input(true,true,288,77,.05);assert(m.action==TouchControl::attack&&m.pressed);
    m=touch.touch_input(true,false,230,77,.05);assert(m.action==TouchControl::attack&&!m.pressed);
    touch.hide();assert(!touch.touch_input(true,false,288,77,.05).consumed);
    touch.visible=true;assert(touch.tap(288,106)&&!touch.touch_controls);
    assert(!hud.tap(168,22)&&!hud.tap(220,61)&&!hud.tap(270,181));
    assert(hud.tap(199,34)&&hud.sprint&&!hud.sneak);
    Input i{};hud.apply(i);assert(!i.sprint);
    i.forward=1;hud.apply(i);assert(i.sprint);
    i.sneak=true;hud.apply(i);assert(!i.sprint&&i.sneak);
    assert(hud.tap(198,32)&&!hud.sprint);
    assert(hud.tap(197,34)&&hud.tap(246,90)&&hud.sneak&&!hud.sprint);
    assert(hud.tap(246,90)&&!hud.sneak);
    assert(hud.tap(246,90)&&hud.tap(210,24)&&hud.sprint&&!hud.sneak);
    assert(hud.tap(280,36)&&!hud.sprint&&hud.view==Perspective::first);
    hud.cycle_view();assert(hud.view==Perspective::rear);
    hud.hide();assert(!hud.sprint&&!hud.sneak&&!hud.tap(280,36));
    hud.cycle_view();assert(hud.view==Perspective::rear);
    hud.visible=true;
    hud.cycle_view();assert(hud.view==Perspective::front);
    hud.cycle_view();assert(hud.view==Perspective::first);
    int barrier=-10;
    WorldQuery world{&barrier,[](void* ptr,int32_t,int32_t y,int32_t z){
        const bool solid=y==0||z==*static_cast<int*>(ptr);
        return BlockCell{solid?1u:0u,z<3,solid,solid};
    }};
    Vec3 eye{.5,2.62,.5},forward{0,0,1};
    assert(!follow_camera(Perspective::first,eye,forward,world).external());
    auto rear=follow_camera(Perspective::rear,eye,forward,world);
    assert(!rear.reverse&&rear.delta.z==-3.5&&rear.facing(forward).z==1);
    auto front=follow_camera(Perspective::front,eye,forward,world);
    assert(front.reverse&&front.delta.z>1&&eye.z+front.delta.z<2.81&&front.facing(forward).z==-1);
    barrier=-2;
    rear=follow_camera(Perspective::rear,eye,forward,world);
    assert(rear.external()&&eye.z+rear.delta.z>-.81);
    barrier=-1;
    assert(!follow_camera(Perspective::rear,eye,forward,world).external());
    assert(!follow_camera(Perspective::front,eye,forward,{}).external());
    // A verified partial block must not obstruct a clear eye ray; tall
    // walls/fences from the cell below still collide with the swept camera.
    int partial=1;
    WorldQuery shape_world{&partial,[](void* ptr,int32_t,int32_t y,int32_t z){bool solid=z==-2&&y==1;return BlockCell{solid?uint32_t(*static_cast<int*>(ptr)):0u,true,solid,solid};},
        [](void*,uint32_t state,Box* out,size_t cap)->size_t{
            if(!cap)return 0;
            out[0]=Box{0,0,0,1,state==1?.5:1.75,1};return 1;
        }};
    assert(follow_camera(Perspective::rear,eye,forward,shape_world).delta.z==-3.5);
    partial=2;
    auto fence=follow_camera(Perspective::rear,eye,forward,shape_world);
    assert(fence.external()&&fence.delta.z>-3.5);
    assert(!follow_camera(Perspective::rear,eye,{0,0,0},shape_world).external());
    puts("PASS all 76,800 hit positions, modal suppression, toggle priority, camera cycle, walls and unloaded edges");
}
