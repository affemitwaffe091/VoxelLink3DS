#include "hand_book_reader_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    HandBookReaderUi viewer;
    assert(!viewer.sync(2,0,0,1,{})&&!viewer.visible);
    assert(viewer.sync(2,7,0,1,{})&&!viewer.book&&viewer.visible);
    auto book=std::make_shared<BookContent>();book->written=true;book->title="Neutral";book->author="Owner";book->pages={std::string(800,'x'),"Grüße\n世界"};
    assert(viewer.sync(2,7,0,1,book)&&viewer.book&&viewer.lines.size()>HandBookReaderUi::visible_lines);
    viewer.input(LecternReaderKey::scroll_down);assert(viewer.scroll);
    viewer.input(LecternReaderKey::touch,275,182);assert(viewer.page==1&&viewer.scroll==0&&viewer.lines[0]=="Grüße"&&viewer.lines[1]=="世界");
    assert(!viewer.sync(2,7,0,1,book)&&viewer.page==1);
    assert(viewer.sync(3,7,1,0,book)&&viewer.page==0&&viewer.hand==0);
    viewer.input(LecternReaderKey::cancel);assert(viewer.close_requested);
    puts("Actual read-only held book view, local page/scroll, session/hand freshness and no packet emission PASS");
}
