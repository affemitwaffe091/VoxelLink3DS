#pragma once
#include "actor_skins.hpp"
#include "mods.hpp"
namespace mc {
enum class ActorTrimBind:uint8_t {none,registry_unknown,item_unknown,unavailable,bound};
// Matching live trim registries, canonical verified item ABI fallback. The
// remote equipment stack need not be inventory-hashable to present observed
// trim. Unknown dynamic trim IDs never fall back to guessed names.
ActorTrimBind bind_observed_actor_trim779(const ModRegistry&,const ArmorTrimCatalog&,ActorSkinCatalog&,
                                        const ItemStack&,unsigned slot,ActorTrimLayers&);
}
