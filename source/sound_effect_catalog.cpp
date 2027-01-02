#include "sound_effect_catalog.hpp"
#include <jansson.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <set>
namespace mc {
const ResourceArtifact official_sound_definitions={"sound-definitions-36.json","https://resources.download.minecraft.net/47/47dd42d1c6987234530b4efc0d44d3c3eaebd7c7","47dd42d1c6987234530b4efc0d44d3c3eaebd7c7",656035};
namespace {
struct JsonOwner {json_t* p=nullptr;~JsonOwner(){if(p)json_decref(p);}};
bool safe_name(const std::string& n){
    if(n.empty()||n.size()>192||n.front()=='/'||n.back()=='/'||n.find("..")!=n.npos||n.find("//")!=n.npos)return false;
    for(char c:n)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c=='/'))return false;
    return true;
}
bool forbidden(const std::string& n){for(auto* part:{"music","jukebox","note_block","goat_horn","record","song","sing","instrument","melody","/note/"})if(n.find(part)!=n.npos)return true;return false;}
std::string name_of(const char* s){if(!s)return {};std::string n(s);if(n.rfind("minecraft:",0)==0)n.erase(0,10);return safe_name(n)?n:std::string{};}
bool effect_path(const std::string& n){
    if(!safe_name(n)||forbidden(n)||n.rfind("note/",0)==0)return false;
    for(auto* prefix:{"block/","mob/","item/","entity/","step/","dig/","random/","liquid/","enchant/","ui/","damage/","fireworks/","minecart/","fire/","portal/","tile/","ambient/","weather/"})if(n.rfind(prefix,0)==0)return true;
    return false;
}
bool hash_ok(const std::string& s){if(s.size()!=40)return false;for(char c:s)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;return true;}
bool read_file(const std::string& path,std::string& out){std::ifstream s(path,std::ios::binary);if(!s)return false;out.assign(std::istreambuf_iterator<char>(s),{});return !s.bad()&&out.size()<=1024*1024;}
uint64_t random_step(uint64_t& x){x+=0x9e3779b97f4a7c15ULL;uint64_t z=x;z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;z=(z^(z>>27))*0x94d049bb133111ebULL;return z^(z>>31);}
bool number(json_t* p,float& out){if(!p)return true;if(!json_is_number(p))return false;double n=json_number_value(p);if(!std::isfinite(n)||n<=0||n>8)return false;out=float(n);return true;}
}
bool nonmusical_sound_event(const std::string& event){auto n=name_of(event.c_str());if(n.empty()||forbidden(n))return false;for(auto* prefix:{"block.","entity.","item.","weather.","ui.","particle.","enchant.","ambient."})if(n.rfind(prefix,0)==0)return true;return false;}
bool SoundEffectCatalog::parse(const std::string& definitions,const std::string& index,EffectCatalogReport& report){
    if(definitions.empty()||index.empty()||definitions.size()>1024*1024||index.size()>1024*1024)return false;
    JsonOwner defs{json_loadb(definitions.data(),definitions.size(),JSON_REJECT_DUPLICATES,nullptr)},idx{json_loadb(index.data(),index.size(),JSON_REJECT_DUPLICATES,nullptr)};
    auto* objects=json_object_get(idx.p,"objects");if(!json_is_object(defs.p)||!json_is_object(objects)||json_object_size(defs.p)>4096||json_object_size(objects)>32768)return false;
    SoundEffectCatalog next;EffectCatalogReport stats;const char* key;json_t* value;size_t edges=0;
    json_object_foreach(defs.p,key,value){
        std::string event=name_of(key);if(!nonmusical_sound_event(event)){++stats.excluded_events;continue;}
        auto* sounds=json_object_get(value,"sounds");if(!json_is_array(sounds)||json_array_size(sounds)>256){++stats.excluded_events;continue;}
        Event record;
        for(size_t i=0;i<json_array_size(sounds);++i){
            auto* s=json_array_get(sounds,i);Choice c;auto* raw=json_is_string(s)?s:json_object_get(s,"name");auto n=name_of(json_string_value(raw));
            if(n.empty()){++stats.excluded_choices;continue;}
            if(json_is_object(s)){
                auto* type=json_object_get(s,"type"),*stream=json_object_get(s,"stream"),*weight=json_object_get(s,"weight");
                if(type){auto* t=json_string_value(type);if(!t||(std::string(t)!="file"&&std::string(t)!="event")){++stats.excluded_choices;continue;}c.event=std::string(t)=="event";}
                if(stream&&!json_is_false(stream)){++stats.excluded_choices;continue;}
                if(weight){if(!json_is_integer(weight)||json_integer_value(weight)<1||json_integer_value(weight)>65535){++stats.excluded_choices;continue;}c.weight=unsigned(json_integer_value(weight));}
                if(!number(json_object_get(s,"volume"),c.volume)||!number(json_object_get(s,"pitch"),c.pitch)){++stats.excluded_choices;continue;}
            }
            if(c.event){if(!nonmusical_sound_event(n)){++stats.excluded_choices;continue;}c.target="minecraft:"+n;}
            else {
                if(!effect_path(n)){++stats.excluded_choices;continue;}
                const std::string object="minecraft/sounds/"+n+".ogg";auto* o=json_object_get(objects,object.c_str());auto* h=json_string_value(json_object_get(o,"hash"));auto* length=json_object_get(o,"size");
                if(!h||!hash_ok(h)||!json_is_integer(length)||json_integer_value(length)<=0||json_integer_value(length)>256*1024){++stats.excluded_choices;continue;}
                c.target=h;const uint32_t bytes=uint32_t(json_integer_value(length));auto existing=next.files_.find(c.target);
                if(existing!=next.files_.end()&&existing->second.bytes!=bytes)return false;
                if(existing==next.files_.end()){if(next.files_.size()>=8192)return false;next.files_.emplace(c.target,IndexedEffect{object,h,c.target+".ogg","https://resources.download.minecraft.net/"+c.target.substr(0,2)+"/"+c.target,bytes});}
            }
            if(++edges>16384)return false;
            record.choices.push_back(std::move(c));
        }
        if(record.choices.empty()){++stats.excluded_events;continue;}if(!next.events_.emplace("minecraft:"+event,std::move(record)).second)return false;
    }
    // Refuse unknown aliases/cycles without contaminating valid sibling choices.
    // A reference is supported only if all paths terminate within depth 16.
    std::map<std::string,int> marks;
    auto valid=[&](auto&& self,const std::string& n,unsigned depth)->bool{
        if(depth>16)return false;
        auto it=next.events_.find(n);if(it==next.events_.end())return false;
        if(marks[n]==1)return false;
        if(marks[n]==2)return true;
        if(marks[n]==3)return false;
        marks[n]=1;
        auto& choices=it->second.choices;choices.erase(std::remove_if(choices.begin(),choices.end(),[&](const Choice& c){if(c.event&&!self(self,c.target,depth+1)){++stats.excluded_choices;return true;}return false;}),choices.end());
        marks[n]=choices.empty()?3:2;return !choices.empty();};
    for(auto& row:next.events_)valid(valid,row.first,0);
    for(auto it=next.events_.begin();it!=next.events_.end();)if(it->second.choices.empty()){++stats.excluded_events;it=next.events_.erase(it);}else ++it;
    // Keep only assets reachable from retained effect choices.
    std::set<std::string> keep;for(auto& row:next.events_)for(auto& c:row.second.choices)if(!c.event)keep.insert(c.target);
    for(auto it=next.files_.begin();it!=next.files_.end();)if(!keep.count(it->first))it=next.files_.erase(it);else {stats.total_bytes+=it->second.bytes;++it;}
    stats.events=unsigned(next.events_.size());stats.files=unsigned(next.files_.size());if(!stats.events||!stats.files)return false;
    *this=std::move(next);report=stats;return true;
}
bool SoundEffectCatalog::load_official(const std::string& definitions,const std::string& index,EffectCatalogReport& report){
    if(!verify_resource_file(definitions,official_sound_definitions)||!verify_resource_file(index,official_resources[1]))return false;
    std::string a,b;return read_file(definitions,a)&&read_file(index,b)&&parse(a,b,report);
}
bool SoundEffectCatalog::select(const std::string& event,uint64_t seed,EffectSelection& out)const{
    auto it=events_.find(event);if(it==events_.end())return false;EffectSelection next;
    for(unsigned depth=0;depth<=16;++depth){uint64_t sum=0;for(auto& c:it->second.choices)sum+=c.weight;if(!sum)return false;
        uint64_t roll=random_step(seed)%sum;const Choice* choice=nullptr;for(auto& c:it->second.choices){if(roll<c.weight){choice=&c;break;}roll-=c.weight;}if(!choice)return false;
        next.pitch=std::clamp(next.pitch*choice->pitch,.25f,4.f);next.volume=std::clamp(next.volume*choice->volume,0.f,8.f);
        if(!choice->event){auto file=files_.find(choice->target);if(file==files_.end())return false;next.effect=&file->second;out=next;return true;}
        it=events_.find(choice->target);if(it==events_.end())return false;
    }return false;
}
std::vector<IndexedEffect> SoundEffectCatalog::install_plan(size_t max_files,uint64_t max_bytes)const{
    std::vector<IndexedEffect> plan;uint64_t sum=0;
    // Priority common footsteps, mining, combat, UI, liquids, equipment before
    // less frequent creature effects; deterministic event ordering thereafter.
    std::set<std::string> seen;
    auto add=[&](const std::string& event){auto it=events_.find(event);if(it==events_.end())return;
        auto recurse=[&](auto&& self,const Event& e,unsigned depth)->void{if(depth>16)return;for(auto& c:e.choices){if(c.event){auto child=events_.find(c.target);if(child!=events_.end())self(self,child->second,depth+1);continue;}auto f=files_.find(c.target);if(f==files_.end()||seen.count(c.target)||plan.size()>=max_files||f->second.bytes>max_bytes-sum)continue;seen.insert(c.target);sum+=f->second.bytes;plan.push_back(f->second);}};recurse(recurse,it->second,0);};
    for(auto* name:{"block.stone.step","block.grass.step","block.wood.step","block.stone.break","block.grass.break","block.wood.break","entity.item.pickup","entity.player.hurt","ui.button.click","entity.player.attack.strong","entity.player.splash","entity.player.swim","entity.generic.eat","entity.generic.drink","block.chest.open","block.chest.close"})add(std::string("minecraft:")+name);
    for(auto& event:events_)add(event.first);
    return plan;
}
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
void download_official_sound_library(ResourceProgress& p,const char* ca,const std::string& root,size_t max_files,uint64_t max_bytes,EffectCatalogReport& report){
    p.state.store(ResourceState::working);p.error.store(ResourceError::none);p.bytes.store(0);p.total.store(0);
    auto fail=[&](ResourceError e){p.error.store(e);p.state.store(p.cancel.load()?ResourceState::cancelled:ResourceState::failed);};
    if(root.empty()||root.size()>170||!max_files||max_files>8192||!max_bytes||max_bytes>96u*1024*1024){fail(ResourceError::integrity);return;}
    ResourceArtifact metadata[]={official_resources[1],official_sound_definitions};
    if(!download_verified_artifacts_stage(p,ca,root.c_str(),metadata,2,false))return;
    p.state.store(ResourceState::working);p.bytes.store(0);p.total.store(0);
    SoundEffectCatalog catalog;if(!catalog.load_official(root+"/"+official_sound_definitions.name,root+"/"+official_resources[1].name,report)){fail(ResourceError::integrity);return;}
    if(p.cancel.load()){fail(ResourceError::none);return;}
    auto plan=catalog.install_plan(max_files,max_bytes);if(plan.empty()){fail(ResourceError::integrity);return;}
    std::vector<ResourceArtifact> artifacts;artifacts.reserve(plan.size());
    report.selected_files=unsigned(plan.size());
    for(auto& file:plan){artifacts.push_back(file.artifact());report.selected_bytes+=file.bytes;}
    if(download_verified_artifacts_stage(p,ca,(root+"/sound-effects").c_str(),artifacts.data(),artifacts.size(),false)){
        report.installed_files=report.selected_files;report.installed_bytes=report.selected_bytes;
        p.state.store(ResourceState::complete);
    }
}
#endif

}
