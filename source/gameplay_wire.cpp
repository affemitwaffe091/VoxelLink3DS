#include "gameplay_wire.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <climits>

namespace mc {
namespace {
constexpr uint32_t sb_attack=1,sb_client_command=12,sb_click=18,sb_close=19,sb_interact=26,sb_action=41,sb_punch=46,sb_held=54,sb_use_block=66,sb_use_item=67;
constexpr uint32_t cb_add=1,cb_impulse=2,cb_block_ack=5,cb_close=18,cb_content=19,cb_slot=21,cb_position_sync=36,cb_move=55,cb_move_rot=56,cb_rotate=58,
                   cb_open=61,cb_remove=79,cb_cursor=99,cb_motion=104,cb_experience=106,cb_health=107,cb_held=108,cb_player_inventory=111,cb_chat=125,cb_pickup=128,cb_teleport=129;
constexpr double border=29999984.0;
using WR=GameplayWireResult;
void put_be(Bytes&b,uint64_t value,unsigned n){for(unsigned i=n;i>0;--i)b.push_back(uint8_t(value>>((i-1)*8)));}
bool put_float(Bytes&b,float f){if(!std::isfinite(f))return false;uint32_t v;std::memcpy(&v,&f,4);put_be(b,v,4);return true;}
bool block_position(Bytes&b,BlockPos p){
    if(std::abs(double(p.x))>border||std::abs(double(p.z))>border||p.y<-2048||p.y>2047)return false;
    uint64_t packed=(uint64_t(uint32_t(p.x)&0x3ffffffu)<<38)|(uint64_t(uint32_t(p.z)&0x3ffffffu)<<12)|uint64_t(uint32_t(p.y)&0xfffu);
    put_be(b,packed,8);return true;
}
bool hashed(Bytes&b,ItemStack item){
    // Only zero-patch slots supplied by the actual component-free packet decoder.
    if(!item.complete||item.count<0||item.count>65535||item.item>INT32_MAX||(item.count==0)!=(item.item==0))return false;
    b.push_back(item.count?1:0);
    if(item.count){put_var(b,item.item);put_var(b,uint32_t(item.count));put_var(b,0);put_var(b,0);}
    return true;
}
// Independently implemented factual 779 LP vector format. Two low bytes
// precede a big-endian upper32; scale low2/ext flag, then 3×15-bit axes.
// This client accepts finite decoder-local velocity/interaction ranges only.
bool put_lpvec(Bytes& out,Vec3 v){
    const double m=std::max({std::abs(v.x),std::abs(v.y),std::abs(v.z)});
    if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||m>4096)return false;
    if(m<1.0/32766){out.push_back(0);return true;}
    const uint32_t scale=uint32_t(std::ceil(m));
    uint64_t bits=scale&3u;if(scale>=4)bits|=4;
    const double axis[]={v.x,v.y,v.z};
    for(unsigned i=0;i<3;++i){const auto q=uint64_t(std::lround(16383.0*(1.0+axis[i]/scale)));bits|=q<<(3+15*i);}
    out.push_back(uint8_t(bits));out.push_back(uint8_t(bits>>8));put_be(out,bits>>16,4);
    if(scale>=4)put_var(out,scale>>2);
    return true;
}
struct Reader {
    const Bytes& b;size_t p=0;
    bool end()const{return p==b.size();}
    bool byte(uint8_t&v){if(p>=b.size())return false;v=b[p++];return true;}
    bool boolean(bool&v){uint8_t q;if(!byte(q)||q>1)return false;v=q!=0;return true;}
    bool skip(size_t n){if(n>b.size()-p)return false;p+=n;return true;}
    bool be(uint64_t&v,unsigned n){if(n>b.size()-p)return false;v=0;for(unsigned i=0;i<n;++i)v=(v<<8)|b[p++];return true;}
    bool var(uint32_t&v){return get_var(b,p,v)==Read::ok;}
    bool positive(uint32_t&v){return var(v)&&v<=INT32_MAX;}
    bool short_s(int32_t&v){uint64_t q;if(!be(q,2))return false;v=q>=32768?int32_t(q)-65536:int32_t(q);return true;}
    bool fp(float&v){uint64_t q;if(!be(q,4))return false;uint32_t a=uint32_t(q);std::memcpy(&v,&a,4);return std::isfinite(v);}
    bool dp(double&v){uint64_t q;if(!be(q,8))return false;std::memcpy(&v,&q,8);return std::isfinite(v);}
    bool vec(Vec3& v){return dp(v.x)&&dp(v.y)&&dp(v.z);}
    bool nbt_string(std::string&s,size_t max){
        uint64_t n;if(!be(n,2)||n>max||n>b.size()-p)return false;
        s.assign(reinterpret_cast<const char*>(b.data()+p),size_t(n));p+=size_t(n);return true;
    }
    bool lpvec(Vec3& v){
        uint8_t low=0,next=0;if(!byte(low))return false;if(!low){v={};return true;}
        uint64_t upper=0;if(!byte(next)||!be(upper,4))return false;
        uint32_t scale=low&3u,extension=0;
        if(low&4){if(!positive(extension)||!extension||extension>1024)return false;scale+=extension*4;}
        if(!scale||scale>4096)return false;
        const uint64_t word=(upper<<16)|(uint64_t(next)<<8)|low;
        double axis[3]{};for(unsigned i=0;i<3;++i){const uint64_t q=(word>>(3+15*i))&32767u;axis[i]=(double(std::min(q,uint64_t(32766)))/16383.0-1.0)*scale;}
        v={axis[0],axis[1],axis[2]};return true;
    }
};
bool read_delta(Reader&r,Vec3&v){
    int32_t x,y,z;if(!r.short_s(x)||!r.short_s(y)||!r.short_s(z))return false;
    v={double(x)/4096,double(y)/4096,double(z)/4096};return true;
}
float angle(uint8_t b){return float(b)*360.0f/256.0f;}
float signed_angle(uint8_t b){return b>=128?angle(b)-360:angle(b);}
bool find_entity(const Gameplay&g,uint32_t id,EntityState& e){
    auto it=std::find_if(g.entities().begin(),g.entities().end(),[&](const EntityState&x){return x.id==int32_t(id);});
    if(it==g.entities().end())return false;
    e=*it;return true;
}
WR read_slot(Reader&r,ItemStack& item){
    uint32_t count=0,id=0,added=0,removed=0;
    if(!r.positive(count)||count>65535)return WR::malformed;
    if(!count){item={};return WR::handled;}
    if(!r.positive(id)||!id||!r.positive(added)||!r.positive(removed)||added>256||removed>256)return WR::malformed;
    // Component additions are not length-prefixed here. Cannot skip unknown types without their schema.
    if(added)return WR::unsupported;
    for(uint32_t i=0;i<removed;++i){uint32_t component;if(!r.positive(component))return WR::malformed;}
    item={id,int32_t(count),removed==0};return WR::handled;
}
bool skip_nbt(Reader&r,uint8_t type,unsigned depth,unsigned& nodes,std::string* plain){
    if(depth>16||++nodes>2048)return false;
    if(type==0)return true;
    if(type>=1&&type<=6){constexpr unsigned lengths[]={0,1,2,4,8,4,8};return r.skip(lengths[type]);}
    if(type==8){std::string value;if(!r.nbt_string(value,4096))return false;if(plain)*plain=value;return true;}
    if(type==7||type==11||type==12){
        uint64_t n;if(!r.be(n,4)||n>4096)return false;return r.skip(size_t(n)*(type==7?1:type==11?4:8));
    }
    if(type==9){uint8_t subtype;uint64_t n;if(!r.byte(subtype)||subtype>12||!r.be(n,4)||n>1024||(subtype==0&&n))return false;
        for(uint64_t i=0;i<n;++i)if(!skip_nbt(r,subtype,depth+1,nodes,nullptr))return false;
        return true;
    }
    if(type==10){bool got_text=false;for(;;){uint8_t t;if(!r.byte(t))return false;if(!t)return true;
        std::string key;if(t>12||!r.nbt_string(key,256))return false;
        std::string* dest=nullptr;
        if(plain&&t==8&&key=="text"&&!got_text){dest=plain;got_text=true;}
        if(!skip_nbt(r,t,depth+1,nodes,dest))return false;
    }}
    return false;
}
bool read_chat(Reader&r,std::string&plain){
    uint8_t root;unsigned nodes=0;size_t start=r.p;
    return r.byte(root)&&root>0&&root<=12&&skip_nbt(r,root,0,nodes,&plain)&&r.p-start<=65536;
}
}
bool encode_owner_local_chat779(const std::string& message,uint64_t epoch_ms,uint64_t salt,Bytes& payload){
    // Deliberately ASCII subset for current in-app keyboard and bounded QA.
    // Timestamp and salt supplied by caller; no invented signing context.
    if(message.empty()||message.size()>256||message[0]=='/'||!epoch_ms||epoch_ms>INT64_MAX)return false;
    for(unsigned char c:message)if(c<32||c>126)return false;
    Bytes out;put_var(out,uint32_t(message.size()));out.insert(out.end(),message.begin(),message.end());
    put_be(out,epoch_ms,8);put_be(out,salt,8);
    out.push_back(0); // absent optional signature (legitimate local server only)
    put_var(out,0); // exact empty LastSeen offset
    out.insert(out.end(),{0,0,0,1}); // empty 20-bit bitmap; actual empty checksum1
    payload.swap(out);return true;
}
bool encode_gameplay779(const GameplayEvent&e,uint32_t&id,Bytes&payload){
    Bytes out;uint32_t packet=0;
    switch(e.kind){
    case EventKind::select_slot:
        if(e.value<0||e.value>=9)return false;
        packet=sb_held;put_be(out,uint32_t(e.value),2);break;
    case EventKind::dig_start:case EventKind::dig_cancel:case EventKind::dig_finish:
        if(!e.hit.hit||uint8_t(e.hit.face)>5||e.sequence<0)return false;
        packet=sb_action;put_var(out,e.kind==EventKind::dig_start?0:e.kind==EventKind::dig_cancel?2:3);
        if(!block_position(out,e.hit.block))return false;
        out.push_back(uint8_t(e.hit.face));put_var(out,uint32_t(e.sequence));break;
    case EventKind::drop_selected:
        if(e.value!=0&&e.value!=1)return false;
        // These are non-block actions, not block prediction sequences.
        packet=sb_action;put_var(out,e.value?4:5);put_be(out,0,8);out.push_back(0);put_var(out,0);break;
    case EventKind::use_item:
        if(e.value<0||e.value>1||e.sequence<0)return false;
        packet=sb_use_item;put_var(out,uint32_t(e.value));put_var(out,uint32_t(e.sequence));
        if(!put_float(out,e.player.yaw)||!put_float(out,e.player.pitch))return false;
        break;
    case EventKind::release_item:
        packet=sb_action;put_var(out,6);put_be(out,0,8);out.push_back(0);put_var(out,0);break;
    case EventKind::interact_entity:
        if(e.value<0||e.button<0||e.button>1||e.mode<0||e.mode>1||std::abs(e.entity_offset.x)>4||std::abs(e.entity_offset.y)>4||std::abs(e.entity_offset.z)>4)return false;
        packet=sb_interact;put_var(out,uint32_t(e.value));put_var(out,uint32_t(e.button));
        if(!put_lpvec(out,e.entity_offset))return false;
        out.push_back(uint8_t(e.mode));break;
    case EventKind::use_block:{
        if(!e.hit.hit||uint8_t(e.hit.face)>5||e.sequence<0||(e.value!=0&&e.value!=1))return false;
        packet=sb_use_block;put_var(out,uint32_t(e.value));
        if(!block_position(out,e.hit.block))return false;
        put_var(out,uint8_t(e.hit.face));
        double x=e.hit.point.x-e.hit.block.x,y=e.hit.point.y-e.hit.block.y,z=e.hit.point.z-e.hit.block.z;
        if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||x<-1e-6||x>1+1e-6||y<-1e-6||y>1+1e-6||z<-1e-6||z>1+1e-6)return false;
        // Current target() supplies a normal local block ray, with no world-border hit.
        if(!put_float(out,float(std::clamp(x,0.0,1.0)))||!put_float(out,float(std::clamp(y,0.0,1.0)))||!put_float(out,float(std::clamp(z,0.0,1.0))))return false;
        out.push_back(e.hit.inside?1:0);out.push_back(0);put_var(out,uint32_t(e.sequence));break;}
    case EventKind::attack_entity:
        if(e.value<0)return false;
        packet=sb_attack;put_var(out,uint32_t(e.value));break;
    case EventKind::punch: packet=sb_punch;break;
    case EventKind::respawn: packet=sb_client_command;put_var(out,0);break; // PERFORM_RESPAWN
    case EventKind::close_container:
        if(e.container<0)return false;
        packet=sb_close;put_var(out,uint32_t(e.container));break;
    case EventKind::click_slot:{
        ItemStack slot_after{},cursor_after{};
        if(e.container==0&&e.slot==0){
            if(!predict_craft_take(e,cursor_after))return false;
            packet=sb_click;put_var(out,0);put_var(out,uint32_t(e.state));put_be(out,0,2);
            uint8_t mask=e.craft_input_mask?e.craft_input_mask:uint8_t(1u<<(e.craft_input_slot-1));
            unsigned changed=1;for(unsigned i=0;i<4;++i)if(mask&(1u<<i))++changed;
            out.push_back(0);put_var(out,0);put_var(out,changed);
            put_be(out,0,2);if(!hashed(out,ItemStack{}))return false;
            for(unsigned i=0;i<4;++i)if(mask&(1u<<i)){put_be(out,i+1,2);if(!hashed(out,ItemStack{}))return false;}
            if(!hashed(out,cursor_after))return false;
            break;
        }
        if(!predict_player_click(e,slot_after,cursor_after))return false;
        packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,uint32_t(e.slot),2);
        out.push_back(uint8_t(e.button));put_var(out,0);put_var(out,1);put_be(out,uint32_t(e.slot),2);
        if(!hashed(out,slot_after)||!hashed(out,cursor_after))return false;
        break;}
    // 779 removed Swing; chat authentication/signatures and other unsupported clicks stay separate.
    default:return false;
    }
    id=packet;payload.swap(out);return true;
}
GameplayWireResult GameplayWire779::apply(uint32_t id,const Bytes& payload,Gameplay&g){
    if(payload.size()>max_frame)return WR::limit;
    Reader r{payload};
    uint32_t a=0,b=0,c=0;uint8_t p=0,y=0;
    if(id==cb_block_ack){
        if(!r.positive(a)||!r.end())return WR::malformed;
        return g.server_block_ack(int32_t(a))?WR::handled:WR::ignored;
    }
    if(id==cb_add){
        EntityState e{};uint8_t head=0;uint32_t data=0;
        if(!r.positive(a)||!r.skip(16)||!r.positive(b)||!r.vec(e.position)||!r.lpvec(e.velocity)||
           !r.byte(p)||!r.byte(y)||!r.byte(head)||!r.var(data)||!r.end())return WR::malformed;
        e.id=int32_t(a);e.type=b;e.pitch=signed_angle(p);e.yaw=angle(y);e.head_yaw=angle(head);e.velocity_known=true;
        return g.upsert_entity(e)?WR::handled:WR::limit;
    }
    if(id==cb_motion||id==cb_impulse){
        Vec3 motion{};if(!r.positive(a)||!r.lpvec(motion)||!r.end())return WR::malformed;
        return g.server_entity_motion(int32_t(a),motion,id==cb_impulse)?WR::handled:WR::ignored;
    }
    if(id==cb_position_sync){
        Vec3 pos{};float yaw=0,pitch=0,head=0;bool ground=false;
        if(!r.positive(a)||!r.positive(b))return WR::malformed;
        if(b==0){if(!r.vec(pos))return WR::malformed;}
        else if(b==1){
            uint32_t count=0;if(!r.positive(count)||!count||count>64)return WR::limit;
            uint32_t previous=0;
            for(uint32_t i=0;i<count;++i){
                uint32_t tick=0;
                if(!r.vec(pos)||!r.positive(tick)||tick>1200||(i&&tick<previous))return WR::malformed;
                previous=tick;
            }
            bool immediate;if(!r.boolean(immediate))return WR::malformed;
        }else return WR::unsupported;
        if(!r.fp(yaw)||!r.fp(pitch)||!r.fp(head)||!r.boolean(ground)||!r.end())return WR::malformed;
        EntityState e{};if(!find_entity(g,a,e))return WR::ignored;
        // Exact endpoint from installed protocol codec; path timing is not
        // locally simulated. Authoritative position independent of visual blend.
        e.position=pos;e.yaw=yaw;e.pitch=pitch;e.head_yaw=head;e.on_ground=ground;
        return g.upsert_entity(e)?WR::handled:WR::limit;
    }
    if(id==cb_move||id==cb_move_rot||id==cb_rotate){
        bool ground=false;Vec3 delta{};bool has_pos=id!=cb_rotate,has_rot=id!=cb_move;
        if(!r.positive(a))return WR::malformed;
        if(has_pos){
            if(!r.positive(b))return WR::malformed;
            uint32_t steps=b>>1;ground=(b&1)!=0;
            if(steps>64)return WR::limit;
            if(!steps){if(!read_delta(r,delta))return WR::malformed;}
            else {
                bool immediate;if(!r.boolean(immediate))return WR::malformed;
                for(uint32_t i=0;i<steps;++i){Vec3 d{};uint32_t duration=0;
                    if(!r.positive(duration)||duration>1200||!read_delta(r,d))return WR::malformed;
                    delta.x+=d.x;delta.y+=d.y;delta.z+=d.z;
                }
            }
        }else if(!r.boolean(ground))return WR::malformed;
        if(has_rot&&(!r.byte(y)||!r.byte(p)))return WR::malformed;
        if(!r.end())return WR::malformed;
        EntityState e{};
        if(!find_entity(g,a,e))return WR::ignored;
        // Endpoint only; interpolation/tick duration and exact fixed-point base quantization remain future work.
        e.position={e.position.x+delta.x,e.position.y+delta.y,e.position.z+delta.z};
        if(has_rot){e.yaw=angle(y);e.pitch=signed_angle(p);}
        e.on_ground=ground;
        return g.upsert_entity(e)?WR::handled:WR::limit;
    }
    if(id==cb_teleport){
        EntityState e{};Vec3 pos{},velocity{};float yaw=0,pitch=0;uint64_t rel=0;bool ground=false;
        if(!r.positive(a)||!r.vec(pos)||!r.vec(velocity)||!r.fp(yaw)||!r.fp(pitch)||!r.be(rel,4)||!r.boolean(ground)||!r.end())return WR::malformed;
        if(rel&~uint64_t(511))return WR::unsupported;
        if(!find_entity(g,a,e))return WR::ignored;
        // Velocity not presented/predicted, only position/rotation state.
        if(rel&1)pos.x+=e.position.x;
        if(rel&2)pos.y+=e.position.y;
        if(rel&4)pos.z+=e.position.z;
        if(rel&8)yaw+=e.yaw;
        if(rel&16)pitch+=e.pitch;
        e.position=pos;e.yaw=yaw;e.pitch=pitch;e.on_ground=ground;
        // Absolute velocity is authoritative; relative motion needs the full
        // old velocity basis and rotation rule (do not claim a guessed value).
        e.velocity=velocity;e.velocity_known=(rel&0x1e0)==0;
        return g.upsert_entity(e,true)?WR::handled:WR::limit;
    }
    if(id==cb_pickup){
        if(!r.positive(a)||!r.positive(b)||!r.positive(c)||!r.end())return WR::malformed;
        return g.server_pickup_notice(int32_t(a),int32_t(b),int32_t(c))?WR::handled:WR::malformed;
    }
    if(id==cb_remove){
        if(!r.positive(a)||a>Gameplay::max_entities*4)return WR::limit;
        std::vector<uint32_t> ids;ids.reserve(a);
        for(uint32_t i=0;i<a;++i){if(!r.positive(b))return WR::malformed;ids.push_back(b);}
        if(!r.end())return WR::malformed;
        for(auto v:ids)g.remove_entity(int32_t(v));
        return WR::handled;
    }
    if(id==cb_held){
        if(!r.positive(a)||!r.end()||a>=9)return WR::malformed;
        return g.server_held_slot(int32_t(a))?WR::handled:WR::limit;
    }
    if(id==cb_experience){
        PlayerVitals v=vitals_;
        if(!r.fp(v.experience_progress)||v.experience_progress<0||v.experience_progress>1||
           !r.positive(v.experience_level)||!r.positive(v.experience_total)||!r.end())return WR::malformed;
        v.experience_known=true;vitals_=v;return WR::handled;
    }
    if(id==cb_health){
        PlayerVitals v=vitals_;if(!r.fp(v.health)||!r.positive(v.food)||!r.fp(v.saturation)||!r.end()||
            v.health<0||v.health>100000||v.food>1000||v.saturation<0||v.saturation>1000)return WR::malformed;
        v.known=true;vitals_=v;g.server_health(v.health);return WR::handled;
    }
    if(id==cb_chat){
        std::string plain;bool overlay=false;
        if(!read_chat(r,plain)||!r.boolean(overlay)||!r.end())return WR::malformed;
        if(overlay||plain.empty())return WR::unsupported;
        return g.receive_chat(plain)?WR::handled:WR::unsupported;
    }
    if(id==cb_open){
        std::string title;
        if(!r.positive(a)||a==0||!r.positive(b)||!read_chat(r,title)||!r.end())return WR::malformed;
        if(g.container_id()>=0)g.server_close_container(g.container_id());
        pending_container_=int32_t(a);pending_type_=b;title_=title.substr(0,256);
        for(char& ch:title_)if(static_cast<unsigned char>(ch)<32||static_cast<unsigned char>(ch)==127)ch='?';
        return WR::handled;
    }
    if(id==cb_close){
        if(!r.positive(a)||!r.end())return WR::malformed;
        if(int32_t(a)==pending_container_){pending_container_=-1;title_.clear();pending_type_=0;}
        g.server_close_container(int32_t(a));return WR::handled;
    }
    if(id==cb_content){
        if(!r.positive(a)||!r.positive(b)||!r.positive(c)||!c||c>Gameplay::max_slots)return WR::malformed;
        if(a!=0&&int32_t(a)!=g.container_id()&&int32_t(a)!=pending_container_)return WR::ignored;
        // Parse background inventory separately from the active menu.
        std::array<ItemStack,Gameplay::max_slots> slots{};ItemStack cursor{};
        for(uint32_t i=0;i<c;++i){WR s=read_slot(r,slots[i]);if(s!=WR::handled){g.invalidate_container(int32_t(a));return s;}}
        WR s=read_slot(r,cursor);if(s!=WR::handled){g.invalidate_container(int32_t(a));return s;}
        if(!r.end()){g.invalidate_container(int32_t(a));return WR::malformed;}
        if(a==0&&g.container_id()>0)return g.player_inventory_snapshot(int32_t(b),slots.data(),c)?WR::handled:WR::ignored;
        if(g.container_id()!=int32_t(a)){
            // Exact vanilla 779 menu registry generic_9x1 .. generic_9x6.
            // Accept the ordinary unrestricted layout only with matching content length.
            size_t chest=0;
            if(a>0&&pending_container_==int32_t(a)&&pending_type_<=5&&c==9*(pending_type_+1)+36)chest=9*(pending_type_+1);
            if(!g.open_container(int32_t(a),int32_t(b),c,chest))return WR::limit;
        }
        if(!g.container_snapshot(int32_t(a),int32_t(b),slots.data(),c,cursor))return WR::ignored;
        if(pending_container_==int32_t(a))pending_container_=-1;
        return WR::handled;
    }
    if(id==cb_cursor){
        ItemStack cursor{};WR result=read_slot(r,cursor);
        if(result!=WR::handled){g.invalidate_container(g.container_id());return result;}
        if(!r.end()){g.invalidate_container(g.container_id());return WR::malformed;}
        return g.server_cursor(cursor)?WR::handled:WR::ignored;
    }
    if(id==cb_player_inventory){
        if(!r.positive(a))return WR::malformed;
        // Network inventory indices are distinct from the 46-slot player menu.
        size_t slot=0;
        if(a<9)slot=36+a;
        else if(a<36)slot=a;
        else if(a<40)slot=44-a;
        else if(a==40)slot=45;
        else return WR::unsupported;
        ItemStack item{};WR result=read_slot(r,item);
        if(result!=WR::handled){g.invalidate_player_inventory_slot(slot);return result;}
        if(!r.end()){g.invalidate_player_inventory_slot(slot);return WR::malformed;}
        return g.server_player_inventory_slot(slot,item)?WR::handled:WR::ignored;
    }
    if(id==cb_slot){
        int32_t slot=0;ItemStack item{};
        if(!r.positive(a)||!r.positive(b)||!r.short_s(slot)||slot<0)return WR::unsupported;
        WR s=read_slot(r,item);if(s!=WR::handled){g.invalidate_container(int32_t(a));return s;}
        if(!r.end()){g.invalidate_container(int32_t(a));return WR::malformed;}
        if(a==0&&g.container_id()!=0)return g.player_inventory_slot(int32_t(b),size_t(slot),item)?WR::handled:WR::ignored;
        return g.container_slot(int32_t(a),int32_t(b),size_t(slot),item)?WR::handled:WR::ignored;
    }
    return WR::ignored;
}
}
