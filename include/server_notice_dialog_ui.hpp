#pragma once
#include "conduct_review_ui.hpp"
namespace mc {
enum class ServerNoticeDialogAction {none,previous,next,close,escape,disconnect};
// Read-only bounded notice; unlike code of conduct, no action may transmit a
// response, acceptance, command or input. Disconnect is a local explicit exit.
struct ServerNoticeDialogUi {
    uint64_t revision=0,connection=0;
    bool visible=false,supported=false,close_allowed=false,escape_allowed=false;
    std::string title,close_label,limitation;
    ConductReviewUi text;
    ServerNoticeDialogAction choice=ServerNoticeDialogAction::none;
    void close(){*this={};}
    bool sync(uint64_t rev,uint64_t gen,bool supports,bool close_button,bool escape,std::string_view heading,std::string_view body,std::string_view label,std::string_view reason,ConductReviewUi::CanRender render){
        if(!rev||!gen){close();return false;}
        if(visible&&revision==rev&&connection==gen)return false;
        close();visible=true;revision=rev;connection=gen;supported=supports;close_allowed=close_button;escape_allowed=escape;
        title=ui_safe_line(heading,256);close_label=ui_safe_line(label,80);limitation=ui_safe_multiline(reason,512);
        if(!supports&&limitation.empty())limitation="Unsupported server dialog; no action was sent";
        std::string full;
        if(!heading.empty())full=std::string(heading)+"\n\n";
        if(supports)full+=body;else full+=limitation;
        if(close_button&&!label.empty())full+="\n\nClose: "+std::string(label);
        if(full.empty())full="Empty server notice";
        text.sync(rev,gen,full,render);
        return true;
    }
    void input(ServerNoticeDialogAction action){
        if(!visible||choice!=ServerNoticeDialogAction::none)return;
        if(action==ServerNoticeDialogAction::previous)text.input(ConductReviewKey::previous);
        else if(action==ServerNoticeDialogAction::next)text.input(ConductReviewKey::next);
        else if(action==ServerNoticeDialogAction::close&&close_allowed)choice=action;
        else if(action==ServerNoticeDialogAction::escape&&escape_allowed)choice=action;
        else if(action==ServerNoticeDialogAction::disconnect)choice=action;
    }
    void touch(int x,int y){
        if(y<200||y>=240||x<0||x>=320)return;
        if(x<80)input(ServerNoticeDialogAction::previous);
        else if(x<160)input(ServerNoticeDialogAction::next);
        else if(x<240){if(close_allowed)input(ServerNoticeDialogAction::close);else if(escape_allowed)input(ServerNoticeDialogAction::escape);}
        else input(ServerNoticeDialogAction::disconnect);
    }
};
}
