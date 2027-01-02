#include "native_gameplay_facts.hpp"
#include "mods.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <set>
namespace mc {
namespace {
struct Reader {
    std::istream& in;size_t bytes=0;bool ok=true;
    bool raw(void* out,size_t n){if(!ok||n>native_fact_file_cap-bytes){ok=false;return false;}in.read(static_cast<char*>(out),n);if(!in){ok=false;return false;}bytes+=n;return true;}
    uint8_t u8(){uint8_t v=0;raw(&v,1);return v;}
    uint16_t u16(){uint16_t a=u8(),b=u8();return uint16_t(a<<8|b);}
    uint32_t u32(){uint32_t a=u16(),b=u16();return a<<16|b;}
    float f32(){uint32_t n=u32();float x;std::memcpy(&x,&n,4);if(!std::isfinite(x))ok=false;return x;}
    double f64(){uint64_t a=u32(),b=u32(),n=a<<32|b;double x;std::memcpy(&x,&n,8);if(!std::isfinite(x))ok=false;return x;}
    std::string str(size_t cap){size_t n=u16();if(!ok||n>cap){ok=false;return {};}std::string s(n,'\0');if(n&&!raw(&s[0],n))return {};for(unsigned char c:s)if(c<33||c>126){ok=false;break;}return s;}
};
bool local_id(uint32_t x){return x<=0x7fffffffu;}
bool property_token(std::string_view s){if(s.empty()||s.size()>64)return false;for(char c:s)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;return true;}
bool shape_box(const Box& b){
    return b.min_x>=-.25&&b.max_x<=1.25&&b.min_z>=-.25&&b.max_z<=1.25&&b.min_y>=-.25&&b.max_y<=2&&b.min_x<b.max_x&&b.min_y<b.max_y&&b.min_z<b.max_z&&
      (int(b.min_x<0||b.max_x>1)+int(b.min_y<0||b.max_y>1)+int(b.min_z<0||b.max_z>1)<=1);
}
bool small_unit(float x,float upper){return x==-1||(x>=0&&x<=upper);}
template<typename T>const T* by_id(const std::vector<T>& rows,uint32_t id){auto it=std::lower_bound(rows.begin(),rows.end(),id,[](const T& a,uint32_t b){return a.id<b;});return it!=rows.end()&&it->id==id?&*it:nullptr;}
}
bool NativeGameplayFacts::load(std::istream& in,const NativeCompatibilityIdentity& expected,std::string_view digest,size_t resident_budget){
    clear();error_=NativeFactError::identity;
    if(!expected.valid()||!native_digest(digest,64))return false;
    if(!resident_budget||resident_budget>native_fact_resident_cap){error_=NativeFactError::oversize;return false;}
    error_=NativeFactError::header;
    Reader r{in};char magic[4]{};if(!r.raw(magic,4)||std::memcmp(magic,"NFG1",4))return false;
    auto format=r.u16();if(format<1||format>4)return false;
    NativeGameplayFacts next;next.format_=format;
    auto charge=[&](size_t n){if(n>resident_budget-next.estimated_bytes_){error_=NativeFactError::oversize;return false;}next.estimated_bytes_+=n;return true;};
    if(!charge(sizeof(NativeGameplayFacts)+8192))return false;
    error_=NativeFactError::identity;auto& id=next.identity_;id.protocol=r.u32();id.game_version=r.str(64);id.fabric_loader=r.str(80);id.fabric_api=r.str(80);next.source_sha256_=r.str(64);
    size_t n=r.u16();if(!r.ok||n>native_artifact_cap)return false;
    for(size_t i=0;i<n;++i){NativeArtifactIdentity a;a.mod_id=r.str(64);a.version=r.str(128);a.size=r.u32();a.sha1=r.str(40);a.sha512=r.str(128);id.artifacts.push_back(std::move(a));}
    if(!r.ok||!id.valid()||!(id==expected)||next.source_sha256_!=digest)return false;
    error_=NativeFactError::registry;n=r.u16();if(!r.ok||!n||n>256)return false;
    size_t total_entries=0,total_names=0;
    for(size_t i=0;i<n;++i){
        auto key=r.str(mod_max_id);auto count=r.u32();
        if(!r.ok||!valid_mod_id(key)||next.registries_.count(key)||count>65536-total_entries)return false;
        if(!charge(sizeof(Registry)+key.size()+128+size_t(count)*(sizeof(Entry)+sizeof(std::pair<uint32_t,uint32_t>)+16)))return false;
        Registry d;d.names.reserve(count);d.ids.reserve(count);
        for(uint32_t j=0;j<count;++j){auto number=r.u32();auto name=r.str(mod_max_id);if(!r.ok||!local_id(number)||!valid_mod_id(name)||(j&&d.names.back().name>=name)||name.size()>mod_max_name_bytes-total_names)return false;if(!charge(name.size()+1))return false;total_names+=name.size();d.names.push_back({number,std::move(name)});d.ids.emplace_back(number,j);}
        std::sort(d.ids.begin(),d.ids.end());
        for(size_t j=1;j<d.ids.size();++j)if(d.ids[j-1].first==d.ids[j].first)return false;
        total_entries+=count;next.registries_.emplace(std::move(key),std::move(d));
    }
    // Permit internal queries while constructing the candidate only.
    next.valid_=true;
    error_=NativeFactError::shapes;n=r.u16();if(!r.ok||n>4096)return false;size_t total_boxes=0;
    if(!charge(n*(sizeof(std::vector<Box>)+16)))return false;
    next.shapes_.reserve(n);
    for(size_t i=0;i<n;++i){size_t c=r.u8();if(!r.ok||c>16||c>32768-total_boxes)return false;if(!charge(c*sizeof(Box)))return false;std::vector<Box> v;v.reserve(c);for(size_t j=0;j<c;++j){Box b{r.f64(),r.f64(),r.f64(),r.f64(),r.f64(),r.f64()};if(!r.ok||!shape_box(b))return false;v.push_back(b);}total_boxes+=c;next.shapes_.push_back(std::move(v));}
    auto shape_index=[&](uint16_t v){return v==native_shape_unknown||v<next.shapes_.size();};
    error_=NativeFactError::states;n=r.u32();if(!r.ok||n>16384)return false;
    if(!charge(n*sizeof(NativeBlockFact)))return false;
    next.blocks_.reserve(n);
    size_t property_cells=0,property_values=0,property_total=0;
    for(size_t i=0;i<n;++i){
        NativeBlockFact b;b.id=r.u32();size_t p=r.u8();if(!r.ok||next.name("minecraft:block",b.id).empty()||p>16||(i&&next.blocks_.back().id>=b.id))return false;
        if(p>16384-property_total||!charge(p*(sizeof(NativeProperty)+80)))return false;
        property_total+=p;
        size_t combinations=1;std::set<std::string> props;
        for(size_t j=0;j<p;++j){NativeProperty x;x.name=r.str(64);auto c=r.u16();if(!r.ok||!property_token(x.name)||!props.insert(x.name).second||!c||c>256||combinations>65536/c)return false;if(c>65536-property_values||!charge(size_t(c)*(sizeof(std::string)+80)))return false;property_values+=c;combinations*=c;std::set<std::string> values;for(size_t k=0;k<c;++k){auto v=r.str(64);if(!r.ok||!property_token(v)||!values.insert(v).second)return false;x.values.push_back(std::move(v));}b.properties.push_back(std::move(x));}
        b.default_state=r.u32();size_t c=r.u32();if(!r.ok||c!=combinations||c>65536-next.state_index_.size()||p*c>262144-property_cells)return false;if(!charge(c*(sizeof(NativeStateFact)+sizeof(decltype(next.state_index_)::value_type)*2+p+24)))return false;property_cells+=p*c;
        std::vector<bool> seen(c,false);b.states.reserve(c);bool default_found=false;
        for(size_t j=0;j<c;++j){NativeStateFact s;s.id=r.u32();if(!local_id(s.id))return false;size_t tuple=0;for(size_t k=0;k<p;++k){auto v=r.u8();if(v>=b.properties[k].values.size())return false;s.values.push_back(v);tuple=tuple*b.properties[k].values.size()+v;}
            if(seen[tuple])return false;
            seen[tuple]=true;
            s.collision=r.u16();s.selection=r.u16();s.hardness=r.f32();s.flags=r.u8();s.friction=r.f32();s.speed_factor=r.f32();s.jump_factor=r.f32();
            if(!r.ok||!shape_index(s.collision)||!shape_index(s.selection)||!(s.hardness==-2||s.hardness==-1||(s.hardness>=0&&s.hardness<=1000000))||(s.flags&~7)||(s.flags&1&&!(s.flags&2))||!small_unit(s.friction,2)||!small_unit(s.speed_factor,16)||!small_unit(s.jump_factor,16))return false;
            default_found|=s.id==b.default_state;next.state_index_.push_back({s.id,{uint32_t(i),uint32_t(j)}});b.states.push_back(std::move(s));
        }
        if(!default_found)return false;
        next.blocks_.push_back(std::move(b));
    }
    std::sort(next.state_index_.begin(),next.state_index_.end());
    for(size_t j=1;j<next.state_index_.size();++j)if(next.state_index_[j-1].first==next.state_index_[j].first)return false;
    error_=NativeFactError::items;n=r.u32();if(!r.ok||n>16384)return false;
    if(!charge(n*sizeof(NativeItemFact)))return false;
    next.items_.reserve(n);
    for(size_t i=0;i<n;++i){NativeItemFact x;x.id=r.u32();x.max_stack=r.u16();x.max_damage=r.u32();auto custom=r.u8();if(!r.ok||next.name("minecraft:item",x.id).empty()||(i&&next.items_.back().id>=x.id)||x.max_stack>99||(x.max_damage!=UINT32_MAX&&x.max_damage>10000000)||custom>1)return false;x.custom=custom;next.items_.push_back(x);}
    error_=NativeFactError::entities;n=r.u16();if(!r.ok||n>4096)return false;
    if(!charge(n*sizeof(NativeEntityFact)))return false;
    next.entities_.reserve(n);
    for(size_t i=0;i<n;++i){NativeEntityFact x;x.id=r.u32();x.width=r.f32();x.height=r.f32();x.eye=r.f32();auto custom=r.u8();if(!r.ok||next.name("minecraft:entity_type",x.id).empty()||(i&&next.entities_.back().id>=x.id)||!small_unit(x.width,64)||!small_unit(x.height,64)||!small_unit(x.eye,64)||custom>1)return false;x.dynamic=custom;next.entities_.push_back(x);}
    error_=NativeFactError::mining;n=r.u32();if(!r.ok||n>262144)return false;if(!charge(n*sizeof(NativeMiningFact)))return false;next.mining_.reserve(n);
    for(size_t i=0;i<n;++i){NativeMiningFact x;x.state=r.u32();x.item=r.u32();x.speed=r.f32();auto correct=r.u8();if(!r.ok||!next.state(x.state)||!(x.item==0||next.item(x.item))||x.speed<0||x.speed>1000000||correct>1||(i&&std::pair<uint32_t,uint32_t>{next.mining_.back().state,next.mining_.back().item}>=std::pair<uint32_t,uint32_t>{x.state,x.item}))return false;x.correct_tool=correct;next.mining_.push_back(x);}
    error_=NativeFactError::recipes;n=r.u32();if(!r.ok||n>4096||(format==1&&n))return false;
    size_t alternative_total=0;if(!charge(n*(sizeof(NativeRecipeFact)+sizeof(std::pair<uint32_t,uint32_t>)*2)))return false;next.recipes_.reserve(n);
    for(size_t i=0;i<n;++i){
        NativeRecipeFact x;x.id=r.str(mod_max_id);x.serializer=r.str(mod_max_id);x.category=r.u8();x.kind=r.u8();x.width=r.u8();x.height=r.u8();x.output=r.u32();x.amount=r.u16();size_t c=r.u8();
        if(!r.ok||!valid_mod_id(x.id)||!valid_mod_id(x.serializer)||(i&&next.recipes_.back().id>=x.id)||x.kind>2||x.width>3||x.height>3||c>9||x.amount>99||((x.amount!=0)!=(x.output!=0))||(x.amount&&!next.item(x.output)))return false;
        if(x.kind==0&&(!x.width||!x.height||c!=size_t(x.width)*x.height||!x.amount))return false;
        if(x.kind==1&&(x.width||x.height||!c||!x.amount))return false;
        if(!charge(x.id.size()+x.serializer.size()+32+c*(sizeof(NativeRecipeIngredient)+16)))return false;
        size_t used=0;
        for(size_t j=0;j<c;++j){
            NativeRecipeIngredient g;size_t a=r.u16();if(!r.ok||a>512||a>32768-alternative_total||(!a&&x.kind==1))return false;
            if(!charge(a*sizeof(uint32_t)))return false;
            for(size_t k=0;k<a;++k){auto id=r.u32();if(!r.ok||!id||!next.item(id)||(k&&g.alternatives.back()>=id))return false;g.alternatives.push_back(id);}
            alternative_total+=a;used+=bool(a);g.remainder=r.u32();if(!r.ok||(g.remainder!=UINT32_MAX&&g.remainder&&!next.item(g.remainder))||(!a&&g.remainder!=0))return false;x.ingredients.push_back(std::move(g));
        }
        if(x.kind<2&&!used)return false;
        if(x.kind<2&&x.category==0&&((x.kind==0&&x.serializer=="minecraft:crafting_shaped")||(x.kind==1&&x.serializer=="minecraft:crafting_shapeless")))next.recipe_output_index_.push_back({x.output,uint32_t(i)});
        next.recipes_.push_back(std::move(x));
    }
    std::sort(next.recipe_output_index_.begin(),next.recipe_output_index_.end());
    if(format>=2){
        error_=NativeFactError::components;n=r.u32();if(!r.ok||n>16384)return false;
        size_t total_bytes=0,total_components=0;if(!charge(n*sizeof(NativeItemComponents)))return false;next.components_.reserve(n);
        for(size_t i=0;i<n;++i){NativeItemComponents x;x.id=r.u32();size_t c=r.u16();if(!r.ok||!next.item(x.id)||(i&&next.components_.back().id>=x.id)||c>128||c>65536-total_components)return false;
            if(!charge(c*(sizeof(NativeComponentDefault)+32)))return false;
            for(size_t j=0;j<c;++j){NativeComponentDefault v;v.id=r.str(mod_max_id);size_t size=r.u32();if(!r.ok||!valid_mod_id(v.id)||(j&&x.values.back().id>=v.id)||!size||size>32768||size>2*1024*1024-total_bytes||size>native_fact_file_cap-r.bytes)return false;
                if(!charge(size+v.id.size()+2))return false;
                v.json.resize(size);if(!r.raw(&v.json[0],size))return false;
                // This is retained opaque serialized data only. Disallow
                // embedded NUL/control bytes; no parser or code evaluation.
                for(unsigned char ch:v.json)if(ch<32&&ch!='\n'&&ch!='\r'&&ch!='\t')return false;
                total_bytes+=size;x.values.push_back(std::move(v));}
            total_components+=c;next.components_.push_back(std::move(x));}
    }
    if(format>=3){
        error_=NativeFactError::environment;n=r.u32();if(!r.ok||n>65536||!charge(n*sizeof(NativeEnvironmentFact)))return false;next.environment_.reserve(n);
        for(size_t i=0;i<n;++i){NativeEnvironmentFact x;x.id=r.u32();x.water=r.f32();x.lava=r.f32();x.flags=r.u8();x.stuck_xz=r.f32();x.stuck_y=r.f32();x.bubble=int8_t(r.u8());x.interaction=int8_t(r.u8());
            if(!r.ok||!next.state(x.id)||(i&&next.environment_.back().id>=x.id)||!small_unit(x.water,1)||!small_unit(x.lava,1)||((x.water<0)!=(x.lava<0))||(x.water>0&&x.lava>0)||(x.flags&~7)||(!(x.flags&4)&&(x.flags&3))||!small_unit(x.stuck_xz,16)||!small_unit(x.stuck_y,16)||x.bubble< -1||x.bubble>1||(x.bubble&&x.water<=0)||x.interaction< -1||x.interaction>1)return false;
            next.environment_.push_back(x);
        }
        n=r.u32();if(!r.ok||n>16384||!charge(n*sizeof(NativeItemInteraction)))return false;next.interactions_.reserve(n);
        for(size_t i=0;i<n;++i){NativeItemInteraction x;x.id=r.u32();x.interaction=int8_t(r.u8());if(!r.ok||!next.item(x.id)||(i&&next.interactions_.back().id>=x.id)||x.interaction< -1||x.interaction>3)return false;next.interactions_.push_back(x);}
    }
    if(format>=4){
        error_=NativeFactError::tags;n=r.u16();if(!r.ok||n>8)return false;size_t tag_total=0,member_total=0;
        for(size_t i=0;i<n;++i){
            auto reg=r.str(mod_max_id);size_t c=r.u32();
            if(!r.ok||!valid_mod_id(reg)||!next.registries_.count(reg)||next.tags_.count(reg)||c>8192-tag_total||!charge(128+reg.size()))return false;
            NativeFactTagTable rows;std::string previous;
            for(size_t j=0;j<c;++j){
                auto tag=r.str(mod_max_id);auto m=r.u32();if(!r.ok||!valid_mod_id(tag)||(j&&previous>=tag)||m>65536||m>262144-member_total||!charge(128+tag.size()+size_t(m)*sizeof(uint32_t)))return false;
                std::vector<uint32_t> v;v.reserve(m);
                for(size_t k=0;k<m;++k){auto id=r.u32();if(!r.ok||next.name(reg,id).empty()||(k&&v.back()>=id))return false;v.push_back(id);}
                member_total+=m;previous=tag;rows.emplace(std::move(tag),std::move(v));
            }
            tag_total+=c;next.tags_.emplace(std::move(reg),std::move(rows));
        }
    }
    error_=NativeFactError::tail;if(!r.ok||in.peek()!=std::char_traits<char>::eof()||in.bad())return false;
    *this=std::move(next);return true;
}
bool NativeGameplayFacts::entry(std::string_view registry,std::string_view key,uint32_t& local)const{
    if(!valid_)return false;
    auto it=registries_.find(registry);if(it==registries_.end())return false;auto& rows=it->second.names;
    auto p=std::lower_bound(rows.begin(),rows.end(),key,[](const Entry& a,std::string_view b){return a.name<b;});if(p==rows.end()||p->name!=key)return false;local=p->id;return true;
}
std::string_view NativeGameplayFacts::name(std::string_view registry,uint32_t local)const{
    if(!valid_)return {};
    auto it=registries_.find(registry);if(it==registries_.end())return {};auto& d=it->second;
    auto p=std::lower_bound(d.ids.begin(),d.ids.end(),std::pair<uint32_t,uint32_t>{local,0});return p!=d.ids.end()&&p->first==local?d.names[p->second].name:std::string_view{};
}
const NativeBlockFact* NativeGameplayFacts::block(uint32_t id)const{return valid_?by_id(blocks_,id):nullptr;}
const NativeStateFact* NativeGameplayFacts::state(uint32_t id,const NativeBlockFact** owner)const{
    if(owner)*owner=nullptr;
    if(!valid_)return nullptr;
    auto p=std::lower_bound(state_index_.begin(),state_index_.end(),id,[](const auto& a,uint32_t b){return a.first<b;});
    if(p==state_index_.end()||p->first!=id)return nullptr;
    auto& b=blocks_[p->second.first];if(owner)*owner=&b;return &b.states[p->second.second];
}
bool NativeGameplayFacts::namespace_entries(std::string_view registry,std::string_view ns,std::vector<uint32_t>& out)const{
    out.clear();if(!valid_||ns.empty()||ns.size()>64||!valid_mod_id(std::string(ns)+":entry"))return false;
    auto it=registries_.find(registry);if(it==registries_.end())return false;
    const auto prefix=std::string(ns)+":";auto& rows=it->second.names;
    auto p=std::lower_bound(rows.begin(),rows.end(),prefix,[](const Entry& a,const std::string& b){return a.name<b;});
    for(;p!=rows.end()&&p->name.compare(0,prefix.size(),prefix)==0;++p){if(out.size()>=4096){out.clear();return false;}out.push_back(p->id);}
    std::sort(out.begin(),out.end());return true;
}
bool NativeGameplayFacts::ordered_states(std::string_view registry,std::string_view key,std::vector<uint32_t>& out)const{
    out.clear();uint32_t id=0;if(registry!="minecraft:block"||!entry(registry,key,id))return false;auto* b=block(id);if(!b)return false;out.reserve(b->states.size());for(auto& s:b->states)out.push_back(s.id);return true;
}
bool NativeGameplayFacts::property_value(uint32_t id,std::string_view key,std::string_view& out)const{
    const NativeBlockFact* b=nullptr;auto* s=state(id,&b);if(!s)return false;
    for(size_t i=0;i<b->properties.size();++i)if(b->properties[i].name==key){out=b->properties[i].values[s->values[i]];return true;}
    return false;
}
bool NativeGameplayFacts::canonical_properties(uint32_t id,std::string& out)const{
    out.clear();const NativeBlockFact* b=nullptr;auto* s=state(id,&b);if(!s)return false;
    std::vector<size_t> order;for(size_t i=0;i<b->properties.size();++i)order.push_back(i);std::sort(order.begin(),order.end(),[&](size_t a,size_t c){return b->properties[a].name<b->properties[c].name;});
    for(auto i:order){if(!out.empty())out+=',';out+=b->properties[i].name;out+='=';out+=b->properties[i].values[s->values[i]];}return true;
}
const std::vector<Box>* NativeGameplayFacts::shape(uint32_t id,bool selection)const{auto* s=state(id);if(!s)return nullptr;auto n=selection?s->selection:s->collision;return n==native_shape_unknown?nullptr:&shapes_[n];}
const NativeItemFact* NativeGameplayFacts::item(uint32_t id)const{return valid_?by_id(items_,id):nullptr;}
const NativeEntityFact* NativeGameplayFacts::entity(uint32_t id)const{return valid_?by_id(entities_,id):nullptr;}
const NativeMiningFact* NativeGameplayFacts::mining(uint32_t state,uint32_t item)const{
    if(!valid_)return nullptr;
    auto key=std::pair<uint32_t,uint32_t>{state,item};auto it=std::lower_bound(mining_.begin(),mining_.end(),key,[](const auto& a,const auto& b){return std::pair<uint32_t,uint32_t>{a.state,a.item}<b;});return it!=mining_.end()&&it->state==state&&it->item==item?&*it:nullptr;
}
bool NativeGameplayFacts::entry_callback(void* ctx,std::string_view reg,std::string_view key,uint32_t& id){return ctx&&static_cast<const NativeGameplayFacts*>(ctx)->receipt_verified()&&static_cast<const NativeGameplayFacts*>(ctx)->entry(reg,key,id);}
bool NativeGameplayFacts::states_callback(void* ctx,std::string_view reg,std::string_view key,std::vector<uint32_t>& out){out.clear();return ctx&&static_cast<const NativeGameplayFacts*>(ctx)->receipt_verified()&&static_cast<const NativeGameplayFacts*>(ctx)->ordered_states(reg,key,out);}
}
namespace mc {
const NativeItemComponents* NativeGameplayFacts::default_components(uint32_t id)const{return valid_?by_id(components_,id):nullptr;}
bool NativeGameplayFacts::matches_tags(std::string_view registry,const NativeFactTagTable& observed)const{
    if(!receipt_verified())return false;
    auto it=tags_.find(registry);if(it==tags_.end()||it->second.size()!=observed.size())return false;
    for(auto& row:it->second){auto p=observed.find(row.first);if(p==observed.end()||p->second.size()!=row.second.size())return false;
        // Exact set membership, independent of server packet ordering.
        // One bounded scratch vector at a time; duplicate member is invalid.
        auto members=p->second;std::sort(members.begin(),members.end());if(members!=row.second)return false;
    }
    return true;
}
int NativeGameplayFacts::tag_contains(std::string_view registry,std::string_view tag,uint32_t id)const{
    if(!valid_)return -1;
    auto it=tags_.find(registry);if(it==tags_.end())return -1;auto p=it->second.find(std::string(tag));if(p==it->second.end())return -1;
    return std::binary_search(p->second.begin(),p->second.end(),id)?1:0;
}
const NativeEnvironmentFact* NativeGameplayFacts::environment(uint32_t id)const{return valid_?by_id(environment_,id):nullptr;}
int NativeGameplayFacts::item_interaction(uint32_t id)const{auto* x=valid_?by_id(interactions_,id):nullptr;return x?x->interaction:-1;}
int NativeGameplayFacts::block_interaction(uint32_t id)const{auto* x=environment(id);return x?x->interaction:-1;}
int NativeGameplayFacts::item_interaction_callback(void* p,uint32_t id){return p?static_cast<NativeGameplayFacts*>(p)->item_interaction(id):-1;}
int NativeGameplayFacts::block_interaction_callback(void* p,uint32_t id){return p?static_cast<NativeGameplayFacts*>(p)->block_interaction(id):-1;}
BlockCell NativeGameplayFacts::classify(uint32_t id,bool loaded)const{
    BlockCell c{};c.state=id;c.fluid_metadata_known=false;
    if(!loaded)return c;
    auto* s=state(id);if(!s)return c;
    c.loaded=true;auto* collision=shape(id,false);auto* selection=shape(id,true);
    c.solid=!collision||!collision->empty();c.selectable=selection&&!selection->empty();
    // A custom/context-sensitive state may have witnessed static shape data,
    // but that does not establish fluid or native behavior equivalence.
    if(s->friction>=0)c.slipperiness=s->friction;
    if(s->speed_factor>=0)c.motion_factor=s->speed_factor;
    if(s->jump_factor>=0)c.jump_factor=s->jump_factor;
    if(auto* e=environment(id)){
        if(e->water>=0&&e->lava>=0){c.fluid_metadata_known=true;c.water_height=e->water;c.lava_height=e->lava;c.bubble=e->bubble;}
        if(e->flags&4){c.climbable=e->flags&1;c.bounce=e->flags&2;}
        if(e->stuck_xz>=0)c.stuck_xz=e->stuck_xz;
        if(e->stuck_y>=0)c.stuck_y=e->stuck_y;
    }
    auto mask=[&](const std::vector<Box>* v){if(v)for(auto& b:*v)c.shape_overhang|=uint8_t((b.min_x<0?1:0)|(b.max_x>1?2:0)|(b.min_y<0?4:0)|(b.max_y>1?8:0)|(b.min_z<0?16:0)|(b.max_z>1?32:0));};
    mask(collision);mask(selection);return c;
}
size_t NativeGameplayFacts::copy_shape(uint32_t id,bool selection,Box* out,size_t cap)const{
    if(!out||!cap)return 0;
    auto* v=shape(id,selection);
    if(!v){if(selection)return 0;out[0]={};return 1;} // unknown collision is blocking, unknown selection is not targetable
    if(v->size()>cap){if(selection)return 0;out[0]={};return 1;}
    std::copy(v->begin(),v->end(),out);return v->size();
}
uint32_t NativeGameplayFacts::mining_ticks(uint32_t id,const ItemStack& stack,bool bare,const MovementTuning& t,bool ground,bool eye,bool allow_compiled_custom)const{
    auto* s=state(id);if(!s||s->hardness<=0||((s->flags&4)&&!allow_compiled_custom)||!(s->flags&2)||!t.mining_known||
      !std::isfinite(t.block_break_speed)||t.block_break_speed<0||t.block_break_speed>1024||
      !std::isfinite(t.mining_efficiency)||t.mining_efficiency<0||t.mining_efficiency>1024||
      !std::isfinite(t.submerged_mining_speed)||t.submerged_mining_speed<0||t.submerged_mining_speed>16||
      t.haste_level>32||t.mining_fatigue_level>32)return 0;
    if(!bare){auto* f=item(stack.item);if(!f||f->custom||stack.count!=1||!stack.hashable()||(!stack.complete&&!stack.only_damage_patch())||
      (stack.only_damage_patch()&&(f->max_damage==UINT32_MAX||stack.damage>=f->max_damage)))return 0;}
    // Caller-proven bare means actually empty hand, not an unknown item.
    if(bare&&(stack.count||stack.item))return 0;
    auto* m=mining(id,bare?0:stack.item);if(!m||m->speed<=0)return 0;
    float speed=m->speed;
    if(speed>1)speed+=float(t.mining_efficiency);
    if(t.haste_level)speed*=1.0f+float(t.haste_level)*.2f;
    if(t.mining_fatigue_level)speed*=float(std::pow(.3,double(t.mining_fatigue_level)));
    speed*=float(t.block_break_speed);if(eye)speed*=float(t.submerged_mining_speed);if(!ground)speed/=5;
    // Player.hasCorrectToolForDrops: no required tool is suitable even
    // when the observed hand/tool raw isCorrectToolForDrops is false.
    const bool suitable=!(s->flags&1)||m->correct_tool;
    float progress=(speed/s->hardness)/(suitable?30.f:100.f);
    if(!std::isfinite(progress)||progress<=0||progress>=1)return 0;
    double ticks=std::ceil(1.0/double(progress));if(ticks>12000)return 0;
    uint32_t n=uint32_t(ticks);while(n>1&&float(n-1)*progress>=1)--n;while(n<=12000&&float(n)*progress<1)++n;return n<=12000?n:0;
}
namespace {
bool matches_ingredient(const NativeRecipeIngredient& ing,uint32_t id){return ing.alternatives.empty()?!id:std::binary_search(ing.alternatives.begin(),ing.alternatives.end(),id);}

}
bool NativeGameplayFacts::matches_crafting_definition(const NativeRecipeFact& o)const{
    if(!receipt_verified()||o.kind>1||o.category!=0||o.id.empty()||!o.output||!o.amount||o.ingredients.empty()||o.ingredients.size()>9)return false;
    auto p=std::lower_bound(recipes_.begin(),recipes_.end(),o.id,[](const auto& a,const std::string& b){return a.id<b;});
    if(p==recipes_.end()||p->id!=o.id||p->category||p->kind!=o.kind||p->serializer!=o.serializer||p->width!=o.width||p->height!=o.height||p->output!=o.output||p->amount!=o.amount||p->ingredients.size()!=o.ingredients.size())return false;
    if((p->kind==0&&p->serializer!="minecraft:crafting_shaped")||(p->kind==1&&p->serializer!="minecraft:crafting_shapeless"))return false;
    for(auto& g:p->ingredients)if(g.remainder==UINT32_MAX)return false;
    if(p->kind==0){for(size_t i=0;i<p->ingredients.size();++i)if(p->ingredients[i].alternatives!=o.ingredients[i].alternatives)return false;return true;}
    // Shapeless ingredient order does not affect the standard recipe.
    std::vector<const std::vector<uint32_t>*> a,b;
    for(auto& g:p->ingredients)a.push_back(&g.alternatives);
    for(auto& g:o.ingredients)b.push_back(&g.alternatives);
    auto less=[](auto* x,auto* y){return *x<*y;};std::sort(a.begin(),a.end(),less);std::sort(b.begin(),b.end(),less);
    for(size_t i=0;i<a.size();++i)if(*a[i]!=*b[i])return false;
    return true;
}
bool NativeGameplayFacts::project_ids(const std::array<const ItemStack*,9>& grid,unsigned dim,const ItemStack& result,std::array<uint32_t,9>& out,const std::vector<std::string>* proven)const{
    if(!valid_||(dim!=2&&dim!=3)||!result.complete||!result.hashable()||!result.item||result.count<1||result.count>99)return false;
    auto* rf=item(result.item);if(!rf||rf->custom||!rf->max_stack||result.count>rf->max_stack)return false;
    std::array<uint32_t,9> ids{};unsigned used=0;
    for(size_t i=0;i<9;++i){if(!grid[i])continue;auto& x=*grid[i];if(!x.complete||!x.hashable()||x.count<0||(bool(x.item)!=bool(x.count))||(x.count&&(i/3>=dim||i%3>=dim)))return false;
        if(x.count){auto* f=item(x.item);if(!f||f->custom||!f->max_stack||x.count>f->max_stack)return false;ids[i]=x.item;++used;}}
    if(!used)return false;
    auto start=std::lower_bound(recipe_output_index_.begin(),recipe_output_index_.end(),std::pair<uint32_t,uint32_t>{result.item,0});
    bool found=false;unsigned candidates=0;std::array<uint32_t,9> chosen{};
    auto admit=[&](const std::array<uint32_t,9>& value){if(found&&value!=chosen)return false;chosen=value;found=true;return true;};
    auto remainder=[&](const NativeRecipeIngredient& g,size_t slot,std::array<uint32_t,9>& v){
        if(g.remainder==UINT32_MAX)return false;
        if(g.remainder){auto* f=item(g.remainder);if(!grid[slot]||grid[slot]->count!=1||!f||f->custom||!f->max_stack)return false;v[slot]=g.remainder;}
        return true;
    };
    for(auto it=start;it!=recipe_output_index_.end()&&it->first==result.item;++it){
        if(++candidates>64)return false;
        auto& r=recipes_[it->second];if(proven&&!std::binary_search(proven->begin(),proven->end(),r.id))continue;
        if(r.amount!=result.count||r.width>dim||r.height>dim)continue;
        if(r.kind==0){
            for(unsigned dy=0;dy<=dim-r.height;++dy)for(unsigned dx=0;dx<=dim-r.width;++dx)for(unsigned mirror=0;mirror<2;++mirror){
                bool match=true,remainder_known=true;std::array<uint32_t,9> value{};
                for(unsigned y=0;y<dim&&match;++y)for(unsigned x=0;x<dim&&match;++x){
                    const size_t slot=y*3+x;const bool inside=x>=dx&&x<dx+r.width&&y>=dy&&y<dy+r.height;
                    if(!inside){match=!ids[slot];continue;}
                    auto& g=r.ingredients[(y-dy)*r.width+(mirror?r.width-1-(x-dx):x-dx)];
                    match=matches_ingredient(g,ids[slot]);if(match&&ids[slot])remainder_known=remainder(g,slot,value)&&remainder_known;
                }
                if(match&&(!remainder_known||!admit(value)))return false;
            }
        }else if(r.kind==1&&r.ingredients.size()==used){
            std::array<unsigned,9> slots{};unsigned k=0;for(unsigned i=0;i<9;++i)if(ids[i])slots[k++]=i;
            std::array<bool,512> dp{};dp[0]=true;
            for(unsigned mask=0;mask<(1u<<used);++mask){if(!dp[mask])continue;unsigned count=0;for(unsigned t=mask;t;t>>=1)count+=t&1;if(count==used)break;
                for(unsigned j=0;j<used;++j)if(!(mask&(1u<<j))&&matches_ingredient(r.ingredients[count],ids[slots[j]]))dp[mask|(1u<<j)]=true;}
            if(!dp[(1u<<used)-1])continue;
            std::array<uint32_t,9> value{};
            for(unsigned j=0;j<used;++j){
                const NativeRecipeIngredient* first=nullptr;
                for(auto& g:r.ingredients)if(matches_ingredient(g,ids[slots[j]])){if(first&&first->remainder!=g.remainder)return false;first=&g;}
                // Reject remainder ambiguity conservatively even where a
                // matching edge might be unreachable in a full assignment.
                if(!first||!remainder(*first,slots[j],value))return false;
            }
            if(!admit(value))return false;
        }
    }
    if(!found)return false;
    out=chosen;
    return true;
}
bool NativeGameplayFacts::craft_projection(const std::array<ItemStack,9>& grid,unsigned dim,const ItemStack& result,std::array<ItemStack,9>& out,const std::vector<std::string>* proven)const{
    std::array<const ItemStack*,9> refs{};for(size_t i=0;i<9;++i)refs[i]=&grid[i];
    std::array<uint32_t,9> projected{};if(!project_ids(refs,dim,result,projected,proven))return false;
    for(size_t i=0;i<9;++i)out[i]=projected[i]?ItemStack{projected[i],1,true}:ItemStack{};
    return true;
}
uint32_t NativeGameplayFacts::stack_limit_callback(void* p,uint32_t id){auto* f=p?static_cast<NativeGameplayFacts*>(p)->item(id):nullptr;return f&&!f->custom?f->max_stack:0;}
uint32_t NativeGameplayFacts::max_damage_callback(void* p,uint32_t id){auto* f=p?static_cast<NativeGameplayFacts*>(p)->item(id):nullptr;return f&&!f->custom&&f->max_damage!=UINT32_MAX?f->max_damage:0;}
uint32_t NativeGameplayFacts::mining_callback(void* p,uint32_t id,const ItemStack& s,bool bare,const MovementTuning& t,bool g,bool e){return p?static_cast<NativeGameplayFacts*>(p)->mining_ticks(id,s,bare,t,g,e):0;}
bool NativeGameplayFacts::craft_table_callback(void* p,const std::array<ItemStack,9>& g,ItemStack r,std::array<ItemStack,9>& out){return p&&static_cast<NativeGameplayFacts*>(p)->craft_projection(g,3,r,out);}
bool NativeGameplayFacts::craft_grid_projection(const std::array<ItemStack,4>& g,const ItemStack& r,std::array<ItemStack,4>& out,const std::vector<std::string>* proven)const{
    std::array<const ItemStack*,9> grid{};std::array<uint32_t,9> remainder{};for(unsigned i=0;i<4;++i)grid[i/2*3+i%2]=&g[i];
    if(!project_ids(grid,2,r,remainder,proven))return false;
    for(unsigned i=0;i<4;++i){auto id=remainder[i/2*3+i%2];out[i]=id?ItemStack{id,1,true}:ItemStack{};}
    return true;
}
bool NativeGameplayFacts::craft_grid_callback(void* p,const std::array<ItemStack,4>& g,ItemStack r,std::array<ItemStack,4>& out){return p&&static_cast<NativeGameplayFacts*>(p)->craft_grid_projection(g,r,out);}

}
