#include "gameplay.hpp"
#include "component_hash.hpp"
#include "chat_utf8.hpp"
#include "glide_physics.hpp"
#include "item_extra_hash.hpp"
#include "context_collision.hpp"
#include "entity_target_bounds.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <climits>

namespace mc {
bool LodestoneTarget::bounded()const{
    return target_known?(item_resource_key(dimension)&&pos.x>=-33554432&&pos.x<=33554431&&pos.z>=-33554432&&pos.z<=33554431&&pos.y>=-2048&&pos.y<=2047):(dimension.empty()&&!pos.x&&!pos.y&&!pos.z);
}
namespace {
constexpr double pi=3.14159265358979323846, eps=1e-8;
constexpr double border=29999984.0, y_limit=4096.0;
constexpr size_t shape_count=16;
// Vanilla AbstractContainerMenu.incrementStateId() wraps its 15-bit counter
// (matching 26.4.1 witness: (stateId + 1) & 32767).  Serial comparisons
// accept same or forward values, including wrap, but reject ambiguous halves.
constexpr bool valid_menu_state(int32_t state){return state>=0&&state<=32767;}
constexpr bool menu_state_not_older(int32_t state,int32_t prior){
    return valid_menu_state(state)&&valid_menu_state(prior)&&((uint32_t(state)-uint32_t(prior))&32767u)<16384u;
}
bool finite(Vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
bool valid(Vec3 p){return finite(p)&&std::abs(p.x)<=border&&std::abs(p.z)<=border&&std::abs(p.y)<=y_limit;}
bool valid_angles(float yaw,float pitch){return std::isfinite(yaw)&&std::isfinite(pitch);}
float normalize_yaw(double n){return static_cast<float>(std::remainder(n,360.0));}
float clean_look(float x){return std::isfinite(x)?std::clamp(x,-720.0f,720.0f):0.0f;}
double clean_axis(float x){return std::isfinite(x)?std::clamp(double(x),-1.0,1.0):0.0;}
int32_t floor_block(double x){return static_cast<int32_t>(std::floor(x));}
Box aabb(Vec3 p,bool crouch,bool swim=false,double scale=1){const double half=.3*scale;return {p.x-half,p.y,p.z-half,p.x+half,p.y+(swim?.6:crouch?1.5:1.8)*scale,p.z+half};}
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
      b.min_x>=-.25&&b.min_z>=-.25&&b.min_y>=-.25&&b.max_x<=1.25&&b.max_z<=1.25&&b.max_y<=2&&
      b.min_x<b.max_x&&b.min_y<b.max_y&&b.min_z<b.max_z&&
      int(b.min_x<0||b.max_x>1)+int(b.min_y<0||b.max_y>1)+int(b.min_z<0||b.max_z>1)<=1;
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
bool bounded_cells(int32_t x0,int32_t x1,int32_t y0,int32_t y1,int32_t z0,int32_t z1){
    const int64_t x=int64_t(x1)-x0+1,y=int64_t(y1)-y0+1,z=int64_t(z1)-z0+1;
    return x>0&&y>0&&z>0&&x<=8192&&y<=8192&&z<=8192&&x*y*z<=8192;
}
template<class Callback> bool visit_collision(const WorldQuery&w,const Box&b,double feet,Callback f){
    // Shapes may extend one block upwards. Search enough below the box and never
    // allocate a temporary collider vector. Per-tick displacement is limited to 4 b.
    int32_t x0=floor_block(b.min_x-eps),x1=floor_block(b.max_x+eps);
    int32_t base_y0=floor_block(b.min_y-eps),y0=base_y0-1,y1=floor_block(b.max_y+eps);
    int32_t z0=floor_block(b.min_z-eps),z1=floor_block(b.max_z+eps);
    // Signed verified extensions are at most a quarter block, so do not even
    // query an adjacent owner band unless the swept body reaches that strip.
    const int32_t scan_x0=x0-int(b.min_x<=x0+.25+eps),scan_x1=x1+int(b.max_x>=x1+.75-eps),scan_y1=y1+int(b.max_y>=y1+.75-eps);
    const int32_t scan_z0=z0-int(b.min_z<=z0+.25+eps),scan_z1=z1+int(b.max_z>=z1+.75-eps);
    if(!bounded_cells(scan_x0,scan_x1,y0,scan_y1,scan_z0,scan_z1))return false;
    for(int32_t x=scan_x0;x<=scan_x1;++x)for(int32_t y=y0;y<=scan_y1;++y)for(int32_t z=scan_z0;z<=scan_z1;++z){
        // Ordinary bound plus the old below-cell search for tall collisions.
        // Only verified cardinal protrusions can enter through another side;
        // never visit diagonal owner cells for the bounded single-axis shapes.
        const uint8_t side=uint8_t((x<x0?2:x>x1?1:0)|(y>y1?4:0)|(z<z0?32:z>z1?16:0));
        if(side&&((side&(side-1))||y<base_y0))continue;
        auto cell=get_cell(w,x,y,z);
        if(side&&(!cell.loaded||!(cell.shape_overhang&side)))continue;
        Box shapes[shape_count];size_t n=0;
        if(!local_context_shapes(w,cell,feet,y,shapes,shape_count,n))n=shapes_for(w,cell,shapes);
        for(size_t i=0;i<n;++i)f(translated(shapes[i],x,y,z));
    }return true;
}
double sweep(const WorldQuery&w,const Box&b,int axis,double delta){
    if(std::abs(delta)<eps)return 0;
    Box broad=b;
    if(delta>0){
        if(axis==0)broad.max_x+=delta;else if(axis==1)broad.max_y+=delta;else broad.max_z+=delta;
    }else{
        if(axis==0)broad.min_x+=delta;else if(axis==1)broad.min_y+=delta;else broad.min_z+=delta;
    }
    const bool scanned=visit_collision(w,broad,b.min_y,[&](const Box& c){
        if(!overlaps(b,c,(axis+1)%3)||!overlaps(b,c,(axis+2)%3))return;
        if(delta>0&&hi(b,axis)<=lo(c,axis)+eps)delta=std::min(delta,std::max(0.0,lo(c,axis)-hi(b,axis)));
        else if(delta<0&&lo(b,axis)>=hi(c,axis)-eps)delta=std::max(delta,std::min(0.0,hi(c,axis)-lo(b,axis)));
    });
    return scanned?delta:0;
}
bool clear_box(const WorldQuery&w,const Box&b){
    bool clear=true;const bool scanned=visit_collision(w,b,b.min_y,[&](const Box&c){if(overlaps(b,c,0)&&overlaps(b,c,1)&&overlaps(b,c,2))clear=false;});return scanned&&clear;
}
bool supported(const WorldQuery&w,const Box& b){return sweep(w,b,1,-.05)>-.05+eps;}
bool loaded_at(const WorldQuery&w,Vec3 p){return get_cell(w,floor_block(p.x),floor_block(p.y),floor_block(p.z)).loaded;}
// A normal standing/crouched body intersects at most 2x3x2 cells.
// Larger actual scale attributes use the same bounded cell traversal. Sample
// the interior rather than just the feet center. Known stacked water
// is continuous; missing metadata cannot establish dry contact.
struct FluidContact {bool water=false,lava=false,known=true;int8_t bubble=0;};
FluidContact fluid_contact(const WorldQuery&w,const Box&b){
    FluidContact result;
    const int32_t x0=floor_block(b.min_x+eps),x1=floor_block(b.max_x-eps),y0=floor_block(b.min_y+eps),y1=floor_block(b.max_y-eps),z0=floor_block(b.min_z+eps),z1=floor_block(b.max_z-eps);
    if(!bounded_cells(x0,x1,y0,y1,z0,z1)){result.known=false;return result;}
    for(int32_t x=x0;x<=x1;++x)for(int32_t y=y0;y<=y1;++y)for(int32_t z=z0;z<=z1;++z){
        const auto c=get_cell(w,x,y,z);
        auto valid_fluid=[](const BlockCell& v){return v.loaded&&v.fluid_metadata_known&&std::isfinite(v.water_height)&&v.water_height>=0&&v.water_height<=1&&std::isfinite(v.lava_height)&&v.lava_height>=0&&v.lava_height<=1;};
        if(!valid_fluid(c)){result.known=false;continue;}
        for(unsigned kind=0;kind<2;++kind){
            double height=kind?c.lava_height:c.water_height;if(height<=0)continue;
            if(b.min_y>=y+height-eps&&height<1){
                auto above=get_cell(w,x,y+1,z);
                if(!valid_fluid(above))result.known=false;
                else if((kind?above.lava_height:above.water_height)>0)height=1;
            }
            if(b.min_y<y+height-eps&&b.max_y>y+eps){
                if(kind)result.lava=true;
                else {result.water=true;if(c.bubble>=-1&&c.bubble<=1&&c.bubble)result.bubble=c.bubble;}
            }
        }
    }
    return result;
}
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
bool valid_hit(const BlockHit&h,const PlayerState&p,double ey,double reach){
    if(!h.hit||!valid(h.point)||uint8_t(h.face)>5||std::abs(double(h.block.x))>border||
       std::abs(double(h.block.z))>border||std::abs(double(h.block.y))>y_limit)return false;
    if(h.point.x<h.block.x-.25-eps||h.point.x>h.block.x+1.25+eps||h.point.z<h.block.z-.25-eps||
       h.point.z>h.block.z+1.25+eps||h.point.y<h.block.y-.25-eps||h.point.y>h.block.y+2+eps)return false;
    return distance_sq(h.point,{p.position.x,ey,p.position.z})<=reach*reach+eps;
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
bool same_enchants(const std::vector<EnchantValue>& a,const std::vector<EnchantValue>& b){return a.size()==b.size()&&std::is_permutation(a.begin(),a.end(),b.begin());}
bool same_components(const ItemStack& a,const ItemStack& b){return a.item==b.item&&a.complete==b.complete&&a.component_flags==b.component_flags&&a.removed_flags==b.removed_flags&&a.unknown_removed==b.unknown_removed&&a.max_stack_size==b.max_stack_size&&a.max_damage==b.max_damage&&a.damage==b.damage&&a.potion_present==b.potion_present&&a.potion_base_present==b.potion_base_present&&a.potion_id==b.potion_id&&a.potion_color_present==b.potion_color_present&&a.potion_color==b.potion_color&&a.potion_simple==b.potion_simple&&a.use_effects_present==b.use_effects_present&&a.use_effects_removed==b.use_effects_removed&&a.use_effects_can_sprint==b.use_effects_can_sprint&&a.use_effects_vibrations==b.use_effects_vibrations&&a.use_effects_speed==b.use_effects_speed&&(!a.use_effects_present||(a.use_effects_hash_known==b.use_effects_hash_known&&a.use_effects_hash==b.use_effects_hash))&&a.use_cooldown_present==b.use_cooldown_present&&a.use_cooldown_seconds==b.use_cooldown_seconds&&a.use_cooldown_group==b.use_cooldown_group&&((!a.lodestone&&!b.lodestone)||(a.lodestone&&b.lodestone&&*a.lodestone==*b.lodestone))&&a.map_present==b.map_present&&a.map_id==b.map_id&&a.map_post_present==b.map_post_present&&a.map_post==b.map_post&&a.base_color_present==b.base_color_present&&a.base_color==b.base_color&&a.dyed_color_present==b.dyed_color_present&&a.dyed_color==b.dyed_color&&a.trim_present==b.trim_present&&a.trim_material==b.trim_material&&a.trim_pattern==b.trim_pattern&&a.book_default_content==b.book_default_content&&((!a.book&&!b.book)||(a.book&&b.book&&a.book_hash_known==b.book_hash_known&&(a.book_hash_known?a.book_hash==b.book_hash&&a.book->written==b.book->written:(a.book==b.book||*a.book==*b.book))))&&a.banner_present==b.banner_present&&a.banner_layers==b.banner_layers&&a.extra_component_flags==b.extra_component_flags&&a.extra_removed_flags==b.extra_removed_flags&&a.custom_name_length==b.custom_name_length&&a.custom_name==b.custom_name&&a.repair_cost==b.repair_cost&&a.enchant_present==b.enchant_present&&a.stored_enchant_present==b.stored_enchant_present&&same_enchants(a.enchantments,b.enchantments)&&same_enchants(a.stored_enchantments,b.stored_enchantments);}
bool same_stack(const ItemStack& a,const ItemStack& b){return a.count==b.count&&same_components(a,b);}
bool valid_stack(const ItemStack& s){return s.count>=0&&s.count<=65535&&(s.count==0?s.item==0:s.item!=0)&&(!s.book||(s.count>0&&s.book->bounded()))&&(!s.lodestone||(s.count>0&&s.lodestone->bounded()))&&(!s.use_effects_present||(!s.use_effects_removed&&std::isfinite(s.use_effects_speed)&&s.use_effects_speed>=0&&s.use_effects_speed<=1));}
bool valid_entity(const EntityState&e){return e.id>=0&&valid(e.position)&&valid_angles(e.yaw,e.pitch);}
}
bool observed_stack_equal(const ItemStack& a,const ItemStack& b){
    if(!valid_stack(a)||!valid_stack(b)||!a.hashable()||!b.hashable()||!same_stack(a,b))return false;
    if(a.book&&(!b.book||!(*a.book==*b.book)))return false;
    if(a.potion_present&&a.potion_hash!=b.potion_hash)return false;
    if(a.use_effects_present&&a.use_effects_hash!=b.use_effects_hash)return false;
    if(a.use_cooldown_present&&a.use_cooldown_hash!=b.use_cooldown_hash)return false;
    if(a.lodestone&&a.lodestone_hash!=b.lodestone_hash)return false;
    if(a.trim_present&&a.trim_hash!=b.trim_hash)return false;
    if(a.banner_present&&a.banner_hash!=b.banner_hash)return false;
    if(a.enchant_present&&a.enchant_hash!=b.enchant_hash)return false;
    if(a.stored_enchant_present&&a.stored_enchant_hash!=b.stored_enchant_hash)return false;
    return true;
}
size_t drag_menu_slot_count(const GameplayEvent&e){
    if(e.container<0)return 0;
    if(e.container==0)return e.generic_chest_slots?0:46;
    if(ordinary_storage_size(e.generic_chest_slots))return e.generic_chest_slots+36;
    if(e.generic_chest_slots)return 0;
    if(e.mount_menu)return ((e.mount_kind==1&&e.mount_columns<=5)||(e.mount_kind==2&&!e.mount_columns))?38+3*size_t(e.mount_columns):0;
    if(e.crafting_table_menu)return 46;
    if(e.enchant_menu||e.stonecut_menu)return 38;
    if(e.furnace_menu||e.merchant_menu||e.anvil_menu||e.grindstone_menu||e.cartography_menu)return 39;
    if(e.smith_menu||e.loom_menu)return 40;
    if(e.brewing_menu)return 41;
    if(e.beacon_menu)return 37;
    return 0;
}
bool drag_target_slot_allowed(const GameplayEvent&e,size_t slot){
    const size_t n=drag_menu_slot_count(e);
    if(slot>=n)return false;
    if(e.container==0)return (slot>=1&&slot<=4)||(slot>=9&&slot<=44);
    if(e.generic_chest_slots)return !e.shulker_menu||slot>=e.generic_chest_slots||e.storage_insert_verified;
    if(e.mount_menu)return slot>=2;
    if(e.crafting_table_menu)return slot>0;
    return slot>=n-36;
}
bool predict_drag_end(const GameplayEvent&e,std::vector<SlotChange>& changes,ItemStack& cursor_after){
    const size_t n=drag_menu_slot_count(e);
    if(e.kind!=EventKind::click_slot||e.state<0||e.mode!=5||e.slot!=-999||(e.button!=2&&e.button!=6)||!n||e.transfer_before.size()!=n||
       !e.carried.hashable()||!valid_stack(e.carried)||!e.carried.count||!e.stack_limit||e.stack_limit>65535||uint32_t(e.carried.count)>e.stack_limit||e.drag_slots.size()>size_t(e.carried.count))return false;
    ItemStack remaining=e.carried;std::vector<SlotChange> result;std::array<bool,90> used{};
    const int32_t per=e.drag_slots.empty()?0:e.button==6?1:e.carried.count/int32_t(e.drag_slots.size());
    for(size_t index:e.drag_slots){
        if(!drag_target_slot_allowed(e,index)||used[index])return false;
        used[index]=true;ItemStack current=e.transfer_before[index];
        if(!current.hashable()||!valid_stack(current)||(current.count&&!same_components(current,e.carried))||uint32_t(current.count)>=e.stack_limit)return false;
        int32_t amount=std::min({per,remaining.count,int32_t(e.stack_limit)-current.count});
        if(amount<=0)return false;
        if(!current.count){current=e.carried;current.count=0;}current.count+=amount;remaining.count-=amount;
        result.push_back({uint16_t(index),std::move(current)});
    }
    if(!remaining.count)remaining={};
    std::sort(result.begin(),result.end(),[](const SlotChange&a,const SlotChange&b){return a.slot<b.slot;});
    changes.swap(result);cursor_after=std::move(remaining);return true;
}
bool predict_pickup_all(const GameplayEvent&e,std::vector<SlotChange>& changes,ItemStack& cursor_after){
    const bool player=e.container==0;const size_t storage=e.generic_chest_slots,n=drag_menu_slot_count(e);
    const bool workstation=!player&&!storage&&n>=37;
    if(e.kind!=EventKind::click_slot||e.container<0||e.mode!=6||e.state<0||(e.button!=0&&e.button!=1)||
       (!n||(player?storage!=0:!ordinary_storage_size(storage)&&!workstation))||e.slot<0||size_t(e.slot)>=n||
       (player&&(e.slot<9||e.slot>44))||(workstation&&size_t(e.slot)<n-36)||e.transfer_before.size()!=n||
       e.transfer_before[size_t(e.slot)].count||!e.carried.hashable()||!valid_stack(e.carried)||!e.carried.count||
       !e.stack_limit||e.stack_limit>65535||uint32_t(e.carried.count)>=e.stack_limit)return false;
    auto slots=e.transfer_before;ItemStack cursor=e.carried;
    for(size_t i=0;i<n;++i){
        auto& current=slots[i];if(!valid_stack(current))return false;
        if(!current.count||current.item!=cursor.item)continue;
        if(!current.hashable())return false;
        // Player equipment/crafting auxiliary slots have special removal rules.
        // Do not guess whether a same-stack candidate is eligible there.
        if(((player&&(i<9||i>44))||(workstation&&i<n-36))&&same_components(current,cursor))return false;
        if(same_components(current,cursor)&&uint32_t(current.count)>e.stack_limit)return false;
    }
    for(unsigned pass=0;pass<2&&uint32_t(cursor.count)<e.stack_limit;++pass){
        for(size_t offset=0;offset<n&&uint32_t(cursor.count)<e.stack_limit;++offset){
            size_t i=e.button?n-1-offset:offset;auto& current=slots[i];
            if(!current.count||!same_components(current,cursor)||(pass==0&&uint32_t(current.count)==e.stack_limit))continue;
            int32_t take=std::min(current.count,int32_t(e.stack_limit)-cursor.count);
            if(take<=0)continue;
            current.count-=take;cursor.count+=take;if(!current.count)current={};
        }
    }
    std::vector<SlotChange> result;
    for(size_t i=0;i<n;++i)if(!same_stack(slots[i],e.transfer_before[i]))result.push_back({uint16_t(i),slots[i]});
    if(result.empty())return false;
    changes.swap(result);cursor_after=cursor;return true;
}
namespace {
// Independently verified Vanilla quickMoveStack input routing. Result slots
// are reserved for their own exact transactional predictors.
struct WorkstationLayout {size_t n=0;uint16_t inputs=0,single=0;bool reverse_out=false;};
WorkstationLayout workstation_layout(const GameplayEvent&e){
    const unsigned kinds=unsigned(e.crafting_table_menu)+e.anvil_menu+e.grindstone_menu+e.cartography_menu+e.merchant_menu+e.smith_menu+e.loom_menu+e.enchant_menu+e.beacon_menu+e.brewing_menu;
    if(kinds!=1||e.generic_chest_slots||e.furnace_menu||e.stonecut_menu)return {};
    if(e.crafting_table_menu)return {46,0x3fe,0,false};
    if(e.anvil_menu||e.grindstone_menu||e.cartography_menu||e.merchant_menu)return {39,3,0,false};
    if(e.smith_menu||e.loom_menu)return {40,7,0,false};
    if(e.enchant_menu)return {38,3,1,true};
    if(e.beacon_menu)return {37,1,1,true};
    if(e.brewing_menu)return {41,31,7,true};
    return {};
}
bool predict_workstation_quick(const GameplayEvent&e,std::vector<SlotChange>& changes){
    const auto layout=workstation_layout(e);const size_t n=layout.n,base=n>=36?n-36:0;
    if(!base||e.kind!=EventKind::click_slot||e.container<=0||e.state<0||e.mode!=1||e.button||e.slot<0||size_t(e.slot)>=n||e.transfer_before.size()!=n||!e.stack_limit||e.stack_limit>65535||!e.carried.hashable()||e.carried.count)return false;
    const size_t source=size_t(e.slot);if(source<base&&!(layout.inputs&(1u<<source)))return false;
    auto slots=e.transfer_before;for(const auto& item:slots)if(!valid_stack(item)||item.item>INT32_MAX)return false;
    auto& from=slots[source];if(!from.count||!from.hashable()||uint32_t(from.count)>e.stack_limit||!same_stack(from,e.slot_item))return false;
    auto transfer=[&](size_t first,size_t last,bool reverse,uint16_t mask)->int{
        const int32_t before=from.count;
        for(unsigned pass=0;pass<2&&from.count;++pass){
            for(size_t offset=0;offset<last-first&&from.count;++offset){
                size_t i=reverse?last-1-offset:first+offset;if(i==source||(mask&&!(mask&(1u<<i))))continue;
                auto& dest=slots[i];const int32_t capacity=i<base&&(layout.single&(1u<<i))?1:int32_t(e.stack_limit);
                if(pass==0){if(!dest.count||dest.item!=from.item)continue;if(!dest.hashable())return -1;if(!same_components(dest,from))continue;if(dest.count>capacity)return -1;}
                else if(dest.count)continue;
                int32_t take=std::min(from.count,capacity-dest.count);if(take<=0)continue;
                if(!dest.count){dest=from;dest.count=0;}dest.count+=take;from.count-=take;
                // Vanilla moveItemStackTo breaks after the first eligible
                // empty slot, even when its special stack cap is one.
                if(pass==1)break;
            }
        }
        return before!=from.count?1:0;
    };
    int moved=0;
    if(source<base){if(e.workstation_route||e.workstation_input_mask)return false;moved=transfer(base,n,layout.reverse_out,0);}
    else{
        if(e.workstation_route==1||e.workstation_route==3){
            if(!e.workstation_input_mask||(e.workstation_input_mask&~layout.inputs)||e.merchant_menu||(e.workstation_route==1&&e.crafting_table_menu)||((e.anvil_menu||e.grindstone_menu)&&e.workstation_input_mask!=layout.inputs)||((e.cartography_menu||e.loom_menu||e.enchant_menu||e.beacon_menu)&&(e.workstation_input_mask&(e.workstation_input_mask-1)))||(e.brewing_menu&&e.workstation_input_mask!=7&&e.workstation_input_mask!=8&&e.workstation_input_mask!=16)||(e.workstation_route==3&&(!e.crafting_table_menu||e.workstation_input_mask!=layout.inputs)))return false;
            moved=transfer(0,base,false,e.workstation_input_mask);if(moved<0)return false;
            if(!moved&&e.workstation_route==3)moved=transfer(source<base+27?base+27:base,source<base+27?n:base+27,false,0);
        }else if(e.workstation_route==2&&!e.workstation_input_mask&&!e.enchant_menu&&!e.anvil_menu&&!e.grindstone_menu&&!e.crafting_table_menu)moved=transfer(source<base+27?base+27:base,source<base+27?n:base+27,false,0);
        else return false;
    }
    if(moved<=0)return false;
    if(!from.count)from={};
    std::vector<SlotChange> result;for(size_t i=0;i<n;++i)if(!same_stack(slots[i],e.transfer_before[i]))result.push_back({uint16_t(i),slots[i]});changes.swap(result);return true;
}
}
bool predict_generic_transfer(const GameplayEvent&e,std::vector<SlotChange>& changes){
    if(e.mode==1&&workstation_layout(e).n)return predict_workstation_quick(e,changes);
    const bool player=e.container==0,furnace=e.container>0&&e.furnace_menu&&!e.generic_chest_slots;
    const size_t storage=e.generic_chest_slots,n=drag_menu_slot_count(e);
    const bool workstation=!player&&!storage&&!furnace&&n>=37;
    const bool stonecut=workstation&&e.stonecut_menu&&n==38;
    if(e.kind!=EventKind::click_slot||e.container<0||e.state<0||(!n||(player?storage!=0:!furnace&&!ordinary_storage_size(storage)&&!workstation))||
       e.slot<0||size_t(e.slot)>=n||(player&&(e.slot<5||e.slot>45))||e.transfer_before.size()!=n||!e.carried.hashable()||e.carried.count||e.carried.item||
       (e.mode!=1&&e.mode!=2)||(workstation&&!(stonecut&&e.mode==1&&e.slot!=1)&&(e.mode!=2||size_t(e.slot)<n-36)))return false;
    auto slots=e.transfer_before;for(const auto& item:slots)if(!valid_stack(item)||item.item>INT32_MAX)return false;
    auto& from=slots[size_t(e.slot)];if(!from.hashable())return false;
    if(e.mode==2){
        if(e.button<0||(e.button>8&&!(player&&e.button==40)))return false;
        if(furnace&&e.slot<3)return false; // primary restricted slots use explicit ordinary clicks
        size_t dest=e.button==40?45:(player?36:n-9)+size_t(e.button);
        if(dest==size_t(e.slot)||!slots[dest].hashable()||same_stack(from,slots[dest]))return false;
        if(player&&e.slot>=5&&e.slot<=8&&!e.equipment_slot_verified)return false;
        if(e.shulker_menu&&size_t(e.slot)<storage&&slots[dest].count&&!e.storage_insert_verified)return false;
        std::swap(from,slots[dest]);
    }else{
        if(e.button!=0||(player&&!e.player_transfer_verified)||!from.count||!e.stack_limit||e.stack_limit>65535||uint32_t(from.count)>e.stack_limit)return false;
        const bool reverse=furnace?e.slot==2:!player&&size_t(e.slot)<storage;
        if(e.shulker_menu&&!reverse&&!e.storage_insert_verified)return false;
        size_t first=player?(e.slot<36?36:9):(reverse?storage:0),last=player?(e.slot<36?45:36):(reverse?n:storage);
        if(furnace){
            if(e.slot<3){first=3;last=39;}
            else if(e.furnace_transfer_route==0||e.furnace_transfer_route==1){first=size_t(e.furnace_transfer_route);last=first+1;}
            else if(e.furnace_transfer_route==2){first=e.slot<30?30:3;last=e.slot<30?39:30;}
            else return false;
        }
        if(stonecut){
            if(e.slot==0){first=2;last=38;}
            else if(e.stonecut_transfer_route==0){first=0;last=1;}
            else if(e.stonecut_transfer_route==1){first=e.slot<29?29:2;last=e.slot<29?38:29;}
            else return false;
        }
        if(player){
            if(e.slot<=8||e.slot==45){
                if(e.slot<=8&&!e.equipment_slot_verified)return false;
                first=9;last=45;
            }else if(e.equipment_target>=5&&e.equipment_target<=8&&!slots[size_t(e.equipment_target)].count){
                first=size_t(e.equipment_target);last=first+1;
            }else if(e.equipment_target==45&&!slots[45].count){first=45;last=46;}
            else if(e.equipment_target!=-1&&e.equipment_target!=0&&e.equipment_target!=45&&(e.equipment_target<5||e.equipment_target>8))return false;
        }
        // Vanilla generic storage transfer: player destination reverse, storage forward.
        for(unsigned pass=0;pass<2&&from.count;++pass){
            for(size_t offset=0;offset<last-first&&from.count;++offset){
                size_t i=reverse?last-1-offset:first+offset;auto& dest=slots[i];
                if(pass==0){if(!dest.count||dest.item!=from.item)continue;if(!dest.hashable())return false;if(!same_components(dest,from))continue;if(uint32_t(dest.count)>e.stack_limit)return false;}
                else if(dest.count)continue;
                const int32_t capacity=player&&i>=5&&i<=8?1:int32_t(e.stack_limit);
                int32_t take=std::min(from.count,capacity-dest.count);
                if(take>0){if(!dest.count){dest=from;dest.count=0;}dest.count+=take;from.count-=take;}
            }
        }
        if(!from.count)from={};
    }
    std::vector<SlotChange> result;
    for(size_t i=0;i<n;++i)if(!same_stack(slots[i],e.transfer_before[i]))result.push_back({uint16_t(i),slots[i]});
    if(result.empty())return false;
    changes.swap(result);return true;
}
bool predict_player_click(const GameplayEvent&e,ItemStack& slot_after,ItemStack& cursor_after){
    const bool player=e.container==0&&e.generic_chest_slots==0&&e.slot>=1&&e.slot<=45&&(!(e.slot>=5&&e.slot<=8)||e.equipment_slot_verified);
    const bool ench=e.container>0&&e.enchant_menu&&e.slot>=0&&e.slot<38&&(e.slot>=2||!e.carried.count||(e.enchant_input_verified&&(e.slot==1||e.carried.count==1||e.button==1)));
    const bool merchant=e.container>0&&e.merchant_menu&&e.slot>=0&&e.slot<39&&e.slot!=2&&(e.slot>=3||!e.carried.count||e.merchant_input_verified);
    const bool anvil=e.container>0&&e.anvil_menu&&e.slot>=0&&e.slot<39&&e.slot!=2&&(e.slot>=3||e.slot==0||!e.carried.count||e.anvil_repair_input_verified);
    const bool smith=e.container>0&&e.smith_menu&&e.slot>=0&&e.slot<40&&e.slot!=3&&(e.slot>=4||!e.carried.count||(e.smith_input_verified&&(e.slot!=1||e.carried.count==1||e.button==1)));
    const bool loom=e.container>0&&e.loom_menu&&e.slot>=0&&e.slot<40&&e.slot!=3&&(e.slot>=4||!e.carried.count||e.loom_input_verified);
    const bool beacon=e.container>0&&e.beacon_menu&&e.slot>=0&&e.slot<37&&(e.slot>=1||!e.carried.count||e.beacon_input_verified);
    const bool cart=e.container>0&&e.cartography_menu&&e.slot>=0&&e.slot<39&&e.slot!=2&&(e.slot>=3||!e.carried.count||e.cartography_input_verified);
    const bool grind=e.container>0&&e.grindstone_menu&&e.slot>=0&&e.slot<39&&e.slot!=2&&(e.slot>=3||!e.carried.count||(e.grindstone_input_verified&&(e.carried.count==1||e.button==1)));
    const bool brew=e.container>0&&e.brewing_menu&&e.slot>=0&&e.slot<41&&(e.slot>=5||!e.carried.count||(e.brew_input_verified&&(e.slot>=3||e.button==1||e.carried.count==1)));
    const bool stonecut=e.container>0&&e.stonecut_menu&&e.slot>=0&&e.slot<38&&e.slot!=1&&(e.slot>=2||!e.carried.count||e.stonecut_result_verified);
    const bool table=e.container>0&&e.crafting_table_menu&&e.slot>=1&&e.slot<46;
    const bool furnace=e.container>0&&e.furnace_menu&&!e.generic_chest_slots&&e.slot>=0&&e.slot<39&&(e.slot>=3||(!e.carried.count&&e.slot_item.count)||(e.slot<2&&e.carried.count&&e.furnace_input_verified));
    const bool mount_gear=e.container>0&&e.mount_menu&&e.slot>=0&&e.slot<2&&e.mount_gear_verified;
    const bool mount=e.container>0&&e.mount_menu&&e.slot>=0&&size_t(e.slot)<drag_menu_slot_count(e)&&(e.slot>=2||mount_gear);
    const bool chest=e.container>0&&ordinary_storage_size(e.generic_chest_slots)&&e.slot>=0&&e.slot<int(e.generic_chest_slots)+36&&(!e.shulker_menu||e.slot>=e.generic_chest_slots||!e.carried.count||e.storage_insert_verified);
    const size_t menu_n=drag_menu_slot_count(e);
    const bool mapped_player=e.container>0&&menu_n>=37&&e.slot>=0&&size_t(e.slot)>=menu_n-36&&size_t(e.slot)<menu_n;
    const bool outside=e.container>=0&&e.slot==-999&&e.mode==0&&e.carried.count;
    if(e.kind!=EventKind::click_slot||(!outside&&!player&&!mount&&!chest&&!furnace&&!table&&!stonecut&&!brew&&!smith&&!grind&&!cart&&!beacon&&!loom&&!anvil&&!merchant&&!ench)||e.state<0||
       (e.button!=0&&e.button!=1)||(e.mode!=0&&e.mode!=4)||
       !valid_stack(e.slot_item)||!valid_stack(e.carried)||!e.slot_item.hashable()||!e.carried.hashable()||
       e.slot_item.item>INT32_MAX||e.carried.item>INT32_MAX||(!e.slot_item.count&&!e.carried.count))return false;
    // Drop is an explicit ordinary click, never an unsolicited local item spawn.
    if(outside){
        if(e.slot_item.count)return false;
        slot_after={};cursor_after=e.carried;cursor_after.count=e.button?cursor_after.count-1:0;
        if(!cursor_after.count)cursor_after={};
        return true;
    }
    if(e.mode==4){
        // THROW only from ordinary slots, not a result slot or special workstation.
        if((!player&&!mount&&!chest&&!mapped_player)||mount_gear||e.carried.count||!e.slot_item.count)return false;
        slot_after=e.slot_item;slot_after.count=e.button?0:slot_after.count-1;
        if(!slot_after.count)slot_after={};
        cursor_after={};return true;
    }
    ItemStack slot=e.carried,cursor=e.slot_item;
    const bool armor=mount_gear||(player&&e.slot>=5&&e.slot<=8)||(furnace&&e.slot==1&&e.furnace_bucket)||(beacon&&e.slot==0);
    if(armor&&e.carried.count>1&&!e.slot_item.count){
        slot.count=1;cursor=e.carried;--cursor.count;slot_after=slot;cursor_after=cursor;return true;
    }
    if(armor&&e.slot_item.count&&e.carried.count>1)return false;
    if((e.brewing_menu&&e.slot<3&&e.slot_item.count&&e.carried.count)||(e.grindstone_menu&&e.slot<2&&e.slot_item.count&&e.carried.count>1))return false;
    if(e.slot_item.count&&e.carried.count&&same_components(e.slot_item,e.carried)){
        const uint32_t limit=armor?1:e.stack_limit;
        if(!limit||limit>65535||uint32_t(e.slot_item.count)>=limit||uint32_t(e.carried.count)>limit)return false;
        int32_t transfer=e.button==1?1:std::min(e.carried.count,int32_t(limit)-e.slot_item.count);
        slot=e.slot_item;slot.count+=transfer;cursor=e.carried;cursor.count-=transfer;
    }else if(e.button==1){
        if(!e.carried.count){
            // Take ceil(n/2), leave floor(n/2).
            slot=e.slot_item;slot.count/=2;cursor=e.slot_item;cursor.count-=slot.count;
        }else if(!e.slot_item.count){
            // Put one of the known carried items into an unrestricted empty slot.
            slot=e.carried;slot.count=1;cursor=e.carried;--cursor.count;
        }else if(!player&&!mount&&!chest&&!mapped_player)return false; // restricted workstation placement not proven
        // Ordinary differing item right-click is the same bounded swap as left-click.
    }
    if(!slot.count)slot={};
    if(!cursor.count)cursor={};
    slot_after=slot;cursor_after=cursor;return true;
}
bool predict_merchant_take(const GameplayEvent&e,ItemStack& result){
    if(e.kind!=EventKind::click_slot||!e.merchant_menu||!e.merchant_take_verified||e.container<=0||e.slot!=2||e.mode||e.button||e.state<0||
       !e.slot_item.hashable()||!valid_stack(e.slot_item)||!e.slot_item.count||!e.craft_input.hashable()||!valid_stack(e.craft_input)||!e.craft_input.count||
       !e.craft_grid[0].hashable()||!valid_stack(e.craft_grid[0])||!e.carried.complete||e.carried.count)return false;
    result=e.slot_item;return true;
}
bool predict_anvil_take(const GameplayEvent&e,ItemStack& result){
    if(e.kind!=EventKind::click_slot||!e.anvil_menu||!e.anvil_take_verified||e.container<=0||e.slot!=2||e.mode||e.button||e.state<0||
       !e.slot_item.hashable()||!valid_stack(e.slot_item)||e.slot_item.count!=1||!e.craft_input.hashable()||e.craft_input.count!=1||e.craft_input.item!=e.slot_item.item||!e.carried.complete||e.carried.count)return false;
    if(e.anvil_repair&&(!valid_stack(e.craft_grid[0])||!e.craft_grid[0].hashable()||e.craft_grid[0].count<(e.anvil_material_used?e.anvil_material_used:1)||e.anvil_material_used>64))return false;
    result=e.slot_item;return true;
}
ItemStack anvil_second_after(const GameplayEvent&e){
    auto second=e.craft_grid[0];const int used=e.anvil_material_used?e.anvil_material_used:1;
    if(second.count<=used)return {};
    second.count-=used;return second;
}
bool predict_smith_take(const GameplayEvent&e,ItemStack& result){
    if(e.kind!=EventKind::click_slot||!e.smith_menu||!e.smith_take_verified||e.container<=0||e.slot!=3||e.mode||e.button||e.state<0||
       !e.slot_item.hashable()||!valid_stack(e.slot_item)||e.slot_item.count!=1||!e.carried.complete||e.carried.count)return false;
    if(e.craft_table.size()!=1)return false;
    for(size_t i=0;i<3;++i)if(!e.craft_table[0].grid[i].hashable()||!valid_stack(e.craft_table[0].grid[i])||e.craft_table[0].grid[i].count<1||(i==1&&e.craft_table[0].grid[i].count!=1)||e.craft_table[0].grid[i].count>65535)return false;
    result=e.slot_item;return true;
}
bool predict_grindstone_take(const GameplayEvent&e,ItemStack& result){
    if(e.kind!=EventKind::click_slot||!e.grindstone_menu||!e.grindstone_take_verified||e.container<=0||e.state<0||e.slot!=2||e.mode||e.button||
       !e.slot_item.hashable()||!valid_stack(e.slot_item)||!e.slot_item.count||e.slot_item.count>2||!e.carried.complete||e.carried.count)return false;
    const auto& a=e.craft_grid[0];const auto& b=e.craft_grid[1];
    if(!a.hashable()||!b.hashable()||!valid_stack(a)||!valid_stack(b)||a.count>1||b.count>1||(!a.count&&!b.count)||
       (a.count&&b.count&&a.item!=b.item))return false;
    result=e.slot_item;return true;
}
bool predict_cartography_take(const GameplayEvent&e,ItemStack& result){
    if(e.kind!=EventKind::click_slot||!e.cartography_menu||!e.cartography_take_verified||e.container<=0||e.slot!=2||e.mode||e.button||e.state<0||
       !e.carried.complete||e.carried.count||!e.carried.hashable())return false;
    const auto& base=e.craft_grid[0];const auto& blank=e.craft_grid[1];const auto& out=e.slot_item;
    // Only observed exact copied maps. Scale/lock request a new server map
    // identity and carry an unhashable transient post-processing component.
    if(!valid_stack(base)||!valid_stack(blank)||!valid_stack(out)||base.item!=1262||base.count!=1||!base.map_present||!base.hashable()||blank.item!=1407||blank.count<1||blank.count>64||!blank.complete||!blank.hashable()||
       out.count!=2||!out.hashable()||!same_components(base,out))return false;
    result=out;return true;
}
namespace {
ItemStack without_banner(ItemStack item){
    item.banner_present=false;item.banner_hash_known=false;item.banner_hash=0;item.banner_layers.clear();
    item.complete=!(item.component_flags||item.removed_flags||item.unknown_removed||item.extra_component_flags||item.extra_removed_flags||item.enchant_present||item.stored_enchant_present||item.potion_present||item.use_effects_present||item.use_effects_removed||item.use_cooldown_present||item.lodestone||item.map_present||item.map_post_present||item.base_color_present||item.dyed_color_present||item.trim_present||item.book_patch());
    return item;
}
const char* loom_pattern_tag(const ItemStack& item){
    if(!item.count)return "minecraft:no_item_required";
    if(!item.complete||!item.hashable()||item.item<1520||item.item>1529)return nullptr;
    static constexpr const char* tags[]={"minecraft:pattern_item/flower","minecraft:pattern_item/creeper","minecraft:pattern_item/skull","minecraft:pattern_item/mojang","minecraft:pattern_item/globe","minecraft:pattern_item/piglin","minecraft:pattern_item/flow","minecraft:pattern_item/guster","minecraft:pattern_item/field_masoned","minecraft:pattern_item/bordure_indented"};
    return tags[item.item-1520];
}
}
bool predict_loom_take(const GameplayEvent&e,ItemStack& result){
    if(e.kind!=EventKind::click_slot||!e.loom_menu||!e.loom_take_verified||e.container<=0||e.slot!=3||e.mode||e.button||e.state<0||e.value<0||!e.carried.complete||e.carried.count||!e.carried.hashable())return false;
    const auto& base=e.craft_grid[0];const auto& dye=e.craft_grid[1];const auto& pattern=e.craft_grid[2];const auto& out=e.slot_item;
    if(!valid_stack(base)||!valid_stack(dye)||!valid_stack(pattern)||!valid_stack(out)||!base.hashable()||!dye.hashable()||!pattern.hashable()||!out.hashable()||
       base.item<1442||base.item>1457||base.count<1||base.count>16||dye.item<1223||dye.item>1238||dye.count<1||dye.count>64||!dye.complete||!loom_pattern_tag(pattern)||
       !out.banner_present||out.count!=1||base.banner_layers.size()>=6||out.banner_layers.size()!=base.banner_layers.size()+1||!same_components(without_banner(base),without_banner(out)))return false;
    if(!std::equal(base.banner_layers.begin(),base.banner_layers.end(),out.banner_layers.begin())||out.banner_layers.back().pattern!=uint32_t(e.value)||out.banner_layers.back().dye!=dye.item-1223)return false;
    result=out;return true;
}
bool loom_result_stays(const GameplayEvent&e){return e.craft_grid[0].count>1&&e.craft_grid[1].count>1;}
bool predict_stonecut_take(const GameplayEvent&e,ItemStack& result){
    if(e.kind!=EventKind::click_slot||!e.stonecut_menu||!e.stonecut_result_verified||e.container<=0||e.slot!=1||e.mode||e.button||e.state<0||
       !e.slot_item.complete||!valid_stack(e.slot_item)||!e.slot_item.count||!e.craft_input.complete||e.craft_input.count<1||e.craft_input.count>65535||!valid_stack(e.craft_input)||!e.carried.complete||e.carried.count)return false;
    result=e.slot_item;return true;
}
bool stonecut_result_stays(const GameplayEvent&e){return e.craft_input.count>1;}
bool predict_stonecut_quick_take(const GameplayEvent&e,std::vector<SlotChange>& changes){
    if(e.mode!=1||e.button||e.transfer_before.size()!=38||!e.stack_limit||e.stack_limit>65535||!same_stack(e.transfer_before[0],e.craft_input)||!same_stack(e.transfer_before[1],e.slot_item))return false;
    GameplayEvent normal=e;normal.mode=0;ItemStack result{};if(!predict_stonecut_take(normal,result)||uint32_t(result.count)>e.stack_limit||e.craft_input.count>1024)return false;
    auto slots=e.transfer_before;for(size_t i=2;i<38;++i){auto& item=slots[i];if(!valid_stack(item)||(item.count&&item.item==result.item&&(!item.hashable()||(same_components(item,result)&&uint32_t(item.count)>e.stack_limit))))return false;}
    for(int batch=0;batch<e.craft_input.count;++batch){int32_t left=result.count;for(unsigned pass=0;pass<2&&left;++pass)for(size_t i=38;i-->2&&left;){auto& dest=slots[i];if(pass==0){if(!dest.count||!same_components(dest,result))continue;}else if(dest.count)continue;int32_t amount=std::min(left,int32_t(e.stack_limit)-dest.count);if(amount>0){if(!dest.count){dest=result;dest.count=0;}dest.count+=amount;left-=amount;}}if(left)return false;}
    slots[0]={};slots[1]={};std::vector<SlotChange> out;for(size_t i=0;i<38;++i)if(!same_stack(slots[i],e.transfer_before[i]))out.push_back({uint16_t(i),slots[i]});changes.swap(out);return true;
}
ItemStack craft_input_after(ItemStack input,ItemStack remainder){
    if(remainder.count)return remainder;
    if(input.count<=1)return {};
    --input.count;return input;
}
bool craft_result_stays(const GameplayEvent&e){
    // Only the already-observed same recipe/result may remain projected. No
    // new recipe output is inferred. Every used ingredient must remain present.
    if(e.crafting_table_menu){if(e.craft_table.size()!=1||!e.craft_table_mask)return false;for(size_t i=0;i<9;++i)if((e.craft_table_mask&(1u<<i))&&(e.craft_table[0].grid[i].count<=1||e.craft_table[0].remainders[i].count))return false;return true;}
    if(e.craft_input_mask){for(size_t i=0;i<4;++i)if((e.craft_input_mask&(1u<<i))&&(e.craft_grid[i].count<=1||e.craft_grid_remainders[i].count))return false;return true;}
    return e.craft_input_slot>=1&&e.craft_input_slot<=4&&e.craft_input.count>1;
}
static bool craft_cursor_after(const GameplayEvent&e,ItemStack& result){
    if(!e.slot_item.complete||!e.carried.complete||!e.slot_item.hashable()||!e.carried.hashable()||!valid_stack(e.carried))return false;
    result=e.slot_item;
    if(!e.carried.count)return true;
    if(!same_components(e.slot_item,e.carried)||!e.stack_limit||e.stack_limit>65535||
       uint32_t(e.slot_item.count)+uint32_t(e.carried.count)>e.stack_limit)return false;
    result.count+=e.carried.count;return true;
}
bool predict_table_take(const GameplayEvent&e,ItemStack& result){
    if(e.kind!=EventKind::click_slot||!e.crafting_table_menu||e.container<=0||e.state<0||e.slot!=0||e.mode||e.button||!e.craft_rule_verified||
       !e.craft_table_mask||(e.craft_table_mask&~0x1ffu)||!e.slot_item.complete||!e.slot_item.count||!valid_stack(e.slot_item)||!e.carried.complete)return false;
    if(e.craft_table.size()!=1)return false;
    for(size_t i=0;i<9;++i){auto item=e.craft_table[0].grid[i];bool used=(e.craft_table_mask&(1u<<i))!=0;
        auto remainder=e.craft_table[0].remainders[i];
        if(!item.complete||!valid_stack(item)||(used?item.count<=0:item.count!=0)||!remainder.complete||!valid_stack(remainder)||remainder.count>1||(!used&&remainder.count)||(remainder.count&&item.count!=1))return false;
    }
    return craft_cursor_after(e,result);
}
bool predict_craft_take(const GameplayEvent&e,ItemStack& cursor_after){
    if(e.kind!=EventKind::click_slot||e.container!=0||e.state<0||e.slot!=0||e.button!=0||e.mode!=0||
       !e.craft_rule_verified||!valid_stack(e.slot_item)||!e.slot_item.complete||e.slot_item.count<=0||
       !valid_stack(e.carried)||!e.carried.complete||e.slot_item.item>INT32_MAX)return false;
    if(e.craft_input_mask){
        if(e.craft_input_mask&0xf0)return false;
        for(size_t i=0;i<4;++i){
            auto item=e.craft_grid[i],remainder=e.craft_grid_remainders[i];bool consumed=(e.craft_input_mask&(1u<<i))!=0;
            if(!valid_stack(item)||!item.hashable()||item.item>INT32_MAX||
               (consumed?item.count<=0:item.count!=0)||!valid_stack(remainder)||!remainder.complete||!remainder.hashable()||
               remainder.count>1||(!consumed&&remainder.count)||(remainder.count&&item.count!=1))return false;
        }
    }else if(e.craft_input_slot<1||e.craft_input_slot>4||!valid_stack(e.craft_input)||
       !e.craft_input.complete||e.craft_input.count<=0||e.craft_input.item>INT32_MAX)return false;
    return craft_cursor_after(e,cursor_after);
}
// Bulk craft the currently observed exact recipe when the entire batch can
// fit and all used ingredients exhaust simultaneously. No remainder items or
// subsequent differently matching recipes are projected. Vanilla moves the
// result into player storage from the end of hotbar backwards, first merging.
bool predict_craft_quick_take(const GameplayEvent&e,std::vector<SlotChange>& changes){
    const bool table=e.crafting_table_menu;
    if(e.mode!=1||e.button!=0||e.slot!=0||e.carried.count||e.transfer_before.size()!=46||
       !e.stack_limit||e.stack_limit>65535||!e.slot_item.count||uint32_t(e.slot_item.count)>e.stack_limit||
       !same_stack(e.transfer_before[0],e.slot_item))return false;
    GameplayEvent normal=e;normal.mode=0;ItemStack result{};
    if(table?!predict_table_take(normal,result):!predict_craft_take(normal,result))return false;
    uint32_t batches=0;
    auto slots=e.transfer_before;
    const size_t width=table?9:4;
    for(size_t i=0;i<width;++i){
        ItemStack in{},remainder{};bool used=false;
        if(table){used=(e.craft_table_mask&(1u<<i))!=0;in=e.craft_table[0].grid[i];remainder=e.craft_table[0].remainders[i];}
        else if(e.craft_input_mask){used=(e.craft_input_mask&(1u<<i))!=0;in=e.craft_grid[i];remainder=e.craft_grid_remainders[i];}
        else if(int32_t(i+1)==e.craft_input_slot){used=true;in=e.craft_input;}
        if(!same_stack(slots[i+1],in)||remainder.count)return false;
        if(!used)continue;
        if(!in.count||in.count>1024||(batches&&batches!=uint32_t(in.count)))return false;
        batches=uint32_t(in.count);slots[i+1]={};
    }
    if(!batches)return false;
    // Reproduce per-result-stack insertion ordering, not a bulk aggregate that
    // could fill later same-stack slots in a different order between batches.
    const size_t first=table?10:9,last=table?46:45;
    for(size_t i=first;i<last;++i){
        if(!valid_stack(slots[i]))return false;
        if(slots[i].count&&slots[i].item==result.item&&(!slots[i].hashable()||
            (same_components(slots[i],result)&&uint32_t(slots[i].count)>e.stack_limit)))return false;
    }
    // Maximum storage is bounded by the 36 inventory slots. Refuse partial
    // craft if any batch cannot be inserted, avoiding guessed server remainder.
    for(uint32_t batch=0;batch<batches;++batch){
        int32_t left=result.count;
        for(unsigned pass=0;pass<2&&left;++pass){
            for(size_t i=last;i-->first&&left;){auto& dest=slots[i];
                if(pass==0){if(!dest.count||!same_components(dest,result))continue;}
                else if(dest.count)continue;
                const int32_t amount=std::min(left,int32_t(e.stack_limit)-dest.count);
                if(amount>0){if(!dest.count){dest=result;dest.count=0;}dest.count+=amount;left-=amount;}
            }
        }
        if(left)return false;
    }
    slots[0]={};std::vector<SlotChange> out;
    for(size_t i=0;i<slots.size();++i)if(!same_stack(e.transfer_before[i],slots[i]))out.push_back({uint16_t(i),slots[i]});
    changes.swap(out);return true;
}
void Gameplay::set_emitter(GameplayEmit emit,void* context){emit_=emit;emit_context_=context;}
void Gameplay::reset(){
    clear_mount_capabilities();clear_mount_menu();
    player_vitals_known_=false;player_food_=20;player_saturation_=5;wake_pending_=false;wake_pending_ticks_=0;
    clear_server_directed();book_edit_clear();glide_requested_=false;lectern_take_pending_=lectern_page_pending_=false;++lectern_book_revision_;clear_drag();
    entity_bounds_=nullptr;entity_bounds_context_=nullptr;
    player_={};vehicle_id_=-1;vehicle_offset_={};vehicle_offset_known_=false;vehicle_controlled_=false;clear_vehicle_prediction();movement_tuning_={};transition_basis_={};transition_basis_known_=false; ready_=false;dead_=false;respawn_requested_=false;experience_known_=false;item_use_pending_=false;item_use_completions_=0; confirm_pending_=false; confirm_id_=0;selected_=0; next_sequence_=0;block_ack_=0;remainder_=0;
    entities_.clear();entity_paths_.clear();pickup_notice_={};chat_.clear();chat_row_revisions_.clear();++chat_history_revision_;server_recipes_.clear();++server_recipe_revision_;ghost_recipe_={};ghost_recipe_known_=false;recipe_place_pending_=false;recipe_place_timed_out_=false;recipe_pending_id_=UINT32_MAX;slots_.fill(ItemStack{});cursor_={};
    player_inventory_.fill(ItemStack{});player_inventory_state_=0;player_inventory_state_known_=false;invalidate_player_inventory();
    stack_limit_query_=nullptr;stack_limit_context_=nullptr;furnace_query_=nullptr;furnace_context_=nullptr;craft_table_query_=nullptr;craft_table_context_=nullptr;craft_table_remainder_query_=nullptr;craft_table_remainder_context_=nullptr;recipe_tag_query_=nullptr;recipe_tag_context_=nullptr;recipe_catalog_known_=false;recipe_properties_.clear();stonecut_recipes_.clear();potion_hash_query_=nullptr;potion_hash_context_=nullptr;potion_name_query_=cooldown_item_name_query_=nullptr;potion_name_context_=cooldown_item_context_=nullptr;item_cooldowns_.clear();banner_name_query_=nullptr;banner_tag_query_=nullptr;banner_context_=nullptr;trim_material_query_=trim_pattern_query_=nullptr;trim_context_=nullptr;smith_slot_query_=nullptr;smith_recipe_query_=nullptr;smith_context_=nullptr;anvil_repair_query_=nullptr;anvil_repair_context_=nullptr;enchant_name_query_=nullptr;enchant_name_context_=nullptr;enchant_item_query_=nullptr;enchant_item_context_=nullptr;player_transfer_query_=nullptr;player_transfer_context_=nullptr;equipment_slot_query_=nullptr;equipment_slot_context_=nullptr;mount_gear_query_=nullptr;mount_gear_context_=nullptr;storage_fit_query_=nullptr;storage_fit_context_=nullptr;item_max_damage_query_=nullptr;item_max_damage_context_=nullptr;item_fuel_query_=nullptr;item_fuel_context_=nullptr;item_bare_hand_query_=nullptr;item_bare_hand_context_=nullptr;item_interaction_query_=block_interaction_query_=nullptr;interaction_context_=nullptr;attack_age_ticks_=1000;craft_rule_query_=nullptr;craft_rule_context_=nullptr;craft_grid_query_=nullptr;craft_grid_context_=nullptr;craft_grid_remainder_query_=nullptr;craft_grid_remainder_context_=nullptr;recipe_guide_count_=nullptr;recipe_guide_entry_=nullptr;recipe_guide_choice_=nullptr;recipe_guide_context_=nullptr;
    container_id_=-1; container_state_=0; slot_count_=0;generic_chest_slots_=0;furnace_menu_=false;craft_table_menu_=false;enchant_menu_=false;enchant_pending_=false;clear_merchant();anvil_menu_=false;anvil_result_known_=false;anvil_rename_pending_=false;anvil_requested_name_.clear();smith_menu_=false;smith_result_known_=false;grindstone_menu_=false;grindstone_result_known_=false;cartography_menu_=false;cartography_result_known_=false;beacon_menu_=false;beacon_pending_=false;loom_menu_=false;loom_result_known_=false;brewing_menu_=false;stonecut_menu_=false;stonecut_result_known_=false;selected_stonecut_=-1;active_menu_type_=UINT32_MAX;menu_property_known_.fill(false);container_known_=false;clear_predictions();
}
bool Gameplay::reset_dimension(uint8_t keep){
    // Official 779 keep flags: 1 attribute modifiers, 2 entity data. Unknown
    // flags do not mutate state. A keep-all transition may retain confirmed
    // inventory as read-only HUD context; predictions and menu authority never
    // survive. New server snapshots establish click authority independently.
    if(keep&~uint8_t(3))return false;
    clear_mount_capabilities();clear_mount_menu();
    if(keep!=3)player_vitals_known_=false;
    wake_pending_=false;wake_pending_ticks_=0;
    clear_server_directed();book_edit_clear();item_cooldowns_.clear();glide_requested_=false;clear_drag();
    transition_basis_=player_;transition_basis_known_=ready_;
    ready_=false;dead_=false;respawn_requested_=false;experience_known_=false;item_use_pending_=false;attack_age_ticks_=1000;player_={};vehicle_id_=-1;vehicle_offset_={};vehicle_offset_known_=false;vehicle_controlled_=false;clear_vehicle_prediction();movement_tuning_={};confirm_pending_=false;confirm_id_=0;remainder_=0;
    // Sequence belongs to the connection; retire old-dimension pending ops
    // but do not reuse previous sequence IDs after a dimension transition.
    block_ack_=next_sequence_;
    entities_.clear();entity_paths_.clear();pickup_notice_={};
    if(keep!=3)invalidate_player_inventory();
    else {
        for(size_t i=0;i<player_inventory_seen_.size();++i)
            if(!player_inventory_seen_[i])player_inventory_[i]={};
        player_inventory_projected_.fill(false);hotbar_drop_predictions_.fill(false);
        player_inventory_known_=std::all_of(player_inventory_seen_.begin(),player_inventory_seen_.end(),[](bool v){return v;});
    }
    player_inventory_state_=0;player_inventory_state_known_=false;
    slots_.fill(ItemStack{});cursor_={};clear_drag();container_id_=-1;container_state_=0;slot_count_=0;generic_chest_slots_=0;furnace_menu_=false;craft_table_menu_=false;enchant_menu_=false;enchant_pending_=false;clear_merchant();anvil_menu_=false;anvil_result_known_=false;anvil_rename_pending_=false;anvil_requested_name_.clear();smith_menu_=false;smith_result_known_=false;grindstone_menu_=false;grindstone_result_known_=false;cartography_menu_=false;cartography_result_known_=false;beacon_menu_=false;beacon_pending_=false;loom_menu_=false;loom_result_known_=false;brewing_menu_=false;stonecut_menu_=false;stonecut_result_known_=false;selected_stonecut_=-1;active_menu_type_=UINT32_MAX;menu_property_known_.fill(false);
    container_known_=false;clear_predictions();lectern_take_pending_=lectern_page_pending_=false;++lectern_book_revision_;recipe_place_pending_=false;recipe_place_timed_out_=false;recipe_pending_id_=UINT32_MAX;ghost_recipe_known_=false;
    return true;
}
bool Gameplay::spawn(Vec3 pos,float yaw,float pitch){
    if(!valid(pos)||!valid_angles(yaw,pitch))return false;
    transition_basis_={};transition_basis_known_=false;player_={};glide_requested_=false;vehicle_offset_known_=false;clear_vehicle_prediction();player_.riding=vehicle_id_>=0;player_.position=pos;player_.yaw=normalize_yaw(yaw);
    player_.pitch=std::clamp(pitch,-90.0f,90.0f);ready_=true;confirm_pending_=false;remainder_=0;
    return true;
}
bool Gameplay::server_vitals(float health,uint32_t food,float saturation){
    // Same finite/bounded values as the ordinary 779 packet decoder. The
    // exact current server food level gates exhaustive maneuvers; never
    // invent depletion, regeneration or food consumption locally.
    if(!std::isfinite(health)||health<0||health>100000||food>1000||!std::isfinite(saturation)||saturation<0||saturation>1000)return false;
    player_food_=food;player_saturation_=saturation;player_vitals_known_=true;server_health(health);return true;
}
void Gameplay::server_health(float health){
    if(!std::isfinite(health)||health<0)return;
    if(health==0){if(!dead_){
        clear_mount_capabilities();clear_mount_menu();
        wake_pending_=false;wake_pending_ticks_=0;
        clear_drag();clear_server_directed();book_edit_clear();lectern_take_pending_=lectern_page_pending_=false;++lectern_book_revision_;recipe_place_pending_=false;recipe_place_timed_out_=false;recipe_pending_id_=UINT32_MAX;ghost_recipe_known_=false;server_vehicle(-1);item_cooldowns_.clear();glide_requested_=false;player_.gliding=false;movement_tuning_.gliding=false;movement_tuning_.gliding_known=false;dead_=true;respawn_requested_=false;experience_known_=false;item_use_pending_=false;player_.velocity={};remainder_=0;block_ack_=next_sequence_;
        // Inventory retention after death is server policy; no stale item/menu
        // authority survives. The normal respawn snapshot supplies new state.
        invalidate_player_inventory();slots_.fill(ItemStack{});cursor_={};container_id_=-1;container_state_=0;
        slot_count_=0;generic_chest_slots_=0;furnace_menu_=false;craft_table_menu_=false;enchant_menu_=false;enchant_pending_=false;clear_merchant();anvil_menu_=false;anvil_result_known_=false;anvil_rename_pending_=false;anvil_requested_name_.clear();smith_menu_=false;smith_result_known_=false;grindstone_menu_=false;grindstone_result_known_=false;cartography_menu_=false;cartography_result_known_=false;beacon_menu_=false;beacon_pending_=false;loom_menu_=false;loom_result_known_=false;brewing_menu_=false;stonecut_menu_=false;stonecut_result_known_=false;selected_stonecut_=-1;active_menu_type_=UINT32_MAX;menu_property_known_.fill(false);container_known_=false;clear_predictions();
    }}
    else if(dead_){dead_=false;respawn_requested_=false;item_use_pending_=false;}
}
bool Gameplay::request_respawn(){
    if(!dead_||respawn_requested_||confirm_pending_)return false;
    GameplayEvent e{};e.kind=EventKind::respawn;
    if(!send(e))return false;
    respawn_requested_=true;return true;
}
bool Gameplay::request_wake(){
    if(!ready_||confirm_pending_||!sleeping()||wake_pending_)return false;
    GameplayEvent e{};e.kind=EventKind::wake;if(!send(e))return false;
    wake_pending_=true;wake_pending_ticks_=0;return true;
}
bool Gameplay::send(GameplayEvent& e){
    if(sleeping()&&e.kind!=EventKind::wake&&e.kind!=EventKind::movement&&e.kind!=EventKind::chat&&e.kind!=EventKind::teleport_confirm&&e.kind!=EventKind::close_container)return false;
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
    if(!finite(delta)||std::abs(delta.x)>4.||delta.y < -4.||delta.y>4.||std::abs(delta.z)>4.)return false;
    if(!spawn(pos,yy,pp))return false;
    player_.velocity=delta;
    confirm_pending_=true;confirm_id_=id;
    return confirm();
}
Vec3 Gameplay::direction()const {
    double yaw=player_.yaw*pi/180,pitch=player_.pitch*pi/180;
    return {-std::sin(yaw)*std::cos(pitch),-std::sin(pitch),std::cos(yaw)*std::cos(pitch)};
}
bool Gameplay::server_rotation(float yaw,bool relative_yaw,float pitch,bool relative_pitch){
    if(!ready_||!valid_angles(yaw,pitch))return false;
    const double y=double(yaw)+(relative_yaw?player_.yaw:0.),p=double(pitch)+(relative_pitch?player_.pitch:0.);
    if(!std::isfinite(y)||!std::isfinite(p))return false;
    player_.yaw=normalize_yaw(y);player_.pitch=float(std::clamp(p,-90.,90.));return true;
}
bool Gameplay::server_look_at(Vec3 target,bool from_eyes){
    if(!ready_||!valid(target))return false;
    const double dx=target.x-player_.position.x,dz=target.z-player_.position.z,dy=target.y-(from_eyes?eye_y():player_.position.y),horizontal=std::hypot(dx,dz);
    if(horizontal<eps&&std::abs(dy)<eps)return true;
    const float yaw=horizontal<eps?player_.yaw:normalize_yaw(std::atan2(-dx,dz)*180./pi);
    const float pitch=float(-std::atan2(dy,horizontal)*180./pi);
    return server_rotation(yaw,false,pitch,false);
}
bool Gameplay::set_movement_tuning(MovementTuning t){
    if((t.known&~31u)||!std::isfinite(t.gravity)||t.gravity<0||t.gravity>.2||
       !std::isfinite(t.jump)||t.jump<0||t.jump>1||!std::isfinite(t.speed)||t.speed<0||t.speed>.3||
       !std::isfinite(t.sneak)||t.sneak<0||t.sneak>1||!std::isfinite(t.step)||t.step<0||t.step>10||
       !std::isfinite(t.fly_speed)||t.fly_speed<0||t.fly_speed>.3||
       !std::isfinite(t.block_reach)||t.block_reach<0||t.block_reach>6||
       !std::isfinite(t.entity_reach)||t.entity_reach<0||t.entity_reach>6||
       !std::isfinite(t.attack_speed)||t.attack_speed<=0||t.attack_speed>64||
       !std::isfinite(t.block_break_speed)||t.block_break_speed<0||t.block_break_speed>1024||
       !std::isfinite(t.mining_efficiency)||t.mining_efficiency<0||t.mining_efficiency>1024||
       !std::isfinite(t.submerged_mining_speed)||t.submerged_mining_speed<0||t.submerged_mining_speed>16||
       t.haste_level>32||t.mining_fatigue_level>32||
       !std::isfinite(t.scale)||t.scale<.0625||t.scale>16||!std::isfinite(t.movement_efficiency)||t.movement_efficiency<0||t.movement_efficiency>1||!std::isfinite(t.water_movement_efficiency)||t.water_movement_efficiency<0||t.water_movement_efficiency>1||
       t.levitation_level>32||t.jump_boost_level>32||(t.flying&&!t.may_fly)||(t.spectator&&!t.flying))return false;
    const MovementTuning neutral{};
    if(!(t.known&1))t.gravity=neutral.gravity;
    if(!(t.known&2))t.jump=neutral.jump;
    if(!(t.known&4))t.speed=neutral.speed;
    if(!(t.known&8))t.sneak=neutral.sneak;
    if(!(t.known&16))t.step=neutral.step;
    if(!t.scale_known)t.scale=1;
    if(!t.movement_efficiency_known)t.movement_efficiency=0;
    if(!t.water_movement_efficiency_known)t.water_movement_efficiency=0;
    if(!t.abilities_known){t.flying=t.may_fly=t.creative=t.spectator=false;t.fly_speed=neutral.fly_speed;}
    if(!t.using_item_known){t.using_item=false;t.active_use_hand=-1;}
    else if(!t.using_item)t.active_use_hand=-1;
    else if(t.active_use_hand<0||t.active_use_hand>1){t.using_item_known=false;t.using_item=false;t.active_use_hand=-1;}
    // Loss of an optional metadata observation must not present a false wake
    // or resume movement. Only a later observed pose or lifecycle reset can.
    if(!t.sleeping_known&&movement_tuning_.sleeping_known){t.sleeping_known=true;t.sleeping=movement_tuning_.sleeping;}
    else if(!t.sleeping_known)t.sleeping=false;
    if(!t.sleeping){wake_pending_=false;wake_pending_ticks_=0;}
    else{player_.velocity={};player_.crouching=player_.swimming=player_.gliding=false;item_use_pending_=false;}
    if(!t.gliding_known)t.gliding=false;
    if(t.gliding)glide_requested_=false;
    if(!t.reach_known){t.block_reach=neutral.block_reach;t.entity_reach=neutral.entity_reach;}
    if(!t.attack_speed_known)t.attack_speed=neutral.attack_speed;
    if(!t.mining_known){t.block_break_speed=neutral.block_break_speed;t.mining_efficiency=neutral.mining_efficiency;t.submerged_mining_speed=neutral.submerged_mining_speed;t.haste_level=t.mining_fatigue_level=0;}
    if(t.flying!=movement_tuning_.flying)player_.velocity.y=0;
    movement_tuning_=t;return true;
}
void Gameplay::clear_vehicle_prediction(){
    vehicle_prediction_active_=false;vehicle_step_ready_=false;vehicle_pose_={};vehicle_velocity_={};vehicle_authority_={};vehicle_yaw_=vehicle_pitch_=0;vehicle_turn_=0;vehicle_left_paddle_=vehicle_right_paddle_=false;
}
bool Gameplay::step_boat(EntityState& vehicle,const Input& input,const WorldQuery&w){
    // Only the server-proven controlling passenger may produce local boat
    // movement. Other vehicles retain genuine passive server following.
    const auto* facts=entity_target_facts779(vehicle.type);
    if(!vehicle_controlled_||!facts||facts->mode!=3||facts->width!=1.375||facts->height!=.5625||input.sneak||!vehicle_offset_known_)return false;
    if(!vehicle_prediction_active_||distance_sq(vehicle_authority_,vehicle.position)>eps){
        if(!vehicle_prediction_active_||distance_sq(vehicle_pose_,vehicle.position)>.25||std::abs(vehicle_pose_.y-vehicle.position.y)>.05){
            vehicle_pose_=vehicle.position;vehicle_yaw_=normalize_yaw(vehicle.yaw);vehicle_pitch_=vehicle.pitch;vehicle_velocity_={};vehicle_turn_=0;
        }
        vehicle_authority_=vehicle.position;vehicle_prediction_active_=true;
    }
    auto hull=[](Vec3 p){return Box{p.x-.6875,p.y,p.z-.6875,p.x+.6875,p.y+.5625,p.z+.6875};};
    auto water=[&](Vec3 p){const auto f=fluid_contact(w,{p.x-.65,p.y-.25,p.z-.65,p.x+.65,p.y+.05,p.z+.65});return f.known&&f.water&&!f.lava;};
    if(!water(vehicle_pose_)||!clear_box(w,hull(vehicle_pose_))){vehicle_velocity_={};vehicle_turn_=0;vehicle.visual_position=vehicle_pose_;vehicle.visual_yaw=vehicle_yaw_;vehicle.visual_remaining=0;return false;}
    const double forward=clean_axis(input.forward),turn=clean_axis(input.strafe);
    // Conservative independent flat-water steering model. Actual server
    // corrections remain authoritative; shore transitions/buoyancy, bubbles,
    // ice and ground rowing are not claimed. Cap displacement to .30/tick.
    vehicle_turn_=std::clamp(vehicle_turn_*.7+turn*.8,-4.,4.);
    vehicle_yaw_=normalize_yaw(vehicle_yaw_+vehicle_turn_);
    const double yaw=vehicle_yaw_*pi/180.;const double accel=forward>=0?forward*.04:forward*.02;
    vehicle_velocity_.x=vehicle_velocity_.x*.9-std::sin(yaw)*accel;
    vehicle_velocity_.z=vehicle_velocity_.z*.9+std::cos(yaw)*accel;
    const double speed=std::hypot(vehicle_velocity_.x,vehicle_velocity_.z);
    if(speed>.30){vehicle_velocity_.x*=.30/speed;vehicle_velocity_.z*=.30/speed;}
    auto moved=horizontal(w,hull(vehicle_pose_),vehicle_velocity_.x,vehicle_velocity_.z);
    Vec3 next{vehicle_pose_.x+moved.x,vehicle_pose_.y,vehicle_pose_.z+moved.z};
    if(!valid(next)||!water(next)||!clear_box(w,hull(next))){vehicle_velocity_={};next=vehicle_pose_;}
    else{if(std::abs(moved.x-vehicle_velocity_.x)>eps)vehicle_velocity_.x=0;if(std::abs(moved.z-vehicle_velocity_.z)>eps)vehicle_velocity_.z=0;}
    vehicle_pose_=next;vehicle.visual_position=next;vehicle.visual_yaw=vehicle_yaw_;vehicle.visual_pitch=vehicle_pitch_;vehicle.visual_remaining=0;entity_paths_.erase(vehicle.id);
    vehicle_left_paddle_=forward>.05||turn>.05;vehicle_right_paddle_=forward>.05||turn<-.05;vehicle_step_ready_=true;
    return true;
}
bool Gameplay::observed_use_effects(float& speed,bool& can_sprint)const{
    if(!movement_tuning_.using_item_known||!movement_tuning_.using_item||vehicle_id_>=0)return false;
    ItemStack item{};bool projected=false;
    if(movement_tuning_.active_use_hand==0){if(!hotbar_item(size_t(selected_),item,projected)||projected)return false;}
    else if(movement_tuning_.active_use_hand==1){if(container_id_==0&&container_known_&&slot_count_==46&&!slot_predictions_[45])item=slots_[45];else if(player_inventory_slot_known(45))item=player_inventory_[45];else return false;}
    else return false;
    if(!item.count||!item.item||item.item>=1686)return false;
    if(item.use_effects_present){if(!item.use_effects_hash_known||item.use_effects_removed)return false;speed=item.use_effects_speed;can_sprint=item.use_effects_can_sprint;return true;}
    if(item.use_effects_removed){speed=.2f;can_sprint=false;return true;}
    if(!item.hashable())return false;
    // Matching 26.4.1 all-1686 prototype report: 1679 exact defaults,
    // seven registered spear prototypes override canSprint/speed.
    can_sprint=item.item>=1472&&item.item<=1478;speed=can_sprint?1.f:.2f;return true;
}
void Gameplay::simulate(const Input&in,const WorldQuery&w){
    const double scale=player_scale();
    player_.eye_fluid_known=false;player_.eye_in_water=false;vehicle_step_ready_=false;
    if(sleeping()){player_.velocity={};player_.on_ground=false;player_.horizontal_collision=false;player_.crouching=player_.swimming=player_.gliding=player_.climbing=player_.flying=player_.riding=false;player_.in_water=player_.in_lava=false;player_.fluid_contact_known=false;return;}
    if(vehicle_id_>=0){
        player_.riding=true;player_.velocity={};player_.on_ground=false;player_.horizontal_collision=false;player_.crouching=false;player_.climbing=false;player_.swimming=false;player_.flying=false;player_.gliding=false;
        auto vehicle=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState& e){return e.id==vehicle_id_;});
        if(vehicle!=entities_.end()){
            if(!vehicle_offset_known_){
                vehicle_offset_={player_.position.x-vehicle->position.x,player_.position.y-vehicle->position.y,player_.position.z-vehicle->position.z};
                vehicle_offset_yaw_=vehicle->yaw;vehicle_offset_known_=std::abs(vehicle_offset_.x)<=4&&std::abs(vehicle_offset_.y)<=4&&std::abs(vehicle_offset_.z)<=4;
            }
            step_boat(*vehicle,in,w);
            if(vehicle_offset_known_){
                const double turn=std::remainder(double(vehicle->visual_yaw)-vehicle_offset_yaw_,360.)*pi/180.;const double c=std::cos(turn),s=std::sin(turn);
                Vec3 next{vehicle->visual_position.x+vehicle_offset_.x*c-vehicle_offset_.z*s,vehicle->visual_position.y+vehicle_offset_.y,vehicle->visual_position.z+vehicle_offset_.x*s+vehicle_offset_.z*c};
                if(valid(next))player_.position=next;
            }
        }
        // Non-controlling passengers and unsupported water transitions retain
        // passive following. Ordinary input/rotation still goes to server.
        const auto contact=fluid_contact(w,aabb(player_.position,false,false,scale));
        player_.in_water=contact.water;player_.in_lava=contact.lava;player_.fluid_contact_known=contact.known;return;
    }
    player_.riding=false;
    if(!loaded_at(w,player_.position)){
        player_.velocity={};player_.on_ground=false;player_.horizontal_collision=false;player_.in_water=false;player_.in_lava=false;player_.swimming=false;player_.climbing=false;player_.gliding=false;player_.fluid_contact_known=false;return;
    }
    WorldQuery physics=w;physics.local_collision_context=true;physics.descending=in.sneak;physics.fall_distance=player_.fall_distance;
    // Only the actual authoritative feet slot, verified exact-version item
    // registry, can establish leather boots for powder-snow walking.
    physics.powder_boots_known=equipment_slot_query_&&equipment_slot_query_(equipment_slot_context_,1094)==8&&player_inventory_slot_known(8);
    physics.powder_boots=physics.powder_boots_known&&player_inventory_[8].item==1094&&player_inventory_[8].count==1;
    const bool flying=movement_tuning_.abilities_known&&movement_tuning_.flying;
    player_.flying=flying;
    const bool was_gliding=player_.gliding;player_.gliding=movement_tuning_.gliding_known&&movement_tuning_.gliding&&!flying;
    if(was_gliding&&!player_.gliding&&!clear_box(physics,aabb(player_.position,false,false,scale)))player_.swimming=true;
    if(player_.gliding)player_.crouching=player_.swimming=false;
    if(!flying&&!player_.gliding&&in.sneak&&!player_.swimming)player_.crouching=true;
    else if(player_.crouching&&clear_box(physics,aabb(player_.position,false,false,scale)))player_.crouching=false;
    if(flying)player_.crouching=player_.swimming=false;
    Box start=aabb(player_.position,player_.crouching,player_.swimming||player_.gliding,scale);
    bool ground=!flying&&supported(physics,start)&&player_.velocity.y<=eps;
    double f=clean_axis(in.forward),s=clean_axis(in.strafe);
    double n=std::hypot(f,s);if(n>1){f/=n;s/=n;}
    float use_speed=1;bool use_sprint=true;if(observed_use_effects(use_speed,use_sprint)){f*=use_speed;s*=use_speed;}
    double yaw=player_.yaw*pi/180;
    // Independent approximation for ordinary flat full-block ground at 20 Hz.
    // No claim of server-exact movement factors or modded block physics.
    const auto floor=get_cell(w,floor_block(player_.position.x),floor_block(player_.position.y-.01),floor_block(player_.position.z));
    const auto feet=get_cell(w,floor_block(player_.position.x),floor_block(player_.position.y),floor_block(player_.position.z));
    const double slip=std::isfinite(floor.slipperiness)?std::clamp(double(floor.slipperiness),.1,1.0):.6;
    const auto initial_fluid=fluid_contact(w,start);
    player_.in_water=initial_fluid.water;player_.in_lava=initial_fluid.lava;player_.fluid_contact_known=initial_fluid.known;
    const bool fluid=player_.in_water||player_.in_lava;
    if(player_.gliding&&(ground||fluid)){player_.gliding=false;player_.swimming=fluid||!clear_box(physics,aabb(player_.position,false,false,scale));start=aabb(player_.position,false,player_.swimming,scale);}
    const bool gliding=player_.gliding;
    // A compact swimming posture when submerged sprinting. Never stand
    // through an obstructing ceiling when leaving a tunnel.
    const Vec3 eyes{player_.position.x,player_.position.y+1.62*scale,player_.position.z};
    const auto submerged=(!flying&&!gliding&&player_.in_water&&initial_fluid.known&&in.sprint&&f>0)?
        fluid_contact(w,{eyes.x-.01,eyes.y-.01,eyes.z-.01,eyes.x+.01,eyes.y+.01,eyes.z+.01}):FluidContact{};
    if(!flying&&!gliding&&player_.in_water&&initial_fluid.known&&submerged.known&&submerged.water&&in.sprint&&f>0){
        player_.swimming=true;player_.crouching=false;start=aabb(player_.position,false,true,scale);
    }else if(player_.swimming&&clear_box(physics,aabb(player_.position,false,false,scale))){player_.swimming=false;start=aabb(player_.position,player_.crouching,false,scale);}
    player_.climbing=!flying&&!gliding&&feet.loaded&&feet.climbable&&!fluid;
    auto factor=[](float v){return std::isfinite(v)?std::clamp(double(v),0.,1.):1.;};
    const double water_efficiency=movement_tuning_.water_movement_efficiency*(ground?1.:.5);
    double water_drag=(player_.swimming||in.sprint)?.9:.8;
    if(player_.in_water)water_drag+=(.54600006-water_drag)*water_efficiency;
    if(player_.in_water&&movement_tuning_.dolphins_grace)water_drag=.96;
    if(gliding){if(!step_glide_velocity(player_.velocity,direction(),movement_tuning_.gravity))player_.velocity={};}
    else{
    double accel=flying?movement_tuning_.fly_speed:(fluid?.02:(ground?.098*.216/(slip*slip*slip):.02));
    if(!flying&&player_.in_water&&!player_.in_lava)accel+=(movement_tuning_.speed-accel)*water_efficiency;
    if(in.sprint&&f>0&&!player_.crouching&&!fluid&&!(ground&&(movement_tuning_.known&4)))accel*=flying?2.0:1.3;
    if(!fluid&&ground)accel*=movement_tuning_.speed/.1;
    if(player_.crouching)accel*=movement_tuning_.sneak;
    player_.velocity.x+=(-std::sin(yaw)*f-std::cos(yaw)*s)*accel;
    player_.velocity.z+=(std::cos(yaw)*f-std::sin(yaw)*s)*accel;
    if(flying){
        const int vertical=(in.jump?1:0)-(in.sneak?1:0);
        player_.velocity.y=player_.velocity.y*.6+vertical*movement_tuning_.fly_speed*3.;
    }else if(fluid){
        if(in.jump)player_.velocity.y+=.04;
        if(in.sneak)player_.velocity.y-=.04;
        if(player_.swimming&&f>0&&!in.jump&&!in.sneak)player_.velocity.y+=direction().y*.035*f;
        if(initial_fluid.bubble>0)player_.velocity.y=std::min(.7,player_.velocity.y+.06);
        if(initial_fluid.bubble<0)player_.velocity.y=std::max(-.3,player_.velocity.y-.03);
    }else if(in.jump&&ground){
        const double jump_factor=feet.jump_factor!=1?factor(feet.jump_factor):factor(floor.jump_factor);
        player_.velocity.y=std::min(4.,movement_tuning_.jump*jump_factor+.1*movement_tuning_.jump_boost_level);
        if(in.sprint&&f>0&&!player_.crouching){player_.velocity.x-=std::sin(yaw)*.2;player_.velocity.z+=std::cos(yaw)*.2;}
    }
    if(!flying&&!fluid&&movement_tuning_.levitation_level)
        player_.velocity.y+=(.05*movement_tuning_.levitation_level-player_.velocity.y)*.2;
    if(player_.climbing){
        player_.velocity.x=std::clamp(player_.velocity.x,-.15,.15);
        player_.velocity.z=std::clamp(player_.velocity.z,-.15,.15);
        player_.velocity.y=std::max(-.15,player_.velocity.y);
        if(in.sneak&&feet.dynamic_collision==1)player_.velocity.y=-.15;
        else if(in.sneak&&player_.velocity.y<0)player_.velocity.y=0;
        if(in.jump||(!in.sneak&&player_.horizontal_collision))player_.velocity.y=.2;
    }
    }
    // Actual server velocity/correction may legitimately exceed ordinary
    // walking speed (knockback, explosions, boosted jumps). Sweep the entire
    // bounded displacement instead of silently truncating it to one block.
    constexpr double horizontal_limit=4.;
    double dx=std::clamp(player_.velocity.x,-horizontal_limit,horizontal_limit),dz=std::clamp(player_.velocity.z,-horizontal_limit,horizontal_limit);
    double dy=std::clamp(player_.velocity.y,-4.0,4.0);
    if(!flying){
        const double sx=factor(feet.stuck_xz),sy=factor(feet.stuck_y);
        if(sx<1||sy<1){dx*=sx;dz*=sx;dy*=sy;player_.velocity={};}
    }
    if(ground&&dy==0)dy=-.02; // contact probe keeps grounded across stationary ticks
    if(ground&&player_.crouching&&!fluid&&!player_.climbing){
        auto on_ledge=[&](double x,double z){Box t=start;shift(t,0,x);shift(t,2,z);return supported(physics,t);};
        // Up to 20 steps per component; clamp horizontal displacement before stepping off a ledge.
        auto reduce=[](double &d){if(std::abs(d)<=.05)d=0;else d+=d>0?-.05:.05;};
        while(dx!=0&&!on_ledge(dx,0))reduce(dx);
        while(dz!=0&&!on_ledge(0,dz))reduce(dz);
        while(dx!=0&&dz!=0&&!on_ledge(dx,dz)){reduce(dx);reduce(dz);}
    }
    const bool noclip=flying&&movement_tuning_.spectator;
    double resolved_y=noclip?dy:sweep(physics,start,1,dy);Box first=start;shift(first,1,resolved_y);
    Resolved r{first};if(noclip){r.x=dx;r.z=dz;shift(r.b,0,dx);shift(r.b,2,dz);}else r=horizontal(physics,first,dx,dz);
    // Step on low geometry if doing so produces a better horizontal route.
    if(ground&&dy<=0&&!fluid&&!player_.climbing&&(!player_.crouching)&&(std::abs(r.x-dx)>eps||std::abs(r.z-dz)>eps)){
        double up=sweep(physics,first,1,movement_tuning_.step);
        if(up>eps){
            Box raised=first;shift(raised,1,up);Resolved step=horizontal(physics,raised,dx,dz);
            double down=sweep(physics,step.b,1,-up);shift(step.b,1,down);
            if(step.x*step.x+step.z*step.z>r.x*r.x+r.z*r.z+eps&&supported(physics,step.b)){
                r=step;resolved_y+=up+down;
            }
        }
    }
    Vec3 next{(r.b.min_x+r.b.max_x)*.5,r.b.min_y,(r.b.min_z+r.b.max_z)*.5};
    if(!valid(next)){player_.velocity={};player_.horizontal_collision=true;return;}
    player_.position=next;
    player_.horizontal_collision=(std::abs(r.x-dx)>eps||std::abs(r.z-dz)>eps);
    player_.on_ground=(!flying&&dy<=0&&supported(physics,r.b));
    if(std::abs(r.x-dx)>eps)player_.velocity.x=0;
    if(std::abs(r.z-dz)>eps)player_.velocity.z=0;
    const auto final_feet=get_cell(w,floor_block(next.x),floor_block(next.y),floor_block(next.z));
    const auto final_floor=get_cell(w,floor_block(next.x),floor_block(next.y-.01),floor_block(next.z));
    if(player_.on_ground||flying||gliding||fluid||player_.climbing)player_.fall_distance=0;else if(resolved_y<0)player_.fall_distance=std::min(1024.,player_.fall_distance-resolved_y);
    if(player_.on_ground&&final_floor.loaded&&final_floor.bounce&&!player_.crouching&&dy<-.08&&std::abs(resolved_y-dy)>eps){player_.velocity.y=-dy;player_.on_ground=false;}
    else if(player_.on_ground||std::abs(resolved_y-dy)>eps)player_.velocity.y=0;
    else if(flying||gliding){} // explicit flight or glide velocity already integrated
    else if(player_.in_lava)player_.velocity.y=player_.velocity.y*.5-.02;
    else if(player_.in_water)player_.velocity.y=player_.velocity.y*.8-.005;
    else if(movement_tuning_.levitation_level)player_.velocity.y*=.98;
    else {const double grav=movement_tuning_.slow_falling&&player_.velocity.y<=0?.01:movement_tuning_.gravity;player_.velocity.y=(player_.velocity.y-grav)*.98;}
    // Use fixed 20 Hz increments and bounded terminal velocity.
    player_.velocity.y=std::max(-3.92,player_.velocity.y);
    double drag=gliding?1.:flying?.91:player_.in_lava?.5:player_.in_water?water_drag:(ground?slip*.91:.91);
    if(!flying&&!gliding&&!fluid){const double raw_factor=final_feet.motion_factor!=1?factor(final_feet.motion_factor):factor(final_floor.motion_factor);drag*=raw_factor+(1-raw_factor)*movement_tuning_.movement_efficiency;}
    player_.velocity.x*=drag;player_.velocity.z*=drag;
    const auto final_fluid=fluid_contact(w,r.b);
    player_.in_water=final_fluid.water;player_.in_lava=final_fluid.lava;player_.fluid_contact_known=final_fluid.known;
    player_.gliding=gliding&&!player_.on_ground&&!player_.in_water&&!player_.in_lava;
    player_.climbing=!flying&&!player_.gliding&&final_feet.loaded&&final_feet.climbable&&!player_.in_water&&!player_.in_lava;
    // Distinguish eye immersion from ankle/body contact; near-surface or
    // unknown metadata is deliberately not used to time submerged mining.
    const double ey=eye_y();const auto below=fluid_contact(w,{next.x-.001,ey-.021,next.z-.001,next.x+.001,ey-.019,next.z+.001});
    const auto above=fluid_contact(w,{next.x-.001,ey+.019,next.z-.001,next.x+.001,ey+.021,next.z+.001});
    player_.eye_fluid_known=below.known&&above.known&&below.water==above.water;
    player_.eye_in_water=player_.eye_fluid_known&&above.water;
}
unsigned Gameplay::update(double seconds,const Input&in,const WorldQuery&w){
    if(!ready_||!std::isfinite(seconds)||seconds<0)return 0;
    advance_entities(std::min(seconds,.25));
    if(!confirm()||dead_)return 0;
    player_.yaw=normalize_yaw(double(player_.yaw)+clean_look(in.yaw_delta));
    player_.pitch=std::clamp(player_.pitch+clean_look(in.pitch_delta),-90.0f,90.0f);
    remainder_+=std::min(seconds,.25);
    unsigned ticks=0;
    Input effective=sleeping()?Input{}:in;effective.sprint=effective.sprint&&hunger_allows_sprint()&&!movement_tuning_.blindness;
    float use_speed=1;bool use_sprint=true;if(observed_use_effects(use_speed,use_sprint)&&!use_sprint)effective.sprint=false;
    while(remainder_+1e-9>=tick_seconds&&ticks<5){
        remainder_=std::max(0.0,remainder_-tick_seconds);
        const auto previous_boat=vehicle_pose_;const float previous_yaw=vehicle_yaw_;const bool previously_predicted=vehicle_prediction_active_;
        tick_mount_input(effective.jump);
        simulate(effective,w);
        if(vehicle_step_ready_&&emit_){
            GameplayEvent vehicle{};vehicle.kind=EventKind::vehicle_move;vehicle.value=vehicle_id_;vehicle.player.position=vehicle_pose_;vehicle.player.yaw=vehicle_yaw_;vehicle.player.pitch=vehicle_pitch_;
            vehicle.player.on_ground=false;vehicle.button=vehicle_left_paddle_;vehicle.mode=vehicle_right_paddle_;
            if(!send(vehicle)){
                auto mounted=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState& p){return p.id==vehicle_id_;});
                if(previously_predicted){vehicle_pose_=previous_boat;vehicle_yaw_=previous_yaw;vehicle_velocity_={};vehicle_turn_=0;vehicle_step_ready_=false;
                    if(mounted!=entities_.end()){mounted->visual_position=previous_boat;mounted->visual_yaw=previous_yaw;}}
                else {if(mounted!=entities_.end()){mounted->visual_position=mounted->position;mounted->visual_yaw=mounted->yaw;}clear_vehicle_prediction();}
                remainder_=0;return ticks+1;
            }
        }
        if(attack_age_ticks_<1000)++attack_age_ticks_;
        server_directed_tick();book_edit_tick();tick_item_cooldowns();
        if(glide_requested_&&++glide_request_ticks_>=20)glide_requested_=false;
        if(wake_pending_&&++wake_pending_ticks_>=100)wake_pending_=false;
        if(mount_inventory_pending_&&++mount_inventory_ticks_>=100)mount_inventory_pending_=false;
        if(lectern_take_pending_&&++lectern_take_ticks_>=100)lectern_take_pending_=false;
        if(lectern_page_pending_&&++lectern_page_ticks_>=100)lectern_page_pending_=false;
        if(recipe_place_pending_&&++recipe_pending_ticks_>=100){recipe_place_pending_=false;recipe_pending_id_=UINT32_MAX;recipe_place_timed_out_=true;}
        GameplayEvent e{};e.kind=EventKind::movement;e.player=player_;e.input=effective;
        e.input.forward=static_cast<float>(clean_axis(effective.forward));e.input.strafe=static_cast<float>(clean_axis(effective.strafe));
        e.input.yaw_delta=0;e.input.pitch_delta=0;
        // Input advances only for local UI; connection owner decides how to handle transport failure.
        if(emit_&&!send(e)){remainder_=0;return ticks+1;}
        ++ticks;
    }
    return ticks;
}
BlockHit Gameplay::target(const WorldQuery&w,double reach,bool* clear_to_end)const{
    if(clear_to_end)*clear_to_end=false;
    BlockHit out{};
    if(reach==0)reach=movement_tuning_.block_reach;
    if(!ready_||dead_||sleeping()||!w.block||!std::isfinite(reach)||reach<=0||reach>6)return out;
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
        const double limit=std::min({reach,tmax[0],tmax[1],tmax[2]});double best=limit+1;
        Face best_face=face;BlockCell best_cell{};BlockPos best_owner{p[0],p[1],p[2]};
        auto inspect=[&](BlockCell cell,BlockPos owner,uint8_t overhang){
            if(!cell.loaded||!cell.selectable||(overhang&&overhang!=8&&!(cell.shape_overhang&overhang)))return;
            Box boxes[shape_count];size_t count=0;
            if(w.selection){count=w.selection(w.context,cell.state,boxes,shape_count);
                if(count>shape_count){boxes[0]=Box{};count=1;}
                for(size_t i=0;i<count;++i)if(!valid_shape(boxes[i])){boxes[0]=Box{};count=1;break;}
            }else if(cell.solid)count=shapes_for(w,cell,boxes);
            else {boxes[0]=Box{};count=1;}
            for(size_t i=0;i<count;++i){
                // Test the owner's exact box in the current voxel segment.
                // Cardinal overhang masks ensure a neighboring block cannot
                // be targeted merely because its cell is outside this ray.
                const auto& b=boxes[i];
                if((overhang==1&&b.min_x>=0)||(overhang==2&&b.max_x<=1)||(overhang==4&&b.min_y>=0)||(overhang==8&&b.max_y<=1)||(overhang==16&&b.min_z>=0)||(overhang==32&&b.max_z<=1))continue;
                double hit=0;Face hf=face;
                if(intersect_ray(translated(b,owner.x,owner.y,owner.z),ov,dv,t,limit,face,hit,hf)&&hit<best){best=hit;best_face=hf;best_cell=cell;best_owner=owner;}
            }
        };
        inspect(c,{p[0],p[1],p[2]},0);
        inspect(get_cell(w,p[0],p[1]-1,p[2]),{p[0],p[1]-1,p[2]},8);
        inspect(get_cell(w,p[0],p[1]+1,p[2]),{p[0],p[1]+1,p[2]},4);
        inspect(get_cell(w,p[0]-1,p[1],p[2]),{p[0]-1,p[1],p[2]},2);
        inspect(get_cell(w,p[0]+1,p[1],p[2]),{p[0]+1,p[1],p[2]},1);
        inspect(get_cell(w,p[0],p[1],p[2]-1),{p[0],p[1],p[2]-1},32);
        inspect(get_cell(w,p[0],p[1],p[2]+1),{p[0],p[1],p[2]+1},16);
        if(best<=limit+eps){
            out.hit=true;out.block=best_owner;out.face=best_face;out.state=best_cell.state;out.inside=best<=eps;
            out.point={o.x+d.x*best,o.y+d.y*best,o.z+d.z*best};return out;
        }
        int a=0;if(tmax[1]<tmax[a])a=1;if(tmax[2]<tmax[a])a=2;
        if(!step[a]||!std::isfinite(tmax[a]))return out;
        t=tmax[a];tmax[a]+=dt[a];p[a]+=step[a];
        face=a==0?(step[a]>0?Face::west:Face::east):
             a==1?(step[a]>0?Face::down:Face::up):(step[a]>0?Face::north:Face::south);
    }
    if(clear_to_end)*clear_to_end=t>reach+eps;
    return out;
}

