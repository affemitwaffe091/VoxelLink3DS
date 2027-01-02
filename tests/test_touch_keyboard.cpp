#include "gameplay_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    TouchKeyboard k;
    assert(!k.open(KeyboardPurpose::endpoint,"bad address"));
    assert(k.open(KeyboardPurpose::endpoint,"192.168.1.1"));auto rev=k.revision();
    assert(!k.touch(-1,80)&&k.revision()==rev);
    auto previous=k.console();assert(k.console()==previous&&k.revision()==rev);
    assert(k.touch(96,180)&&k.revision()!=rev); // SYMBOL
    assert(k.touch(6*32+4,106)); // :
    assert(!k.touch(32+4,80)); // @ invalid endpoint
    assert(k.text()=="192.168.1.1:");
    assert(k.touch(96,180)); // ABC
    assert(k.touch(32+4,80)&&k.text()=="192.168.1.1:2");
    assert(k.touch(300,180)&&k.state()==KeyboardState::accepted);
    assert(!k.touch(0,80));
    k.close();assert(k.text().empty()&&k.state()==KeyboardState::closed);
    assert(k.open(KeyboardPurpose::chat,"hi"));
    assert(k.touch(130,180)&&k.text()=="hi ");
    assert(k.touch(0,180)&&k.touch(4,104)&&k.text()=="hi Q");
    assert(k.touch(220,180)&&k.text()=="hi ");
    auto display=k.console();size_t lines=1,line=0;
    for(char ch:display){if(ch=='\n'){assert(line<40);line=0;++lines;}else ++line;}
    assert(lines==29&&line<40);
    assert(!k.touch(-1,104)&&!k.touch(320,104)&&!k.touch(0,79));
    k.cancel();assert(k.text().empty()&&k.state()==KeyboardState::cancelled);
    assert(k.open(KeyboardPurpose::chat,std::string(256,'a'))&&!k.touch(4,104));
    k.backspace();assert(k.touch(4,104)&&k.text().size()==256);
    Gameplay g;assert(gameplay_hud(g,{}).find("HP ?")!=std::string::npos);
    assert(gameplay_hud(g,{true,18.5f,15,2.f}).find("HP 18.5")!=std::string::npos);
    assert(open_chat_keyboard(g)==ChatKeyboardResult::unavailable);
    UiEdgeLatch latch;UiEdge edge{};
    assert(!latch.capture(10,4,{2,2,0,0,false}));
    assert(latch.capture(10,4,{6,7,17,28,true}));
    assert(!latch.capture(20,4,{4,4,0,0,false})&&latch.coalesced()==1);
    assert(latch.take(50,edge)&&edge.down==4&&edge.held==7&&edge.touched&&edge.x==17&&edge.y==28);
    assert(!latch.take(51,edge));
    assert(latch.capture(100,4,{4,4,0,0,false})&&!latch.take(201,edge)&&latch.expired()==1);
    assert(latch.capture(210,4,{4,4,0,0,false}));latch.clear();assert(!latch.take(211,edge));
    TouchKeyboard rename;assert(!rename.open(KeyboardPurpose::rename,std::string(51,'a')));
    assert(rename.open(KeyboardPurpose::rename,std::string(49,'a'))&&rename.touch(145,180));
    assert(rename.text().size()==50&&!rename.touch(1,80));rename.accept();assert(rename.state()==KeyboardState::accepted);
    // Plain SELECT local menu is a short-lived edge, not its later held
    // state, and replay never includes unrelated gameplay buttons.
    assert(latch.capture(300,4,{4|16,4|16,0,0,false}));
    assert(latch.take(340,edge)&&edge.down==4&&edge.held==(4|16)&&!edge.touched);
    assert(!latch.take(341,edge));

    std::puts("PASS UI edge expiry and immutable key/touch snapshots");
    std::puts("PASS applet-free endpoint and chat keyboard, bounded ASCII input, touch and console geometry, server vitals HUD");
    return 0;
}
