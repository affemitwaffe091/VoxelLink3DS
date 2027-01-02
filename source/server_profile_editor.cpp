#include "server_profile_editor.hpp"
namespace mc {
bool ServerProfileEditor::open_new(const ServerProfiles& profiles){
    if(editing_||profiles.entries().size()>=32)return false;
    for(unsigned i=1;i<=32;++i){const auto id="server-"+std::to_string(i);if(!profiles.find(id)){
        draft_={id,ServerEdition::java,ServerPurpose::normal,{},false};editing_=true;have_endpoint_=false;return true;
    }}return false;
}
bool ServerProfileEditor::open_existing(const ServerProfile& profile){
    if(editing_||profile.edition!=ServerEdition::java||profile.purpose!=ServerPurpose::normal)return false;
    ServerProfiles validated;if(!validated.upsert(profile))return false;
    draft_=profile;editing_=have_endpoint_=true;return true;
}
bool ServerProfileEditor::begin_endpoint(TouchKeyboard& kb)const{
    return editing_&&kb.open(KeyboardPurpose::endpoint,have_endpoint_?endpoint_text(draft_.endpoint):std::string{});
}
bool ServerProfileEditor::accept_endpoint(const TouchKeyboard& kb){
    if(!editing_||kb.purpose()!=KeyboardPurpose::endpoint||kb.state()!=KeyboardState::accepted)return false;
    Endpoint endpoint;if(!parse_endpoint(kb.text(),endpoint))return false;
    if(!have_endpoint_||endpoint.host!=draft_.endpoint.host||endpoint.port!=draft_.endpoint.port||endpoint.explicit_port!=draft_.endpoint.explicit_port)draft_.assume_vanilla_779=false;
    draft_.endpoint=std::move(endpoint);have_endpoint_=true;return true;
}
bool ServerProfileEditor::begin_name(TouchKeyboard& kb)const{
    return editing_&&kb.open(KeyboardPurpose::instance_name,draft_.display_name);
}
bool ServerProfileEditor::accept_name(const TouchKeyboard& kb){
    if(!editing_||kb.purpose()!=KeyboardPurpose::instance_name||kb.state()!=KeyboardState::accepted||!valid_server_display_name(kb.text()))return false;
    draft_.display_name=kb.text();return true;
}
bool ServerProfileEditor::set_mapping_assumption(bool local){
    if(!local||!ready())return false;
    draft_.assume_vanilla_779=!draft_.assume_vanilla_779;return true;
}
bool ServerProfileEditor::commit(ServerProfiles& profiles,bool local){
    if(!local||!ready()||!profiles.upsert(draft_))return false;
    cancel();return true;
}
bool ServerProfileEditor::save(ServerProfiles& profiles,const std::string& path,bool local){
    if(!local||!ready())return false;
    auto next=profiles;if(!next.upsert(draft_)||!next.save_local(path))return false;
    profiles=std::move(next);cancel();return true;
}
ServerEditorAction ServerProfileEditor::touch(int x,int y)const{
    if(!editing_||x<0||x>=320||y<0||y>=240)return ServerEditorAction::none;
    if(y>=32&&y<48)return ServerEditorAction::edit_endpoint;
    if(y>=48&&y<64)return ServerEditorAction::toggle_mapping;
    if(y>=112&&y<120)return ServerEditorAction::save;
    if(y>=120&&y<136)return ServerEditorAction::cancel;
    return ServerEditorAction::none;
}
std::string ServerProfileEditor::console()const{
    if(!editing_)return {};
    std::string out;
    auto row=[&](std::string s){out+=printable_preview(s,39);out+='\n';};
    row("Edit Java server (local profile)");row(draft_.id);row(have_endpoint_?endpoint_text(draft_.endpoint):"No server address");row("");
    row("A: enter or edit server address");row("");row("X: toggle vanilla data assumption");row(draft_.assume_vanilla_779?"Standard Vanilla 26.4.1 (assumed)":"Unknown mapping (safe default)");row("");
    row("Only enable if YOU know this server");row("uses unmodified 779 block/state IDs.");row("Version response alone is not proof.");row("This is not a login or access grant.");row("");
    row("Y: save local profile (no connect)");row("B: cancel changes");row("");
    row(ready()?"Ready to save. Select it to connect.":"Enter an address first.");
    return out;
}
}
