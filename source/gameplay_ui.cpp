#include "gameplay_ui.hpp"
#include "ui_text.hpp"
#include "book_edit_text.hpp"
#include "inventory_layout.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
namespace mc {
namespace {
bool valid_profile(const InputProfile&p){
    return p.deadzone<=80&&std::isfinite(p.yaw_rate)&&p.yaw_rate>=15&&p.yaw_rate<=360&&
           std::isfinite(p.pitch_rate)&&p.pitch_rate>=15&&p.pitch_rate<=360&&p.layout.valid();
}
float axis(int n,unsigned dead){
    n=std::clamp(n,-156,156);
    int magnitude=std::abs(n);if(magnitude<=int(dead))return 0;
    return (n<0?-1.f:1.f)*float(magnitude-int(dead))/float(156-dead);
}
}
bool parse_input_profile(const std::string&text,InputProfile&output){
    if(text.size()>384||text.find('\0')!=std::string::npos)return false;
    InputProfile p;int invert=0,swap=0;std::string version,extra;
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    if(!(input>>version>>p.deadzone>>p.yaw_rate>>p.pitch_rate>>invert>>swap)||
        (version!="VLINPUT1"&&version!="VLINPUT2"&&version!="VLINPUT3")||
        (invert!=0&&invert!=1)||(swap!=0&&swap!=1))return false;
    p.invert_y=invert!=0;p.swap_jump_sneak=swap!=0;
    if(version=="VLINPUT2"||version=="VLINPUT3"){
        int sprint=0,sneak=0,lang=0;
        if(!(input>>sprint>>sneak>>lang)||sprint<0||sprint>1||sneak<0||sneak>1||lang<0||lang>1)return false;
        p.layout.sprint_toggle=sprint;p.layout.sneak_toggle=sneak;p.layout.german=lang;
        for(auto& b:p.layout.bindings){unsigned v;if(!(input>>v)||v>=p.layout.bindings.size())return false;b=uint8_t(v);}
        for(auto& r:p.layout.touch)if(!(input>>r.x>>r.y>>r.w>>r.h)||r.w<0||r.w>320||r.h<0||r.h>120)return false;
        if(version=="VLINPUT3")for(auto& usage:p.layout.extension_shortcuts){unsigned v;if(!(input>>v)||v<4||v>231)return false;usage=uint16_t(v);}
    }
    if((input>>extra)||!valid_profile(p))return false;
    output=p;return true;
}
std::string serialize_input_profile(const InputProfile&p){
    if(!valid_profile(p))return {};
    std::ostringstream s;s.imbue(std::locale::classic());s.precision(9);
    s<<"VLINPUT3 "<<p.deadzone<<' '<<p.yaw_rate<<' '<<p.pitch_rate<<' '<<int(p.invert_y)<<' '<<int(p.swap_jump_sneak)
        <<' '<<int(p.layout.sprint_toggle)<<' '<<int(p.layout.sneak_toggle)<<' '<<int(p.layout.german);
    for(auto b:p.layout.bindings)s<<' '<<unsigned(b);
    for(auto r:p.layout.touch)s<<' '<<r.x<<' '<<r.y<<' '<<r.w<<' '<<r.h;
    for(auto usage:p.layout.extension_shortcuts)s<<' '<<usage;
    s<<'\n';return s.str();
}
Input normalize_device_input(const DeviceInput&d,const InputProfile&profile,double sec){
    InputProfile p=valid_profile(profile)?profile:InputProfile{};
    const float dt=std::isfinite(sec)?float(std::clamp(sec,0.,.25)):0;
    Input out{};out.forward=axis(d.circle_y,p.deadzone);out.strafe=axis(d.circle_x,p.deadzone);
    float lx=axis(d.look_x,p.deadzone);
    float ly=-axis(d.look_y,p.deadzone);
    out.yaw_delta=lx*p.yaw_rate*dt;out.pitch_delta=ly*p.pitch_rate*dt*(p.invert_y?-1.f:1.f);
    out.jump=p.swap_jump_sneak?d.a:d.b;out.sneak=p.swap_jump_sneak?d.b:d.a;return out;
}
void inventory_view_into(const Gameplay&g,bool open,size_t page,InventoryView& view){
    view=InventoryView{};
    const bool player_window=g.container_id()==0&&g.slot_count()==46&&g.container_known();
    const ItemStack* items=player_window?g.slots():g.player_inventory().data();
    const auto add=[&](int x,int y,int w,int h,int index,UiCellKind kind,bool active,bool selected){
        auto& c=view.cells[view.count++];
        bool seen=(player_window&&(index!=0||g.crafting_result_known()||g.slot_predicted(0)))||g.player_inventory_slot_known(size_t(index));
        ItemStack item=seen?items[index]:ItemStack{};bool predicted=player_window&&g.slot_predicted(size_t(index));
        if(index>=36&&index<=44)seen=g.hotbar_item(size_t(index-36),item,predicted);
        const bool direct=open&&seen&&(g.server_directed_actionable(index,0,0)||g.server_directed_actionable(index,1,0));
        c={x,y,w,h,index,kind,item,seen,active||direct,selected,predicted,seen?g.item_max_damage(item):0};
    };
    if(open){
        view.server_recipes_available=g.server_recipe_count()>0;
        view.server_directed_pending=g.server_directed_pending();view.server_directed_timeout=g.server_directed_timed_out();
        view.server_recipe_pending=g.recipe_place_pending();
        view.server_recipe_timeout=g.recipe_place_timed_out();
        view.server_recipe_ghost=g.ghost_recipe()!=nullptr;
    }
    if(open&&g.container_id()>0){
        view.remote_menu=true;
        const size_t count=g.slot_count();view.pages=inventory_page_count(g);
        view.page=std::min(page,view.pages-1);
        if(g.ordinary_container()){view.storage_slots=count-36;view.chest_rows=std::max(size_t(1),view.storage_slots/9);}
        view.station=workstation(g);
        if(view.station==Workstation::mount){view.mount_columns=g.mount_columns();view.mount_kind=g.mount_kind();view.mount_entity=g.mount_entity();}
        view.guide_available=view.server_recipe_ghost||view.server_recipes_available||(g.table_container()&&g.recipe_guide_count(true)>0);
        if(view.station==Workstation::merchant){
            view.trade_count=g.merchant_offer_count();view.trade_index=g.trade_browse_index();
            view.trade_known=g.merchant_offer(view.trade_index,view.trade);view.trade_selected=g.selected_trade();
        }
        if(view.station==Workstation::enchanting)for(size_t i=0;i<3;++i){
            auto& e=view.enchant_choices[i];e.known=g.enchant_option(i,e.cost,e.clue,e.level);
            if(e.known&&g.enchantment_name(uint32_t(e.clue),e.clue_name)){
                auto colon=e.clue_name.find(':');if(colon!=std::string::npos)e.clue_name.erase(0,colon+1);
                std::replace(e.clue_name.begin(),e.clue_name.end(),'_',' ');
            }
        }
        if(view.station==Workstation::cartography)view.cartography_clone_ready=g.can_take_cartography_result();
        if(view.station==Workstation::beacon){
            view.beacon_known=g.beacon_state(view.beacon_level,view.beacon_primary,view.beacon_secondary);view.beacon_pending=g.beacon_pending();
        }
        if(view.station==Workstation::loom)view.loom_pattern_count=g.loom_option_count();
        if(view.station==Workstation::furnace){
            view.cook_known=g.menu_property(2,view.cook_progress)&&g.menu_property(3,view.cook_total)&&view.cook_total>0&&view.cook_progress>=0;
            view.fuel_known=g.menu_property(0,view.fuel_progress)&&g.menu_property(1,view.fuel_total)&&view.fuel_total>0&&view.fuel_progress>=0;
        }
        const bool full=g.ordinary_container()||view.station!=Workstation::none;
        const size_t first=full?0:view.page*36;
        const size_t end=full?count:std::min(count,first+36);
        for(size_t i=first;i<end;++i){
            const auto rect=menu_slot_rect(g,i,view.page);
            auto& c=view.cells[view.count++];
            bool known=g.container_known()&&(!g.table_container()||i!=0||g.crafting_result_known()||g.slot_predicted(0));
            c={rect.x,rect.y,rect.w,rect.h,int(i),full&&i>=count-9?UiCellKind::hotbar:workstation_result_slot(view.station,i)?UiCellKind::craft_output:view.station==Workstation::crafting&&i>0&&i<10?UiCellKind::craft_input:UiCellKind::inventory,
               known?g.slots()[i]:ItemStack{},known,g.menu_slot_actionable(i)||(known&&(g.server_directed_actionable(int32_t(i),0,0)||g.server_directed_actionable(int32_t(i),1,0))),false,g.slot_predicted(i),known?g.item_max_damage(g.slots()[i]):0};
        }
        view.cursor=g.cursor();view.cursor_known=g.container_known();view.cursor_predicted=g.cursor_predicted();view.cursor_durability_max=view.cursor_known?g.item_max_damage(view.cursor):0;return;
    }
    if(open){
        view.creative_available=g.container_id()==0&&g.creative_mode();
        view.guide_available=view.server_recipe_ghost||view.server_recipes_available||g.recipe_guide_count(false)>0;
        // Current click protocol permits ordinary unrestricted player slots only.
        // A 2x2 crafting preview displays actual server-owned input and output slots
        // without predicting recipes, changing cursor, or emitting craft packets.
        auto put=[&](int i,UiCellKind kind,bool active,bool selected=false){
            auto r=player_slot_rect(i);add(r.x,r.y,r.w,r.h,i,kind,active,selected);
        };
        for(int i=9;i<=44;++i)put(i,i>=36?UiCellKind::hotbar:UiCellKind::inventory,player_window,i==36+g.selected_slot());
        view.crafting_preview=true;
        for(int i=1;i<=4;++i)put(i,UiCellKind::craft_input,player_window);
        put(0,UiCellKind::craft_output,g.can_take_crafting_result());
        for(int i=5;i<=8;++i)put(i,UiCellKind::inventory,player_window&&g.menu_slot_actionable(i));
        put(45,UiCellKind::inventory,player_window&&g.menu_slot_actionable(45));
        view.cursor=g.cursor();view.cursor_known=player_window;view.cursor_predicted=player_window&&g.cursor_predicted();view.cursor_durability_max=view.cursor_known?g.item_max_damage(view.cursor):0;
    }else{
        for(int i=0;i<9;++i)add(i*36,180,std::min(36,320-i*36),60,36+i,UiCellKind::hotbar,g.ready(),i==g.selected_slot());
    }
    return;
}
InventoryView inventory_view(const Gameplay& g,bool open,size_t page){InventoryView view;inventory_view_into(g,open,page,view);return view;}
int inventory_focus_move(const InventoryView& v,int index,int dx,int dy){
    if(!v.count)return 0;
    index=std::clamp(index,0,int(v.count)-1);
    if(!dx&&!dy)return index;
    const auto& base=v.cells[size_t(index)];
    int bx=base.x*2+base.w,by=base.y*2+base.h;
    int best=index,best_score=100000000;
    for(size_t i=0;i<v.count;++i){
        const auto& c=v.cells[i];int x=c.x*2+c.w-bx,y=c.y*2+c.h-by;
        int forward=dx?x*dx:y*dy,side=dx?y:x;
        if(forward<=0)continue;
        int score=forward*forward+4*side*side;
        if(score<best_score){best_score=score;best=int(i);}
    }
    return best;
}
std::string inventory_console(const Gameplay&g,bool open,size_t page){
    std::array<std::array<char,40>,29> grid{};
    for(auto& row:grid)row.fill(' ');
    auto put=[&](int row,int col,const std::string&s){
        if(row<0||row>=int(grid.size()))return;
        for(size_t i=0;i<s.size()&&col+int(i)<40;++i)if(col+int(i)>=0)grid[row][col+i]=s[i];
    };
    auto short_item=[](ItemStack item,bool known){
        if(!known)return std::string("?");
        if(!item.count)return std::string("-");
        if(!item.complete&&!item.component_flags&&!item.removed_flags&&!item.potion_present&&!item.extra_component_flags&&!item.extra_removed_flags&&!item.enchant_present&&!item.stored_enchant_present)return std::string("?");
        return item.item>9999?std::string("####"):std::to_string(item.item);
    };
    auto short_count=[](ItemStack item){return item.count>9999?std::string("####"):std::to_string(item.count);};
    auto view=inventory_view(g,open,page);
    if(open&&view.remote_menu){
        put(0,0,"SERVER CONTAINER "+std::to_string(g.container_id()));
        put(1,0,"Page "+std::to_string(view.page+1)+"/"+std::to_string(view.pages)+" / "+std::to_string(g.slot_count())+" slots");
        put(2,0,!g.container_known()?"Server changed: close and reopen":g.ordinary_container()?"Touch ordinary chest/player slots":g.furnace_container()?"Furnace: touch eligible slots":g.table_container()?"Craft 3x3: slot 0 server result":g.stonecutter_container()?"Stonecutter: select server recipe":g.brewing_container()?"Brewing: touch eligible slots":g.smithing_container()?"Smithing: verified upgrade result":g.anvil_container()?"Anvil: rename / simple repair":g.merchant_container()?"Trade: select actual server offer":g.enchanting_container()?"Enchant: touch explicit option":"Inspect only; unknown menu rules");
        if(g.enchanting_container()){
            put(0,0,"Enchant options (touch 1 / 2 / 3)");put(1,0,"Cost / clue ID / clue level");
            for(size_t i=0;i<3;++i){int32_t cost=0,clue=0,level=0;
                if(g.enchant_option(i,cost,clue,level))put(2,int(i*13),std::to_string(cost)+"/"+std::to_string(clue)+"/"+std::to_string(level));
                else put(2,int(i*13),"--");
            }
        }
        if(g.merchant_container()){
            auto total=g.merchant_offer_count();put(0,0,"< PREV    TRADE "+std::to_string(total?g.trade_browse_index()+1:0)+"/"+std::to_string(total)+"    NEXT >");
            MerchantOfferView browsing{};if(g.merchant_offer(g.trade_browse_index(),browsing)){
                put(1,0,"Cost "+std::to_string(browsing.offer.base_a.item)+"x"+std::to_string(browsing.adjusted_a)+
                    (browsing.offer.cost_b.count?" +"+std::to_string(browsing.offer.cost_b.item)+"x"+std::to_string(browsing.offer.cost_b.count):"")+
                    " ->"+std::to_string(browsing.offer.result.item)+"x"+std::to_string(browsing.offer.result.count));
                put(2,0,browsing.available?"Touch center to select offer":"Offer unavailable / unknown cost");
            }
            put(20,0,"Offers "+std::to_string(g.merchant_offer_count())+" / villager level "+std::to_string(g.merchant_status().level));
            MerchantOfferView offer{};if(g.selected_trade()>=0&&g.merchant_offer(size_t(g.selected_trade()),offer))
                put(21,0,"Cost "+std::to_string(offer.adjusted_a)+" / result "+std::to_string(offer.offer.result.item));
        }
        if(g.anvil_container()){
            int32_t cost=0;if(g.menu_property(0,cost))put(20,0,"Level cost: "+std::to_string(cost));
            if(g.container_known()&&(g.slots()[2].extra_component_flags&1))put(21,0,std::string(g.slots()[2].custom_name.data(),g.slots()[2].custom_name_length).substr(0,39));
        }
        if(g.brewing_container()){int32_t time=0,fuel=0;if(g.menu_property(0,time)&&g.menu_property(1,fuel))put(20,0,"Brew "+std::to_string(time)+" / fuel "+std::to_string(fuel));}
        if(g.stonecutter_container())put(20,0,"Server options: "+std::to_string(g.stonecut_option_count()));
        if(g.furnace_container()){
            int32_t cook=0,total=0;if(g.menu_property(2,cook)&&g.menu_property(3,total))put(20,0,"Cook "+std::to_string(cook)+"/"+std::to_string(total));
        }
        put(22,0,"ID/count; ? unknown; * local projection");
        put(23,0,view.cursor_known?std::string(view.cursor_predicted?"Cursor*: ":"Cursor: ")+short_item(view.cursor,true)+" x"+short_count(view.cursor):"Cursor unknown");
        put(24,0,"< PREV");put(24,30,"NEXT >");
        put(26,0,"R drag / L+R one / Y move / X swap");put(27,0,"D-pad move  B pick  A close  ZL/ZR page");
    }else if(open){
        if(view.crafting_preview){
            put(0,20,"CRAFT 2x2");
            put(1,20,"Touch inputs");
            put(2,20,g.can_take_crafting_result()?"Take verified result":"Result read-only");
            for(size_t i=0;i<view.count;++i){
                const auto& c=view.cells[i];
                if(c.kind==UiCellKind::craft_input||c.kind==UiCellKind::craft_output){
                    int row=c.y?2:0,col=c.x/8;
                    put(row,col,short_item(c.item,c.known));
                }
            }
        }else put(0,0,"Waiting for authoritative inventory");
        put(22,0,"ID/count; ? unknown; * local projection");
        put(23,0,view.cursor_known?std::string(view.cursor_predicted?"Cursor*: ":"Cursor: ")+short_item(view.cursor,true)+" x"+short_count(view.cursor):"Cursor unknown");
        put(25,0,"D-pad move / B pick / Y quick / A close");put(26,0,"R drag / L+R one / Y move / X swap");
    }else{
        put(20,0,"HOTBAR: L / R or touch");put(21,0,"Item ID / count");
    }
    for(size_t i=0;i<view.count;++i){
        const auto& c=view.cells[i];
        if(c.kind==UiCellKind::craft_input||c.kind==UiCellKind::craft_output)continue;
        int row=c.y/8+1,col=c.x/8;
        if(!open)row=23;
        put(row,col,short_item(c.item,c.known));
        if(c.known&&c.item.count)put(row+1,col,short_count(c.item));
        if(c.selected||c.predicted)put(row+2,col,c.selected&&c.predicted?"^*":c.predicted?"*":"^");
    }
    std::string result;result.reserve(29*41);
    // Trim whitespace at right so automatic console wrapping cannot add a line.
    for(size_t i=0;i<grid.size();++i){
        const auto& row=grid[i];size_t n=row.size();while(n&&row[n-1]==' ')--n;
        if(n==40)n=39;
        result.append(row.data(),n);
        if(i+1<grid.size())result+='\n';
    }
    return result;
}
const UiCell* touch_cell(const InventoryView&v,int x,int y){
    for(size_t i=0;i<v.count&&i<v.cells.size();++i){const auto& c=v.cells[i];
        if(x>=c.x&&x<c.x+c.w&&y>=c.y&&y<c.y+c.h)return &c;
    }return nullptr;
}
namespace {
constexpr int keyboard_top=80, row_height=24, key_width=32;
constexpr const char* normal_rows[]={"1234567890","qwertyuiop","asdfghjkl-","zxcvbnm.,/"};
constexpr const char* symbol_rows[]={"!@#$%^&*()","[]{}<>:;_+","=\\|?~`'\"-/",".,01234567"};
constexpr const char32_t* accent_rows[]={U"äöüßÄÖÜéèê",U"áàâåæçñóòô",U"íìîúùûøœëï",U"ÁÀÂÇÉÈÑÓÚØ"};
const char* key_row(bool symbols,int row){return symbols?symbol_rows[row]:normal_rows[row];}
size_t keyboard_limit(KeyboardPurpose purpose){return purpose==KeyboardPurpose::book_page?3072u:purpose==KeyboardPurpose::book_title?96u:purpose==KeyboardPurpose::sign_line?1152u:purpose==KeyboardPurpose::instance_name?28u:purpose==KeyboardPurpose::rename?150u:purpose==KeyboardPurpose::search?64u:purpose==KeyboardPurpose::chat?768u:260u;}
bool permitted(KeyboardPurpose purpose,char ch){
    unsigned c=static_cast<unsigned char>(ch);
    if(c<32||c>126)return false;
    if(purpose!=KeyboardPurpose::endpoint)return true;
    return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c==':'||c=='-'||c=='_'||c=='['||c==']';
}
bool keyboard_text_valid(KeyboardPurpose purpose,std::string_view text){
    if(text.size()>keyboard_limit(purpose))return false;
    if(purpose==KeyboardPurpose::book_page)return valid_book_page(text);
    if(purpose==KeyboardPurpose::rename)return valid_chat_utf8(text,50,true);
    if(purpose==KeyboardPurpose::chat)return valid_chat_utf8(text,256,true);
    if(purpose==KeyboardPurpose::book_title)return text.empty()||valid_chat_utf8(text,32);
    if(purpose!=KeyboardPurpose::chat&&purpose!=KeyboardPurpose::search&&purpose!=KeyboardPurpose::sign_line){
        for(char ch:text)if(!permitted(purpose,ch))return false;
        return true;
    }
    if(purpose==KeyboardPurpose::sign_line&&ui_utf16_units(text)>384)return false;
    for(size_t p=0;p<text.size();){
        const auto begin=p;const auto cp=ui_next(text,p);
        if(!ui_visible_scalar(cp)||cp==0xa7||(cp=='?'&&text[begin]!='?'))return false;
    }
    return true;
}
}
bool TouchKeyboard::open(KeyboardPurpose p,const std::string&initial){
    if(!keyboard_text_valid(p,initial))return false;
    purpose_=p;text_=initial;caret_.end(text_);state_=KeyboardState::editing;shift_=false;page_=0;++revision_;return true;
}
bool TouchKeyboard::replace_text(const std::string& s){
    if(state_!=KeyboardState::editing||!keyboard_text_valid(purpose_,s))return false;
    text_=s;caret_.end(text_);++revision_;return true;
}
std::string chat_history_console(const std::vector<std::string>& messages,size_t& offset){
    std::vector<std::string> lines;
    for(const auto& message:messages){
        const auto plain=ui_safe_line(message,1024);
        for(size_t p=0;p<plain.size();){
            const auto part=ui_prefix(std::string_view(plain).substr(p),39);
            if(part.empty())break;
            lines.emplace_back(part);p+=part.size();
        }
    }
    constexpr size_t page=22;
    offset=std::min(offset,lines.size()>page?lines.size()-page:0);
    size_t end=lines.size()-offset,start=end>page?end-page:0;
    std::string out="CHAT HISTORY ("+std::to_string(messages.size())+")\n";
    out+="Newest offset: "+std::to_string(offset)+"\n\n";
    for(size_t i=start;i<end;++i)out+=lines[i]+"\n";
    for(size_t i=end-start;i<page;++i)out+="\n";
    out+="[Older]       [Newer]      [Compose]\n";
    out+="UP/DOWN scroll / B back\n";
    return out;
}
void TouchKeyboard::backspace(){if(state_==KeyboardState::editing&&caret_.erase(text_))++revision_;}
bool TouchKeyboard::move_caret(int delta){if(state_!=KeyboardState::editing||!caret_.move(text_,delta))return false;++revision_;return true;}
bool TouchKeyboard::newline(){
    if(state_!=KeyboardState::editing||purpose_!=KeyboardPurpose::book_page||text_.size()>=keyboard_limit(purpose_)||ui_utf16_units(text_)>=1024)return false;
    caret_.insert(text_,"\n");shift_=false;++revision_;return true;
}
void TouchKeyboard::accept(){if(state_==KeyboardState::editing&&(!text_.empty()||purpose_==KeyboardPurpose::search||purpose_==KeyboardPurpose::rename||purpose_==KeyboardPurpose::sign_line||purpose_==KeyboardPurpose::book_page)){state_=KeyboardState::accepted;++revision_;}}
void TouchKeyboard::cancel(){if(state_==KeyboardState::editing){text_.clear();caret_={};state_=KeyboardState::cancelled;++revision_;}}
void TouchKeyboard::close(){if(state_!=KeyboardState::closed)++revision_;text_.clear();caret_={};shift_=false;page_=0;state_=KeyboardState::closed;}
std::string TouchKeyboard::key_label_text(int row,int column)const{
    if(row<0||row>=4||column<0||column>=10)return {};
    if(accented()&&supports_accents())return ui_encode_scalar(accent_rows[row][column]);
    char ch=key_row(symbols(),row)[column];
    if(shift_&&ch>='a'&&ch<='z')ch=char(ch-'a'+'A');
    return permitted(purpose_,ch)?std::string(1,ch):std::string{};
}
char TouchKeyboard::key_label(int row,int column)const{
    const auto text=key_label_text(row,column);return text.size()==1?text[0]:0;
}
bool TouchKeyboard::touch(int x,int y){
    if(state_==KeyboardState::editing&&x>=4&&x<316&&y>=26&&y<65){
        const auto view=ui_text_viewport(text_,caret_.byte,50,4);
        const size_t row=view.first+size_t(std::clamp((y-28)/10,0,3));
        const size_t column=size_t(std::clamp((x-9+3)/6,0,50));
        const size_t position=ui_text_cell_byte(text_,view,row,column);
        if(position==caret_.byte)return false;
        caret_.byte=position;++revision_;return true;
    }
    if(state_==KeyboardState::editing&&y>=204&&y<238&&x>=0&&x<320){
        if(x<74)return move_caret(-1);
        if(x>=246)return move_caret(1);
        if(purpose_==KeyboardPurpose::book_page)return newline();
    }
    if(state_!=KeyboardState::editing||x<0||x>=320||y<keyboard_top||y>=keyboard_top+5*row_height)return false;
    int row=(y-keyboard_top)/row_height;
    const auto append=[&](std::string_view part){
        if(part.empty()||part.size()>keyboard_limit(purpose_)-text_.size())return false;
        const size_t units=ui_utf16_units(text_)+ui_utf16_units(part);
        if((purpose_==KeyboardPurpose::sign_line&&units>384)||(purpose_==KeyboardPurpose::book_page&&units>1024)||(purpose_==KeyboardPurpose::book_title&&units>32)||(purpose_==KeyboardPurpose::rename&&units>50)||(purpose_==KeyboardPurpose::chat&&units>256))return false;
        caret_.insert(text_,part);shift_=false;++revision_;return true;
    };
    if(row<4)return append(key_label_text(row,x/key_width));
    switch(x/64){
        case 0:shift_=!shift_;++revision_;return true;
        case 1:page_=uint8_t((page_+1)%(supports_accents()?3:2));++revision_;return true;
        case 2:return purpose_!=KeyboardPurpose::endpoint&&append(" ");
        case 3:backspace();return true;
        case 4:accept();return state_==KeyboardState::accepted;
    }
    return false;
}
std::string TouchKeyboard::console()const{
    std::array<std::array<char,39>,29> grid{};
    for(auto& row:grid)row.fill(' ');
    auto put=[&](int row,int col,const std::string&s){for(size_t i=0;i<s.size()&&row>=0&&row<29&&col+int(i)<39;++i)if(col+int(i)>=0)grid[row][col+i]=s[i];};
    put(0,0,purpose_==KeyboardPurpose::endpoint?"TYPE SERVER ADDRESS":purpose_==KeyboardPurpose::rename?"TYPE ITEM NAME (50 UTF16)":"TYPE CHAT / COMMAND");
    put(1,0,"B cancel / A accept / touch keys");
    // Up to 234 visible tail characters; no unbounded layout.
    std::string plain;for(size_t p=0;p<text_.size();){auto cp=ui_next(text_,p);plain+=cp<127?char(cp):'?';}
    size_t off=plain.size()>234?plain.size()-234:0;
    for(int row=0;row<6;++row){size_t pos=off+size_t(row)*39;if(pos<plain.size())put(3+row,0,plain.substr(pos,39));}
    put(9,0,std::to_string(text_.size())+"/"+std::to_string(keyboard_limit(purpose_)));
    for(int row=0;row<4;++row)for(int col=0;col<10;++col){
        char ch=key_label(row,col);
        if(shift_&&ch>='a'&&ch<='z')ch=char(ch-'a'+'A');
        if(!permitted(purpose_,ch))ch='-';
        put(11+row*3,col*4+1,std::string(1,ch));
    }
    put(23,0,shift_?"SHIFT*":"SHIFT");put(23,8,accented()?"ABC":symbols()?supports_accents()?"ACCENTS":"ABC":"SYMBOL");put(23,16,"SPACE");put(23,24,"BACK");put(23,32,"DONE");
    put(26,0,purpose_==KeyboardPurpose::chat?"Y History / R Suggest / tap above":"No applet or network request here");
    if(purpose_==KeyboardPurpose::chat)put(2,0,"[History]                 [Suggest]");
    std::string out;out.reserve(29*40);
    for(size_t i=0;i<grid.size();++i){size_t n=grid[i].size();while(n&&grid[i][n-1]==' ')--n;out.append(grid[i].data(),n);if(i+1<grid.size())out+='\n';}
    return out;
}
bool UiEdgeLatch::capture(uint64_t ms,uint32_t allowed,UiEdge edge){
    edge.down&=allowed;
    if(!edge.down)return false;
    if(pending_&&(ms<time_||ms-time_>expiry_ms)){pending_=false;++expired_;}
    if(pending_){++coalesced_;return false;}
    if(edge.touched&&(edge.x<0||edge.x>=320||edge.y<0||edge.y>=240))return false;
    edge_=edge;time_=ms;pending_=true;return true;
}
bool UiEdgeLatch::take(uint64_t ms,UiEdge&out){
    if(!pending_)return false;
    pending_=false;
    if(ms<time_||ms-time_>expiry_ms){++expired_;return false;}
    out=edge_;return true;
}
ChatKeyboardResult open_chat_keyboard(Gameplay&){return ChatKeyboardResult::unavailable;}
std::string gameplay_hud(const Gameplay&g,const HudVitals&v){
    std::string result="Slot "+std::to_string(g.selected_slot()+1);
    if(v.known&&std::isfinite(v.health)&&v.health>=0&&v.health<=100000&&v.food<=1000){
        char tmp[64]{};std::snprintf(tmp,sizeof(tmp),"  HP %.1f  Food %lu",double(v.health),static_cast<unsigned long>(v.food));result+=tmp;
    }else result+="  HP ?  Food ?";
    return result;
}
}
