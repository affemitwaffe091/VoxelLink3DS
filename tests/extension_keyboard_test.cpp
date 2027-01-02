#include "extension_keyboard.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    ExtensionKeyboard keyboard;keyboard.visible=true;
    for(auto key:extension_keys){
        const auto r=key.rect;assert(key.usage&&r.x>=0&&r.y>=0&&r.x+r.w<=320&&r.y+r.h<=240);
        auto down=keyboard.touch(true,true,r.x+r.w/2,r.y+r.h/2);
        assert(down.valid()&&down.down&&down.usage==key.usage);
        assert(!keyboard.touch(true,false,0,0).valid());
        auto up=keyboard.touch(false,false,0,0);assert(up.valid()&&!up.down&&up.usage==key.usage);
        assert(!keyboard.touch(false,false,0,0).valid());
    }
    keyboard.touch(true,true,20,220);auto e=keyboard.touch(true,true,20,100);assert(e.down&&e.modifiers==2);
    auto released=keyboard.close();assert(released.valid()&&!released.down&&released.modifiers==2);
    assert(!keyboard.visible);
    keyboard.visible=true;ControlLayout layout;layout.extension_shortcuts[0]=29;
    assert(!keyboard.touch(true,true,280,220,layout).valid()&&keyboard.quick);
    auto quick=keyboard.touch(true,true,75,48,layout);assert(quick.down&&quick.usage==29);
    assert(keyboard.touch(false,false,0,0,layout).usage==29);
    assert(!keyboard.touch(true,true,280,220,layout).valid()&&!keyboard.quick);
    assert(!keyboard.touch(true,true,196,14,layout).valid()&&keyboard.extra);
    for(auto key:extension_extra_keys){const auto r=key.rect;assert(r.x>=0&&r.y>=34&&r.x+r.w<=320&&r.y+r.h<=207);auto event=keyboard.touch(true,true,r.x+r.w/2,r.y+r.h/2);assert(event.down&&event.usage==key.usage);assert(keyboard.touch(false,false,0,0).usage==key.usage);}
    std::array<bool,232> observed{};auto usage=extension_keys[0].usage;
    for(size_t i=0;i<extension_keys.size()+extension_extra_keys.size();++i){assert(!observed[usage]);observed[usage]=true;const auto next=cycle_extension_usage(usage,1);assert(cycle_extension_usage(next,-1)==usage);usage=next;}assert(usage==extension_keys[0].usage&&observed[82]&&observed[89]&&observed[76]);
    assert(!keyboard.touch(true,true,196,14,layout).valid()&&!keyboard.extra);
    puts("Extension keyboard two exact HID pages, press/release, modifier capture, full key cycling and modal close PASS");
}
