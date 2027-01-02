#pragma once
#include <cstddef>
#include <array>
#include <cstdint>
#include <istream>
#include <string>
struct lua_State;
namespace mc {
struct ScriptView {std::string hud;float fov=0;};
class NativeScript {
    lua_State* state_=nullptr;
    size_t bytes_=0;
    struct KeyEvent {uint16_t usage;bool down;uint8_t modifiers;};
    std::array<KeyEvent,16> key_events_{};
    uint8_t key_head_=0,key_count_=0;
    static void* allocate(void*,void*,size_t,size_t);
public:
    NativeScript()=default;
    ~NativeScript(){clear();}
    NativeScript(const NativeScript&)=delete;
    NativeScript& operator=(const NativeScript&)=delete;
    static constexpr size_t source_cap=8192, memory_cap=256*1024;
    void clear();
    bool active()const{return state_!=nullptr;}
    bool load(std::istream&);
    // Local presentation only: position, FPS, current health. No socket,
    // network, credentials, file, process or server mutation APIs.
    // The UI can explicitly route non-sensitive mod keyboard events. HID
    // keyboard usages 4..231 only. Never feed login/chat/password text.
    // Returns false if not active, invalid or bounded queue is full.
    bool set_key_event(uint16_t usage,bool down,uint8_t modifiers=0);
    void clear_keys(){key_head_=key_count_=0;}
    // Existing Lua return contract unchanged. Optional arguments 6..8:
    // usage (0 when no event), down (bool), modifier mask (0..255).
    bool frame(double x,double y,double z,double fps,double health,ScriptView&);
};
}
