#pragma once
#include "native_menu_ui.hpp"
#include "native_module_registry.hpp"
namespace mc {
// The network/mod owner supplies a fresh actual observed menu snapshot.
// UI geometry is never accepted as authority over server state or actions.
struct NativeMenuSource {
    void* context=nullptr;
    bool (*observe)(void*,std::string& canonical_type,NativeMenuObservedState&)=nullptr;
    // Compiled module validates/encodes its own actual supported protocol.
    // Mutation actions must set expect_receipt; no optimistic inventory update.
    bool (*dispatch)(void*,const NativeMenuIntent&,const NativeMenuObservedState&,bool& expect_receipt)=nullptr;
};
class NativeMenuGameplay {
    NativeMenuSchema schema_{};
    std::string owner_;
    NativeMenuSource source_{};
    const NativeModuleRegistry* modules_=nullptr;
    uint64_t connection_=0,world_=0,revision_=0;
    int32_t window_=-1;
    uint32_t required_=0;
    unsigned pending_ticks_=0;
    bool pending_=false,timed_out_=false;
    bool current(NativeMenuObservedState&)const;
public:
    // Only on actual server menu open and exact active compiled module.
    bool open(const NativeMenuSchema&,std::string_view owner_module,const NativeModuleRegistry&,NativeMenuSource,uint32_t required_capabilities,uint64_t connection,uint64_t world);
    void close(){*this=NativeMenuGameplay{};}
    bool observe(NativeMenuObservedState&)const;
    bool dispatch(const NativeMenuIntent&,bool explicit_user_input);
    // Actual revision/window changes retire pending; no local success is
    // inferred. Timeout blocks repeated mutations until actual fresh state.
    void tick(unsigned ticks);
    bool pending()const{return pending_;}
    bool timed_out()const{return timed_out_;}
};
}
