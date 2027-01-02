#pragma once
#include "server_profiles.hpp"
#include "gameplay_ui.hpp"
namespace mc {
// Pure local owner UI. No connect, network, authorization or credential API.
enum class ServerEditorAction:uint8_t {none,edit_endpoint,toggle_mapping,save,cancel};
class ServerProfileEditor {
    ServerProfile draft_{};
    bool editing_=false,have_endpoint_=false;
public:
    bool open_new(const ServerProfiles&);
    bool open_existing(const ServerProfile&);
    bool editing()const{return editing_;}
    void cancel(){editing_=have_endpoint_=false;draft_={};}
    bool begin_endpoint(TouchKeyboard&)const;
    bool accept_endpoint(const TouchKeyboard&);
    bool begin_name(TouchKeyboard&)const;
    bool accept_name(const TouchKeyboard&);
    void clear_name(){if(editing_)draft_.display_name.clear();}
    bool set_mapping_assumption(bool explicit_local_action);
    bool commit(ServerProfiles&,bool explicit_local_action);
    // Commit local profile transaction only after durable readback.
    bool save(ServerProfiles&,const std::string& path,bool explicit_local_action);
    ServerEditorAction touch(int x,int y)const;
    const ServerProfile& draft()const{return draft_;}
    bool ready()const{return editing_&&have_endpoint_;}
    std::string console()const;
};
}
