#include "session_menu.hpp"
#include <algorithm>
namespace mc {
bool SessionMenu::set_profiles(const ServerProfiles& p){
    if(phase_!=MenuSessionPhase::idle&&phase_!=MenuSessionPhase::error)return false;
    profiles_=p.entries();selected_=0;return true;
}
bool SessionMenu::set_input(const InputProfile& p){
    InputProfile validated;
    if(!parse_input_profile(serialize_input_profile(p),validated))return false;
    input_=validated;return true;
}
bool SessionMenu::begin(uint64_t g){
    if(!g||g<=generation_||(phase_!=MenuSessionPhase::idle&&phase_!=MenuSessionPhase::error))return false;
    generation_=g;phase_=MenuSessionPhase::status;message_.clear();columns_=expected_=0;settings_=false;return true;
}
bool SessionMenu::update(uint64_t g,MenuSessionPhase p,std::string message,size_t columns,size_t expected){
    if(g!=generation_||!g||columns>expected||expected>289)return false;
    if(phase_==MenuSessionPhase::idle)return false;
    phase_=p;message_=printable_preview(message,36);columns_=columns;expected_=expected;return true;
}
bool SessionMenu::navigate(int delta){
    if(settings_||profiles_.empty()||(phase_!=MenuSessionPhase::idle&&phase_!=MenuSessionPhase::error)||!delta)return false;
    size_t before=selected_;selected_=size_t(std::clamp(int(selected_)+(delta<0?-1:1),0,int(profiles_.size()-1)));return selected_!=before;
}
SessionMenuRequest SessionMenu::activate(){
    if(settings_)return {};
    if((phase_==MenuSessionPhase::idle||phase_==MenuSessionPhase::error)&&!profiles_.empty())return {SessionMenuAction::connect,profiles_[selected_],generation_};
    if(phase_==MenuSessionPhase::death)return {SessionMenuAction::respawn,{},generation_};
    return {};
}
SessionMenuRequest SessionMenu::back(){
    if(settings_){settings_=false;return {};}
    if(phase_==MenuSessionPhase::status||phase_==MenuSessionPhase::auth||phase_==MenuSessionPhase::loading)return {SessionMenuAction::cancel,{},generation_};
    // B is panel dismissal in an established session. Disconnect requires
    // the explicit on-screen Disconnect action; death retains respawn choice.
    return {};
}
SessionMenuRequest SessionMenu::touch(int x,int y){
    if(x<0||x>=320||y<0||y>=240)return {};
    if(settings_){
        if(y>=208){settings_=false;return {};}
        auto next=input_;
        if(y>=40&&y<64)next.deadzone=unsigned(std::clamp(int(input_.deadzone)+(x<160?-1:1),0,100));
        else if(y>=64&&y<88)next.yaw_rate=std::clamp(input_.yaw_rate+(x<160?-5.f:5.f),20.f,360.f);
        else if(y>=88&&y<112)next.pitch_rate=std::clamp(input_.pitch_rate+(x<160?-5.f:5.f),20.f,360.f);
        else if(y>=112&&y<136)next.invert_y=!input_.invert_y;
        else if(y>=136&&y<160)next.swap_jump_sneak=!input_.swap_jump_sneak;
        else if(y>=160&&y<184)volume_=unsigned(std::clamp(int(volume_)+(x<160?-5:5),0,100));
        else if(y>=184&&y<208){reset_settings();return {};}
        set_input(next);return {};
    }
    if(phase_==MenuSessionPhase::idle||phase_==MenuSessionPhase::error){
        if(y>=32&&y<160&&!profiles_.empty()){
            size_t row=size_t(y-32)/16,base=(selected_/8)*8;
            if(base+row<profiles_.size())selected_=base+row;
        }else if(y>=160&&y<176&&!profiles_.empty()){
            if(x<160)selected_=selected_>=8?selected_-8:0;
            else selected_=std::min(selected_+8,profiles_.size()-1);
        }else if(y>=184&&y<208&&!profiles_.empty()){
            return {SessionMenuAction::connect,profiles_[selected_],generation_};
        }else if(y>=208)settings_=true;
        return {};
    }
    if(phase_==MenuSessionPhase::play&&y>=40&&y<72)return {SessionMenuAction::resume,{},generation_};
    if(phase_==MenuSessionPhase::play&&y>=184&&y<208){settings_=true;return {};}
    if(y>=208){
        if(phase_==MenuSessionPhase::death&&x<160)return {SessionMenuAction::respawn,{},generation_};
        if(phase_==MenuSessionPhase::play||phase_==MenuSessionPhase::death)return {SessionMenuAction::disconnect,{},generation_};
        return {SessionMenuAction::cancel,{},generation_};
    }
    return {};
}
std::string SessionMenu::console()const{
    std::string out;
    auto row=[&](std::string text){out+=printable_preview(text,39);out+='\n';};
    if(settings_){
        row("Settings / controls");for(unsigned i=1;i<5;++i)row("");
        row("Deadzone: "+std::to_string(input_.deadzone)+"  - / +");row("");row("");
        row("Yaw: "+std::to_string(int(input_.yaw_rate))+"  - / +");row("");row("");
        row("Pitch: "+std::to_string(int(input_.pitch_rate))+"  - / +");row("");row("");
        row(input_.invert_y?"Invert Y: ON":"Invert Y: OFF");row("");row("");
        row(input_.swap_jump_sneak?"Swap jump/sneak: ON":"Swap jump/sneak: OFF");row("");row("");
        row("Volume: "+std::to_string(volume_)+"%   - / +");row("");row("");
        row("[ Reset settings ]");row("");row("");
        row("[ Back ]");return out;
    }
    if(phase_==MenuSessionPhase::idle||phase_==MenuSessionPhase::error){
        row("VoxelLink3DS | Servers");row(message_);
        const char* account=account_==MenuAccountStatus::ready?"Signed in":
            account_==MenuAccountStatus::authorizing?"Authorizing":
            account_==MenuAccountStatus::unavailable?"Unavailable":"Not signed in";
        row(std::string("Account: ")+account+" / ZL");
        if(selected_<profiles_.size()){const auto& p=profiles_[selected_];
            row(p.edition==ServerEdition::bedrock?"Bedrock not supported":p.purpose==ServerPurpose::fixture?
                "Controlled local fixture":p.endpoint.host+":"+std::to_string(p.endpoint.port));
        }else row("No saved servers; X manual");
        const size_t base=(selected_/8)*8;
        for(size_t i=0;i<8;++i){auto n=base+i;if(n<profiles_.size())row(std::string(n==selected_?"> ":"  ")+profiles_[n].id+(profiles_[n].edition==ServerEdition::bedrock?" [Bedrock]":profiles_[n].assume_vanilla_779?" [Java/779 assumed]":" [Java]"));else row("");row("");}
        row("< Previous page     Next page >");row("");row("");row("[ Connect selected server ]");row("");row("");row("[ Settings ]");return out;
    }
    switch(phase_){case MenuSessionPhase::status:row("Checking server...");break;case MenuSessionPhase::auth:row("Account authorization pending");break;case MenuSessionPhase::loading:row("Loading world...");break;case MenuSessionPhase::death:row("You died");break;case MenuSessionPhase::play:row("Connected");break;default:break;}
    row(message_);if(expected_)row("Columns "+std::to_string(columns_)+"/"+std::to_string(expected_));else row("");
    for(unsigned i=3;i<26;++i)row(phase_==MenuSessionPhase::play?(i==6?"[ Resume game ]":i==23?"[ Settings ]":""):"");
    row(phase_==MenuSessionPhase::death?"[ Respawn ]       [ Disconnect ]":phase_==MenuSessionPhase::play?"[ Disconnect ]":"[ Cancel ]");
    return out;
}
}
