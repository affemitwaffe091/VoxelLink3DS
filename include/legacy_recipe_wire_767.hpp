#pragma once
#include "native_gameplay_facts.hpp"
namespace mc {
// Exact Java1.21.1 pre-display recipe packet, independent of modern 779
// RecipeDisplay. Caller normalizes actual wire item and serializer IDs.
using LegacyRecipeSlot767=bool(*)(void*,const std::vector<uint8_t>&,size_t& pos,ItemStack&);
using LegacyRecipeSerializer767=bool(*)(void*,uint32_t raw,std::string& canonical);
enum class LegacyRecipeError767:uint8_t {none,malformed,unsupported_serializer,slot_decode,oversize};
struct LegacyRecipeRecord767 {
    NativeRecipeFact fact;
    std::string group;
    ServerRecipeIcon result{}; // actual observed icon/count; rich components never retained
    uint8_t book_category=0;
    uint32_t duration=0;
    float experience=0;
    bool notification=false,exact=false; // only trustworthy default item/ingredient stacks
    uint32_t display_id=0; // deterministic within this observed catalog revision
};
struct LegacyRecipeBookDelta767 {
    uint8_t action=0; // INIT=0, ADD=1, REMOVE=2
    std::array<bool,8> settings{};
    std::vector<std::string> recipes,highlights;
};
class LegacyRecipeCatalog767 {
    std::vector<LegacyRecipeRecord767> rows_;
    uint64_t revision_=0;bool valid_=false;
    LegacyRecipeError767 error_=LegacyRecipeError767::none;
    std::string refused_serializer_;
public:
    bool decode(const std::vector<uint8_t>&,LegacyRecipeSlot767,LegacyRecipeSerializer767,void*);
    void clear(){rows_.clear();valid_=false;error_=LegacyRecipeError767::none;refused_serializer_.clear();if(revision_!=UINT64_MAX)++revision_;}
    bool valid()const{return valid_;}
    uint64_t revision()const{return revision_;}
    LegacyRecipeError767 error()const{return error_;}
    std::string_view refused_serializer()const{return refused_serializer_;}
    const std::vector<LegacyRecipeRecord767>& rows()const{return rows_;}
    const LegacyRecipeRecord767* find(std::string_view id)const;
    const LegacyRecipeRecord767* find_display(uint32_t display_id)const;
    // Actual observed legacy unlock packets govern visibility/autofill.
    bool display(uint32_t display_id,ServerRecipeEntry&)const;
};
bool vanilla_recipe_serializer_767(uint32_t raw,std::string& canonical);
bool decode_legacy_recipe_book_767(const std::vector<uint8_t>&,LegacyRecipeBookDelta767&);
bool encode_legacy_place_recipe_767(int32_t window,std::string_view actual_recipe,bool shift,std::vector<uint8_t>& out);
}
