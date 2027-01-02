#include "legacy_recipe_wire_767.hpp"
#include "mods.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <set>
namespace mc {
namespace {
constexpr size_t packet_cap=4*1024*1024,recipe_cap=4096,alternative_cap=262144;
constexpr const char* serializers[]={
 "minecraft:crafting_shaped","minecraft:crafting_shapeless","minecraft:crafting_special_armordye",
 "minecraft:crafting_special_bookcloning","minecraft:crafting_special_mapcloning","minecraft:crafting_special_mapextending",
 "minecraft:crafting_special_firework_rocket","minecraft:crafting_special_firework_star","minecraft:crafting_special_firework_star_fade",
 "minecraft:crafting_special_tippedarrow","minecraft:crafting_special_bannerduplicate","minecraft:crafting_special_shielddecoration",
 "minecraft:crafting_special_shulkerboxcoloring","minecraft:crafting_special_suspiciousstew","minecraft:crafting_special_repairitem",
 "minecraft:smelting","minecraft:blasting","minecraft:smoking","minecraft:campfire_cooking","minecraft:stonecutting",
 "minecraft:smithing_transform","minecraft:smithing_trim","minecraft:crafting_decorated_pot"};
struct Reader {
 const std::vector<uint8_t>& bytes;size_t pos=0;bool ok=true;
 uint8_t byte(){if(pos>=bytes.size()){ok=false;return 0;}return bytes[pos++];}
 uint32_t var(){uint32_t value=0;for(unsigned i=0;i<5;++i){auto b=byte();if(!ok||(i==4&&(b&0xf8))){ok=false;return 0;}value|=uint32_t(b&127)<<(i*7);if(!(b&128)){if(i&&!(b&127))ok=false;return value;}}ok=false;return 0;}
 bool boolean(){auto b=byte();if(b>1)ok=false;return b==1;}
 float f32(){uint32_t bits=0;for(int i=0;i<4;++i)bits=(bits<<8)|byte();float f;std::memcpy(&f,&bits,4);if(!std::isfinite(f))ok=false;return f;}
 std::string str(size_t cap){size_t n=var();if(!ok||n>cap||n>bytes.size()-pos){ok=false;return {};}std::string value(reinterpret_cast<const char*>(bytes.data()+pos),n);pos+=n;return value;}
 std::string id(){auto s=str(mod_max_id);if(!valid_mod_id(s))ok=false;return s;}
 bool done()const{return ok&&pos==bytes.size();}
};
bool utf8_group(std::string_view s){
 for(size_t i=0;i<s.size();){uint32_t c=uint8_t(s[i++]);if(c<128){if(c<32||c==127)return false;continue;}
  unsigned n=0;uint32_t minimum=0;if((c&0xe0)==0xc0){n=1;minimum=0x80;c&=31;}else if((c&0xf0)==0xe0){n=2;minimum=0x800;c&=15;}else if((c&0xf8)==0xf0){n=3;minimum=0x10000;c&=7;}else return false;
  if(n>s.size()-i)return false;
  while(n--){auto b=uint8_t(s[i++]);if((b&0xc0)!=0x80)return false;c=(c<<6)|(b&63);}
  if(c<minimum||c>0x10ffff||(c>=0xd800&&c<=0xdfff))return false;
 }return true;
}
void put_var(std::vector<uint8_t>& out,uint32_t v){do{out.push_back(uint8_t(v&127)|(v>127?128:0));v>>=7;}while(v);}
bool default_item(const ItemStack& s){return s.complete&&s.hashable()&&s.item&&s.count>0&&s.count<=99;}
}
bool vanilla_recipe_serializer_767(uint32_t raw,std::string& canonical){if(raw>=sizeof(serializers)/sizeof(*serializers))return false;canonical=serializers[raw];return true;}
bool LegacyRecipeCatalog767::decode(const std::vector<uint8_t>& bytes,LegacyRecipeSlot767 slot,LegacyRecipeSerializer767 serializer,void* context){
 clear();error_=LegacyRecipeError767::malformed;
 if(!slot||!serializer||bytes.empty()||bytes.size()>packet_cap||revision_==UINT64_MAX){if(bytes.size()>packet_cap)error_=LegacyRecipeError767::oversize;return false;}
 Reader r{bytes};auto count=r.var();if(!r.ok||count>recipe_cap){error_=LegacyRecipeError767::oversize;return false;}
 std::vector<LegacyRecipeRecord767> next;next.reserve(count);size_t total=0,retained=size_t(count)*sizeof(LegacyRecipeRecord767);
 auto raw_slot=[&](ItemStack& s)->bool{
    auto before=r.pos;if(!r.ok||!slot(context,bytes,r.pos,s)||r.pos<=before||r.pos>bytes.size()||!s.item||s.item>0x7fffffffu||s.count<=0||s.count>99){error_=LegacyRecipeError767::slot_decode;r.ok=false;return false;}return true;
 };
 for(uint32_t i=0;i<count;++i){
    LegacyRecipeRecord767 rec;rec.fact.id=r.id();auto raw=r.var();
    if(!r.ok)return false;
    if(!serializer(context,raw,rec.fact.serializer)){error_=LegacyRecipeError767::unsupported_serializer;return false;}
    if(!valid_mod_id(rec.fact.serializer)){error_=LegacyRecipeError767::unsupported_serializer;return false;}
    auto found=std::find_if(std::begin(serializers),std::end(serializers),[&](const char* name){return rec.fact.serializer==name;});
    if(found==std::end(serializers)){error_=LegacyRecipeError767::unsupported_serializer;refused_serializer_=rec.fact.serializer;return false;}
    unsigned kind=unsigned(found-std::begin(serializers));rec.exact=true;rec.fact.kind=2;rec.fact.category=1;
    auto group=[&](){rec.group=r.str(1024);if(!r.ok||!utf8_group(rec.group))r.ok=false;};
    auto category=[&](unsigned max){auto value=r.var();if(value>max)r.ok=false;rec.book_category=uint8_t(value);};
    auto ingredient=[&](bool empty)->bool{
       uint32_t n=r.var();if(!r.ok||n>512||n>alternative_cap-total||(!empty&&!n)){r.ok=false;return false;}
       total+=n;NativeRecipeIngredient g;g.remainder=n?UINT32_MAX:0;g.alternatives.reserve(n);
       for(uint32_t j=0;j<n;++j){ItemStack value;if(!raw_slot(value))return false;rec.exact=rec.exact&&default_item(value)&&value.count==1;g.alternatives.push_back(value.item);}
       std::sort(g.alternatives.begin(),g.alternatives.end());g.alternatives.erase(std::unique(g.alternatives.begin(),g.alternatives.end()),g.alternatives.end());
       rec.fact.ingredients.push_back(std::move(g));return true;
    };
    auto result=[&](){ItemStack item;if(!raw_slot(item))return false;rec.exact=rec.exact&&default_item(item);rec.result={item.item,item.count,item.complete};rec.fact.output=item.item;rec.fact.amount=uint16_t(item.count);return true;};
    if(kind==0||kind==1){
       group();category(3);if(!r.ok)return false;rec.fact.kind=uint8_t(kind);rec.fact.category=0;
       uint32_t n=0;if(kind==0){auto w=r.var(),h=r.var();if(!r.ok||!w||!h||w>3||h>3)return false;rec.fact.width=uint8_t(w);rec.fact.height=uint8_t(h);n=w*h;}
       else n=r.var();
       if(!r.ok||!n||n>9)return false;
       bool any=false;for(uint32_t j=0;j<n;++j){if(!ingredient(kind==0))return false;any|=!rec.fact.ingredients.back().alternatives.empty();}
       if(!any||!result())return false;
       if(kind==0)rec.notification=r.boolean();
    }else if(kind>=15&&kind<=18){
       group();category(2);if(!r.ok||!ingredient(false)||!result())return false;
       rec.experience=r.f32();rec.duration=r.var();if(!r.ok||rec.experience<0||rec.experience>1000000||!rec.duration||rec.duration>10000000)return false;
    }else if(kind==19){
       group();if(!r.ok||!ingredient(false)||!result())return false;
    }else if(kind==20||kind==21){
       for(unsigned j=0;j<3;++j)if(!ingredient(true))return false;
       if(kind==20){if(!result())return false;}else rec.exact=false;
    }else {category(3);rec.exact=false;} // exact special codec is category only
    if(!r.ok)return false;
    retained+=rec.fact.id.size()+rec.fact.serializer.size()+rec.group.size()+rec.fact.ingredients.size()*sizeof(NativeRecipeIngredient);
    for(auto& g:rec.fact.ingredients)retained+=g.alternatives.capacity()*sizeof(uint32_t);
    if(retained>8*1024*1024){error_=LegacyRecipeError767::oversize;return false;}
    next.push_back(std::move(rec));
 }
 if(!r.done())return false;
 std::sort(next.begin(),next.end(),[](auto& a,auto& b){return a.fact.id<b.fact.id;});
 for(size_t i=0;i<next.size();++i){if(i&&next[i-1].fact.id==next[i].fact.id)return false;next[i].display_id=uint32_t(i+1);}
 rows_.swap(next);valid_=true;error_=LegacyRecipeError767::none;return true;
}
const LegacyRecipeRecord767* LegacyRecipeCatalog767::find(std::string_view id)const{
 auto p=std::lower_bound(rows_.begin(),rows_.end(),id,[](const auto& a,std::string_view b){return a.fact.id<b;});return p!=rows_.end()&&p->fact.id==id?&*p:nullptr;
}
const LegacyRecipeRecord767* LegacyRecipeCatalog767::find_display(uint32_t id)const{return id&&id<=rows_.size()?&rows_[id-1]:nullptr;}
bool LegacyRecipeCatalog767::display(uint32_t id,ServerRecipeEntry& out)const{
 auto* r=find_display(id);if(!r||!r->fact.amount||!r->fact.output)return false;
 ServerRecipeEntry x;x.id=id;
 if(r->fact.kind==0){x.type=1;x.width=r->fact.width;x.height=r->fact.height;x.category=r->book_category;}
 else if(r->fact.kind==1){x.type=0;size_t n=r->fact.ingredients.size();x.width=n<=4?2:3;x.height=uint8_t((n+x.width-1)/x.width);x.category=r->book_category;}
 else if(r->fact.serializer=="minecraft:smelting"||r->fact.serializer=="minecraft:blasting"||r->fact.serializer=="minecraft:smoking"){
    x.type=2;x.width=2;x.height=1;
    if(r->fact.serializer=="minecraft:smelting")x.category=uint8_t(4+r->book_category);
    else if(r->fact.serializer=="minecraft:blasting")x.category=uint8_t(r->book_category==1?7:8);
    else x.category=9;
 }else if(r->fact.serializer=="minecraft:stonecutting"){x.type=3;x.width=1;x.height=1;x.category=10;}
 else if(r->fact.serializer=="minecraft:smithing_transform"){x.type=4;x.width=3;x.height=1;x.category=11;}
 else return false;
 x.result.icon=r->result;x.result.approximate=!r->exact;
 for(auto& g:r->fact.ingredients){ServerRecipeSlot s;auto n=std::min<size_t>(64,g.alternatives.size());s.alternatives.assign(g.alternatives.begin(),g.alternatives.begin()+n);if(n)s.icon={g.alternatives.front(),1,r->exact};s.approximate=!r->exact||n!=g.alternatives.size();x.ingredients.push_back(std::move(s));}
 if(x.type==2){ServerRecipeSlot fuel;fuel.approximate=true;x.ingredients.push_back(std::move(fuel));}
 out=std::move(x);return true;
}
bool decode_legacy_recipe_book_767(const std::vector<uint8_t>& bytes,LegacyRecipeBookDelta767& out){
 if(bytes.empty()||bytes.size()>packet_cap)return false;
 Reader r{bytes};LegacyRecipeBookDelta767 x;auto action=r.var();if(!r.ok||action>2)return false;x.action=uint8_t(action);
 for(auto& b:x.settings)b=r.boolean();
 auto list=[&](std::vector<std::string>& values){auto count=r.var();if(!r.ok||count>recipe_cap)return false;std::set<std::string> seen;values.reserve(count);for(uint32_t i=0;i<count;++i){auto id=r.id();if(!r.ok||!seen.insert(id).second)return false;values.push_back(std::move(id));}return true;};
 if(!r.ok||!list(x.recipes)||(action==0&&!list(x.highlights))||!r.done())return false;
 out=std::move(x);return true;
}
bool encode_legacy_place_recipe_767(int32_t window,std::string_view key,bool shift,std::vector<uint8_t>& out){
 if(window<0||window>127||!valid_mod_id(key))return false;
 std::vector<uint8_t> x{uint8_t(window)};put_var(x,uint32_t(key.size()));x.insert(x.end(),key.begin(),key.end());x.push_back(uint8_t(shift));out=std::move(x);return true;
}
}