// Resolve a deliberate crosshair press only. Unknown hitboxes are never guessed.
// Resolve occlusion against the same selection shapes and unloaded cells as mining.
bool Gameplay::crosshair_entity(const WorldQuery& w,int32_t& id,Vec3& offset)const{
    if(!entity_bounds_||dead_||!ready_)return false;
    const Vec3 d=direction();
    const double origin[]={player_.position.x,eye_y(),player_.position.z},dir[]={d.x,d.y,d.z};
    double nearest=movement_tuning_.entity_reach;
    const EntityState* hit=nullptr;Box hit_bounds{};
    for(const auto& e:entities_){
        if(e.id==vehicle_id_)continue;
        Box b{};
        if(!entity_bounds_(entity_bounds_context_,e,b))continue;
        if(!finite({b.min_x,b.min_y,b.min_z})||!finite({b.max_x,b.max_y,b.max_z})||
           b.min_x>=b.max_x||b.min_y>=b.max_y||b.min_z>=b.max_z)continue;
        double local[]={origin[0]-e.position.x,origin[1]-e.position.y,origin[2]-e.position.z};
        double at=0;Face face{};
        if(intersect_ray(b,local,dir,0,nearest,Face::up,at,face)&&at>eps&&at<=nearest){
            nearest=at;hit=&e;hit_bounds=b;
        }
    }
    if(!hit)return false;
    bool clear=false;
    target(w,nearest,&clear);
    if(!clear)return false;
    id=hit->id;
    // The intersection is already proven to be on the visible hitbox.
    // Avoid rejecting its face due to floating-point subtraction rounding.
    offset={std::clamp((origin[0]-hit->position.x)+d.x*nearest,hit_bounds.min_x,hit_bounds.max_x),
            std::clamp((origin[1]-hit->position.y)+d.y*nearest,hit_bounds.min_y,hit_bounds.max_y),
            std::clamp((origin[2]-hit->position.z)+d.z*nearest,hit_bounds.min_z,hit_bounds.max_z)};
    return true;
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
    ItemStack old_item{},new_item{};
    if(!action_hotbar_item(size_t(selected_),old_item)||!action_hotbar_item(size_t(slot),new_item)||old_item.item!=new_item.item)attack_age_ticks_=0;
    selected_=slot;item_use_pending_=false;return true;
}
bool Gameplay::server_held_slot(int32_t slot){if(slot<0||slot>=9)return false;if(slot!=selected_){ItemStack old_item{},new_item{};if(!action_hotbar_item(size_t(selected_),old_item)||!action_hotbar_item(size_t(slot),new_item)||old_item.item!=new_item.item)attack_age_ticks_=0;item_use_pending_=false;}selected_=slot;return true;}
bool Gameplay::dig(EventKind action,const BlockHit&h){
    if(action!=EventKind::dig_start&&action!=EventKind::dig_cancel&&action!=EventKind::dig_finish)return false;
    if(!valid_hit(h,player_,eye_y(),movement_tuning_.block_reach))return false;
    GameplayEvent e{};e.kind=action;e.hit=h;return send_sequence(e);
}
bool Gameplay::use_block(const BlockHit&h,int32_t hand){
    if((hand!=0&&hand!=1)||!valid_hit(h,player_,eye_y(),movement_tuning_.block_reach))return false;
    if(hand==1){ItemStack item;if(!action_offhand_item(item)||!item.count)return false;}
    GameplayEvent e{};e.kind=EventKind::use_block;e.hit=h;e.value=hand;return send_sequence(e);
}
bool Gameplay::use_item(int32_t hand,bool server_decides){
    if((hand!=0&&hand!=1)||item_use_pending_)return false;
    ItemStack selected{};bool projected=false;
    if(hand==0){// UseItem transmits the hand, sequence and rotation only. No stack
        // or predicted slot mutation is needed for an online server selector.
        bool known=hotbar_item(size_t(selected_),selected,projected);
        if((projected&&!action_hotbar_item(size_t(selected_),selected))||(known&&!selected.count)||(!server_decides&&(!known||!selected.hashable())))return false;}
    else if(!action_offhand_item(selected)||!selected.count)return false;
    if(item_cooldown_ticks(selected)>0)return false;
    GameplayEvent e{};e.kind=EventKind::use_item;e.value=hand;e.player=player_;
    if(!send_sequence(e))return false;
    // A selector/clock has no continuous use duration. Its ordinary right
    // click must not send a spurious release-use packet a frame later.
    const bool instant=hand==0&&server_decides&&instant_selector_item(selected.item);
    const int use_class=item_interaction_class(selected);
    item_use_pending_=!instant&&(use_class<0||(use_class&1));item_use_hand_=item_use_pending_?hand:-1;return true;
}
bool Gameplay::server_item_use_complete(){
    if(!item_use_pending_)return false;
    item_use_pending_=false;++item_use_completions_;return true;
}
bool Gameplay::release_item(){
    if(!ready_||confirm_pending_||!item_use_pending_)return false;
    GameplayEvent e{};e.kind=EventKind::release_item;if(!send(e))return false;item_use_pending_=false;return true;
}
bool Gameplay::interact_entity(int32_t id,Vec3 relative,bool secondary,int32_t hand){
    if(!ready_||confirm_pending_||(hand!=0&&hand!=1)||!finite(relative)||
       std::abs(relative.x)>4||std::abs(relative.y)>4||std::abs(relative.z)>4)return false;
    auto e=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState&x){return x.id==id;});
    if(e==entities_.end())return false;
    Box bounds;if(entity_bounds_){
        if(!entity_bounds_(entity_bounds_context_,*e,bounds))return false;
        if(relative.x<bounds.min_x||relative.x>bounds.max_x||relative.y<bounds.min_y||relative.y>bounds.max_y||
           relative.z<bounds.min_z||relative.z>bounds.max_z)return false;
    }
    Vec3 hit{e->position.x+relative.x,e->position.y+relative.y,e->position.z+relative.z};
    if(distance_sq(hit,{player_.position.x,eye_y(),player_.position.z})>movement_tuning_.entity_reach*movement_tuning_.entity_reach)return false;
    GameplayEvent event{};event.kind=EventKind::interact_entity;event.value=id;event.button=hand;event.mode=secondary?1:0;event.entity_offset=relative;
    return send(event);
}
bool Gameplay::swing(int32_t hand){
    if(!ready_||confirm_pending_||(hand!=0&&hand!=1))return false;
    GameplayEvent e{};e.kind=EventKind::swing;e.value=hand;return send(e);
}
bool Gameplay::punch(){
    if(!ready_||confirm_pending_)return false;
    GameplayEvent e{};e.kind=EventKind::punch;if(!send(e))return false;attack_age_ticks_=0;return true;
}
double Gameplay::attack_charge()const{
    if(!movement_tuning_.attack_speed_known)return -1;
    return std::clamp((attack_age_ticks_+.5)*movement_tuning_.attack_speed/20.,0.,1.);
}
bool Gameplay::hotbar_item(size_t hotbar,ItemStack& item,bool& projected)const{
    if(hotbar>=9)return false;
    size_t index=36+hotbar;
    if(container_id_==0&&container_known_&&index<slot_count_){
        item=slots_[index];projected=slot_predictions_[index];return true;
    }
    if(mapped_menu()&&container_known_){size_t slot=menu_player_base()+27+hotbar;item=slots_[slot];projected=slot_predictions_[slot];return true;}
    if(hotbar_drop_predictions_[hotbar]){item=hotbar_drop_items_[hotbar];projected=true;return true;}
    if(player_inventory_slot_known(index)){item=player_inventory_[index];projected=false;return true;}
    if(player_inventory_projected_[index]){item=player_inventory_[index];projected=true;return true;}
    return false;
}
bool Gameplay::action_hotbar_item(size_t hotbar,ItemStack& item)const{
    bool projected=false;
    if(!hotbar_item(hotbar,item,projected))return false;
    return !projected||(!hotbar_drop_predictions_[hotbar]&&item.hashable());
}
bool Gameplay::action_offhand_item(ItemStack& item)const{
    if(container_id_==0&&container_known_&&slot_count_==46){item=slots_[45];return item.hashable();}
    if(!player_inventory_slot_known(45)&&!player_inventory_projected_[45])return false;
    item=player_inventory_[45];return item.hashable();
}
bool Gameplay::drop_selected(bool entire){
    if(!ready_||confirm_pending_||book_edit_pending_)return false;
    const size_t hotbar=size_t(selected_),index=36+hotbar;
    ItemStack item{};bool projected=false;
    if(!hotbar_item(hotbar,item,projected)||!valid_stack(item)||item.count<=0)return false;
    GameplayEvent e{};e.kind=EventKind::drop_selected;e.value=entire?1:0;
    if(!send(e))return false;
    // Vanilla drop is locally projected, and correct server state may not echo.
    // Keep no-echo projection distinct from actual server inventory and entity
    // notifications; only explicit user action can send another drop.
    item.count=entire?0:item.count-1;if(!item.count)item={};
    hotbar_drop_items_[hotbar]=item;hotbar_drop_predictions_[hotbar]=true;
    if(container_id_==0&&container_known_&&index<slot_count_){slots_[index]=item;slot_predictions_[index]=true;}
    player_inventory_seen_[index]=false;player_inventory_projected_[index]=false;player_inventory_known_=false;
    return true;
}
bool Gameplay::server_pickup_notice(int32_t item,int32_t player,int32_t amount){
    if(item<0||player<0||amount<=0||amount>65535)return false;
    pickup_notice_={item,player,amount,true};return true;
}
bool Gameplay::server_vehicle(int32_t entity_id,bool controlled){
    if(entity_id<-1||(entity_id<0&&controlled))return false;
    if(entity_id==vehicle_id_){if(controlled!=vehicle_controlled_){vehicle_controlled_=controlled;clear_vehicle_prediction();}return true;}
    clear_mount_capabilities();vehicle_id_=entity_id;vehicle_controlled_=controlled;clear_vehicle_prediction();vehicle_offset_known_=false;vehicle_offset_={};
    player_.riding=entity_id>=0;player_.velocity={};
    if(ready_&&entity_id>=0){auto vehicle=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState& e){return e.id==entity_id;});
        if(vehicle!=entities_.end()){vehicle_offset_={player_.position.x-vehicle->position.x,player_.position.y-vehicle->position.y,player_.position.z-vehicle->position.z};
            vehicle_offset_yaw_=vehicle->yaw;vehicle_offset_known_=std::abs(vehicle_offset_.x)<=4&&std::abs(vehicle_offset_.y)<=4&&std::abs(vehicle_offset_.z)<=4;}}
    return true;
}
bool Gameplay::server_vehicle_correction(int32_t entity_id,Vec3 position,float yaw,float pitch){
    if(entity_id<0||entity_id!=vehicle_id_||!valid(position)||!valid_angles(yaw,pitch))return false;
    auto it=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState& e){return e.id==entity_id;});
    if(it==entities_.end())return false;
    auto next=*it;next.position=position;next.yaw=yaw;next.pitch=pitch;next.velocity={};next.velocity_known=false;
    if(!upsert_entity(next,true))return false;
    clear_vehicle_prediction();
    if(vehicle_offset_known_){const double turn=std::remainder(double(yaw)-vehicle_offset_yaw_,360.)*pi/180.;const double c=std::cos(turn),s=std::sin(turn);Vec3 p{position.x+vehicle_offset_.x*c-vehicle_offset_.z*s,position.y+vehicle_offset_.y,position.z+vehicle_offset_.x*s+vehicle_offset_.z*c};if(valid(p))player_.position=p;}
    return true;
}
bool Gameplay::server_player_motion(Vec3 velocity,bool additive){
    if(!ready_||!finite(velocity)||std::abs(velocity.x)>4||std::abs(velocity.y)>4||std::abs(velocity.z)>4)return false;
    if(additive){velocity.x+=player_.velocity.x;velocity.y+=player_.velocity.y;velocity.z+=player_.velocity.z;}
    if(!finite(velocity)||std::abs(velocity.x)>4||std::abs(velocity.y)>4||std::abs(velocity.z)>4)return false;
    player_.velocity=velocity;if(velocity.y>eps)player_.on_ground=false;return true;
}
bool Gameplay::attack_entity(int32_t id,double reach){
    if(reach==0)reach=movement_tuning_.entity_reach;
    if(!ready_||confirm_pending_||!std::isfinite(reach)||reach<0||reach>6.0||reach>movement_tuning_.entity_reach)return false;
    auto it=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState&e){return e.id==id;});
    if(it==entities_.end())return false;
    Box bounds;
    if(entity_bounds_){
        if(!entity_bounds_(entity_bounds_context_,*it,bounds))return false;
        if(!std::isfinite(bounds.min_x)||!std::isfinite(bounds.max_x)||!std::isfinite(bounds.min_y)||!std::isfinite(bounds.max_y)||
           !std::isfinite(bounds.min_z)||!std::isfinite(bounds.max_z)||bounds.min_x>bounds.max_x||bounds.min_y>bounds.max_y||bounds.min_z>bounds.max_z)return false;
        Vec3 eye{player_.position.x,eye_y(),player_.position.z};
        Vec3 near{std::clamp(eye.x,it->position.x+bounds.min_x,it->position.x+bounds.max_x),
                  std::clamp(eye.y,it->position.y+bounds.min_y,it->position.y+bounds.max_y),
                  std::clamp(eye.z,it->position.z+bounds.min_z,it->position.z+bounds.max_z)};
        if(distance_sq(near,eye)>reach*reach)return false;
    }else if(distance_sq(it->position,player_.position)>reach*reach)return false;
    GameplayEvent e{};e.kind=EventKind::attack_entity;e.value=id;e.player=player_;if(!send(e))return false;attack_age_ticks_=0;return true;
}
bool Gameplay::send_chat(const std::string&s){
    if(!ready_||confirm_pending_||!valid_chat_utf8(s,256))return false;
    GameplayEvent e{};e.kind=EventKind::chat;e.text=s;return send(e);
}
#include "gameplay_chat.inl"
void Gameplay::update_chest_player_slot(size_t slot,ItemStack item,bool projected){
    if(!mapped_menu()||slot<menu_player_base()||slot>=slot_count_)return;
    size_t index=9+slot-menu_player_base();
    player_inventory_[index]=item;player_inventory_seen_[index]=!projected;player_inventory_projected_[index]=projected;
    if(index>=36)hotbar_drop_predictions_[index-36]=false;
    player_inventory_known_=std::all_of(player_inventory_seen_.begin(),player_inventory_seen_.end(),[](bool v){return v;});
}
void Gameplay::reconcile_chest_player_slot(size_t slot,ItemStack item){
    if(!mapped_menu()||slot<9||slot>44)return;
    size_t active=menu_player_base()+slot-9;
    if(slot_predictions_[active]&&!server_directed_pending_&&!same_stack(slots_[active],item)){container_known_=false;player_inventory_projected_.fill(false);clear_predictions();}
    slots_[active]=item;slot_predictions_[active]=false;server_directed_observed(int32_t(active));
}
void Gameplay::set_recipe_catalog(std::vector<RecipePropertyItems> props,std::vector<StonecutRecipe> recipes){recipe_catalog_known_=true;recipe_properties_=std::move(props);stonecut_recipes_=std::move(recipes);selected_stonecut_=-1;stonecut_result_known_=false;}
int Gameplay::recipe_property_contains(const std::string& name,uint32_t item)const{
    for(auto& set:recipe_properties_)if(set.name==name)return std::find(set.ids.begin(),set.ids.end(),item)!=set.ids.end()?1:0;
    return -1;
}
bool Gameplay::recipe_property_accepts(const std::string& name,uint32_t item)const{return recipe_property_contains(name,item)==1;}
bool Gameplay::furnace_eligible(size_t slot,const ItemStack& item)const{
    if(!item.count||!item.hashable()||slot>1)return false;
    // Vanilla furnace input is an ordinary slot, including non-cookable items.
    if(slot==0)return true;
    if(item.item==1151)return true; // exact 779 empty bucket; singleton fuel slot
    int fuel=item_fuel_query_?item_fuel_query_(item_fuel_context_,item.item,0):-1;
    return fuel==1||(fuel<0&&furnace_query_&&furnace_query_(furnace_context_,active_menu_type_,slot,item.item));
}
int Gameplay::furnace_route(const ItemStack& item)const{
    if(!item.count||!item.hashable())return -1;
    const std::string property=active_menu_type_==11?"minecraft:blast_furnace_input":active_menu_type_==23?"minecraft:smoker_input":"minecraft:furnace_input";
    const int smelt=recipe_property_contains(property,item.item);
    if(smelt==1)return 0;
    // Missing property set is not proof of an ordinary non-recipe item.
    if(smelt<0)return -1;
    int fuel=item_fuel_query_?item_fuel_query_(item_fuel_context_,item.item,0):-1;
    if(fuel==1)return 1;
    if(fuel==0)return 2;
    return furnace_query_&&furnace_query_(furnace_context_,active_menu_type_,1,item.item)?1:-1;
}
int Gameplay::stonecut_matches(const StonecutRecipe&r,uint32_t item)const{
    if(!item)return 0;
    if(r.input_tag.empty())return std::find(r.input_ids.begin(),r.input_ids.end(),item)!=r.input_ids.end()?1:0;
    return recipe_tag_query_?recipe_tag_query_(recipe_tag_context_,r.input_tag,item):-1;
}
size_t Gameplay::stonecut_option_count()const{size_t count=0;if(!stonecutter_container()||!container_known_||!slots_[0].count||!slots_[0].complete)return 0;for(auto&r:stonecut_recipes_){int match=stonecut_matches(r,slots_[0].item);if(match<0)return 0;if(match>0)++count;}return count;}
bool Gameplay::stonecut_option(size_t index,ItemStack& item)const{if(index>=stonecut_option_count())return false;for(auto&r:stonecut_recipes_)if(stonecut_matches(r,slots_[0].item)>0){if(!index){item=r.result;return true;}--index;}return false;}
bool Gameplay::request_stonecut_option(size_t index){
    if(server_directed_pending_)return false;
    ItemStack result{};if(!ready_||confirm_pending_||index>INT32_MAX||!stonecut_option(index,result))return false;
    GameplayEvent e{};e.kind=EventKind::menu_button;e.container=container_id_;e.value=int32_t(index);if(!send(e))return false;selected_stonecut_=int32_t(index);stonecut_result_known_=false;return true;}
