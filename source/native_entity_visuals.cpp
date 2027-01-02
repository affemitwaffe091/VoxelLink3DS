#include "native_entity_visuals.hpp"
#include "mods.hpp"
#include <algorithm>
#include <cmath>
#include <set>
namespace mc {
namespace {
bool finite(Vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
}
bool NativeEntityVisualRegistry::add_compiled(std::string_view module,std::string_view type,std::vector<ModSkeletalAssetKey> keys,NativeActorSelector select,void* context){
 if(connection_||rules_.size()>=128||!native_fabric_module_id(module)||!valid_mod_id(type)||type.rfind("minecraft:",0)==0||keys.empty()||keys.size()>16||!select)return false;
 for(const auto& row:rules_)if(row.type==type)return false;
 for(size_t i=0;i<keys.size();++i){if(!keys[i].valid())return false;for(size_t k=0;k<i;++k)if(keys[k]==keys[i])return false;}
 rules_.push_back({std::string(module),std::string(type),std::move(keys),select,context,0,false});return true;
}
bool NativeEntityVisualRegistry::required_assets(std::string_view module,const NativeCompatibilityIdentity& id,std::string_view digest,std::vector<ModSkeletalAssetKey>& out)const{
 if(!id.valid()||!native_digest(digest,64))return false;
 const auto artifact=std::find_if(id.artifacts.begin(),id.artifacts.end(),[&](const auto& a){return a.mod_id==module;});if(artifact==id.artifacts.end())return false;
 std::vector<ModSkeletalAssetKey> candidate;for(const auto& row:rules_)if(row.module==module)for(const auto& key:row.keys){
  if(key.protocol!=id.protocol||key.manifest_sha256!=digest||key.archive_sha512!=artifact->sha512)return false;
  if(std::find(candidate.begin(),candidate.end(),key)==candidate.end()){if(candidate.size()>=64)return false;candidate.push_back(key);}
 }
 out.swap(candidate);return true;
}
void NativeEntityVisualRegistry::retire(){facts_=nullptr;modules_=nullptr;identity_={};digest_.clear();source_={};connection_=world_=asset_epoch_=0;for(auto& r:rules_){r.active=false;r.local=0;}}
bool NativeEntityVisualRegistry::activate(const NativeGameplayFacts& f,const NativeCompatibilityIdentity& id,std::string_view digest,const NativeModuleRegistry& modules,NativeEntityObservationSource source,uint64_t connection,uint64_t world,uint64_t asset_epoch){
 retire();if(!connection||!asset_epoch||!source.observe||!f.receipt_verified()||!f.compatible(id,digest)||!modules.matches_active_identity(connection,id))return false;
 std::set<std::string> seen;
 for(auto& row:rules_){if(!(modules.module_capabilities(connection,row.module)&native_render))continue;
  if(!modules.active_module(row.module,connection,world,native_render)){retire();return false;}
  if(seen.insert(row.module).second){std::vector<ModSkeletalAssetKey> assets;if(!required_assets(row.module,id,digest,assets)||assets.empty()){retire();return false;}}
  if(!f.entry("minecraft:entity_type",row.type,row.local)||!f.entity(row.local)){retire();return false;}row.active=true;
 }
 facts_=&f;modules_=&modules;identity_=id;digest_=digest;source_=source;connection_=connection;world_=world;asset_epoch_=asset_epoch;return true;
}
bool NativeEntityVisualRegistry::advance_world(uint64_t connection,uint64_t world){if(!connection_||connection!=connection_||world<=world_||!modules_)return false;for(const auto& row:rules_)if(row.active&&!modules_->active_module(row.module,connection,world,native_render))return false;world_=world;return true;}
bool NativeEntityVisualRegistry::collect(const std::vector<EntityState>& entities,std::vector<ModActorVisualObservation>& output)const{
 output.clear();
 if(!facts_||!modules_||entities.size()>4096||!facts_->receipt_verified()||!facts_->compatible(identity_,digest_)||!modules_->matches_active_identity(connection_,identity_))return false;
 std::vector<ModActorVisualObservation> candidate;std::set<int32_t> seen;
 for(const auto& entity:entities){if(entity.id<0||!finite(entity.visual_position)||!std::isfinite(entity.visual_yaw))continue;
  const auto rule=std::find_if(rules_.begin(),rules_.end(),[&](const auto& r){return r.active&&r.local==entity.type;});if(rule==rules_.end()||!modules_->active_module(rule->module,connection_,world_,native_render))continue;
  NativeEntityObservation observed{};if(!source_.observe(source_.context,entity,observed)||observed.connection!=connection_||observed.world!=world_||observed.entity!=entity.id||observed.type!=entity.type||!observed.spawn_known||!observed.metadata_reliable||(!observed.scale_known&&!observed.static_shape_confirmed))continue;
  const auto* type=facts_->entity(entity.type);if(!type)continue;const double actual_scale=observed.scale_known?observed.scale:1.0;if(!std::isfinite(actual_scale)||actual_scale<.0625||actual_scale>16)continue;
  NativeActorSelection selection;if(!rule->select(rule->context,{facts_,type,&entity,observed,source_},selection)||!selection.visible||selection.model>=rule->keys.size()||selection.animations.size()>4||selection.attachments.size()>2||!std::isfinite(selection.scale_multiplier)||selection.scale_multiplier<=0)continue;
  const auto& key=rule->keys[selection.model];const double scale=actual_scale*selection.scale_multiplier;if(!std::isfinite(scale)||scale<.0625||scale>16)continue;
  bool valid=true;for(const auto& animation:selection.animations)if(std::find(key.clips.begin(),key.clips.end(),animation.clip)==key.clips.end()||!std::isfinite(animation.elapsed)||animation.elapsed<0||!std::isfinite(animation.weight)||animation.weight<0||animation.weight>1||(animation.queries.known&~key.numeric_queries)){valid=false;break;}
  if(!valid||!seen.insert(entity.id).second)continue;
  if(candidate.size()>=1024)break;
  ModActorVisualObservation observation{entity.id,asset_epoch_,&key,entity.visual_position,entity.visual_yaw,float(scale),true,std::move(selection.animations),{}};
  for(auto& a:selection.attachments){if(a.model>=rule->keys.size()||a.bone.empty()||a.bone.size()>128||a.locator.empty()||a.locator.size()>128||!std::isfinite(a.scale)||a.scale<.0625f||a.scale>16||a.animations.size()>4)continue;const auto& child=rule->keys[a.model];bool known=true;for(const auto& animation:a.animations)if(std::find(child.clips.begin(),child.clips.end(),animation.clip)==child.clips.end()||!std::isfinite(animation.elapsed)||animation.elapsed<0||!std::isfinite(animation.weight)||animation.weight<0||animation.weight>1||(animation.queries.known&~child.numeric_queries)){known=false;break;}if(known)observation.attachments.push_back({&child,std::move(a.bone),std::move(a.locator),a.scale,std::move(a.animations)});}
  candidate.push_back(std::move(observation));
 }
 output.swap(candidate);return true;
}
}
