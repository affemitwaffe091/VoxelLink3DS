#pragma once
#include "gameplay.hpp"
#include <algorithm>
namespace mc {
struct SlotRect {
    int x=0,y=0,w=0,h=0;
    bool contains(int px,int py)const{return w>0&&px>=x&&px<x+w&&py>=y&&py<y+h;}
};
inline SlotRect player_slot_rect(int slot){
    if(slot>=9&&slot<=44){
        int i=slot-9,row=i/9;
        return {25+(i%9)*30,91+row*25+(row==3?4:0),30,25};
    }
    if(slot>=1&&slot<=4){int i=slot-1;return {170+(i%2)*25,24+(i/2)*25,25,25};}
    if(slot==0)return {247,36,26,26};
    if(slot>=5&&slot<=8){int i=slot-5;return {18+(i%2)*25,24+(i/2)*25,25,25};}
    if(slot==45)return {91,49,25,25};
    return {};
}
inline SlotRect chest_slot_rect(int slot,int total){
    if(total<41||total>90||slot<0||slot>=total)return {};
    int chest=total-36, rows=chest/9;
    if(chest==5){
        if(slot<5)return {85+slot*30,37,30,25};
        return player_slot_rect(slot-chest+9);
    }
    if(chest%9)return {};
    const int size=18, row=slot/9;
    const int y=19+row*size+(row>=rows?5:0)+(row>=rows+3?3:0);
    return {25+(slot%9)*30,y,30,size};
}
// Observed equine (kind 1) and Nautilus (kind 2) menu shape. Gear slots
// are displayed, but their actual action policy remains in Gameplay. Nautilus
// has no chest columns. Exact server order: gear0..1, storage, player36.
inline SlotRect mount_slot_rect(int slot,int total,unsigned columns,unsigned kind){
    if((kind!=1&&kind!=2)||columns>5||(kind==2&&columns)||total!=38+int(columns)*3||slot<0||slot>=total)return {};
    if(slot==0)return {26,27,26,24};
    if(slot==1)return {26,53,26,24};
    const int storage=int(columns)*3;
    if(slot>=2+storage)return player_slot_rect(slot-(2+storage)+9);
    if(!columns)return {};
    const int cell=slot-2;return {100+(cell%int(columns))*34,23+(cell/int(columns))*21,30,20};
}
inline int player_hit_slot(int x,int y){
    for(int i=0;i<46;++i)if(player_slot_rect(i).contains(x,y))return i;
    return -1;
}
enum class Workstation : uint8_t {none,crafting,furnace,anvil,smithing,brewing,stonecutter,merchant,enchanting,grindstone,cartography,beacon,loom,mount};
inline Workstation workstation(const Gameplay& g){
    if(g.mount_container())return Workstation::mount;
    if(g.table_container())return Workstation::crafting;
    if(g.furnace_container())return Workstation::furnace;
    if(g.anvil_container())return Workstation::anvil;
    if(g.smithing_container())return Workstation::smithing;
    if(g.brewing_container())return Workstation::brewing;
    if(g.stonecutter_container())return Workstation::stonecutter;
    if(g.merchant_container())return Workstation::merchant;
    if(g.enchanting_container())return Workstation::enchanting;
    if(g.grindstone_container())return Workstation::grindstone;
    if(g.cartography_container())return Workstation::cartography;
    if(g.beacon_container())return Workstation::beacon;
    if(g.loom_container())return Workstation::loom;
    return Workstation::none;
}
inline size_t inventory_page_count(const Gameplay& g){
    return g.ordinary_container()||workstation(g)!=Workstation::none?1:std::max(size_t(1),(g.slot_count()+35)/36);
}
inline SlotRect workstation_slot_rect(Workstation type,int slot,int total){
    if(slot>=total-36)return player_slot_rect(slot-(total-36)+9);
    switch(type){
    case Workstation::crafting:
        if(slot==0)return {224,41,26,26};
        return {90+((slot-1)%3)*22,18+((slot-1)/3)*22,22,22};
    case Workstation::furnace:
        if(slot==0)return {100,20,25,25};
        if(slot==1)return {100,57,25,25};
        return {215,38,26,26};
    case Workstation::anvil:
    case Workstation::grindstone:
    case Workstation::cartography:
        return {75+slot*80,38,26,26};
    case Workstation::beacon:return {140,39,28,28};
    case Workstation::loom:return {30+slot*77,41,26,26};
    case Workstation::smithing:
        return {38+slot*77,38,26,26};
    case Workstation::brewing:
        if(slot<3)return {100+slot*43,55,25,25};
        if(slot==3)return {143,20,25,25};
        return {50,20,25,25};
    case Workstation::stonecutter:
        return {100+slot*115,38,26,26};
    case Workstation::merchant:return {slot==2?245:45+slot*50,51,30,28};
    case Workstation::enchanting:return {100+slot*90,44,30,28};
    default:return {};
    }
}
inline SlotRect menu_slot_rect(const Gameplay& g,size_t slot,size_t page){
    if(slot>=g.slot_count())return {};
    if(g.mount_container())return mount_slot_rect(int(slot),int(g.slot_count()),g.mount_columns(),g.mount_kind());
    if(g.ordinary_container())return chest_slot_rect(int(slot),int(g.slot_count()));
    const auto type=workstation(g);
    if(type!=Workstation::none)return workstation_slot_rect(type,int(slot),int(g.slot_count()));
    if(slot/36!=page)return {};
    int cell=int(slot%36);return {7+(cell%9)*34,30+(cell/9)*34,34,34};
}
inline bool workstation_result_slot(Workstation type,size_t slot){
    switch(type){
    case Workstation::crafting:return slot==0;
    case Workstation::furnace:case Workstation::anvil:case Workstation::grindstone:case Workstation::cartography:case Workstation::merchant:return slot==2;
    case Workstation::smithing:case Workstation::loom:return slot==3;
    case Workstation::stonecutter:return slot==1;
    default:return false;
    }
}
inline int menu_hit_slot(const Gameplay& g,size_t page,int x,int y){
    if(g.container_id()<=0)return player_hit_slot(x,y);
    const bool full=g.ordinary_container()||workstation(g)!=Workstation::none;
    const size_t start=full?0:page*36;
    const size_t end=full?g.slot_count():std::min(g.slot_count(),start+36);
    for(size_t i=start;i<end;++i)if(menu_slot_rect(g,i,page).contains(x,y))return int(i);
    return -1;
}
}
