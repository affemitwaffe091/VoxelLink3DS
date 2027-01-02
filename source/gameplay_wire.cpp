#include "chat_utf8.hpp"
#include "mods.hpp"
#include "book_hash.hpp"
#include "book_edit_text.hpp"
#include "item_extra_hash.hpp"
#include "gameplay_wire.hpp"
#include "entity_target_bounds.hpp"
#include "version_mapping.hpp"
#include "recipe_book_779.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <climits>
#include <ctime>
#include <bitset>
#include <new>
#include <functional>
#ifdef VOXELLINK_TRANSPORT_CRYPTO
#include "mc_crypto779.hpp"
#endif

namespace mc {
namespace {
constexpr uint32_t sb_attack=1,sb_client_command=12,sb_button=17,sb_click=18,sb_close=19,sb_interact=26,sb_action=41,sb_punch=46,sb_rename=49,sb_trade=52,sb_held=54,sb_use_block=66,sb_use_item=67;
constexpr uint32_t cb_add=1,cb_impulse=2,cb_block_ack=5,cb_close=18,cb_content=19,cb_property=20,cb_slot=21,cb_position_sync=36,cb_merchant=54,cb_move=55,cb_move_rot=56,cb_rotate=58,
                   cb_open=61,cb_remove=79,cb_cursor=99,cb_motion=104,cb_experience=106,cb_health=107,cb_held=108,cb_player_inventory=111,cb_chat=125,cb_pickup=128,cb_teleport=129,cb_recipes=137;
constexpr double border=29999984.0;
using WR=GameplayWireResult;
void put_be(Bytes&b,uint64_t value,unsigned n){for(unsigned i=n;i>0;--i)b.push_back(uint8_t(value>>((i-1)*8)));}
bool put_float(Bytes&b,float f){if(!std::isfinite(f))return false;uint32_t v;std::memcpy(&v,&f,4);put_be(b,v,4);return true;}
bool block_position(Bytes&b,BlockPos p){
    if(std::abs(double(p.x))>border||std::abs(double(p.z))>border||p.y<-2048||p.y>2047)return false;
    uint64_t packed=(uint64_t(uint32_t(p.x)&0x3ffffffu)<<38)|(uint64_t(uint32_t(p.z)&0x3ffffffu)<<12)|uint64_t(uint32_t(p.y)&0xfffu);
    put_be(b,packed,8);return true;
}
uint32_t numeric_component_hash(uint32_t value){
    // Independently verified public HashOps CRC32C numeric type marker 8,
    // then little-endian 32-bit value. Exact 779 neutral oracle values.
    uint32_t crc=0xffffffffu;uint8_t raw[]={8,uint8_t(value),uint8_t(value>>8),uint8_t(value>>16),uint8_t(value>>24)};
    for(auto byte:raw){crc^=byte;for(unsigned bit=0;bit<8;++bit)crc=(crc>>1)^((crc&1)?0x82f63b78u:0u);}return ~crc;
}
uint32_t ascii_component_hash(std::string_view text){
    // Public HashOps witness: type marker12, LE32 UTF-16 code-unit count,
    // and LE16 ASCII code units; independently implemented CRC32C.
    uint32_t crc=0xffffffffu;auto step=[&](uint8_t byte){crc^=byte;for(unsigned bit=0;bit<8;++bit)crc=(crc>>1)^((crc&1)?0x82f63b78u:0u);};
    step(12);step(uint8_t(text.size()));step(0);step(0);step(0);
    for(unsigned char c:text){step(c);step(0);}return ~crc;
}
bool raw_stack_767(Bytes& b,const ItemStack& item,RegistryMappingView mapping){
    if(!item.hashable()||item.count<0||item.count>99||(item.count==0)!=(item.item==0))return false;
    if(!item.count){put_var(b,0);return true;}
    if(item.extra_component_flags&1||item.extra_removed_flags&1||item.enchant_present||item.stored_enchant_present||item.potion_present||item.map_present||item.map_post_present||
       item.base_color_present||item.dyed_color_present||item.banner_present||item.trim_present||item.use_effects_present||item.use_effects_removed||item.use_cooldown_present||item.book||item.lodestone)return false;
    uint32_t wire;if(!mapping.outbound(RegistryDomain::item,item.item,wire))return false;
    put_var(b,uint32_t(item.count));put_var(b,wire);
    auto component=[&](uint32_t id){uint32_t raw;if(!mapping.outbound(RegistryDomain::data_component_type,id,raw))return false;put_var(b,raw);return true;};
    unsigned adds=(item.extra_component_flags&2)!=0,removes=(item.extra_removed_flags&2)!=0;
    for(unsigned i=0;i<4;i++){adds+=(item.component_flags>>i)&1;removes+=(item.removed_flags>>i)&1;}
    put_var(b,adds);put_var(b,removes);
    const uint32_t values[]={item.max_stack_size,item.max_damage,item.damage};
    for(unsigned i=0;i<4;i++)if(item.component_flags&(1u<<i)){
        if(!component(i+1))return false;
        if(i==3)b.push_back(1); // old Unbreakable retains showInTooltip; parser admits true only
        else{if(values[i]>INT32_MAX||(i!=2&&!values[i])||(i==0&&values[i]>99))return false;put_var(b,values[i]);}
    }
    if(item.extra_component_flags&2){if(item.repair_cost>INT32_MAX||!component(19))return false;put_var(b,item.repair_cost);}
    for(unsigned i=0;i<4;i++)if(item.removed_flags&(1u<<i))if(!component(i+1))return false;
    if(item.extra_removed_flags&2&&!component(19))return false;
    return true;
}
bool hash_stack_wire(Bytes&b,const ItemStack& item,uint32_t protocol){
    if(!item.hashable()||item.count<0||item.count>65535||item.item>INT32_MAX||(item.count==0)!=(item.item==0))return false;
    if(!item.count&&(item.component_flags||item.removed_flags||item.extra_component_flags||item.extra_removed_flags||item.potion_present||item.enchant_present||item.stored_enchant_present||item.map_present||item.map_post_present||item.base_color_present||item.dyed_color_present||item.banner_present||item.trim_present||item.use_effects_present||item.use_effects_removed||item.use_cooldown_present||item.book||item.lodestone))return false;
    b.push_back(item.count?1:0);
    if(item.count){
        uint32_t id;if(!wire_registry_id(protocol,RegistryDomain::item,item.item,id))return false;
        put_var(b,id);put_var(b,uint32_t(item.count));
        auto component=[&](uint32_t type){uint32_t original;if(!wire_registry_id(protocol,RegistryDomain::data_component_type,type,original))return false;put_var(b,original);return true;};
        unsigned added=(item.use_effects_present?1:0)+(item.lodestone?1:0)+(item.book_patch()?1:0)+(item.use_cooldown_present?1:0)+(item.trim_present?1:0)+(item.banner_present?1:0)+(item.dyed_color_present?1:0)+(item.map_present?1:0)+(item.base_color_present?1:0)+(item.enchant_present?1:0)+(item.stored_enchant_present?1:0)+(item.potion_present?1:0)+(item.extra_component_flags&1?1:0)+(item.extra_component_flags&2?1:0),removed=(item.use_effects_removed?1:0)+(item.extra_removed_flags&1?1:0)+(item.extra_removed_flags&2?1:0);for(unsigned i=0;i<4;++i){added+=(item.component_flags>>i)&1;removed+=(item.removed_flags>>i)&1;}
        put_var(b,added);
        const uint32_t values[]={item.max_stack_size,item.max_damage,item.damage};
        for(unsigned i=0;i<4;++i)if(item.component_flags&(1u<<i)){
            if(i<3&&(values[i]>INT32_MAX||(i!=2&&!values[i])||(i==0&&values[i]>99)))return false;
            if(!component(i+1))return false;
            put_be(b,i==3?0xc574b4c8u:numeric_component_hash(values[i]),4);
        }
        if(item.use_effects_present){if(!item.use_effects_hash_known||!component(5))return false;put_be(b,item.use_effects_hash,4);}
        if(item.extra_component_flags&1){
            if(item.custom_name_length>item.custom_name.size())return false;
            const auto name=std::string_view(item.custom_name.data(),item.custom_name_length);uint32_t hash;
            if(!valid_chat_utf8(name,50,true)||!book_text_hash(name,hash)||!component(6))return false;
            put_be(b,hash,4);
        }
        if(item.enchant_present){if(!component(13))return false;put_be(b,item.enchant_hash,4);}
        if(item.extra_component_flags&2){if(item.repair_cost>INT32_MAX)return false;if(!component(19))return false;put_be(b,numeric_component_hash(item.repair_cost),4);}
        if(item.use_cooldown_present){if(!item.use_cooldown_hash_known||!component(26))return false;put_be(b,item.use_cooldown_hash,4);}
        if(item.stored_enchant_present){if(!component(46))return false;put_be(b,item.stored_enchant_hash,4);}
        if(item.dyed_color_present){if(item.dyed_color>0xffffffu||!component(48))return false;put_be(b,numeric_component_hash(item.dyed_color),4);}
        if(item.map_present){if(item.map_id>INT32_MAX||!component(49))return false;put_be(b,numeric_component_hash(item.map_id),4);}
        if(item.potion_present){if(!component(54))return false;put_be(b,item.potion_hash,4);}
        if(item.book_patch()){if(!item.book_hash_known||!component(item.book->written?58:57))return false;put_be(b,item.book_hash,4);}
        if(item.trim_present){if(!item.trim_hash_known||!component(59))return false;put_be(b,item.trim_hash,4);}
        if(item.lodestone){if(!item.lodestone_hash_known||!component(70))return false;put_be(b,item.lodestone_hash,4);}
        if(item.banner_present){if(!item.banner_hash_known||!component(75))return false;put_be(b,item.banner_hash,4);}
        if(item.base_color_present){
            static constexpr std::string_view dyes[]={"white","orange","magenta","light_blue","yellow","lime","pink","gray","light_gray","cyan","purple","blue","brown","green","red","black"};
            if(item.base_color>=16||!component(76))return false;
            put_be(b,ascii_component_hash(dyes[item.base_color]),4);
        }
        put_var(b,removed);for(unsigned i=0;i<4;++i)if(item.removed_flags&(1u<<i))if(!component(i+1))return false;
        if(item.use_effects_removed&&!component(5))return false;
        if(item.extra_removed_flags&1)if(!component(6))return false;
        if(item.extra_removed_flags&2)if(!component(19))return false;
    }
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
    const Bytes& b;size_t p=0;uint32_t* component=nullptr;uint32_t protocol=779;RegistryMappingView mapping{};
    bool end()const{return p==b.size();}
    bool byte(uint8_t&v){if(p>=b.size())return false;v=b[p++];return true;}
    bool boolean(bool&v){uint8_t q;if(!byte(q)||q>1)return false;v=q!=0;return true;}
    bool skip(size_t n){if(n>b.size()-p)return false;p+=n;return true;}
    bool be(uint64_t&v,unsigned n){if(n>b.size()-p)return false;v=0;for(unsigned i=0;i<n;++i)v=(v<<8)|b[p++];return true;}
    bool var(uint32_t&v){return get_var(b,p,v)==Read::ok;}
    bool positive(uint32_t&v){return var(v)&&v<=INT32_MAX;}
    bool translate(RegistryDomain domain,uint32_t raw,uint32_t& id)const{auto view=mapping;view.protocol=protocol;return view.inbound(domain,raw,id);}
    bool registry(RegistryDomain domain,uint32_t& id){uint32_t raw;return positive(raw)&&translate(domain,raw,id);}
    bool short_s(int32_t&v){uint64_t q;if(!be(q,2))return false;v=q>=32768?int32_t(q)-65536:int32_t(q);return true;}
    bool fp(float&v){uint64_t q;if(!be(q,4))return false;uint32_t a=uint32_t(q);std::memcpy(&v,&a,4);return std::isfinite(v);}
    bool dp(double&v){uint64_t q;if(!be(q,8))return false;std::memcpy(&v,&q,8);return std::isfinite(v);}
    bool vec(Vec3& v){return dp(v.x)&&dp(v.y)&&dp(v.z);}
    bool string(std::string&s,size_t max){uint32_t n=0;if(!positive(n)||n>max||n>b.size()-p)return false;s.assign(reinterpret_cast<const char*>(b.data()+p),n);p+=n;return true;}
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
bool read_velocity767(Reader&r,Vec3&v){int32_t x,y,z;if(!r.short_s(x)||!r.short_s(y)||!r.short_s(z))return false;v={double(x)/8000,double(y)/8000,double(z)/8000};return true;}
bool read_delta(Reader&r,Vec3&v){
    int32_t x,y,z;if(!r.short_s(x)||!r.short_s(y)||!r.short_s(z))return false;
    v={double(x)/4096,double(y)/4096,double(z)/4096};return true;
}
// The actual relative codec rounds only changed axes to 1/4096. Java
// Math.round chooses the upper integer at a negative half tie as well.
Vec3 decode_entity_delta(Vec3 base,Vec3 delta){
    auto axis=[](double old,double d){return d==0?old:(std::floor(old*4096.+.5)+d*4096.)/4096.;};
    return {axis(base.x,delta.x),axis(base.y,delta.y),axis(base.z,delta.z)};
}
float angle(uint8_t b){return float(b)*360.0f/256.0f;}
float signed_angle(uint8_t b){return b>=128?angle(b)-360:angle(b);}
bool find_entity(const Gameplay&g,uint32_t id,EntityState& e){
    auto it=std::find_if(g.entities().begin(),g.entities().end(),[&](const EntityState&x){return x.id==int32_t(id);});
    if(it==g.entities().end())return false;
    e=*it;return true;
}
bool read_chat(Reader&,std::string&);
bool read_notice(Reader&,std::string&,std::vector<ChatAction779>*);
// ResolvableProfile (26.4.x): either complete GameProfile or partial,
// followed by optional local resource texture patches and model enum.
// No profile properties are logged or acted on; component remains unhashable.
bool read_resolvable_profile(Reader& r){
    const size_t start=r.p;bool full=false,present=false;std::string text;
    if(!r.boolean(full))return false;
    if(full){if(!r.skip(16)||!r.string(text,64))return false;}
    else{
        if(!r.boolean(present)||(present&&!r.string(text,64)))return false;
        if(!r.boolean(present)||(present&&!r.skip(16)))return false;
    }
    uint32_t count=0;if(!r.positive(count)||count>16)return false;
    for(uint32_t i=0;i<count;++i){
        if(!r.string(text,64)||!r.string(text,32767)||!r.boolean(present)||(present&&!r.string(text,1024))||r.p-start>65536)return false;
    }
    for(unsigned i=0;i<3;++i)if(!r.boolean(present)||(present&&!r.string(text,8192)))return false;
    uint32_t model=0;if(!r.boolean(present)||(present&&(!r.positive(model)||model>1)))return false;
    return r.p-start<=65536;
}

void append_book_scalar(std::string& out,uint32_t cp){
    if(cp<0x80)out.push_back(char(cp));
    else if(cp<0x800){out.push_back(char(0xc0|(cp>>6)));out.push_back(char(0x80|(cp&63)));}
    else if(cp<0x10000){out.push_back(char(0xe0|(cp>>12)));out.push_back(char(0x80|((cp>>6)&63)));out.push_back(char(0x80|(cp&63)));}
    else{out.push_back(char(0xf0|(cp>>18)));out.push_back(char(0x80|((cp>>12)&63)));out.push_back(char(0x80|((cp>>6)&63)));out.push_back(char(0x80|(cp&63)));}
}
std::string book_display_text(std::string_view input,size_t limit,bool modified,bool& truncated){
    std::string out;out.reserve(std::min(limit,input.size()));
    for(size_t p=0;p<input.size();){
        uint32_t cp=0;size_t next=p;
        if(!chat_utf8_next(input,next,cp)){
            // Network NBT StringTag uses DataInput.readUTF: paired UTF-16
            // surrogates have six-byte modified UTF-8 encoding.
            const auto byte=[&](size_t i){return static_cast<uint8_t>(input[i]);};
            if(modified&&input.size()-p>=6&&byte(p)==0xed&&byte(p+1)>=0xa0&&byte(p+1)<=0xaf&&(byte(p+2)&0xc0)==0x80&&
               byte(p+3)==0xed&&byte(p+4)>=0xb0&&byte(p+4)<=0xbf&&(byte(p+5)&0xc0)==0x80){
                const uint32_t high=0xd000|uint32_t(byte(p+1)&63)<<6|(byte(p+2)&63);
                const uint32_t low=0xd000|uint32_t(byte(p+4)&63)<<6|(byte(p+5)&63);
                cp=0x10000+((high-0xd800)<<10)+(low-0xdc00);next=p+6;
            }else{cp='?';next=p+1;truncated=true;}
        }
        p=next;
        if((cp<32&&cp!=9&&cp!=10&&cp!=13)||cp==127||(cp>=0x80&&cp<0xa0)||cp==0x61c||cp==0x200e||cp==0x200f||(cp>=0x202a&&cp<=0x202e)||(cp>=0x2066&&cp<=0x2069)||cp==0xfeff){cp='?';truncated=true;}
        std::string encoded;append_book_scalar(encoded,cp);
        if(encoded.size()>limit-out.size()){truncated=true;break;}
        out+=encoded;
    }
    return out;
}
// Exact Java modified UTF-8 normalization for literal-only NBT strings.
// Never use the sanitized display text when calculating a component hash.
bool book_mutf8(std::string_view input,std::string& out){
    std::string exact;exact.reserve(input.size());auto at=[&](size_t i){return static_cast<uint8_t>(input[i]);};
    for(size_t p=0;p<input.size();){size_t next=p;uint32_t cp=0;
        if(!chat_utf8_next(input,next,cp)){
            if(input.size()-p>=2&&at(p)==0xc0&&at(p+1)==0x80){cp=0;next=p+2;}
            else if(input.size()-p>=6&&at(p)==0xed&&at(p+1)>=0xa0&&at(p+1)<=0xaf&&(at(p+2)&0xc0)==0x80&&
                    at(p+3)==0xed&&at(p+4)>=0xb0&&at(p+4)<=0xbf&&(at(p+5)&0xc0)==0x80){
                const uint32_t high=0xd000|uint32_t(at(p+1)&63)<<6|(at(p+2)&63);
                const uint32_t low=0xd000|uint32_t(at(p+4)&63)<<6|(at(p+5)&63);
                cp=0x10000+((high-0xd800)<<10)+(low-0xdc00);next=p+6;
            }else return false;
        }
        // Java DataInput cannot encode supplementary scalars as standard
        // four-byte UTF-8 or zero as a raw byte. Require exact valid MUTF8.
        else if(cp==0||cp>0xffff)return false;
        append_book_scalar(exact,cp);p=next;
    }
    out=std::move(exact);return true;
}
bool literal_book_nbt(const Bytes& data,size_t begin,size_t end,std::string& text){
    if(end>data.size()||begin>=end)return false;
    size_t p=begin;
    auto str=[&](std::string& out){if(end-p<2)return false;size_t len=size_t(data[p])*256+data[p+1];p+=2;if(len>end-p)return false;
        auto raw=std::string_view(reinterpret_cast<const char*>(data.data()+p),len);p+=len;return book_mutf8(raw,out);};
    const uint8_t root=data[p++];std::string exact;
    if(root==8){if(!str(exact)||p!=end)return false;}
    else if(root==10){std::string key;if(p>=end||data[p++]!=8||!str(key)||key!="text"||!str(exact)||p>=end||data[p++]!=0||p!=end)return false;}
    else return false;
    text=std::move(exact);return true;
}
WR read_book(Reader& r,bool written,ItemStack& observed){
    auto book=std::make_shared<BookContent>();book->written=written;
    bool hash_known=r.protocol==778||r.protocol==779,any_filtered=false;uint32_t title_hash=0,generation=0;std::string author;
    std::vector<uint32_t> page_hashes;
    auto filtered_string=[&](size_t max,std::string& text,uint32_t& hash){bool filtered=false;std::string raw,alternative;
        if(!r.string(raw,max)||!r.boolean(filtered)||(filtered&&!r.string(alternative,max)))return false;
        any_filtered|=filtered;std::string_view alternate=alternative;
        if(!book_filterable_hash(raw,filtered?&alternate:nullptr,hash))hash_known=false;
        text=filtered?std::move(alternative):std::move(raw);return true;};
    if(written){
        std::string title;if(!filtered_string(96,title,title_hash)||!r.string(author,98301)||!r.positive(generation)||generation>3)return WR::unsupported;
        book->title=book_display_text(title,128,false,book->truncated);book->author=book_display_text(author,512,false,book->truncated);
    }
    uint32_t pages;if(!r.positive(pages)||pages>100)return WR::limit;
    book->pages.reserve(pages);page_hashes.reserve(pages);size_t retained=book->title.size()+book->author.size();
    for(uint32_t i=0;i<pages;++i){
        std::string page;uint32_t page_hash=0;
        if(written){bool filtered=false;std::string alternate,raw_literal,filtered_literal;
            const size_t begin=r.p;if(!read_notice(r,page,nullptr))return WR::unsupported;const size_t end=r.p;
            if(!literal_book_nbt(r.b,begin,end,raw_literal))hash_known=false;
            if(!r.boolean(filtered))return WR::malformed;
            if(filtered){const auto start=r.p;if(!read_notice(r,alternate,nullptr))return WR::unsupported;
                if(!literal_book_nbt(r.b,start,r.p,filtered_literal))hash_known=false;
                page=std::move(alternate);}
            std::string_view alt=filtered_literal;
            if(hash_known&&!book_filterable_hash(raw_literal,filtered?&alt:nullptr,page_hash))hash_known=false;
            // Literal text may be much longer than the bounded visual projection.
            if(page.size()>=1024)book->truncated=true;
        }else if(!filtered_string(3072,page,page_hash))return WR::unsupported;
        page_hashes.push_back(page_hash);
        auto visible=book_display_text(page,std::min<size_t>(written?2048:3072,32768-retained),written,book->truncated);
        retained+=visible.size();book->pages.push_back(std::move(visible));
    }
    bool resolved=false;if(written&&!r.boolean(resolved))return WR::malformed;
    if(!book->bounded())return WR::limit;
    uint32_t hash=0;if(hash_known)hash_known=written?written_literal_book_hash(title_hash,author,generation,page_hashes,resolved,hash):writable_book_hash(page_hashes,hash);
    book->editable=!written&&hash_known&&!any_filtered&&!book->truncated&&valid_book_edit(book->pages,{});
    observed.book=std::move(book);observed.book_hash_known=hash_known;observed.book_hash=hash_known?hash:0;return WR::handled;
}
bool skip_mob_effect_details(Reader& r,unsigned depth){
    if(depth>8)return false;
    uint32_t amp,duration;bool ambient,particles,icon,hidden;
    if(!r.positive(amp)||amp>255||!r.var(duration)||(duration>INT32_MAX&&duration!=UINT32_MAX)||!r.boolean(ambient)||!r.boolean(particles)||!r.boolean(icon)||!r.boolean(hidden))return false;
    return !hidden||skip_mob_effect_details(r,depth+1);
}
#include "item_component_observation_779.inl"
WR read_slot(Reader&r,ItemStack& item,bool template_order,bool retain_book_content,ItemReadBudget779* budget,unsigned depth){
    ItemReadBudget779 local;if(!budget)budget=&local;
    if(depth>4||!budget->remaining)return WR::limit;
    --budget->remaining;
    uint32_t count=0,id=0,added=0,removed=0;
    if(template_order){
        if(!r.registry(RegistryDomain::item,id)||!id||!r.positive(count)||!count||count>65535)return WR::malformed;
    }else{
        if(!r.positive(count)||count>65535)return WR::malformed;
        if(!count){item={};return WR::handled;}
        if(!r.registry(RegistryDomain::item,id)||!id)return WR::malformed;
    }
    if(!r.positive(added)||!r.positive(removed)||added>256||removed>256)return WR::malformed;
    // Explicit observed 779 component IDs. Unknown additions are not length
    // prefixed; fail transactionally rather than desynchronize the slot stream.
    // Large data-component objects are transiently heap-owned; nested
    // template parsing must not compound the 16 KiB ARM11 main stack.
    auto held=std::unique_ptr<ItemStack>(new(std::nothrow) ItemStack{id,int32_t(count),added==0&&removed==0});
    if(!held)return WR::limit;
    ItemStack& observed=*held;
    std::bitset<256> seen{};
    for(uint32_t i=0;i<added;++i){
        uint32_t component=0,value=0;if(!r.registry(RegistryDomain::data_component_type,component))return WR::unsupported;
        if(r.component)*r.component=component;
        if(component>=seen.size())return WR::unsupported;
        if(seen[component])return WR::malformed;
        seen[component]=true;
        if(r.protocol==767&&component>4&&component!=6&&component!=13&&component!=19&&component!=46&&component!=48&&component!=49)return WR::unsupported;
        if(component==13||component==46){
            bool& present=component==13?observed.enchant_present:observed.stored_enchant_present;
            auto& list=component==13?observed.enchantments:observed.stored_enchantments;
            if(present)return WR::malformed;
            uint32_t count=0;if(!r.positive(count)||count>64)return WR::limit;present=true;list.reserve(count);
            for(uint32_t j=0;j<count;++j){uint32_t enchant=0,level=0;if(!r.positive(enchant)||!r.positive(level)||!level||level>255)return WR::malformed;list.push_back({enchant,level});}
            if(r.protocol==767){bool tooltip;if(!r.boolean(tooltip))return WR::unsupported;if(!tooltip)observed.unknown_removed=true;}
            std::sort(list.begin(),list.end(),[](auto a,auto b){return a.id<b.id;});
            for(size_t j=1;j<list.size();++j)if(list[j-1].id==list[j].id)return WR::malformed;
            continue;
        }
        // Exact 26.4.1 codec shapes confirmed in the locally verified client.
        // Consume display-only components, but preserve unhashable status.
        // Unsupported/malformed decorations cannot authorize inventory edits.
        if(component==0||component==6||component==9||component==11){
            uint32_t lines=1;
            if(component==11&&(!r.positive(lines)||lines>256))return WR::unsupported;
            if(component!=6)observed.unknown_removed=true;
            for(uint32_t line=0;line<lines;++line){
                if(r.p>=r.b.size())return WR::unsupported;
                const uint8_t root=r.b[r.p];
                if(component==0?root!=10:(root!=8&&root!=9&&root!=10))return WR::unsupported;
                std::string name,exact;const size_t start=r.p;
                if(!read_chat(r,name))return WR::unsupported;
                if(component==6&&literal_book_nbt(r.b,start,r.p,exact)&&exact.size()<=observed.custom_name.size()&&valid_chat_utf8(exact,50,true)){
                    observed.extra_component_flags|=1;observed.custom_name.fill(0);observed.custom_name_length=uint8_t(exact.size());
                    std::copy(exact.begin(),exact.end(),observed.custom_name.begin());
                }else{
                    observed.unknown_removed=true;
                    // Display the readable part of a styled name or item label.
                    // Never treat this display text as an exact component hash.
                    if((component==6||(component==9&&!seen[6]))&&!(observed.extra_component_flags&1)&&!name.empty()){
                        observed.custom_name.fill(0);bool partial=false;
                        const auto visible=book_display_text(name,observed.custom_name.size(),true,partial);
                        std::copy(visible.begin(),visible.end(),observed.custom_name.begin());
                        observed.custom_name_length=uint8_t(visible.size());
                    }
                }
            }
            continue;
        }
        if(component==10||component==12||component==17||component==18||component==20||component==21||component==35){
            bool flag=false;std::string text;
            if((component==10||component==35)&&!r.string(text,512))return WR::unsupported;
            if(component==12&&(!r.positive(value)||value>3))return WR::unsupported;
            if(component==21&&!r.boolean(flag))return WR::unsupported;
            if(component==18){
                // TooltipDisplay in 26.4.1 has TWO booleans, not one.
                if(!r.boolean(flag)||(r.protocol!=777&&!r.boolean(flag)))return WR::unsupported;
                uint32_t n=0;if(!r.positive(n)||n>256)return WR::unsupported;
                while(n--)if(!r.positive(value))return WR::unsupported;
            }
            if(component==17){
                for(unsigned group=0;group<4;++group){
                    uint32_t n=0;if(!r.positive(n)||n>256)return WR::unsupported;
                    for(uint32_t j=0;j<n;++j){
                        if(group==0){float f;if(!r.fp(f))return WR::unsupported;}
                        else if(group==1){if(!r.boolean(flag))return WR::unsupported;}
                        else if(group==2){if(!r.string(text,4096))return WR::unsupported;}
                        else if(!r.skip(4))return WR::unsupported;
                    }
                }
            }
            observed.unknown_removed=true;continue;
        }
        if(component==73){if(!read_resolvable_profile(r))return WR::unsupported;observed.unknown_removed=true;continue;}
        if(component==19){if(observed.extra_component_flags&2||!r.positive(value))return WR::malformed;observed.extra_component_flags|=2;observed.repair_cost=value;continue;}
        if(component==5&&(r.protocol==778||r.protocol==779)){
            bool can_sprint,vibrations;float speed;
            if(!r.boolean(can_sprint)||!r.boolean(vibrations)||!r.fp(speed)||speed<0||speed>1)return WR::unsupported;
            observed.use_effects_present=true;observed.use_effects_can_sprint=can_sprint;observed.use_effects_vibrations=vibrations;observed.use_effects_speed=speed;
            observed.use_effects_hash_known=use_effects_component_hash(can_sprint,vibrations,speed,observed.use_effects_hash);continue;
        }
        if(component==26){
            float seconds;bool group;std::string key;
            if(!r.fp(seconds)||seconds<=0||!r.boolean(group)||(group&&(!r.string(key,192)||!item_resource_key(key))))return WR::unsupported;
            observed.use_cooldown_present=true;observed.use_cooldown_seconds=seconds;observed.use_cooldown_group=std::move(key);
            observed.use_cooldown_hash_known=use_cooldown_component_hash(seconds,observed.use_cooldown_group,observed.use_cooldown_hash);continue;
        }
        if(component==48){uint64_t rgb;if(!r.be(rgb,4)||rgb>0xffffffu)return WR::malformed;observed.dyed_color_present=true;observed.dyed_color=uint32_t(rgb);if(r.protocol==767){bool tooltip;if(!r.boolean(tooltip))return WR::unsupported;if(!tooltip)observed.unknown_removed=true;}continue;}
        if(component==49){if(!r.positive(value))return WR::malformed;observed.map_present=true;observed.map_id=value;continue;}
        if(component==51){if(!r.positive(value)||value>1)return WR::malformed;observed.map_post_present=true;observed.map_post=uint8_t(value);continue;}
        if(component==57||component==58){
            auto status=read_book(r,component==58,observed);
            if(status!=WR::handled)return status;
            if(!retain_book_content&&observed.book){
                // Entity/particle/equipment and preview-only stacks do not
                // retain arbitrarily many page bodies. Exact component hash
                // remains known when valid, but content is explicitly partial.
                auto marker=std::make_shared<BookContent>();marker->written=observed.book->written;marker->truncated=true;
                observed.book=std::move(marker);
            }
            continue;
        }
        if(component==59){
            uint32_t material,pattern;if(!r.positive(material)||!material||!r.positive(pattern)||!pattern)return WR::unsupported;
            observed.trim_present=true;observed.trim_material=material-1;observed.trim_pattern=pattern-1;continue;
        }
        if(component==70&&(r.protocol==778||r.protocol==779)){
            auto target=std::make_shared<LodestoneTarget>();
            uint64_t packed=0;
            if(!r.boolean(target->target_known)||(target->target_known&&(!r.string(target->dimension,192)||!item_resource_key(target->dimension)||!r.be(packed,8)))||!r.boolean(target->tracked))return WR::unsupported;
            if(target->target_known){
                auto sign=[](uint64_t v,unsigned bits){return int32_t(v&(uint64_t(1)<<(bits-1)))?int32_t(v)-int32_t(uint64_t(1)<<bits):int32_t(v);};
                target->pos={sign(packed>>38,26),sign(packed&4095,12),sign((packed>>12)&0x3ffffff,26)};
            }
            observed.lodestone_hash_known=lodestone_component_hash(target->target_known,target->dimension,target->pos.x,target->pos.y,target->pos.z,target->tracked,observed.lodestone_hash);
            observed.lodestone=std::move(target);continue;
        }
        if(component==75){
            uint32_t n=0;if(!r.positive(n)||n>16)return WR::limit;
            observed.banner_present=true;observed.banner_layers.reserve(n);
            for(uint32_t j=0;j<n;++j){
                uint32_t holder,dye;if(!r.positive(holder)||!holder||!r.positive(dye)||dye>15)return WR::unsupported;
                observed.banner_layers.push_back({holder-1,uint8_t(dye)});
            }
            continue;
        }
        if(component==76){if(!r.positive(value)||value>15)return WR::malformed;observed.base_color_present=true;observed.base_color=uint8_t(value);continue;}
        if(component==54){
            if(r.protocol==767)return WR::unsupported; // separate old PotionContents codec pending
            if(observed.potion_present)return WR::malformed;
            bool present=false,color=false,name=false;uint32_t effects=0,potion=0;
            if(!r.boolean(present)||(present&&!r.positive(potion))||!r.boolean(color))return WR::unsupported;
            uint64_t raw_color=0;if(color&&!r.be(raw_color,4))return WR::malformed;
            if(!r.positive(effects)||effects>64)return WR::unsupported;
            for(uint32_t j=0;j<effects;++j){uint32_t effect;if(!r.registry(RegistryDomain::mob_effect,effect)||!skip_mob_effect_details(r,0))return WR::unsupported;}
            std::string custom_name;if(!r.boolean(name)||(name&&!r.string(custom_name,4096)))return WR::unsupported;
            observed.potion_present=true;observed.potion_base_present=present;observed.potion_id=potion;
            observed.potion_color_present=color;observed.potion_color=uint32_t(raw_color);observed.potion_simple=!effects&&!name;
            // Color-only and empty simple contents need no dynamic potion ID.
            if(observed.potion_simple&&!present)observed.potion_hash_known=simple_potion_contents_hash({},color,observed.potion_color,observed.potion_hash);
            continue;
        }
        if(component<1||component>4){
            if(!consume_observed_component779(r,component,*budget,depth))return WR::unsupported;
            // Precisely consumed and retained as observed item identity; no
            // claim of exact component hash or local prediction.
            observed.unknown_removed=true;continue;
        }
        uint8_t flag=uint8_t(1u<<(component-1));if(observed.component_flags&flag)return WR::malformed;
        observed.component_flags|=flag;
        if(component==4){if(r.protocol==767){bool tooltip;if(!r.boolean(tooltip))return WR::unsupported;if(!tooltip)observed.unknown_removed=true;}continue;} // modern Unit; old boolean tooltip
        if(!r.positive(value)||(component!=3&&value==0)||(component==1&&value>99))return WR::malformed;
        if(component==1)observed.max_stack_size=value;
        if(component==2)observed.max_damage=value;
        if(component==3)observed.damage=value;
    }
    bool book_removed=false;
    for(uint32_t i=0;i<removed;++i){uint32_t component;if(!r.registry(RegistryDomain::data_component_type,component))return WR::unsupported;
        if(component>=seen.size()||seen[component])return WR::malformed;
        seen[component]=true;
        if(component==57)book_removed=true;
        if(component==5&&(r.protocol==778||r.protocol==779)){observed.use_effects_removed=true;continue;}
        if(component>=1&&component<=4){uint8_t flag=uint8_t(1u<<(component-1));if((observed.component_flags|observed.removed_flags)&flag)return WR::malformed;observed.removed_flags|=flag;}else if(component==6||component==19){uint8_t flag=component==6?1:2;if((observed.extra_component_flags|observed.extra_removed_flags)&flag)return WR::malformed;observed.extra_removed_flags|=flag;}else observed.unknown_removed=true;
    }
    if((r.protocol==778||r.protocol==779)&&id==1396&&!observed.book&&!book_removed&&!observed.unknown_removed){
        // Exact official Items.WritableBook prototype: stacksTo1 and
        // WRITABLE_BOOK_CONTENT EMPTY. This is not an added component patch.
        static const std::shared_ptr<const BookContent> empty_book=[](){auto book=std::make_shared<BookContent>();book->editable=true;return book;}();
        observed.book=empty_book;observed.book_default_content=true;observed.book_hash_known=true;observed.book_hash=0xc574b4c8u;
    }
    if((observed.component_flags&6)==6&&observed.damage>observed.max_damage)return WR::malformed;
    item=observed;return WR::handled;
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
// Display-only component projection. Never process click/hover events, and
// leave read_chat's exact-item-name/hash path unchanged. NBT compound order
// is not semantic: append extras only after the root's literal/translation.
void append_notice(std::string& dst,const std::string& src){
    if(dst.size()<1024)dst.append(src,0,1024-dst.size());
}
// Server-provided actions are inert data until explicit UI confirmation.
// No implicit browser/clipboard operation, and no open_file/custom payload.
bool click_action(Reader& r,unsigned depth,unsigned& nodes,ChatAction779& action,bool& supported){
    if(depth>16||++nodes>2048)return false;
    std::string kind,command,url,value;bool valid=true;unsigned seen=0;
    for(;;){
        uint8_t t;if(!r.byte(t))return false;if(!t)break;
        std::string key;if(t>12||!r.nbt_string(key,256))return false;
        unsigned bit=key=="action"?1:key=="command"?2:key=="url"?4:key=="value"?8:0;
        if(t==8&&bit){
            if(++nodes>2048)return false;
            std::string v;if(!r.nbt_string(v,4096))return false;
            if(seen&bit)valid=false;
            seen|=bit;
            if(bit==1)kind=std::move(v);else if(bit==2)command=std::move(v);else if(bit==4)url=std::move(v);else value=std::move(v);
        }else {if(bit)valid=false;if(!skip_nbt(r,t,depth+1,nodes,nullptr))return false;}
    }
    supported=false;if(!valid)return true;
    if((kind=="run_command"||kind=="suggest_command")&&seen==3){
        Bytes test;if(kind=="run_command"&&!encode_chat_command779(command,test))return true;
        if(command.empty()||command.size()>256||!std::all_of(command.begin(),command.end(),[](unsigned char c){return c>=32&&c<=126;}))return true;
        action.kind=kind=="run_command"?ChatActionKind779::run_command:ChatActionKind779::suggest_command;action.value=std::move(command);
    }else if(kind=="open_url"&&seen==5){
        if(url.size()>1024||url.rfind("https://",0)!=0||url.size()==8||!std::all_of(url.begin(),url.end(),[](unsigned char c){return c>32&&c<=126;}))return true;
        // Display only; credentials, alternate schemes, and ambiguous backslashes excluded.
        const auto host=url.substr(8,url.find_first_of("/?#",8)-8);
        if(host.empty()||host.find('@')!=std::string::npos||url.find('\\')!=std::string::npos)return true;
        action.kind=ChatActionKind779::open_url;action.value=std::move(url);
    }else if(kind=="copy_to_clipboard"&&seen==9){
        if(value.empty()||value.size()>512||!std::all_of(value.begin(),value.end(),[](unsigned char c){return c>=32&&c<=126;}))return true;
        action.kind=ChatActionKind779::copy_text;action.value=std::move(value);
    }else return true;
    supported=true;return true;
}
bool notice_component(Reader& r,uint8_t type,unsigned depth,unsigned& nodes,std::string& out,std::vector<ChatAction779>* actions){
    if(depth>16||++nodes>2048)return false;
    if(type==8){std::string value;if(!r.nbt_string(value,4096))return false;
        append_notice(out,value);return true;}
    if(type==9){uint8_t subtype;uint64_t n;
        if(!r.byte(subtype)||subtype>12||!r.be(n,4)||n>1024||(subtype==0&&n))return false;
        for(uint64_t i=0;i<n;++i)if(!notice_component(r,subtype,depth+1,nodes,out,actions))return false;
        return true;
    }
    if(type!=10)return skip_nbt(r,type,depth,nodes,nullptr);
    std::string literal,extra,key_name,fallback,arguments,wrapped;
    bool literal_seen=false,click_seen=false,click_supported=false;ChatAction779 pending;
    for(;;){
        uint8_t child;if(!r.byte(child))return false;if(!child)break;
        std::string key;if(child>12||!r.nbt_string(key,256))return false;
        if(child==8&&(key=="text"||key=="translate"||key=="fallback")){
            if(++nodes>2048)return false;
            std::string value;if(!r.nbt_string(value,4096))return false;
            if(key=="text"){literal=std::move(value);literal_seen=true;}
            else if(key=="translate")key_name=std::move(value);
            else fallback=std::move(value);
        }else if(child==9&&(key=="extra"||key=="with")){
            if(!notice_component(r,child,depth+1,nodes,key=="extra"?extra:arguments,actions))return false;
        }else if(key=="click_event"&&child==10&&actions){
            ChatAction779 next;bool supported=false;
            if(!click_action(r,depth+1,nodes,next,supported))return false;
            if(click_seen)click_supported=false;
            else{pending=std::move(next);click_supported=supported;click_seen=true;}
        }else if(key.empty()){
            // Network NBT may wrap heterogeneous list entries in an empty key.
            if(!notice_component(r,child,depth+1,nodes,wrapped,actions))return false;
        }else if(!skip_nbt(r,child,depth+1,nodes,nullptr))return false;
    }
    if(literal_seen)append_notice(out,literal);
    else if(!key_name.empty()){
        // No local language table is assumed. Preserve readable server fallback
        // or key, plus arguments, rather than inventing translated content.
        append_notice(out,fallback.empty()?key_name:fallback);
        if(!arguments.empty()){append_notice(out," ");append_notice(out,arguments);}
    }else append_notice(out,wrapped);
    if(actions&&click_supported&&actions->size()<8){
        pending.label=literal_seen?literal:!fallback.empty()?fallback:!key_name.empty()?key_name:wrapped;
        if(pending.label.empty())pending.label=pending.value;
        if(pending.label.size()>128)pending.label.resize(128);
        for(char& c:pending.label)if(static_cast<unsigned char>(c)<32||static_cast<unsigned char>(c)==127)c=' ';
        actions->push_back(std::move(pending));
    }
    append_notice(out,extra);return true;
}
bool read_notice(Reader& r,std::string& out,std::vector<ChatAction779>* actions=nullptr){
    const auto start=r.p;
    uint8_t root;unsigned nodes=0;
    return r.byte(root)&&(root==8||root==9||root==10)&&notice_component(r,root,0,nodes,out,actions)&&r.p-start<=65536;
}
}
bool decode_plain_notice779(const Bytes& data,size_t& pos,std::string& out){
    if(pos>=data.size())return false;
    Reader r{data,pos};std::string value;if(!read_notice(r,value,nullptr))return false;
    bool truncated=false;out=book_display_text(value,1024,true,truncated);pos=r.p;return true;
}
namespace {
bool particle_options(Reader& r,ParticleOptions779& o){
    if(!r.registry(RegistryDomain::particle_type,o.type)||o.type>127)return false;
    uint64_t raw;
    switch(o.type){
    case 1:case 2:case 37:case 121:case 125:
        o.block_state_known=r.registry(RegistryDomain::block_state,o.block_state);return o.block_state_known;
    case 21:case 22:
        if(r.protocol==767)return false;
        if(!r.be(raw,4))return false;
        o.color_known=true;o.color=uint32_t(raw);
        if(o.type==22){if(!r.be(raw,4))return false;o.color_to_known=true;o.color_to=uint32_t(raw);}
        o.scale_known=r.fp(o.scale)&&o.scale>=0&&o.scale<=16;return o.scale_known;
    case 28:case 47:case 53:
        if(r.protocol==767)return false;
        if(!r.be(raw,4))return false;
        o.color_known=true;o.color=uint32_t(raw);return true;
    case 58:
        o.item_known=read_slot(r,o.item,false,false)==WR::handled;return o.item_known;
    // Complex version-specific option codecs not yet supported; never skip
    // unknown-length data or guess a simpler payload for one of these IDs.
    case 7:case 8:case 9:case 10:case 15:case 23:case 49:case 57:case 59:case 60:
    case 83:case 84:case 115:case 118:case 119:return false;
    default:return true; // independently matched SimpleParticleType entries
    }
}
bool read_uuid(Reader& r,PlayerUuid779& uuid){if(r.b.size()-r.p<uuid.size())return false;std::copy_n(r.b.begin()+r.p,uuid.size(),uuid.begin());return r.skip(uuid.size());}
bool read_blob(Reader& r,std::vector<uint8_t>& out,size_t cap){
    uint32_t n;if(!r.positive(n)||n>cap||n>r.b.size()-r.p)return false;out.assign(r.b.begin()+r.p,r.b.begin()+r.p+n);return r.skip(n);
}
bool read_optional_notice(Reader& r,std::string& out){bool present=false;out.clear();return r.boolean(present)&&(!present||read_notice(r,out));}
bool read_number_format(Reader& r,ScoreNumber779& f){
    bool present=false;uint32_t type;f={};if(!r.boolean(present))return false;if(!present)return true;
    if(!r.positive(type)||type>2)return false;
    f.kind=uint8_t(type+1);
    if(type==0)return true;
    if(type==2)return read_notice(r,f.fixed);
    // Styled number: consume the style component's network NBT without retaining formatting.
    uint8_t root;unsigned nodes=0;return r.byte(root)&&root>0&&root<=12&&skip_nbt(r,root,0,nodes,nullptr);
}
std::string safe_console(std::string s,size_t cap=38){
    for(auto& c:s)if(uint8_t(c)<32||uint8_t(c)==127)c=' ';
    if(s.size()>cap)s.resize(cap);
    return s;
}
}
const TeamInfo779* MultiplayerInfo779::team_for(const std::string& member)const{
    for(const auto& team:teams)if(team.second.members.count(member))return &team.second;
    return nullptr;
}
std::string MultiplayerInfo779::decorate_name(const std::string& member)const{
    const auto* team=team_for(member);
    return team?(team->prefix+member+team->suffix).substr(0,256):member.substr(0,256);
}
std::string MultiplayerInfo779::sidebar_for(const std::string& viewer)const{
    const auto* team=team_for(viewer);if(team&&team->color>=0&&team->color<16){
        const auto& colored=displays[size_t(3+team->color)];if(!colored.empty()&&objectives.count(colored))return colored;
    }return displays[1];
}
bool MultiplayerInfo779::name_tag_visible(const std::string& member,const std::string& viewer)const{
    const auto* team=team_for(member);if(!team)return true;
    const bool own=team->members.count(viewer)!=0;
    switch(team->name_tag_visibility){case 0:return true;case 1:return false;case 2:return own;case 3:return !own;default:return false;}
}
std::string MultiplayerInfo779::console(unsigned tab,size_t& offset,std::string_view local_member)const{
    std::vector<std::string> lines;
    auto add=[&](const std::string& s){lines.push_back(safe_console(s));};
    if(tab==0){
        add("Players online: "+std::to_string(listed()));
        if(!tab_header.empty())add(tab_header);
        std::vector<const PlayerInfo779*> sorted;
        for(auto& p:players)if(p.second.listed)sorted.push_back(&p.second);
        std::sort(sorted.begin(),sorted.end(),[](auto a,auto b){return a->list_order!=b->list_order?a->list_order>b->list_order:a->name<b->name;});
        for(auto* p:sorted)add((p->display_name.empty()?decorate_name(p->name):p->display_name)+"  "+std::to_string(p->latency)+"ms");
        if(!tab_footer.empty())add(tab_footer);
    }else if(tab==1){
        const auto it=objectives.find(local_member.empty()?displays[1]:sidebar_for(std::string(local_member)));if(it==objectives.end())add("No sidebar objective");
        else{
            add(it->second.title);
            std::vector<std::pair<std::string,ScoreLine779>> sorted;
            for(auto& p:it->second.scores)if(p.first.empty()||p.first[0]!='#')sorted.push_back(p);
            std::sort(sorted.begin(),sorted.end(),[](const auto& a,const auto& b){return a.second.score!=b.second.score?a.second.score>b.second.score:a.first<b.first;});
            for(auto& p:sorted){const auto& v=p.second;const auto& f=v.format.kind?v.format:it->second.format;
                const auto num=f.kind==1?"":f.kind==3?f.fixed:std::to_string(v.score);
                add((v.display.empty()?decorate_name(p.first):v.display)+"  "+num);}
        }
    }else{
        add("Boss bars: "+std::to_string(bosses.size()));
        for(auto& p:bosses){
            add(p.second.title);
            const auto fill=unsigned(std::clamp(p.second.progress,0.f,1.f)*24+.5f);
            add("["+std::string(fill,'=')+std::string(24-fill,'-')+"] "+std::to_string(unsigned(p.second.progress*100))+"%");
        }
    }
    const size_t page=21;offset=std::min(offset,lines.size()>page?lines.size()-page:0);
    std::string out="SERVER INFO\n[Players]    [Scores]    [Boss bars]\n\n";
    for(size_t i=offset;i<std::min(lines.size(),offset+page);++i)out+=lines[i]+"\n";
    for(size_t i=std::min(lines.size(),offset+page);i<offset+page;++i)out+="\n";
    out+="\n[Up]         [Down]      [Close]\n";return out;
}
bool player_chat_signature779(const Bytes& data,ChatSignature779& sig,bool& present){
    Reader r{data};uint32_t n;
    if(!r.positive(n)||!r.skip(16)||!r.positive(n)||!r.boolean(present))return false;
    if(!present)return true;
    if(data.size()-r.p<sig.size())return false;
    std::copy_n(data.begin()+r.p,sig.size(),sig.begin());return true;
}
bool encode_suggestion_request779(uint32_t id,const std::string& input,Bytes& out){
    if(!id||id>INT32_MAX||!valid_chat_utf8(input)||input[0]!='/')return false;
    Bytes b;put_var(b,id);if(!put_string(b,input,chat_max_bytes))return false;out.swap(b);return true;
}
bool decode_suggestions779(const Bytes& data,CommandSuggestions779& out){
    Reader r{data};CommandSuggestions779 next;uint32_t count;
    if(data.size()>256*1024||!r.positive(next.id)||!r.positive(next.start)||!r.positive(next.length)||
       next.start>256||next.length>256||!r.positive(count)||count>4096)return false;
    for(uint32_t i=0;i<count;++i){
        std::string text,tooltip;bool present=false;
        if(!r.string(text,1024)||!r.boolean(present)||(present&&!read_notice(r,tooltip)))return false;
        if(i<128&&valid_chat_utf8(text,chat_max_units,true))
            next.choices.push_back(std::move(text));
    }
    if(!r.end())return false;
    out=std::move(next);return true;
}
bool apply_suggestion779(const std::string& input,const CommandSuggestions779& s,size_t choice,std::string& out){
    if(choice>=s.choices.size()||!valid_chat_utf8(input)||input[0]!='/'||s.start<1||s.start>chat_max_units||s.length>chat_max_units-s.start)return false;
    size_t begin=0,end=0;if(!chat_utf16_offset(input,s.start,begin)||!chat_utf16_offset(input,s.start+s.length,end))return false;
    std::string next=input;next.replace(begin,end-begin,s.choices[choice]);
    if(!valid_chat_utf8(next))return false;
    out=std::move(next);return true;
}
bool CommandTree779::decode(const Bytes& data,uint32_t protocol){
    Reader r{data,0,nullptr,protocol};uint32_t count=0;if(!r.positive(count)||!count||count>4096||data.size()>1024*1024)return false;
    CommandTree779 next;next.nodes.resize(count);size_t edges=0,names=0;
    for(auto& n:next.nodes){
        uint32_t children=0;if(!r.byte(n.flags)||(n.flags&0xc0)||(n.flags&3)==3||!r.positive(children)||children>4096||(edges+=children)>32768)return false;
        n.children.reserve(children);
        for(uint32_t i=0,v;i<children;++i){if(!r.positive(v)||v>=count)return false;n.children.push_back(v);}
        if(n.flags&8){if(!r.positive(n.redirect)||n.redirect>=count)return false;}
        if(n.flags&3){
            if(!r.string(n.name,256)||n.name.empty()||(names+=n.name.size())>256*1024)return false;
        }
        if((n.flags&3)==2){
            uint32_t raw_argument;if(!r.positive(raw_argument))return false;
            uint8_t flags=0;uint32_t ordinal=0;std::string property;
            if(protocol==767||protocol==777){
                // Old Brigadier primitive IDs and ResourceKey arguments are
                // semantic aliases, with distinct old serializer properties.
                switch(raw_argument){
                case 0:n.argument=4;break;case 1:n.argument=15;break;case 2:n.argument=11;break;
                case 3:n.argument=24;break;case 4:n.argument=29;break;
                case 5:if(!r.positive(ordinal)||ordinal>2)return false;n.argument=ordinal==0?62:ordinal==1?42:20;break;
                default:
                    if(protocol==767&&raw_argument==16){n.argument=55;break;} // historical ColorArgument
                    if((protocol==767&&raw_argument==44)||(protocol==777&&raw_argument==45)){n.argument=45;break;}
                    if((protocol==767&&raw_argument==46)||(protocol==777&&raw_argument==47)){n.argument=43;break;}
                    if(!canonical_registry_id(protocol,RegistryDomain::command_argument_type,raw_argument,n.argument))return false;
                    break;
                }
            }else n.argument=raw_argument;
            if(n.argument>62)return false;
            // Direct registry ordinal, official 26.4/26.4.1 matching reports.
            switch(n.argument){
            case 7:case 8:case 30:case 31:case 32:case 50: // context-key-set registry
                if(protocol!=767&&protocol!=777&&!r.positive(ordinal))return false;
                break;
            case 11:case 15:case 24:case 29:case 58:{ // numeric min/max flag+fixed width values
                if((protocol==767||protocol==777)&&n.argument==58){if(!r.skip(4))return false;break;}
                if(!r.byte(flags)||flags>3)return false;
                size_t width=n.argument==11||n.argument==29?8:4;
                if((flags&1)&&!r.skip(width))return false;
                if((flags&2)&&!r.skip(width))return false;
                break;}
            case 12:if(!r.byte(flags)||flags>3)return false;break;
            case 41:{ // regex text and trusted optional display component
                bool optional=false;if(!r.string(property,4096)||!r.boolean(optional))return false;
                if(optional){std::string notice;if(!read_notice(r,notice))return false;}
                break;}
            case 43:case 45:case 46:
                if(!r.string(property,512)||property.empty())return false;
                break;
            case 48:case 60:case 61:
                if(((protocol!=767&&protocol!=777)||n.argument==48)&&(!r.byte(flags)||flags>1))return false;
                break;
            default:break; // all remaining official argument serializers are singleton, zero data
            }
            if(n.flags&16){
                if(protocol==767||protocol==777){if(!r.string(property,512)||property.empty())return false;}
                else{
                    if(!r.positive(ordinal)||ordinal>4)return false;
                    if(ordinal==4){uint32_t options;if(!r.positive(options)||options>1024)return false;
                        for(uint32_t i=0;i<options;++i)if(!r.string(property,1024))return false;}
                }
            }
        }else if(n.flags&16)return false;
    }
    if(!r.positive(next.root)||next.root>=count||(next.nodes[next.root].flags&3)||!r.end())return false;
    // All child edges must point to literal / argument; redirects may target root.
    for(const auto& n:next.nodes)for(auto child:n.children)if(!(next.nodes[child].flags&3))return false;
    *this=std::move(next);return true;
}
CommandSignPlan779 CommandTree779::plan(std::string_view command)const{
    CommandSignPlan779 unknown;
    if(nodes.empty()||root>=nodes.size()||command.size()<2||!valid_chat_utf8(command)||command[0]!='/')return unknown;
    command.remove_prefix(1);
    // Keep Brigadier literal matching exact. An ambiguous parse never signs.
    auto skip_space=[&](size_t p){while(p<command.size()&&command[p]==' ')++p;return p;};
    auto token_end=[&](size_t p){while(p<command.size()&&command[p]!=' ')++p;return p;};
    // Selector arguments may contain spaces in quoted SNBT/options. Locate
    // the exact argument boundary without interpreting options, evaluating
    // selectors or deciding permission; only the real server does that.
    auto selector_end=[&](size_t p)->size_t{
        if(command[p]!='@'||p+1>=command.size()||std::string_view("paresn").find(command[p+1])==std::string_view::npos)return p;
        size_t at=p+2;if(at==command.size()||command[at]==' ')return at;
        if(command[at]!='[')return p;
        std::array<char,16> expected{};size_t depth=1;expected[0]=']';++at;
        char quote=0;bool escaped=false;
        while(at<command.size()){
            char c=command[at++];
            if(quote){
                if(escaped){escaped=false;continue;}
                if(c=='\\'){escaped=true;continue;}
                if(c==quote)quote=0;
                continue;
            }
            if(c=='"'||c=='\''){quote=c;continue;}
            if(c=='['||c=='{'){if(depth>=expected.size())return p;expected[depth++]=c=='['?']':'}';continue;}
            if(c==']'||c=='}'){
                if(!depth||expected[depth-1]!=c)return p;
                if(--depth==0)return at==command.size()||command[at]==' '?at:p;
            }
        }
        return p;
    };
    const auto root_end=token_end(0);
    uint32_t first=UINT32_MAX;
    for(auto id:nodes[root].children){const auto& n=nodes[id];if((n.flags&3)==1&&command.substr(0,root_end)==n.name){if(first!=UINT32_MAX)return unknown;first=id;}}
    if(first==UINT32_MAX)return unknown;
    // An observed branch with a signable argument must not silently fall
    // through to the unsigned packet if local parsing cannot determine it.
    std::vector<uint32_t> pending{first};std::vector<uint8_t> visited(nodes.size());bool signable=false;
    for(size_t budget=0;!pending.empty()&&budget<32768;++budget){
        auto id=pending.back();pending.pop_back();if(visited[id])continue;visited[id]=1;
        const auto& n=nodes[id];if(n.argument==33){signable=true;break;}
        if(n.redirect!=UINT32_MAX)pending.push_back(n.redirect);
        pending.insert(pending.end(),n.children.begin(),n.children.end());
    }
    if(!signable)return {CommandSignState779::unsigned_command,{},{}};
    size_t steps=0;std::vector<CommandSignPlan779> results;
    std::function<void(uint32_t,size_t,unsigned)> descend;
    descend=[&](uint32_t id,size_t p,unsigned depth){
        if(depth>32||++steps>4096||results.size()>8)return;
        const auto& n=nodes[id];p=skip_space(p);
        if(p==command.size()){if(n.flags&4)results.push_back({CommandSignState779::unsigned_command,{},{}});return;}
        if(n.redirect!=UINT32_MAX){descend(n.redirect,p,depth+1);return;}
        const auto end=token_end(p);
        bool literal=false;
        for(auto child:n.children){const auto& c=nodes[child];if((c.flags&3)==1&&command.substr(p,end-p)==c.name){
            literal=true;descend(child,end,depth+1);
        }}
        if(literal)return;
        for(auto child:n.children){
            const auto& c=nodes[child];if((c.flags&3)!=2)continue;
            if(c.argument==33){
                // MessageArgument is the raw remainder (the server resolves
                // selectors after signature verification). Exact single-space
                // separation only; do not guess Brigadier's whitespace range.
                if((c.flags&4)&&c.name.size()<=16&&p>0&&command[p-1]==' '&&(p<2||command[p-2]!=' '))results.push_back({CommandSignState779::signed_argument,c.name,std::string(command.substr(p))});
                continue;
            }
            if((c.argument==12||c.argument==18||c.argument==48)&&command[p]=='@'){
                const size_t selected=selector_end(p);if(selected>p)descend(child,selected,depth+1);
                continue; // malformed selector cannot become a guessed token
            }
            // Conservatively support only simple single-token recipient/name
            // and other plain bounded arguments. More complex grammars require
            // server suggestions or a future exact parser, not guessed offsets.
            bool simple=false;
            switch(c.argument){case 4:case 10:case 12:case 18:case 19:case 26:case 37:case 44:case 48:case 54:case 55:case 59:case 62:simple=true;break;default:break;}
            if(simple&&end>p&&std::all_of(command.begin()+p,command.begin()+end,[](unsigned char v){return v>32&&v<=126&&v!='['&&v!=']'&&v!='{'&&v!='}'&&v!='"'&&v!='\\';}))descend(child,end,depth+1);
        }
    };
    descend(first,root_end,0);
    if(steps>4096||results.empty()||results.size()>8)return {CommandSignState779::unsupported,{},{}};
    for(size_t i=1;i<results.size();++i)if(results[i].state!=results[0].state||results[i].name!=results[0].name||results[i].value!=results[0].value)return {CommandSignState779::unsupported,{},{}};
    return results[0];
}
bool encode_chat_command779(const std::string& message,Bytes& payload){
    // Ordinary unsigned command packet, not a signed chat substitute.
    // The server retains command permission and signature enforcement.
    if(message.size()<2||!valid_chat_utf8(message)||message[0]!='/'||message[1]=='/')return false;
    if(message[1]==' ')return false;
    Bytes out;if(!put_string(out,message.substr(1),chat_max_bytes))return false;
    payload.swap(out);return true;
}
bool encode_owner_local_chat779(const std::string& message,uint64_t epoch_ms,uint64_t salt,Bytes& payload){
    // Same exact safe UTF-8 bounds in private neutral fixture transport.
    // Timestamp and salt supplied by caller; no invented signing context.
    if(!valid_chat_utf8(message)||message[0]=='/'||!epoch_ms||epoch_ms>INT64_MAX)return false;
    Bytes out;put_var(out,uint32_t(message.size()));out.insert(out.end(),message.begin(),message.end());
    put_be(out,epoch_ms,8);put_be(out,salt,8);
    out.push_back(0); // absent optional signature (legitimate local server only)
    put_var(out,0); // exact empty LastSeen offset
    out.insert(out.end(),{0,0,0,1}); // empty 20-bit bitmap; actual empty checksum1
    payload.swap(out);return true;
}
bool encode_gameplay779(const GameplayEvent&e,uint32_t&id,Bytes&payload,uint32_t protocol,RegistryMappingView mapping){
    mapping.protocol=protocol;
    if(protocol!=767&&protocol!=774&&protocol!=777&&protocol!=778&&protocol!=779)return false;
    if(e.kind==EventKind::click_slot&&(e.state<0||e.state>32767||(protocol==767&&(e.container<0||e.container>127))))return false;
    const auto hashed=[&](Bytes& bytes,const ItemStack& item){return protocol==767?raw_stack_767(bytes,item,mapping):hash_stack_wire(bytes,item,protocol);};
    Bytes out;uint32_t packet=0;
    switch(e.kind){
    case EventKind::select_slot:
        if(e.value<0||e.value>=9)return false;
        packet=sb_held;put_be(out,uint32_t(e.value),2);break;
    case EventKind::dig_start:case EventKind::dig_cancel:case EventKind::dig_finish:
        if(!e.hit.hit||uint8_t(e.hit.face)>5||e.sequence<0)return false;
        packet=sb_action;put_var(out,e.kind==EventKind::dig_start?0:e.kind==EventKind::dig_cancel?(protocol==767?1:2):(protocol==767?2:3));
        if(!block_position(out,e.hit.block))return false;
        out.push_back(uint8_t(e.hit.face));put_var(out,uint32_t(e.sequence));break;
    case EventKind::drop_selected:
        if(e.value!=0&&e.value!=1)return false;
        // These are non-block actions, not block prediction sequences.
        packet=sb_action;put_var(out,e.value?(protocol==767?3:4):(protocol==767?4:5));put_be(out,0,8);out.push_back(0);put_var(out,0);break;
    case EventKind::use_item:
        if(e.value<0||e.value>1||e.sequence<0)return false;
        packet=sb_use_item;put_var(out,uint32_t(e.value));put_var(out,uint32_t(e.sequence));
        if(!put_float(out,e.player.yaw)||!put_float(out,e.player.pitch))return false;
        break;
    case EventKind::release_item:
        packet=sb_action;put_var(out,protocol==767?5:6);put_be(out,0,8);out.push_back(0);put_var(out,0);break;
    case EventKind::interact_entity:
        if(e.value<0||e.button<0||e.button>1||e.mode<0||e.mode>1||std::abs(e.entity_offset.x)>4||std::abs(e.entity_offset.y)>4||std::abs(e.entity_offset.z)>4)return false;
        packet=sb_interact;put_var(out,uint32_t(e.value));
        if(protocol==767||protocol==774){
            put_var(out,2); // legacy INTERACT_AT, exact float XYZ then hand
            if(!put_float(out,float(e.entity_offset.x))||!put_float(out,float(e.entity_offset.y))||!put_float(out,float(e.entity_offset.z)))return false;
            put_var(out,uint32_t(e.button));
        }else{put_var(out,uint32_t(e.button));if(!put_lpvec(out,e.entity_offset))return false;}
        out.push_back(uint8_t(e.mode));break;
    case EventKind::use_block:{
        if(!e.hit.hit||uint8_t(e.hit.face)>5||e.sequence<0||(e.value!=0&&e.value!=1))return false;
        packet=sb_use_block;put_var(out,uint32_t(e.value));
        if(!block_position(out,e.hit.block))return false;
        put_var(out,uint8_t(e.hit.face));
        double x=e.hit.point.x-e.hit.block.x,y=e.hit.point.y-e.hit.block.y,z=e.hit.point.z-e.hit.block.z;
        // Actual server checks each hit coordinate against block center with
        // abs(delta)<1.0000001; normal outline geometry can protrude outside
        // [0,1] (lectern top, fences). Preserve the legitimate ray hit as-is.
        const auto legal=[](double v){return std::isfinite(v)&&std::abs(v-.5)<=1.0;};
        if(!legal(x)||!legal(y)||!legal(z))return false;
        // Exact float relative coordinates, no projection/clamp of actual hit.
        if(!put_float(out,float(x))||!put_float(out,float(y))||!put_float(out,float(z)))return false;
        out.push_back(e.hit.inside?1:0);if(protocol!=767)out.push_back(0);put_var(out,uint32_t(e.sequence));break;}
    case EventKind::attack_entity:
        if(e.value<0)return false;
        if(protocol==767||protocol==774){packet=sb_interact;put_var(out,uint32_t(e.value));put_var(out,1);out.push_back(e.player.crouching?1:0);}
        else{packet=sb_attack;put_var(out,uint32_t(e.value));}break;
    case EventKind::punch: packet=sb_punch;if(protocol==767||protocol==774)put_var(out,0);break; // legacy main-hand swing
    case EventKind::respawn: packet=sb_client_command;put_var(out,0);break; // PERFORM_RESPAWN
    case EventKind::close_container:
        if(e.container<0)return false;
        packet=sb_close;put_var(out,uint32_t(e.container));break;
    case EventKind::select_trade:
        if(e.container<=0||e.value<0||e.value>=256)return false;
        packet=sb_trade;put_var(out,uint32_t(e.value));break;
    case EventKind::edit_book:{
        const auto& item=e.slot_item;
        if((protocol!=778&&protocol!=779)||(e.slot!=40&&(e.slot<0||e.slot>8))||e.mode<0||e.mode>1||bool(e.mode)!=!e.text.empty()||
           item.item!=1396||item.count!=1||!item.hashable()||!item.book||!item.book_hash_known||item.book->written||!item.book->editable||item.book->truncated||
           !valid_book_edit(e.book_pages,e.text))return false;
        packet=24;put_var(out,uint32_t(e.slot));put_var(out,uint32_t(e.book_pages.size()));
        for(const auto& page:e.book_pages)if(!put_string(out,page,3072))return false;
        out.push_back(e.mode?1:0);if(e.mode&&!put_string(out,e.text,96))return false;break;}
    case EventKind::anvil_rename:
        if(e.container<=0||!valid_chat_utf8(e.text,50,true))return false;
        packet=sb_rename;if(!put_string(out,e.text,150))return false;break;
    case EventKind::menu_button:
        if(e.container<=0||e.value<0)return false;
        packet=sb_button;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.value));break;
    case EventKind::vehicle_move:{
        const auto& p=e.player;
        if((protocol!=778&&protocol!=779)||e.value<0||e.button<0||e.button>1||e.mode<0||e.mode>1||p.on_ground||
           !std::isfinite(p.position.x)||!std::isfinite(p.position.y)||!std::isfinite(p.position.z)||
           std::abs(p.position.x)>border||std::abs(p.position.z)>border||std::abs(p.position.y)>4096||
           !std::isfinite(p.yaw)||!std::isfinite(p.pitch)||std::abs(p.pitch)>90)return false;
        packet=34;for(double coordinate:{p.position.x,p.position.y,p.position.z}){uint64_t raw;std::memcpy(&raw,&coordinate,8);put_be(out,raw,8);}
        if(!put_float(out,p.yaw)||!put_float(out,p.pitch))return false;
        out.push_back(0);break;}
    case EventKind::place_recipe:
        if((protocol!=778&&protocol!=779)||e.container<0||e.value<0||e.mode<0||e.mode>1)return false;
        packet=39;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.value));out.push_back(uint8_t(e.mode));break;
    case EventKind::beacon_effect:{
        if(e.container<=0||e.state<0||!e.beacon_menu||!e.beacon_input_verified||
           e.slot_item.count!=1||!e.slot_item.hashable()||
           (e.value!=0&&e.value!=2&&e.value!=4&&e.value!=7&&e.value!=10)||
           (e.button!=-1&&e.button!=e.value&&e.button!=9))return false;
        uint32_t primary,secondary;
        if(!mapping.outbound(RegistryDomain::mob_effect,uint32_t(e.value),primary))return false;
        packet=53;out.push_back(1);put_var(out,primary);
        out.push_back(e.button>=0?1:0);
        if(e.button>=0){if(!mapping.outbound(RegistryDomain::mob_effect,uint32_t(e.button),secondary))return false;put_var(out,secondary);}
        break;}
    case EventKind::flight_mode:
        if(e.value<0||e.value>1)return false;
        packet=40;out.push_back(e.value?2:0);break;
    case EventKind::creative_set_slot:{
        const auto& item=e.slot_item;
        if(e.slot<5||e.slot>45||item.count<0||item.count>99||!item.complete||!item.hashable()||
           (item.count>0?(!item.item||item.item>INT32_MAX||((protocol!=767||!mapping.remapped(RegistryDomain::item))&&item.item>1685)):item.item!=0))return false;
        packet=57;put_be(out,uint32_t(e.slot),2);put_var(out,uint32_t(item.count));
        if(item.count){uint32_t wire_item;if(!mapping.outbound(RegistryDomain::item,item.item,wire_item))return false;put_var(out,wire_item);put_var(out,0);put_var(out,0);}
        break;}
    case EventKind::click_slot:{
        ItemStack slot_after{},cursor_after{};
        if(e.server_directed_click){
            // Deliberate server-authoritative click: no changed-slot map.
            // Mode0 may include an explicitly incomplete *observed prior*
            // cursor hint, never a fabricated post-click component hash.
            const size_t count=drag_menu_slot_count(e);
            if((protocol!=767&&protocol!=778&&protocol!=779)||!count||e.state<0||e.slot<0||size_t(e.slot)>=count)return false;
            if(e.mode==0){
                if(!e.server_directed_cursor_hint||(e.button!=0&&e.button!=1))return false;
                if(e.server_directed_result_take){
                    const bool recognized=(e.slot==0&&(e.container==0||e.crafting_table_menu))||
                      (e.slot==2&&(e.furnace_menu||e.merchant_menu||e.anvil_menu||e.grindstone_menu||e.cartography_menu))||
                      (e.slot==3&&(e.smith_menu||e.loom_menu))||(e.slot==1&&e.stonecut_menu);
                    if(!recognized||e.button||e.carried.count||e.carried.item||!e.carried.hashable()||e.slot_item.count<=0||!e.slot_item.item)return false;
                    // Legacy carries a complete raw stack, not a component hash.
                    // Only take a result whose observed stack can actually be put
                    // back through the ordinary legacy encoder; do not trap cursor.
                    if(protocol==767){Bytes check;if(!raw_stack_767(check,e.slot_item,mapping))return false;}
                }else{
                if(protocol==767)return false; // unknown prior cursor has no hashed hint representation
                const bool player_area=e.container==0?e.slot>=9&&e.slot<=45:(count>=36&&size_t(e.slot)>=count-36);
                if(!player_area&&!ordinary_storage_size(e.generic_chest_slots))return false;
                if(e.carried.count){
                    if(e.carried.count<1||e.carried.count>65535||!e.carried.item||e.carried.hashable()||
                       e.slot_item.count||e.slot_item.item||!e.slot_item.hashable()||(e.shulker_menu&&size_t(e.slot)<e.generic_chest_slots))return false;
                }else if(e.carried.item||!e.carried.hashable()||e.slot_item.count<=0||!e.slot_item.item||e.slot_item.hashable())return false;
                }
            }else{
                if(e.server_directed_result_take||e.server_directed_cursor_hint||e.carried.count||e.carried.item||!e.carried.hashable())return false;
                if(e.mode==1){if(e.button||!e.slot_item.count)return false;}
                else if(e.mode==2){if(e.button<0||(e.button>8&&!(e.container==0&&e.button==40)))return false;}
                else if(e.mode==4){if((e.button!=0&&e.button!=1)||!e.slot_item.count)return false;}
                else return false;
            }
            packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,uint32_t(e.slot),2);
            out.push_back(uint8_t(e.button));put_var(out,uint32_t(e.mode));put_var(out,0);
            if(e.mode==0&&e.carried.count){
                uint32_t wire_item;if(!mapping.outbound(RegistryDomain::item,e.carried.item,wire_item))return false;
                out.push_back(1);put_var(out,wire_item);put_var(out,uint32_t(e.carried.count));put_var(out,0);put_var(out,0);
            }else if(!hashed(out,e.carried))return false;
            break;
        }
        if(e.mode==5){
            if(e.container<0||e.state<0||!e.carried.hashable()||!e.carried.count||!drag_menu_slot_count(e))return false;
            const bool start=e.button==0||e.button==4,add=e.button==1||e.button==5,end=e.button==2||e.button==6;
            if(!start&&!add&&!end)return false;
            if((start||end)&&e.slot!=-999)return false;
            if(add&&(e.slot<0||!drag_target_slot_allowed(e,size_t(e.slot))))return false;
            std::vector<SlotChange> changes;cursor_after=e.carried;if(end&&!predict_drag_end(e,changes,cursor_after))return false;
            packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,uint32_t(e.slot),2);out.push_back(uint8_t(e.button));put_var(out,5);put_var(out,uint32_t(changes.size()));
            for(auto& c:changes){put_be(out,c.slot,2);if(!hashed(out,c.after))return false;}
            if(!hashed(out,cursor_after))return false;
            break;
        }
        if(e.mode==6){
            std::vector<SlotChange> changes;if(!predict_pickup_all(e,changes,cursor_after))return false;
            packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,uint32_t(e.slot),2);
            out.push_back(uint8_t(e.button));put_var(out,6);put_var(out,uint32_t(changes.size()));
            for(const auto& c:changes){put_be(out,c.slot,2);if(!hashed(out,c.after))return false;}
            if(!hashed(out,cursor_after))return false;
            break;
        }
        if(e.mode==1&&e.slot==0&&(e.container==0||e.crafting_table_menu)){
            std::vector<SlotChange> changes;if(!predict_craft_quick_take(e,changes))return false;
            packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,0,2);
            out.push_back(uint8_t(e.button));put_var(out,1);put_var(out,uint32_t(changes.size()));
            for(const auto& c:changes){put_be(out,c.slot,2);if(!hashed(out,c.after))return false;}
            if(!hashed(out,e.carried))return false;
            break;
        }
        if(e.loom_menu&&e.slot==3){
            if(!predict_loom_take(e,cursor_after))return false;
            const bool stays=loom_result_stays(e);
            packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,3,2);
            out.push_back(0);put_var(out,0);put_var(out,stays?2:3);
            for(unsigned i=0;i<2;++i){put_be(out,i,2);if(!hashed(out,craft_input_after(e.craft_grid[i])))return false;}
            if(!stays){put_be(out,3,2);if(!hashed(out,ItemStack{}))return false;}
            if(!hashed(out,cursor_after))return false;
            break;
        }
        if(e.cartography_menu&&e.slot==2){
            if(!predict_cartography_take(e,cursor_after))return false;
            packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,2,2);
            out.push_back(0);put_var(out,0);put_var(out,3);
            put_be(out,0,2);if(!hashed(out,ItemStack{}))return false;
            put_be(out,1,2);if(!hashed(out,craft_input_after(e.craft_grid[1])))return false;
            put_be(out,2,2);if(!hashed(out,ItemStack{})||!hashed(out,cursor_after))return false;
            break;
        }
        if(e.grindstone_menu&&e.slot==2){
            if(!predict_grindstone_take(e,cursor_after))return false;
            packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,2,2);
            out.push_back(0);put_var(out,0);put_var(out,1+unsigned(e.craft_grid[0].count>0)+unsigned(e.craft_grid[1].count>0));
            for(unsigned i=0;i<2;++i)if(e.craft_grid[i].count){put_be(out,i,2);if(!hashed(out,ItemStack{}))return false;}
            put_be(out,2,2);if(!hashed(out,ItemStack{})||!hashed(out,cursor_after))return false;
            break;
        }
        if(e.merchant_menu&&e.slot==2){
            if(!predict_merchant_take(e,cursor_after))return false;
            packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,2,2);out.push_back(0);put_var(out,0);
            put_var(out,e.craft_grid[0].count?3:2);put_be(out,0,2);if(!hashed(out,ItemStack{}))return false;
            if(e.craft_grid[0].count){put_be(out,1,2);if(!hashed(out,ItemStack{}))return false;}
            put_be(out,2,2);if(!hashed(out,ItemStack{})||!hashed(out,cursor_after))return false;
            break;
        }
        if(e.anvil_menu&&e.slot==2){
            if(!predict_anvil_take(e,cursor_after))return false;
            packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,2,2);out.push_back(0);put_var(out,0);put_var(out,e.anvil_repair?3:2);
            put_be(out,0,2);if(!hashed(out,ItemStack{}))return false;
            if(e.anvil_repair){put_be(out,1,2);if(!hashed(out,anvil_second_after(e)))return false;}
            put_be(out,2,2);if(!hashed(out,ItemStack{})||!hashed(out,cursor_after))return false;
            break;
        }
        if(e.smith_menu&&e.slot==3){
            if(!predict_smith_take(e,cursor_after))return false;
            packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,3,2);out.push_back(0);put_var(out,0);put_var(out,4);
            for(unsigned i=0;i<3;++i){put_be(out,i,2);if(!hashed(out,craft_input_after(e.craft_table[0].grid[i])))return false;}
            put_be(out,3,2);if(!hashed(out,ItemStack{})||!hashed(out,cursor_after))return false;
            break;
        }
        if(e.stonecut_menu&&e.slot==1){
            if(e.mode==1){
                std::vector<SlotChange> changes;if(!predict_stonecut_quick_take(e,changes))return false;
                packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,1,2);
                out.push_back(uint8_t(e.button));put_var(out,1);put_var(out,uint32_t(changes.size()));
                for(const auto& row:changes){put_be(out,row.slot,2);if(!hashed(out,row.after))return false;}
                if(!hashed(out,e.carried))return false;
            }else{
                if(!predict_stonecut_take(e,cursor_after))return false;
                const bool stays=stonecut_result_stays(e);
                packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,1,2);
                out.push_back(0);put_var(out,0);put_var(out,stays?1:2);
                put_be(out,0,2);if(!hashed(out,craft_input_after(e.craft_input)))return false;
                if(!stays){put_be(out,1,2);if(!hashed(out,ItemStack{}))return false;}
                if(!hashed(out,cursor_after))return false;
            }
            break;
        }
        if(e.crafting_table_menu&&e.slot==0){
            if(!predict_table_take(e,cursor_after))return false;
            packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,0,2);out.push_back(0);put_var(out,0);
            bool stays=craft_result_stays(e);unsigned changed=stays?0:1;for(unsigned i=0;i<9;++i)if(e.craft_table_mask&(1u<<i))++changed;
            put_var(out,changed);if(!stays){put_be(out,0,2);if(!hashed(out,ItemStack{}))return false;}
            for(unsigned i=0;i<9;++i)if(e.craft_table_mask&(1u<<i)){put_be(out,i+1,2);if(!hashed(out,craft_input_after(e.craft_table[0].grid[i],e.craft_table[0].remainders[i])))return false;}
            if(!hashed(out,cursor_after))return false;
            break;
        }
        if(e.container==0&&e.slot==0){
            if(!predict_craft_take(e,cursor_after))return false;
            packet=sb_click;put_var(out,0);put_var(out,uint32_t(e.state));put_be(out,0,2);
            uint8_t mask=e.craft_input_mask?e.craft_input_mask:uint8_t(1u<<(e.craft_input_slot-1));
            bool stays=craft_result_stays(e);unsigned changed=stays?0:1;for(unsigned i=0;i<4;++i)if(mask&(1u<<i))++changed;
            out.push_back(0);put_var(out,0);put_var(out,changed);
            if(!stays){put_be(out,0,2);if(!hashed(out,ItemStack{}))return false;}
            for(unsigned i=0;i<4;++i)if(mask&(1u<<i)){put_be(out,i+1,2);if(!hashed(out,craft_input_after(e.craft_input_mask?e.craft_grid[i]:e.craft_input,e.craft_input_mask?e.craft_grid_remainders[i]:ItemStack{})))return false;}
            if(!hashed(out,cursor_after))return false;
            break;
        }
        if(e.mode==1||e.mode==2){
            std::vector<SlotChange> changes;if(!predict_generic_transfer(e,changes))return false;
            packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,uint32_t(e.slot),2);
            out.push_back(uint8_t(e.button));put_var(out,uint32_t(e.mode));put_var(out,uint32_t(changes.size()));
            for(auto c:changes){put_be(out,c.slot,2);if(!hashed(out,c.after))return false;}
            if(!hashed(out,e.carried))return false;
            break;
        }
        if(!predict_player_click(e,slot_after,cursor_after))return false;
        packet=sb_click;put_var(out,uint32_t(e.container));put_var(out,uint32_t(e.state));put_be(out,uint32_t(e.slot),2);
        out.push_back(uint8_t(e.button));put_var(out,uint32_t(e.mode));put_var(out,e.slot==-999?0:1);
        if(e.slot!=-999){put_be(out,uint32_t(e.slot),2);if(!hashed(out,slot_after))return false;}
        if(!hashed(out,cursor_after))return false;
        break;}
    // 779 removed Swing; chat authentication/signatures and other unsupported clicks stay separate.
    default:return false;
    }
    id=packet;payload.swap(out);return true;
}
uint64_t GameplayWire779::record_chat_actions(const std::string& message,std::vector<ChatAction779> actions){
    if(actions.empty())return 0;
    if(chat_actions_.size()>=32)chat_actions_.erase(chat_actions_.begin());
    chat_actions_.push_back({++chat_action_revision_,message,std::move(actions)});return chat_action_revision_;
}
bool GameplayWire779::verified_avatar_camera_bounds(const EntityState& entity,bool matching,Box& out,double& eye)const{
    // Exact local public Avatar Pose dimensions. Scalable poses use actual
    // synchronized scale; fixed sleeping/dying dimensions do not scale.
    if(!matching||entity.type!=161)return false;
    const auto* meta=survival(entity.id);if(!meta||!meta->visual.pose_known||!meta->metadata_reliable)return false;
    double width=.6,height=0,local_eye=0;
    bool fixed=false;
    switch(meta->visual.pose){
        case 0:height=1.8;local_eye=1.62;break;
        case 1:case 3:case 4:height=.6;local_eye=.4;break;
        case 2:width=height=.2;local_eye=.2;fixed=true;break;
        case 5:height=1.5;local_eye=1.27;break;
        case 7:width=height=.2;local_eye=1.62;fixed=true;break;
        default:return false;
    }
    if(!fixed){
        if(!meta->attributes_initialized)return false;
        double scale=1;
        if(auto it=meta->attributes.find(30);it!=meta->attributes.end()){
            const auto& a=it->second;double added=a.base;for(const auto& m:a.modifiers)if(m.operation==0)added+=m.amount;
            scale=added;for(const auto& m:a.modifiers)if(m.operation==1)scale+=added*m.amount;
            for(const auto& m:a.modifiers)if(m.operation==2)scale*=1+m.amount;
        }
        if(!std::isfinite(scale)||scale<.0625||scale>16)return false;
        width*=scale;height*=scale;local_eye*=scale;
    }
    out={-width/2,0,-width/2,width/2,height,width/2};eye=local_eye;return true;
}
bool GameplayWire779::verified_avatar_bounds(const EntityState& entity,bool matching,Box& out)const{
    // Dead Avatar camera dimensions are genuine but never authorize aim.
    const auto* meta=survival(entity.id);if(!meta||!meta->visual.pose_known||meta->visual.pose==7)return false;
    if(const auto* health=meta->scalar_metadata(9);health&&health->serializer==3&&health->vector[0]<=0)return false;
    double eye=0;return verified_avatar_camera_bounds(entity,matching,out,eye);
}
bool GameplayWire779::verified_entity_bounds(const EntityState& entity,bool matching,Box& out)const{
    if(!matching)return false;
    if(entity.type==161)return verified_avatar_bounds(entity,matching,out);
    const auto* facts=entity_target_facts779(entity.type);
    const auto* meta=survival(entity.id);
    if(!facts||!meta||!meta->spawn_initialized||!meta->metadata_reliable)return false;
    // Vehicles have fixed type-specific dimensions. Living entities must
    // have at least an actual metadata and initial attribute observation;
    // defaults absent from those updates are exact matched vanilla defaults.
    if(facts->mode!=3&&!meta->metadata_initialized)return false;
    uint32_t pose=meta->visual.pose_known?meta->visual.pose:0;
    if(auto health=meta->scalar_metadata(9);facts->scaled&&health&&health->serializer==3&&health->vector[0]<=0)return false;
    double scale=1;
    if(facts->scaled){
        if(!meta->attributes_initialized)return false;
        auto at=meta->attributes.find(30);
        if(at!=meta->attributes.end()){
            const auto& attribute=at->second;double added=attribute.base;
            for(const auto&m:attribute.modifiers)if(m.operation==0)added+=m.amount;
            scale=added;
            for(const auto&m:attribute.modifiers)if(m.operation==1)scale+=added*m.amount;
            for(const auto&m:attribute.modifiers)if(m.operation==2)scale*=1+m.amount;
        }
    }
    int32_t metadata=0;
    if(facts->metadata_index>=0){
        if(auto scalar=meta->scalar_metadata(uint8_t(facts->metadata_index))){
            const auto expected=facts->mode==2?0:8;
            if(scalar->serializer!=expected||scalar->value>255)return false;
            metadata=int32_t(scalar->value);
        }else if(!meta->metadata_initialized)return false;
    }
    return resolve_entity_target779(entity.type,pose,scale,metadata,out);
}
bool decode_particle779(const Bytes& data,ParticleEvent779& out,uint32_t protocol,RegistryMappingView mapping){
    if(data.size()>4096)return false;
    Reader r{data,0,nullptr,protocol,mapping};ParticleEvent779 e;
    if(protocol==767||protocol==774){
        // Older exact packet: booleans, XYZ, spreads, scalar speed,
        // signed BE32 count, then particle options. Canonical DEFAULT mode
        // corresponds to the modern compatibility constructor.
        float values[4]{};uint64_t count;
        if(!r.boolean(e.override_limiter)||(protocol!=767&&!r.boolean(e.always_show))||!r.vec(e.position))return false;
        for(float& value:values)if(!r.fp(value)||std::abs(value)>1024)return false;
        if(!r.be(count,4)||count>65536||!particle_options(r,e.options))return false;
        e.spread={values[0],values[1],values[2]};e.speed={values[3],values[3],values[3]};e.count=uint32_t(count);e.randomization=0;
    }else{
        if(!particle_options(r,e.options)||!r.boolean(e.override_limiter)||!r.boolean(e.always_show)||!r.vec(e.position))return false;
        float values[6]{};
        for(float& v:values)if(!r.fp(v)||std::abs(v)>1024)return false;
        e.spread={values[0],values[1],values[2]};e.speed={values[3],values[4],values[5]};
        if(!r.positive(e.count)||e.count>65536||!r.positive(e.randomization)||e.randomization>2)return false;
    }
    if(std::abs(e.position.x)>30000000||std::abs(e.position.z)>30000000||std::abs(e.position.y)>4096||!r.end())return false;
    out=std::move(e);return true;
}
bool decode_block_event779(const Bytes& payload,BlockEvent779& out,uint32_t protocol,RegistryMappingView mapping){
    Reader r{payload,0,nullptr,protocol,mapping};uint64_t packed;BlockEvent779 event;
    if(!r.be(packed,8)||!r.byte(event.action)||!r.byte(event.value)||!r.registry(RegistryDomain::block,event.block_type)||!r.end())return false;
    auto signed_field=[](uint64_t v,unsigned n){const int64_t sign=int64_t(1)<<(n-1);return int32_t(int64_t(v&((uint64_t(1)<<n)-1))^sign)-int32_t(sign);};
    event.pos={signed_field(packed>>38,26),signed_field(packed,12),signed_field(packed>>12,26)};
    if(std::abs(double(event.pos.x))>30000000||std::abs(double(event.pos.z))>30000000)return false;
    out=event;return true;
}
MovementTuning GameplayWire779::observed_movement(bool matching,bool mode_known,uint8_t mode)const{
    MovementTuning out;
    // Ability flags are fixed protocol semantics, independent of registry
    // names. Attribute/effect numeric IDs still require exact mapping.
    if(local_id_<0)return out;
    const auto* local_meta=survival(local_id_);
    if((wire_protocol_==778||wire_protocol_==779)&&local_meta&&local_meta->metadata_reliable){
        if(local_meta->visual.pose_known){out.sleeping_known=true;out.sleeping=local_meta->visual.pose==2;}
        else if(local_meta->metadata_initialized)out.sleeping_known=true;
    }
    if(!abilities_.known)return out;
    out.abilities_known=true;out.may_fly=abilities_.can_fly;
    out.flying=abilities_.flying&&out.may_fly;
    out.creative=mode_known?mode==1:abilities_.instabuild;
    out.spectator=mode_known&&mode==3&&out.flying;
    if(std::isfinite(abilities_.fly_speed)&&abilities_.fly_speed>=0&&abilities_.fly_speed<=.3)out.fly_speed=abilities_.fly_speed;
    if(local_meta&&local_meta->metadata_reliable){
        const auto& visual=local_meta->visual;
        if(wire_protocol_==778||wire_protocol_==779){
            if(const auto* use=local_meta->scalar_metadata(8);use&&use->serializer==0){
                out.using_item_known=true;out.using_item=(use->value&1u)!=0;
                if(out.using_item)out.active_use_hand=(use->value&2u)?1:0;
            }else if(!use&&local_meta->metadata_initialized)out.using_item_known=true;
        }
        // Shared fall-flying flag is the authoritative predicate; pose is
        // fallback only when no shared flags have been received.
        if(visual.flags_known){out.gliding_known=true;out.gliding=(visual.flags&0x80)!=0;}
        else if(visual.pose_known){out.gliding_known=true;out.gliding=visual.pose==1;}
    }
    if(!matching)return out;
    // Exact Vanilla default attribute supplier and current ability context.
    // Unknown/out-of-range overrides invalidate mining timing only.
    const bool may_mine=!abilities_.instabuild&&!out.flying&&(!mode_known||mode==0);
    const auto* meta=survival(local_id_);
    if(!meta){out.attack_speed_known=true;out.mining_known=may_mine;return out;}
    auto read=[&](uint32_t id,double upper,double& dest,uint8_t bit){
        auto it=meta->attributes.find(id);if(it==meta->attributes.end())return false;
        const auto& a=it->second;
        double added=a.base;
        for(const auto&m:a.modifiers)if(m.operation==0)added+=m.amount;
        double value=added;
        for(const auto&m:a.modifiers)if(m.operation==1)value+=added*m.amount;
        for(const auto&m:a.modifiers)if(m.operation==2)value*=1+m.amount;
        if(!std::isfinite(value)||value<0||value>upper)return false;
        dest=value;out.known|=bit;return true;
    };
    if(meta->attributes_initialized){
        out.scale_known=!meta->attributes.count(30)||(read(30,16,out.scale,0)&&out.scale>=.0625);
        if(!out.scale_known)out.scale=1;
        out.movement_efficiency_known=!meta->attributes.count(25)||read(25,1,out.movement_efficiency,0);
        out.water_movement_efficiency_known=!meta->attributes.count(37)||read(37,1,out.water_movement_efficiency,0);
    }
    const auto dolphin=meta->effects.find(29);
    out.dolphins_grace=dolphin!=meta->effects.end()&&dolphin->second.duration!=0;
    const auto blind=meta->effects.find(14);
    out.blindness=blind!=meta->effects.end()&&blind->second.duration!=0;
    const auto jump=meta->effects.find(7);
    if(jump!=meta->effects.end()&&jump->second.duration!=0&&jump->second.amplifier<32)out.jump_boost_level=uint8_t(jump->second.amplifier+1);

    if(meta->attributes.count(5)){out.attack_speed_known=read(5,64,out.attack_speed,0)&&out.attack_speed>0;}
    else out.attack_speed_known=true; // matching vanilla default4, no instantiated override
    const bool block=read(8,6,out.block_reach,0),entity=read(13,6,out.entity_reach,0);
    out.reach_known=block||entity;
    if(may_mine){
        auto mining_attribute=[&](uint32_t id,double upper,double& dest){return !meta->attributes.count(id)||read(id,upper,dest,0);};
        out.mining_known=mining_attribute(7,1024,out.block_break_speed)&&mining_attribute(24,1024,out.mining_efficiency)&&mining_attribute(34,16,out.submerged_mining_speed);
        for(const auto& row:meta->effects){
            const auto& e=row.second;if(e.duration==0)continue;
            if(e.id==2||e.id==28||e.id==3){
                if(e.amplifier>=32){out.mining_known=false;continue;}
                const auto level=uint8_t(e.amplifier+1);
                if(e.id==3)out.mining_fatigue_level=level;else out.haste_level=std::max(out.haste_level,level);
            }
        }
        if(!out.mining_known){out.block_break_speed=1;out.mining_efficiency=0;out.submerged_mining_speed=.2;out.haste_level=out.mining_fatigue_level=0;}
    }
    if(out.flying)return out;
    read(26,.3,out.speed,4);read(31,1,out.sneak,8);
    bool vertical_compatible=true;
    for(const auto& row:meta->effects){
        const auto& e=row.second;if(e.duration==0)continue;
        if(e.id==24&&e.amplifier<32)out.levitation_level=uint8_t(e.amplifier+1);
        else if(e.id==27)out.slow_falling=true;
        else vertical_compatible=false;
    }
    if(vertical_compatible){read(18,.2,out.gravity,1);read(19,1,out.jump,2);read(33,10,out.step,16);}
    return out;
}
bool GameplayWire779::default_mining_modifiers_known(bool matching)const{
    if(!matching||local_id_<0||!abilities_.known||abilities_.instabuild||abilities_.flying)return false;
    auto* state=survival(local_id_);if(state&&!state->effects.empty())return false;
    // Vanilla 779 AttributeMap syncs only instantiated, syncable attributes;
    // absent instances use the player AttributeSupplier defaults. Both mining
    // attributes are syncable, so explicitly received changes override defaults.
    // Do not infer this baseline for an unmatched registry or unknown abilities.
    auto equal=[&](uint32_t id,double value){if(!state)return true;auto it=state->attributes.find(id);
        return it==state->attributes.end()||(it->second.base==value&&it->second.modifiers.empty());};
    return equal(7,1.0)&&equal(24,0.0);
}
int32_t GameplayWire779::vehicle_of(int32_t passenger)const{
    for(const auto& e:passengers_)if(std::find(e.second.begin(),e.second.end(),passenger)!=e.second.end())return e.first;
    return -1;
}
bool GameplayWire779::vehicle_authorized(const Gameplay& game,int32_t vehicle)const{
    if((wire_protocol_!=778&&wire_protocol_!=779)||local_id_<0||vehicle<0||vehicle_of(local_id_)!=vehicle)return false;
    const auto* riders=passengers(vehicle);if(!riders||riders->empty()||riders->front()!=local_id_)return false;
    EntityState e;if(!find_entity(game,uint32_t(vehicle),e))return false;
    const auto* facts=entity_target_facts779(e.type);
    return facts&&facts->mode==3&&facts->width==1.375&&facts->height==.5625;
}
namespace {
uint8_t mount_kind779(uint32_t type){
    switch(type){
        case 19:case 20:case 37:case 68:case 81:case 90:case 121:case 140:case 157:return 1; // exact equine types
        case 91:case 158:return 2; // exact Nautilus family
        default:return 0;
    }
}
}
MountCapabilities779 GameplayWire779::mount_capabilities(const Gameplay& game)const{
    MountCapabilities779 result;
    if(local_id_<0||(wire_protocol_!=778&&wire_protocol_!=779))return result;
    const auto vehicle=vehicle_of(local_id_);if(vehicle<0)return result;
    EntityState observed;if(!find_entity(game,uint32_t(vehicle),observed))return result;
    result.vehicle=vehicle;result.kind=mount_kind779(observed.type);
    if(!result.kind)return result;
    const auto* meta=survival(vehicle);if(!meta||!meta->metadata_reliable||!meta->metadata_initialized)return result;
    // Actual AbstractHorse/TamableAnimal flags at 18, after AgeableMob
    // AGE_LOCKED at17. Matching 26.4 and 26.4.1 inheritance classes are
    // byte-identical; never interpret the age lock as a tame flag.
    const auto* flags=meta->scalar_metadata(18);if(!flags||flags->serializer!=0)return result;
    const bool tame=(flags->value&(result.kind==1?2u:4u))!=0;
    if(!tame)return result;
    result.inventory=true;
    const auto* riders=passengers(vehicle);const bool first=riders&&!riders->empty()&&riders->front()==local_id_;
    const bool saddle=(meta->equipment_known&0x80)&&meta->equipment[7].item==972&&meta->equipment[7].count>0;
    // Camel posture/dash cooldown and Nautilus dash cooldown are not proven
    // locally; llama has no ordinary saddle jump. Support only exact horse
    // family whose controlling relation and canJump predicate are observed.
    const bool jump_type=observed.type==37||observed.type==68||observed.type==90||observed.type==121||observed.type==157;
    result.jump=first&&saddle&&jump_type;return result;
}
bool GameplayWire779::encode_legacy_place(const GameplayEvent& e,Bytes& bytes)const{
    if(wire_protocol_!=767||!legacy_recipes_.valid()||e.kind!=EventKind::place_recipe||
       e.container<0||e.value<=0||e.mode<0||e.mode>1)return false;
    const auto* record=legacy_recipes_.find_display(uint32_t(e.value));
    if(!record||!legacy_unlocked_.count(record->fact.id))return false;
    return encode_legacy_place_recipe_767(e.container,record->fact.id,e.mode!=0,bytes);
}
GameplayWireResult GameplayWire779::apply(uint32_t id,const Bytes& payload,Gameplay&g,uint64_t now){
    last_slot_component_=UINT32_MAX;chat_visible_=false;chat_signature_present_=false;
    if(payload.size()>max_frame)return WR::limit;
    Reader r{payload,0,&last_slot_component_,wire_protocol_,registry_mapping_};
    uint32_t a=0,b=0,c=0;uint8_t p=0,y=0;
    auto known=[&](uint32_t entity){EntityState e{};return int32_t(entity)==local_id_||find_entity(g,entity,e);};
    if(id==6){
        uint64_t packed;uint8_t stage;
        if(!r.var(a)||!r.be(packed,8)||!r.byte(stage)||!r.end())return WR::unsupported;
        const int32_t breaker=int32_t(a);
        if(stage>9){block_destruction_.erase(breaker);return WR::handled;}
        auto sign=[](uint64_t v,unsigned bits){return v&(uint64_t(1)<<(bits-1))?int32_t(v)-int32_t(uint64_t(1)<<bits):int32_t(v);};
        BlockPos pos{sign(packed>>38,26),sign(packed&4095,12),sign((packed>>12)&0x3ffffff,26)};
        for(auto it=block_destruction_.begin();it!=block_destruction_.end();){
            if(now>=it->second.observed_ms&&now-it->second.observed_ms>20000)it=block_destruction_.erase(it);else ++it;
        }
        if(!block_destruction_.count(breaker)&&block_destruction_.size()>=128){
            auto oldest=std::min_element(block_destruction_.begin(),block_destruction_.end(),[](const auto& x,const auto& y){return x.second.observed_ms<y.second.observed_ms;});block_destruction_.erase(oldest);
        }
        block_destruction_[breaker]={pos,stage,now};return WR::handled;
    }
    if(id==71||id==72){
        uint8_t mask=0;uint32_t count;if((id==72&&!r.byte(mask))||!r.positive(count)||count>512)return WR::unsupported;
        std::map<PlayerUuid779,PlayerInfo779> updated;std::vector<PlayerUuid779> removed;
        for(uint32_t i=0;i<count;++i){
            PlayerUuid779 uuid{};if(!read_uuid(r,uuid))return WR::unsupported;
            if(id==71){removed.push_back(uuid);continue;}
            auto prev=multiplayer_info_.players.find(uuid);PlayerInfo779 p=prev==multiplayer_info_.players.end()?PlayerInfo779{}:prev->second;
            if(mask&1){
                if(!r.string(p.name,64)||!r.positive(a)||a>64)return WR::unsupported;
                p.texture_value.clear();p.texture_signature.clear();
                for(uint32_t j=0;j<a;++j){std::string name,value,sig;bool has_sig;
                    if(!r.string(name,64)||!r.string(value,16384)||!r.boolean(has_sig)||(has_sig&&!r.string(sig,4096)))return WR::unsupported;
                    if(name=="textures"&&value.size()<=8192&&sig.size()<=2048){p.texture_value=std::move(value);p.texture_signature=std::move(sig);}
                }
            }
            if(mask&2){
                bool present;if(!r.boolean(present))return WR::unsupported;
                auto previous_session=p.chat_session;auto previous_key=p.chat_key;
                p.chat_key.clear();p.chat_certificate.clear();p.chat_session={};p.chat_expiry=0;
                if(present&&(!read_uuid(r,p.chat_session)||!r.be(p.chat_expiry,8)||!read_blob(r,p.chat_key,1024)||!read_blob(r,p.chat_certificate,4096)))return WR::unsupported;
                if(previous_session!=p.chat_session||previous_key!=p.chat_key)p.chat_index_known=false;
            }
            if(mask&4){if(!r.positive(a)||a>3)return WR::unsupported;p.mode=uint8_t(a);}
            if(mask&8&&!r.boolean(p.listed))return WR::unsupported;
            if(mask&16){if(!r.var(a))return WR::unsupported;p.latency=int32_t(a);}
            if(mask&32&&!read_optional_notice(r,p.display_name))return WR::unsupported;
            if(mask&64){if(!r.var(a))return WR::unsupported;p.list_order=int32_t(a);}
            if(mask&128&&!r.boolean(p.hat))return WR::unsupported;
            if(prev!=multiplayer_info_.players.end()||(mask&1))updated[uuid]=std::move(p);
        }
        if(!r.end())return WR::unsupported;
        for(auto& uuid:removed)multiplayer_info_.players.erase(uuid);
        for(auto& item:updated){
            // A server may remove a spawned NPC from the tab list while
            // leaving its entity visible. Keep bounded appearance state.
            auto& cache=multiplayer_info_.appearances;
            if((mask&1)&&item.second.texture_value.empty())cache.erase(item.first);
            else if(!item.second.texture_value.empty()){
                if(!cache.count(item.first)&&cache.size()>=256){
                    auto old=std::find_if(cache.begin(),cache.end(),[&](const auto& entry){
                        return !multiplayer_info_.players.count(entry.first)&&
                            std::none_of(g.entities().begin(),g.entities().end(),[&](const auto& e){return e.uuid==entry.first;});
                    });
                    if(old!=cache.end())cache.erase(old);
                }
                if(cache.size()<256||cache.count(item.first))cache[item.first]={item.second.texture_value,item.second.hat};
            }
            if(multiplayer_info_.players.size()<512||multiplayer_info_.players.count(item.first))multiplayer_info_.players[item.first]=std::move(item.second);
        }
        ++multiplayer_info_.revision;return WR::handled;
    }
    if(id==126){
        std::string header,footer;if(!read_notice(r,header)||!read_notice(r,footer)||!r.end())return WR::unsupported;
        multiplayer_info_.tab_header=std::move(header);multiplayer_info_.tab_footer=std::move(footer);++multiplayer_info_.revision;return WR::handled;
    }
    if(id==10){
        PlayerUuid779 uuid{};uint32_t op;if(!read_uuid(r,uuid)||!r.positive(op)||op>5)return WR::unsupported;
        auto& bosses=multiplayer_info_.bosses;auto it=bosses.find(uuid);BossInfo779 value=it==bosses.end()?BossInfo779{}:it->second;
        if((op==0||op==3)&&!read_notice(r,value.title))return WR::unsupported;
        if((op==0||op==2)&&(!r.fp(value.progress)||value.progress<0||value.progress>1))return WR::unsupported;
        if(op==0||op==4){if(!r.positive(a)||a>6||!r.positive(b)||b>4)return WR::unsupported;value.color=uint8_t(a);value.style=uint8_t(b);}
        if((op==0||op==5)&&(!r.byte(value.flags)||(value.flags&~7u)))return WR::unsupported;
        if(!r.end())return WR::unsupported;
        if(op==1)bosses.erase(uuid);
        else if(it!=bosses.end()||(op==0&&bosses.size()<64))bosses[uuid]=std::move(value);
        ++multiplayer_info_.revision;return WR::handled;
    }
    if(id==109){
        std::string name;uint8_t op;if(!r.string(name,128)||!r.byte(op)||op>2)return WR::unsupported;
        auto& objectives=multiplayer_info_.objectives;auto it=objectives.find(name);
        std::string title;ScoreNumber779 format;uint32_t type=0;
        if(op!=1&&(!read_notice(r,title)||!r.positive(type)||type>1||!read_number_format(r,format)))return WR::unsupported;
        if(!r.end())return WR::unsupported;
        if(op==1){objectives.erase(name);for(auto& d:multiplayer_info_.displays)if(d==name)d.clear();}
        else if(it!=objectives.end()||(op==0&&objectives.size()<32)){
            auto& obj=objectives[name];obj.title=std::move(title);obj.render_type=uint8_t(type);obj.format=std::move(format);}
        ++multiplayer_info_.revision;return WR::handled;
    }
    if(id==101){
        std::string name;if(!r.positive(a)||a>=multiplayer_info_.displays.size()||!r.string(name,128)||!r.end())return WR::unsupported;
        multiplayer_info_.displays[a]=std::move(name);++multiplayer_info_.revision;return WR::handled;
    }
    if(id==112){
        // 26.4.1 team packet: identifier, operation byte, optional
        // display/prefix/suffix, enum IDs, optional color, options; members.
        std::string name;uint8_t op=0;
        if(!r.string(name,128)||name.empty()||!r.byte(op)||op>4)return WR::unsupported;
        auto& teams=multiplayer_info_.teams;auto existing=teams.find(name);
        TeamInfo779 value;
        if(existing!=teams.end())value=existing->second;
        if(op==0||op==2){
            uint32_t visibility=0,collision=0,color=0;bool colored=false;
            if(!read_notice(r,value.title)||!read_notice(r,value.prefix)||!read_notice(r,value.suffix)||
               !r.positive(visibility)||visibility>3||!r.positive(collision)||collision>3||
               !r.boolean(colored)||(colored&&(!r.positive(color)||color>15))||
               !r.byte(value.options)||(value.options&~3u))return WR::unsupported;
            value.name_tag_visibility=uint8_t(visibility);value.collision_rule=uint8_t(collision);value.color=colored?int16_t(color):-1;
            if(op==0)value.members.clear();
        }
        std::set<std::string> updates;
        if(op==0||op==3||op==4){
            uint32_t count;if(!r.positive(count)||count>512)return WR::unsupported;
            for(uint32_t n=0;n<count;++n){std::string member;if(!r.string(member,128)||member.empty()||!updates.insert(member).second)return WR::unsupported;}
        }
        if(!r.end())return WR::unsupported;
        if(op==1){teams.erase(name);++multiplayer_info_.revision;return WR::handled;}
        if(existing==teams.end()&&(op!=0||teams.size()>=128))return WR::unsupported;
        if(op==4)for(const auto& member:updates)value.members.erase(member);
        if(op==0||op==3){
            for(const auto& member:updates)value.members.insert(member);
            size_t total=value.members.size();
            for(const auto& t:teams)if(t.first!=name){
                for(const auto& member:t.second.members)if(!updates.count(member))++total;
            }
            if(value.members.size()>512||total>2048)return WR::unsupported;
            // Members belong to exactly one team. Commit only after full
            // packet parse and capacity validation.
            for(auto& t:teams)if(t.first!=name)for(const auto& member:updates)t.second.members.erase(member);
        }
        teams[name]=std::move(value);++multiplayer_info_.revision;return WR::handled;
    }
    if(id==113){
        std::string owner,name;ScoreLine779 line;
        if(!r.string(owner,128)||!r.string(name,128)||!r.var(a)||!read_optional_notice(r,line.display)||!read_number_format(r,line.format)||!r.end())return WR::unsupported;
        line.score=int32_t(a);auto it=multiplayer_info_.objectives.find(name);
        size_t rows=0;for(const auto& obj:multiplayer_info_.objectives)rows+=obj.second.scores.size();
        if(it!=multiplayer_info_.objectives.end()&&((rows<2048&&it->second.scores.size()<512)||it->second.scores.count(owner)))it->second.scores[owner]=std::move(line);
        ++multiplayer_info_.revision;return WR::handled;
    }
    if(id==81){
        std::string owner,name;bool present;
        if(!r.string(owner,128)||!r.boolean(present)||(present&&!r.string(name,128))||!r.end())return WR::unsupported;
        for(auto& obj:multiplayer_info_.objectives)if(!present||obj.first==name)obj.second.scores.erase(owner);
        ++multiplayer_info_.revision;return WR::handled;
    }
    if(id==66){uint8_t flags;float fly,walk;if(!r.byte(flags)||(flags&~15u)||!r.fp(fly)||!r.fp(walk)||fly<0||walk<0||!r.end())return WR::malformed;
        abilities_={true,bool(flags&1),bool(flags&2),bool(flags&4),bool(flags&8),fly,walk};return WR::handled;
    }
    if(id==86){if(!r.positive(a)||!r.byte(y)||!r.end())return WR::malformed;
        return g.server_head_rotation(int32_t(a),angle(y))?WR::handled:WR::ignored;
    }
    if(id==139){double power;if(!r.positive(a)||!r.dp(power)||!r.end())return WR::malformed;
        if(!known(a))return WR::ignored;
        auto& m=survival_[int32_t(a)];m.projectile_power_known=true;m.projectile_power=power;return WR::handled;
    }
    if(id==44){float yaw;if(!r.positive(a)||!r.fp(yaw)||!r.end())return WR::malformed;
        if(!known(a))return WR::ignored;
        auto& m=survival_[int32_t(a)];m.hurt_animation_known=true;m.hurt_yaw=yaw;m.hurt_animation_at=now;++m.visual_event_revision;return WR::handled;
    }
    if(id==3){uint8_t action;if(!r.positive(a)||!r.byte(action)||!r.end())return WR::malformed;
        if(!known(a))return WR::ignored;
        auto& m=survival_[int32_t(a)];m.animation_known=true;m.animation=action;m.animation_at=now;++m.visual_event_revision;return WR::handled;
    }
    if(id==35){
        uint64_t raw;uint8_t event;if(!r.be(raw,4)||raw>INT32_MAX||!r.byte(event)||!r.end())return WR::malformed;
        const int32_t entity=int32_t(raw);
        if(known(uint32_t(entity))){auto& meta=survival_[entity];meta.entity_event_known=true;meta.entity_event=event;meta.entity_event_at=now;++meta.visual_event_revision;}
        if(entity==local_id_&&event==9)return g.server_item_use_complete()?WR::handled:WR::ignored;
        // Exact equipment break event invalidates the corresponding last
        // observed slot; inventory/equipment packets still own actual stacks.
        int slot=-1;
        switch(event){case 47:slot=0;break;case 48:slot=1;break;case 49:slot=5;break;case 50:slot=4;break;
            case 51:slot=3;break;case 52:slot=2;break;case 65:slot=6;break;case 68:slot=7;break;default:break;}
        auto it=survival_.find(entity);if(slot>=0&&it!=survival_.end()){it->second.equipment_known&=uint8_t(~(1u<<slot));return WR::handled;}
        return known(uint32_t(entity))?WR::handled:WR::ignored;
    }
    if(id==26){DamageNotice779 d;uint32_t cause,direct;if(!r.positive(a)||!r.positive(d.type)||!r.positive(cause)||!r.positive(direct)||!r.boolean(d.has_position)||(d.has_position&&!r.vec(d.position))||!r.end())return WR::malformed;
        d.cause=cause?int32_t(cause-1):-1;d.direct=direct?int32_t(direct-1):-1;d.known=true;
        if(!known(a))return WR::ignored;
        survival_[int32_t(a)].damage=d;return WR::handled;
    }
    if(id==136){MobEffect779 e;uint32_t duration;if(!r.positive(a)||!r.registry(RegistryDomain::mob_effect,e.id)||!r.positive(e.amplifier)||e.amplifier>255||!r.var(duration)||(duration>INT32_MAX&&duration!=UINT32_MAX)||!r.byte(e.flags)||(e.flags&~15u)||!r.end())return WR::malformed;
        e.duration=duration==UINT32_MAX?-1:int32_t(duration);
        if(!known(a))return WR::ignored;
        auto& state=survival_[int32_t(a)].effects;
        if(!state.count(e.id)&&state.size()>=64)return WR::limit;
        state[e.id]=e;return WR::handled;
    }
    if(id==80){if(!r.positive(a)||!r.registry(RegistryDomain::mob_effect,b)||!r.end())return WR::malformed;
        auto it=survival_.find(int32_t(a));if(it==survival_.end())return WR::ignored;it->second.effects.erase(b);return WR::handled;
    }
    if(id==102){
        if(!r.positive(a))return WR::malformed;
        EntityPose779 visual;ItemStack item_metadata{};uint8_t item_metadata_index=255;std::vector<EntityMetaScalar779> scalar_updates;bool item_metadata_seen=false,name_seen=false,visible_seen=false,name_visible=false;std::string custom_name;auto old=survival_.find(int32_t(a));if(old!=survival_.end())visual=old->second.visual;
        EntityState metadata_entity{};const bool entity_type_known=find_entity(g,a,metadata_entity);
        bool display_seen=false,display_truncated=false;std::string display_text;
        std::bitset<255> seen{};
        for(;;){
            uint8_t index;if(!r.byte(index))return WR::malformed;if(index==255)break;
            if(seen[index]||!r.positive(b))return WR::malformed;
            seen[index]=true;
            if(r.protocol==767){
                static constexpr uint8_t normalized[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,254,16,17,18,19,20,21,25,27,33,34,35,36,39,40};
                if(b>=sizeof(normalized)){if(old!=survival_.end())old->second.metadata_reliable=false;return WR::unsupported;}b=normalized[b];
            }
            if(r.protocol==774){
                // Official 1.21.11 mapped aly static registration order:
                // no cat/cow/pig/chicken sound variants or dye serializer.
                static constexpr uint8_t canonical[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,23,25,26,27,28,30,32,33,34,35,36,37,38,39,40,41,42};
                if(b>=sizeof(canonical)){if(old!=survival_.end())old->second.metadata_reliable=false;return WR::unsupported;}
                b=canonical[b];
            }
            // Base entity data indices are inherited across entity types.
            // Unsupported serializers have no length prefix: reject this
            // metadata update atomically rather than misaligning subsequent data.
            uint8_t byte=0;uint32_t value=0;bool present=false;std::string plain;float f=0;uint64_t w=0;
            EntityMetaScalar779 scalar;scalar.index=index;scalar.serializer=uint8_t(b);bool keep_scalar=false;
            switch(b){
            case 254:{uint8_t root;unsigned nodes=0;if(!r.byte(root)||root!=10||!skip_nbt(r,root,0,nodes,nullptr))return WR::unsupported;break;}
            case 0:if(!r.byte(byte))return WR::malformed;scalar.value=byte;keep_scalar=true;break;
            case 1:case 12:case 19:case 20:
                if(!r.var(value))return WR::malformed;
                scalar.value=value;keep_scalar=true;break;
            case 14:
                if(!r.registry(RegistryDomain::block_state,value))return WR::malformed;
                scalar.value=value;keep_scalar=true;break;
            case 15:
                if(!r.positive(value))return WR::malformed;
                if(value&&(r.protocol==767||r.protocol==777||r.protocol==774)){uint32_t state;if(!r.translate(RegistryDomain::block_state,value-1,state))return WR::unsupported;value=state+1;}
                scalar.value=value;keep_scalar=true;break;
            case 2:{bool ended=false;for(unsigned i=0;i<10;++i){uint8_t u;if(!r.byte(u)||(i==9&&(u&0xfe)))return WR::malformed;if(!(u&128)){ended=true;break;}}if(!ended)return WR::malformed;break;}
            case 3:if(!r.fp(f))return WR::malformed;scalar.vector[0]=f;keep_scalar=true;break;
            case 4:if(!r.positive(value)||value>32767||!r.skip(value))return WR::malformed;break;
            case 5:
                if(entity_type_known&&metadata_entity.type==137&&index==23){
                    if(!read_notice(r,plain,nullptr))return WR::unsupported;
                    display_seen=true;display_truncated=plain.size()>=1024;display_text=book_display_text(plain,1024,true,display_truncated);
                }else if(!read_chat(r,plain))return WR::malformed;
                break;
            case 6:if(!r.boolean(present)||(present&&!read_chat(r,plain)))return WR::malformed;break;
            case 7:{const bool retained=index==8||index==9||(entity_type_known&&metadata_entity.type==75&&index==23);
                ItemStack item;auto status=read_slot(r,item,false,false);if(status!=WR::handled){if(status==WR::unsupported&&old!=survival_.end()){old->second.visual.pose_known=false;old->second.metadata_reliable=false;if(retained)old->second.item_metadata_known=false;}return status;}
                if(retained){item_metadata=item;item_metadata_seen=true;item_metadata_index=index;}break;}
            case 8:if(!r.boolean(present))return WR::malformed;scalar.value=present;keep_scalar=true;break;
            case 9:case 39:
                for(unsigned i=0;i<3;++i)if(!r.fp(scalar.vector[i]))return WR::malformed;
                keep_scalar=true;break;
            case 10:if(!r.be(w,8))return WR::malformed;break;
            case 11:if(!r.boolean(present)||(present&&!r.be(w,8)))return WR::malformed;break;
            case 13:if(!r.boolean(present)||(present&&!r.skip(16)))return WR::malformed;scalar.value=present;keep_scalar=true;break;
            case 41:if(!read_resolvable_profile(r)){if(old!=survival_.end()){old->second.visual.pose_known=false;old->second.metadata_reliable=false;}return WR::unsupported;}break;

            case 16:{ParticleOptions779 o;if(!particle_options(r,o)){if(old!=survival_.end()){old->second.visual.pose_known=false;old->second.metadata_reliable=false;}return WR::unsupported;}break;}
            case 17:{uint32_t n;if(!r.positive(n)||n>32){if(old!=survival_.end()){old->second.visual.pose_known=false;old->second.metadata_reliable=false;}return WR::unsupported;}for(uint32_t i=0;i<n;++i){ParticleOptions779 o;if(!particle_options(r,o)){if(old!=survival_.end()){old->second.visual.pose_known=false;old->second.metadata_reliable=false;}return WR::unsupported;}}break;}
            // Holder registry codecs and enum/ID serializers: store exact
            // raw ID with serializer and index; only type-bound renderer
            // interpretation is legitimate, never guess from an ID alone.
            case 18:if(!r.registry(RegistryDomain::villager_type,scalar.value)||!r.registry(RegistryDomain::villager_profession,scalar.value2)||!r.positive(scalar.value3))return WR::malformed;keep_scalar=true;break;
            case 34:
                // PaintingVariant alone uses holder(registry,DIRECT_STREAM_CODEC),
                // unlike simple holderRegistry variants. 0 starts inline data.
                if(!r.positive(scalar.value)||!scalar.value){if(old!=survival_.end())old->second.metadata_reliable=false;return WR::unsupported;}
                --scalar.value;keep_scalar=true;break;
            case 21:case 22:case 23:case 24:case 25:case 26:case 27:case 28:case 29:case 30:case 31:case 32:
            case 35:case 36:case 37:case 38:case 42:case 43:
                if(!r.positive(scalar.value))return WR::malformed;
                keep_scalar=true;break;
            case 33:if(!r.boolean(present)||(present&&(!r.string(plain,512)||!r.be(w,8))))return WR::malformed;break;
            case 40:for(unsigned i=0;i<4;++i)if(!r.fp(scalar.quaternion[i]))return WR::malformed;keep_scalar=true;break;
            default:if(old!=survival_.end()){old->second.visual.pose_known=false;old->second.metadata_reliable=false;}return WR::unsupported;
            }
            if(keep_scalar&&index<64){if(scalar_updates.size()>=48)return WR::unsupported;scalar_updates.push_back(scalar);}
            if(index==0){if(b!=0)return WR::malformed;visual.flags_known=true;visual.flags=byte;}
            if(index==1){if(b!=1)return WR::malformed;visual.air_known=true;std::memcpy(&visual.air,&value,4);}
            if(index==2){if(b!=6)return WR::malformed;name_seen=true;custom_name=present?plain.substr(0,128):std::string{};for(char& ch:custom_name)if(static_cast<unsigned char>(ch)<32||static_cast<unsigned char>(ch)==127)ch='?';}
            if(index==3){if(b!=8)return WR::malformed;visible_seen=true;name_visible=present;}
            if(index==6){if(b!=20||value>17)return WR::malformed;visual.pose_known=true;visual.pose=value;}
        }
        if(!r.end())return WR::malformed;
        if(!known(a))return WR::ignored;
        auto& m=survival_[int32_t(a)];
        auto next=m.metadata;
        for(const auto& entry:scalar_updates){auto same=std::find_if(next.begin(),next.end(),[&](const auto& saved){return saved.index==entry.index;});
            if(same!=next.end())*same=entry;else{if(next.size()>=48)return WR::unsupported;next.push_back(entry);}}
        m.metadata=std::move(next);m.visual=visual;m.metadata_initialized=true;
        if(item_metadata_seen){m.item_metadata_known=true;m.item_metadata=item_metadata;m.item_metadata_index=item_metadata_index;}
        if(display_seen){m.display_text_known=true;m.display_text=std::move(display_text);m.display_text_truncated=display_truncated;}
        if(name_seen){m.custom_name_known=true;m.custom_name=std::move(custom_name);}
        if(visible_seen){m.custom_name_visible_known=true;m.custom_name_visible=name_visible;}
        return WR::handled;
    }
    if(id==105){
        if(!r.positive(a))return WR::malformed;
        auto items=std::unique_ptr<ItemStack[]>(new(std::nothrow) ItemStack[8]);if(!items)return WR::limit;uint8_t mask=0;bool more;
        do{uint8_t slot;if(!r.byte(slot))return WR::malformed;more=bool(slot&128);slot&=127;
            if(slot>=8||(mask&(1u<<slot)))return WR::malformed;
            auto wr=read_slot(r,items[slot],false,false);if(wr!=WR::handled){if(wr==WR::unsupported&&known(a))survival_[int32_t(a)].equipment_known=0;return wr;}mask|=uint8_t(1u<<slot);
        }while(more);if(!r.end())return WR::malformed;
        if(!known(a))return WR::ignored;
        auto& state=survival_[int32_t(a)];
        for(unsigned j=0;j<8;++j)if(mask&(1u<<j)){state.equipment[j]=std::move(items[j]);state.equipment_known|=uint8_t(1u<<j);}
        return WR::handled;
    }
    if(id==135){
        if(!r.positive(a)||!r.positive(b)||b>64)return WR::malformed;
        std::map<uint32_t,Attribute779> next;size_t total_mods=0,names=0;
        for(uint32_t i=0;i<b;++i){Attribute779 x;if(!r.registry(RegistryDomain::attribute,x.id)||!r.dp(x.base)||!r.positive(c)||c>128||next.count(x.id))return WR::malformed;
            total_mods+=c;if(total_mods>128)return WR::limit;x.modifiers.reserve(c);
            for(uint32_t j=0;j<c;++j){AttributeModifier779 m;uint32_t len,op;if(!r.positive(len)||!len||len>192||len>payload.size()-r.p)return WR::malformed;
                m.name.assign(reinterpret_cast<const char*>(payload.data()+r.p),len);r.p+=len;names+=len;if(names>8192)return WR::limit;
                if(!r.dp(m.amount)||!r.positive(op)||op>2||std::any_of(x.modifiers.begin(),x.modifiers.end(),[&](const AttributeModifier779& v){return v.name==m.name;}))return WR::malformed;
                m.operation=uint8_t(op);x.modifiers.push_back(std::move(m));}
            next.emplace(x.id,std::move(x));
        }if(!r.end())return WR::malformed;if(!known(a))return WR::ignored;
        auto& state=survival_[int32_t(a)].attributes;
        for(const auto& row:state)if(!next.count(row.first)){total_mods+=row.second.modifiers.size();for(const auto& mod:row.second.modifiers)names+=mod.name.size();}
        size_t count=next.size();for(const auto& row:state)if(!next.count(row.first))++count;
        if(count>64||total_mods>128||names>8192)return WR::limit;
        for(auto& row:next)state.insert_or_assign(row.first,std::move(row.second));
        survival_[int32_t(a)].attributes_initialized=true;
        return WR::handled;
    }
    if(wire_protocol_==767&&(id==cb_recipes||id==202||id==65)){
        auto display_unlocked=[&](){
            std::vector<ServerRecipeEntry> rows;
            if(legacy_recipes_.valid())for(const auto& key:legacy_unlocked_){
                const auto* record=legacy_recipes_.find(key);ServerRecipeEntry display;
                if(record&&legacy_recipes_.display(record->display_id,display))rows.push_back(std::move(display));
            }
            return g.update_server_recipes(std::move(rows),true);
        };
        if(id==cb_recipes){
            const auto slot=[](void* context,const Bytes& data,size_t& pos,ItemStack& item){
                auto* self=static_cast<GameplayWire779*>(context);
                Reader input{data,pos,&self->last_slot_component_,767,self->registry_mapping_};
                ItemStack observed;if(read_slot(input,observed,false,false)!=WR::handled)return false;
                pos=input.p;item=std::move(observed);return true;
            };
            const auto serializer=[](void* context,uint32_t raw,std::string& name){
                auto* self=static_cast<GameplayWire779*>(context);
                // Remapped/future unknown serializer layouts cannot be skipped.
                if(self->registry_mapping_.remapped(RegistryDomain::recipe_serializer))return false;
                return vanilla_recipe_serializer_767(raw,name);
            };
            if(!legacy_recipes_.decode(payload,slot,serializer,this)){g.update_server_recipes({},true);return WR::unsupported;}
            return display_unlocked()?WR::handled:WR::limit;
        }
        if(id==202){
            LegacyRecipeBookDelta767 delta;
            if(!decode_legacy_recipe_book_767(payload,delta)){legacy_unlocked_.clear();g.update_server_recipes({},true);return WR::unsupported;}
            for(size_t n=0;n<4;++n){recipe_settings_.open[n]=delta.settings[n*2];recipe_settings_.filtering[n]=delta.settings[n*2+1];}
            recipe_settings_.known=true;
            auto next=legacy_unlocked_;if(delta.action==0)next.clear();
            for(auto& recipe:delta.recipes)if(delta.action==2)next.erase(recipe);else next.insert(std::move(recipe));
            if(next.size()>4096){legacy_unlocked_.clear();g.update_server_recipes({},true);return WR::limit;}
            legacy_unlocked_.swap(next);return display_unlocked()?WR::handled:WR::limit;
        }
        uint8_t window;std::string key;
        if(!r.byte(window)||window>127||!r.string(key,256)||!valid_mod_id(key)||!r.end())return WR::unsupported;
        const auto* record=legacy_recipes_.find(key);ServerRecipeEntry display;
        if(!record||!legacy_recipes_.display(record->display_id,display))return WR::unsupported;
        display.id=UINT32_MAX;return g.server_ghost_recipe(window,std::move(display))?WR::handled:WR::ignored;
    }
    if(id==76||id==77||id==65){
        if(wire_protocol_!=778&&wire_protocol_!=779)return WR::unsupported;
        const auto read_template=[](void* context,const Bytes& data,size_t& pos,ItemStack& item){
            auto protocol=*static_cast<uint32_t*>(context);Reader input{data,pos,nullptr,protocol};ItemStack observed;
            if(read_slot(input,observed,true,false)!=WR::handled)return false;
            pos=input.p;item=std::move(observed);return true;
        };
        auto protocol=wire_protocol_;
        if(id==76){
            std::vector<ServerRecipeEntry> rows;bool replace=false;
            if(!decode_recipe_book_add779(payload,rows,replace,read_template,&protocol)){g.update_server_recipes({},true);return WR::unsupported;}
            return g.update_server_recipes(std::move(rows),replace)?WR::handled:WR::limit;
        }
        if(id==77){
            std::vector<uint32_t> ids;if(!decode_recipe_book_remove779(payload,ids)){g.update_server_recipes({},true);return WR::unsupported;}
            return g.remove_server_recipes(ids)?WR::handled:WR::limit;
        }
        int32_t window=0;ServerRecipeEntry display;
        if(!decode_ghost_recipe779(payload,window,display,read_template,&protocol))return WR::unsupported;
        return g.server_ghost_recipe(window,std::move(display))?WR::handled:WR::ignored;
    }

    if(id==cb_recipes){
        g.set_recipe_catalog({},{}); // fresh server update supersedes prior menu indices
        std::vector<RecipePropertyItems> props;std::vector<StonecutRecipe> recipes;
        uint32_t sets=0,total=0;if(!r.positive(sets)||sets>64)return WR::limit;
        for(uint32_t i=0;i<sets;++i){RecipePropertyItems row;uint32_t n=0;
            if(!r.string(row.name,256)||row.name.empty()||!r.positive(n)||n>8192||total+n>32768)return WR::malformed;
            if(std::any_of(props.begin(),props.end(),[&](const auto& x){return x.name==row.name;}))return WR::malformed;
            total+=n;row.ids.reserve(n);for(uint32_t j=0;j<n;++j){if(!r.registry(RegistryDomain::item,a)||!a)return WR::malformed;row.ids.push_back(a);}props.push_back(std::move(row));
        }
        uint32_t entries=0;if(!r.positive(entries)||entries>4096)return WR::limit;recipes.reserve(entries);
        for(uint32_t i=0;i<entries;++i){StonecutRecipe row;uint32_t n=0,type=0;
            if(!r.positive(n)||n>8193)return WR::malformed;
            if(!n){if(!r.string(row.input_tag,256)||row.input_tag.empty())return WR::malformed;}
            else {--n;if(!n||total+n>65536)return WR::limit;total+=n;row.input_ids.reserve(n);for(uint32_t j=0;j<n;++j){if(!r.registry(RegistryDomain::item,a)||!a)return WR::malformed;row.input_ids.push_back(a);}}
            if(!r.positive(type)||!r.registry(RegistryDomain::item,a)||!a)return WR::malformed;
            if(type==4)row.result={a,1,true};
            else if(type==5){if(!r.positive(b)||!b||b>65535||!r.positive(n)||!r.positive(c))return WR::malformed;if(n||c)return WR::unsupported;row.result={a,int32_t(b),true};}
            else return WR::unsupported; // do not silently shift selectable recipe indices
            recipes.push_back(std::move(row));
        }
        if(!r.end())return WR::malformed;
        g.set_recipe_catalog(std::move(props),std::move(recipes));return WR::handled;
    }
    if(id==cb_block_ack){
        if(!r.positive(a)||!r.end())return WR::malformed;
        return g.server_block_ack(int32_t(a))?WR::handled:WR::ignored;
    }
    if(id==cb_add){
        EntityState e{};uint8_t head=0;uint32_t data=0;
        if(r.protocol==767){
            uint32_t raw;if(!r.positive(a)||!read_uuid(r,e.uuid)||!r.positive(raw)||!r.vec(e.position)||!r.byte(p)||!r.byte(y)||!r.byte(head)||!r.var(data)||!read_velocity767(r,e.velocity)||!r.end())return WR::malformed;
            if(!r.translate(RegistryDomain::entity_type,raw,b))return WR::unsupported;
        }else if(!r.positive(a)||!read_uuid(r,e.uuid)||!r.registry(RegistryDomain::entity_type,b)||!r.vec(e.position)||!r.lpvec(e.velocity)||
           !r.byte(p)||!r.byte(y)||!r.byte(head)||!r.var(data)||!r.end())return WR::malformed;
        e.id=int32_t(a);e.type=b;survival_.erase(e.id);e.pitch=signed_angle(p);e.yaw=angle(y);e.head_yaw=angle(head);e.velocity_known=true;
        if(!g.upsert_entity(e))return WR::limit;
        auto& spawned=survival_[e.id];spawned.spawn_initialized=true;spawned.spawn_data_known=true;std::memcpy(&spawned.spawn_data,&data,4);
        // Factual matching Vanilla falling_block add-entity data is block state.
        if(e.type==52){uint32_t canonical;if(r.translate(RegistryDomain::block_state,data,canonical)&&canonical<37840){spawned.spawn_block_state_known=true;spawned.spawn_block_state=canonical;}}
        if(g.vehicle_id()==e.id)g.server_vehicle(e.id,vehicle_authorized(g,e.id));
        return WR::handled;
    }
    if(id==cb_motion||id==cb_impulse){
        Vec3 motion{};if(!r.positive(a)||(r.protocol==767?!read_velocity767(r,motion):!r.lpvec(motion))||!r.end())return WR::malformed;
        return (int32_t(a)==local_id_?g.server_player_motion(motion,id==cb_impulse):g.server_entity_motion(int32_t(a),motion,id==cb_impulse))?WR::handled:WR::ignored;
    }
    if(id==cb_merchant){
        uint32_t window=0,count=0;if(!r.positive(window)||!window)return WR::malformed;
        if(!(g.merchant_container()&&g.container_id()==int32_t(window))&&!(pending_container_==int32_t(window)&&pending_type_==20))return WR::ignored;
        g.set_merchant_offers(int32_t(window),{},{}); // fresh update supersedes prior offer list
        if(!r.positive(count)||count>256)return WR::limit;
        std::vector<MerchantOffer> offers;offers.reserve(count);
        auto cost=[&](ItemStack& item)->WR{
            uint32_t id=0,n=0,predicates=0;if(!r.registry(RegistryDomain::item,id)||!id||!r.positive(n)||!n||n>65535||!r.positive(predicates))return WR::malformed;
            if(predicates)return WR::unsupported; // exact default predicate only, non-delimited values
            item={id,int32_t(n),true};return WR::handled;
        };
        auto signed32=[&](int32_t& v){uint64_t q=0;if(!r.be(q,4))return false;uint32_t bits=uint32_t(q);std::memcpy(&v,&bits,4);return true;};
        for(uint32_t i=0;i<count;++i){MerchantOffer row{};bool second=false;
            auto status=cost(row.base_a);if(status!=WR::handled)return status;
            status=read_slot(r,row.result,false,false);if(status!=WR::handled)return status;if(!row.result.count)return WR::unsupported; // gameplay resolves exact observed component hashes before admission
            if(!r.boolean(second))return WR::malformed;
            if(second){status=cost(row.cost_b);if(status!=WR::handled)return status;}
            if(!r.boolean(row.out_of_stock)||!signed32(row.uses)||!signed32(row.max_uses)||!signed32(row.xp)||!signed32(row.special_price)||!r.fp(row.price_multiplier)||!signed32(row.demand)||
               row.uses<0||row.max_uses<=0||row.uses>1000000||row.max_uses>1000000||row.xp<0||row.price_multiplier<0||row.price_multiplier>1000)return WR::malformed;
            offers.push_back(row);
        }
        MerchantStatus status{};if(!r.positive(a)||!r.positive(b)||!r.boolean(status.show_progress)||!r.boolean(status.can_restock)||!r.end())return WR::malformed;
        status.level=int32_t(a);status.xp=int32_t(b);return g.set_merchant_offers(int32_t(window),std::move(offers),status)?WR::handled:WR::limit;
    }
    if(id==cb_position_sync){
        Vec3 pos{};float yaw=0,pitch=0,head=0;bool ground=false,immediate=false;
        std::vector<EntityPathStep> path;
        if(!r.positive(a)||!r.positive(b))return WR::malformed;
        if(b==0){if(!r.vec(pos))return WR::malformed;}
        else if(b==1){
            uint32_t count=0;if(!r.positive(count)||!count||count>64)return WR::limit;
            uint32_t previous=0;path.reserve(count);
            for(uint32_t i=0;i<count;++i){
                uint32_t tick=0;
                if(!r.vec(pos)||!r.positive(tick)||tick>1200||(i&&tick<previous))return WR::malformed;
                previous=tick;path.push_back({pos,tick});
            }
            if(!r.boolean(immediate))return WR::malformed;
        }else return WR::unsupported;
        if(!r.fp(yaw)||!r.fp(pitch)||!r.fp(head)||!r.boolean(ground)||!r.end())return WR::malformed;
        EntityState e{};if(!find_entity(g,a,e))return WR::ignored;
        e.position=pos;e.yaw=yaw;e.pitch=pitch;e.head_yaw=head;e.on_ground=ground;
        return (path.empty()?g.upsert_entity(e):g.server_entity_path(e,path,immediate))?WR::handled:WR::limit;
    }
    if(id==cb_move||id==cb_move_rot||id==cb_rotate){
        bool ground=false,immediate=false;Vec3 delta{};bool has_pos=id!=cb_rotate,has_rot=id!=cb_move;
        std::vector<EntityPathStep> deltas;
        if(!r.positive(a))return WR::malformed;
        if(has_pos){
            if(!r.positive(b))return WR::malformed;
            uint32_t steps=b>>1;ground=(b&1)!=0;
            if(steps>64)return WR::limit;
            if(!steps){if(!read_delta(r,delta))return WR::malformed;}
            else {
                if(!r.boolean(immediate))return WR::malformed;
                deltas.reserve(steps);uint32_t previous=0;
                for(uint32_t i=0;i<steps;++i){Vec3 d{};uint32_t tick=0;
                    if(!r.positive(tick)||tick>1200||(i&&tick<previous)||!read_delta(r,d))return WR::malformed;
                    previous=tick;deltas.push_back({d,tick});
                }
            }
        }else if(!r.boolean(ground))return WR::malformed;
        if(has_rot&&(!r.byte(y)||!r.byte(p)))return WR::malformed;
        if(!r.end())return WR::malformed;
        EntityState e{};
        if(!find_entity(g,a,e))return WR::ignored;
        if(has_rot){e.yaw=angle(y);e.pitch=signed_angle(p);}
        e.on_ground=ground;
        if(!has_pos)return g.server_entity_rotation(int32_t(a),e.yaw,e.pitch,ground)?WR::handled:WR::limit;
        if(deltas.empty()){e.position=decode_entity_delta(e.position,delta);return g.upsert_entity(e)?WR::handled:WR::limit;}
        // Decode each step against the preceding exact rounded position.
        // The authoritative endpoint remains distinct from visual interpolation.
        for(auto& step:deltas){e.position=decode_entity_delta(e.position,step.position);step.position=e.position;}
        return g.server_entity_path(e,deltas,immediate)?WR::handled:WR::limit;
    }
    if(id==cb_teleport){
        EntityState e{};Vec3 pos{},velocity{};float yaw=0,pitch=0;uint64_t rel=0;bool ground=false;
        if(r.protocol==767){
            uint8_t ry,rp;if(!r.positive(a)||!r.vec(pos)||!r.byte(ry)||!r.byte(rp)||!r.boolean(ground)||!r.end())return WR::malformed;
            if(!find_entity(g,a,e))return WR::ignored;
            e.position=pos;e.yaw=angle(ry);e.pitch=signed_angle(rp);e.on_ground=ground;e.velocity_known=false;
            return g.upsert_entity(e,true)?WR::handled:WR::limit;
        }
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
    if(id==110){
        if(!r.positive(a)||!r.positive(b)||b>64)return WR::unsupported;
        const int32_t vehicle=int32_t(a);std::vector<int32_t> riders;std::set<int32_t> seen;
        for(uint32_t n=0;n<b;++n){
            if(!r.positive(c)||c==a||!seen.insert(int32_t(c)).second)return WR::malformed;
            riders.push_back(int32_t(c));
        }
        if(!r.end())return WR::malformed;
        // Reject impossible ancestry cycles before changing current state.
        for(int32_t rider:riders){
            int32_t parent=vehicle;size_t depth=0;
            while(parent>=0){
                if(parent==rider||++depth>passengers_.size()+1)return WR::unsupported;
                parent=vehicle_of(parent);
            }
            if(parent==rider)return WR::unsupported;
        }
        auto next=passengers_;next.erase(vehicle);
        for(auto it=next.begin();it!=next.end();){
            auto& list=it->second;
            list.erase(std::remove_if(list.begin(),list.end(),[&](int32_t id){return seen.count(id)!=0;}),list.end());
            if(list.empty())it=next.erase(it);else ++it;
        }
        if(!riders.empty())next[vehicle]=std::move(riders);
        size_t total=0;for(const auto& e:next)total+=e.second.size();
        if(next.size()>Gameplay::max_entities||total>Gameplay::max_entities*4)return WR::unsupported;
        passengers_=std::move(next);const int32_t new_local=vehicle_of(local_id_);
        if(local_id_>=0&&!g.server_vehicle(new_local,vehicle_authorized(g,new_local)))return WR::unsupported;
        return WR::handled;
    }
    if(id==103){
        uint64_t source,dest;if(!r.be(source,4)||!r.be(dest,4)||source>INT32_MAX||dest>INT32_MAX||source==dest||!r.end())return WR::malformed;
        if(!dest)leashes_.erase(int32_t(source));
        else if(leashes_.size()<Gameplay::max_entities||leashes_.count(int32_t(source)))leashes_[int32_t(source)]=int32_t(dest);
        else return WR::unsupported;
        return WR::handled;
    }
    if(id==59){
        Vec3 position;float yaw,pitch;if(!r.vec(position)||!r.fp(yaw)||!r.fp(pitch)||!r.end())return WR::malformed;
        EntityState vehicle;const int32_t mount=g.vehicle_id();
        if(mount<0||!find_entity(g,uint32_t(mount),vehicle))return WR::ignored;
        if(vehicle_of(local_id_)!=mount)return WR::ignored;
        return g.server_vehicle_correction(mount,position,yaw,pitch)?WR::handled:WR::unsupported;
    }
    if(id==cb_remove){
        if(!r.positive(a)||a>Gameplay::max_entities*4)return WR::limit;
        std::vector<uint32_t> ids;ids.reserve(a);
        for(uint32_t i=0;i<a;++i){if(!r.positive(b))return WR::malformed;ids.push_back(b);}
        if(!r.end())return WR::malformed;
        for(auto v:ids){
            const int32_t removed=int32_t(v);g.remove_entity(removed);survival_.erase(removed);if(camera_entity_==removed)camera_entity_=-1;
            passengers_.erase(removed);leashes_.erase(removed);
            for(auto it=passengers_.begin();it!=passengers_.end();){
                auto& list=it->second;list.erase(std::remove(list.begin(),list.end(),removed),list.end());
                if(list.empty())it=passengers_.erase(it);else ++it;
            }
            for(auto it=leashes_.begin();it!=leashes_.end();)if(it->second==removed)it=leashes_.erase(it);else ++it;
        }
        if(local_id_>=0){const int32_t mount=vehicle_of(local_id_);g.server_vehicle(mount,vehicle_authorized(g,mount));}
        return WR::handled;
    }
    if(id==cb_held){
        if(!r.positive(a)||!r.end()||a>=9)return WR::malformed;
        return g.server_held_slot(int32_t(a))?WR::handled:WR::limit;
    }
    if(id==23){std::string group;uint32_t ticks;
        if(!r.string(group,192)||!item_resource_key(group)||!r.positive(ticks)||!r.end())return WR::unsupported;
        return g.server_item_cooldown(group,int32_t(ticks))?WR::handled:WR::unsupported;
    }
    if(id==70){
        std::string message;if(!r.positive(a)||!read_notice(r,message,nullptr)||!r.end())return WR::unsupported;
        if(int32_t(a)!=local_id_)return WR::ignored;
        bool partial=false;death_message_=book_display_text(message,1024,true,partial);return WR::handled;
    }
    if(id==75){
        float yaw,pitch;bool relative_yaw,relative_pitch;
        if(!r.fp(yaw)||!r.boolean(relative_yaw)||!r.fp(pitch)||!r.boolean(relative_pitch)||!r.end())return WR::malformed;
        return g.server_rotation(yaw,relative_yaw,pitch,relative_pitch)?WR::handled:WR::ignored;
    }
    if(id==73){
        uint32_t from,to=0,entity=0;Vec3 target;bool at_entity;
        if(!r.positive(from)||from>1||!r.vec(target)||!r.boolean(at_entity)||(at_entity&&(!r.positive(entity)||!r.positive(to)||to>1))||!r.end())return WR::malformed;
        if(at_entity&&to==0){EntityState observed;if(find_entity(g,entity,observed))target=observed.position;}
        // The packet explicitly includes the actual server anchor coordinates.
        // Use them when eye-height/model is unknown; never invent anatomy.
        return g.server_look_at(target,from==1)?WR::handled:WR::ignored;
    }
    if(id==78){
        RecipeBookSettings779 settings;
        for(size_t i=0;i<4;++i)if(!r.boolean(settings.open[i])||!r.boolean(settings.filtering[i]))return WR::unsupported;
        if(!r.end())return WR::unsupported;
        settings.known=true;recipe_settings_=settings;return WR::handled;
    }
    if(id==96){
        if(!r.positive(a)||!r.end())return WR::malformed;
        camera_entity_=int32_t(a)==local_id_?-1:int32_t(a);return WR::handled;
    }
    if(id==cb_experience){
        PlayerVitals v=vitals_;
        if(!r.fp(v.experience_progress)||v.experience_progress<0||v.experience_progress>1||
           !r.positive(v.experience_level)||!r.positive(v.experience_total)||!r.end())return WR::malformed;
        v.experience_known=true;vitals_=v;g.server_experience_level(v.experience_level);return WR::handled;
    }
    if(id==cb_health){
        PlayerVitals v=vitals_;if(!r.fp(v.health)||!r.positive(v.food)||!r.fp(v.saturation)||!r.end()||
            v.health<0||v.health>100000||v.food>1000||v.saturation<0||v.saturation>1000)return WR::malformed;
        if(!g.server_vitals(v.health,v.food,v.saturation))return WR::malformed;
        v.known=true;vitals_=v;if(v.health>0)death_message_.clear();return WR::handled;
    }
    // Optional presentation packets must not disconnect an otherwise valid
    // session merely because a richer component is not understood.
    if(id==15){
        bool reset=false;if(!r.boolean(reset)||!r.end())return WR::unsupported;
        notices_.clear(reset);return WR::handled;
    }
    if(id==118){
        std::array<int32_t,3> times{};
        for(auto& t:times){uint64_t raw;if(!r.be(raw,4))return WR::unsupported;
            uint32_t bits=uint32_t(raw);std::memcpy(&t,&bits,4);}
        if(!r.end())return WR::unsupported;
        notices_.timing(times,now);return WR::handled;
    }
    if(id==17){
        CommandTree779 next;if(!next.decode(payload,wire_protocol_)){commands_={};return WR::unsupported;}
        commands_=std::move(next);return WR::handled;
    }
    if(id==32){
        uint32_t ref;if(!r.positive(ref)||ref>128)return WR::unsupported;ChatSignature779 signature{};
        if(ref==0){if(r.b.size()-r.p!=signature.size())return WR::unsupported;std::copy_n(r.b.data()+r.p,signature.size(),signature.begin());r.skip(signature.size());}
        else {if(!r.end()||size_t(ref-1)>=chat_cache_.size())return WR::unsupported;signature=chat_cache_[ref-1];}
        if(!r.end())return WR::unsupported;
        auto found=std::find_if(signed_chat_rows_.begin(),signed_chat_rows_.end(),[&](const SignedChatRow& row){return row.signature==signature;});
        if(found==signed_chat_rows_.end())return WR::ignored;
        const auto row=*found;signed_chat_rows_.erase(found);
        if(row.action_revision)chat_actions_.erase(std::remove_if(chat_actions_.begin(),chat_actions_.end(),[&](const ChatActionRecord779& action){return action.revision==row.action_revision;}),chat_actions_.end());
        if(!g.delete_chat(row.row_revision))return WR::ignored;
        if(last_chat_row_==row.row_revision)notices_.chat("[message deleted by server]",now);
        return WR::handled;
    }
    if(id==34||id==67){
        std::string message,name,target,body;bool has_target=false,modified=false,signed_message=false;uint32_t type=0,filter=0,index=0;
        uint64_t stamp=0,salt=0;PlayerUuid779 sender{};ChatSignature779 sig{};
        std::vector<ChatAction779> actions;
        std::vector<ChatSignature779> history;
        bool resolved=true,trusted_message=false;
        if(id==34){if(!read_notice(r,message,&actions))return WR::unsupported;}
        else {
            uint32_t n;
            if((r.protocol!=767&&!r.positive(n))||!read_uuid(r,sender)||!r.positive(index)||!r.boolean(signed_message))return WR::unsupported;
            if(signed_message){if(r.b.size()-r.p<sig.size())return WR::unsupported;std::copy_n(r.b.data()+r.p,sig.size(),sig.begin());r.skip(sig.size());}
            if(!r.string(body,chat_max_bytes)||!valid_chat_utf8(body,chat_max_units,true)||!r.be(stamp,8)||!r.be(salt,8)||!r.positive(n)||n>20)return WR::unsupported;
            message=body;
            for(uint32_t i=0;i<n;++i){
                uint32_t ref;if(!r.positive(ref)||ref>128)return WR::unsupported;
                if(ref==0){ChatSignature779 literal{};if(r.b.size()-r.p<literal.size())return WR::unsupported;
                    std::copy_n(r.b.data()+r.p,literal.size(),literal.begin());r.skip(literal.size());history.push_back(literal);}
                else if(size_t(ref-1)<chat_cache_.size())history.push_back(chat_cache_[ref-1]);
                else resolved=false;
            }
            if(!r.boolean(modified))return WR::unsupported;
            if(modified){message.clear();if(!read_notice(r,message,&actions))return WR::unsupported;}
            if(!r.positive(filter)||filter>2)return WR::unsupported;
            if(filter==2){uint32_t words;if(!r.positive(words)||words>16||!r.skip(words*8))return WR::unsupported;message="[filtered message]";actions.clear();}
        }
        if(!r.positive(type)||!type||!read_notice(r,name)||!r.boolean(has_target)||(has_target&&!read_notice(r,target))||!r.end())return WR::unsupported;
        std::string plain;
        if(id==67){
            // Cache packed references by exact protocol order. Last-seen and
            // current signature are newest; preserve older entries not in the
            // incoming message. An unresolved reference invalidates cache.
            if(resolved){
                auto next=history;if(signed_message)next.push_back(sig);
                std::vector<ChatSignature779> cache;cache.reserve(128);
                for(auto it=next.rbegin();it!=next.rend();++it)cache.push_back(*it);
                for(const auto& old:chat_cache_)if(cache.size()<128&&std::find(next.begin(),next.end(),old)==next.end())cache.push_back(old);
                chat_cache_=std::move(cache);
            }else chat_cache_.clear();
            if(signed_message){chat_signature_present_=true;chat_signature_=sig;}
            plain="[unverified] ";
#ifdef VOXELLINK_TRANSPORT_CRYPTO
            auto player=multiplayer_info_.players.find(sender);
            if(signed_message&&resolved&&player!=multiplayer_info_.players.end()&&!player->second.chat_key.empty()){
                auto& p=player->second;
                Bytes content;put_be(content,1,4);content.insert(content.end(),sender.begin(),sender.end());
                content.insert(content.end(),p.chat_session.begin(),p.chat_session.end());put_be(content,index,4);
                put_be(content,salt,8);put_be(content,stamp/1000,8);put_be(content,body.size(),4);
                content.insert(content.end(),body.begin(),body.end());put_be(content,history.size(),4);
                for(const auto& entry:history)content.insert(content.end(),entry.begin(),entry.end());
                const bool valid=(!p.chat_index_known||index>p.chat_last_index)&&verify_rsa_signature779(p.chat_key,content,sig.data(),sig.size());
                if(valid){
                    p.chat_index_known=true;p.chat_last_index=index;
                    // Certificate trust is distinct from mathematical body verification.
                    Bytes certificate(sender.begin(),sender.end());put_be(certificate,p.chat_expiry,8);
                    certificate.insert(certificate.end(),p.chat_key.begin(),p.chat_key.end());
                    const auto epoch=std::time(nullptr);
                    bool trusted=epoch>0&&stamp<=p.chat_expiry&&uint64_t(epoch)*1000<=p.chat_expiry&&
                        stamp/1000+420>=uint64_t(epoch)&&stamp/1000<=uint64_t(epoch)+120;
                    trusted=trusted&&std::any_of(chat_roots_.begin(),chat_roots_.end(),[&](const Bytes& root){return verify_rsa_signature779(root,certificate,p.chat_certificate.data(),p.chat_certificate.size(),true);});
                    trusted_message=trusted;
                    if(trusted&&!modified&&!filter){plain="[verified signature] ";name=p.name;target.clear();has_target=false;}
                    else if(modified||filter)plain="[modified/filtered] ";
                    else plain="[signature valid; identity unverified] ";
                }else plain="[invalid signature] ";
            }
#endif
            if(filter==1)return WR::handled;
        }
        plain+=name;if(has_target&&!target.empty())plain+=" -> "+target;plain+=": ";plain+=message;
        if(plain.size()>1024){size_t end=1024;while(end&&(static_cast<uint8_t>(plain[end])&0xc0)==0x80)--end;plain.resize(end);}
        for(char& ch:plain)if(static_cast<unsigned char>(ch)<32||static_cast<unsigned char>(ch)==127)ch=' ';
        uint64_t row=0;if(!g.receive_chat(plain,&row))return WR::unsupported;
        last_chat_row_=row;chat_visible_=true;notices_.chat(plain,now);const auto action=record_chat_actions(plain,std::move(actions));
        if(id==67&&signed_message&&trusted_message){if(signed_chat_rows_.size()>=128)signed_chat_rows_.erase(signed_chat_rows_.begin());signed_chat_rows_.push_back({sig,row,action});}
        return WR::handled;
    }
    if(id==90||id==115||id==117||id==cb_chat){
        std::string plain;bool overlay=false;std::vector<ChatAction779> actions;
        if(!read_notice(r,plain,id==cb_chat?&actions:nullptr)||(id==cb_chat&&!r.boolean(overlay))||!r.end())return WR::unsupported;
        if(plain.size()>1024)return WR::unsupported;
        // Never feed controls from server text into the local console.
        for(char& ch:plain)if(static_cast<unsigned char>(ch)<32||static_cast<unsigned char>(ch)==127)ch=' ';
        if(id==90||overlay)notices_.action(plain,now);
        else if(id==115)notices_.subtitle(plain);
        else if(id==117)notices_.title(plain,now);
        else if(!plain.empty()){
            if(!g.receive_chat(plain,&last_chat_row_))return WR::unsupported;
            notices_.chat(plain,now);record_chat_actions(plain,std::move(actions));
        }
        return WR::handled;
    }
    if((id==43&&(wire_protocol_==778||wire_protocol_==779))||(id==200&&wire_protocol_==767)){
        uint64_t raw_entity=0;
        if(!r.positive(a)||!a||!r.positive(b)||b>5||!r.be(raw_entity,4)||raw_entity>INT32_MAX||!r.end())return WR::malformed;
        EntityState entity{};if(!find_entity(g,uint32_t(raw_entity),entity))return WR::unsupported;
        const auto kind=mount_kind779(entity.type);if(!kind||(kind==2&&b))return WR::unsupported;
        if(g.container_id()>=0)g.server_close_container(g.container_id());
        if(!g.open_mount_container(int32_t(a),0,uint8_t(b),int32_t(raw_entity),kind))return WR::unsupported;
        pending_container_=int32_t(a);pending_type_=UINT32_MAX-1;title_=kind==1?"Mount inventory":"Nautilus inventory";
        return WR::handled;
    }
    if(id==cb_open){
        std::string title;
        if(!r.positive(a)||a==0||!r.registry(RegistryDomain::menu,b)||!read_chat(r,title)||!r.end())return WR::malformed;
        if(g.container_id()>=0)g.server_close_container(g.container_id());
        pending_container_=int32_t(a);pending_type_=b;title_=title.substr(0,256);
        if(b==20)g.set_merchant_offers(int32_t(a),{},{});
        for(char& ch:title_)if(static_cast<unsigned char>(ch)<32||static_cast<unsigned char>(ch)==127)ch='?';
        return WR::handled;
    }
    if(id==cb_close){
        if(!r.positive(a)||!r.end())return WR::malformed;
        if(int32_t(a)==pending_container_){pending_container_=-1;title_.clear();pending_type_=0;}
        g.server_close_container(int32_t(a));return WR::handled;
    }
    if(id==cb_content){
        if(wire_protocol_==767){uint8_t window;if(!r.byte(window)||window>127)return WR::malformed;a=window;}else if(!r.positive(a))return WR::malformed;
        if(!r.positive(b)||b>32767||!r.positive(c)||!c||c>Gameplay::max_slots)return WR::malformed;
        if(a!=0&&int32_t(a)!=g.container_id()&&int32_t(a)!=pending_container_)return WR::ignored;
        // Parse background inventory separately from the active menu.
        std::vector<ItemStack> slots(c);ItemStack cursor{}; // bounded transient heap, avoid native stack growth with known patches
        for(uint32_t i=0;i<c;++i){WR s=read_slot(r,slots[i]);if(s!=WR::handled){g.invalidate_container(int32_t(a));return s;}}
        WR s=read_slot(r,cursor);if(s!=WR::handled){g.invalidate_container(int32_t(a));return s;}
        if(!r.end()){g.invalidate_container(int32_t(a));return WR::malformed;}
        if(a==0&&g.container_id()>0)return g.player_inventory_snapshot(int32_t(b),slots.data(),c)?WR::handled:WR::ignored;
        if(g.container_id()==int32_t(a)&&g.mount_container()&&c!=38+3*uint32_t(g.mount_columns())){g.invalidate_container(int32_t(a));return WR::malformed;}
        if(g.container_id()!=int32_t(a)){
            // Exact vanilla 779 menu registry generic_9x1 .. generic_9x6.
            // Accept the ordinary unrestricted layout only with matching content length.
            size_t chest=0;
            if(a>0&&pending_container_==int32_t(a)){
                const size_t storage=pending_type_<=5?9*(pending_type_+1):pending_type_==6?9:pending_type_==17?5:pending_type_==21?27:0;
                if(storage&&c==storage+36)chest=storage;
            }
            if(!g.open_container(int32_t(a),int32_t(b),c,chest,pending_container_==int32_t(a)?pending_type_:UINT32_MAX))return WR::limit;
        }
        if(!g.container_snapshot(int32_t(a),int32_t(b),slots.data(),c,cursor))return WR::ignored;
        if(pending_container_==int32_t(a))pending_container_=-1;
        return WR::handled;
    }
    if(id==cb_property){
        int32_t key=0,value=0;if(!r.positive(a)||!r.short_s(key)||!r.short_s(value)||!r.end())return WR::malformed;
        return g.container_property(int32_t(a),key,value)?WR::handled:WR::ignored;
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
        if(wire_protocol_==767){
            uint8_t window;if(!r.byte(window)||!r.positive(b)||b>32767||!r.short_s(slot))return WR::unsupported;
            if(window==255){if(slot!=-1)return WR::unsupported;auto status=read_slot(r,item);if(status!=WR::handled||!r.end())return WR::unsupported;return g.server_cursor(item)?WR::handled:WR::ignored;}
            if(window==254){if(slot<0||slot>40)return WR::unsupported;size_t menu=slot<9?36+slot:slot<36?slot:slot<40?44-slot:45;
                auto status=read_slot(r,item);if(status!=WR::handled||!r.end()){g.invalidate_player_inventory_slot(menu);return WR::unsupported;}return g.server_player_inventory_slot(menu,item)?WR::handled:WR::ignored;}
            if(window>127||slot<0)return WR::unsupported;
            a=window;
        }else if(!r.positive(a)||!r.positive(b)||b>32767||!r.short_s(slot)||slot<0)return WR::unsupported;
        WR s=read_slot(r,item);if(s!=WR::handled){g.invalidate_container(int32_t(a));return s;}
        if(!r.end()){g.invalidate_container(int32_t(a));return WR::malformed;}
        if(a==0&&g.container_id()!=0)return g.player_inventory_slot(int32_t(b),size_t(slot),item)?WR::handled:WR::ignored;
        return g.container_slot(int32_t(a),int32_t(b),size_t(slot),item)?WR::handled:WR::ignored;
    }
    return WR::ignored;
}
}
