#include "book_editor_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    auto content=std::make_shared<BookContent>();content->editable=true;content->pages={"First page","Second page"};
    ItemStack item{100,1,false};item.book=content;item.book_hash_known=true;item.book_hash=42;
    BookEditorUi ui;assert(ui.open(0,item,1,0)&&ui.visible&&!ui.changed()&&ui.pages.size()==2);
    ui.input(BookEditorKey::edit);assert(ui.keyboard.text()=="First page");assert(ui.keyboard.newline());ui.input(BookEditorKey::left);assert(ui.keyboard.caret()+1==ui.keyboard.text().size());assert(ui.keyboard.replace_text("Grüße\nSecond line"));
    ui.input(BookEditorKey::save);assert(ui.changed()&&ui.pages.front()=="Grüße\nSecond line"&&ui.choice==BookEditorChoice::none);
    ui.input(BookEditorKey::add);assert(ui.pages.size()==3);ui.input(BookEditorKey::remove);assert(ui.pages.size()==2);
    ui.input(BookEditorKey::save);assert(ui.confirm&&ui.choice==BookEditorChoice::none);
    ui.input(BookEditorKey::cancel);assert(!ui.confirm&&ui.visible);
    ui.input(BookEditorKey::sign);assert(ui.title_edit&&ui.keyboard.replace_text("Neutral title"));
    ui.input(BookEditorKey::save);assert(ui.confirm&&ui.signing&&ui.choice==BookEditorChoice::none);
    ui.input(BookEditorKey::save);assert(ui.choice==BookEditorChoice::sign&&ui.title=="Neutral title"&&ui.expected_hash==42);
    assert(!content->written&&content->pages[0]=="First page");
    assert(!ui.open(0,ItemStack{100,1,true},1,0)&&!ui.open(0,item,0,0));
    Gameplay game;assert(game.spawn({.5,1,.5}));std::array<ItemStack,46> contents{};contents[36]=item;
    assert(game.open_container(0,1,46)&&game.container_snapshot(0,1,contents.data(),46));
    assert(ui.open(0,item,1,0)&&ui.valid(game,1,0)&&!ui.valid(game,1,1)&&!ui.valid(game,2,0));
    auto changed=item;changed.extra_component_flags=2;changed.repair_cost=1;
    assert(game.container_slot(0,2,36,changed)&&!ui.valid(game,1,0)); // same book hash/content, changed actual surrounding patch
    puts("Writable book exact draft, multiline/page edits, separate irreversible sign confirmation, no local grant PASS");
}
