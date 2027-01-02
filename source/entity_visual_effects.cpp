#include "entity_visual_effects.hpp"
#include "vanilla_registry_names.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
bool no_entity_proxy779(std::string_view name) noexcept{return name=="minecraft:marker"||name=="minecraft:interaction"||name=="minecraft:area_effect_cloud"||name=="minecraft:lightning_bolt"||name=="minecraft:text_display"||name=="minecraft:evoker_fangs";}
bool item_projectile_appearance779(std::string_view type,const EntitySurvival779* meta,ItemProjectileAppearance& out){
 struct Entry{const char* entity,*item;float size;bool known_stack;};
 static constexpr Entry rows[]={{"minecraft:arrow","minecraft:arrow",.45f,false},{"minecraft:spectral_arrow","minecraft:spectral_arrow",.45f,false},{"minecraft:trident","minecraft:trident",.72f,false},
 {"minecraft:snowball","minecraft:snowball",.22f,true},{"minecraft:egg","minecraft:egg",.22f,true},{"minecraft:ender_pearl","minecraft:ender_pearl",.24f,true},
 {"minecraft:experience_bottle","minecraft:experience_bottle",.27f,true},{"minecraft:firework_rocket","minecraft:firework_rocket",.40f,true},
 {"minecraft:eye_of_ender","minecraft:ender_eye",.28f,false},{"minecraft:splash_potion","minecraft:splash_potion",.30f,true},{"minecraft:lingering_potion","minecraft:lingering_potion",.30f,true},
 {"minecraft:ice_ball","minecraft:ice_ball",.25f,false},{"minecraft:fireball","minecraft:fire_charge",.75f,false},{"minecraft:small_fireball","minecraft:fire_charge",.28f,false},
 {"minecraft:wind_charge","minecraft:wind_charge",.35f,false},{"minecraft:breeze_wind_charge","minecraft:wind_charge",.35f,false}};
 const auto at=std::find_if(std::begin(rows),std::end(rows),[&](const auto& r){return type==r.entity;});if(at==std::end(rows))return false;
 ItemProjectileAppearance next;next.size=at->size;
 if(at->known_stack&&meta&&meta->item_metadata_known&&meta->item_metadata_index==8&&meta->item_metadata.item&&meta->item_metadata.count>0)next.item=meta->item_metadata;
 else if(!canonical_item_id_779(at->item,next.item.item))return false;
 next.item.count=1;out=std::move(next);return true;
}
bool primed_block_appearance779(const EntitySurvival779* meta,PrimedBlockAppearance& out)noexcept{
 if(!meta)return false;
 const auto* block=meta->scalar_metadata(9);if(!block||block->serializer!=14||!block->value||block->value>0x7fffffffu)return false;
 PrimedBlockAppearance next;next.state=block->value;if(const auto* fuse=meta->scalar_metadata(8);fuse&&fuse->serializer==1&&fuse->value<=0x7fffffffu){next.fuse_known=true;next.fuse=fuse->value;}out=next;return true;
}
namespace {
template<class Meta> auto fangs_progress(const Meta& m,uint64_t now,int)->decltype(m.entity_event_known,m.entity_event,m.entity_event_at,float()){
 if(!m.entity_event_known||m.entity_event!=4||now<m.entity_event_at||now-m.entity_event_at>=1000)return -1.f;
 return float(now-m.entity_event_at)/1000.f;
}
template<class Meta> float fangs_progress(const Meta&,uint64_t,long){return -1.f;}
}
float observed_fangs_progress779(const EntitySurvival779* meta,uint64_t now)noexcept{return meta?fangs_progress(*meta,now,0):-1.f;}
namespace {uint32_t mix(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}double unit_noise(uint32_t x){return double(mix(x)&0xffffu)/65535.-.5;}}
std::vector<MeshVertex> build_lightning_visual779(const EntityState& entity,Vec3 camera,uint64_t now,size_t limit){
 std::vector<MeshVertex> out;const Vec3 p{entity.visual_position.x-camera.x,entity.visual_position.y-camera.y,entity.visual_position.z-camera.z};
 if(limit<12||limit>384||!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||p.x*p.x+p.y*p.y+p.z*p.z>4096.)return out;
 const uint32_t seed=uint32_t(entity.id)*7334147u+uint32_t(now/110);
 auto segment=[&](Vec3 a,Vec3 b,double w,float opacity){for(unsigned axis=0;axis<2;++axis){if(out.size()+6>limit)return false;const Vec3 d=axis==0?Vec3{w,0,0}:Vec3{0,0,w};const Vec3 q[]={{a.x-d.x,a.y,a.z-d.z},{a.x+d.x,a.y,a.z+d.z},{b.x+d.x,b.y,b.z+d.z},{b.x-d.x,b.y,b.z-d.z}};for(auto i:{0,1,2,0,2,3})out.push_back({float(q[i].x),float(q[i].y),float(q[i].z),.76f,.85f,1.f,opacity});}return true;};
 Vec3 bottom=p;for(unsigned i=0;i<8;++i){Vec3 top{p.x+unit_noise(seed+i*13)*3.,p.y+(i+1)*4.5,p.z+unit_noise(seed+i*13+1)*3.};if(!segment(bottom,top,.09,.75f))break;
  if(i==3||i==5){Vec3 branch{top.x+unit_noise(seed+i*31)*7.,top.y-3.,top.z+unit_noise(seed+i*31+1)*7.};if(!segment(top,branch,.045,.45f))break;}
  bottom=top;}
 return out;
}
}