void Gameplay::set_enchantment_name_query(EnchantmentNameQuery q,void* context){
    if(q==enchant_name_query_&&context==enchant_name_context_)return;
    enchant_name_query_=q;enchant_name_context_=context;
    for(size_t i=0;i<slot_count_;++i)resolve_enchantment_hash(slots_[i]);
    resolve_enchantment_hash(cursor_);for(auto& item:player_inventory_)resolve_enchantment_hash(item);
}
void Gameplay::set_potion_hash_query(PotionHashQuery q,void* context){
    if(q==potion_hash_query_&&context==potion_hash_context_)return;
    potion_hash_query_=q;potion_hash_context_=context;
    for(size_t i=0;i<slot_count_;++i)resolve_potion_hash(slots_[i]);
    resolve_potion_hash(cursor_);for(auto& item:player_inventory_)resolve_potion_hash(item);
}
void Gameplay::resolve_enchantment_hash(ItemStack& item)const{
    auto resolve=[&](const std::vector<EnchantValue>& list,uint32_t& hash){
        if(!enchant_name_query_||list.size()>64)return false;
        std::vector<std::pair<uint32_t,uint32_t>> rows;rows.reserve(list.size());
        for(auto v:list){std::string name;if(!enchant_name_query_(enchant_name_context_,v.id,name)||name.empty()||name.size()>256||name.find(':')==std::string::npos)return false;
            for(unsigned char c:name)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c==':'||c=='_'||c=='/'||c=='.'||c=='-'))return false;
            rows.emplace_back(ComponentHash::ascii(name),ComponentHash::integer(v.level));
        }return ComponentHash::map(std::move(rows),hash);
    };
    if(item.enchant_present)item.enchant_hash_known=resolve(item.enchantments,item.enchant_hash);
    if(item.stored_enchant_present)item.stored_enchant_hash_known=resolve(item.stored_enchantments,item.stored_enchant_hash);
}
void Gameplay::resolve_use_cooldown_hash(ItemStack& item)const{
    if(item.use_cooldown_present)item.use_cooldown_hash_known=use_cooldown_component_hash(item.use_cooldown_seconds,item.use_cooldown_group,item.use_cooldown_hash);
}
void Gameplay::resolve_potion_hash(ItemStack& item)const{
    if(item.potion_present){
        if(!item.potion_simple)item.potion_hash_known=false;
        else if(item.potion_base_present&&!item.potion_color_present)item.potion_hash_known=potion_hash_query_&&potion_hash_query_(potion_hash_context_,item.potion_id,item.potion_hash);
        else{std::string name;item.potion_hash_known=(!item.potion_base_present||(potion_name_query_&&potion_name_query_(potion_name_context_,item.potion_id,name)&&!name.empty()))&&simple_potion_contents_hash(name,item.potion_color_present,item.potion_color,item.potion_hash);}
    }
    resolve_enchantment_hash(item);resolve_banner_hash(item);resolve_trim_hash(item);resolve_use_cooldown_hash(item);
    if(item.use_effects_present)item.use_effects_hash_known=use_effects_component_hash(item.use_effects_can_sprint,item.use_effects_vibrations,item.use_effects_speed,item.use_effects_hash);
    if(item.lodestone){const auto& target=*item.lodestone;item.lodestone_hash_known=lodestone_component_hash(target.target_known,target.dimension,target.pos.x,target.pos.y,target.pos.z,target.tracked,item.lodestone_hash);}
}
void Gameplay::set_potion_name_query(BannerNameQuery q,void* context){
    if(q==potion_name_query_&&context==potion_name_context_)return;
    potion_name_query_=q;potion_name_context_=context;
    for(size_t i=0;i<slot_count_;++i)resolve_potion_hash(slots_[i]);
    resolve_potion_hash(cursor_);for(auto& item:player_inventory_)resolve_potion_hash(item);
}
bool Gameplay::server_item_cooldown(const std::string& group,int32_t ticks){
    if(ticks<0||!item_resource_key(group))return false;
    auto found=std::find_if(item_cooldowns_.begin(),item_cooldowns_.end(),[&](const auto& row){return row.group==group;});
    if(!ticks){if(found!=item_cooldowns_.end())item_cooldowns_.erase(found);return true;}
    if(found!=item_cooldowns_.end()){found->ticks=uint32_t(ticks);return true;}
    if(item_cooldowns_.size()>=64)return false;
    item_cooldowns_.push_back({group,uint32_t(ticks)});return true;
}
uint32_t Gameplay::item_cooldown_ticks(const ItemStack& item)const{
    if(!item.count||!item.item||item_cooldowns_.empty())return 0;
    std::string group;
    if(item.use_cooldown_present&&!item.use_cooldown_group.empty())group=item.use_cooldown_group;
    else if(!cooldown_item_name_query_||!cooldown_item_name_query_(cooldown_item_context_,item.item,group))return 0;
    if(!item_resource_key(group))return 0;
    auto row=std::find_if(item_cooldowns_.begin(),item_cooldowns_.end(),[&](const auto& active){return active.group==group;});return row==item_cooldowns_.end()?0:row->ticks;
}
void Gameplay::tick_item_cooldowns(){
    for(auto& row:item_cooldowns_)if(row.ticks)--row.ticks;
    item_cooldowns_.erase(std::remove_if(item_cooldowns_.begin(),item_cooldowns_.end(),[](const auto& row){return !row.ticks;}),item_cooldowns_.end());
}

