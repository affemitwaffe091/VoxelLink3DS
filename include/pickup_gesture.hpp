#pragma once
#include "gameplay_ui.hpp"

namespace mc {
// A second deliberate tap on the same now-empty slot can collect matching
// stacks. Only the server-authoritative backend decides transaction legality.
// Keep the first receipt bound to this exact inventory and world.
struct PickupGesture {
    static constexpr uint64_t max_delay=650;
    uint64_t time=0,connection=0,world=0;
    int32_t window=-1,slot=-1;
    uint32_t item=0;int32_t count=0;
    void clear(){*this={};}
    static bool ordinary(const InventoryView& v,int32_t window_id,int slot_id){
        return window_id==0?(slot_id>=9&&slot_id<=44):
            window_id>0&&v.remote_menu&&v.station==Workstation::none&&ordinary_storage_size(v.storage_slots)&&
            slot_id>=0&&size_t(slot_id)<v.storage_slots+36;
    }
    void arm(const InventoryView& v,const UiCell& cell,int32_t window_id,uint64_t conn,uint64_t world_id,uint64_t now,bool accepted,bool split){
        clear();
        if(!accepted||split||!conn||!ordinary(v,window_id,cell.slot)||!cell.actionable||
            !cell.known||cell.predicted||cell.item.count<=0||!cell.item.hashable()||
            !v.cursor_known||v.cursor_predicted||v.cursor.count!=0)return;
        time=now;connection=conn;world=world_id;window=window_id;slot=cell.slot;item=cell.item.item;count=cell.item.count;
    }
    bool take(const InventoryView& v,const UiCell& cell,int32_t window_id,uint64_t conn,uint64_t world_id,uint64_t now,bool split){
        const bool ok=!split&&slot>=0&&window==window_id&&connection==conn&&world==world_id&&
            now>=time&&now-time<=max_delay&&slot==cell.slot&&ordinary(v,window_id,cell.slot)&&
            cell.actionable&&cell.known&&!cell.predicted&&cell.item.count==0&&v.cursor_known&&!v.cursor_predicted&&
            v.cursor.count==count&&v.cursor.item==item&&v.cursor.hashable();
        clear();return ok;
    }
};
}
