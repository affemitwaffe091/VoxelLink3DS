#pragma once
#include "gameplay.hpp"
namespace mc {
// Callback parses the actual ItemStackTemplate beginning at item-id (not count)
// and advances pos transactionally. A null callback accepts component-free
// templates only, useful for neutral tests; unknown-length components fail closed.
using RecipeTemplateRead779=bool(*)(void*,const std::vector<uint8_t>&,size_t& pos,ItemStack&);
bool decode_recipe_book_add779(const std::vector<uint8_t>&,std::vector<ServerRecipeEntry>&,bool& replace,RecipeTemplateRead779=nullptr,void* context=nullptr);
bool decode_recipe_book_remove779(const std::vector<uint8_t>&,std::vector<uint32_t>&);
bool decode_ghost_recipe779(const std::vector<uint8_t>&,int32_t& container,ServerRecipeEntry&,RecipeTemplateRead779=nullptr,void* context=nullptr);
}