bool Gameplay::brew_eligible(size_t slot,ItemStack item)const{
    if(!item.count||!item.hashable())return false;
    if(slot<3){const int v=recipe_property_contains("minecraft:brewing_input",item.item);return v==1||(v<0&&recipe_property_accepts("minecraft:brewing_inputs",item.item))||(recipe_tag_query_&&recipe_tag_query_(recipe_tag_context_,"minecraft:brewing_potion_inputs",item.item)==1);}
    if(slot==3){const int v=recipe_property_contains("minecraft:brewing_reagent",item.item);return v==1||(v<0&&recipe_property_accepts("minecraft:brewing_reagents",item.item));}
    if(slot!=4)return false;
    const int fuel=item_fuel_query_?item_fuel_query_(item_fuel_context_,item.item,1):-1;
    return fuel==1||(fuel<0&&furnace_query_&&furnace_query_(furnace_context_,12,slot,item.item));
}
bool Gameplay::enchant_eligible(size_t slot,ItemStack item)const{
    if(!item.count||!item.hashable())return false;
    if(slot==1)return item.item==1037&&item.complete; // exact local 779 registry lapis
    return slot==0&&enchant_item_query_&&enchant_item_query_(enchant_item_context_,item.item)&&!item.enchant_present&&!item.stored_enchant_present&&(item.complete||item.only_damage_patch());
}
bool Gameplay::enchant_option(size_t index,int32_t& cost,int32_t& clue,int32_t& level)const{
    return enchanting_container()&&index<3&&menu_property(index,cost)&&menu_property(4+index,clue)&&menu_property(7+index,level)&&cost>0&&clue>=0&&level>0;
}
bool Gameplay::request_enchant_option(size_t index){
    if(server_directed_pending_)return false;
    int32_t cost=0,clue=0,level=0;
    if(!ready_||confirm_pending_||!container_known_||enchant_pending_||!experience_known_||cursor_.count||!enchant_option(index,cost,clue,level)||uint32_t(cost)>experience_level_||index+1>experience_level_||
       !enchant_eligible(0,slots_[0])||slots_[0].count!=1||!enchant_eligible(1,slots_[1])||size_t(slots_[1].count)<index+1)return false;
    GameplayEvent e{};e.kind=EventKind::menu_button;e.container=container_id_;e.value=int32_t(index);if(!send(e))return false;
    enchant_pending_=true;experience_known_=false;menu_property_known_.fill(false);return true;
}
void Gameplay::clear_merchant(){merchant_menu_=false;merchant_result_known_=false;merchant_offer_window_=-1;merchant_selected_=-1;merchant_browse_=0;merchant_offers_.clear();merchant_status_={};}
bool Gameplay::set_merchant_offers(int32_t id,std::vector<MerchantOffer> offers,MerchantStatus status){
    if(id<=0||offers.size()>256||status.level<0||status.xp<0)return false;
    for(auto& o:offers)if(!valid_stack(o.base_a)||!o.base_a.complete||!o.base_a.count||!valid_stack(o.cost_b)||!o.cost_b.complete||
       !valid_stack(o.result)||!o.result.count||o.uses<0||o.max_uses<=0||o.xp<0||!std::isfinite(o.price_multiplier)||o.price_multiplier<0||o.price_multiplier>1000)return false;
    merchant_offer_window_=id;merchant_offers_=std::move(offers);merchant_status_=status;
    // New catalog may change price/availability. Do not retain local selected
    // offer or authorize an old result through an updated list.
    merchant_selected_=-1;merchant_browse_=std::min(merchant_browse_,merchant_offers_.empty()?size_t(0):merchant_offers_.size()-1);merchant_result_known_=false;return true;
}
bool Gameplay::merchant_offer(size_t index,MerchantOfferView& view)const{
    if(index>=merchant_offer_count())return false;
    const auto& offer=merchant_offers_[index];view={offer,0,false};resolve_potion_hash(view.offer.result);
    if(!stack_limit_query_)return true;
    uint32_t limit=stack_limit_query_(stack_limit_context_,offer.base_a.item);
    if(!limit||limit>65535||!offer.base_a.count||uint32_t(offer.base_a.count)>limit||!std::isfinite(offer.price_multiplier)||offer.price_multiplier<0||offer.price_multiplier>1000)return true;
    // Actual public MerchantOffer neutral witnesses: clamp base + positive
    // demand surcharge + special adjustment to [1, max stack]. Float product
    // mirrors observed Java arithmetic, with explicit bounded intermediate.
    int64_t product=int64_t(offer.base_a.count)*offer.demand;if(product<INT32_MIN||product>INT32_MAX)return true;
    float variation=float(product)*offer.price_multiplier;
    if(!std::isfinite(variation)||variation>float(INT32_MAX)||variation<float(INT32_MIN))return true;
    double price=double(offer.base_a.count)+std::max(0.,std::floor(double(variation)))+double(offer.special_price);
    view.adjusted_a=uint32_t(std::clamp(price,1.,double(limit)));
    view.available=!offer.out_of_stock&&offer.uses<offer.max_uses&&view.offer.result.hashable();return true;
}
void Gameplay::browse_trade(int direction){
    const size_t count=merchant_offer_count();if(!count)return;
    if(direction<0&&merchant_browse_>0)--merchant_browse_;
    else if(direction>0&&merchant_browse_+1<count)++merchant_browse_;
}
bool Gameplay::request_trade_offer(size_t index){
    if(server_directed_pending_)return false;
    MerchantOfferView view{};if(!ready_||confirm_pending_||!container_known_||cursor_.count||!merchant_offer(index,view)||!view.available||!view.adjusted_a)return false;
    GameplayEvent e{};e.kind=EventKind::select_trade;e.value=int32_t(index);e.container=container_id_;if(!send(e))return false;
    merchant_selected_=int32_t(index);merchant_browse_=index;merchant_result_known_=false;return true;
}
bool Gameplay::merchant_input_eligible(size_t slot,ItemStack item)const{
    MerchantOfferView view{};if(slot>1||merchant_selected_<0||!merchant_offer(size_t(merchant_selected_),view)||!view.available||!item.hashable()||!item.count)return false;
    return slot==0?item.item==view.offer.base_a.item:item.item==view.offer.cost_b.item;
}
bool Gameplay::prepare_merchant_take(GameplayEvent&e)const{
    MerchantOfferView view{};
    if(!ready_||confirm_pending_||!merchant_container()||!container_known_||!merchant_result_known_||merchant_selected_<0||
       !merchant_offer(size_t(merchant_selected_),view)||!view.available||!view.adjusted_a||!cursor_.complete||cursor_.count)return false;
    // Scoped single trade: exact current counts, not a bulk repeat or guessed
    // output refill. Actual server must have supplied matching result slot.
    if(!slots_[0].hashable()||slots_[0].item!=view.offer.base_a.item||uint32_t(slots_[0].count)!=view.adjusted_a||
       !slots_[1].hashable()||slots_[1].item!=view.offer.cost_b.item||slots_[1].count!=view.offer.cost_b.count||!same_stack(slots_[2],view.offer.result))return false;
    e={};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=2;e.merchant_menu=true;e.merchant_take_verified=true;e.slot_item=slots_[2];e.craft_input=slots_[0];e.craft_grid[0]=slots_[1];e.carried=cursor_;
    ItemStack result{};return predict_merchant_take(e,result);
}
bool Gameplay::can_take_trade_result()const{GameplayEvent e{};return prepare_merchant_take(e);}
bool Gameplay::request_anvil_rename(const std::string& name){
    if(server_directed_pending_)return false;
    if(!ready_||confirm_pending_||!anvil_container()||!container_known_||!slots_[0].hashable()||slots_[0].count!=1||(slots_[1].count&&!anvil_repair_eligible(slots_[1]))||cursor_.count||!valid_chat_utf8(name,50,true))return false;
    GameplayEvent e{};e.kind=EventKind::anvil_rename;e.container=container_id_;e.text=name;if(!send(e))return false;
    anvil_requested_name_=name;anvil_rename_pending_=true;anvil_result_known_=false;menu_property_known_[0]=false;return true;
}
namespace {
ItemStack anvil_comparable(ItemStack item,bool strip_damage,bool strip_enchant,bool strip_name){
    if(strip_damage){item.component_flags&=~4u;item.damage=0;}
    item.extra_component_flags&=~2u;item.repair_cost=0;
    if(strip_name){item.extra_component_flags&=~1u;item.custom_name_length=0;item.custom_name={};}
    if(strip_enchant){item.enchant_present=item.stored_enchant_present=false;item.enchant_hash_known=item.stored_enchant_hash_known=false;item.enchant_hash=item.stored_enchant_hash=0;item.enchantments.clear();item.stored_enchantments.clear();}
    item.complete=!(item.component_flags||item.removed_flags||item.unknown_removed||item.extra_component_flags||item.extra_removed_flags||item.enchant_present||item.stored_enchant_present||item.potion_present||item.use_effects_present||item.use_effects_removed||item.use_cooldown_present||item.lodestone||item.map_present||item.map_post_present||item.base_color_present||item.dyed_color_present||item.banner_present||item.trim_present||item.book_patch());
    return item;
}
bool expected_enchant_subset(const std::vector<EnchantValue>& base,const std::vector<EnchantValue>& addition,const std::vector<EnchantValue>& result,bool& changed){
    auto level=[](const auto& rows,uint32_t id){auto it=std::find_if(rows.begin(),rows.end(),[&](const auto& x){return x.id==id;});return it==rows.end()?0u:it->level;};
    for(auto v:base)if(level(result,v.id)<v.level)return false;
    for(auto v:result){uint32_t a=level(base,v.id),b=level(addition,v.id);if(!a&&!b)return false;
        uint32_t highest=std::max(a,b);if(a&&a==b&&highest<UINT32_MAX)++highest;
        if(!v.level||v.level>highest)return false;
    }
    changed=!same_enchants(base,result);return true;
}
}
bool Gameplay::anvil_repair_eligible(ItemStack addition)const{
    const auto& base=slots_[0];
    if(base.count!=1||!base.hashable()||!addition.count||!addition.hashable()||base.removed_flags&2||base.component_flags&2)return false;
    // Enchanted book application or book combination, exact observed patch.
    if(addition.item==1420&&addition.count==1&&addition.stored_enchant_present&&!addition.stored_enchantments.empty())return true;
    if(!anvil_repair_query_)return false;
    if(addition.item==base.item)return addition.count==1&&!(addition.component_flags&2)&&!(addition.removed_flags&2)&&anvil_repair_query_(anvil_repair_context_,base.item,0)>0;
    return addition.complete&&(base.component_flags&4)&&base.damage&&anvil_repair_query_(anvil_repair_context_,base.item,addition.item)>0;
}
bool Gameplay::prepare_anvil_repair(GameplayEvent&e)const{
    int32_t cost=0;
    if(!ready_||confirm_pending_||!anvil_container()||!container_known_||!anvil_result_known_||
       !menu_property(0,cost)||cost<=0||(!creative_mode()&&(!experience_known_||cost>39||uint32_t(cost)>experience_level_))||cursor_.count||!anvil_repair_eligible(slots_[1]))return false;
    const auto& base=slots_[0];const auto& addition=slots_[1];const auto& result=slots_[2];
    if(!result.hashable()||result.count!=1||base.item!=result.item||result.removed_flags&2||result.component_flags&2)return false;
    if(anvil_rename_pending_){if(anvil_requested_name_.empty()){if(result.extra_component_flags&1)return false;}else if(!(result.extra_component_flags&1)||result.custom_name_length!=anvil_requested_name_.size()||!std::equal(anvil_requested_name_.begin(),anvil_requested_name_.end(),result.custom_name.begin()))return false;}
    const bool book=addition.item==1420&&addition.stored_enchant_present;
    const bool combine=!book&&base.item==addition.item;
    bool ench_changed=false;uint32_t used=1,expected=base.damage;
    if(!book){
        uint32_t max=anvil_repair_query_?anvil_repair_query_(anvil_repair_context_,base.item,combine?0:addition.item):0;
        if(!max||max>INT32_MAX/12||base.damage>max||result.damage>max||(combine&&addition.damage>max))return false;
        if(combine){const uint64_t remaining=uint64_t(max-base.damage)+uint64_t(max-addition.damage)+max*12ull/100;expected=remaining>=max?0:max-uint32_t(remaining);}
        else{const uint32_t unit=max/4;if(!unit||!base.damage)return false;used=std::min(uint32_t(addition.count),(base.damage+unit-1)/unit);expected=base.damage-std::min(base.damage,used*unit);}
    }
    const uint32_t observed=(result.component_flags&4)?result.damage:0;
    if(observed!=expected)return false;
    if(!same_components(anvil_comparable(base,true,book||combine,anvil_rename_pending_),anvil_comparable(result,true,book||combine,anvil_rename_pending_)))return false;
    if(book||combine){
        const bool stored=base.item==1420;
        const auto& before=stored?base.stored_enchantments:base.enchantments;
        const auto& extra=book?addition.stored_enchantments:addition.enchantments;
        const auto& after=stored?result.stored_enchantments:result.enchantments;
        if((stored?!same_enchants(base.enchantments,result.enchantments):!same_enchants(base.stored_enchantments,result.stored_enchantments))||!expected_enchant_subset(before,extra,after,ench_changed))return false;
    }
    if(!used||used>64||(!ench_changed&&expected>=base.damage&&!anvil_rename_pending_))return false;
    e={};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=2;e.anvil_menu=true;e.anvil_take_verified=true;e.anvil_repair=true;e.anvil_material_used=uint16_t(used);e.slot_item=result;e.craft_input=base;e.craft_grid[0]=addition;e.carried=cursor_;
    ItemStack taken{};return predict_anvil_take(e,taken);
}
bool Gameplay::prepare_anvil_take(GameplayEvent&e)const{
    if(anvil_container()&&slots_[1].count)return prepare_anvil_repair(e);
    int32_t cost=0;
    if(!ready_||confirm_pending_||!anvil_container()||!container_known_||!anvil_rename_pending_||!anvil_result_known_||
       !menu_property(0,cost)||cost<=0||(!creative_mode()&&(!experience_known_||cost>39||uint32_t(cost)>experience_level_))||slots_[1].count||cursor_.count)return false;
    auto base=slots_[0],result=slots_[2];
    if(anvil_requested_name_.empty()){if(!(base.extra_component_flags&1)||(result.extra_component_flags&1)||result.custom_name_length)return false;}
    else if(!(result.extra_component_flags&1)||result.custom_name_length!=anvil_requested_name_.size()||!std::equal(anvil_requested_name_.begin(),anvil_requested_name_.end(),result.custom_name.begin()))return false;
    // Rename-only: do not infer repair/combine/enchant changes. Other known
    // component patches must remain exactly equal on the actual server output.
    base.extra_component_flags=result.extra_component_flags=0;base.extra_removed_flags=result.extra_removed_flags=0;
    base.custom_name_length=result.custom_name_length=0;base.custom_name={};result.custom_name={};base.repair_cost=result.repair_cost=0;
    base.complete=!(base.component_flags||base.removed_flags||base.unknown_removed||base.potion_present||base.use_effects_present||base.use_effects_removed||base.use_cooldown_present||base.lodestone||base.enchant_present||base.stored_enchant_present||base.map_present||base.map_post_present||base.base_color_present||base.dyed_color_present||base.banner_present||base.trim_present||base.book_patch());result.complete=!(result.component_flags||result.removed_flags||result.unknown_removed||result.potion_present||result.use_effects_present||result.use_effects_removed||result.use_cooldown_present||result.lodestone||result.enchant_present||result.stored_enchant_present||result.map_present||result.map_post_present||result.base_color_present||result.dyed_color_present||result.banner_present||result.trim_present||result.book_patch());
    if(!same_components(base,result))return false;
    e={};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=2;e.anvil_menu=true;e.anvil_take_verified=true;e.slot_item=slots_[2];e.craft_input=slots_[0];e.carried=cursor_;
    ItemStack taken{};return predict_anvil_take(e,taken);
}
bool Gameplay::can_take_anvil_result()const{GameplayEvent e{};return prepare_anvil_take(e);}
bool Gameplay::smith_eligible(size_t slot,const ItemStack& item)const{
    if(slot>=3||!item.count||!item.hashable())return false;
    static constexpr const char* property[]={"minecraft:smithing_template","minecraft:smithing_base","minecraft:smithing_addition"};
    const int accepted=recipe_property_contains(property[slot],item.item);
    return accepted==1||(accepted<0&&smith_slot_query_&&smith_slot_query_(smith_context_,slot,item.item));
}
namespace {ItemStack without_trim(ItemStack item){item.trim_present=false;item.trim_hash_known=false;item.trim_material=item.trim_pattern=item.trim_hash=0;item.complete=!(item.component_flags||item.removed_flags||item.unknown_removed||item.extra_component_flags||item.extra_removed_flags||item.enchant_present||item.stored_enchant_present||item.potion_present||item.use_effects_present||item.use_effects_removed||item.use_cooldown_present||item.lodestone||item.map_present||item.map_post_present||item.base_color_present||item.dyed_color_present||item.banner_present||item.book_patch());return item;}}
bool Gameplay::smith_trim_result(const std::array<ItemStack,3>& grid,const ItemStack& out)const{
    if(!out.trim_present||!out.hashable()||out.count!=1||grid[1].count!=1||!grid[0].complete||!grid[2].complete)return false;
    static constexpr const char* property[]={"minecraft:smithing_template","minecraft:smithing_base","minecraft:smithing_addition"};
    for(size_t i=0;i<3;++i)if(!grid[i].count||!grid[i].hashable()||recipe_property_contains(property[i],grid[i].item)!=1)return false;
    // Vanilla trim applies an observed trim to the same base, preserving all
    // other components. Do not invent a material/pattern nor infer result.
    return (!grid[1].trim_present||grid[1].trim_material!=out.trim_material||grid[1].trim_pattern!=out.trim_pattern)&&same_components(without_trim(grid[1]),without_trim(out));
}
bool Gameplay::prepare_smith_take(GameplayEvent&e)const{
    if(!ready_||confirm_pending_||!smithing_container()||!container_known_||!smith_result_known_||cursor_.count||!cursor_.complete)return false;
    std::array<ItemStack,3> input{slots_[0],slots_[1],slots_[2]};if(!((smith_recipe_query_&&smith_recipe_query_(smith_context_,input,slots_[3]))||smith_trim_result(input,slots_[3])))return false;
    e={};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=3;e.smith_menu=true;e.smith_take_verified=true;e.slot_item=slots_[3];e.carried=cursor_;
    e.craft_table.resize(1);
    for(size_t i=0;i<3;++i)e.craft_table[0].grid[i]=input[i];
    ItemStack result{};return predict_smith_take(e,result);
}
bool Gameplay::can_take_smithing_result()const{GameplayEvent e{};return prepare_smith_take(e);}
bool Gameplay::grindstone_eligible(ItemStack item)const{
    if(!item.count||!item.hashable()||!valid_stack(item))return false;
    const bool enchant=!item.enchantments.empty()||!item.stored_enchantments.empty();
    return enchant||(item_max_damage(item)>0&&!(item.component_flags&8));
}
bool Gameplay::prepare_grindstone_take(GameplayEvent&e)const{
    if(!ready_||confirm_pending_||!grindstone_container()||!container_known_||!grindstone_result_known_||cursor_.count||
       !slots_[2].hashable()||!slots_[2].count||slots_[2].count>2)return false;
    const auto& a=slots_[0];const auto& b=slots_[1];const auto& out=slots_[2];
    if((a.count&&(!grindstone_eligible(a)||a.count!=1))||(b.count&&(!grindstone_eligible(b)||b.count!=1))||(!a.count&&!b.count))return false;
    const auto& first=a.count?a:b;
    // Enchanted book may become a plain book; all other observed outputs
    // preserve item kind. Curse and remaining enchantment patches stay exact.
    if(out.item!=first.item&&!(first.item==1420&&out.item==1170))return false;
    if(a.count&&b.count){
        if(a.item!=b.item)return false;
        uint32_t m1=item_max_damage(a),m2=item_max_damage(b);
        if(m1&&m2&&!(a.component_flags&8)&&!(b.component_flags&8)){
            if(out.count!=1)return false;
            uint32_t max=std::max(m1,m2),da=(a.component_flags&4)?a.damage:0,db=(b.component_flags&4)?b.damage:0;
            if(da>m1||db>m2||item_max_damage(out)!=max)return false;
            uint64_t remaining=uint64_t(m1-da)+uint64_t(m2-db)+max*5ull/100;
            const uint32_t expected=remaining>=max?0:max-uint32_t(remaining);
            const uint32_t observed=(out.component_flags&4)?out.damage:0;
            if(expected!=observed)return false;
        }else if(out.count!=2||!same_stack(a,b))return false;
    }else if(out.count!=1||(first.enchantments.empty()&&first.stored_enchantments.empty()))return false;
    e={};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=2;e.grindstone_menu=true;e.grindstone_take_verified=true;e.slot_item=out;e.carried=cursor_;e.craft_grid[0]=a;e.craft_grid[1]=b;
    ItemStack result{};return predict_grindstone_take(e,result);
}
bool Gameplay::can_take_grindstone_result()const{GameplayEvent e{};return prepare_grindstone_take(e);}

