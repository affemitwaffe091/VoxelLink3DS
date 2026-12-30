#include "gameplay_ui.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
namespace mc {
namespace {
bool valid_profile(const InputProfile&p){
    return p.deadzone<=80&&std::isfinite(p.yaw_rate)&&p.yaw_rate>=15&&p.yaw_rate<=360&&
           std::isfinite(p.pitch_rate)&&p.pitch_rate>=15&&p.pitch_rate<=360;
}
float axis(int n,unsigned dead){
    n=std::clamp(n,-156,156);
    int magnitude=std::abs(n);if(magnitude<=int(dead))return 0;
    return (n<0?-1.f:1.f)*float(magnitude-int(dead))/float(156-dead);
}
}
bool parse_input_profile(const std::string&text,InputProfile&output){
    if(text.size()>128||text.find('\0')!=std::string::npos)return false;
    InputProfile p;int invert=0,swap=0;std::string version,extra;
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    if(!(input>>version>>p.deadzone>>p.yaw_rate>>p.pitch_rate>>invert>>swap)||version!="VLINPUT1"||
        (invert!=0&&invert!=1)||(swap!=0&&swap!=1)||(input>>extra)||!valid_profile(p))return false;
    p.invert_y=invert!=0;p.swap_jump_sprint=swap!=0;output=p;return true;
}
std::string serialize_input_profile(const InputProfile&p){
    if(!valid_profile(p))return {};
    std::ostringstream s;s.imbue(std::locale::classic());s.precision(9);
    s<<"VLINPUT1 "<<p.deadzone<<' '<<p.yaw_rate<<' '<<p.pitch_rate<<' '<<int(p.invert_y)<<' '<<int(p.swap_jump_sprint)<<'\n';
    return s.str();
}
Input normalize_device_input(const DeviceInput&d,const InputProfile&profile,double sec){
    InputProfile p=valid_profile(profile)?profile:InputProfile{};
    const float dt=std::isfinite(sec)?float(std::clamp(sec,0.,.25)):0;
    Input out{};out.forward=axis(d.circle_y,p.deadzone);out.strafe=axis(d.circle_x,p.deadzone);
    float lx=std::clamp(axis(d.look_x,p.deadzone)+float(d.right)-float(d.left),-1.f,1.f);
    float ly=std::clamp(-axis(d.look_y,p.deadzone)+float(d.down)-float(d.up),-1.f,1.f);
    out.yaw_delta=lx*p.yaw_rate*dt;out.pitch_delta=ly*p.pitch_rate*dt*(p.invert_y?-1.f:1.f);
    out.jump=p.swap_jump_sprint?d.b:d.a;out.sprint=p.swap_jump_sprint?d.a:d.b;out.sneak=d.l;return out;
}
InventoryView inventory_view(const Gameplay&g,bool open,size_t page){
    InventoryView view{};
    const bool player_window=g.container_id()==0&&g.slot_count()==46&&g.container_known();
    bool known=player_window||g.player_inventory_known();
    const ItemStack* items=player_window?g.slots():g.player_inventory().data();
    const auto add=[&](int x,int y,int w,int h,int index,UiCellKind kind,bool active,bool selected){
        auto& c=view.cells[view.count++];
        bool seen=(player_window&&(index!=0||g.crafting_result_known()||g.slot_predicted(0)))||g.player_inventory_slot_known(size_t(index));
        ItemStack item=seen?items[index]:ItemStack{};bool predicted=player_window&&g.slot_predicted(size_t(index));
        if(index>=36&&index<=44)seen=g.hotbar_item(size_t(index-36),item,predicted);
        c={x,y,w,h,index,kind,item,seen,active,selected,predicted};
    };
    if(open&&g.container_id()>0){
        view.remote_menu=true;
        const size_t count=g.slot_count();view.pages=std::max(size_t(1),(count+35)/36);
        view.page=std::min(page,view.pages-1);
        for(size_t i=view.page*36;i<std::min(count,(view.page+1)*36);++i){
            int cell=int(i%36);
            auto& c=view.cells[view.count++];
            c={7+(cell%9)*34,30+(cell/9)*34,34,34,int(i),UiCellKind::inventory,
               g.container_known()?g.slots()[i]:ItemStack{},g.container_known(),g.ordinary_container()&&g.container_known(),false,g.slot_predicted(i)};
        }
        view.cursor=g.cursor();view.cursor_known=g.container_known();view.cursor_predicted=g.cursor_predicted();return view;
    }
    if(open){
        // Current click protocol permits ordinary unrestricted player slots only.
        // A 2x2 crafting preview displays actual server-owned input and output slots
        // without predicting recipes, changing cursor, or emitting craft packets.
        for(int i=0;i<36;++i)add(7+(i%9)*34,30+(i/9)*34,34,34,9+i,
                                  i>=27?UiCellKind::hotbar:UiCellKind::inventory,player_window,i>=27&&i-27==g.selected_slot());
        // Actual 2x2 input hitboxes; result is server-owned/read-only.
        if(known){
            view.crafting_preview=true;
            for(int i=0;i<4;++i)add(8+(i%2)*32,(i/2)*14,32,14,1+i,UiCellKind::craft_input,player_window,false);
            add(88,0,48,28,0,UiCellKind::craft_output,g.can_take_crafting_result(),false);
        }
        view.cursor=g.cursor();view.cursor_known=player_window;view.cursor_predicted=player_window&&g.cursor_predicted();
    }else{
        for(int i=0;i<9;++i)add(i*36,180,std::min(36,320-i*36),60,36+i,UiCellKind::hotbar,g.ready(),i==g.selected_slot());
    }
    return view;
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
        if(!item.complete)return std::string("?");
        return item.item>9999?std::string("####"):std::to_string(item.item);
    };
    auto short_count=[](ItemStack item){return item.count>9999?std::string("####"):std::to_string(item.count);};
    auto view=inventory_view(g,open,page);
    if(open&&view.remote_menu){
        put(0,0,"SERVER CONTAINER "+std::to_string(g.container_id()));
        put(1,0,"Page "+std::to_string(view.page+1)+"/"+std::to_string(view.pages)+" / "+std::to_string(g.slot_count())+" slots");
        put(2,0,g.ordinary_container()?"Touch ordinary chest/player slots":"Inspect only; unknown menu rules");
        put(22,0,"ID/count; ? unknown; * local projection");
        put(23,0,view.cursor_known?std::string(view.cursor_predicted?"Cursor*: ":"Cursor: ")+short_item(view.cursor,true)+" x"+short_count(view.cursor):"Cursor unknown");
        put(24,0,"< PREV");put(24,30,"NEXT >");
        put(27,0,"L+Y close / touch page controls");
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
        put(25,0,"Touch inputs/inventory; L+Y close");
    }else{
        put(20,0,"HOTBAR: touch to select");put(21,0,"Item ID / count");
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
const char* key_row(bool symbols,int row){return symbols?symbol_rows[row]:normal_rows[row];}
bool permitted(KeyboardPurpose purpose,char ch){
    unsigned c=static_cast<unsigned char>(ch);
    if(c<32||c>126)return false;
    if(purpose==KeyboardPurpose::chat)return true;
    return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c==':'||c=='-'||c=='_'||c=='['||c==']';
}
}
bool TouchKeyboard::open(KeyboardPurpose p,const std::string&initial){
    if(initial.size()>(p==KeyboardPurpose::chat?256u:260u))return false;
    for(char ch:initial)if(!permitted(p,ch))return false;
    purpose_=p;text_=initial;state_=KeyboardState::editing;shift_=symbols_=false;++revision_;return true;
}
void TouchKeyboard::backspace(){if(state_==KeyboardState::editing&&!text_.empty()){text_.pop_back();++revision_;}}
void TouchKeyboard::accept(){if(state_==KeyboardState::editing&&!text_.empty()){state_=KeyboardState::accepted;++revision_;}}
void TouchKeyboard::cancel(){if(state_==KeyboardState::editing){text_.clear();state_=KeyboardState::cancelled;++revision_;}}
void TouchKeyboard::close(){if(state_!=KeyboardState::closed)++revision_;text_.clear();shift_=symbols_=false;state_=KeyboardState::closed;}
bool TouchKeyboard::touch(int x,int y){
    if(state_!=KeyboardState::editing||x<0||x>=320||y<keyboard_top||y>=keyboard_top+5*row_height)return false;
    int row=(y-keyboard_top)/row_height;
    if(row<4){
        char ch=key_row(symbols_,row)[x/key_width];
        if(shift_&&ch>='a'&&ch<='z')ch=char(ch-'a'+'A');
        if(text_.size()>=(purpose_==KeyboardPurpose::chat?256u:260u)||!permitted(purpose_,ch))return false;
        text_+=ch;shift_=false;++revision_;return true;
    }
    switch(x/64){
        case 0:shift_=!shift_;++revision_;return true;
        case 1:symbols_=!symbols_;++revision_;return true;
        case 2:if(purpose_==KeyboardPurpose::chat&&text_.size()<256){text_+=' ';++revision_;return true;}return false;
        case 3:backspace();return true;
        case 4:accept();return state_==KeyboardState::accepted;
    }
    return false;
}
std::string TouchKeyboard::console()const{
    std::array<std::array<char,39>,29> grid{};
    for(auto& row:grid)row.fill(' ');
    auto put=[&](int row,int col,const std::string&s){for(size_t i=0;i<s.size()&&row>=0&&row<29&&col+int(i)<39;++i)if(col+int(i)>=0)grid[row][col+i]=s[i];};
    put(0,0,purpose_==KeyboardPurpose::endpoint?"TYPE SERVER ADDRESS":"TYPE CHAT (server support required)");
    put(1,0,"B cancel / A accept / touch keys");
    // Up to 234 visible tail characters; no unbounded layout.
    size_t off=text_.size()>234?text_.size()-234:0;
    for(int row=0;row<6;++row){size_t pos=off+size_t(row)*39;if(pos<text_.size())put(3+row,0,text_.substr(pos,39));}
    put(9,0,std::to_string(text_.size())+"/"+(purpose_==KeyboardPurpose::chat?"256":"260"));
    for(int row=0;row<4;++row)for(int col=0;col<10;++col){
        char ch=key_row(symbols_,row)[col];
        if(shift_&&ch>='a'&&ch<='z')ch=char(ch-'a'+'A');
        if(!permitted(purpose_,ch))ch='-';
        put(11+row*3,col*4+1,std::string(1,ch));
    }
    put(23,0,shift_?"SHIFT*":"SHIFT");put(23,8,symbols_?"ABC":"SYMBOL");put(23,16,"SPACE");put(23,24,"BACK");put(23,32,"DONE");
    put(26,0,"No applet or network request here");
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
