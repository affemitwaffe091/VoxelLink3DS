#include "native_menu_gameplay.hpp"
namespace mc {
bool NativeMenuGameplay::current(NativeMenuObservedState& o)const{
    if(!connection_||!modules_||!source_.observe||!modules_->active_module(owner_,connection_,world_,required_))return false;
    std::string type;NativeMenuObservedState fresh{};
    if(!source_.observe(source_.context,type,fresh)||type!=schema_.menu_type||!fresh.joined||!fresh.ready||fresh.connection!=connection_||fresh.world!=world_||fresh.window!=window_||fresh.state<0||fresh.state>32767||!fresh.revision||fresh.slot_count!=schema_.slot_count)return false;
    o=fresh;return true;
}
bool NativeMenuGameplay::open(const NativeMenuSchema& schema,std::string_view owner,const NativeModuleRegistry& modules,NativeMenuSource source,uint32_t required,uint64_t c,uint64_t world){
    close();
    if(!schema.valid()||!native_fabric_module_id(owner)||(schema.module!=owner&&schema.module.rfind(std::string(owner)+":",0)!=0)||!source.observe||!source.dispatch||!c||
       (required&(native_behavior|native_ui))!=(native_behavior|native_ui)||(required&~native_all_capabilities)||!modules.active_module(owner,c,world,required))return false;
    std::string type;NativeMenuObservedState actual{};
    if(!source.observe(source.context,type,actual)||type!=schema.menu_type||!actual.joined||!actual.ready||actual.connection!=c||actual.world!=world||actual.window<=0||actual.state<0||actual.state>32767||!actual.revision||actual.slot_count!=schema.slot_count)return false;
    schema_=schema;owner_=owner;source_=source;modules_=&modules;connection_=c;world_=world;window_=actual.window;required_=required;revision_=actual.revision;return true;
}
bool NativeMenuGameplay::observe(NativeMenuObservedState& out)const{return current(out);}
bool NativeMenuGameplay::dispatch(const NativeMenuIntent& intent,bool explicit_edge){
    if(!explicit_edge||pending_||timed_out_)return false;
    NativeMenuObservedState actual{};
    if(!current(actual)||actual.revision<revision_||intent.connection!=actual.connection||intent.world!=actual.world||intent.revision!=actual.revision||intent.window!=actual.window||intent.state!=actual.state||intent.module!=schema_.module||intent.menu_type!=schema_.menu_type)return false;
    bool valid=false;
    if(intent.button.empty()){
        if(!intent.action||(intent.action&(intent.action-1))||(intent.action&~native_menu_actions)||intent.slot>=actual.slot_count)return false;
        for(auto& row:schema_.slots)if(row.wire_slot==intent.slot&&row.kind!=NativeMenuSlotKind::read_only&&(row.allowed&intent.action)&&actual.known[row.wire_slot]&&(actual.action_policy[row.wire_slot]&intent.action)){valid=true;break;}
    }else{
        if(intent.action||intent.slot)return false;
        for(size_t i=0;i<schema_.buttons.size();++i)if(schema_.buttons[i].action==intent.button&&actual.button_allowed[i]){valid=true;break;}
    }
    if(!valid)return false;
    bool receipt=true;if(!source_.dispatch(source_.context,intent,actual,receipt))return false;
    // Every ordinary slot mutation requires authoritative reconciliation.
    // Button handler may explicitly declare a nonmutating action.
    pending_=intent.button.empty()||receipt;pending_ticks_=0;revision_=actual.revision;return true;
}
void NativeMenuGameplay::tick(unsigned ticks){
    if(!connection_)return;
    NativeMenuObservedState actual{};
    if(!current(actual)){close();return;}
    if(actual.revision<revision_){close();return;}
    if(actual.revision!=revision_){revision_=actual.revision;pending_=timed_out_=false;pending_ticks_=0;return;}
    if(pending_&&!timed_out_){pending_ticks_+=std::min(ticks,100u);if(pending_ticks_>=100){timed_out_=true;pending_=false;}}
}
}