bool Gameplay::cartography_eligible(size_t slot,const ItemStack& item)const{
    if(!item.count||!item.hashable())return false;
    if(slot==0)return item.item==1262&&item.map_present;
    return slot==1&&item.complete&&(item.item==1407||item.item==1169||item.item==498);
}
bool Gameplay::prepare_cartography_take(GameplayEvent&e)const{
    if(!ready_||confirm_pending_||!cartography_container()||!container_known_||!cartography_result_known_||cursor_.count)return false;
    e={};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=2;e.cartography_menu=true;e.cartography_take_verified=true;e.slot_item=slots_[2];e.carried=cursor_;e.craft_grid[0]=slots_[0];e.craft_grid[1]=slots_[1];
    ItemStack result{};return predict_cartography_take(e,result);
}
bool Gameplay::can_take_cartography_result()const{GameplayEvent e{};return prepare_cartography_take(e);}

bool Gameplay::beacon_eligible(const ItemStack& item)const{
    return item.count>0&&item.hashable()&&recipe_tag_query_&&recipe_tag_query_(recipe_tag_context_,"minecraft:beacon_payment_items",item.item)==1;
}
bool Gameplay::beacon_state(int32_t& level,int32_t& primary,int32_t& secondary)const{
    int32_t p=0,s=0;
    if(!beacon_container()||!menu_property(0,level)||level<0||level>4||!menu_property(1,p)||!menu_property(2,s)||p<0||s<0||p>65535||s>65535)return false;
    primary=p-1;secondary=s-1;return true;
}
bool Gameplay::beacon_effect_allowed(int32_t primary,int32_t secondary)const{
    int32_t level=0,p=-1,s=-1;if(!beacon_state(level,p,s)||level<1)return false;
    const int minimum=primary==0||primary==2?1:primary==7||primary==10?2:primary==4?3:5;
    if(level<minimum)return false;
    return secondary==-1||(level==4&&(secondary==primary||secondary==9));
}
bool Gameplay::request_beacon_effect(int32_t primary,int32_t secondary){
    if(server_directed_pending_)return false;
    if(!ready_||confirm_pending_||!beacon_container()||!container_known_||beacon_pending_||cursor_.count||slots_[0].count!=1||!beacon_eligible(slots_[0])||!beacon_effect_allowed(primary,secondary))return false;
    GameplayEvent e{};e.kind=EventKind::beacon_effect;e.container=container_id_;e.state=container_state_;e.value=primary;e.button=secondary;e.slot_item=slots_[0];e.beacon_menu=true;e.beacon_input_verified=true;
    if(!send(e))return false;
    // SetBeacon is not a hashed click. Never predict payment deletion or
    // effects. Wait for actual authoritative slot and property updates.
    beacon_pending_=true;return true;
}

