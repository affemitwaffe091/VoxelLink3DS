#pragma once
#include "creative_catalog_ui.hpp"
#include "recipe_guide_ui.hpp"
#include "recipe_book_ui.hpp"
#include "workstation_choice_ui.hpp"
#include "lectern_reader_ui.hpp"
namespace mc {
enum class InventoryModalKind {none,manual_recipes,server_recipes,creative,workstation,lectern};
enum class InventoryModalKey {none,up,down,left,right,accept,cancel,search,alternate,left_shoulder,right_shoulder,select,touch};
struct InventoryModalInput {InventoryModalKey key=InventoryModalKey::none;int x=-1,y=-1;};
// Independent ordinary input routing for inventory modals. The application
// owns screen lifecycle, actual HID edges, and session pump. No input replay,
// automatic recipe, or gameplay simulation is performed here.
class InventoryModalController {
    InventoryModalKind kind_=InventoryModalKind::none;
    uint64_t connection_=0,world_=0;int32_t window_=-1;
    RecipeGuideUi guide_;
    RecipeBookUi book_;
    CreativeCatalogUi creative_;
    WorkstationChoiceUi workstation_;
    LecternReaderUi lectern_;
    bool submitted_=false,close_requested_=false;
    uint32_t viewed_intent_=UINT32_MAX;
public:
    bool visible()const{return kind_!=InventoryModalKind::none;}
    InventoryModalKind kind()const{return kind_;}
    bool submitted()const{return submitted_;}
    bool close_requested()const{return close_requested_;}
    uint32_t take_viewed_recipe(){auto id=viewed_intent_;viewed_intent_=UINT32_MAX;return id;}
    void recipe_viewed(uint32_t id){book_.viewed(id);}
    const std::vector<uint32_t>& server_recipe_rows()const{return book_.rows;}
    bool valid(const Gameplay&,uint64_t connection,uint64_t world)const;
    void close();
    bool open_if_requested(const Gameplay&,InventoryModalInput,uint64_t connection,uint64_t world,size_t item_count,GuideItemName);
    void step(Gameplay&,InventoryModalInput,uint64_t connection,uint64_t world,size_t item_count,GuideItemName);
    using Icon=bool(*)(void*,uint32_t,int,int,uint16_t*);
    void draw(uint16_t*,const Gameplay&,const ControlLayout&,Icon,void*)const;
};
}
