#pragma once
#include "native_ui_bindings.hpp"
#include "extension_keyboard.hpp"
namespace mc {
// An explicitly saved native binding owns that key for this keyboard gesture.
// A denied, stale or absent module cannot cause fallback to unrelated Lua.
// Non-native keys may reach the existing owner-enabled local script only as
// matching down/up pairs. No data from chat, account, address or text editors.
enum class ExtensionKeyDisposition:uint8_t {ignored,native_dispatched,native_claimed,local_script};
class NativeExtensionKeyRouting {
    enum class Capture:uint8_t {none,native,local};
    std::array<Capture,232> captures_{};
    NativeUiKeyRouter native_{};
public:
    ExtensionKeyDisposition route(const NativeUiRegistry& registry,const std::vector<NativeUiBinding>& bindings,
                                  ExtensionKeyboardEvent event,bool explicit_keyboard,bool local_enabled,uint64_t conn,uint64_t world){
        if(!explicit_keyboard||event.usage<4||event.usage>=captures_.size())return ExtensionKeyDisposition::ignored;
        auto& capture=captures_[event.usage];
        if(!event.down){const auto previous=capture;capture=Capture::none;
            if(previous==Capture::native)return native_.edge(registry,bindings,event.usage,false,true,NativeUiContext::authenticated_world,conn,world)?ExtensionKeyDisposition::native_dispatched:ExtensionKeyDisposition::native_claimed;
            return previous==Capture::local&&local_enabled?ExtensionKeyDisposition::local_script:ExtensionKeyDisposition::ignored;
        }
        if(capture!=Capture::none)return capture==Capture::native?ExtensionKeyDisposition::native_claimed:ExtensionKeyDisposition::ignored;
        const auto bound=std::find_if(bindings.begin(),bindings.end(),[&](const auto& b){return b.hid_usage==event.usage;});
        if(bound!=bindings.end()){
            capture=Capture::native;
            const auto context=conn?NativeUiContext::authenticated_world:NativeUiContext::local_only;
            return native_.edge(registry,bindings,event.usage,true,true,context,conn,world)?ExtensionKeyDisposition::native_dispatched:ExtensionKeyDisposition::native_claimed;
        }
        if(local_enabled){capture=Capture::local;return ExtensionKeyDisposition::local_script;}return ExtensionKeyDisposition::ignored;
    }
    void focus_lost(const NativeUiRegistry& registry){native_.focus_lost(registry);captures_={};}
    void disconnected(){native_.disconnected();captures_={};}
};
}
