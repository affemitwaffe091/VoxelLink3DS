#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>
namespace mc {
// Actual live entity-type tag membership in the exact normalized registry.
using MountGearTagQuery=int(*)(void*,std::string_view tag,uint32_t entity_type);
// Exact HorseInventoryMenu/ArmorSlot and NautilusInventoryMenu prototype
// eligibility. slot_can_use is the actual class/metadata observation:
// -1 unknown, 0 forbidden, 1 allowed. An item0 query tests active slot only.
int vanilla_mount_gear_eligibility(uint32_t entity_type,uint8_t kind,size_t menu_slot,uint32_t item,int slot_can_use,bool exact_registry,MountGearTagQuery,void*);
}
