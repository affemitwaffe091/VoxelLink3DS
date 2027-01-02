#pragma once
#include "lectern_reader_ui.hpp"
#include "gameplay_ui.hpp"
#include "book_edit_text.hpp"
namespace mc {
inline bool observed_writable_book(const ItemStack& item,bool known,bool predicted){
    return known&&!predicted&&item.count==1&&item.hashable()&&item.book&&item.book->editable&&!item.book->written&&!item.book->truncated&&item.book_hash_known&&item.book->bounded();
}
// Protocol slot 0..8 or 40/offhand. Work only with actual observed item data.
inline bool book_editor_stack(const Gameplay& game,int32_t slot,ItemStack& item){
    if(slot>=0&&slot<9){bool projected=false;const bool known=game.hotbar_item(size_t(slot),item,projected);return observed_writable_book(item,known,projected);}
    if(slot==40){
        if(game.container_id()==0&&game.container_known()&&game.slot_count()==46){item=game.slots()[45];return observed_writable_book(item,true,game.slot_predicted(45));}
        if(game.player_inventory_slot_known(45)){item=game.player_inventory()[45];return observed_writable_book(item,true,false);}
    }
    return false;
}
inline bool current_book_editor_stack(const Gameplay& game,int32_t& slot,ItemStack& item){
    slot=game.selected_slot();if(book_editor_stack(game,slot,item))return true;
    slot=40;return book_editor_stack(game,slot,item);
}
enum class BookEditorKey {none,up,down,left,right,edit,add,remove,save,sign,cancel,erase_character,newline,touch};
enum class BookEditorChoice {none,save,sign,cancel};
struct BookEditorUi {
    static constexpr size_t visible_lines=15;
    uint64_t connection=0,world=0;int32_t slot=-1;uint32_t expected_hash=0;
    bool visible=false,confirm=false,signing=false,title_edit=false;
    size_t page=0,scroll=0;
    std::shared_ptr<const BookContent> original;
    ItemStack original_item{};
    std::vector<std::string> pages,lines;
    std::string title,note;
    TouchKeyboard keyboard;
    BookEditorChoice choice=BookEditorChoice::none;
    void close(){*this={};}
    void rebuild(){scroll=0;lines=page<pages.size()?book_page_lines(pages[page]):std::vector<std::string>{""};}
    bool open(int32_t source,const ItemStack& item,uint64_t conn,uint64_t dim){
        // Initial admitted world generation is 0; connection is the validity sentinel.
        if(!conn||!observed_writable_book(item,true,false)||(source!=40&&(source<0||source>8)))return false;
        close();visible=true;slot=source;connection=conn;world=dim;expected_hash=item.book_hash;original_item=item;original=item.book;pages=original->pages;rebuild();return true;
    }
    bool valid(const Gameplay& game,uint64_t conn,uint64_t dim)const{
        ItemStack current;
        return visible&&conn==connection&&dim==world&&!game.dead()&&!game.book_edit_pending()&&!game.book_edit_timed_out()&&
            book_editor_stack(game,slot,current)&&current.book_hash==expected_hash&&original&&observed_stack_equal(current,original_item);
    }
    bool changed()const{return original&&pages!=original->pages;}
    bool can_save()const{return visible&&changed()&&valid_book_edit(pages,{});}
    bool can_sign()const{return visible&&valid_book_edit(pages,{})&&!pages.empty();}
    void move_page(int delta){const size_t next=size_t(std::clamp(int(page)+delta,0,int(pages.empty()?0:pages.size()-1)));if(next!=page){page=next;rebuild();}}
    void move_scroll(int delta){scroll=size_t(std::clamp(int(scroll)+delta,0,int(lines.size()>visible_lines?lines.size()-visible_lines:0)));}
    void add_page(){if(pages.size()>=100){note="100 page limit";return;}
        const size_t next=pages.empty()?0:page+1;pages.insert(pages.begin()+next,std::string{});page=next;rebuild();note="Page added to draft";}
    void remove_page(){if(pages.empty())return;pages.erase(pages.begin()+page);if(page&&page>=pages.size())--page;rebuild();note="Page removed from draft";}
    void input(BookEditorKey key,int x=-1,int y=-1){
        if(!visible||choice!=BookEditorChoice::none)return;
        if(keyboard.state()==KeyboardState::editing){
            if(key==BookEditorKey::touch)keyboard.touch(x,y);
            else if(key==BookEditorKey::save)keyboard.accept();
            else if(key==BookEditorKey::cancel)keyboard.cancel();
            else if(key==BookEditorKey::erase_character)keyboard.backspace();
            else if(key==BookEditorKey::newline)keyboard.newline();
            else if(key==BookEditorKey::left)keyboard.move_caret(-1);
            else if(key==BookEditorKey::right)keyboard.move_caret(1);
            if(keyboard.state()==KeyboardState::accepted){
                auto text=keyboard.text();keyboard.close();
                if(title_edit){title_edit=false;if(!text.empty()&&valid_book_edit(pages,text)){title=std::move(text);signing=true;confirm=true;}else note="Enter a valid title";}
                else{auto next=pages;if(next.empty())next.emplace_back();next[page]=std::move(text);
                    if(valid_book_edit(next,{})){pages=std::move(next);rebuild();note="Draft page updated";}else note="Book exceeds bounded size; page retained";}
            }else if(keyboard.state()==KeyboardState::cancelled){keyboard.close();title_edit=false;}
            return;
        }
        if(confirm&&key==BookEditorKey::touch&&y>=208)key=x<154?BookEditorKey::cancel:BookEditorKey::save;
        else if(key==BookEditorKey::touch){
            if(y>=208)key=x<106?BookEditorKey::cancel:x<213?BookEditorKey::save:BookEditorKey::sign;
            else if(y>=182&&y<206){if(x<80)key=BookEditorKey::left;else if(x<160)key=BookEditorKey::right;else if(x<240)key=BookEditorKey::add;else key=BookEditorKey::remove;}
            else if(y>=156&&y<180){if(x<80)key=BookEditorKey::up;else if(x<160)key=BookEditorKey::down;else key=BookEditorKey::edit;}
        }
        if(confirm){
            if(key==BookEditorKey::cancel){confirm=false;return;}
            if(key==BookEditorKey::save&&((signing&&!title.empty()&&valid_book_edit(pages,title))||(!signing&&can_save())))
                choice=signing?BookEditorChoice::sign:BookEditorChoice::save;
            return;
        }
        if(key==BookEditorKey::cancel)choice=BookEditorChoice::cancel;
        else if(key==BookEditorKey::left)move_page(-1);
        else if(key==BookEditorKey::right)move_page(1);
        else if(key==BookEditorKey::up)move_scroll(-int(visible_lines));
        else if(key==BookEditorKey::down)move_scroll(int(visible_lines));
        else if(key==BookEditorKey::add)add_page();
        else if(key==BookEditorKey::remove)remove_page();
        else if(key==BookEditorKey::edit){if(!keyboard.open(KeyboardPurpose::book_page,pages.empty()?std::string{}:pages[page]))note="Page cannot be safely edited";}
        else if(key==BookEditorKey::save){if(can_save()){signing=false;confirm=true;}else note="No supported draft changes";}
        else if(key==BookEditorKey::sign){if(can_sign()&&keyboard.open(KeyboardPurpose::book_title,title))title_edit=true;else note="Add a valid page before signing";}
    }
};
}
