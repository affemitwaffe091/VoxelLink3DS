#include "lectern_reader_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
struct Receipt{unsigned n=0;GameplayEvent event;};
bool emit(void* c,const GameplayEvent& e){auto& r=*static_cast<Receipt*>(c);r.n++;r.event=e;return true;}
int main(){
    auto lines=book_page_lines("Grüße\r\n世界\nA\tB",5);
    assert(lines.size()==3&&lines[0]=="Grüße"&&lines[1]=="世界"&&lines[2]=="A?B");
    Gameplay game;Receipt receipt;game.set_emitter(emit,&receipt);assert(game.spawn({.5,1,.5}));
    auto book=std::make_shared<BookContent>();book->written=true;book->title="Neutral title";book->author="Neutral author";book->pages={std::string(800,'x'),"Second page"};
    ItemStack stack{1,1,false};stack.book=book;
    assert(game.open_container(6,0,1,0,18)&&game.container_snapshot(6,0,&stack,1,{})&&game.container_property(6,0,0));
    LecternReaderUi ui;assert(ui.open(game)&&ui.page==0&&ui.lines.size()>LecternReaderUi::visible_lines);
    unsigned n=receipt.n;ui.input(game,LecternReaderKey::scroll_down);assert(ui.scroll&&receipt.n==n);
    ui.input(game,LecternReaderKey::touch,275,183);assert(receipt.n==n+1&&receipt.event.kind==EventKind::menu_button&&receipt.event.value==101&&ui.page==0);
    assert(game.container_property(6,0,1)&&ui.sync(game)&&ui.page==1&&ui.lines[0]=="Second page");
    ui.input(game,LecternReaderKey::accept);assert(ui.confirm&&receipt.n==n+1);
    auto changed=std::make_shared<BookContent>(*book);changed->title="New book";stack.book=changed;
    assert(game.container_slot(6,1,0,stack));
    ui.input(game,LecternReaderKey::accept);assert(receipt.n==n+1); // No old Take on changed revision.
    if(!ui.confirm)ui.input(game,LecternReaderKey::accept);
    ui.input(game,LecternReaderKey::accept);assert(receipt.n==n+2&&receipt.event.kind==EventKind::menu_button&&receipt.event.value==3&&game.lectern_take_pending()&&game.slots()[0].count==1);
    assert(game.container_slot(6,2,0,{})&&ui.sync(game)&&!game.lectern_book());
    ui.input(game,LecternReaderKey::cancel);assert(!ui.visible&&ui.close_requested&&receipt.n==n+2);
    puts("Lectern read-only Unicode page, real server page request, stale take confirmation and no local grant PASS");
}
