#include "book_edit_text.hpp"
namespace mc {
bool Gameplay::request_edit_book(int32_t slot,const std::vector<std::string>& pages,const std::string& title,uint32_t expected_hash){
    if(!ready_||confirm_pending_||dead()||container_id_>0||drag_active_||recipe_place_pending_||server_directed_pending_||book_edit_pending_||(slot!=40&&(slot<0||slot>8))||!valid_book_edit(pages,title))return false;
    ItemStack item{};bool projected=false;const size_t index=slot==40?45:36+size_t(slot);
    if(slot==40){
        if(container_id_==0&&container_known_&&slot_count_==46){item=slots_[45];projected=slot_predictions_[45];}
        else if(player_inventory_slot_known(45))item=player_inventory_[45];else return false;
    }else if(!hotbar_item(size_t(slot),item,projected))return false;
    if(projected||item.count!=1||!item.hashable()||!item.book||!item.book_hash_known||item.book_hash!=expected_hash||item.book->written||item.book->truncated||!item.book->editable)return false;
    // Real EditBook ordinary packet, exact actual held inventory slot. A
    // nonempty title is an explicit sign request, not an automatic conversion.
    GameplayEvent e{};e.kind=EventKind::edit_book;e.slot=slot;e.mode=title.empty()?0:1;e.text=title;e.book_pages=pages;e.slot_item=item;
    if(!send(e))return false;
    book_edit_pending_=true;book_edit_timed_out_=false;book_edit_slot_=index;book_edit_ticks_=0;return true;
}
void Gameplay::book_edit_clear(){book_edit_pending_=book_edit_timed_out_=false;book_edit_slot_=SIZE_MAX;book_edit_ticks_=0;}
void Gameplay::book_edit_observed(size_t slot){if((book_edit_pending_||book_edit_timed_out_)&&(slot==book_edit_slot_||slot==SIZE_MAX))book_edit_clear();}
void Gameplay::book_edit_tick(){if(book_edit_pending_&&++book_edit_ticks_>=100){book_edit_pending_=false;book_edit_timed_out_=true;}}
}
