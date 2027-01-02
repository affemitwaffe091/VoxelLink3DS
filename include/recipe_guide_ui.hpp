#pragma once
#include "gameplay_ui.hpp"
#include <cctype>
namespace mc {
// The guide never predicts an outcome or sends a recipe packet. It only
// browses the verified local version tables; actual crafting remains server
// controlled and uses the existing real inventory inputs/results.
using GuideItemName=std::string(*)(const ItemStack&);
struct RecipeGuideUi {
    static constexpr size_t page_size=5,cap=4096;
    bool visible=false,table=false;
    size_t selected=0;
    int32_t window=-1;
    std::string filter;
    std::vector<size_t> rows;
    std::array<size_t,9> alternatives{};
    TouchKeyboard search;
    static std::string folded(std::string s){
        for(char& c:s){if(c>='A'&&c<='Z')c=char(c+('a'-'A'));}
        return s;
    }
    bool open(const Gameplay& game,bool crafting_table,GuideItemName naming){
        table=crafting_table;window=game.container_id();filter.clear();search.close();
        visible=rebuild(game,naming);
        return visible;
    }
    bool rebuild(const Gameplay& game,GuideItemName naming){
        rows.clear();selected=0;alternatives.fill(0);
        const size_t total=game.recipe_guide_count(table);
        if(!total||total>cap||!naming)return false;
        const auto needle=folded(filter);
        rows.reserve(total);
        for(size_t i=0;i<total;++i){
            RecipeGuideEntry entry{};
            if(!game.recipe_guide(i,table,entry)||!entry.result.count)continue;
            if(needle.empty()||folded(naming(entry.result)).find(needle)!=std::string::npos||
                std::to_string(entry.result.item)==needle)rows.push_back(i);
        }
        return true;
    }
    size_t base()const{return selected/page_size*page_size;}
    bool current(const Gameplay& game,RecipeGuideEntry& entry)const{
        return selected<rows.size()&&game.recipe_guide(rows[selected],table,entry);
    }
    void select(size_t n){
        if(rows.empty())return;
        n=std::min(n,rows.size()-1);
        if(n!=selected){selected=n;alternatives.fill(0);}
    }
    void move(int delta){
        if(rows.empty())return;
        select(size_t(std::clamp(int(selected)+delta,0,int(rows.size())-1)));
    }
    HudRect ingredient_rect(const RecipeGuideEntry& entry,size_t i)const{
        const size_t side=table?3:2;
        const size_t width=entry.width?entry.width:side;
        if(!width||width>side||i>=entry.ingredients.size()||i>=side*side)return {};
        if(entry.width&&i>=size_t(entry.width)*entry.height)return {};
        if(!entry.ingredients[i].item)return {};
        const int base_x=table?168:181,base_y=50;
        return {base_x+int(i%width)*26,base_y+int(i/width)*26,25,25};
    }
    bool cycle_ingredient(const Gameplay& game,size_t i){
        RecipeGuideEntry entry;
        if(!current(game,entry)||i>=entry.ingredients.size()||entry.ingredients[i].alternatives<2)return false;
        alternatives[i]=(alternatives[i]+1)%entry.ingredients[i].alternatives;
        return true;
    }
    uint32_t ingredient_item(const Gameplay& game,const RecipeGuideEntry& entry,size_t i)const{
        if(i>=entry.ingredients.size()||selected>=rows.size())return 0;
        uint32_t id=entry.ingredients[i].item;
        uint32_t exact=0;
        if(alternatives[i]&&game.recipe_guide_choice(rows[selected],table,i,alternatives[i],exact))id=exact;
        return id;
    }
    bool touch(const Gameplay& game,int x,int y){
        if(HudRect{0,184,100,25}.contains(x,y)){move(-int(page_size));return true;}
        if(HudRect{104,184,100,25}.contains(x,y)){move(int(page_size));return true;}
        if(HudRect{208,184,112,25}.contains(x,y)){search.open(KeyboardPurpose::search,filter);return true;}
        if(HudRect{0,211,320,29}.contains(x,y)){visible=false;return true;}
        if(x>=0&&x<155&&y>=32&&y<157){select(base()+size_t(y-32)/25);return true;}
        RecipeGuideEntry entry{};
        if(current(game,entry))for(size_t i=0;i<entry.ingredients.size();++i)
            if(ingredient_rect(entry,i).contains(x,y)){cycle_ingredient(game,i);return true;}
        return false;
    }
};
}
