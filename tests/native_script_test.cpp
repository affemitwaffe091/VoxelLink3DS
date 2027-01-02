#include "native_script.hpp"
#include <cassert>
#include <sstream>
#include <cstdio>
using namespace mc;
int main(){
    NativeScript vm;ScriptView v;
    auto load=[&](const std::string& s){std::istringstream in(s);return vm.load(in);};
    assert(load("local n=0; return function(x,y,z,fps,hp) n=n+1; return 'Y '..floor(y)..' # '..n, 75 end"));
    assert(vm.frame(0,63.9,0,30,20,v)&&v.hud=="Y 63 # 1"&&v.fov==75);
    assert(vm.frame(0,10,0,30,20,v)&&v.hud=="Y 10 # 2");
    assert(load("return function() return nil, nil end")&&vm.frame(0,0,0,0,-1,v)&&v.hud.empty()&&v.fov==0);
    assert(!load("while true do end"));
    assert(load("return function() while true do end end")&&!vm.frame(0,0,0,0,0,v)&&!vm.active());
    assert(load("return function() return io.open('file') end")&&!vm.frame(0,0,0,0,0,v));
    assert(load("return function() return nil, 100 end")&&!vm.frame(0,0,0,0,0,v));
    assert(!load(std::string(8193,' ')));
    assert(!load(std::string("\x1bLua",4)));
    assert(load("return function() local s='x'; while true do s=s..s end end")&&!vm.frame(0,0,0,0,0,v));
    assert(load("return function(x,y,z,f,h,k,d,m) if d then return 'KEY '..k, 80 else return 'UP '..k..' '..m end end"));
    assert(vm.set_key_event(4,true,2)&&vm.set_key_event(4,false,2)&&!vm.set_key_event(0,true));
    assert(vm.frame(0,0,0,0,20,v)&&v.hud=="KEY 4"&&v.fov==80);
    assert(vm.frame(0,0,0,0,20,v)&&v.hud=="UP 4 2"&&v.fov==0);
    assert(vm.frame(0,0,0,0,20,v)&&v.hud=="UP 0 0");
    for(unsigned i=0;i<16;++i)assert(vm.set_key_event(10,true));
    assert(!vm.set_key_event(10,true));vm.clear_keys();
    assert(vm.frame(0,0,0,0,20,v)&&v.hud=="UP 0 0");
    puts("Native Lua extension state, view output, invalid data, missing I/O, source, instruction and memory bounds PASS");
}
