#pragma once
#include <cstdint>
#include <string>
namespace mc {
// Built-in, compiled native client extensions. No code loaded from archives.
// These change only the local presentation; no network messages or automation.
enum class NativeMod:unsigned { coordinates, framerate, wide_view, classic_audio, local_script, server_notices, count };
constexpr unsigned native_mod_count=unsigned(NativeMod::count);
constexpr uint32_t native_mod_mask=(1u<<native_mod_count)-1u;
struct NativeMods {
    uint32_t enabled=0;
    bool valid()const{return (enabled&~native_mod_mask)==0;}
    bool has(NativeMod m)const{return unsigned(m)<native_mod_count&&(enabled&(1u<<unsigned(m)));}
    bool toggle(unsigned i){if(i>=native_mod_count)return false;enabled^=1u<<i;return true;}
    float fov()const{return has(NativeMod::wide_view)?85.f:65.f;}
    bool official_audio()const{return !has(NativeMod::classic_audio);}
};
inline const char* native_mod_name(unsigned i){
    constexpr const char* names[]={"Coordinates HUD","FPS HUD","Wide field of view","Classic cue sounds","Native Lua extension","Native server notices"};
    return i<native_mod_count?names[i]:"Unknown";
}
inline const char* native_mod_desc(unsigned i){
    constexpr const char* desc[]={"Show your current XYZ on lower screen","Show measured submitted frame rate","85 degree vertical FOV instead of 65","Use neutral cues instead of game samples","Run local native.lua (HUD and FOV)","Optional VoxelLink server HUD protocol"};
    return i<native_mod_count?desc[i]:"";
}
}
