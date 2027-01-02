#include "recipe_guide_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    Gameplay g;
    g.set_recipe_guide_queries(
        [](void*,bool table)->size_t{return table?8:3;},
        [](void*,size_t i,bool,RecipeGuideEntry& e){
            e.result={uint32_t(i+1),1,true};e.width=2;e.height=1;
            e.ingredients[0]={10,2};e.ingredients[1]={11,1};return true;
        },
        [](void*,size_t,bool,size_t i,size_t alt,uint32_t& id){if(i!=0||alt>1)return false;id=10+uint32_t(alt);return true;}
    );
    auto name=+[](const ItemStack& item){return item.item==2?std::string("Oak plank"):std::string("Item ")+std::to_string(item.item);};
    RecipeGuideUi ui;assert(ui.open(g,true,name)&&ui.rows.size()==8);
    RecipeGuideEntry current;assert(ui.current(g,current)&&current.result.item==1);
    auto r=ui.ingredient_rect(current,0);
    assert(r.w>0&&ui.touch(g,r.x+1,r.y+1)&&ui.ingredient_item(g,current,0)==11);
    assert(ui.touch(g,130,195)&&ui.selected==5&&ui.alternatives[0]==0);
    ui.filter="OAK";assert(ui.rebuild(g,name)&&ui.rows.size()==1&&ui.current(g,current)&&current.result.item==2);
    assert(ui.touch(g,275,195)&&ui.search.state()==KeyboardState::editing);
    ui.search.cancel();ui.search.close();assert(ui.touch(g,160,225)&&!ui.visible);
    puts("Bounded local recipe guide browse/filter and exact ingredient alternatives PASS");
}
