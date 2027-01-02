#include "inventory_modal_controller.hpp"
#include "launcher.hpp"
namespace mc {
using K=InventoryModalKey;
using M=InventoryModalKind;
bool InventoryModalController::valid(const Gameplay& game,uint64_t connection,uint64_t world)const{
    if(!visible()||connection_!=connection||world_!=world||window_!=game.container_id()||game.dead())return false;
    if(kind_==M::creative)return creative_.valid(game,connection,world);
    if(kind_==M::lectern)return game.lectern_container();
    if(kind_==M::workstation)return workstation_.valid(game,connection,world);
    return game.container_id()==0||game.table_container()||(kind_==M::server_recipes&&game.furnace_container());
}
void InventoryModalController::close(){
    kind_=M::none;viewed_intent_=UINT32_MAX;book_.close();guide_.visible=false;guide_.search.close();creative_.visible=false;creative_.search.close();workstation_.close();lectern_.close();
}
bool InventoryModalController::open_if_requested(const Gameplay& game,InventoryModalInput in,uint64_t conn,uint64_t world,size_t item_count,GuideItemName naming){
    if(visible()||!conn)return false;
    const bool tap=in.key==K::touch;
    const bool guide_button=tap&&in.x>=9&&in.x<119&&in.y>=216&&in.y<236;
    const bool station_button=tap&&(game.beacon_container()?in.x>=185&&in.x<310&&in.y>=30&&in.y<65:
        game.loom_container()?in.x>=10&&in.x<150&&in.y>=67&&in.y<88:
        game.stonecutter_container()&&in.x>=10&&in.x<94&&in.y>=24&&in.y<54);
    if(game.lectern_container()&&lectern_.open(game))kind_=M::lectern;
    else if((game.beacon_container()||game.loom_container()||game.stonecutter_container())&&(in.key==K::select||station_button)&&workstation_.open(game,conn,world))kind_=M::workstation;
    else if(game.container_id()==0&&game.creative_mode()&&(in.key==K::select||guide_button)&&creative_.open(game,conn,world,item_count,naming))kind_=M::creative;
    else if((in.key==K::select||guide_button)&&(game.server_recipe_count()||game.ghost_recipe())&&book_.open(game,naming))kind_=M::server_recipes;
    else if((game.container_id()==0||game.table_container())&&(in.key==K::select||guide_button)&&guide_.open(game,game.table_container(),naming))kind_=M::manual_recipes;
    if(!visible())return false;
    connection_=conn;world_=world;window_=game.container_id();submitted_=false;close_requested_=false;return true;
}
namespace {
void keyboard_input(TouchKeyboard& kb,InventoryModalInput in){
    if(in.key==K::cancel)kb.cancel();
    else if(in.key==K::touch)kb.touch(in.x,in.y);
    else if(in.key==K::accept)kb.accept();
    else if(in.key==K::alternate)kb.backspace();
    else if(in.key==K::left)kb.move_caret(-1);
    else if(in.key==K::right)kb.move_caret(1);
}
}
void InventoryModalController::step(Gameplay& game,InventoryModalInput in,uint64_t conn,uint64_t world,size_t item_count,GuideItemName naming){
    if(!valid(game,conn,world)){close();return;}
    if(kind_==M::lectern){
        LecternReaderKey key=LecternReaderKey::none;
        switch(in.key){case K::up:key=LecternReaderKey::up;break;case K::down:key=LecternReaderKey::down;break;
        case K::left:key=LecternReaderKey::left;break;case K::right:key=LecternReaderKey::right;break;
        case K::accept:key=LecternReaderKey::accept;break;case K::cancel:key=LecternReaderKey::cancel;break;
        case K::left_shoulder:key=LecternReaderKey::scroll_up;break;case K::right_shoulder:key=LecternReaderKey::scroll_down;break;
        case K::touch:key=LecternReaderKey::touch;break;default:break;}
        lectern_.input(game,key,in.x,in.y);
        if(!lectern_.visible){submitted_=lectern_.submitted;close_requested_=lectern_.close_requested;close();}
    }else if(kind_==M::workstation){
        WorkstationChoiceKey key=WorkstationChoiceKey::none;
        switch(in.key){
        case K::up:key=WorkstationChoiceKey::up;break;case K::down:key=WorkstationChoiceKey::down;break;
        case K::left:key=WorkstationChoiceKey::left;break;case K::right:key=WorkstationChoiceKey::right;break;
        case K::accept:key=WorkstationChoiceKey::accept;break;case K::cancel:key=WorkstationChoiceKey::cancel;break;
        case K::touch:key=WorkstationChoiceKey::touch;break;default:break;
        }
        workstation_.input(game,key,in.x,in.y);
        if(!workstation_.visible){submitted_=workstation_.submitted;close();}
    }else if(kind_==M::creative){
        if(creative_.search.state()==KeyboardState::editing){
            keyboard_input(creative_.search,in);
            if(creative_.search.state()==KeyboardState::accepted){
                creative_.filter=creative_.search.text();creative_.search.close();creative_.rebuild(game,item_count,naming);
            }else if(creative_.search.state()==KeyboardState::cancelled)creative_.search.close();
        }else if(in.key==K::cancel)creative_.back();
        else{
            auto action=CreativeCatalogUi::Tap::none;
            if(in.key==K::touch)action=creative_.touch(in.x,in.y);
            else if(in.key==K::accept)action=creative_.confirm?CreativeCatalogUi::Tap::apply:CreativeCatalogUi::Tap::prepare;
            else if(!creative_.confirm){
                if(in.key==K::up)creative_.move(-1);
                else if(in.key==K::down)creative_.move(1);
                else if(in.key==K::left)creative_.move(-int(CreativeCatalogUi::page_size));
                else if(in.key==K::right)creative_.move(int(CreativeCatalogUi::page_size));
                else if(in.key==K::left_shoulder)creative_.slot(-1);
                else if(in.key==K::right_shoulder)creative_.slot(1);
                else if(in.key==K::alternate)creative_.toggle_count();
                else if(in.key==K::search)creative_.search.open(KeyboardPurpose::search,creative_.filter);
            }
            if(action==CreativeCatalogUi::Tap::prepare)creative_.prepare(game);
            else if(action==CreativeCatalogUi::Tap::apply)creative_.apply(game,conn,world);
        }
        if(!creative_.visible)close();
    }else if(kind_==M::server_recipes){
        if(!book_.sync(game,naming)){close();return;}
        if(book_.search.state()==KeyboardState::editing){
            keyboard_input(book_.search,in);
            if(book_.search.state()==KeyboardState::accepted){
                book_.filter=book_.search.text();book_.search.close();book_.rebuild(game,naming);
            }else if(book_.search.state()==KeyboardState::cancelled)book_.search.close();
        }else{
            const bool can_view=!book_.confirm&&!book_.ghost_view;
            const bool row_selected=can_view&&in.key==K::touch&&in.x<155&&in.y>=32&&in.y<157&&book_.base()+size_t(in.y-32)/25<book_.rows.size();
            const size_t selection_before=book_.selected;
            auto action=RecipeBookUi::Tap::none;
            if(in.key==K::touch)action=book_.touch(game,in.x,in.y);
            else if(book_.confirm){
                if(in.key==K::accept)action=RecipeBookUi::Tap::confirm;
                else if(in.key==K::cancel)action=RecipeBookUi::Tap::cancel_confirm;
            }else if(book_.ghost_view){
                if(in.key==K::cancel)action=RecipeBookUi::Tap::close;
                else if(in.key==K::alternate||in.key==K::accept||in.key==K::left_shoulder)action=RecipeBookUi::Tap::show_list;
            }else{
                if(in.key==K::cancel)action=RecipeBookUi::Tap::close;
                else if(in.key==K::accept)action=RecipeBookUi::Tap::fill_one;
                else if(in.key==K::right_shoulder)action=RecipeBookUi::Tap::fill_max;
                else if(in.key==K::alternate&&book_.allows_manual(game))action=RecipeBookUi::Tap::manual;
                else if(in.key==K::search)book_.search.open(KeyboardPurpose::search,book_.filter);
                else if(in.key==K::left_shoulder&&game.ghost_recipe())action=RecipeBookUi::Tap::show_ghost;
                else if(in.key==K::up)book_.move(-1);
                else if(in.key==K::down)book_.move(1);
                else if(in.key==K::left)book_.move(-int(RecipeBookUi::page_size));
                else if(in.key==K::right)book_.move(int(RecipeBookUi::page_size));
            }
            if(can_view&&!book_.ghost_view&&(row_selected||book_.selected!=selection_before||action==RecipeBookUi::Tap::fill_one||action==RecipeBookUi::Tap::fill_max))
                if(const auto* chosen=book_.current(game);chosen&&book_.highlighted(*chosen))viewed_intent_=chosen->id;
            if(action==RecipeBookUi::Tap::manual&&guide_.open(game,game.table_container(),naming)){book_.close();kind_=M::manual_recipes;}
            else if(action==RecipeBookUi::Tap::close)book_.close();
            else if(action==RecipeBookUi::Tap::cancel_confirm){book_.confirm=false;book_.note.clear();}
            else if(action==RecipeBookUi::Tap::fill_one)book_.review(game,false);
            else if(action==RecipeBookUi::Tap::fill_max)book_.review(game,true);
            else if(action==RecipeBookUi::Tap::confirm)book_.submit(game);
            else if(action==RecipeBookUi::Tap::show_ghost)book_.show_ghost(game);
            else if(action==RecipeBookUi::Tap::show_list)book_.show_list();
        }
        if(kind_==M::server_recipes&&!book_.visible){submitted_=book_.submitted;close();}
    }else if(kind_==M::manual_recipes){
        if(guide_.search.state()==KeyboardState::editing){
            keyboard_input(guide_.search,in);
            if(guide_.search.state()==KeyboardState::accepted){
                guide_.filter=guide_.search.text();guide_.search.close();guide_.rebuild(game,naming);
            }else if(guide_.search.state()==KeyboardState::cancelled)guide_.search.close();
        }else if(game.server_recipe_count()&&(in.key==K::alternate||(in.key==K::touch&&in.y>=211&&in.x>=162))&&book_.open(game,naming)){
            guide_.visible=false;kind_=M::server_recipes;return;
        }else if(in.key==K::cancel)guide_.visible=false;
        else{
            if(in.key==K::touch)guide_.touch(game,in.x,in.y);
            else if(in.key==K::up)guide_.move(-1);else if(in.key==K::down)guide_.move(1);
            else if(in.key==K::left)guide_.move(-int(RecipeGuideUi::page_size));
            else if(in.key==K::right)guide_.move(int(RecipeGuideUi::page_size));
            else if(in.key==K::search)guide_.search.open(KeyboardPurpose::search,guide_.filter);
        }
        if(!guide_.visible)close();
    }
}
void InventoryModalController::draw(uint16_t* fb,const Gameplay& game,const ControlLayout& layout,Icon icon,void* context)const{
    if(kind_==M::lectern)draw_lectern_reader(fb,game,lectern_,layout);
    else if(kind_==M::server_recipes)draw_recipe_book(fb,game,book_,layout,icon,context);
    else if(kind_==M::manual_recipes)draw_recipe_guide(fb,game,guide_,layout,icon,context);
    else if(kind_==M::creative)draw_creative_catalog(fb,game,creative_,layout,icon,context);
    else if(kind_==M::workstation)draw_workstation_choice(fb,game,workstation_,layout,icon,context);
}
}
