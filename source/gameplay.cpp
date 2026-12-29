#include "gameplay.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <climits>

namespace mc {
namespace {
constexpr double pi=3.14159265358979323846, eps=1e-8;
constexpr double border=29999984.0, y_limit=4096.0;
constexpr size_t shape_count=8;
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
bool valid_stack(ItemStack s){return s.count>=0&&s.count<=65535&&(s.count==0?s.item==0:s.item!=0);}
bool valid_entity(const EntityState&e){return e.id>=0&&valid(e.position)&&valid_angles(e.yaw,e.pitch);}
}
void Gameplay::set_emitter(GameplayEmit emit,void* context){emit_=emit;emit_context_=context;}
void Gameplay::reset(){
    player_={}; ready_=false; confirm_pending_=false; confirm_id_=0;selected_=0; next_sequence_=0;block_ack_=0;remainder_=0;
    entities_.clear();chat_.clear();slots_.fill(ItemStack{});cursor_={};
    player_inventory_.fill(ItemStack{});player_inventory_state_=0;player_inventory_known_=false;
    container_id_=-1; container_state_=0; slot_count_=0;container_known_=false;click_pending_=false;
}
bool Gameplay::spawn(Vec3 pos,float yaw,float pitch){
    if(!valid(pos)||!valid_angles(yaw,pitch))return false;
    player_={};player_.position=pos;player_.yaw=normalize_yaw(yaw);
    player_.pitch=std::clamp(pitch,-90.0f,90.0f);ready_=true;confirm_pending_=false;remainder_=0;
    return true;
}
bool Gameplay::send(GameplayEvent& e){return emit_&&emit_(emit_context_,e);}
bool Gameplay::confirm(){
    if(!confirm_pending_)return true;
    GameplayEvent e{};e.kind=EventKind::teleport_confirm;e.value=confirm_id_;
    if(!send(e))return false;
    confirm_pending_=false;return true;
}
bool Gameplay::server_teleport(int32_t id,Vec3 pos,float yaw,float pitch,uint8_t mask){
    if(id<0||(mask&~uint8_t(31))!=0||(!ready_&&mask!=0)||!valid(pos)||!valid_angles(yaw,pitch))return false;
    if(mask&1) pos.x+=player_.position.x;
    if(mask&2) pos.y+=player_.position.y;
    if(mask&4) pos.z+=player_.position.z;
    if(mask&8) yaw=normalize_yaw(double(yaw)+player_.yaw);
    if(mask&16) pitch=static_cast<float>(double(pitch)+player_.pitch);
    if(!spawn(pos,yaw,pitch))return false;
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
    if(!confirm())return 0;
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
    if(!ready_||!w.block||!std::isfinite(reach)||reach<=0||reach>6)return out;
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
    selected_=slot;return true;
}
bool Gameplay::server_held_slot(int32_t slot){if(slot<0||slot>=9)return false;selected_=slot;return true;}
bool Gameplay::dig(EventKind action,const BlockHit&h){
    if(action!=EventKind::dig_start&&action!=EventKind::dig_cancel&&action!=EventKind::dig_finish)return false;
    if(!valid_hit(h,player_,eye_y()))return false;
    GameplayEvent e{};e.kind=action;e.hit=h;return send_sequence(e);
}
bool Gameplay::use_block(const BlockHit&h){
    if(!valid_hit(h,player_,eye_y()))return false;
    GameplayEvent e{};e.kind=EventKind::use_block;e.hit=h;return send_sequence(e);
}
bool Gameplay::swing(int32_t hand){
    if(!ready_||confirm_pending_||(hand!=0&&hand!=1))return false;
    GameplayEvent e{};e.kind=EventKind::swing;e.value=hand;return send(e);
}
bool Gameplay::punch(){
    if(!ready_||confirm_pending_)return false;
    GameplayEvent e{};e.kind=EventKind::punch;return send(e);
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
bool Gameplay::open_container(int32_t id,int32_t state,size_t n){
    if(id<0||state<0||n==0||n>max_slots)return false;
    container_id_=id;container_state_=state;slot_count_=n;container_known_=false;click_pending_=false;
    slots_.fill(ItemStack{});cursor_={};return true;
}
bool Gameplay::container_snapshot(int32_t id,int32_t state,const ItemStack* values,size_t n,ItemStack cursor){
    if(id!=container_id_||id<0||state<container_state_||n!=slot_count_||!values||!valid_stack(cursor))return false;
    for(size_t i=0;i<n;++i)if(!valid_stack(values[i]))return false;
    std::copy(values,values+n,slots_.begin());cursor_=cursor;container_state_=state;container_known_=true;click_pending_=false;
    if(id==0)player_inventory_snapshot(state,values,n);
    return true;
}
bool Gameplay::container_slot(int32_t id,int32_t state,size_t slot,ItemStack item){
    if(id!=container_id_||id<0||state<container_state_||slot>=slot_count_||!valid_stack(item))return false;
    slots_[slot]=item;
    if(id==0)player_inventory_slot(state,slot,item);
    if(click_pending_&&state>container_state_)click_slot_seen_=true;
    container_state_=state;
    if(click_slot_seen_&&click_cursor_seen_)click_pending_=false;
    return true;
}
bool Gameplay::request_click(int32_t slot,int32_t button,int32_t mode){
    // Basic pickup only; unsupported item component prediction and other click modes fail closed.
    if(!ready_||confirm_pending_||!container_known_||click_pending_||container_id_<0||slot<0||size_t(slot)>=slot_count_||
       (button!=0&&button!=1)||mode!=0||!slots_[slot].complete||!cursor_.complete)return false;
    GameplayEvent e{};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;
    e.slot=slot;e.button=button;e.mode=mode;e.slot_item=slots_[slot];e.carried=cursor_;
    if(!send(e))return false;
    click_pending_=true;click_slot_seen_=false;click_cursor_seen_=false;return true;
}
bool Gameplay::server_cursor(ItemStack item){
    if(container_id_<0||!valid_stack(item))return false;
    cursor_=item;if(click_pending_)click_cursor_seen_=true;
    if(click_slot_seen_&&click_cursor_seen_)click_pending_=false;
    return true;
}
bool Gameplay::invalidate_container(int32_t id){
    if(id==0)invalidate_player_inventory();
    if(id!=container_id_||id<0)return false;
    container_known_=false;click_pending_=false;return true;
}
bool Gameplay::player_inventory_snapshot(int32_t state,const ItemStack* items,size_t count){
    if(state<0||!items||count!=player_inventory_.size()||(player_inventory_known_&&state<player_inventory_state_))return false;
    for(size_t i=0;i<count;++i)if(!valid_stack(items[i]))return false;
    std::copy(items,items+count,player_inventory_.begin());
    player_inventory_state_=state;player_inventory_known_=true;return true;
}
bool Gameplay::player_inventory_slot(int32_t state,size_t slot,ItemStack item){
    if(!player_inventory_known_||state<player_inventory_state_||slot>=player_inventory_.size()||!valid_stack(item))return false;
    player_inventory_[slot]=item;player_inventory_state_=state;return true;
}
bool Gameplay::request_close_container(){
    if(!ready_||confirm_pending_||container_id_<0)return false;
    GameplayEvent e{};e.kind=EventKind::close_container;e.container=container_id_;
    if(!send(e))return false;
    return server_close_container(container_id_);
}
bool Gameplay::server_close_container(int32_t id){
    if(id!=container_id_||id<0)return false;
    container_id_=-1;container_state_=0;slot_count_=0;container_known_=false;click_pending_=false;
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
bool Gameplay::remove_entity(int32_t id){
    auto it=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState&e){return e.id==id;});
    if(it==entities_.end())return false;
    entities_.erase(it);return true;
}
}
