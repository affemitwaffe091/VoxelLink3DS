#include "held_item_shortcut.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
 Gameplay game;assert(game.spawn({.5,1,.5}));std::array<ItemStack,46> contents{};
 auto content=std::make_shared<BookContent>();content->editable=true;content->pages={"test"};
 ItemStack book{100,1,false};book.book=content;book.book_hash_known=true;book.book_hash=42;
 ItemStack map{20,1,false};map.map_present=true;map.map_id=17;
 contents[36]=map;contents[37]=book;contents[45]=book;
 assert(game.open_container(0,1,46)&&game.container_snapshot(0,1,contents.data(),46));
 auto held=held_item_shortcut(game);assert(held.kind==HeldItemShortcutKind::map&&held.map_id==17);
 assert(game.server_held_slot(1));held=held_item_shortcut(game);assert(held.kind==HeldItemShortcutKind::writable_book&&held.book_slot==1);
 assert(game.server_held_slot(2));held=held_item_shortcut(game);assert(held.kind==HeldItemShortcutKind::writable_book&&held.book_slot==40);
 assert(game.container_slot(0,2,45,ItemStack{}));assert(held_item_shortcut(game).kind==HeldItemShortcutKind::none);
 puts("Held-item HUD/action exact authoritative map, main-hand and offhand book predicate PASS");
}