void Gameplay::resolve_banner_hash(ItemStack& item)const{
    if(!item.banner_present)return;
    item.banner_hash_known=false;
    if(item.banner_layers.size()>16||!banner_name_query_)return;
    std::vector<std::string> names;names.reserve(item.banner_layers.size());
    for(auto& row:item.banner_layers){std::string name;if(!banner_name_query_(banner_context_,row.pattern,name)||name.empty()||name.size()>192)return;names.push_back(std::move(name));}
    std::vector<std::pair<std::string_view,uint8_t>> layers;for(size_t i=0;i<names.size();++i)layers.push_back({names[i],item.banner_layers[i].dye});
    item.banner_hash_known=ComponentHash::banner_layers(layers,item.banner_hash);
}
void Gameplay::set_banner_queries(BannerNameQuery name,BannerTagQuery tag,void* context){
    if(name==banner_name_query_&&tag==banner_tag_query_&&context==banner_context_)return;
    banner_name_query_=name;banner_tag_query_=tag;banner_context_=context;
    for(size_t i=0;i<slot_count_;++i)resolve_banner_hash(slots_[i]);
    resolve_banner_hash(cursor_);for(auto& item:player_inventory_)resolve_banner_hash(item);
}
void Gameplay::resolve_trim_hash(ItemStack& item)const{
    if(!item.trim_present)return;
    item.trim_hash_known=false;
    std::string material,pattern;
    if(trim_material_name(item.trim_material,material)&&trim_pattern_name(item.trim_pattern,pattern))item.trim_hash_known=ComponentHash::armor_trim(material,pattern,item.trim_hash);
}
void Gameplay::set_trim_queries(BannerNameQuery material,BannerNameQuery pattern,void* context){
    if(material==trim_material_query_&&pattern==trim_pattern_query_&&context==trim_context_)return;
    trim_material_query_=material;trim_pattern_query_=pattern;trim_context_=context;
    for(size_t i=0;i<slot_count_;++i)resolve_trim_hash(slots_[i]);
    resolve_trim_hash(cursor_);for(auto& item:player_inventory_)resolve_trim_hash(item);
}
bool Gameplay::loom_eligible(size_t slot,const ItemStack& item)const{
    if(!item.count||!item.hashable())return false;
    if(slot==0)return item.item>=1442&&item.item<=1457;
    if(slot==1)return item.complete&&item.item>=1223&&item.item<=1238;
    if(slot!=2||item.count!=1||!banner_tag_query_)return false;
    auto tag=loom_pattern_tag(item);std::vector<uint32_t> list;
    return tag&&banner_tag_query_(banner_context_,tag,list)&&!list.empty()&&list.size()<=256;
}
bool Gameplay::loom_options(std::vector<uint32_t>& out)const{
    if(!loom_container()||!container_known_||!banner_tag_query_||!banner_name_query_||!loom_eligible(0,slots_[0])||!loom_eligible(1,slots_[1])||slots_[0].banner_layers.size()>=6)return false;
    const char* tag=loom_pattern_tag(slots_[2]);std::vector<uint32_t> list;
    if(!tag||!banner_tag_query_(banner_context_,tag,list)||list.empty()||list.size()>256)return false;
    std::vector<uint32_t> sorted=list;std::sort(sorted.begin(),sorted.end());if(std::adjacent_find(sorted.begin(),sorted.end())!=sorted.end())return false;
    for(auto id:list){std::string name;if(id>INT32_MAX||!banner_name_query_(banner_context_,id,name)||name.empty()||name.size()>192)return false;}
    out.swap(list);return true;
}
size_t Gameplay::loom_option_count()const{std::vector<uint32_t> options;return loom_options(options)?options.size():0;}
bool Gameplay::loom_option(size_t index,uint32_t& pattern,std::string& name)const{std::vector<uint32_t> options;if(!loom_options(options)||index>=options.size())return false;pattern=options[index];return banner_name_query_(banner_context_,pattern,name);}
bool Gameplay::request_loom_pattern(size_t index){
    if(server_directed_pending_)return false;
    uint32_t pattern=0;std::string name;
    if(!ready_||confirm_pending_||cursor_.count||!loom_option(index,pattern,name))return false;
    int32_t selected=-1;if(loom_result_known_&&menu_property(0,selected)&&selected==int32_t(index))return true;
    GameplayEvent e{};e.kind=EventKind::menu_button;e.container=container_id_;e.value=int32_t(index);e.loom_menu=true;
    if(!send(e))return false;
    loom_result_known_=false;return true;
}
bool Gameplay::prepare_loom_take(GameplayEvent&e)const{
    if(!ready_||confirm_pending_||!loom_container()||!container_known_||!loom_result_known_||cursor_.count)return false;
    int32_t selected=-1;uint32_t pattern=0;std::string name;if(!menu_property(0,selected)||selected<0||!loom_option(size_t(selected),pattern,name))return false;
    e={};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=3;e.loom_menu=true;e.loom_take_verified=true;e.slot_item=slots_[3];e.carried=cursor_;e.value=int32_t(pattern);
    for(size_t i=0;i<3;++i)e.craft_grid[i]=slots_[i];
    ItemStack result{};return predict_loom_take(e,result);
}
bool Gameplay::can_take_loom_result()const{GameplayEvent e{};return prepare_loom_take(e);}

