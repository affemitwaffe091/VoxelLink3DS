#include "gameplay.hpp"
namespace mc {
namespace {
// Exact normalized 26.4.1 vanilla registry identities, never raw server IDs.
uint8_t native_mount_kind(uint32_t type){switch(type){case 19:case 20:case 37:case 68:case 81:case 90:case 121:case 140:case 157:return 1;case 91:case 158:return 2;default:return 0;}}
bool native_jump_mount(uint32_t type){return type==37||type==68||type==90||type==121||type==157;}
}
void Gameplay::clear_mount_capabilities(){mount_jump_allowed_=mount_inventory_allowed_=mount_inventory_pending_=mount_jump_held_=mount_jump_charging_=false;mount_jump_ticks_=0;mount_inventory_ticks_=0;mount_jump_charge_=0;mount_capability_kind_=0;}
void Gameplay::clear_mount_menu(){mount_menu_=false;mount_columns_=mount_menu_kind_=0;mount_menu_entity_=-1;}
bool Gameplay::set_mount_capabilities(int32_t vehicle,bool jump_allowed,bool inventory_allowed,uint8_t kind){
    if(vehicle!=vehicle_id_)return false;
    if(vehicle<0||!kind){clear_mount_capabilities();return !jump_allowed&&!inventory_allowed&&!kind;}
    auto found=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState& e){return e.id==vehicle;});
    if(found==entities_.end()||kind!=native_mount_kind(found->type)||!kind||(jump_allowed&&!native_jump_mount(found->type))){clear_mount_capabilities();return false;}
    mount_capability_kind_=kind;mount_inventory_allowed_=inventory_allowed;
    if(!jump_allowed){mount_jump_held_=mount_jump_charging_=false;mount_jump_ticks_=0;mount_jump_charge_=0;}
    mount_jump_allowed_=jump_allowed;return true;
}
void Gameplay::tick_mount_input(bool jump){
    if(!mount_jump_available()||container_id_>0){mount_jump_held_=mount_jump_charging_=false;mount_jump_ticks_=0;mount_jump_charge_=0;return;}
    if(mount_jump_ticks_<0){++mount_jump_ticks_;if(!mount_jump_ticks_)mount_jump_charge_=0;}
    // Matching LocalPlayer charge curve. No mount pose, velocity, or jump
    // outcome is fabricated; only explicit release sends the normal command.
    if(jump&&!mount_jump_held_&&mount_jump_ticks_>=0){mount_jump_charging_=true;mount_jump_ticks_=0;mount_jump_charge_=0;}
    else if(jump&&mount_jump_held_&&mount_jump_charging_){mount_jump_ticks_=std::min<int32_t>(1000,mount_jump_ticks_+1);mount_jump_charge_=mount_jump_ticks_<10?mount_jump_ticks_*.1f:.8f+(2.f/(mount_jump_ticks_-9))*.1f;}
    else if(!jump&&mount_jump_held_&&mount_jump_charging_){
        const int power=std::clamp(int(mount_jump_charge_*100.f),0,100);
        mount_jump_charging_=false;mount_jump_ticks_=-10;mount_jump_charge_=0;
        if(power){GameplayEvent e{};e.kind=EventKind::mount_jump;e.value=vehicle_id_;e.button=power;send(e);}
    }
    mount_jump_held_=jump;
}
bool Gameplay::request_mount_inventory(){
    if(!ready_||confirm_pending_||!mount_inventory_available()||mount_inventory_pending_||container_id_>0)return false;
    GameplayEvent e{};e.kind=EventKind::mount_inventory;e.value=vehicle_id_;if(!send(e))return false;
    mount_inventory_pending_=true;mount_inventory_ticks_=0;return true;
}
bool Gameplay::open_mount_container(int32_t id,int32_t state,uint8_t columns,int32_t entity,uint8_t kind){
    if(id<=0||entity<0||!kind||kind>2||columns>5||(kind==2&&columns))return false;
    auto found=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState& row){return row.id==entity;});
    if(found==entities_.end()||native_mount_kind(found->type)!=kind)return false;
    // Actual CB MountScreenOpen can originate from a normal standing tame
    // interaction as well as a rider. Only its exact known entity and layout
    // become visible, and content remains unknown until actual slot snapshot.
    if(!open_container(id,state,38+3*size_t(columns),0,UINT32_MAX-1))return false;
    mount_menu_=true;mount_columns_=columns;mount_menu_kind_=kind;mount_menu_entity_=entity;mount_inventory_pending_=false;return true;
}
}
