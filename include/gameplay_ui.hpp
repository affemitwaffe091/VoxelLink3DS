#pragma once
#include "gameplay_controls.hpp"
#include <array>
namespace mc {
struct InputProfile {
    unsigned deadzone=15;
    float yaw_rate=135,pitch_rate=110;
    bool invert_y=false, swap_jump_sprint=false;
};
// Validated text format, no implicit filesystem access; transactional on failure.
bool parse_input_profile(const std::string&,InputProfile&);
std::string serialize_input_profile(const InputProfile&);
struct DeviceInput {
    int circle_x=0,circle_y=0,look_x=0,look_y=0;
    bool left=false,right=false,up=false,down=false,a=false,b=false,l=false;
};
Input normalize_device_input(const DeviceInput&,const InputProfile&,double seconds);
enum class UiCellKind : uint8_t { hotbar,inventory,craft_input,craft_output };
// Bounds are exactly touchscreen coordinates; right/bottom exclusive.
struct UiCell {
    int x=0,y=0,w=0,h=0,slot=0;
    UiCellKind kind=UiCellKind::inventory;
    ItemStack item{};
    bool known=false,actionable=false,selected=false,predicted=false;
};
struct InventoryView {
    std::array<UiCell,50> cells{};
    size_t count=0;
    ItemStack cursor{};
    bool cursor_known=false, crafting_preview=false, remote_menu=false,cursor_predicted=false;
    size_t page=0,pages=1;
};
InventoryView inventory_view(const Gameplay&,bool open,size_t page=0);
// 40-column, 8px-font bottom console layout; no GPU or console ownership.
std::string inventory_console(const Gameplay&,bool open,size_t page=0);
const UiCell* touch_cell(const InventoryView&,int x,int y);
// Applet-free touchscreen keyboard, caller owns modal state and submission.
enum class KeyboardPurpose { endpoint, chat };
enum class KeyboardState { closed, editing, accepted, cancelled };
class TouchKeyboard {
public:
    bool open(KeyboardPurpose,const std::string& initial={});
    bool touch(int x,int y); // touch-down only; no key repeat
    void backspace();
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
    bool shift_=false, symbols_=false;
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
