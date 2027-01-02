#pragma once
#include "recipe_guide_ui.hpp"
#include <algorithm>
#include <limits>
#include <set>
namespace mc {
// The book stores only server-observed integer recipe IDs. The actual
// server display entry is looked up again whenever reviewed or submitted.
struct RecipeBookUi {
    static constexpr size_t page_size=5,cap=4096;
    enum class Tap {none,manual,close,fill_one,fill_max,confirm,cancel_confirm,show_ghost,show_list};
    bool visible=false,confirm=false,maximum=false,submitted=false,table=false,ghost_view=false;
    int32_t window=-1,captured_state=-1;
    uint64_t revision=0,captured_revision=0;
    uint32_t captured_id=UINT32_MAX;
    size_t selected=0;
    std::vector<uint32_t> rows;
    std::set<uint32_t> viewed_local;
    bool highlighted(const ServerRecipeEntry& entry)const{return (entry.flags&2)&&!viewed_local.count(entry.id);}
    void viewed(uint32_t id){if(viewed_local.size()<cap)viewed_local.insert(id);}
    std::string filter,note;
    std::array<size_t,9> alternatives{};
    TouchKeyboard search;
    bool allows_manual(const Gameplay& game)const{return (game.container_id()==0||game.table_container())&&game.recipe_guide_count(game.table_container())>0;}
    void close(){visible=false;confirm=false;search.close();}
    bool open(const Gameplay& game,GuideItemName naming){
        *this={};window=game.container_id();table=game.table_container();visible=true;ghost_view=game.ghost_recipe()!=nullptr;
        visible=rebuild(game,naming);return visible;
    }
    bool rebuild(const Gameplay& game,GuideItemName naming){
        if(!naming)return false;
        rows.clear();selected=0;alternatives.fill(0);confirm=false;revision=game.server_recipe_revision();
        auto ids=game.server_recipe_ids();
        if(ids.size()>cap)return false;
        const auto needle=RecipeGuideUi::folded(filter);
        rows.reserve(ids.size());
        for(uint32_t id:ids){
            const auto* entry=game.server_recipe_by_id(id);
            if(!entry)continue;
            const auto& icon=entry->result.icon;
            const std::string result_name=icon.item?naming({icon.item,icon.count,icon.complete}):"Special recipe";
            if(needle.empty()||RecipeGuideUi::folded(result_name).find(needle)!=std::string::npos||std::to_string(id)==needle)rows.push_back(id);
        }
        return true;
    }
    bool sync(const Gameplay& game,GuideItemName naming){
        if(!visible||game.dead()||window!=game.container_id())return false;
        if(ghost_view&&!game.ghost_recipe()){ghost_view=false;alternatives.fill(0);}
        if(revision!=game.server_recipe_revision()){
            if(!rebuild(game,naming))return false;
            note="Server recipe list updated";return true;
        }
        return true;
    }
    size_t base()const{return selected/page_size*page_size;}
    const ServerRecipeEntry* current(const Gameplay& game)const{return ghost_view?game.ghost_recipe():selected<rows.size()?game.server_recipe_by_id(rows[selected]):nullptr;}
    void show_ghost(const Gameplay& game){if(!confirm&&game.ghost_recipe()){ghost_view=true;alternatives.fill(0);note.clear();}}
    void show_list(){ghost_view=false;alternatives.fill(0);note.clear();}
    void select(size_t n){
        if(rows.empty())return;
        n=std::min(n,rows.size()-1);
        if(n!=selected){selected=n;alternatives.fill(0);note.clear();}
    }
    void move(int delta){if(!rows.empty())select(size_t(std::clamp(int(selected)+delta,0,int(rows.size())-1)));}
    bool can_fill(const Gameplay& game)const{return visible&&!ghost_view&&window==game.container_id()&&revision==game.server_recipe_revision()&&current(game)&&game.container_known()&&!game.cursor().count&&!game.recipe_place_pending()&&!game.server_directed_pending()&&!game.server_directed_timed_out();}
    bool review(const Gameplay& game,bool all){
        if(!can_fill(game)){note="Clear cursor or wait for server";return false;}
        captured_id=current(game)->id;captured_state=game.container_state();captured_revision=revision;maximum=all;confirm=true;note.clear();return true;
    }
    bool submit(Gameplay& game){
        if(!confirm)return false;
        const auto* entry=current(game);
        if(!can_fill(game)||!entry||entry->id!=captured_id||game.container_state()!=captured_state||revision!=captured_revision){
            confirm=false;note="Ingredients or recipes changed; review again";return false;
        }
        if(!game.request_place_recipe(captured_id,maximum)){confirm=false;note="Server placement request refused";return false;}
        submitted=true;close();return true;
    }
    HudRect ingredient_rect(const ServerRecipeEntry& entry,size_t i)const{
        if(i>=entry.ingredients.size()||entry.width==0||entry.width>3||entry.height==0||entry.height>3)return {};
        const size_t width=entry.type==1?entry.width:std::max<size_t>(1,std::min<size_t>(3,entry.width));
        return {166+int(i%width)*25,50+int(i/width)*25,24,24};
    }
    HudRect ghost_ingredient_rect(const ServerRecipeEntry& entry,size_t i)const{
        if(i>=entry.ingredients.size()||entry.width==0||entry.width>3||entry.height==0||entry.height>3)return {};
        const size_t width=std::max<size_t>(1,std::min<size_t>(3,entry.width));
        return {64+int(i%width)*34,58+int(i/width)*34,33,33};
    }
    uint32_t ingredient_item(const ServerRecipeSlot& slot,size_t i)const{
        if(i>=alternatives.size()||slot.alternatives.empty())return slot.icon.item;
        return slot.alternatives[alternatives[i]%slot.alternatives.size()];
    }
    bool cycle(const ServerRecipeEntry& entry,size_t i){
        if(i>=entry.ingredients.size()||i>=alternatives.size()||entry.ingredients[i].alternatives.size()<2)return false;
        alternatives[i]=(alternatives[i]+1)%entry.ingredients[i].alternatives.size();return true;
    }
    Tap touch(const Gameplay& game,int x,int y){
        if(confirm)return y>=208?(x<160?Tap::cancel_confirm:Tap::confirm):Tap::none;
        if(ghost_view){
            if(y>=208)return x<154?Tap::close:Tap::show_list;
            if(const auto* entry=current(game))for(size_t i=0;i<entry->ingredients.size();++i)
                if(ghost_ingredient_rect(*entry,i).contains(x,y)){cycle(*entry,i);break;}
            return Tap::none;
        }
        if(y<30&&x>=228&&game.ghost_recipe())return Tap::show_ghost;
        if(y>=214){if(x<154)return Tap::close;if(allows_manual(game))return Tap::manual;return Tap::none;}
        if(y>=184&&y<211){if(x<102)move(-int(page_size));else if(x<205)move(int(page_size));else search.open(KeyboardPurpose::search,filter);return Tap::none;}
        if(x<155&&y>=32&&y<157){select(base()+size_t(y-32)/25);return Tap::none;}
        if(x>=158&&y>=151&&y<181)return x<237?Tap::fill_one:Tap::fill_max;
        if(const auto* entry=current(game))for(size_t i=0;i<entry->ingredients.size();++i)if(ingredient_rect(*entry,i).contains(x,y)){cycle(*entry,i);break;}
        return Tap::none;
    }
};
}
