#include "vanilla_mount_gear.hpp"
#include <algorithm>
namespace mc {
namespace {
struct Row{uint32_t item;uint8_t slot;const char* tag;uint32_t e1,e2;};
constexpr Row rows[]={
#define MC_MOUNT_GEAR(item,slot,tag,e1,e2) {item,slot,tag,e1,e2},
#include "vanilla_mount_gear_779.inc"
#undef MC_MOUNT_GEAR
};
bool equine(uint32_t t){return t==19||t==20||t==37||t==68||t==81||t==90||t==121||t==140||t==157;}
}
int vanilla_mount_gear_eligibility(uint32_t type,uint8_t kind,size_t slot,uint32_t item,int can_use,bool exact,MountGearTagQuery tags,void* context){
    if(!exact||can_use<0||can_use>1)return -1;
    if(slot>1||(kind==1?!equine(type):kind!=2||(type!=91&&type!=158))||!can_use)return 0;
    auto tag=[&](std::string_view s){if(!tags)return -1;int v=tags(context,s,type);return v==0||v==1?v:-1;};
    if(kind==1){
        // HorseInventoryMenu nested ArmorSlot isActive checks the actual
        // entity type tag and canUseSlot. Llama body/carpet is a distinct case.
        int active=slot==0?tag("minecraft:can_equip_saddle"):type==81||type==140?1:tag("minecraft:can_wear_horse_armor");
        if(active!=1)return active;
    }
    if(!item)return 1;
    if(item>1685)return -1;
    auto row=std::lower_bound(std::begin(rows),std::end(rows),item,[](const Row& a,uint32_t b){return a.item<b;});
    if(row==std::end(rows)||row->item!=item||row->slot!=slot)return 0;
    if(*row->tag)return tag(row->tag);
    return type==row->e1||(row->e2&&type==row->e2)?1:0;
}
}
