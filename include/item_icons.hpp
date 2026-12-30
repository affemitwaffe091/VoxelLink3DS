#pragma once
#include "mod_texture.hpp"
#include "gameplay_ui.hpp"
#include <vector>
namespace mc {
enum class ItemIconKind:uint8_t { flat=1,block_swatch=2 };
// Approved local asset bundle only; no automatic file/network access. Caller
// verifies table SHA and matching protocol/registry/source digest.
class ItemIcons {
public:
    bool load(const uint8_t*,size_t,uint32_t protocol,const std::array<uint8_t,32>& source_digest);
    bool lookup(uint32_t item,ModTexturePixels&,ItemIconKind&);
    size_t count()const{return rows_.size();}
    size_t storage_bytes()const{return bytes_.size()+rows_.size()*sizeof(Row)+sizeof(cache_);}
private:
    struct Row{uint32_t item,offset,length;ItemIconKind kind;};
    struct Cache{uint32_t offset=0,length=0;bool valid=false;ModTexturePixels image{};};
    std::vector<Row> rows_;std::vector<uint8_t> bytes_;
    std::array<Cache,32> cache_{};size_t next_=0;
};
struct ItemIconPlacement {int x=0,y=0,size=0;};
bool item_icon_placement(const UiCell&,ItemIconPlacement&);
// Draw into caller-owned top-down RGBA canvas only; nearest sampling, source
// alpha over destination, no GPU context access. Bounds checked before write.
// Inventory console rows reserve the right portion of their count/marker rows.
// Crafting cells and unknown/oversized count cells remain text-only.
bool console_icon_placement(const UiCell&,ItemIconPlacement&);
// Bounded 320x240 display interpreted through libctru console's documented
// RGB565 column-major framebuffer. Software only; no GPU or raw VRAM access.
bool composite_console_icon(const ModTexturePixels&,ItemIconPlacement,uint16_t* rgb565,size_t pixels);
// Native caller must pass the active bottom PrintConsole's frameBuffer after
// its normal text redraw. Host/unsupported format or mismatch returns 0.
size_t draw_bottom_inventory_icons(ItemIcons&,const InventoryView&,const void* console_framebuffer);
bool composite_item_icon(const ModTexturePixels&,ItemIconPlacement,uint8_t* rgba,
                         size_t bytes,size_t width,size_t height,size_t stride);
}
