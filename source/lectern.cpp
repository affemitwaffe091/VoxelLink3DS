#include "gameplay.hpp"
namespace mc {
const BookContent* Gameplay::lectern_book()const{
    if(!lectern_container()||!container_known_||!slots_[0].count||!slots_[0].book||!slots_[0].book->bounded())return nullptr;
    return slots_[0].book.get();
}
int32_t Gameplay::lectern_page()const{
    int32_t page=0;const auto* book=lectern_book();
    return book&&menu_property(0,page)&&page>=0&&size_t(page)<book->pages.size()?page:-1;
}
bool Gameplay::request_lectern_page(size_t index){
    const auto* book=lectern_book();if(!ready_||confirm_pending_||lectern_take_pending_||lectern_page_pending_||!book||index>=book->pages.size()||index>=100)return false;
    if(lectern_page()==int32_t(index))return true;
    GameplayEvent e{};e.kind=EventKind::menu_button;e.container=container_id_;e.value=int32_t(100+index);if(!send(e))return false;lectern_page_pending_=true;lectern_page_ticks_=0;return true;
}
bool Gameplay::request_lectern_take(){
    if(!ready_||confirm_pending_||dead()||movement_tuning_.spectator||lectern_take_pending_||lectern_page_pending_||cursor_.count||!lectern_container()||!container_known_||!slots_[0].count)return false;
    // Server's exact Take Book action validates mayBuild, inserts or drops
    // the actual book. No client-side inventory or item/hash prediction.
    GameplayEvent e{};e.kind=EventKind::menu_button;e.container=container_id_;e.value=3;
    if(!send(e))return false;
    lectern_take_pending_=true;lectern_take_ticks_=0;return true;
}
}
