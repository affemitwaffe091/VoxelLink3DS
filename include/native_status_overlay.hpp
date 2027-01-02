#pragma once
#include "native_module_registry.hpp"
#include "native_module_ui.hpp"
namespace mc {
// A compiled module describes read-only status rows. Observation is supplied
// by its reviewed domain/packet callback; no arbitrary downloaded widget code.
enum class NativeOverlayState:uint8_t {unknown,pending,confirmed};
struct NativeOverlayRow {std::string id,label;};
struct NativeOverlaySpec {
    std::string module,title;std::vector<NativeOverlayRow> rows;bool requires_network=false;
    bool valid()const{
        if(!native_ui_identifier(module)||title.empty()||title.size()>96||rows.empty()||rows.size()>4)return false;
        for(size_t i=0;i<rows.size();++i){if(!native_ui_identifier(rows[i].id)||rows[i].label.empty()||rows[i].label.size()>64)return false;for(size_t j=0;j<i;++j)if(rows[i].id==rows[j].id)return false;}return true;
    }
};
struct NativeOverlayValue {std::string id,value;NativeOverlayState state=NativeOverlayState::unknown;uint64_t revision=0;};
struct NativeOverlaySnapshot {uint64_t connection=0,world=0;std::string target;std::vector<NativeOverlayValue> values;};
using NativeOverlayObserve=bool(*)(void*,uint64_t,uint64_t,NativeOverlaySnapshot&);
struct NativeOverlayProvider {NativeOverlaySpec spec;NativeOverlayObserve observe=nullptr;void* context=nullptr;};
struct NativeStatusOverlay {NativeOverlaySpec spec;NativeOverlaySnapshot snapshot;bool visible=false;void close(){*this={};}};
inline bool native_status_overlay_current(const NativeStatusOverlay& overlay,const NativeModuleRegistry& runtime,uint64_t conn,uint64_t world){
    const uint32_t mask=native_ui|native_behavior|(overlay.spec.requires_network?uint32_t(native_network):0u);
    return overlay.visible&&overlay.spec.valid()&&overlay.snapshot.connection==conn&&overlay.snapshot.world==world&&
        overlay.snapshot.values.size()==overlay.spec.rows.size()&&runtime.active_module(overlay.spec.module,conn,world,mask);
}
inline bool refresh_native_status_overlay(const NativeModuleRegistry& runtime,const NativeOverlayProvider& provider,uint64_t conn,uint64_t world,NativeStatusOverlay& out){
    const uint32_t mask=native_ui|native_behavior|(provider.spec.requires_network?uint32_t(native_network):0u);
    if(!provider.spec.valid()||!provider.observe||!runtime.active_module(provider.spec.module,conn,world,mask)){out.close();return false;}
    NativeOverlaySnapshot next;if(!provider.observe(provider.context,conn,world,next)||next.connection!=conn||next.world!=world||next.target.size()>96||next.values.size()!=provider.spec.rows.size()){out.close();return false;}
    // Recheck authority after callback; world changes or failed module state
    // must not leak a prior target's status into the next connection.
    if(!runtime.active_module(provider.spec.module,conn,world,mask)){out.close();return false;}
    for(size_t i=0;i<next.values.size();++i){auto& row=next.values[i];
        if(row.id!=provider.spec.rows[i].id||uint8_t(row.state)>uint8_t(NativeOverlayState::confirmed)||row.value.size()>128||
           (row.state==NativeOverlayState::confirmed&&(!row.revision||row.value.empty()))){out.close();return false;}
        if(row.state!=NativeOverlayState::confirmed){row.value.clear();row.revision=0;} // no optimistic value on pending/missing.
        else{row.value=ui_safe_line(row.value,128);if(row.value.empty()){out.close();return false;}}
    }
    next.target=ui_safe_line(next.target,96);out={provider.spec,std::move(next),true};return true;
}
}
