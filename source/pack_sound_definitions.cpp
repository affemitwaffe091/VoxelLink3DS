#include "pack_sound_definitions.hpp"
#include "sound_effect_catalog.hpp"
#include <jansson.h>
#include <algorithm>
#include <memory>
namespace mc { namespace {
struct Event{uint32_t id;const char* name;};constexpr Event events[]={
#include "official_sound_registry_779.inc"
};
std::string value(json_t* v){return json_is_string(v)&&json_string_length(v)<=192?std::string(json_string_value(v),json_string_length(v)):std::string();}
std::string short_sample(std::string id){if(id.rfind("minecraft:",0)==0)id.erase(0,10);if(id.empty()||id.size()>160||id.front()=='/'||id.back()=='/'||id.find("..")!=id.npos||id.find("//")!=id.npos)return {};for(char c:id)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c=='/'))return {};for(auto* part:{"music","jukebox","note_block","goat_horn","record","song","sing","instrument","melody","/note/"})if(id.find(part)!=id.npos)return {};for(auto* prefix:{"block/","mob/","item/","entity/","step/","dig/","random/","liquid/","enchant/","ui/","damage/","fireworks/","minecart/","fire/","portal/","tile/","ambient/","weather/"})if(id.rfind(prefix,0)==0)return "assets/minecraft/sounds/"+id+".ogg";return {};}
bool bounded_json(const std::vector<uint8_t>& bytes){unsigned depth=0;bool str=false,escape=false;for(auto c:bytes){if(str){if(escape)escape=false;else if(c==92)escape=true;else if(c==34)str=false;continue;}if(c==34)str=true;else if(c==123||c==91){if(++depth>24)return false;}else if(c==125||c==93){if(!depth)return false;--depth;}}return !str&&!depth;}
bool unity(json_t* v){return !v||(json_is_number(v)&&json_number_value(v)==1.0);}
std::string sample(json_t* v){if(json_is_string(v))return short_sample(value(v));if(!json_is_object(v))return {};auto stream=json_object_get(v,"stream"),type=json_object_get(v,"type");if((stream&&!json_is_false(stream))||(type&&value(type)!="file")||!unity(json_object_get(v,"volume"))||!unity(json_object_get(v,"pitch"))||!unity(json_object_get(v,"weight")))return {};const char* key;json_t* entry;json_object_foreach(v,key,entry){std::string k(key);if(k!="name"&&k!="stream"&&k!="type"&&k!="volume"&&k!="pitch"&&k!="weight"&&k!="preload")return {};if(k=="preload"&&!json_is_boolean(entry))return {};}return short_sample(value(json_object_get(v,"name")));}
}
bool known_local_effect_event(const std::string& event){return nonmusical_sound_event(event)&&std::any_of(std::begin(events),std::end(events),[&](const Event& e){return event==e.name;});}
bool plan_local_effect_definitions(const std::vector<const LocalResourcePack*>& layers,LocalEffectPlan& out){if(layers.empty()||layers.size()>8)return false;LocalEffectPlan next;constexpr auto definition="assets/minecraft/sounds.json";for(auto* pack:layers){if(!pack)return false;if(!pack->has_asset(definition))continue;std::vector<uint8_t> bytes;if(!pack->read_asset(definition,bytes,1024*1024)||!bounded_json(bytes))return false;
 std::unique_ptr<json_t,decltype(&json_decref)> doc(json_loadb(reinterpret_cast<const char*>(bytes.data()),bytes.size(),JSON_REJECT_DUPLICATES,nullptr),json_decref);if(!json_is_object(doc.get())||json_object_size(doc.get())>4096)return false;next.definitions.insert(definition);const char* key;json_t* def;
 json_object_foreach(doc.get(),key,def){std::string event="minecraft:"+std::string(key);if(!known_local_effect_event(event)){++next.unsupported;continue;}auto sounds=json_object_get(def,"sounds");auto replace=json_object_get(def,"replace");std::string path;if(json_is_true(replace)&&json_is_array(sounds)&&json_array_size(sounds)==1)path=sample(json_array_get(sounds,0));bool present=!path.empty()&&std::any_of(layers.begin(),layers.end(),[&](auto* l){return l&&l->has_asset(path);});if(!present){next.replacements.erase(event);next.unavailable.insert(event);++next.unsupported;continue;}next.unavailable.erase(event);next.replacements[event]=std::move(path);if(next.replacements.size()>256)return false;}}
 out=std::move(next);return true;}
}
