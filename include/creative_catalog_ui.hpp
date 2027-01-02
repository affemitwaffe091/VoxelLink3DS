#pragma once
#include "gameplay_ui.hpp"
#include <algorithm>
namespace mc {
// Native creative catalog only under actual server abilities. Browsing and
// selection are local; a second distinct user action submits one exact slot
// replacement to the ordinary server. No local inventory grant or fake receipt.
struct CreativeCatalogUi {
    static constexpr size_t page_size=5,cap=4096;
    using Name=std::string(*)(const ItemStack&);
    bool visible=false,confirm=false,full_stack=true,before_projected=false;
    uint64_t connection=0,world=0;
    size_t selected=0,target=0;
    std::string filter,note;
    std::vector<uint32_t> rows;
    TouchKeyboard search;
    ItemStack before{},desired{};
    static std::string fold(std::string s){
        for(auto& c:s){if(c>='A'&&c<='Z')c=char(c+32);}return s;
    }
    bool rebuild(const Gameplay& game,size_t total,Name naming){
        rows.clear();selected=0;confirm=false;note.clear();
        if(!game.creative_mode()||total>cap||!total||!naming)return false;
        rows.reserve(total);
        const auto needle=fold(filter);
        if(needle.empty()||std::string("clear slot").find(needle)!=std::string::npos)rows.push_back(0);
        for(uint32_t i=1;i<total;++i){
            if(!game.creative_item_limit(i))continue;
            if(needle.empty()||fold(naming({i,1,true})).find(needle)!=std::string::npos||std::to_string(i)==needle)rows.push_back(i);
        }
        return true;
    }
    bool open(const Gameplay& game,uint64_t conn,uint64_t dimension,size_t total,Name naming){
        if(!conn||game.container_id()!=0||!game.creative_mode())return false;
        *this={};connection=conn;world=dimension;target=size_t(std::clamp(int(game.selected_slot()),0,8));
        visible=rebuild(game,total,naming);return visible;
    }
    bool valid(const Gameplay& game,uint64_t conn,uint64_t dimension)const{
        return visible&&game.creative_mode()&&game.container_id()==0&&conn==connection&&dimension==world&&!game.dead();
    }
    size_t base()const{return selected/page_size*page_size;}
    void move(int delta){
        if(confirm||rows.empty())return;
        selected=size_t(std::clamp(int(selected)+delta,0,int(rows.size())-1));note.clear();
    }
    void select(size_t i){if(!confirm&&i<rows.size()){selected=i;note.clear();}}
    void slot(int delta){if(!confirm)target=size_t((int(target)+delta+9)%9);}
    void toggle_count(){if(!confirm)full_stack=!full_stack;}
    void back(){if(confirm)confirm=false;else{visible=false;search.close();}}
    bool prepare(const Gameplay& game){
        if(confirm||!visible||game.server_directed_pending()||game.server_directed_timed_out()||!game.creative_mode()||game.container_id()!=0||selected>=rows.size())return false;
        bool predicted=false;ItemStack current{};
        if(!game.hotbar_item(target,current,predicted)||!current.hashable()){note="Wait for known slot data";return false;}
        before_projected=predicted;
        const uint32_t item=rows[selected],limit=item?game.creative_item_limit(item):0;
        if(item&&(!limit||limit>65535)){note="Item not supported";return false;}
        before=std::move(current);desired={item,item?int32_t(full_stack?limit:1):0,true};confirm=true;note.clear();return true;
    }
    static bool same(const ItemStack& a,const ItemStack& b){return observed_stack_equal(a,b);}
    bool apply(Gameplay& game,uint64_t conn,uint64_t dimension){
        if(!confirm||game.server_directed_pending()||game.server_directed_timed_out()||!valid(game,conn,dimension))return false;
        confirm=false;bool projected=false;ItemStack current{};
        if(!game.hotbar_item(target,current,projected)||!current.hashable()||(!before_projected&&projected)||!same(current,before)){note="Slot changed; review again";return false;}
        const bool ok=game.creative_set_slot(int32_t(36+target),desired);
        note=ok?"Slot request sent to server":"Slot request refused";return ok;
    }
    enum class Tap{none,prepare,apply};
    Tap touch(int x,int y){
        if(confirm){
            if(y>=190&&y<240){if(x<160)back();else return Tap::apply;}
            return Tap::none;
        }
        if(HudRect{0,184,100,24}.contains(x,y)){move(-int(page_size));return Tap::none;}
        if(HudRect{104,184,100,24}.contains(x,y)){move(int(page_size));return Tap::none;}
        if(HudRect{208,184,112,24}.contains(x,y)){search.open(KeyboardPurpose::search,filter);return Tap::none;}
        if(HudRect{0,210,144,30}.contains(x,y)){back();return Tap::none;}
        if(HudRect{148,210,172,30}.contains(x,y))return Tap::prepare;
        if(x<160&&y>=32&&y<157)select(base()+size_t(y-32)/25);
        if(x>=164&&x<218&&y>=100&&y<130)slot(-1);
        if(x>=262&&y>=100&&y<130)slot(1);
        if(x>=164&&y>=133&&y<160)toggle_count();
        return Tap::none;
    }
};
}
