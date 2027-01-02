#pragma once
#include "item_style_catalog.hpp"
#include "item_icons.hpp"
#include "mods.hpp"
namespace mc {
using PotionVisualColor779=bool(*)(uint32_t canonical_id,uint32_t& rgb);
// Does not apply local clock/compass context to remote stacks. Use only a
// successfully parsed observed stack; predicted/unknown items keep static
// icon fallback. Whole-icon server pack overrides retain priority.
bool lookup_observed_item_style779(const ItemStyleCatalog&,const ModRegistry&,const ItemIcons&,
                                   const ItemStack&,ModTexturePixels&,ItemIconKind&,PotionVisualColor779=nullptr);
}
