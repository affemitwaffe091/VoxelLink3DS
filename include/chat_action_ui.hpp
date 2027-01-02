#pragma once
#include "gameplay_wire.hpp"
#include <algorithm>
namespace mc {
enum class ChatActionPage { messages, actions, confirm, value };
enum class ChatActionDecision { none, suggest, run };
struct ChatActionUi {
    static constexpr size_t page_size=6;
    bool visible=false;
    ChatActionPage page=ChatActionPage::messages;
    uint64_t generation=0,revision=0;
    size_t message_index=0,action_index=0;
    using Records=std::vector<ChatActionRecord779>;
    bool open(const Records& records,uint64_t connection){
        if(records.empty()||!connection)return false;
        *this={};visible=true;generation=connection;return true;
    }
    const ChatActionRecord779* message(const Records& records,size_t index)const{
        return index<records.size()?&records[records.size()-1-index]:nullptr;
    }
    const ChatActionRecord779* current(const Records& records)const{
        auto it=std::find_if(records.begin(),records.end(),[&](const auto& r){return r.revision==revision;});
        return it==records.end()?nullptr:&*it;
    }
    const ChatAction779* action(const Records& records)const{
        auto* record=current(records);return record&&action_index<record->actions.size()?&record->actions[action_index]:nullptr;
    }
    bool sync(const Records& records,uint64_t connection){
        if(!visible||generation!=connection||records.empty()){visible=false;return false;}
        if(page!=ChatActionPage::messages&&!current(records)){page=ChatActionPage::messages;revision=0;action_index=0;}
        message_index=std::min(message_index,records.size()-1);return true;
    }
    void move(const Records& records,int delta){
        if(page==ChatActionPage::messages){
            if(!records.empty())message_index=size_t(std::clamp(int(message_index)+delta,0,int(records.size())-1));
        }else if(page==ChatActionPage::actions){
            if(auto* r=current(records);r&&!r->actions.empty())action_index=size_t(std::clamp(int(action_index)+delta,0,int(r->actions.size())-1));
        }
    }
    size_t base()const{return (page==ChatActionPage::messages?message_index:action_index)/page_size*page_size;}
    void select_row(const Records& records,size_t row){
        if(row>=page_size)return;
        if(page==ChatActionPage::messages&&base()+row<records.size())message_index=base()+row;
        else if(page==ChatActionPage::actions){
            if(auto* r=current(records);r&&base()+row<r->actions.size())action_index=base()+row;
        }
    }
    void back(){
        if(page==ChatActionPage::messages)visible=false;
        else if(page==ChatActionPage::actions){page=ChatActionPage::messages;revision=0;}
        else page=ChatActionPage::actions;
    }
    ChatActionDecision activate(const Records& records){
        if(!visible)return ChatActionDecision::none;
        if(page==ChatActionPage::messages){
            if(auto* r=message(records,message_index);r&&!r->actions.empty()){
                revision=r->revision;action_index=0;page=ChatActionPage::actions;
            }
            return ChatActionDecision::none;
        }
        auto* a=action(records);
        if(!a){back();return ChatActionDecision::none;}
        if(page==ChatActionPage::confirm)return a->kind==ChatActionKind779::run_command?ChatActionDecision::run:ChatActionDecision::none;
        if(page==ChatActionPage::value){back();return ChatActionDecision::none;}
        switch(a->kind){
        case ChatActionKind779::suggest_command:return ChatActionDecision::suggest;
        case ChatActionKind779::run_command:page=ChatActionPage::confirm;break;
        case ChatActionKind779::copy_text:case ChatActionKind779::open_url:page=ChatActionPage::value;break;
        }
        return ChatActionDecision::none;
    }
    ChatActionDecision touch(const Records& records,int x,int y){
        if(y>=192&&y<240){if(x<160){back();return ChatActionDecision::none;}return activate(records);}
        if((page==ChatActionPage::messages||page==ChatActionPage::actions)&&y>=32&&y<176)select_row(records,size_t(y-32)/24);
        else if(y>=176&&y<192)move(records,x<160?-int(page_size):int(page_size));
        return ChatActionDecision::none;
    }
};
}
