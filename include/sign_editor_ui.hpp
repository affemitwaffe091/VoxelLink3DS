#pragma once
#include "gameplay_ui.hpp"
#include "ui_text.hpp"
#include <algorithm>
namespace mc {
enum class SignEditorKey {none,up,down,left,right,edit,clear,review,cancel,touch};
enum class SignEditorChoice {none,submit,cancel};
struct SignEditorUi {
    uint64_t revision=0,connection=0,world=0;
    int32_t x=0,y=0,z=0;
    bool front=false,visible=false,editable=false,confirm=false;
    size_t selected=0,offset=0;
    std::array<std::string,4> original{},draft{};
    TouchKeyboard keyboard;
    std::string note;
    SignEditorChoice choice=SignEditorChoice::none;
    void close(){*this={};}
    bool sync(uint64_t rev,uint64_t conn,uint64_t dimension,int32_t px,int32_t py,int32_t pz,bool side,bool allowed,const std::array<std::string,4>& lines){
        // Initial admitted world generation is 0; connection is the validity sentinel.
        if(!rev||!conn){close();return false;}
        if(visible&&revision==rev&&connection==conn&&world==dimension&&x==px&&y==py&&z==pz&&front==side&&editable==allowed&&original==lines)return false;
        close();visible=true;revision=rev;connection=conn;world=dimension;x=px;y=py;z=pz;front=side;editable=allowed;original=draft=lines;
        if(!editable)note="Waiting for safely editable server sign text";
        return true;
    }
    bool changed()const{return draft!=original;}
    bool can_submit()const{
        if(!visible||!editable||!changed())return false;
        TouchKeyboard check;for(const auto& line:draft)if(!check.open(KeyboardPurpose::sign_line,line))return false;
        return true;
    }
    void select(size_t n){if(n<4&&n!=selected){selected=n;offset=0;}}
    void scroll(int delta){const size_t length=ui_length(draft[selected]);offset=size_t(std::clamp(int(offset)+delta,0,int(length>36?length-36:0)));}
    std::string preview(size_t i)const{
        if(i>=4)return {};
        const auto text=std::string_view(draft[i]);const size_t skip=i==selected?ui_prefix(text,offset).size():0;
        const auto rest=text.substr(skip);return (skip?"<":"")+ui_ellipsize(rest,skip?35:36);
    }
    void input(SignEditorKey key,int tx=-1,int ty=-1){
        if(!visible||choice!=SignEditorChoice::none)return;
        if(keyboard.state()==KeyboardState::editing){
            if(key==SignEditorKey::touch)keyboard.touch(tx,ty);
            else if(key==SignEditorKey::review)keyboard.accept();
            else if(key==SignEditorKey::cancel)keyboard.cancel();
            else if(key==SignEditorKey::clear)keyboard.backspace();
            else if(key==SignEditorKey::left)keyboard.move_caret(-1);
            else if(key==SignEditorKey::right)keyboard.move_caret(1);
            if(keyboard.state()==KeyboardState::accepted){draft[selected]=keyboard.text();keyboard.close();offset=0;note="Line updated in draft";}
            else if(keyboard.state()==KeyboardState::cancelled)keyboard.close();
            return;
        }
        if(key==SignEditorKey::touch){
            if(ty>=200)key=tx<154?SignEditorKey::cancel:SignEditorKey::review;
            else if(ty>=168&&ty<196){if(tx<72)key=SignEditorKey::left;else if(tx<138)key=SignEditorKey::right;else if(tx<226)key=SignEditorKey::clear;else key=SignEditorKey::edit;}
            else if(ty>=36&&ty<160){select(size_t((ty-36)/31));if(tx>=246&&!confirm)key=SignEditorKey::edit;else return;}
        }
        if(key==SignEditorKey::left){scroll(-24);return;}
        if(key==SignEditorKey::right){scroll(24);return;}
        if(key==SignEditorKey::up){if(selected)select(selected-1);return;}
        if(key==SignEditorKey::down){if(selected<3)select(selected+1);return;}
        if(confirm){
            if(key==SignEditorKey::cancel){confirm=false;return;}
            if(key==SignEditorKey::review&&can_submit())choice=SignEditorChoice::submit;
            return;
        }
        if(key==SignEditorKey::cancel){choice=SignEditorChoice::cancel;return;}
        if(!editable)return;
        if(key==SignEditorKey::edit){if(!keyboard.open(KeyboardPurpose::sign_line,draft[selected]))note="This line cannot be safely edited; retained";}
        else if(key==SignEditorKey::clear){draft[selected].clear();offset=0;note="Line cleared in draft";}
        else if(key==SignEditorKey::review){
            if(can_submit()){confirm=true;note="Confirm these four lines";}
            else note="No supported changes to submit";
        }
    }
};
}
