#include "native_script.hpp"
extern "C" {
#include <lua5.1/lua.h>
#include <lua5.1/lauxlib.h>
}
#include <algorithm>
#include <cmath>
#include <cstdlib>
#ifdef VOXELLINK_LUAJIT_TEST
extern "C" int luaJIT_setmode(lua_State*,int,int);
#endif
namespace mc {
namespace {
void limit(lua_State* l,lua_Debug*){luaL_error(l,"instruction budget");}
int floor_value(lua_State* l){lua_pushnumber(l,std::floor(luaL_checknumber(l,1)));return 1;}
int abs_value(lua_State* l){lua_pushnumber(l,std::abs(luaL_checknumber(l,1)));return 1;}
int min_value(lua_State* l){lua_pushnumber(l,std::min(luaL_checknumber(l,1),luaL_checknumber(l,2)));return 1;}
int max_value(lua_State* l){lua_pushnumber(l,std::max(luaL_checknumber(l,1),luaL_checknumber(l,2)));return 1;}
int setup(lua_State* l){
    lua_pushcfunction(l,floor_value);lua_setglobal(l,"floor");
    lua_pushcfunction(l,abs_value);lua_setglobal(l,"abs");
    lua_pushcfunction(l,min_value);lua_setglobal(l,"min");
    lua_pushcfunction(l,max_value);lua_setglobal(l,"max");
    return 0;
}
}
void* NativeScript::allocate(void* ctx,void* p,size_t old,size_t n){
    auto& total=static_cast<NativeScript*>(ctx)->bytes_;
    if(!p)old=0;
    if(old>total)return nullptr;
    if(!n){std::free(p);total-=old;return nullptr;}
    if(n>memory_cap-(total-old))return nullptr;
    void* next=std::realloc(p,n);if(next)total=total-old+n;return next;
}
void NativeScript::clear(){
    if(state_){lua_close(state_);state_=nullptr;}bytes_=0;clear_keys();
}
bool NativeScript::load(std::istream& in){
    clear();std::string src;
    for(int c;(c=in.get())!=EOF;){
        if(src.size()>=source_cap||(c!=10&&c!=13&&c!=9&&(c<32||c>126)))return false;
        src+=char(c);
    }
    if(!in.eof()||in.bad()||src.empty())return false;
    state_=lua_newstate(allocate,this);if(!state_)return false;
#ifdef VOXELLINK_LUAJIT_TEST
    luaJIT_setmode(state_,0,0); // interpreter only in host tests
#endif
    // Do NOT open Lua standard libraries. Only four bounded numeric functions.
    if(lua_cpcall(state_,setup,nullptr)!=0){clear();return false;}
    if(luaL_loadbuffer(state_,src.data(),src.size(),"native-mod")!=0){clear();return false;}
    lua_sethook(state_,limit,LUA_MASKCOUNT,10000);
    if(lua_pcall(state_,0,1,0)!=0||!lua_isfunction(state_,1)){clear();return false;}
    lua_sethook(state_,nullptr,0,0);
    return true;
}
bool NativeScript::set_key_event(uint16_t usage,bool down,uint8_t modifiers){
    if(!state_||usage<4||usage>231||key_count_>=key_events_.size())return false;
    key_events_[(key_head_+key_count_)%key_events_.size()]={usage,down,modifiers};++key_count_;return true;
}
bool NativeScript::frame(double x,double y,double z,double fps,double health,ScriptView& out){
    if(!state_)return false;
    if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||!std::isfinite(fps)||!std::isfinite(health)||!lua_checkstack(state_,12)){clear();return false;}
    lua_pushvalue(state_,1);
    lua_pushnumber(state_,x);lua_pushnumber(state_,y);lua_pushnumber(state_,z);lua_pushnumber(state_,fps);lua_pushnumber(state_,health);
    KeyEvent key{};
    if(key_count_){key=key_events_[key_head_];key_head_=uint8_t((key_head_+1)%key_events_.size());--key_count_;}
    lua_pushnumber(state_,key.usage);lua_pushboolean(state_,key.down);lua_pushnumber(state_,key.modifiers);
    lua_sethook(state_,limit,LUA_MASKCOUNT,10000);
    if(lua_pcall(state_,8,2,0)!=0){clear();return false;}
    lua_sethook(state_,nullptr,0,0);
    ScriptView next;
    if(!lua_isnil(state_,2)){
        if(lua_type(state_,2)!=LUA_TSTRING){clear();return false;}
        size_t n=0;const char* s=lua_tolstring(state_,2,&n);
        if(n>48||!std::all_of(s,s+n,[](unsigned char c){return c>=32&&c<=126;})){clear();return false;}
        next.hud.assign(s,n);
    }
    if(!lua_isnil(state_,3)){
        if(lua_type(state_,3)!=LUA_TNUMBER){clear();return false;}
        double v=lua_tonumber(state_,3);if(!std::isfinite(v)||v<45||v>85){clear();return false;}
        next.fov=float(v);
    }
    lua_settop(state_,1);out=std::move(next);return true;
}
}
