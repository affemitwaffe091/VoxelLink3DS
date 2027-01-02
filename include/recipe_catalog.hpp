#pragma once
#include "gameplay.hpp"
namespace mc {
// Bounded versioned factual recipe rules. Match only a server-observed
// output and known component-free inputs; no inventory receipt generated.
class RecipeCatalog {
public:
 bool load(const uint8_t*,size_t,uint32_t protocol,const std::array<uint8_t,32>& source);
 bool project(const std::array<ItemStack,9>&,ItemStack,std::array<ItemStack,9>&)const;
 bool project_grid(const std::array<ItemStack,4>&,ItemStack,std::array<ItemStack,4>&)const;
 size_t count()const{return recipes_.size();}
 size_t guide_count(bool table)const{return table?recipes_.size():small_recipes_.size();}
 bool guide(size_t,bool table,RecipeGuideEntry&)const;
 bool guide_choice(size_t,bool table,size_t ingredient,size_t alternative,uint32_t&)const;
 void bind(Gameplay&g){g.set_craft_table_remainder_query(table,this);g.set_craft_grid_remainder_query(grid,this);g.set_recipe_guide_queries(guide_count_cb,guide_cb,choice_cb,this);}
private:
 struct Recipe {uint16_t out,amount;uint8_t width,height;std::array<uint16_t,9> ingredient;};
 std::vector<std::vector<uint16_t>> sets_;
 std::vector<std::pair<uint16_t,uint16_t>> remainders_;
 std::vector<Recipe> recipes_;
 std::vector<uint16_t> small_recipes_;
 const Recipe* recipe_at(size_t,bool table)const;
 bool contains(uint16_t set,uint16_t item)const;
 bool matches(const Recipe&,const std::array<uint16_t,9>&)const;
 bool project_dim(const std::array<ItemStack,9>&,unsigned,ItemStack,std::array<ItemStack,9>&)const;
 static size_t guide_count_cb(void*c,bool table){return static_cast<RecipeCatalog*>(c)->guide_count(table);}
 static bool guide_cb(void*c,size_t i,bool table,RecipeGuideEntry& out){return static_cast<RecipeCatalog*>(c)->guide(i,table,out);}
 static bool choice_cb(void*c,size_t i,bool table,size_t g,size_t a,uint32_t& out){return static_cast<RecipeCatalog*>(c)->guide_choice(i,table,g,a,out);}
 static bool table(void*c,const std::array<ItemStack,9>&v,ItemStack r,std::array<ItemStack,9>&out){return static_cast<RecipeCatalog*>(c)->project(v,r,out);}
 static bool grid(void*c,const std::array<ItemStack,4>&v,ItemStack r,std::array<ItemStack,4>&out){return static_cast<RecipeCatalog*>(c)->project_grid(v,r,out);}
};
}
