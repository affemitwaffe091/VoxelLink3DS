#include "gameplay.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <climits>

namespace mc {
namespace {
constexpr double pi=3.14159265358979323846, eps=1e-8;
constexpr double border=29999984.0, y_limit=4096.0;
constexpr size_t shape_count=16;
bool finite(Vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
bool valid(Vec3 p){return finite(p)&&std::abs(p.x)<=border&&std::abs(p.z)<=border&&std::abs(p.y)<=y_limit;}
bool valid_angles(float yaw,float pitch){return std::isfinite(yaw)&&std::isfinite(pitch);}
float normalize_yaw(double n){return static_cast<float>(std::remainder(n,360.0));}
float clean_look(float x){return std::isfinite(x)?std::clamp(x,-720.0f,720.0f):0.0f;}
double clean_axis(float x){return std::isfinite(x)?std::clamp(double(x),-1.0,1.0):0.0;}
int32_t floor_block(double x){return static_cast<int32_t>(std::floor(x));}
Box aabb(Vec3 p,bool crouch){return {p.x-.3,p.y,p.z-.3,p.x+.3,p.y+(crouch?1.5:1.8),p.z+.3};}
double lo(const Box& b,int a){return a==0?b.min_x:a==1?b.min_y:b.min_z;}
double hi(const Box& b,int a){return a==0?b.max_x:a==1?b.max_y:b.max_z;}
void shift(Box& b,int a,double d){
    if(a==0){b.min_x+=d;b.max_x+=d;}
    else if(a==1){b.min_y+=d;b.max_y+=d;}
    else {b.min_z+=d;b.max_z+=d;}
}
Box translated(Box b,int32_t x,int32_t y,int32_t z){shift(b,0,x);shift(b,1,y);shift(b,2,z);return b;}
bool valid_shape(const Box& b) {
    return std::isfinite(b.min_x)&&std::isfinite(b.min_y)&&std::isfinite(b.min_z)&&
      std::isfinite(b.max_x)&&std::isfinite(b.max_y)&&std::isfinite(b.max_z)&&
      b.min_x>=0&&b.min_z>=0&&b.min_y>=0&&b.max_x<=1&&b.max_z<=1&&b.max_y<=2&&
      b.min_x<b.max_x&&b.min_y<b.max_y&&b.min_z<b.max_z;
}
BlockCell get_cell(const WorldQuery& w,int32_t x,int32_t y,int32_t z){
    if(!w.block||std::abs(double(x))>border||std::abs(double(z))>border||std::abs(double(y))>y_limit)return {};
    return w.block(w.context,x,y,z);
}
size_t shapes_for(const WorldQuery& w,BlockCell cell,Box* dst){
    if(!cell.loaded){dst[0]=Box{};return 1;} // unknown is a movement barrier, never targetable
    if(!cell.solid)return 0;
    if(!w.shapes){dst[0]=Box{};return 1;}
    size_t count=w.shapes(w.context,cell.state,dst,shape_count);
    if(count>shape_count){dst[0]=Box{};return 1;}
    for(size_t i=0;i<count;++i)if(!valid_shape(dst[i])){dst[0]=Box{};return 1;}
    return count;
}
bool overlaps(const Box&a,const Box&b,int dim){return hi(a,dim)>lo(b,dim)+eps&&lo(a,dim)<hi(b,dim)-eps;}
template<class Callback> void visit_collision(const WorldQuery&w,const Box&b,Callback f){
    // Shapes may extend one block upwards. Search enough below the box and never
    // allocate a temporary collider vector. Per-tick displacement is limited to 4 b.
    int32_t x0=floor_block(b.min_x-eps),x1=floor_block(b.max_x+eps);
    int32_t y0=floor_block(b.min_y-1-eps),y1=floor_block(b.max_y+eps);
    int32_t z0=floor_block(b.min_z-eps),z1=floor_block(b.max_z+eps);
    for(int32_t x=x0;x<=x1;++x)for(int32_t y=y0;y<=y1;++y)for(int32_t z=z0;z<=z1;++z){
        Box shapes[shape_count]; size_t n=shapes_for(w,get_cell(w,x,y,z),shapes);
        for(size_t i=0;i<n;++i)f(translated(shapes[i],x,y,z));
    }
}
double sweep(const WorldQuery&w,const Box&b,int axis,double delta){
    if(std::abs(delta)<eps)return 0;
    Box broad=b;
    if(delta>0){
        if(axis==0)broad.max_x+=delta;else if(axis==1)broad.max_y+=delta;else broad.max_z+=delta;
    }else{
        if(axis==0)broad.min_x+=delta;else if(axis==1)broad.min_y+=delta;else broad.min_z+=delta;
    }
    visit_collision(w,broad,[&](const Box& c){
        if(!overlaps(b,c,(axis+1)%3)||!overlaps(b,c,(axis+2)%3))return;
        if(delta>0&&hi(b,axis)<=lo(c,axis)+eps)delta=std::min(delta,std::max(0.0,lo(c,axis)-hi(b,axis)));
        else if(delta<0&&lo(b,axis)>=hi(c,axis)-eps)delta=std::max(delta,std::min(0.0,hi(c,axis)-lo(b,axis)));
    });
    return delta;
}
bool clear_box(const WorldQuery&w,const Box&b){
    bool clear=true;visit_collision(w,b,[&](const Box&c){if(overlaps(b,c,0)&&overlaps(b,c,1)&&overlaps(b,c,2))clear=false;});return clear;
}
bool supported(const WorldQuery&w,const Box& b){return sweep(w,b,1,-.05)>-.05+eps;}
bool loaded_at(const WorldQuery&w,Vec3 p){return get_cell(w,floor_block(p.x),floor_block(p.y),floor_block(p.z)).loaded;}
struct Resolved {Box b; double x=0,y=0,z=0;};
Resolved horizontal(const WorldQuery&w,Box b,double x,double z){
    Resolved r{b}; bool x_first=std::abs(x)>=std::abs(z);
    if(x_first){r.x=sweep(w,r.b,0,x);shift(r.b,0,r.x);r.z=sweep(w,r.b,2,z);shift(r.b,2,r.z);}
    else {r.z=sweep(w,r.b,2,z);shift(r.b,2,r.z);r.x=sweep(w,r.b,0,x);shift(r.b,0,r.x);}
    return r;
}
bool intersect_ray(const Box& box,const double* o,const double* d,double start,double end,Face initial,double& at,Face& face){
    double enter=start,leave=end;Face entering=initial;
    for(int a=0;a<3;++a){
        if(std::abs(d[a])<=eps){if(o[a]<lo(box,a)-eps||o[a]>hi(box,a)+eps)return false;continue;}
        double near=(lo(box,a)-o[a])/d[a],far=(hi(box,a)-o[a])/d[a];
        Face nf=a==0?Face::west:a==1?Face::down:Face::north;
        if(near>far){std::swap(near,far);nf=a==0?Face::east:a==1?Face::up:Face::south;}
        if(near>enter){enter=near;entering=nf;}
        leave=std::min(leave,far);
        if(enter>leave+eps)return false;
    }
    at=enter;face=entering;return true;
}
double distance_sq(Vec3 a,Vec3 b){double x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return x*x+y*y+z*z;}
bool valid_hit(const BlockHit&h,const PlayerState&p,double ey){
    if(!h.hit||!valid(h.point)||uint8_t(h.face)>5||std::abs(double(h.block.x))>border||
       std::abs(double(h.block.z))>border||std::abs(double(h.block.y))>y_limit)return false;
    if(h.point.x<h.block.x-eps||h.point.x>h.block.x+1+eps||h.point.z<h.block.z-eps||
       h.point.z>h.block.z+1+eps||h.point.y<h.block.y-eps||h.point.y>h.block.y+2+eps)return false;
    return distance_sq(h.point,{p.position.x,ey,p.position.z})<=36.0;
}
bool utf8_text(const std::string&s,size_t max){
    if(s.empty()||s.size()>max)return false;
    for(size_t i=0;i<s.size();){
        unsigned lead=static_cast<uint8_t>(s[i++]);uint32_t cp=lead;unsigned n=0;
        if((lead&0xe0)==0xc0){cp=lead&31;n=1;}
        else if((lead&0xf0)==0xe0){cp=lead&15;n=2;}
        else if((lead&0xf8)==0xf0){cp=lead&7;n=3;}
        else if(lead>=128)return false;
        if(i+n>s.size())return false;
        for(unsigned j=0;j<n;++j){unsigned d=static_cast<uint8_t>(s[i++]);if((d&0xc0)!=0x80)return false;cp=(cp<<6)|(d&63);}
        if((n==1&&cp<128)||(n==2&&cp<2048)||(n==3&&cp<65536)||cp>0x10ffff||
           (cp>=0xd800&&cp<=0xdfff)||cp<32||cp==127||(cp>=0x80&&cp<0xa0))return false;
    }
    return true;
}
bool same_stack(ItemStack a,ItemStack b){return a.item==b.item&&a.count==b.count&&a.complete==b.complete;}
bool valid_stack(ItemStack s){return s.count>=0&&s.count<=65535&&(s.count==0?s.item==0:s.item!=0);}
bool valid_entity(const EntityState&e){return e.id>=0&&valid(e.position)&&valid_angles(e.yaw,e.pitch);}
}
bool predict_player_click(const GameplayEvent&e,ItemStack& slot_after,ItemStack& cursor_after){
    const bool player=e.container==0&&e.generic_chest_slots==0&&e.slot>=1&&e.slot<=44&&!(e.slot>=5&&e.slot<=8);
    const bool chest=e.container>0&&e.generic_chest_slots>=9&&e.generic_chest_slots<=54&&e.generic_chest_slots%9==0&&e.slot>=0&&e.slot<int(e.generic_chest_slots)+36;
    if(e.kind!=EventKind::click_slot||(!player&&!chest)||e.state<0||
       (e.button!=0&&e.button!=1)||e.mode!=0||
       !valid_stack(e.slot_item)||!valid_stack(e.carried)||!e.slot_item.complete||!e.carried.complete||
       e.slot_item.item>INT32_MAX||e.carried.item>INT32_MAX||(!e.slot_item.count&&!e.carried.count))return false;
    ItemStack slot=e.carried,cursor=e.slot_item;
    if(e.slot_item.count&&e.carried.count&&e.slot_item.item==e.carried.item){
        if(!e.stack_limit||e.stack_limit>65535||uint32_t(e.slot_item.count)>=e.stack_limit||uint32_t(e.carried.count)>e.stack_limit)return false;
        int32_t transfer=e.button==1?1:std::min(e.carried.count,int32_t(e.stack_limit)-e.slot_item.count);
        slot=e.slot_item;slot.count+=transfer;cursor=e.carried;cursor.count-=transfer;
    }else if(e.button==1){
        if(!e.carried.count){
            // Take ceil(n/2), leave floor(n/2).
            slot=e.slot_item;slot.count/=2;cursor=e.slot_item;cursor.count-=slot.count;
        }else if(!e.slot_item.count){
            // Put one of the known carried items into an unrestricted empty slot.
            slot=e.carried;slot.count=1;cursor=e.carried;--cursor.count;
        }else return false; // different-item secondary swap not yet qualified
    }
    if(!slot.count)slot={};
    if(!cursor.count)cursor={};
    slot_after=slot;cursor_after=cursor;return true;
}
bool predict_craft_take(const GameplayEvent&e,ItemStack& cursor_after){
    if(e.kind!=EventKind::click_slot||e.container!=0||e.state<0||e.slot!=0||e.button!=0||e.mode!=0||
       !e.craft_rule_verified||!valid_stack(e.slot_item)||!e.slot_item.complete||e.slot_item.count<=0||
       !valid_stack(e.carried)||!e.carried.complete||e.carried.count!=0||e.slot_item.item>INT32_MAX)return false;
    if(e.craft_input_mask){
        if(e.craft_input_mask&0xf0)return false;
        for(size_t i=0;i<4;++i){
            auto item=e.craft_grid[i];bool consumed=(e.craft_input_mask&(1u<<i))!=0;
            if(!valid_stack(item)||!item.complete||item.item>INT32_MAX||
               (consumed?item.count!=1:item.count!=0))return false;
        }
    }else if(e.craft_input_slot<1||e.craft_input_slot>4||!valid_stack(e.craft_input)||
       !e.craft_input.complete||e.craft_input.count!=1||e.craft_input.item>INT32_MAX)return false;
    cursor_after=e.slot_item;return true;
}
void Gameplay::set_emitter(GameplayEmit emit,void* context){emit_=emit;emit_context_=context;}
void Gameplay::reset(){
    player_={};transition_basis_={};transition_basis_known_=false; ready_=false;dead_=false;respawn_requested_=false;item_use_pending_=false; confirm_pending_=false; confirm_id_=0;selected_=0; next_sequence_=0;block_ack_=0;remainder_=0;
    entities_.clear();pickup_notice_={};chat_.clear();slots_.fill(ItemStack{});cursor_={};
    player_inventory_.fill(ItemStack{});player_inventory_state_=0;invalidate_player_inventory();
    stack_limit_query_=nullptr;stack_limit_context_=nullptr;craft_rule_query_=nullptr;craft_rule_context_=nullptr;craft_grid_query_=nullptr;craft_grid_context_=nullptr;
    container_id_=-1; container_state_=0; slot_count_=0;generic_chest_slots_=0;container_known_=false;clear_predictions();
}
bool Gameplay::reset_dimension(uint8_t keep){
    // Official 779 keep flags: 1 attribute modifiers, 2 entity data. Unknown
    // flags do not mutate state. A keep-all transition may retain confirmed
    // inventory as read-only HUD context; predictions and menu authority never
    // survive. New server snapshots establish click authority independently.
    if(keep&~uint8_t(3))return false;
    transition_basis_=player_;transition_basis_known_=ready_;
    ready_=false;dead_=false;respawn_requested_=false;item_use_pending_=false;player_={};confirm_pending_=false;confirm_id_=0;remainder_=0;
    // Sequence belongs to the connection; retire old-dimension pending ops
    // but do not reuse previous sequence IDs after a dimension transition.
    block_ack_=next_sequence_;
    entities_.clear();pickup_notice_={};
    if(keep!=3)invalidate_player_inventory();
    else {
        for(size_t i=0;i<player_inventory_seen_.size();++i)
            if(!player_inventory_seen_[i])player_inventory_[i]={};
        hotbar_drop_predictions_.fill(false);
        player_inventory_known_=std::all_of(player_inventory_seen_.begin(),player_inventory_seen_.end(),[](bool v){return v;});
    }
    player_inventory_state_=0;
    slots_.fill(ItemStack{});cursor_={};container_id_=-1;container_state_=0;slot_count_=0;generic_chest_slots_=0;
    container_known_=false;clear_predictions();
    return true;
}
bool Gameplay::spawn(Vec3 pos,float yaw,float pitch){
    if(!valid(pos)||!valid_angles(yaw,pitch))return false;
    transition_basis_={};transition_basis_known_=false;player_={};player_.position=pos;player_.yaw=normalize_yaw(yaw);
    player_.pitch=std::clamp(pitch,-90.0f,90.0f);ready_=true;confirm_pending_=false;remainder_=0;
    return true;
}
void Gameplay::server_health(float health){
    if(!std::isfinite(health)||health<0)return;
    if(health==0){if(!dead_){
        dead_=true;respawn_requested_=false;item_use_pending_=false;player_.velocity={};remainder_=0;block_ack_=next_sequence_;
        // Inventory retention after death is server policy; no stale item/menu
        // authority survives. The normal respawn snapshot supplies new state.
        invalidate_player_inventory();slots_.fill(ItemStack{});cursor_={};container_id_=-1;container_state_=0;
        slot_count_=0;generic_chest_slots_=0;container_known_=false;clear_predictions();
    }}
    else if(dead_){dead_=false;respawn_requested_=false;item_use_pending_=false;}
}
bool Gameplay::request_respawn(){
    if(!dead_||respawn_requested_||confirm_pending_)return false;
    GameplayEvent e{};e.kind=EventKind::respawn;
    if(!send(e))return false;
    respawn_requested_=true;return true;
}
bool Gameplay::send(GameplayEvent& e){
    if(dead_&&e.kind!=EventKind::respawn&&e.kind!=EventKind::teleport_confirm)return false;
    return emit_&&emit_(emit_context_,e);
}
bool Gameplay::confirm(){
    if(!confirm_pending_)return true;
    GameplayEvent e{};e.kind=EventKind::teleport_confirm;e.value=confirm_id_;
    if(!send(e))return false;
    confirm_pending_=false;return true;
}
bool Gameplay::server_teleport(int32_t id,Vec3 pos,float yaw,float pitch,uint8_t mask){
    if(mask&~uint8_t(31))return false;
    return server_teleport_motion(id,pos,{},yaw,pitch,mask);
}
bool Gameplay::server_teleport_motion(int32_t id,Vec3 pos,Vec3 delta,float yaw,float pitch,uint16_t mask){
    if(id<0||(mask&~uint16_t(511))||(!ready_&&!transition_basis_known_&&mask!=0)||!valid(pos)||!finite(delta)||!valid_angles(yaw,pitch))return false;
    const PlayerState& basis=ready_?player_:transition_basis_;
    if(mask&1)pos.x+=basis.position.x;
    if(mask&2)pos.y+=basis.position.y;
    if(mask&4)pos.z+=basis.position.z;
    double resolved_yaw=double(yaw)+(mask&8?basis.yaw:0.f);
    double resolved_pitch=double(pitch)+(mask&16?basis.pitch:0.f);
    // Existing movement model clamps viewing pitch; use the resolved angle
    // consistently for velocity rotation and published pose.
    float yy=normalize_yaw(resolved_yaw),pp=float(std::clamp(resolved_pitch,-90.,90.));
    Vec3 previous=basis.velocity;
    if(mask&256){
        // Rotation of old velocity in the relative teleport coordinate frame:
        // pitch (X) followed by yaw (Y), each old angle minus resolved angle.
        const double a=(double(basis.pitch)-pp)*pi/180.;
        const double b=std::remainder(double(basis.yaw)-yy,360.)*pi/180.;
        const double ca=std::cos(a),sa=std::sin(a),cb=std::cos(b),sb=std::sin(b);
        const double y=previous.y*ca+previous.z*sa,z=previous.z*ca-previous.y*sa;
        previous={previous.x*cb+z*sb,y,z*cb-previous.x*sb};
    }
    if(mask&32)delta.x+=previous.x;
    if(mask&64)delta.y+=previous.y;
    if(mask&128)delta.z+=previous.z;
    // Keep motion within existing bounded sweep displacement; don't silently
    // clamp a server correction that this local collision model cannot represent.
    if(!finite(delta)||std::abs(delta.x)>1.||delta.y < -4.||delta.y>1.||std::abs(delta.z)>1.)return false;
    if(!spawn(pos,yy,pp))return false;
    player_.velocity=delta;
    confirm_pending_=true;confirm_id_=id;
    return confirm();
}
Vec3 Gameplay::direction()const {
    double yaw=player_.yaw*pi/180,pitch=player_.pitch*pi/180;
    return {-std::sin(yaw)*std::cos(pitch),-std::sin(pitch),std::cos(yaw)*std::cos(pitch)};
}
void Gameplay::simulate(const Input&in,const WorldQuery&w){
    if(!loaded_at(w,player_.position)){
        player_.velocity={};player_.on_ground=false;player_.horizontal_collision=false;player_.in_water=false;player_.climbing=false;return;
    }
    if(in.sneak)player_.crouching=true;
    else if(player_.crouching&&clear_box(w,aabb(player_.position,false)))player_.crouching=false;
    Box start=aabb(player_.position,player_.crouching);
    bool ground=supported(w,start)&&player_.velocity.y<=eps;
    double f=clean_axis(in.forward),s=clean_axis(in.strafe);
    double n=std::hypot(f,s);if(n>1){f/=n;s/=n;}
    double yaw=player_.yaw*pi/180;
    // Independent approximation for ordinary flat full-block ground at 20 Hz.
    // No claim of server-exact movement factors or modded block physics.
    const auto floor=get_cell(w,floor_block(player_.position.x),floor_block(player_.position.y-.01),floor_block(player_.position.z));
    const auto feet=get_cell(w,floor_block(player_.position.x),floor_block(player_.position.y),floor_block(player_.position.z));
    const double slip=std::isfinite(floor.slipperiness)?std::clamp(double(floor.slipperiness),.1,1.0):.6;
    player_.in_water=feet.loaded&&std::isfinite(feet.water_height)&&feet.water_height>0&&feet.water_height<=1&&
        player_.position.y-std::floor(player_.position.y)<feet.water_height;
    player_.climbing=feet.loaded&&feet.climbable&&!player_.in_water;
    double accel=player_.in_water?.02:(ground?.098*.216/(slip*slip*slip):.02);
    if(in.sprint&&f>0&&!player_.crouching&&!player_.in_water)accel*=1.3;
    if(player_.crouching)accel*=.3;
    player_.velocity.x+=(-std::sin(yaw)*f-std::cos(yaw)*s)*accel;
    player_.velocity.z+=(std::cos(yaw)*f-std::sin(yaw)*s)*accel;
    if(player_.in_water){
        if(in.jump)player_.velocity.y+=.04;
        if(in.sneak)player_.velocity.y-=.04;
    }else if(in.jump&&ground){
        player_.velocity.y=.42;
        if(in.sprint&&f>0&&!player_.crouching){player_.velocity.x-=std::sin(yaw)*.2;player_.velocity.z+=std::cos(yaw)*.2;}
    }
    if(player_.climbing){
        player_.velocity.x=std::clamp(player_.velocity.x,-.15,.15);
        player_.velocity.z=std::clamp(player_.velocity.z,-.15,.15);
        player_.velocity.y=std::max(-.15,player_.velocity.y);
        if(in.sneak&&player_.velocity.y<0)player_.velocity.y=0;
        if(in.jump||player_.horizontal_collision)player_.velocity.y=.2;
    }
    double dx=std::clamp(player_.velocity.x,-1.0,1.0),dz=std::clamp(player_.velocity.z,-1.0,1.0);
    double dy=std::clamp(player_.velocity.y,-4.0,1.0);
    if(ground&&dy==0)dy=-.02; // contact probe keeps grounded across stationary ticks
    if(ground&&player_.crouching&&!player_.in_water&&!player_.climbing){
        auto on_ledge=[&](double x,double z){Box t=start;shift(t,0,x);shift(t,2,z);return supported(w,t);};
        // Up to 20 steps per component; clamp horizontal displacement before stepping off a ledge.
        auto reduce=[](double &d){if(std::abs(d)<=.05)d=0;else d+=d>0?-.05:.05;};
        while(dx!=0&&!on_ledge(dx,0))reduce(dx);
        while(dz!=0&&!on_ledge(0,dz))reduce(dz);
        while(dx!=0&&dz!=0&&!on_ledge(dx,dz)){reduce(dx);reduce(dz);}
    }
    double resolved_y=sweep(w,start,1,dy);Box first=start;shift(first,1,resolved_y);
    Resolved r=horizontal(w,first,dx,dz);
    // Step on low geometry if doing so produces a better horizontal route.
    if(ground&&dy<=0&&!player_.in_water&&!player_.climbing&&(!player_.crouching)&&(std::abs(r.x-dx)>eps||std::abs(r.z-dz)>eps)){
        double up=sweep(w,first,1,.6);
        if(up>eps){
            Box raised=first;shift(raised,1,up);Resolved step=horizontal(w,raised,dx,dz);
            double down=sweep(w,step.b,1,-up);shift(step.b,1,down);
            if(step.x*step.x+step.z*step.z>r.x*r.x+r.z*r.z+eps&&supported(w,step.b)){
                r=step;resolved_y+=up+down;
            }
        }
    }
    Vec3 next{(r.b.min_x+r.b.max_x)*.5,r.b.min_y,(r.b.min_z+r.b.max_z)*.5};
    if(!valid(next)){player_.velocity={};player_.horizontal_collision=true;return;}
    player_.position=next;
    player_.horizontal_collision=(std::abs(r.x-dx)>eps||std::abs(r.z-dz)>eps);
    player_.on_ground=(dy<=0&&supported(w,r.b));
    if(std::abs(r.x-dx)>eps)player_.velocity.x=0;
    if(std::abs(r.z-dz)>eps)player_.velocity.z=0;
    if(player_.on_ground||std::abs(resolved_y-dy)>eps)player_.velocity.y=0;
    else player_.velocity.y=player_.in_water?player_.velocity.y*.8-.005:(player_.velocity.y-.08)*.98;
    // Use fixed 20 Hz increments and bounded terminal velocity.
    player_.velocity.y=std::max(-3.92,player_.velocity.y);
    double drag=player_.in_water?.8:(ground?slip*.91:.91);player_.velocity.x*=drag;player_.velocity.z*=drag;
}
unsigned Gameplay::update(double seconds,const Input&in,const WorldQuery&w){
    if(!ready_||!std::isfinite(seconds)||seconds<0)return 0;
    advance_entities(std::min(seconds,.25));
    if(!confirm()||dead_)return 0;
    player_.yaw=normalize_yaw(double(player_.yaw)+clean_look(in.yaw_delta));
    player_.pitch=std::clamp(player_.pitch+clean_look(in.pitch_delta),-90.0f,90.0f);
    remainder_+=std::min(seconds,.25);
    unsigned ticks=0;
    while(remainder_+1e-9>=tick_seconds&&ticks<5){
        remainder_=std::max(0.0,remainder_-tick_seconds);
        simulate(in,w);
        GameplayEvent e{};e.kind=EventKind::movement;e.player=player_;e.input=in;
        e.input.forward=static_cast<float>(clean_axis(in.forward));e.input.strafe=static_cast<float>(clean_axis(in.strafe));
        e.input.yaw_delta=0;e.input.pitch_delta=0;
        // Input advances only for local UI; connection owner decides how to handle transport failure.
        if(emit_&&!send(e)){remainder_=0;return ticks+1;}
        ++ticks;
    }
    return ticks;
}
BlockHit Gameplay::target(const WorldQuery&w,double reach)const{
    BlockHit out{};
    if(!ready_||dead_||!w.block||!std::isfinite(reach)||reach<=0||reach>6)return out;
    Vec3 o{player_.position.x,eye_y(),player_.position.z},d=direction();
    if(!valid(o))return out;
    double ov[3]={o.x,o.y,o.z},dv[3]={d.x,d.y,d.z};
    int32_t p[3]={floor_block(o.x),floor_block(o.y),floor_block(o.z)};
    double tmax[3],dt[3];int step[3];
    for(int a=0;a<3;++a){
        step[a]=dv[a]>eps?1:dv[a]<-eps?-1:0;
        if(!step[a]){tmax[a]=dt[a]=std::numeric_limits<double>::infinity();}
        else {double end=p[a]+(step[a]>0?1:0);tmax[a]=(end-ov[a])/dv[a];dt[a]=1/std::abs(dv[a]);}
    }
    Face face=Face::up;double t=0;
    // 6 blocks reach intersects at most ~12 axis planes; explicit bound protects degenerate inputs.
    for(int iter=0;iter<32&&t<=reach+eps;++iter){
        BlockCell c=get_cell(w,p[0],p[1],p[2]);
        if(!c.loaded||(c.solid&&!c.selectable))return out;
        if(c.selectable){
            Box boxes[shape_count];size_t count=0;
            if(w.selection){count=w.selection(w.context,c.state,boxes,shape_count);
                if(count>shape_count){boxes[0]=Box{};count=1;}
                for(size_t i=0;i<count;++i)if(!valid_shape(boxes[i])){boxes[0]=Box{};count=1;break;}
            }else if(c.solid){count=shapes_for(w,c,boxes);}
            else {boxes[0]=Box{};count=1;}
            double limit=std::min({reach,tmax[0],tmax[1],tmax[2]}),best=limit+1;
            Face best_face=face;
            for(size_t i=0;i<count;++i){double hit=0;Face hf=face;
                if(intersect_ray(translated(boxes[i],p[0],p[1],p[2]),ov,dv,t,limit,face,hit,hf)&&hit<best){
                    best=hit;best_face=hf;
                }
            }
            if(best<=limit+eps){
                out.hit=true;out.block={p[0],p[1],p[2]};out.face=best_face;out.state=c.state;out.inside=best<=eps;
                out.point={o.x+d.x*best,o.y+d.y*best,o.z+d.z*best};return out;
            }
        }
        int a=0;if(tmax[1]<tmax[a])a=1;if(tmax[2]<tmax[a])a=2;
        if(!step[a]||!std::isfinite(tmax[a]))return out;
        t=tmax[a];tmax[a]+=dt[a];p[a]+=step[a];
        face=a==0?(step[a]>0?Face::west:Face::east):
             a==1?(step[a]>0?Face::down:Face::up):(step[a]>0?Face::north:Face::south);
    }
    return out;
}
size_t block_outline(const WorldQuery&w,const BlockHit& hit,OutlineEdge* out,size_t capacity){
    if(!hit.hit||!out||!w.block||capacity<12)return 0;
    const auto p=hit.block;
    BlockCell cell=get_cell(w,p.x,p.y,p.z);
    if(!cell.loaded||!cell.selectable||cell.state!=hit.state)return 0;
    Box boxes[shape_count];size_t n=0;
    if(w.selection){
        n=w.selection(w.context,cell.state,boxes,shape_count);
        if(n>shape_count){boxes[0]=Box{};n=1;}
        for(size_t i=0;i<n;++i)if(!valid_shape(boxes[i])){boxes[0]=Box{};n=1;break;}
    }else if(cell.solid)n=shapes_for(w,cell,boxes);
    else {boxes[0]=Box{};n=1;}
    // Atomic per outline, never return a truncated box. Small outward epsilon
    // separates wireframe from the coincident opaque surface without changing aim.
    if(n>capacity/12)return 0;
    size_t used=0;constexpr double pad=.001;
    constexpr unsigned edge[12][2]={{0,1},{1,3},{3,2},{2,0},{4,5},{5,7},{7,6},{6,4},{0,4},{1,5},{2,6},{3,7}};
    for(size_t i=0;i<n;++i){
        auto b=translated(boxes[i],p.x,p.y,p.z);
        Vec3 corners[8];
        for(unsigned j=0;j<8;++j)corners[j]={
            j&1?b.max_x+pad:b.min_x-pad,
            j&4?b.max_y+pad:b.min_y-pad,
            j&2?b.max_z+pad:b.min_z-pad};
        for(auto& e:edge)out[used++]={corners[e[0]],corners[e[1]]};
    }
    return used;
}
bool Gameplay::send_sequence(GameplayEvent&e){
    if(!ready_||confirm_pending_||next_sequence_>=INT32_MAX)return false;
    e.sequence=next_sequence_+1;
    if(!send(e))return false;
    next_sequence_=e.sequence;return true;
}
bool Gameplay::server_block_ack(int32_t sequence){
    if(sequence<0||sequence>next_sequence_)return false;
    block_ack_=std::max(block_ack_,sequence);
    return true;
}
bool Gameplay::select_slot(int32_t slot){
    if(!ready_||confirm_pending_||slot<0||slot>=9)return false;
    GameplayEvent e{};e.kind=EventKind::select_slot;e.value=slot;
    if(!send(e))return false;
    selected_=slot;item_use_pending_=false;return true;
}
bool Gameplay::server_held_slot(int32_t slot){if(slot<0||slot>=9)return false;if(slot!=selected_)item_use_pending_=false;selected_=slot;return true;}
bool Gameplay::dig(EventKind action,const BlockHit&h){
    if(action!=EventKind::dig_start&&action!=EventKind::dig_cancel&&action!=EventKind::dig_finish)return false;
    if(!valid_hit(h,player_,eye_y()))return false;
    GameplayEvent e{};e.kind=action;e.hit=h;return send_sequence(e);
}
bool Gameplay::use_block(const BlockHit&h){
    if(!valid_hit(h,player_,eye_y()))return false;
    GameplayEvent e{};e.kind=EventKind::use_block;e.hit=h;return send_sequence(e);
}
bool Gameplay::use_item(int32_t hand){
    if((hand!=0&&hand!=1)||item_use_pending_)return false;
    ItemStack selected{};bool projected=false;
    if(hand==0){if(!hotbar_item(size_t(selected_),selected,projected)||projected||!selected.complete||!selected.count)return false;}
    else if(!player_inventory_slot_known(45)||!player_inventory_[45].complete||!player_inventory_[45].count)return false;
    GameplayEvent e{};e.kind=EventKind::use_item;e.value=hand;e.player=player_;
    if(!send_sequence(e))return false;
    item_use_pending_=true;return true;
}
bool Gameplay::release_item(){
    if(!ready_||confirm_pending_||!item_use_pending_)return false;
    GameplayEvent e{};e.kind=EventKind::release_item;if(!send(e))return false;item_use_pending_=false;return true;
}
bool Gameplay::interact_entity(int32_t id,Vec3 relative,bool secondary,int32_t hand){
    if(!ready_||confirm_pending_||(hand!=0&&hand!=1)||!finite(relative)||
       std::abs(relative.x)>4||std::abs(relative.y)>4||std::abs(relative.z)>4)return false;
    auto e=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState&x){return x.id==id;});
    if(e==entities_.end()||distance_sq(e->position,player_.position)>36.)return false;
    Vec3 hit{e->position.x+relative.x,e->position.y+relative.y,e->position.z+relative.z};
    if(distance_sq(hit,{player_.position.x,eye_y(),player_.position.z})>9.)return false;
    GameplayEvent event{};event.kind=EventKind::interact_entity;event.value=id;event.button=hand;event.mode=secondary?1:0;event.entity_offset=relative;
    return send(event);
}
bool Gameplay::swing(int32_t hand){
    if(!ready_||confirm_pending_||(hand!=0&&hand!=1))return false;
    GameplayEvent e{};e.kind=EventKind::swing;e.value=hand;return send(e);
}
bool Gameplay::punch(){
    if(!ready_||confirm_pending_)return false;
    GameplayEvent e{};e.kind=EventKind::punch;return send(e);
}
bool Gameplay::hotbar_item(size_t hotbar,ItemStack& item,bool& projected)const{
    if(hotbar>=9)return false;
    size_t index=36+hotbar;
    if(container_id_==0&&container_known_&&index<slot_count_){
        item=slots_[index];projected=slot_predictions_[index];return true;
    }
    if(ordinary_container()&&container_known_){size_t slot=generic_chest_slots_+27+hotbar;item=slots_[slot];projected=slot_predictions_[slot];return true;}
    if(hotbar_drop_predictions_[hotbar]){item=hotbar_drop_items_[hotbar];projected=true;return true;}
    if(player_inventory_slot_known(index)){item=player_inventory_[index];projected=false;return true;}
    return false;
}
bool Gameplay::drop_selected(bool entire){
    if(!ready_||confirm_pending_)return false;
    const size_t hotbar=size_t(selected_),index=36+hotbar;
    ItemStack item{};bool projected=false;
    if(!hotbar_item(hotbar,item,projected)||!item.complete||item.count<=0)return false;
    GameplayEvent e{};e.kind=EventKind::drop_selected;e.value=entire?1:0;
    if(!send(e))return false;
    // Vanilla drop is locally projected, and correct server state may not echo.
    // Keep no-echo projection distinct from actual server inventory and entity
    // notifications; only explicit user action can send another drop.
    item.count=entire?0:item.count-1;if(!item.count)item={};
    hotbar_drop_items_[hotbar]=item;hotbar_drop_predictions_[hotbar]=true;
    if(container_id_==0&&container_known_&&index<slot_count_){slots_[index]=item;slot_predictions_[index]=true;}
    player_inventory_seen_[index]=false;player_inventory_known_=false;
    return true;
}
bool Gameplay::server_pickup_notice(int32_t item,int32_t player,int32_t amount){
    if(item<0||player<0||amount<=0||amount>65535)return false;
    pickup_notice_={item,player,amount,true};return true;
}
bool Gameplay::attack_entity(int32_t id,double reach){
    if(!ready_||confirm_pending_||!std::isfinite(reach)||reach<0||reach>3.0)return false;
    auto it=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState&e){return e.id==id;});
    if(it==entities_.end()||distance_sq(it->position,player_.position)>reach*reach)return false;
    GameplayEvent e{};e.kind=EventKind::attack_entity;e.value=id;return send(e);
}
bool Gameplay::send_chat(const std::string&s){
    if(!ready_||confirm_pending_||!utf8_text(s,256))return false;
    GameplayEvent e{};e.kind=EventKind::chat;e.text=s;return send(e);
}
bool Gameplay::receive_chat(const std::string&s){
    if(!utf8_text(s,1024))return false;
    if(chat_.size()>=max_chat)chat_.erase(chat_.begin());
    chat_.push_back(s);return true;
}
void Gameplay::update_chest_player_slot(size_t slot,ItemStack item,bool projected){
    if(!ordinary_container()||slot<generic_chest_slots_||slot>=slot_count_)return;
    size_t index=9+slot-generic_chest_slots_;
    player_inventory_[index]=item;player_inventory_seen_[index]=!projected;
    if(index>=36)hotbar_drop_predictions_[index-36]=false;
    player_inventory_known_=std::all_of(player_inventory_seen_.begin(),player_inventory_seen_.end(),[](bool v){return v;});
}
void Gameplay::reconcile_chest_player_slot(size_t slot,ItemStack item){
    if(!ordinary_container()||slot<9||slot>44)return;
    size_t active=generic_chest_slots_+slot-9;
    if(!same_stack(slots_[active],item)){container_known_=false;clear_predictions();}
    slots_[active]=item;slot_predictions_[active]=false;
}
bool Gameplay::open_container(int32_t id,int32_t state,size_t n,size_t chest_slots){
    if(id<0||state<0||n==0||n>max_slots||(chest_slots&&(id==0||chest_slots<9||chest_slots>54||chest_slots%9||n!=chest_slots+36)))return false;
    generic_chest_slots_=chest_slots;
    container_id_=id;container_state_=state;slot_count_=n;container_known_=false;clear_predictions();
    slots_.fill(ItemStack{});cursor_={};return true;
}
bool Gameplay::container_snapshot(int32_t id,int32_t state,const ItemStack* values,size_t n,ItemStack cursor){
    if(id!=container_id_||id<0||state<container_state_||n!=slot_count_||!values||!valid_stack(cursor))return false;
    for(size_t i=0;i<n;++i)if(!valid_stack(values[i]))return false;
    std::copy(values,values+n,slots_.begin());cursor_=cursor;container_state_=state;container_known_=true;clear_predictions();craft_result_known_=id==0&&n==46;
    if(id==0)player_inventory_snapshot(state,values,n);
    else if(ordinary_container())for(size_t i=generic_chest_slots_;i<n;++i)update_chest_player_slot(i,values[i],false);
    return true;
}
bool Gameplay::container_slot(int32_t id,int32_t state,size_t slot,ItemStack item){
    if(id!=container_id_||id<0||state<container_state_||slot>=slot_count_||!valid_stack(item))return false;
    // A server correction is authoritative. If it disagrees with a projected
    // slot, the remaining speculative state cannot safely authorize more clicks.
    const bool isolated_drop=id==0&&slot>=36&&slot<=44&&hotbar_drop_predictions_[slot-36];
    if(slot_predictions_[slot]&&!isolated_drop&&!same_stack(slots_[slot],item))container_known_=false;
    slot_predictions_[slot]=false;slots_[slot]=item;
    if(id==0&&slot==0)craft_result_known_=true;
    if(id==0)player_inventory_slot(state,slot,item);
    else update_chest_player_slot(slot,item,false);
    container_state_=state;
    return true;
}
bool Gameplay::prepare_craft_take(GameplayEvent&e)const{
    if(!ready_||confirm_pending_||!crafting_result_known()||slot_count_!=46||
       (!craft_rule_query_&&!craft_grid_query_)||!slots_[0].complete||slots_[0].count<=0||!cursor_.complete||cursor_.count!=0)return false;
    std::array<ItemStack,4> grid{};uint8_t mask=0;int32_t single=-1;unsigned occupied=0;
    for(size_t i=0;i<4;++i){
        grid[i]=slots_[i+1];
        if(!grid[i].complete||grid[i].count>1)return false;
        if(grid[i].count){single=int32_t(i+1);++occupied;mask|=uint8_t(1u<<i);}
    }
    if(!occupied)return false;
    bool grid_ok=craft_grid_query_&&craft_grid_query_(craft_grid_context_,grid,slots_[0]);
    bool single_ok=occupied==1&&craft_rule_query_&&craft_rule_query_(craft_rule_context_,slots_[single].item,slots_[0].item,slots_[0].count);
    if(!grid_ok&&!single_ok)return false;
    e={};e.kind=EventKind::click_slot;e.container=0;e.state=container_state_;e.slot=0;
    e.slot_item=slots_[0];e.carried=cursor_;e.craft_rule_verified=true;
    if(grid_ok){e.craft_input_mask=mask;e.craft_grid=grid;}
    else {e.craft_input_slot=single;e.craft_input=slots_[single];}
    ItemStack result{};return predict_craft_take(e,result);
}
bool Gameplay::can_take_crafting_result()const{GameplayEvent e{};return prepare_craft_take(e);}
bool Gameplay::request_click(int32_t slot,int32_t button,int32_t mode){
    if(slot==0&&container_id_==0){
        GameplayEvent e{};ItemStack result{};
        if(button!=0||mode!=0||!prepare_craft_take(e)||!predict_craft_take(e,result)||!send(e))return false;
        uint8_t mask=e.craft_input_mask?e.craft_input_mask:uint8_t(1u<<(e.craft_input_slot-1));
        slots_[0]={};cursor_=result;slot_predictions_[0]=true;cursor_prediction_=true;
        for(size_t i=0;i<4;++i)if(mask&(1u<<i)){slots_[i+1]={};slot_predictions_[i+1]=true;player_inventory_seen_[i+1]=false;}
        craft_result_known_=false;player_inventory_seen_[0]=false;
        player_inventory_known_=false;return true;
    }
    if(!ready_||confirm_pending_||!container_known_||slot<0||size_t(slot)>=slot_count_||
       (!ordinary_container()&&(container_id_!=0||slot<1||slot>44||(slot>=5&&slot<=8))))return false;
    GameplayEvent e{};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;
    e.slot=slot;e.button=button;e.mode=mode;e.slot_item=slots_[slot];e.carried=cursor_;e.generic_chest_slots=uint16_t(generic_chest_slots_);
    if(e.slot_item.count&&e.carried.count&&e.slot_item.item==e.carried.item&&stack_limit_query_)
        e.stack_limit=stack_limit_query_(stack_limit_context_,e.slot_item.item);
    ItemStack slot_after{},cursor_after{};
    if(!predict_player_click(e,slot_after,cursor_after)||!send(e))return false;
    // 779 uses client prediction, not the pre-1.17 click ACK protocol.
    // Store only bounded projection, no receipt or state ID is fabricated.
    slots_[slot]=slot_after;cursor_=cursor_after;
    if(container_id_==0&&slot>=36&&slot<=44)hotbar_drop_predictions_[slot-36]=false;
    slot_predictions_[slot]=true;cursor_prediction_=true;
    if(container_id_==0){player_inventory_seen_[slot]=false;player_inventory_known_=false;}
    else update_chest_player_slot(size_t(slot),slot_after,true);
    // Crafting input changes may change slot0; server must provide result.
    // We never invent recipe output or infer it from input IDs alone.
    if(container_id_==0&&slot>=1&&slot<=4){craft_result_known_=false;slot_predictions_[0]=false;player_inventory_seen_[0]=false;}
    return true;
}
bool Gameplay::server_cursor(ItemStack item){
    if(container_id_<0||!valid_stack(item))return false;
    if(cursor_prediction_&&!same_stack(cursor_,item))container_known_=false;
    cursor_=item;cursor_prediction_=false;return true;
}
bool Gameplay::invalidate_container(int32_t id){
    if(id==0)invalidate_player_inventory();
    if(id!=container_id_||id<0)return false;
    container_known_=false;clear_predictions();return true;
}
bool Gameplay::player_inventory_snapshot(int32_t state,const ItemStack* items,size_t count){
    if(state<0||!items||count!=player_inventory_.size()||(player_inventory_known_&&state<player_inventory_state_))return false;
    for(size_t i=0;i<count;++i)if(!valid_stack(items[i]))return false;
    std::copy(items,items+count,player_inventory_.begin());
    player_inventory_state_=state;player_inventory_known_=true;player_inventory_seen_.fill(true);hotbar_drop_predictions_.fill(false);
    if(ordinary_container())for(size_t i=9;i<=44;++i)reconcile_chest_player_slot(i,items[i]);
    return true;
}
bool Gameplay::player_inventory_slot(int32_t state,size_t slot,ItemStack item){
    if(state<player_inventory_state_||slot>=player_inventory_.size()||!valid_stack(item))return false;
    player_inventory_[slot]=item;player_inventory_seen_[slot]=true;player_inventory_state_=state;
    reconcile_chest_player_slot(slot,item);
    if(slot>=36&&slot<=44)hotbar_drop_predictions_[slot-36]=false;
    player_inventory_known_=std::all_of(player_inventory_seen_.begin(),player_inventory_seen_.end(),[](bool v){return v;});return true;
}
bool Gameplay::server_player_inventory_slot(size_t slot,ItemStack item){
    if(slot>=player_inventory_.size()||!valid_stack(item))return false;
    player_inventory_[slot]=item;player_inventory_seen_[slot]=true;
    if(slot>=36&&slot<=44)hotbar_drop_predictions_[slot-36]=false;
    // Without a state ID we cannot authorize clicks using the changed menu state.
    if(container_id_==0){if(slot<slot_count_)slots_[slot]=item;container_known_=false;clear_predictions();}
    else reconcile_chest_player_slot(slot,item);
    return true;
}
void Gameplay::invalidate_player_inventory_slot(size_t slot){
    if(slot>=player_inventory_.size())return;
    player_inventory_seen_[slot]=false;player_inventory_known_=false;
    if(slot>=36&&slot<=44)hotbar_drop_predictions_[slot-36]=false;
    if(container_id_==0||(ordinary_container()&&slot>=9&&slot<=44)){container_known_=false;clear_predictions();}
}
bool Gameplay::request_close_container(){
    if(!ready_||confirm_pending_||container_id_<0)return false;
    GameplayEvent e{};e.kind=EventKind::close_container;e.container=container_id_;
    if(!send(e))return false;
    return server_close_container(container_id_);
}
bool Gameplay::server_close_container(int32_t id){
    if(id!=container_id_||id<0)return false;
    container_id_=-1;container_state_=0;slot_count_=0;generic_chest_slots_=0;container_known_=false;clear_predictions();
    slots_.fill(ItemStack{});cursor_={};return true;
}
void Gameplay::advance_entities(double elapsed){
    for(auto& e:entities_){
        if(e.visual_remaining<=0)continue;
        double fraction=std::min(1.0,elapsed/e.visual_remaining);
        auto blend=[&](double a,double b){return a+(b-a)*fraction;};
        e.visual_position={blend(e.visual_position.x,e.position.x),blend(e.visual_position.y,e.position.y),blend(e.visual_position.z,e.position.z)};
        e.visual_yaw=normalize_yaw(e.visual_yaw+fraction*std::remainder(double(e.yaw)-e.visual_yaw,360.));
        e.visual_pitch=float(blend(e.visual_pitch,e.pitch));
        e.visual_remaining=std::max(0.,e.visual_remaining-elapsed);
    }
}
bool Gameplay::upsert_entity(const EntityState& entity,bool snap){
    if(!valid_entity(entity))return false;
    auto it=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState&e){return e.id==entity.id;});
    EntityState next=entity;
    next.visual_position=entity.position;next.visual_yaw=normalize_yaw(entity.yaw);next.visual_pitch=entity.pitch;next.visual_remaining=0;
    if(it!=entities_.end()){
        if(!snap&&it->type==entity.type&&distance_sq(it->visual_position,entity.position)<=64.){
            next.visual_position=it->visual_position;next.visual_yaw=it->visual_yaw;next.visual_pitch=it->visual_pitch;
            next.visual_remaining=.1; // presentation-only bounded two-tick blend
        }
        *it=next;return true;
    }
    if(entities_.size()>=max_entities)return false;
    entities_.push_back(next);return true;
}
bool Gameplay::move_entity(int32_t id,Vec3 delta){
    if(!finite(delta)||std::abs(delta.x)>16||std::abs(delta.y)>16||std::abs(delta.z)>16)return false;
    auto it=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState&e){return e.id==id;});
    if(it==entities_.end())return false;
    Vec3 p{it->position.x+delta.x,it->position.y+delta.y,it->position.z+delta.z};
    if(!valid(p))return false;
    EntityState next=*it;next.position=p;return upsert_entity(next);
}
bool Gameplay::server_entity_motion(int32_t id,Vec3 velocity,bool additive){
    if(!finite(velocity)||std::abs(velocity.x)>4096||std::abs(velocity.y)>4096||std::abs(velocity.z)>4096)return false;
    auto e=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState& x){return x.id==id;});
    if(e==entities_.end()||(additive&&!e->velocity_known))return false;
    if(additive)velocity={e->velocity.x+velocity.x,e->velocity.y+velocity.y,e->velocity.z+velocity.z};
    if(!finite(velocity)||std::abs(velocity.x)>4096||std::abs(velocity.y)>4096||std::abs(velocity.z)>4096)return false;
    e->velocity=velocity;e->velocity_known=true;return true;
}
bool Gameplay::remove_entity(int32_t id){
    auto it=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState&e){return e.id==id;});
    if(it==entities_.end())return false;
    entities_.erase(it);return true;
}
}
