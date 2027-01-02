#pragma once
#include "lectern_reader_ui.hpp"
#include <memory>
namespace mc {
// A held written book uses a local read-only page cursor. Unlike lecterns,
// page turns are not sent to the server and never change inventory.
struct HandBookReaderUi {
    static constexpr size_t visible_lines=15;
    uint64_t revision=0,connection=0,world=0;
    uint8_t hand=0;
    bool visible=false,close_requested=false;
    std::shared_ptr<const BookContent> book;
    size_t page=0,scroll=0;
    std::vector<std::string> lines;
    void close(){*this={};}
    void rebuild(){
        lines.clear();scroll=0;
        if(book&&page<book->pages.size())lines=book_page_lines(book->pages[page]);
    }
    bool sync(uint64_t rev,uint64_t conn,uint64_t dim,uint8_t source_hand,std::shared_ptr<const BookContent> content){
        // Initial admitted world generation is 0; connection is the validity sentinel.
        if(!rev||!conn||source_hand>1){close();return false;}
        if(content&&!content->bounded())content.reset();
        const bool same=book==content||(book&&content&&*book==*content);
        if(visible&&revision==rev&&connection==conn&&world==dim&&hand==source_hand&&same)return false;
        close();visible=true;revision=rev;connection=conn;world=dim;hand=source_hand;book=std::move(content);rebuild();return true;
    }
    void move_page(int delta){
        if(!book||book->pages.empty())return;
        const size_t next=size_t(std::clamp(int(page)+delta,0,int(book->pages.size())-1));
        if(next!=page){page=next;rebuild();}
    }
    void move_scroll(int delta){scroll=size_t(std::clamp(int(scroll)+delta,0,int(lines.size()>visible_lines?lines.size()-visible_lines:0)));}
    void input(LecternReaderKey key,int x=-1,int y=-1){
        if(!visible)return;
        if(key==LecternReaderKey::cancel||(key==LecternReaderKey::touch&&y>=204)){close_requested=true;return;}
        if(key==LecternReaderKey::left)move_page(-1);
        else if(key==LecternReaderKey::right)move_page(1);
        else if(key==LecternReaderKey::up)move_scroll(-1);
        else if(key==LecternReaderKey::down)move_scroll(1);
        else if(key==LecternReaderKey::scroll_up)move_scroll(-int(visible_lines));
        else if(key==LecternReaderKey::scroll_down)move_scroll(int(visible_lines));
        else if(key==LecternReaderKey::touch&&y>=174&&y<200){
            switch(std::clamp(x/80,0,3)){
            case 0:move_scroll(-int(visible_lines));break;case 1:move_scroll(int(visible_lines));break;
            case 2:move_page(-1);break;case 3:move_page(1);break;
            }
        }
    }
};
}
