#pragma once
#include "gameplay.hpp"
#include "ui_text.hpp"
#include <algorithm>
namespace mc {
// Preserve line breaks and scalar boundaries. Rendering is read-only and
// never interprets book text as URL, command, or clickable action.
inline std::vector<std::string> book_page_lines(std::string_view text,size_t columns=43){
    columns=std::clamp<size_t>(columns,1,80);std::vector<std::string> out;std::string line;size_t glyphs=0;
    for(size_t p=0;p<text.size();){
        const auto start=p;auto cp=ui_next(text,p);
        if(cp=='\r'&&p<text.size()&&text[p]=='\n')continue;
        if(cp=='\n'||cp=='\r'){out.push_back(std::move(line));line={};glyphs=0;continue;}
        if(glyphs==columns){out.push_back(std::move(line));line={};glyphs=0;}
        if(!ui_visible_scalar(cp)||cp=='?')line+='?';else line.append(text.substr(start,p-start));
        ++glyphs;
    }
    out.push_back(std::move(line));return out;
}
enum class LecternReaderKey {none,up,down,left,right,accept,cancel,scroll_up,scroll_down,touch};
struct LecternReaderUi {
    static constexpr size_t visible_lines=15;
    bool visible=false,confirm=false,close_requested=false,submitted=false,waiting_page=false,waiting_take=false;
    uint32_t revision=UINT32_MAX,review_revision=UINT32_MAX;
    int32_t page=-1;
    size_t scroll=0;
    std::vector<std::string> lines;
    std::string note;
    void close(){visible=false;confirm=false;}
    bool open(const Gameplay& game){
        if(!game.lectern_container())return false;
        *this={};visible=true;sync(game);return true;
    }
    bool sync(const Gameplay& game){
        if(!visible||!game.lectern_container()||game.dead()){close();return false;}
        const uint32_t current=game.lectern_book_revision();const auto index=game.lectern_page();
        if(waiting_page&&!game.lectern_page_pending()){waiting_page=false;if(index==page)note="No new page received";else note.clear();}
        if(waiting_take&&!game.lectern_take_pending()){waiting_take=false;if(current==revision)note="No book removal received";else note.clear();}
        if(current!=revision||index!=page){
            if(current!=revision&&confirm){confirm=false;note="Book changed; review again";}
            revision=current;page=index;scroll=0;lines.clear();
            if(const auto* book=game.lectern_book();book&&page>=0&&size_t(page)<book->pages.size())
                lines=book_page_lines(book->pages[size_t(page)]);
        }
        scroll=std::min(scroll,lines.size()>visible_lines?lines.size()-visible_lines:0);return true;
    }
    bool can_take(const Gameplay& game)const{return visible&&game.lectern_container()&&game.lectern_book()&&!game.lectern_take_pending();}
    bool can_page(const Gameplay& game,int delta)const{
        const auto* book=game.lectern_book();
        return visible&&!confirm&&book&&page>=0&&!game.lectern_page_pending()&&!game.lectern_take_pending()&&
            int64_t(page)+delta>=0&&uint64_t(int64_t(page)+delta)<book->pages.size();
    }
    void move_scroll(int delta){
        if(lines.empty())return;
        scroll=size_t(std::clamp(int(scroll)+delta,0,int(lines.size()>visible_lines?lines.size()-visible_lines:0)));
    }
    void request_page(Gameplay& game,int delta){
        if(!can_page(game,delta))return;
        waiting_page=game.request_lectern_page(size_t(page+delta));note=waiting_page?"Page requested; waiting for server":"Page request refused";
    }
    void input(Gameplay& game,LecternReaderKey key,int x=-1,int y=-1){
        if(!sync(game))return;
        if(confirm){
            if(key==LecternReaderKey::cancel||(key==LecternReaderKey::touch&&y>=204&&x<154)){confirm=false;return;}
            if(key==LecternReaderKey::accept||(key==LecternReaderKey::touch&&y>=204&&x>=154)){
                confirm=false;
                if(review_revision!=game.lectern_book_revision()||!can_take(game)){note="Book changed; review again";return;}
                submitted=game.request_lectern_take();waiting_take=submitted;note=submitted?"Take requested; waiting for server":"Take request refused";
            }
            return;
        }
        if(key==LecternReaderKey::cancel||(key==LecternReaderKey::touch&&y>=204&&x<154)){close_requested=true;close();return;}
        if(key==LecternReaderKey::accept||(key==LecternReaderKey::touch&&y>=204&&x>=154)){
            if(can_take(game)){review_revision=revision;confirm=true;}return;
        }
        if(key==LecternReaderKey::left)request_page(game,-1);
        else if(key==LecternReaderKey::right)request_page(game,1);
        else if(key==LecternReaderKey::up)move_scroll(-1);
        else if(key==LecternReaderKey::down)move_scroll(1);
        else if(key==LecternReaderKey::scroll_up)move_scroll(-int(visible_lines));
        else if(key==LecternReaderKey::scroll_down)move_scroll(int(visible_lines));
        else if(key==LecternReaderKey::touch&&y>=174&&y<200){
            switch(std::clamp(x/80,0,3)){
            case 0:move_scroll(-int(visible_lines));break;case 1:move_scroll(int(visible_lines));break;
            case 2:request_page(game,-1);break;case 3:request_page(game,1);break;
            }
        }
        // Actual server page or slot updates are applied only in sync().
    }
};
}
