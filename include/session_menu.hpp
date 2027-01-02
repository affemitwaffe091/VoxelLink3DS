#pragma once
#include "server_profiles.hpp"
#include "gameplay_ui.hpp"
#include "local_settings.hpp"
namespace mc {
enum class MenuSessionPhase:uint8_t {idle,status,auth,loading,play,death,error};
enum class MenuAccountStatus:uint8_t {not_signed_in,authorizing,ready,unavailable};
enum class SessionMenuAction:uint8_t {none,connect,cancel,disconnect,respawn,resume};
struct SessionMenuRequest {SessionMenuAction action=SessionMenuAction::none;ServerProfile profile{};uint64_t generation=0;};
class SessionMenu {
    std::vector<ServerProfile> profiles_;
    InputProfile input_{};unsigned volume_=40;NativeMods mods_{};std::string pack_;std::vector<std::string> packs_;OnlinePreferences online_{};NativeFabricProfile fabric_{};std::vector<NativeUiBinding> native_ui_bindings_;
    size_t selected_=0;
    uint64_t generation_=0;
    MenuSessionPhase phase_=MenuSessionPhase::idle;
    std::string message_;
    size_t columns_=0,expected_=0;
    bool settings_=false;MenuAccountStatus account_=MenuAccountStatus::not_signed_in;
public:
    // Display status only; selecting a server cannot authorize an account.
    void set_account_status(MenuAccountStatus status){account_=status;}
    bool set_profiles(const ServerProfiles&);
    bool set_input(const InputProfile&);
    const InputProfile& input()const{return input_;}
    unsigned volume()const{return volume_;}
    const NativeMods& mods()const{return mods_;}
    const OnlinePreferences& online()const{return online_;}
    const NativeFabricProfile& fabric()const{return fabric_;}
    const std::vector<NativeUiBinding>& native_ui_bindings()const{return native_ui_bindings_;}
    bool set_settings(const LocalSettings& s){if(s.volume>100||!s.mods.valid()||!valid_resource_settings(s)||!s.online.valid()||!s.fabric.valid()||!valid_native_ui_bindings(s.native_ui_bindings)||!set_input(s.input))return false;volume_=s.volume;mods_=s.mods;online_=s.online;fabric_=s.fabric;native_ui_bindings_=s.native_ui_bindings;packs_=effective_resource_packs(s);pack_=packs_.empty()?std::string{}:packs_.back();return true;}
    LocalSettings settings()const{return {input_,volume_,mods_,pack_,packs_,online_,fabric_,native_ui_bindings_};}
    void reset_settings(){input_=InputProfile{};volume_=40;}
    bool begin(uint64_t generation);
    bool update(uint64_t generation,MenuSessionPhase,std::string message={},size_t columns=0,size_t expected=0);
    bool navigate(int delta); // D-pad edge, no repeat side effects
    SessionMenuRequest activate(); // explicit A in owner-routed menu
    SessionMenuRequest back();
    bool settings_open()const{return settings_;}
    void open_settings(){if(phase_==MenuSessionPhase::idle||phase_==MenuSessionPhase::error||phase_==MenuSessionPhase::play)settings_=true;}
    SessionMenuRequest touch(int x,int y); // touch-down only, owner consumes action explicitly
    std::string console()const;
    MenuSessionPhase phase()const{return phase_;}
    MenuAccountStatus account_status()const{return account_;}
    const std::string& message()const{return message_;}
    size_t columns()const{return columns_;}
    size_t expected()const{return expected_;}
    const std::vector<ServerProfile>& profiles()const{return profiles_;}
    size_t selection()const{return selected_;}
    const ServerProfile* selected_profile()const{return selected_<profiles_.size()?&profiles_[selected_]:nullptr;}
};
}
