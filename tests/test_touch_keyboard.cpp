#include "gameplay_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    TouchKeyboard k;
    assert(!k.open(KeyboardPurpose::endpoint,"bad address"));
    assert(k.open(KeyboardPurpose::endpoint,"192.168.1.1"));
    assert(k.touch(96,180)); // SYMBOL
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
    std::puts("PASS applet-free endpoint and chat keyboard, bounded ASCII input, touch and console geometry, server vitals HUD");
    return 0;
}
