#pragma once
#include "mod_texture.hpp"
#include "gameplay_ui.hpp"
#include <vector>
#include <map>
#include <string>
namespace mc {
enum class ItemIconKind:uint8_t { flat=1,block_swatch=2,model_icon=3 };
struct ItemIconReplacement {ModTexturePixels pixels{};ItemIconKind kind=ItemIconKind::flat;};
using ItemIconOverlay=std::map<uint32_t,ItemIconReplacement>;
enum class DynamicIconProperty:uint8_t {clock=1,spawn_compass=2,recovery_compass=3};
// Normalized observed phase [0,1); absence preserves an explicitly static
// representative frame. Only supply compass phase for a verified target.
struct ItemIconContext {bool clock_known=false,spawn_known=false,recovery_known=false;double clock=0,spawn=0,recovery=0;bool player_known=false;double player_x=0,player_z=0,player_yaw=0;std::string dimension;};
// Independent relative-bearing phase matching the observed original compass frame
// orientation. Caller verifies same-dimension target and ordinary (non-lodestone) stack.
bool compass_icon_phase(double player_x,double player_z,double yaw,double target_x,double target_z,double& normalized_phase);
// Approved local asset bundle only; no automatic file/network access. Caller
// verifies table SHA and matching protocol/registry/source digest.
class ItemIcons {
public:
    bool load(const uint8_t*,size_t,uint32_t protocol,const std::array<uint8_t,32>& source_digest);
    bool lookup(uint32_t item,ModTexturePixels&,ItemIconKind&);
    bool lookup_static(uint32_t item,ModTexturePixels&,ItemIconKind&);
    bool lookup_stack(const ItemStack&,ModTexturePixels&,ItemIconKind&);
    bool load_dynamic(const uint8_t*,size_t,uint32_t protocol,const std::array<uint8_t,32>& source_digest);
    void set_dynamic_context(const ItemIconContext& context){dynamic_context_=context;}
    // Enable only when the caller verified identity of the original spawn and
    // lodestone frame definitions (not an arbitrary layered resource pack).
    void set_lodestone_frame_compatibility(bool exact){lodestone_frames_compatible_=exact;}
    bool lookup_phase(uint32_t item,double normalized_phase,ModTexturePixels&,ItemIconKind&)const;
    size_t dynamic_count()const{return dynamic_.size();}
    bool dynamic_item(uint32_t item)const{return dynamic_.count(item)!=0;}
    bool contains(uint32_t item)const;
    bool has_overlay(uint32_t item)const{return overlay_.count(item)!=0||mod_overlay_.count(item)!=0;}
    bool has_mod_overlay(uint32_t item)const{return mod_overlay_.count(item)!=0;}
    void set_overlay(ItemIconOverlay overlay){overlay_=std::move(overlay);}
    // Exact admitted native-instance items only; independent of ordinary
    // local/server pack override lifetime. Owner retires this at disconnect.
    bool set_mod_overlay(ItemIconOverlay);
    void clear_mod_overlay(){mod_overlay_.clear();}
    size_t count()const{return rows_.size();}
    size_t storage_bytes()const{return bytes_.size()+rows_.size()*sizeof(Row)+sizeof(cache_)+dynamic_bytes_+(overlay_.size()+mod_overlay_.size())*(sizeof(ItemIconOverlay::value_type)+64);}
private:
    struct Row{uint32_t item,offset,length;ItemIconKind kind;};
    struct Cache{uint32_t offset=0,length=0;bool valid=false;ModTexturePixels image{};};
    struct DynamicFrame {uint16_t threshold=0;ModTexturePixels image{};};
    struct DynamicRow {DynamicIconProperty property;std::vector<DynamicFrame> frames;};
    std::map<uint32_t,DynamicRow> dynamic_;ItemIconContext dynamic_context_{};size_t dynamic_bytes_=0;bool lodestone_frames_compatible_=false;
    std::array<uint8_t,32> source_digest_{};uint32_t source_protocol_=0;
    ItemIconOverlay overlay_,mod_overlay_;
    bool lookup_overlay(uint32_t,ModTexturePixels&,ItemIconKind&)const;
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
