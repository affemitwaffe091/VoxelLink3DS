#pragma once
#include "ui_text_caret.hpp"
#include "gameplay_controls.hpp"
#include "control_layout.hpp"
#include "inventory_layout.hpp"
#include <array>
namespace mc {
struct InputProfile {
    unsigned deadzone=15;
    float yaw_rate=135,pitch_rate=110;
    bool invert_y=false, swap_jump_sneak=false;
    ControlLayout layout{};
};
// Validated text format, no implicit filesystem access; transactional on failure.
bool parse_input_profile(const std::string&,InputProfile&);
std::string serialize_input_profile(const InputProfile&);
struct DeviceInput {
    int circle_x=0,circle_y=0,look_x=0,look_y=0;
    bool a=false,b=false;
};
Input normalize_device_input(const DeviceInput&,const InputProfile&,double seconds);
enum class UiCellKind : uint8_t { hotbar,inventory,craft_input,craft_output };
// Bounds are exactly touchscreen coordinates; right/bottom exclusive.
struct UiCell {
    int x=0,y=0,w=0,h=0,slot=0;
    UiCellKind kind=UiCellKind::inventory;
    ItemStack item{};
    bool known=false,actionable=false,selected=false,predicted=false;
    uint32_t durability_max=0;
};
struct InventoryView {
    // Fixed logical maximum, bounded heap allocation rather than a large UI stack frame.
    std::vector<UiCell> cells=std::vector<UiCell>(90);
    size_t count=0;
    ItemStack cursor{};
    bool cursor_known=false, crafting_preview=false, remote_menu=false,cursor_predicted=false,guide_available=false,creative_available=false;
    uint32_t cursor_durability_max=0;
    size_t page=0,pages=1;
    size_t chest_rows=0,storage_slots=0;
    Workstation station=Workstation::none;
    uint8_t mount_columns=0,mount_kind=0;int32_t mount_entity=-1;
    struct EnchantChoice {int32_t cost=0,clue=0,level=0;bool known=false;std::string clue_name;};
    std::array<EnchantChoice,3> enchant_choices{};
    MerchantOfferView trade{};
    size_t trade_index=0,trade_count=0;bool trade_known=false;
    int32_t trade_selected=-1;
    int32_t cook_progress=0,cook_total=0,fuel_progress=0,fuel_total=0;
    bool cook_known=false,fuel_known=false;
    bool server_recipes_available=false,server_recipe_pending=false,server_recipe_ghost=false,server_recipe_timeout=false;
    bool server_directed_pending=false,server_directed_timeout=false;
    bool cartography_clone_ready=false,beacon_known=false,beacon_pending=false;
    int32_t beacon_level=0,beacon_primary=-1,beacon_secondary=-1;
    size_t loom_pattern_count=0;
};
InventoryView inventory_view(const Gameplay&,bool open,size_t page=0);
// Native frame owner supplies reusable bounded storage instead of adding large return objects to the main stack.
void inventory_view_into(const Gameplay&,bool open,size_t page,InventoryView&);
// 40-column, 8px-font bottom console layout; no GPU or console ownership.
std::string inventory_console(const Gameplay&,bool open,size_t page=0);
const UiCell* touch_cell(const InventoryView&,int x,int y);
int inventory_focus_move(const InventoryView&,int index,int dx,int dy);
// Applet-free touchscreen keyboard, caller owns modal state and submission.
std::string chat_history_console(const std::vector<std::string>&,size_t& offset);
enum class KeyboardPurpose { endpoint, chat, rename, instance_name, search, sign_line, book_page, book_title };
enum class KeyboardState { closed, editing, accepted, cancelled };
class TouchKeyboard {
public:
    bool open(KeyboardPurpose,const std::string& initial={});
    bool touch(int x,int y); // touch-down only; no key repeat
    char key_label(int row,int column)const;
    std::string key_label_text(int row,int column)const;
    bool shifted()const{return shift_;}
    bool symbols()const{return page_==1;}
    bool accented()const{return page_==2;}
    bool supports_accents()const{return purpose_==KeyboardPurpose::chat||purpose_==KeyboardPurpose::search||purpose_==KeyboardPurpose::rename||purpose_==KeyboardPurpose::sign_line||purpose_==KeyboardPurpose::book_page||purpose_==KeyboardPurpose::book_title;}
    bool replace_text(const std::string&);
    void backspace();
    bool move_caret(int delta);
    size_t caret() const{return caret_.byte;}
    bool newline();
    void accept();
    void cancel();
    void close();
    KeyboardState state()const{return state_;}
    KeyboardPurpose purpose()const{return purpose_;}
    const std::string& text()const{return text_;}
    uint64_t revision()const{return revision_;}
    std::string console()const;
private:
    KeyboardPurpose purpose_=KeyboardPurpose::endpoint;
    KeyboardState state_=KeyboardState::closed;
    std::string text_;
    UiTextCaret caret_{};
    bool shift_=false;uint8_t page_=0;
    uint64_t revision_=0;
};
// A single short-lived UI edge retained across a GPU-busy frame.
// Caller must whitelist only local modal/menu actions, not gameplay/network actions;
// pass the originally captured held mask and touch coordinates, never re-read them later.
// Clear on modal or session transitions. Later edges do not combine chords.
struct UiEdge {
    uint32_t down=0,held=0;
    int x=0,y=0;
    bool touched=false;
};
class UiEdgeLatch {
public:
    bool capture(uint64_t ms,uint32_t allowed_ui_mask,UiEdge);
    bool take(uint64_t ms,UiEdge&);
    void clear(){pending_=false;}
    unsigned expired()const{return expired_;}
    unsigned coalesced()const{return coalesced_;}
    static constexpr uint64_t expiry_ms=100;
private:
    UiEdge edge_{};uint64_t time_=0;
    bool pending_=false;
    unsigned expired_=0,coalesced_=0;
};
// Deprecated applet path intentionally disabled (native applet faulted).
enum class ChatKeyboardResult { unavailable,cancelled,rejected,submitted };
ChatKeyboardResult open_chat_keyboard(Gameplay&);
struct HudVitals {bool known=false;float health=0;uint32_t food=0;float saturation=0;};
std::string gameplay_hud(const Gameplay&,const HudVitals&);
}