uint32_t Gameplay::item_max_damage(const ItemStack& item)const{
    if(!item.count||!item.item||!item.hashable()||(item.removed_flags&2))return 0;
    if(item.component_flags&2)return item.max_damage;
    return item_max_damage_query_?item_max_damage_query_(item_max_damage_context_,item.item):0;
}
bool Gameplay::equipment_click_allowed(size_t slot,const ItemStack& carried)const{
    if(slot<5||slot>8||!container_known_)return false;
    const auto& current=slots_[slot];
    // Exact known enchantment identifiers allow ordinary removal; binding
    // curse remains prohibited unless the server actually granted creative.
    if(current.count){
        if(!current.hashable())return false;
        if(!creative_mode()){
            for(const auto& list:{&current.enchantments,&current.stored_enchantments})for(auto v:*list){std::string name;
                if(!enchant_name_query_||!enchant_name_query_(enchant_name_context_,v.id,name)||name=="minecraft:binding_curse")return false;}
        }
    }
    return !carried.count||(carried.hashable()&&equipment_slot_query_&&equipment_slot_query_(equipment_slot_context_,carried.item)==int(slot));
}
bool Gameplay::mount_gear_click_allowed(size_t slot,const ItemStack& carried)const{
    if(!mount_container()||!container_known_||slot>=2||!mount_gear_query_)return false;
    auto entity=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState& e){return e.id==mount_menu_entity_;});
    if(entity==entities_.end()||mount_gear_query_(mount_gear_context_,entity->id,entity->type,mount_menu_kind_,slot,0)!=1)return false;
    const auto& current=slots_[slot];
    if(current.count){
        if(!current.hashable()||current.count!=1)return false;
        if(!creative_mode())for(const auto* list:{&current.enchantments,&current.stored_enchantments})for(auto v:*list){std::string name;
            if(!enchant_name_query_||!enchant_name_query_(enchant_name_context_,v.id,name)||name=="minecraft:binding_curse"||name.rfind("minecraft:",0)!=0)return false;}
    }
    return !carried.count||(carried.hashable()&&mount_gear_query_(mount_gear_context_,entity->id,entity->type,mount_menu_kind_,slot,carried.item)==1);
}
bool Gameplay::mount_gear_actionable(size_t slot)const{return !server_directed_pending_&&!book_edit_pending_&&mount_gear_click_allowed(slot,cursor_);}
bool Gameplay::menu_slot_actionable(size_t slot)const{
    if(mount_container())return container_known_&&!server_directed_pending_&&!book_edit_pending_&&slot<slot_count_&&(slot>=2||mount_gear_actionable(slot));
    if(recipe_place_pending_||server_directed_pending_||book_edit_pending_)return false;
    if(container_known_&&container_id_==0&&slot<46&&slot_count_==46){
        if(!slot)return can_take_crafting_result();
        if(slot>=5&&slot<=8)return equipment_click_allowed(slot,cursor_);
        return true;
    }
    return container_known_&&slot<slot_count_&&((ordinary_container()&&(!shulker_container()||slot>=generic_chest_slots_||storage_fit(cursor_)))||(enchanting_container()&&(slot>=2||(!cursor_.count&&slots_[slot].count&&slots_[slot].hashable())||enchant_eligible(slot,cursor_)))||(merchant_container()&&(slot>=3||(slot==2&&can_take_trade_result())||(slot<2&&(!cursor_.count||merchant_input_eligible(slot,cursor_)))))||(anvil_container()&&(slot>=3||slot==0||(slot==1&&(!cursor_.count||anvil_repair_eligible(cursor_)))||(slot==2&&can_take_anvil_result())))||(grindstone_container()&&(slot>=3||(slot==2&&can_take_grindstone_result())||(slot<2&&(!cursor_.count||grindstone_eligible(cursor_)))))||(loom_container()&&(slot>=4||(slot==3&&can_take_loom_result())||(slot<3&&(!cursor_.count||loom_eligible(slot,cursor_)))))||(beacon_container()&&(slot>=1||(!beacon_pending_&&(!cursor_.count||beacon_eligible(cursor_)))))||(cartography_container()&&(slot>=3||(slot==2&&can_take_cartography_result())||(slot<2&&(!cursor_.count||cartography_eligible(slot,cursor_)))))||(smithing_container()&&(slot>=4||(slot==3&&can_take_smithing_result())||(slot<3&&(!cursor_.count||smith_eligible(slot,cursor_)))))||(brewing_container()&&(slot>=5||(!cursor_.count&&slots_[slot].count&&slots_[slot].hashable())||brew_eligible(slot,cursor_)))||(stonecutter_container()&&(slot>=2||(slot==0&&(!cursor_.count||std::any_of(stonecut_recipes_.begin(),stonecut_recipes_.end(),[&](const StonecutRecipe&r){return cursor_.complete&&stonecut_matches(r,cursor_.item)>0;})) )||(slot==1&&stonecut_result_known_&&selected_stonecut_>=0&&slots_[0].count>0&&!cursor_.count)))||(table_container()&&(slot>0||can_take_crafting_result()))||(furnace_container()&&(slot>=3||(!cursor_.count&&slots_[slot].count&&slots_[slot].hashable())||
        (slot<2&&furnace_eligible(slot,cursor_)))));
}
bool Gameplay::container_property(int32_t id,int32_t key,int32_t value){
    if(id!=container_id_||id<=0||key<0||size_t(key)>=menu_properties_.size()||value<INT16_MIN||value>INT16_MAX)return false;
    menu_properties_[size_t(key)]=value;menu_property_known_[size_t(key)]=true;if(lectern_container()&&key==0)lectern_page_pending_=false;return true;
}
bool Gameplay::menu_property(size_t key,int32_t& value)const{
    if(key>=menu_properties_.size()||!menu_property_known_[key])return false;
    value=menu_properties_[key];return true;
}
bool Gameplay::open_container(int32_t id,int32_t state,size_t n,size_t chest_slots,uint32_t type){
    if(id<0||!valid_menu_state(state)||n==0||n>max_slots||(chest_slots&&(id==0||!ordinary_storage_size(chest_slots)||n!=chest_slots+36)))return false;
    clear_mount_menu();mount_inventory_pending_=false;clear_drag();clear_server_directed();generic_chest_slots_=chest_slots;active_menu_type_=type;enchant_menu_=id>0&&!chest_slots&&n==38&&type==14;enchant_pending_=false;if(type!=20||n!=39||id!=merchant_offer_window_)clear_merchant();merchant_menu_=id>0&&!chest_slots&&n==39&&type==20;merchant_result_known_=false;merchant_selected_=-1;anvil_menu_=id>0&&!chest_slots&&n==39&&type==9;anvil_result_known_=false;anvil_rename_pending_=false;anvil_requested_name_.clear();smith_menu_=id>0&&!chest_slots&&n==40&&type==22;smith_result_known_=false;grindstone_menu_=id>0&&!chest_slots&&n==39&&type==16;grindstone_result_known_=false;cartography_menu_=id>0&&!chest_slots&&n==39&&type==24;cartography_result_known_=false;beacon_menu_=id>0&&!chest_slots&&n==37&&type==10;beacon_pending_=false;loom_menu_=id>0&&!chest_slots&&n==40&&type==19;loom_result_known_=false;brewing_menu_=id>0&&!chest_slots&&n==41&&type==12;stonecut_menu_=id>0&&!chest_slots&&n==38&&type==25;stonecut_result_known_=false;selected_stonecut_=-1;craft_table_menu_=id>0&&!chest_slots&&n==46&&type==13;furnace_menu_=id>0&&!chest_slots&&n==39&&(type==11||type==15||type==23);menu_property_known_.fill(false);
    container_id_=id;container_state_=state;slot_count_=n;container_known_=false;clear_predictions();lectern_take_pending_=lectern_page_pending_=false;++lectern_book_revision_;recipe_place_pending_=false;recipe_place_timed_out_=false;recipe_pending_id_=UINT32_MAX;ghost_recipe_known_=false;
    slots_.fill(ItemStack{});cursor_={};return true;
}
bool Gameplay::container_snapshot(int32_t id,int32_t state,const ItemStack* values,size_t n,ItemStack cursor){
    if(id!=container_id_||id<0||!menu_state_not_older(state,container_state_)||n!=slot_count_||!values||!valid_stack(cursor))return false;
    const bool interrupted_drag=drag_active_;clear_drag();
    for(size_t i=0;i<n;++i)if(!valid_stack(values[i]))return false;
    if(enchanting_container()&&!same_stack(slots_[0],values[0]))enchant_pending_=false;
    if(merchant_container())merchant_result_known_=merchant_selected_>=0;
    if(anvil_container()){if(!same_stack(slots_[0],values[0])||!same_stack(slots_[1],values[1]))anvil_rename_pending_=false;anvil_result_known_=anvil_rename_pending_||values[1].count>0;}
    if(smithing_container())smith_result_known_=true;
    if(grindstone_container())grindstone_result_known_=true;
    if(cartography_container())cartography_result_known_=true;
    if(beacon_container())beacon_pending_=false;
    if(loom_container())loom_result_known_=true;
    if(stonecutter_container()){if(!values[0].count||!same_components(slots_[0],values[0]))selected_stonecut_=-1;stonecut_result_known_=selected_stonecut_>=0;}
    std::copy(values,values+n,slots_.begin());for(size_t i=0;i<n;++i)resolve_potion_hash(slots_[i]);resolve_potion_hash(cursor);cursor_=cursor;container_state_=state;container_known_=!interrupted_drag;clear_predictions();craft_result_known_=(id==0||table_container())&&n==46;
    if(recipe_place_pending_){recipe_place_pending_=false;recipe_place_timed_out_=false;recipe_pending_id_=UINT32_MAX;ghost_recipe_known_=false;}
    server_directed_observed(-1,true);server_directed_timed_out_=false;
    if(lectern_container()){lectern_take_pending_=lectern_page_pending_=false;++lectern_book_revision_;}
    if(id==0){book_edit_observed(SIZE_MAX);player_inventory_snapshot(state,values,n);}
    else if(mapped_menu())for(size_t i=menu_player_base();i<n;++i)update_chest_player_slot(i,slots_[i],false);
    return true;
}
bool Gameplay::container_slot(int32_t id,int32_t state,size_t slot,ItemStack item){
    if(id!=container_id_||id<0||!menu_state_not_older(state,container_state_)||slot>=slot_count_||!valid_stack(item))return false;
    // A server correction is authoritative. If it disagrees with a projected
    // slot, the remaining speculative state cannot safely authorize more clicks.
    resolve_potion_hash(item);
    if(recipe_place_pending_&&(((id==0||table_container())&&slot==0)||(furnace_container()&&slot==2))){recipe_place_pending_=false;recipe_place_timed_out_=false;recipe_pending_id_=UINT32_MAX;ghost_recipe_known_=false;}
    if(drag_active_){clear_drag();container_known_=false;}
    const bool isolated_drop=id==0&&slot>=36&&slot<=44&&hotbar_drop_predictions_[slot-36];
    // A craft output is a derived, independently server-computed slot. During
    // a multi-ingredient take the server may recompute it after each removal
    // (e.g. sticks -> a single-plank recipe -> empty). Such intermediate
    // result updates do not contradict the projected ingredient/cursor state.
    // Taking any subsequent result still requires an exact matching grid.
    const bool derived_craft_output=(slot==0&&(id==0||table_container()))||(slot==2&&(grindstone_container()||cartography_container()||anvil_container()||merchant_container()))||(slot==3&&(loom_container()||smithing_container()))||(slot==1&&stonecutter_container());
    if(slot_predictions_[slot]&&!server_directed_pending_&&!isolated_drop&&!derived_craft_output&&!same_stack(slots_[slot],item)){container_known_=false;player_inventory_projected_.fill(false);}
    if(enchanting_container()&&slot==0&&!same_stack(slots_[slot],item))enchant_pending_=false;
    if(merchant_container()&&slot<2&&!same_stack(slots_[slot],item))merchant_result_known_=false;
    if(anvil_container()&&slot<2&&!same_stack(slots_[slot],item)){anvil_rename_pending_=false;anvil_result_known_=false;}
    if(smithing_container()&&slot<3&&!same_stack(slots_[slot],item))smith_result_known_=false;
    if(beacon_container()&&slot==0)beacon_pending_=false;
    if(loom_container()&&slot<3&&!same_stack(slots_[slot],item))loom_result_known_=false;
    if(loom_container()&&slot==3)loom_result_known_=true;
    if(grindstone_container()&&slot<2&&!same_stack(slots_[slot],item))grindstone_result_known_=false;
    if(cartography_container()&&slot<2&&!same_stack(slots_[slot],item))cartography_result_known_=false;
    if(stonecutter_container()&&slot==0&&(!item.count||!same_components(slots_[0],item))){selected_stonecut_=-1;stonecut_result_known_=false;}
    slot_predictions_[slot]=false;slots_[slot]=item;
    if(merchant_container()&&slot==2)merchant_result_known_=true;
    if(anvil_container()&&slot==2)anvil_result_known_=true;
    if(smithing_container()&&slot==3)smith_result_known_=true;
    if(grindstone_container()&&slot==2)grindstone_result_known_=true;
    if(cartography_container()&&slot==2)cartography_result_known_=true;

    if(stonecutter_container()&&slot==1)stonecut_result_known_=true;
    if((id==0||table_container())&&slot==0)craft_result_known_=true;
    server_directed_observed(int32_t(slot));
    if(lectern_container()&&slot==0){lectern_take_pending_=lectern_page_pending_=false;++lectern_book_revision_;}
    if(id==0){book_edit_observed(slot);player_inventory_slot(state,slot,item);}
    else update_chest_player_slot(slot,item,false);
    container_state_=state;
    return true;
}
namespace {
bool bounded_recipe_slot(const ServerRecipeSlot& s,size_t& memory){
    if(s.icon.item>INT32_MAX||s.icon.count<0||s.icon.count>65535||(s.icon.count==0)!=(s.icon.item==0)||s.alternatives.size()>64||s.tags.size()>8)return false;
    memory+=sizeof(ServerRecipeSlot)+s.alternatives.size()*sizeof(uint32_t);
    for(auto id:s.alternatives)if(!id||id>INT32_MAX)return false;
    for(const auto& tag:s.tags){if(tag.empty()||tag.size()>192||tag.find(':')==std::string::npos)return false;memory+=sizeof(std::string)+tag.size();}
    return memory<=4*1024*1024;
}
bool bounded_recipe(const ServerRecipeEntry& e,size_t& memory,bool ghost=false){
    if((ghost?e.id!=UINT32_MAX:e.id>INT32_MAX)||e.type>4||!e.width||!e.height||e.width>3||e.height>3||e.category>12||(e.flags&~3u)||e.ingredients.empty()||e.ingredients.size()>9||e.station>INT32_MAX)return false;
    if(e.type==1&&e.ingredients.size()!=size_t(e.width)*e.height)return false;
    memory+=sizeof(ServerRecipeEntry);if(!bounded_recipe_slot(e.result,memory))return false;
    for(const auto& s:e.ingredients)if(!bounded_recipe_slot(s,memory))return false;
    return memory<=4*1024*1024;
}
}
bool Gameplay::update_server_recipes(std::vector<ServerRecipeEntry> incoming,bool replace){
    if(incoming.size()>4096)return false;
    std::sort(incoming.begin(),incoming.end(),[](const auto&a,const auto&b){return a.id<b.id;});
    if(std::adjacent_find(incoming.begin(),incoming.end(),[](const auto&a,const auto&b){return a.id==b.id;})!=incoming.end())return false;
    size_t memory=0;for(auto& e:incoming)if(!bounded_recipe(e,memory))return false;
    if(replace)server_recipes_.swap(incoming);
    else{
        auto next=server_recipes_;
        for(auto& row:incoming){auto i=std::lower_bound(next.begin(),next.end(),row.id,[](const auto&a,uint32_t id){return a.id<id;});
            if(i!=next.end()&&i->id==row.id)*i=std::move(row);else{if(next.size()>=4096)return false;next.insert(i,std::move(row));}}
        memory=0;for(const auto& e:next)if(!bounded_recipe(e,memory))return false;
        server_recipes_.swap(next);
    }
    ++server_recipe_revision_;
    if(recipe_place_pending_&&std::none_of(server_recipes_.begin(),server_recipes_.end(),[&](const auto&e){return e.id==recipe_pending_id_;})){recipe_place_pending_=false;recipe_pending_id_=UINT32_MAX;}
    return true;
}
bool Gameplay::remove_server_recipes(const std::vector<uint32_t>& ids){
    if(ids.size()>4096)return false;
    for(auto id:ids)if(id>INT32_MAX)return false;
    for(auto id:ids){auto i=std::lower_bound(server_recipes_.begin(),server_recipes_.end(),id,[](const auto&a,uint32_t v){return a.id<v;});if(i!=server_recipes_.end()&&i->id==id)server_recipes_.erase(i);if(recipe_place_pending_&&recipe_pending_id_==id){recipe_place_pending_=false;recipe_pending_id_=UINT32_MAX;}}
    ++server_recipe_revision_;return true;
}
bool Gameplay::recipe_matches_menu(const ServerRecipeEntry& e)const{
    if(e.type==0||e.type==1){if(table_container())return true;return container_id_==0&&slot_count_==46&&(e.type==1?e.width<=2&&e.height<=2:e.ingredients.size()<=4);}
    if(e.type!=2||!furnace_container())return false;
    if(active_menu_type_==11)return e.category==7||e.category==8;
    if(active_menu_type_==23)return e.category==9;
    return e.category>=4&&e.category<=6;
}
std::vector<uint32_t> Gameplay::server_recipe_ids()const{std::vector<uint32_t> ids;ids.reserve(server_recipes_.size());for(const auto&e:server_recipes_)if(recipe_matches_menu(e))ids.push_back(e.id);return ids;}
const ServerRecipeEntry* Gameplay::server_recipe_by_id(uint32_t id)const{auto i=std::lower_bound(server_recipes_.begin(),server_recipes_.end(),id,[](const auto&a,uint32_t v){return a.id<v;});return i!=server_recipes_.end()&&i->id==id&&recipe_matches_menu(*i)?&*i:nullptr;}
size_t Gameplay::server_recipe_count()const{return std::count_if(server_recipes_.begin(),server_recipes_.end(),[&](const auto&e){return recipe_matches_menu(e);});}
const ServerRecipeEntry* Gameplay::server_recipe(size_t index)const{for(const auto& e:server_recipes_)if(recipe_matches_menu(e)){if(!index)return &e;--index;}return nullptr;}
bool Gameplay::request_place_recipe(uint32_t id,bool maximum){
    if(!ready_||confirm_pending_||!container_known_||cursor_.count||drag_active_||recipe_place_pending_||server_directed_pending_||book_edit_pending_)return false;
    auto i=std::lower_bound(server_recipes_.begin(),server_recipes_.end(),id,[](const auto&a,uint32_t v){return a.id<v;});
    if(i==server_recipes_.end()||i->id!=id||!recipe_matches_menu(*i))return false;
    GameplayEvent e{};e.kind=EventKind::place_recipe;e.container=container_id_;e.value=int32_t(id);e.mode=maximum?1:0;
    if(!send(e))return false;
    // Genuine server placement. Do not synthesize ingredients, cursor,
    // result slot, unlocks or success. Await actual snapshot/result/ghost.
    recipe_place_pending_=true;recipe_place_timed_out_=false;recipe_pending_ticks_=0;recipe_pending_id_=id;ghost_recipe_known_=false;return true;
}
bool Gameplay::server_ghost_recipe(int32_t container,ServerRecipeEntry display){
    size_t memory=0;if(container!=container_id_||!(display.type==2?furnace_container():recipe_matches_menu(display))||!bounded_recipe(display,memory,true))return false;
    ghost_recipe_=std::move(display);ghost_recipe_known_=true;recipe_place_timed_out_=false;recipe_place_pending_=false;recipe_pending_id_=UINT32_MAX;return true;
}
bool Gameplay::prepare_craft_take(GameplayEvent&e)const{
    if(table_container()){
        if(!ready_||confirm_pending_||!crafting_result_known()||(!craft_table_query_&&!craft_table_remainder_query_)||!slots_[0].complete||!slots_[0].count||!cursor_.complete)return false;
        e={};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=0;e.crafting_table_menu=true;e.slot_item=slots_[0];e.carried=cursor_;
        e.craft_table.resize(1);if(cursor_.count&&stack_limit_query_)e.stack_limit=stack_limit_query_(stack_limit_context_,e.slot_item.item);
        for(size_t i=0;i<9;++i){auto item=slots_[i+1];if(!item.complete||!valid_stack(item))return false;e.craft_table[0].grid[i]=item;if(item.count)e.craft_table_mask|=uint16_t(1u<<i);}
        e.craft_rule_verified=craft_table_remainder_query_?craft_table_remainder_query_(craft_table_remainder_context_,e.craft_table[0].grid,e.slot_item,e.craft_table[0].remainders):craft_table_query_(craft_table_context_,e.craft_table[0].grid,e.slot_item);
        ItemStack result{};return predict_table_take(e,result);
    }
    if(!ready_||confirm_pending_||!crafting_result_known()||slot_count_!=46||
       (!craft_rule_query_&&!craft_grid_query_&&!craft_grid_remainder_query_)||!slots_[0].complete||slots_[0].count<=0||!cursor_.complete)return false;
    std::array<ItemStack,4> grid{};uint8_t mask=0;int32_t single=-1;unsigned occupied=0;
    for(size_t i=0;i<4;++i){
        grid[i]=slots_[i+1];
        if(!grid[i].complete||!valid_stack(grid[i]))return false;
        if(grid[i].count){single=int32_t(i+1);++occupied;mask|=uint8_t(1u<<i);}
    }
    if(!occupied)return false;
    std::array<ItemStack,4> remaining{};
    bool grid_ok=craft_grid_remainder_query_?craft_grid_remainder_query_(craft_grid_remainder_context_,grid,slots_[0],remaining):
        craft_grid_query_&&craft_grid_query_(craft_grid_context_,grid,slots_[0]);
    bool single_ok=!craft_grid_remainder_query_&&occupied==1&&craft_rule_query_&&craft_rule_query_(craft_rule_context_,slots_[single].item,slots_[0].item,slots_[0].count);
    if(!grid_ok&&!single_ok)return false;
    e={};e.kind=EventKind::click_slot;e.container=0;e.state=container_state_;e.slot=0;
    e.slot_item=slots_[0];e.carried=cursor_;e.craft_rule_verified=true;
    if(cursor_.count&&stack_limit_query_)e.stack_limit=stack_limit_query_(stack_limit_context_,e.slot_item.item);
    if(grid_ok){e.craft_input_mask=mask;e.craft_grid=grid;e.craft_grid_remainders=remaining;}
    else {e.craft_input_slot=single;e.craft_input=slots_[single];}
    ItemStack result{};return predict_craft_take(e,result);
}
bool Gameplay::can_take_crafting_result()const{GameplayEvent e{};return prepare_craft_take(e);}
void Gameplay::fill_drag_layout(GameplayEvent&e)const{
    e.container=container_id_;e.generic_chest_slots=uint16_t(generic_chest_slots_);
    e.mount_menu=mount_container();e.mount_columns=mount_columns();e.mount_kind=mount_kind();e.mount_entity=mount_entity();
    e.shulker_menu=shulker_container();e.storage_insert_verified=!e.shulker_menu||storage_fit(cursor_);
    e.crafting_table_menu=table_container();e.furnace_menu=furnace_container();e.stonecut_menu=stonecutter_container();
    e.brewing_menu=brewing_container();e.enchant_menu=enchanting_container();e.merchant_menu=merchant_container();
    e.anvil_menu=anvil_container();e.smith_menu=smithing_container();e.grindstone_menu=grindstone_container();e.cartography_menu=cartography_container();e.beacon_menu=beacon_container();e.loom_menu=loom_container();
}
bool Gameplay::drag_slot_allowed(size_t slot)const{
    GameplayEvent e{};fill_drag_layout(e);return slot<slot_count_&&drag_target_slot_allowed(e,slot);
}
uint32_t Gameplay::drag_stack_limit()const{
    if(cursor_.removed_flags&1)return 0;
    if(cursor_.component_flags&1)return cursor_.max_stack_size;
    return stack_limit_query_?stack_limit_query_(stack_limit_context_,cursor_.item):0;
}
bool Gameplay::begin_drag(bool one){
    if(!ready_||confirm_pending_||drag_active_||recipe_place_pending_||server_directed_pending_||book_edit_pending_||!container_known_||(!mapped_menu()&&(container_id_!=0||slot_count_!=46))||!cursor_.hashable()||!cursor_.count)return false;
    uint32_t limit=drag_stack_limit();if(!limit||limit>65535||uint32_t(cursor_.count)>limit)return false;
    GameplayEvent e{};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=-999;e.button=one?4:0;e.mode=5;e.carried=cursor_;fill_drag_layout(e);
    if(!send(e))return false;
    drag_active_=true;drag_one_=one;drag_slots_.clear();return true;
}
bool Gameplay::add_drag_slot(size_t slot){
    if(!drag_active_||!container_known_||!drag_slot_allowed(slot)||(shulker_container()&&slot<generic_chest_slots_&&!storage_fit(cursor_)))return false;
    if(std::find(drag_slots_.begin(),drag_slots_.end(),slot)!=drag_slots_.end())return true;
    uint32_t limit=drag_stack_limit();auto& current=slots_[slot];
    if(!limit||drag_slots_.size()>=size_t(cursor_.count)||!current.hashable()||(current.count&&!same_components(current,cursor_))||uint32_t(current.count)>=limit)return false;
    GameplayEvent e{};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=int32_t(slot);e.button=drag_one_?5:1;e.mode=5;e.carried=cursor_;fill_drag_layout(e);
    if(!send(e)){clear_drag();container_known_=false;return false;}drag_slots_.push_back(uint16_t(slot));return true;
}
bool Gameplay::end_drag(){
    if(!drag_active_||!container_known_)return false;
    GameplayEvent e{};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=-999;e.button=drag_one_?6:2;e.mode=5;e.carried=cursor_;fill_drag_layout(e);
    e.stack_limit=drag_stack_limit();e.drag_slots=drag_slots_;e.transfer_before.assign(slots_.begin(),slots_.begin()+slot_count_);
    std::vector<SlotChange> changed;ItemStack remaining{};
    if(!predict_drag_end(e,changed,remaining)||!send(e)){clear_drag();container_known_=false;return false;}
    for(auto& c:changed){slots_[c.slot]=c.after;slot_predictions_[c.slot]=true;if(container_id_==0){player_inventory_seen_[c.slot]=false;player_inventory_known_=false;if(c.slot>=36&&c.slot<=44)hotbar_drop_predictions_[c.slot-36]=false;}else update_chest_player_slot(c.slot,c.after,true);}
    for(const auto& c:changed)if((container_id_==0&&c.slot>=1&&c.slot<=4)||(table_container()&&c.slot>=1&&c.slot<=9))craft_result_known_=false;
    cursor_=remaining;if(!changed.empty())cursor_prediction_=true;clear_drag();return true;
}
bool Gameplay::can_start_glide()const{
    // Exact 779 Elytra registry + reviewed chest-slot and durability mapping.
    if(!ready_||confirm_pending_||dead()||vehicle_id_>=0||container_id_>0||glide_requested_||player_.gliding||(movement_tuning_.gliding_known&&movement_tuning_.gliding)||player_.on_ground||player_.velocity.y>eps||!player_.fluid_contact_known||player_.in_water||player_.in_lava||movement_tuning_.flying||movement_tuning_.levitation_level||!equipment_slot_query_||equipment_slot_query_(equipment_slot_context_,997)!=6)return false;
    ItemStack item{};
    if(container_id_==0&&container_known_&&slot_count_==46)item=slots_[6];
    else if(player_inventory_slot_known(6)||player_inventory_projected_[6])item=player_inventory_[6];else return false;
    if(item.item!=997||item.count!=1||!item.hashable())return false;
    const uint32_t maximum=item_max_damage(item),damage=(item.component_flags&4)?item.damage:0;
    return maximum>1&&damage<maximum-1;
}
bool Gameplay::request_glide(){
    if(!can_start_glide())return false;
    GameplayEvent e{};e.kind=EventKind::glide_start;e.player=player_;if(!send(e))return false;
    // Server validates the explicit intent; only real local entity metadata
    // changes movement posture. No gravity/flight change is projected here.
    glide_requested_=true;glide_request_ticks_=0;return true;
}
bool Gameplay::request_flight(bool enable){
    if(!ready_||confirm_pending_||dead()||vehicle_id_>=0||!can_toggle_flight()||container_id_>0)return false;
    if(enable==movement_tuning_.flying)return true;
    GameplayEvent e{};e.kind=EventKind::flight_mode;e.value=enable?1:0;
    if(!send(e))return false;
    // Provisional client flight state, only with actual server permission.
    // Subsequent authoritative abilities override through set_movement_tuning.
    movement_tuning_.flying=enable;player_.velocity.y=0;return true;
}
uint32_t Gameplay::creative_item_limit(uint32_t item)const{
    if(!creative_mode()||!item||item>INT32_MAX||!stack_limit_query_)return 0;
    auto n=stack_limit_query_(stack_limit_context_,item);return n<=65535?n:0;
}
bool Gameplay::creative_set_slot(int32_t slot,ItemStack item){
    if(server_directed_pending_)return false;
    if(!creative_mode()||!ready_||confirm_pending_||dead()||drag_active_||!valid_stack(item)||
       !item.complete||!item.hashable()||slot<5||slot>45||container_id_>0)return false;
    if(item.count){
        uint32_t limit=creative_item_limit(item.item);if(!limit||uint32_t(item.count)>limit)return false;
        if(slot>=5&&slot<=8&&(!equipment_slot_query_||equipment_slot_query_(equipment_slot_context_,item.item)!=slot||item.count!=1))return false;
    }
    GameplayEvent e{};e.kind=EventKind::creative_set_slot;e.slot=slot;e.slot_item=item;e.player=player_;
    if(!send(e))return false;
    // Explicit creative placement is a local prediction only. The server
    // remains authoritative and corrections overwrite this provisional stack.
    const size_t i=size_t(slot);player_inventory_[i]=item;player_inventory_seen_[i]=false;player_inventory_projected_[i]=true;player_inventory_known_=false;
    if(container_id_==0&&container_known_&&i<slot_count_){slots_[i]=item;slot_predictions_[i]=true;}
    if(i>=36&&i<=44){hotbar_drop_predictions_[i-36]=false;if(i==36+size_t(selected_)){item_use_pending_=false;attack_age_ticks_=0;}}
    return true;
}
bool Gameplay::plan_workstation_quick(GameplayEvent&e)const{
    const auto layout=workstation_layout(e);if(!layout.n)return false;const size_t base=layout.n-36,source=size_t(e.slot);if(source<base)return (layout.inputs&(1u<<source))!=0;
    const auto& item=e.slot_item;if(!item.count||!item.hashable())return false;
    auto input=[&](uint16_t mask){e.workstation_route=1;e.workstation_input_mask=mask;return true;};
    auto opposite=[&](){e.workstation_route=2;return true;};
    if(table_container()){e.workstation_route=3;e.workstation_input_mask=layout.inputs;return true;}
    if(merchant_container())return opposite();
    if(anvil_container())return input(layout.inputs); // both actual input slot predicates accept any item
    if(smithing_container()){
        static constexpr const char* property[]={"minecraft:smithing_template","minecraft:smithing_base","minecraft:smithing_addition"};uint16_t mask=0;
        for(size_t i=0;i<3;++i){int known=recipe_property_contains(property[i],item.item);if(known<0)return false;if(known)mask|=uint16_t(1u<<i);}
        return mask?input(mask):opposite();
    }
    if(cartography_container()){
        if(cartography_eligible(0,item))return input(1);
        if(cartography_eligible(1,item))return input(2);
        if(item.item==1262||item.item==1407||item.item==1169||item.item==498)return false;
        return opposite();
    }
    if(loom_container()){
        for(size_t i=0;i<3;++i)if(loom_eligible(i,item))return input(uint16_t(1u<<i));
        if(item.item>=1520&&item.item<=1529)return false;
        return opposite();
    }
    if(enchanting_container()){
        if(enchant_eligible(1,item))return input(2);
        if(!slots_[0].count&&enchant_eligible(0,item))return input(1);
        return false;
    }
    if(grindstone_container())return item.count==1&&grindstone_eligible(item)&&input(3);
    if(beacon_container()){
        if(beacon_pending_)return false;
        if(!slots_[0].count&&item.count==1&&beacon_eligible(item))return input(1);
        if(item.count==1&&!slots_[0].count&&(!recipe_tag_query_||recipe_tag_query_(recipe_tag_context_,"minecraft:beacon_payment_items",item.item)<0))return false;
        return opposite();
    }
    if(brewing_container()){
        const int fuel=item_fuel_query_?item_fuel_query_(item_fuel_context_,item.item,1):-1;
        if(fuel<0)return false;
        if(fuel==1){const auto& dest=slots_[4];const uint32_t limit=(item.component_flags&1)?item.max_stack_size:(stack_limit_query_?stack_limit_query_(stack_limit_context_,item.item):0);
            if(dest.count&&dest.item==item.item&&!dest.hashable())return false;
            if(!dest.count||(dest.hashable()&&same_components(item,dest)&&limit&&uint32_t(dest.count)<limit))return input(1u<<4);
            return brew_eligible(3,item)&&input(1u<<3);}
        int reagent=recipe_property_contains("minecraft:brewing_reagent",item.item);if(reagent<0)reagent=recipe_property_contains("minecraft:brewing_reagents",item.item);if(reagent<0)return false;if(reagent)return input(1u<<3);
        int potion=recipe_property_contains("minecraft:brewing_input",item.item);if(potion<0)potion=recipe_property_contains("minecraft:brewing_inputs",item.item);
        const int potion_tag=recipe_tag_query_?recipe_tag_query_(recipe_tag_context_,"minecraft:brewing_potion_inputs",item.item):-1;
        if(potion==1||potion_tag==1)return input(7);
        if(potion<0||potion_tag<0)return false;
        return opposite();
    }
    return false;
}
void Gameplay::invalidate_workstation_inputs(){
    if(table_container())craft_result_known_=false;
    if(enchanting_container()){enchant_pending_=false;menu_property_known_.fill(false);}
    if(merchant_container())merchant_result_known_=false;
    if(anvil_container()){anvil_result_known_=false;anvil_rename_pending_=false;menu_property_known_[0]=false;}
    if(smithing_container())smith_result_known_=false;
    if(grindstone_container())grindstone_result_known_=false;
    if(cartography_container())cartography_result_known_=false;
    if(loom_container())loom_result_known_=false;
    if(stonecutter_container()){selected_stonecut_=-1;stonecut_result_known_=false;}
}
bool Gameplay::request_click(int32_t slot,int32_t button,int32_t mode,bool allow_server_directed){
    if(drag_active_||recipe_place_pending_||server_directed_pending_||book_edit_pending_)return false;
    if(mount_container()&&slot>=0&&slot<2&&mode!=0)return false;
    auto fallback=[&](){return allow_server_directed&&request_server_directed_click(slot,button,mode);};
    ghost_recipe_known_=false;
    if(slot==-999){
        if(!ready_||confirm_pending_||!container_known_||mode!=0||!cursor_.count)return false;
        GameplayEvent e{};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=slot;e.button=button;e.mode=mode;e.carried=cursor_;
        ItemStack ignored{},remaining{};if(!predict_player_click(e,ignored,remaining)||!send(e))return false;
        cursor_=remaining;cursor_prediction_=true;return true;
    }
    if(slot==2&&merchant_container()){
        GameplayEvent e{};ItemStack result{};if(button||mode||!prepare_merchant_take(e)||!predict_merchant_take(e,result))return fallback();
        if(!send(e))return false;
        slots_[0]={};slots_[1]={};slots_[2]={};slot_predictions_[0]=slot_predictions_[1]=slot_predictions_[2]=true;cursor_=result;cursor_prediction_=true;
        merchant_result_known_=false;merchant_selected_=-1;return true;
    }
    if(slot==2&&anvil_container()){
        GameplayEvent e{};ItemStack result{};if(button||mode||!prepare_anvil_take(e)||!predict_anvil_take(e,result))return fallback();
        if(!send(e))return false;
        slots_[0]={};slots_[2]={};slot_predictions_[0]=slot_predictions_[2]=true;if(e.anvil_repair){slots_[1]=anvil_second_after(e);slot_predictions_[1]=true;}cursor_=result;cursor_prediction_=true;
        anvil_rename_pending_=false;anvil_result_known_=false;experience_known_=false;return true;
    }
    if(slot==3&&loom_container()){
        GameplayEvent e{};ItemStack result{};if(button||mode||!prepare_loom_take(e)||!predict_loom_take(e,result))return fallback();
        if(!send(e))return false;
        slots_[0]=craft_input_after(e.craft_grid[0]);slots_[1]=craft_input_after(e.craft_grid[1]);slot_predictions_[0]=slot_predictions_[1]=true;
        const bool stays=loom_result_stays(e);if(!stays)slots_[3]={};slot_predictions_[3]=true;
        cursor_=result;cursor_prediction_=true;loom_result_known_=stays;return true;
    }
    if(slot==2&&cartography_container()){
        GameplayEvent e{};ItemStack result{};if(button||mode||!prepare_cartography_take(e)||!predict_cartography_take(e,result))return fallback();
        if(!send(e))return false;
        slots_[0]={};slots_[1]=craft_input_after(e.craft_grid[1]);slots_[2]={};slot_predictions_[0]=slot_predictions_[1]=slot_predictions_[2]=true;
        cursor_=result;cursor_prediction_=true;cartography_result_known_=false;return true;
    }
    if(slot==2&&grindstone_container()){
        GameplayEvent e{};ItemStack result{};if(button||mode||!prepare_grindstone_take(e)||!predict_grindstone_take(e,result))return fallback();
        if(!send(e))return false;
        for(size_t i=0;i<3;++i)if(slots_[i].count){slots_[i]={};slot_predictions_[i]=true;}
        cursor_=result;cursor_prediction_=true;grindstone_result_known_=false;experience_known_=false;return true;
    }
    if(slot==3&&smithing_container()){
        GameplayEvent e{};ItemStack result{};if(button||mode||!prepare_smith_take(e)||!predict_smith_take(e,result))return fallback();
        if(!send(e))return false;
        for(size_t i=0;i<3;++i){slots_[i]=craft_input_after(e.craft_table[0].grid[i]);slot_predictions_[i]=true;}slots_[3]={};slot_predictions_[3]=true;cursor_=result;cursor_prediction_=true;smith_result_known_=false;return true;
    }
    if(slot==1&&stonecutter_container()){
        ItemStack expected{},result{};if(button||(mode!=0&&mode!=1)||!menu_slot_actionable(1)||!stonecut_option(size_t(selected_stonecut_),expected)||!same_stack(expected,slots_[1]))return fallback();
        GameplayEvent e{};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=1;e.stonecut_menu=true;e.stonecut_result_verified=true;e.slot_item=slots_[1];e.craft_input=slots_[0];e.carried=cursor_;
        if(mode==1){e.mode=1;e.stack_limit=stack_limit_query_?stack_limit_query_(stack_limit_context_,e.slot_item.item):0;e.transfer_before.assign(slots_.begin(),slots_.begin()+slot_count_);std::vector<SlotChange> changes;
            if(!predict_stonecut_quick_take(e,changes))return fallback();
        if(!send(e))return false;
            for(const auto& c:changes){slots_[c.slot]=c.after;slot_predictions_[c.slot]=true;update_chest_player_slot(c.slot,c.after,true);}selected_stonecut_=-1;stonecut_result_known_=false;return true;}
        if(!predict_stonecut_take(e,result))return fallback();
        if(!send(e))return false;
        const bool stays=stonecut_result_stays(e);slots_[0]=craft_input_after(e.craft_input);slot_predictions_[0]=true;if(!stays){slots_[1]={};slot_predictions_[1]=true;selected_stonecut_=-1;}cursor_=result;cursor_prediction_=true;stonecut_result_known_=stays;return true;
    }
    if(slot==0&&mode==1&&(table_container()||container_id_==0)){
        GameplayEvent e{};if(button||cursor_.count||!prepare_craft_take(e)||!stack_limit_query_)return fallback();
        e.mode=1;e.stack_limit=stack_limit_query_(stack_limit_context_,e.slot_item.item);
        e.transfer_before.assign(slots_.begin(),slots_.begin()+slot_count_);
        std::vector<SlotChange> changed;
        if(!predict_craft_quick_take(e,changed))return fallback();
        if(!send(e))return false;
        for(auto& c:changed){slots_[c.slot]=c.after;slot_predictions_[c.slot]=true;
            if(container_id_==0){player_inventory_seen_[c.slot]=false;player_inventory_known_=false;if(c.slot>=36&&c.slot<=44)hotbar_drop_predictions_[c.slot-36]=false;}
            else update_chest_player_slot(c.slot,c.after,true);
        }
        craft_result_known_=false;return true;
    }
    if(slot==0&&table_container()){
        GameplayEvent e{};ItemStack result{};if(button||mode||!prepare_craft_take(e)||!predict_table_take(e,result))return fallback();
        if(!send(e))return false;
        bool stays=craft_result_stays(e);if(!stays)slots_[0]={};slot_predictions_[0]=true;cursor_=result;cursor_prediction_=true;
        for(size_t i=0;i<9;++i)if(e.craft_table_mask&(1u<<i)){slots_[i+1]=craft_input_after(e.craft_table[0].grid[i],e.craft_table[0].remainders[i]);slot_predictions_[i+1]=true;}
        craft_result_known_=stays;return true;
    }
    if(slot==0&&container_id_==0){
        GameplayEvent e{};ItemStack result{};
        if(button!=0||mode!=0||!prepare_craft_take(e)||!predict_craft_take(e,result))return fallback();
        if(!send(e))return false;
        uint8_t mask=e.craft_input_mask?e.craft_input_mask:uint8_t(1u<<(e.craft_input_slot-1));
        bool stays=craft_result_stays(e);if(!stays)slots_[0]={};cursor_=result;slot_predictions_[0]=true;cursor_prediction_=true;
        for(size_t i=0;i<4;++i)if(mask&(1u<<i)){auto input=e.craft_input_mask?e.craft_grid[i]:e.craft_input;slots_[i+1]=craft_input_after(input,e.craft_input_mask?e.craft_grid_remainders[i]:ItemStack{});slot_predictions_[i+1]=true;player_inventory_seen_[i+1]=false;}
        craft_result_known_=stays;player_inventory_seen_[0]=false;
        player_inventory_known_=false;return true;
    }
    if(!ready_||confirm_pending_||!container_known_||slot<0||size_t(slot)>=slot_count_||
       !menu_slot_actionable(size_t(slot)))return fallback();
    GameplayEvent e{};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;
    e.slot=slot;e.button=button;e.mode=mode;e.slot_item=slots_[slot];e.carried=cursor_;e.mount_menu=mount_container();e.mount_gear_verified=e.mount_menu&&slot>=0&&slot<2&&mount_gear_click_allowed(size_t(slot),cursor_);e.mount_columns=mount_columns();e.mount_kind=mount_kind();e.mount_entity=mount_entity();e.generic_chest_slots=uint16_t(generic_chest_slots_);e.furnace_menu=furnace_container();e.crafting_table_menu=table_container();e.stonecut_menu=stonecutter_container();e.brewing_menu=brewing_container();e.enchant_menu=enchanting_container();e.enchant_input_verified=e.enchant_menu&&slot<2&&enchant_eligible(size_t(slot),cursor_);e.merchant_menu=merchant_container();e.merchant_input_verified=e.merchant_menu&&slot<2&&merchant_input_eligible(size_t(slot),cursor_);e.anvil_menu=anvil_container();e.anvil_repair_input_verified=e.anvil_menu&&slot==1&&anvil_repair_eligible(cursor_);e.smith_menu=smithing_container();e.smith_input_verified=e.smith_menu&&slot<3&&smith_eligible(size_t(slot),cursor_);e.brew_input_verified=e.brewing_menu&&slot<5&&brew_eligible(size_t(slot),cursor_);
    e.shulker_menu=shulker_container();e.storage_insert_verified=!e.shulker_menu||storage_fit(cursor_);
    e.loom_menu=loom_container();e.loom_input_verified=e.loom_menu&&slot<3&&loom_eligible(size_t(slot),cursor_);
    e.beacon_menu=beacon_container();e.beacon_input_verified=e.beacon_menu&&slot==0&&beacon_eligible(cursor_);
    e.cartography_menu=cartography_container();e.cartography_input_verified=e.cartography_menu&&slot<2&&cartography_eligible(size_t(slot),cursor_);
    e.grindstone_menu=grindstone_container();e.grindstone_input_verified=e.grindstone_menu&&slot<2&&grindstone_eligible(cursor_);
    if(container_id_==0&&slot>=5&&slot<=8)e.equipment_slot_verified=equipment_click_allowed(size_t(slot),cursor_);
    e.stonecut_result_verified=e.stonecut_menu&&slot==0&&cursor_.count&&std::any_of(stonecut_recipes_.begin(),stonecut_recipes_.end(),[&](const StonecutRecipe&r){return cursor_.complete&&stonecut_matches(r,cursor_.item)>0;});
    e.furnace_input_verified=e.furnace_menu&&slot<2&&furnace_eligible(size_t(slot),cursor_);
    e.furnace_bucket=e.furnace_menu&&slot==1&&cursor_.item==1151;
    if(e.brewing_menu&&e.slot<3&&e.slot_item.count&&e.carried.count)return false;
    if(e.slot_item.count&&e.carried.count&&same_components(e.slot_item,e.carried)&&!(e.slot_item.removed_flags&1)){
        if(e.slot_item.component_flags&1)e.stack_limit=e.slot_item.max_stack_size;
        else if(stack_limit_query_)e.stack_limit=stack_limit_query_(stack_limit_context_,e.slot_item.item);
    }
    if(mode==6){
        if(!ordinary_container()&&!(mapped_menu()&&size_t(slot)>=menu_player_base())&&(container_id_!=0||slot_count_!=46||slot<9||slot>44))return false;
        e.transfer_before.assign(slots_.begin(),slots_.begin()+slot_count_);e.stack_limit=drag_stack_limit();
        std::vector<SlotChange> changed;ItemStack remaining{};
        if(!predict_pickup_all(e,changed,remaining)||!send(e))return false;
        for(auto& c:changed){slots_[c.slot]=c.after;slot_predictions_[c.slot]=true;
            if(container_id_==0){player_inventory_seen_[c.slot]=false;player_inventory_known_=false;if(c.slot>=36&&c.slot<=44)hotbar_drop_predictions_[c.slot-36]=false;}
            else update_chest_player_slot(c.slot,c.after,true);}
        cursor_=remaining;cursor_prediction_=true;return true;
    }
    if(mode==1||mode==2){
        if(!ordinary_container()&&!furnace_container()&&!(mode==1&&workstation_layout(e).n)&&!(mode==1&&stonecutter_container()&&slot!=1)&&!(mode==2&&mapped_menu()&&size_t(slot)>=menu_player_base())&&(container_id_!=0||slot_count_!=46||slot<5||slot>45))return fallback();
        if(mode==1&&workstation_layout(e).n&&!plan_workstation_quick(e))return fallback();
        if(stonecutter_container()&&mode==1&&slot>=2){if(!recipe_catalog_known_)return fallback();bool accepted=false;for(const auto& r:stonecut_recipes_){int m=stonecut_matches(r,e.slot_item.item);if(m<0)return fallback();if(m>0)accepted=true;}e.stonecut_transfer_route=accepted?0:1;}
        if(furnace_container()&&mode==1&&slot>=3){e.furnace_transfer_route=int8_t(furnace_route(e.slot_item));if(e.furnace_transfer_route<0)return fallback();}
        if(e.shulker_menu){
            if(mode==1)e.storage_insert_verified=storage_fit(e.slot_item);
            else if(button>=0&&button<=8)e.storage_insert_verified=storage_fit(slots_[generic_chest_slots_+27+size_t(button)]);
        }
        if(container_id_==0&&mode==2&&slot>=5&&slot<=8){
            if(button<0||(button>8&&button!=40))return false;
            e.equipment_slot_verified=equipment_click_allowed(size_t(slot),slots_[button==40?45:36+size_t(button)]);
        }
        if(container_id_==0&&mode==1){
            e.equipment_target=equipment_slot_query_?equipment_slot_query_(equipment_slot_context_,e.slot_item.item):-1;
            e.player_transfer_verified=(slot>=5&&slot<=8&&e.equipment_slot_verified)||slot==45||
                (player_transfer_query_&&player_transfer_query_(player_transfer_context_,e.slot_item.item))||
                (e.equipment_target>=5&&e.equipment_target<=8)||e.equipment_target==45;
            if(!e.player_transfer_verified)return fallback();
        }
        e.transfer_before.assign(slots_.begin(),slots_.begin()+slot_count_);
        if(mode==1&&e.slot_item.count&&!(e.slot_item.removed_flags&1)){
            if(e.slot_item.component_flags&1)e.stack_limit=e.slot_item.max_stack_size;
            else if(stack_limit_query_)e.stack_limit=stack_limit_query_(stack_limit_context_,e.slot_item.item);
        }
        std::vector<SlotChange> changed;
        if(!predict_generic_transfer(e,changed))return fallback();
        if(!send(e))return false;
        bool input_changed=false;for(auto c:changed){slots_[c.slot]=c.after;slot_predictions_[c.slot]=true;if(container_id_==0){player_inventory_seen_[c.slot]=false;player_inventory_known_=false;if(c.slot>=36&&c.slot<=44)hotbar_drop_predictions_[c.slot-36]=false;}else {if(mapped_menu()&&c.slot<menu_player_base())input_changed=true;update_chest_player_slot(c.slot,c.after,true);}}
        if(input_changed)invalidate_workstation_inputs();
        return true;
    }
    ItemStack slot_after{},cursor_after{};
    if(!predict_player_click(e,slot_after,cursor_after))return fallback();
        if(!send(e))return false;
    // 779 uses client prediction, not the pre-1.17 click ACK protocol.
    // Store only bounded projection, no receipt or state ID is fabricated.
    slots_[slot]=slot_after;cursor_=cursor_after;
    if(container_id_==0&&slot>=36&&slot<=44)hotbar_drop_predictions_[slot-36]=false;
    slot_predictions_[slot]=true;cursor_prediction_=true;
    if(container_id_==0){player_inventory_seen_[slot]=false;player_inventory_known_=false;}
    else update_chest_player_slot(size_t(slot),slot_after,true);
    // Crafting input changes may change slot0; server must provide result.
    // We never invent recipe output or infer it from input IDs alone.
    if(grindstone_container()&&slot<2)grindstone_result_known_=false;
    if(cartography_container()&&slot<2)cartography_result_known_=false;
    if(loom_container()&&slot<3)loom_result_known_=false;

    if(enchanting_container()&&slot<2){menu_property_known_.fill(false);enchant_pending_=false;}
    if(merchant_container()&&slot<2){merchant_result_known_=false;slot_predictions_[2]=false;}
    if(anvil_container()&&slot<2){anvil_rename_pending_=false;anvil_result_known_=false;slot_predictions_[2]=false;menu_property_known_[0]=false;}
    if(smithing_container()&&slot>=0&&slot<3){smith_result_known_=false;slot_predictions_[3]=false;}
    if(table_container()&&slot>=1&&slot<=9){craft_result_known_=false;slot_predictions_[0]=false;}
    if(container_id_==0&&slot>=1&&slot<=4){craft_result_known_=false;slot_predictions_[0]=false;player_inventory_seen_[0]=false;}
    return true;
}
bool Gameplay::server_cursor(ItemStack item){
    if(container_id_<0||!valid_stack(item))return false;
    resolve_potion_hash(item);
    if(drag_active_){clear_drag();container_known_=false;}
    if(cursor_prediction_&&!server_directed_pending_&&!same_stack(cursor_,item)){container_known_=false;player_inventory_projected_.fill(false);}
    cursor_=item;cursor_prediction_=false;server_directed_observed();return true;
}
bool Gameplay::invalidate_container(int32_t id){
    if(id==0)invalidate_player_inventory();
    player_inventory_projected_.fill(false);
    if(id!=container_id_||id<0)return false;
    container_known_=false;clear_server_directed();clear_drag();clear_predictions();return true;
}
bool Gameplay::player_inventory_snapshot(int32_t state,const ItemStack* items,size_t count){
    if(!valid_menu_state(state)||!items||count!=player_inventory_.size()||(player_inventory_state_known_&&!menu_state_not_older(state,player_inventory_state_)))return false;
    for(size_t i=0;i<count;++i)if(!valid_stack(items[i]))return false;
    if(drag_active_){clear_drag();container_known_=false;clear_predictions();}
    std::copy(items,items+count,player_inventory_.begin());for(auto& item:player_inventory_)resolve_potion_hash(item);
    book_edit_observed(SIZE_MAX);player_inventory_state_=state;player_inventory_state_known_=true;player_inventory_known_=true;player_inventory_seen_.fill(true);player_inventory_projected_.fill(false);hotbar_drop_predictions_.fill(false);
    if(mapped_menu())for(size_t i=9;i<=44;++i)reconcile_chest_player_slot(i,items[i]);
    return true;
}
bool Gameplay::player_inventory_slot(int32_t state,size_t slot,ItemStack item){
    if(!valid_menu_state(state)||(player_inventory_state_known_&&!menu_state_not_older(state,player_inventory_state_))||slot>=player_inventory_.size()||!valid_stack(item))return false;
    if(drag_active_){clear_drag();container_known_=false;clear_predictions();}
    resolve_potion_hash(item);book_edit_observed(slot);player_inventory_[slot]=item;player_inventory_seen_[slot]=true;player_inventory_projected_[slot]=false;player_inventory_state_=state;player_inventory_state_known_=true;
    reconcile_chest_player_slot(slot,item);
    if(slot>=36&&slot<=44)hotbar_drop_predictions_[slot-36]=false;
    player_inventory_known_=std::all_of(player_inventory_seen_.begin(),player_inventory_seen_.end(),[](bool v){return v;});return true;
}
bool Gameplay::server_player_inventory_slot(size_t slot,ItemStack item){
    if(slot>=player_inventory_.size()||!valid_stack(item))return false;
    if(drag_active_){clear_drag();container_known_=false;clear_predictions();}
    resolve_potion_hash(item);book_edit_observed(slot);player_inventory_[slot]=item;player_inventory_seen_[slot]=true;player_inventory_projected_[slot]=false;
    const bool isolated_drop=slot>=36&&slot<=44&&hotbar_drop_predictions_[slot-36];
    if(slot>=36&&slot<=44)hotbar_drop_predictions_[slot-36]=false;
    // SetPlayerInventory updates the backing inventory, not the menu state ID.
    // An independent slot change must not invalidate an otherwise known menu.
    // A conflicting click projection still requires authoritative resync.
    if(container_id_==0&&slot<slot_count_){
        if(slot_predictions_[slot]&&!server_directed_pending_&&!isolated_drop&&!same_stack(slots_[slot],item)){
            container_known_=false;clear_predictions();
        }
        slots_[slot]=item;slot_predictions_[slot]=false;server_directed_observed(int32_t(slot));
    }else reconcile_chest_player_slot(slot,item);
    player_inventory_known_=std::all_of(player_inventory_seen_.begin(),player_inventory_seen_.end(),[](bool v){return v;});
    return true;
}
void Gameplay::invalidate_player_inventory_slot(size_t slot){
    if(slot>=player_inventory_.size())return;
    player_inventory_seen_[slot]=false;player_inventory_projected_[slot]=false;player_inventory_known_=false;
    if(slot>=36&&slot<=44)hotbar_drop_predictions_[slot-36]=false;
    if(container_id_==0||(mapped_menu()&&slot>=9&&slot<=44)){container_known_=false;clear_predictions();}
}
bool Gameplay::request_close_container(){
    if(!ready_||confirm_pending_||container_id_<0||server_directed_pending_)return false;
    GameplayEvent e{};e.kind=EventKind::close_container;e.container=container_id_;
    if(!send(e))return false;
    return server_close_container(container_id_);
}
bool Gameplay::server_close_container(int32_t id){
    if(id!=container_id_||id<0)return false;
    const bool pending_direct=server_directed_pending_;clear_server_directed();if(pending_direct)invalidate_player_inventory();
    lectern_take_pending_=lectern_page_pending_=false;++lectern_book_revision_;recipe_place_pending_=false;recipe_place_timed_out_=false;recipe_pending_id_=UINT32_MAX;ghost_recipe_known_=false;
    // No-echo menu changes survive a clean close. Keep predicted values
    // separate from observed slots and discard them on uncertain closure.
    // The server may return a carried stack or crafting inputs to inventory.
    bool clean=container_known_&&!drag_active_&&!cursor_.count&&!pending_direct;
    if(table_container())for(size_t i=1;i<=9;++i)clean=clean&&!slots_[i].count;
    if(id==0)for(size_t i=1;i<=4;++i)clean=clean&&!slots_[i].count;
    if(clean&&(id==0||mapped_menu())){
        const size_t base=id==0?9:menu_player_base();
        for(size_t i=id==0?5:9;i<=(id==0?45:44);++i){
            const size_t active=id==0?i:base+i-9;
            if(active>=slot_count_||!slot_predictions_[active])continue;
            player_inventory_[i]=slots_[active];
            player_inventory_seen_[i]=false;
            player_inventory_projected_[i]=true;
        }
    }else player_inventory_projected_.fill(false);
    clear_mount_menu();clear_drag();container_id_=-1;container_state_=0;slot_count_=0;generic_chest_slots_=0;furnace_menu_=false;craft_table_menu_=false;enchant_menu_=false;enchant_pending_=false;clear_merchant();anvil_menu_=false;anvil_result_known_=false;anvil_rename_pending_=false;anvil_requested_name_.clear();smith_menu_=false;smith_result_known_=false;grindstone_menu_=false;grindstone_result_known_=false;cartography_menu_=false;cartography_result_known_=false;beacon_menu_=false;beacon_pending_=false;loom_menu_=false;loom_result_known_=false;brewing_menu_=false;stonecut_menu_=false;stonecut_result_known_=false;selected_stonecut_=-1;active_menu_type_=UINT32_MAX;menu_property_known_.fill(false);container_known_=false;clear_predictions();
    slots_.fill(ItemStack{});cursor_={};return true;
}
void Gameplay::advance_entities(double elapsed){
    for(auto& e:entities_){
        auto path=entity_paths_.find(e.id);
        const double before=e.visual_remaining;
        if(path!=entity_paths_.end()){
            auto& p=path->second;p.elapsed_ticks+=elapsed/tick_seconds;
            const double t=std::max(0.,p.elapsed_ticks-p.delay_ticks);
            Vec3 from=p.start;double start=0;bool finished=true;
            for(const auto& step:p.steps){
                const double end=step.tick_offset;
                if(t<end){
                    const double f=std::clamp((t-start)/(end-start),0.,1.);
                    e.visual_position={from.x+(step.position.x-from.x)*f,from.y+(step.position.y-from.y)*f,from.z+(step.position.z-from.z)*f};
                    finished=false;break;
                }
                from=step.position;start=end;
            }
            if(p.elapsed_ticks<p.delay_ticks){e.visual_position=p.start;finished=false;}
            if(finished){e.visual_position=e.position;e.visual_remaining=0;entity_paths_.erase(path);}
            else e.visual_remaining=std::max(0.,(p.steps.back().tick_offset+p.delay_ticks-p.elapsed_ticks)*tick_seconds);
        }else if(before>0){
            double fraction=std::min(1.0,elapsed/before);
            auto blend=[&](double a,double b){return a+(b-a)*fraction;};
            e.visual_position={blend(e.visual_position.x,e.position.x),blend(e.visual_position.y,e.position.y),blend(e.visual_position.z,e.position.z)};
            e.visual_remaining=std::max(0.,before-elapsed);
        }
        if(before>0){
            double fraction=std::min(1.0,elapsed/before);
            e.visual_yaw=normalize_yaw(e.visual_yaw+fraction*std::remainder(double(e.yaw)-e.visual_yaw,360.));
            e.visual_pitch=float(e.visual_pitch+(e.pitch-e.visual_pitch)*fraction);
        }
    }
}
bool Gameplay::upsert_entity(const EntityState& entity,bool snap){
    if(!valid_entity(entity))return false;
    auto it=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState&e){return e.id==entity.id;});
    EntityState next=entity;entity_paths_.erase(entity.id);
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
bool Gameplay::server_entity_path(const EntityState& entity,const std::vector<EntityPathStep>& steps,bool immediate){
    if(steps.empty()||steps.size()>64||!valid_entity(entity))return false;
    uint32_t previous=0;
    for(const auto& step:steps){if(!valid(step.position)||step.tick_offset<previous||step.tick_offset>1200)return false;previous=step.tick_offset;}
    if(distance_sq(steps.back().position,entity.position)!=0)return false;
    auto old=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState& e){return e.id==entity.id;});
    if(old==entities_.end()||old->type!=entity.type)return upsert_entity(entity,true);
    Vec3 start=old->visual_position;float yaw=old->visual_yaw,pitch=old->visual_pitch;
    if(!upsert_entity(entity))return false;
    auto& next=*std::find_if(entities_.begin(),entities_.end(),[&](const EntityState& e){return e.id==entity.id;});
    // Presentation only; retain server endpoints. The server tick offsets
    // are used rather than guessing velocities. Long paths are still bounded
    // by the received maximum 1200 ticks and replaced by newer movement.
    // False start uses a conservative one-tick visual delay, not claimed
    // to reproduce the official client interpolation queue exactly.
    double delay=immediate?0.:1.;
    if(immediate&&steps.front().tick_offset==0)start=steps.front().position;
    if(previous==0&&immediate){next.visual_position=entity.position;return true;}
    next.visual_position=start;next.visual_yaw=yaw;next.visual_pitch=pitch;
    next.visual_remaining=std::max(tick_seconds,(double(previous)+delay)*tick_seconds);
    entity_paths_[entity.id]={start,0,delay,steps};return true;
}
bool Gameplay::server_entity_rotation(int32_t id,float yaw,float pitch,bool ground){
    if(!valid_angles(yaw,pitch))return false;
    auto it=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState& e){return e.id==id;});
    if(it==entities_.end())return false;
    it->yaw=yaw;it->pitch=pitch;it->on_ground=ground;
    if(it->visual_remaining<=0)it->visual_remaining=.1;
    return true;
}
bool Gameplay::server_head_rotation(int32_t id,float yaw){
    if(!std::isfinite(yaw))return false;
    auto it=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState& e){return e.id==id;});
    if(it==entities_.end())return false;
    it->head_yaw=yaw;return true;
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
    if(id==vehicle_id_)server_vehicle(-1);
    auto it=std::find_if(entities_.begin(),entities_.end(),[&](const EntityState&e){return e.id==id;});
    if(it==entities_.end())return false;
    entity_paths_.erase(id);entities_.erase(it);return true;
}
}

// Server-directed inventory operations share the existing Gameplay translation
// unit so independently built host/session consumers preserve their link ABI.
#include "gameplay_server_directed.inl"
#include "gameplay_mount.inl"
#include "gameplay_book_edit.inl"
