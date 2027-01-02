#pragma once
#include "native_module_registry.hpp"
#include "native_module_ui.hpp"
namespace mc {
// Single authority: common NativeModuleRegistry must have configured the exact
// verified module identity and actually entered this world. No activation from
// a JAR, downloaded metadata, guessed registry or UI checkbox alone.
inline bool native_ui_runtime_authority(void* runtime,const NativeUiEvent& event,bool requires_network){
    if(!runtime||event.context!=NativeUiContext::authenticated_world)return false;
    const uint32_t required=native_ui|native_behavior|(requires_network?uint32_t(native_network):0u);
    return static_cast<const NativeModuleRegistry*>(runtime)->active_module(event.module,event.connection,event.world,required);
}
inline bool register_native_runtime_ui(NativeUiRegistry& ui,NativeModuleRegistry& runtime,NativeUiModule module,NativeUiDispatch dispatch,void* context,NativeUiReset reset=nullptr){
    return ui.register_module(std::move(module),dispatch,context,reset,native_ui_runtime_authority,&runtime);
}
inline bool activate_native_runtime_ui(NativeUiRegistry& ui,NativeModuleRegistry& runtime,std::string_view module,uint64_t conn,uint64_t world){
    return ui.activate(module,conn,world,runtime.active_module(module,conn,world,native_ui|native_behavior));
}
}
