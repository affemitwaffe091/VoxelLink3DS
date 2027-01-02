#pragma once
#include "book_editor_ui.hpp"
#include "map_preview_ui.hpp"
namespace mc {
enum class HeldItemShortcutKind { none, map, writable_book };
struct HeldItemShortcut {
    HeldItemShortcutKind kind=HeldItemShortcutKind::none;
    uint32_t map_id=0;int32_t book_slot=-1;
    ItemStack book;
};
// One authority predicate for the displayed button and its execution; never
// offer a shortcut based on a projected, stale or unknown inventory stack.
inline HeldItemShortcut held_item_shortcut(const Gameplay& game){
    HeldItemShortcut result;ItemStack item;bool predicted=false;
    if(game.hotbar_item(size_t(game.selected_slot()),item,predicted)&&observed_map_id(item,true,predicted,result.map_id)){
        result.kind=HeldItemShortcutKind::map;return result;
    }
    if(!game.book_edit_pending()&&!game.book_edit_timed_out()&&!game.server_directed_pending()&&current_book_editor_stack(game,result.book_slot,result.book))
        result.kind=HeldItemShortcutKind::writable_book;
    return result;
}
}
