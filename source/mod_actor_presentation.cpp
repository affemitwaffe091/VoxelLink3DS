#include "mod_actor_presentation.hpp"
#include "actor_light.hpp"
#include "mod_skeletal_worker.hpp"
#include <algorithm>
#include <cmath>
#include <set>
namespace mc {
namespace {float depth(const TexturedVertex& p,Vec3 d){return float(p.x*d.x+p.y*d.y+p.z*d.z);}bool finite(Vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);} }
ModActorFrame prepare_mod_actor_frame(ModSkeletalCache& cache,const std::vector<ModActorVisualObservation>& observations,uint64_t epoch,Vec3 origin,Vec3 direction,const WorldLighting* lighting,float daylight,ModActorFrameLimits limits,ModSkeletalWorker* demand){
 ModActorFrame result;result.epoch=epoch;if(!epoch||epoch!=cache.epoch()||!finite(origin)||!finite(direction)||observations.size()>1024||!limits.actors||limits.actors>16||!limits.materials||limits.materials>4||!limits.vertices||limits.vertices>4096)return result;
 const double length=std::sqrt(direction.x*direction.x+direction.y*direction.y+direction.z*direction.z);if(!std::isfinite(length)||length<.001)return result;direction={direction.x/length,direction.y/length,direction.z/length};
 struct Candidate {const ModActorVisualObservation* e;double distance;};std::vector<Candidate> candidates;candidates.reserve(std::min<size_t>(64,observations.size()));
 std::set<int32_t> unique;
 for(const auto& e:observations){if(e.epoch!=epoch||!e.visible||e.entity_id<0||!e.key||!finite(e.position)||!std::isfinite(e.yaw)||!std::isfinite(e.scale)||e.scale<=0||e.scale>16||e.animations.size()>4||e.attachments.size()>2)continue;const double dx=e.position.x-origin.x,dy=e.position.y-origin.y,dz=e.position.z-origin.z,dist=dx*dx+dy*dy+dz*dz;if(dist>32*32||!unique.insert(e.entity_id).second)continue;candidates.push_back({&e,dist});}
 std::sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){return a.distance==b.distance?a.e->entity_id<b.e->entity_id:a.distance<b.distance;});
 std::array<std::vector<TexturedVertex>,4> translucent;size_t admitted=0;
 auto layers_for=[](const PreparedModSkeletalAsset& asset,const std::vector<ModActorAnimationObservation>& observations,std::vector<SkeletonAnimationLayer>& layers){if(observations.size()>4)return false;for(const auto& a:observations){auto* clip=asset.clip(a.clip);if(!clip||(a.queries.known&~asset.key.numeric_queries))return false;layers.push_back({clip,a.elapsed,a.weight,&a.queries});}return true;};
 auto append=[&](const std::shared_ptr<const PreparedModSkeletalAsset>& asset,const SkeletonPose& pose,const SkeletonMeshInput& input){
  size_t group=0;for(;group<result.groups.size();++group)if(result.groups[group].asset==asset)break;if(group==limits.materials||admitted>=limits.vertices){++result.budget_refused;return false;}
  TexturedMesh mesh;if(!build_mod_skeletal_mesh(asset->model,pose,asset->texture,input,limits.vertices-admitted,mesh)){++result.unsupported;return false;}
  const float distance=float(input.x*direction.x+input.y*direction.y+input.z*direction.z);
  if(group==result.groups.size())result.groups.push_back({asset,{},distance});
  auto& next=result.groups[group];next.furthest=std::max(next.furthest,distance);auto split=mesh.vertices.begin()+mesh.stats.opaque_vertices;next.mesh.vertices.insert(next.mesh.vertices.end(),mesh.vertices.begin(),split);translucent[group].insert(translucent[group].end(),split,mesh.vertices.end());next.mesh.stats.quads+=mesh.stats.quads;next.mesh.stats.faces+=mesh.stats.faces;admitted+=mesh.vertices.size();return true;
 };
 struct DeferredAttachments{const ModActorVisualObservation* observation;std::shared_ptr<const PreparedModSkeletalAsset> asset;SkeletonPose pose;SkeletonMeshInput input;};std::vector<DeferredAttachments> deferred;deferred.reserve(limits.actors);
 for(const auto& c:candidates){const auto& e=*c.e;if(result.drawn.size()>=limits.actors||admitted>=limits.vertices){++result.budget_refused;continue;}auto asset=cache.find(*e.key,epoch);if(!asset){++result.missing;if(demand&&demand->enqueue(*e.key,epoch))++result.requests;continue;}
  std::vector<SkeletonAnimationLayer> layers;SkeletonPose pose;if(!layers_for(*asset,e.animations,layers)||!evaluate_mod_skeleton(asset->model,layers,pose)){++result.unsupported;continue;}
  SkeletonMeshInput input;input.x=e.position.x-origin.x;input.y=e.position.y-origin.y;input.z=e.position.z-origin.z;input.yaw=e.yaw;input.scale=e.scale;input.light=actor_light_at779(lighting,e.position.x,e.position.y+.5*e.scale,e.position.z,daylight);input.view_direction={float(direction.x),float(direction.y),float(direction.z)};
  if(!append(asset,pose,input))continue;
  result.drawn.push_back(e.entity_id);
  if(!e.attachments.empty())deferred.push_back({&e,std::move(asset),std::move(pose),input});
 }
 // Bodies have priority over cosmetic equipment under the two-material
 // default. A nearby entity's extra texture must not hide another actor.
 for(const auto& pending:deferred){const auto& e=*pending.observation;const auto& asset=pending.asset;const auto& pose=pending.pose;const auto& input=pending.input;
  for(const auto& attachment:e.attachments){if(!attachment.key||attachment.bone.empty()||attachment.bone.size()>128||attachment.locator.empty()||attachment.locator.size()>128||!std::isfinite(attachment.scale)||attachment.scale<.0625f||attachment.scale>16){++result.unsupported;continue;}
   auto child=cache.find(*attachment.key,epoch);if(!child){++result.missing;if(demand&&demand->enqueue(*attachment.key,epoch))++result.requests;continue;}SkeletonMatrix transform;if(!skeleton_attachment(asset->model,pose,attachment.bone,attachment.locator,transform)){++result.unsupported;continue;}
   for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col)transform.m[row*4+col]*=attachment.scale;
   SkeletonPose child_pose;std::vector<SkeletonAnimationLayer> child_layers;if(!layers_for(*child,attachment.animations,child_layers)||!evaluate_mod_skeleton(child->model,child_layers,child_pose)){++result.unsupported;continue;}
   auto attached=input;attached.attachment=&transform;if(append(child,child_pose,attached))++result.attachments_drawn;
  }
 }

 for(size_t g=0;g<result.groups.size();++g){auto& mesh=result.groups[g].mesh;auto& trans=translucent[g];mesh.stats.opaque_vertices=mesh.vertices.size();struct Face {size_t start;float distance;};std::vector<Face> faces;faces.reserve(trans.size()/6);for(size_t i=0;i<trans.size();i+=6){float d=0;for(size_t k=0;k<6;++k)d+=depth(trans[i+k],direction);faces.push_back({i,d});}std::stable_sort(faces.begin(),faces.end(),[](const Face& a,const Face& b){return a.distance>b.distance;});for(const auto& f:faces)mesh.vertices.insert(mesh.vertices.end(),trans.begin()+f.start,trans.begin()+f.start+6);}
 return result;
}
}
#ifdef __3DS__
namespace mc {
bool ModActorPica::release(bool owner_idle,shaderProgram_s* fallback){if(!owner_idle||!fallback)return false;for(auto& s:slots_){if(!s.draw.release(true,fallback))return false;s.asset.reset();s.active=false;s.depth=0;}epoch_=0;return true;}
bool ModActorPica::upload(const ModActorFrame& frame,bool owner_idle,shaderProgram_s* fallback){
 if(!owner_idle||!fallback||!frame.epoch||frame.groups.size()>slots_.size())return false;
 size_t total=0;std::set<const PreparedModSkeletalAsset*> unique;for(const auto& g:frame.groups){if(!g.asset||!unique.insert(g.asset.get()).second||!validate_dynamic_textured_mesh(g.mesh,4096)||!std::isfinite(g.furthest)||g.mesh.vertices.size()>4096-total)return false;total+=g.mesh.vertices.size();}
 if(epoch_!=frame.epoch){if(!release(true,fallback))return false;epoch_=frame.epoch;}
 for(auto& s:slots_){s.active=false;if(s.asset&&std::none_of(frame.groups.begin(),frame.groups.end(),[&](const auto& g){return g.asset==s.asset;})){if(!s.draw.release(true,fallback))return false;s.asset.reset();}}
 for(const auto& g:frame.groups){auto it=std::find_if(slots_.begin(),slots_.end(),[&](const auto& s){return s.asset==g.asset;});if(it==slots_.end()){it=std::find_if(slots_.begin(),slots_.end(),[](const auto& s){return !s.asset;});if(it==slots_.end()||!it->draw.initialize(g.asset->texture.atlas,4096,true)){for(auto& s:slots_)s.active=false;return false;}it->asset=g.asset;}
  if(!it->draw.upload(g.mesh,nullptr,true)){it->draw.release(true,fallback);it->asset.reset();for(auto& s:slots_)s.active=false;return false;}it->depth=g.furthest;it->active=true;
 }return true;
}
bool ModActorPica::draw(const C3D_Mtx& matrix,bool transparent){bool drawn=false;std::array<unsigned,4> order{0,1,2,3};if(transparent)std::sort(order.begin(),order.end(),[&](unsigned a,unsigned b){return slots_[a].depth==slots_[b].depth?a<b:slots_[a].depth>slots_[b].depth;});for(unsigned i:order)if(slots_[i].active)drawn|=slots_[i].draw.draw(matrix,transparent);return drawn;}
}
#endif
