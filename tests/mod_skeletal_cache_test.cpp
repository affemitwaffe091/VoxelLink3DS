#include "mod_actor_presentation.hpp"
#include "mod_skeletal_cache.hpp"
#include "mod_skeletal_worker.hpp"
#include "mod_skeletal_fixture.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <zlib.h>
using namespace mc;using namespace neutral_skeleton_fixture;
namespace {
using Files=std::map<std::string,std::vector<uint8_t>,std::less<>>;
void u32(std::vector<uint8_t>& v,uint32_t x){for(int i=3;i>=0;--i)v.push_back(uint8_t(x>>(8*i)));}
void chunk(std::vector<uint8_t>& v,const char* name,const std::vector<uint8_t>& data){u32(v,uint32_t(data.size()));auto start=v.size();v.insert(v.end(),name,name+4);v.insert(v.end(),data.begin(),data.end());u32(v,uint32_t(crc32(0,v.data()+start,uint32_t(4+data.size()))));}
std::vector<uint8_t> png(){std::vector<uint8_t> v{137,80,78,71,13,10,26,10},head;u32(head,128);u32(head,64);head.insert(head.end(),{8,6,0,0,0});chunk(v,"IHDR",head);std::vector<uint8_t> raw(64*(1+128*4),255);for(unsigned y=0;y<64;y++)raw[y*(1+128*4)]=0;uLongf size=compressBound(raw.size());std::vector<uint8_t> encoded(size);assert(compress2(encoded.data(),&size,raw.data(),raw.size(),1)==Z_OK);encoded.resize(size);chunk(v,"IDAT",encoded);chunk(v,"IEND",{});return v;}
bool read(const void* ptr,std::string_view key,size_t limit,std::vector<uint8_t>& out,const std::atomic<bool>* cancel){const auto& files=*static_cast<const Files*>(ptr);auto i=files.find(key);if(i==files.end()||i->second.size()>limit||(cancel&&cancel->load()))return false;out=i->second;return true;}
}
int main(){Files files;ModSkeletalAssetKey key{767,std::string(64,'a'),std::string(128,'b'),"assets/neutral/geo/model.geo.json","geometry.neutral","assets/neutral/animations/model.animation.json","assets/neutral/textures/entity/model.png",{"animation.neutral.hold","animation.neutral.loop"}};files[key.geometry_path]={b(geo),b(geo)+strlen(geo)};files[key.animation_path]={b(anim),b(anim)+strlen(anim)};files[key.texture_path]=png();std::atomic<bool> cancel{false};std::shared_ptr<const PreparedModSkeletalAsset> asset;
 assert(key.valid()&&prepare_mod_skeletal_asset(key,read,&files,&cancel,asset)&&asset&&asset->clips.size()==2&&asset->clip(key.clips[0])&&asset->resident_bytes<ModSkeletalCache::max_single);
 {ModSkeletalCache frame_cache;assert(frame_cache.begin(7)&&frame_cache.commit(asset,7));
 ModActorVisualObservation actor;actor.entity_id=42;actor.epoch=7;actor.key=&key;actor.position={0,-.8,4};actor.yaw=180;actor.visible=true;actor.animations={{key.clips[0],1,1}};
 auto frame=prepare_mod_actor_frame(frame_cache,{actor},7,{},{0,0,1});assert(frame.epoch==7&&frame.groups.size()==1&&frame.drawn==std::vector<int32_t>{42}&&frame.groups[0].mesh.vertices.size()>0);
 const auto body_vertices=frame.groups[0].mesh.vertices.size();actor.attachments={{&key,"arm","held",.5f,{}}};frame=prepare_mod_actor_frame(frame_cache,{actor},7,{},{0,0,1});assert(frame.attachments_drawn==1&&frame.groups[0].mesh.vertices.size()==body_vertices*2);
 actor.attachments[0].locator="unknown";frame=prepare_mod_actor_frame(frame_cache,{actor},7,{},{0,0,1});assert(frame.attachments_drawn==0&&frame.unsupported==1&&frame.groups[0].mesh.vertices.size()==body_vertices);actor.attachments.clear();
 auto limit=prepare_mod_actor_frame(frame_cache,{actor},7,{},{0,0,1},nullptr,1,{1,1,6});assert(limit.drawn.empty());assert(prepare_mod_actor_frame(frame_cache,{actor},7,{},{0,0,1},nullptr,1,{1,5,4096}).drawn.empty());
 actor.animations[0].clip="unobserved.clip";frame=prepare_mod_actor_frame(frame_cache,{actor},7,{},{0,0,1});assert(frame.groups.empty()&&frame.unsupported==1);
 actor.epoch=6;assert(prepare_mod_actor_frame(frame_cache,{actor},7,{},{0,0,1}).drawn.empty());actor.epoch=7;actor.visible=false;assert(prepare_mod_actor_frame(frame_cache,{actor},7,{},{0,0,1}).drawn.empty());}
 auto bad=key;bad.texture_path="assets/neutral/../model.png";assert(!bad.valid()&&!prepare_mod_skeletal_asset(bad,read,&files,&cancel,asset)&&asset->key==key);bad=key;bad.clips.push_back("animation.neutral.expression");assert(!prepare_mod_skeletal_asset(bad,read,&files,&cancel,asset)&&asset->key==key);
 cancel=true;assert(!prepare_mod_skeletal_asset(key,read,&files,&cancel,asset));cancel=false;
 ModSkeletalCache cache(asset->resident_bytes+8);assert(cache.begin(1)&&cache.commit(asset,1));auto pinned=cache.find(key,1);assert(pinned&&cache.resident_bytes()==asset->resident_bytes&&!cache.begin(2));
 auto other=key;other.archive_sha512=std::string(128,'c');std::shared_ptr<const PreparedModSkeletalAsset> second;assert(prepare_mod_skeletal_asset(other,read,&files,&cancel,second));assert(!cache.commit(second,1)&&cache.find(key,1));
 {auto third_key=key;third_key.manifest_sha256=std::string(64,'d');std::shared_ptr<const PreparedModSkeletalAsset> third;assert(prepare_mod_skeletal_asset(third_key,read,&files,&cancel,third));ModSkeletalCache priority;assert(priority.begin(12)&&priority.commit(asset,12)&&priority.commit(second,12)&&priority.commit(third,12));ModActorVisualObservation front;front.entity_id=1;front.epoch=12;front.key=&key;front.visible=true;front.position={0,0,2};front.attachments={{&other,"arm","held",1,{}}};auto back=front;back.entity_id=2;back.key=&third_key;back.position={0,0,4};back.attachments.clear();auto body_priority=prepare_mod_actor_frame(priority,{front,back},12,{},{0,0,1});assert(body_priority.drawn.size()==2&&body_priority.groups.size()==2&&body_priority.attachments_drawn==0&&body_priority.budget_refused==1);}

 pinned.reset();asset.reset();assert(cache.commit(second,1)&&!cache.find(key,1)&&cache.find(other,1));assert(!cache.commit(second,2));second.reset();assert(cache.begin(2)&&!cache.find(other,1)&&cache.resident_bytes()==0);
 // Exact audited key worker mailbox, no render-thread archive reads.
 ModSkeletalWorker worker;auto prepare=[](void* context,const ModSkeletalAssetKey& k,const std::atomic<bool>* stop,std::shared_ptr<const PreparedModSkeletalAsset>& out){return prepare_mod_skeletal_asset(k,read,context,stop,out);};
 assert(worker.begin(3,{key,other})&&cache.begin(3));assert(worker.enqueue(key,3)&&!worker.enqueue(key,3)&&!worker.enqueue(bad,3));
 assert(worker.service_one(prepare,&files)&&worker.commit_ready(cache,3)==ModSkeletalPublish::committed&&cache.find(key,3));
 pinned=cache.find(key,3);assert(worker.enqueue(other,3)&&worker.service_one(prepare,&files)&&worker.commit_ready(cache,3)==ModSkeletalPublish::blocked);pinned.reset();assert(worker.commit_ready(cache,3)==ModSkeletalPublish::committed&&!cache.find(key,3)&&cache.find(other,3));
 worker.cancel();assert(!worker.enqueue(key,3)&&worker.commit_ready(cache,3)==ModSkeletalPublish::stale);assert(worker.begin(4,{key})&&cache.begin(4));
 assert(worker.enqueue(key,4));Files empty;assert(worker.service_one(prepare,&empty)&&worker.commit_ready(cache,4)==ModSkeletalPublish::failed&&!worker.enqueue(key,4));
 ModSkeletalCache demand_cache;ModSkeletalWorker demand_worker;assert(demand_cache.begin(8)&&demand_worker.begin(8,{key}));ModActorVisualObservation visible;visible.entity_id=19;visible.epoch=8;visible.key=&key;visible.position={0,0,3};visible.visible=true;auto missing=prepare_mod_actor_frame(demand_cache,{visible},8,{},{0,0,1},nullptr,1,{},&demand_worker);assert(missing.missing==1&&missing.requests==1&&missing.drawn.empty());missing=prepare_mod_actor_frame(demand_cache,{visible},8,{},{0,0,1},nullptr,1,{},&demand_worker);assert(missing.requests==0);assert(demand_worker.service_one(prepare,&files)&&demand_worker.commit_ready(demand_cache,8)==ModSkeletalPublish::committed);assert(prepare_mod_actor_frame(demand_cache,{visible},8,{},{0,0,1},nullptr,1,{},&demand_worker).drawn.size()==1);
 ModSkeletalWorker stale;assert(stale.begin(10,{key})&&stale.enqueue(key,10));struct CancelInFlight{ModSkeletalWorker* worker;Files* files;};CancelInFlight cancel_job{&stale,&files};auto cancel_cb=[](void* context,const ModSkeletalAssetKey& k,const std::atomic<bool>* stop,std::shared_ptr<const PreparedModSkeletalAsset>& result){auto& job=*static_cast<CancelInFlight*>(context);job.worker->cancel();assert(!job.worker->begin(11,{k}));return prepare_mod_skeletal_asset(k,read,job.files,stop,result);};assert(stale.service_one(cancel_cb,&cancel_job)&&!stale.busy());assert(stale.begin(11,{key}));
 puts("Worker-prepared skeletal asset exact manifest/archive/member identity, real PNG, selected numeric clips, cancel and pinned bounded LRU stale epoch refusal PASS");}
