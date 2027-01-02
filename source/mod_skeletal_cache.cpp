#include "mod_skeletal_cache.hpp"
#include "mod_texture.hpp"
#include <algorithm>
#include <limits>
#include <new>
#include <set>
namespace mc {
namespace {
bool hash(std::string_view value,size_t n){if(value.size()!=n)return false;for(char c:value)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;return true;}
bool member(std::string_view path,std::string_view suffix){if(path.size()>240||path.size()<=suffix.size()||path.substr(0,7)!="assets/"||path.substr(path.size()-suffix.size())!=suffix)return false;unsigned segments=0;for(size_t start=0;start<path.size();){auto slash=path.find('/',start);auto part=path.substr(start,slash==path.npos?path.size()-start:slash-start);if(part.empty()||part=="."||part=="..")return false;for(char c:part)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'))return false;++segments;if(slash==path.npos)break;start=slash+1;if(start==path.size())return false;}return segments>=4;}
bool token(std::string_view name){if(name.empty()||name.size()>128)return false;for(unsigned char c:name)if(c<33||c>126||c=='\\'||c=='"')return false;return true;}
bool cancelled(const std::atomic<bool>* cancel){return cancel&&cancel->load();}
size_t estimate(const PreparedModSkeletalAsset& a){size_t bytes=sizeof a+a.texture.atlas.pixels().capacity()+a.texture.blended_tiles.capacity()+a.model.bones.capacity()*sizeof(SkeletonBone)+a.model.order.capacity()*sizeof(unsigned)+a.clips.capacity()*sizeof(ModSkeletalClip)+4096;
 for(const auto& b:a.model.bones){bytes+=b.name.capacity()+b.cubes.capacity()*sizeof(SkeletonCube)+b.locators.capacity()*sizeof(SkeletonLocator);for(const auto& l:b.locators)bytes+=l.name.capacity();}
 for(const auto& c:a.clips){bytes+=c.name.capacity()+c.model_identifier.capacity()+c.tracks.capacity()*sizeof(SkeletonTrack)+c.expressions.capacity()*sizeof(ModNumericExpression);for(const auto& expression:c.expressions)bytes+=expression.code.capacity()*sizeof(ModNumericInstruction);for(const auto& t:c.tracks)for(const auto* k:{&t.position,&t.rotation,&t.scale})bytes+=k->keys.capacity()*sizeof(SkeletonKey);}
 return bytes;
}
}
bool ModSkeletalAssetKey::operator==(const ModSkeletalAssetKey& b)const{return protocol==b.protocol&&dialect==b.dialect&&numeric_queries==b.numeric_queries&&manifest_sha256==b.manifest_sha256&&archive_sha512==b.archive_sha512&&geometry_path==b.geometry_path&&geometry_id==b.geometry_id&&animation_path==b.animation_path&&texture_path==b.texture_path&&clips==b.clips;}
bool ModSkeletalAssetKey::valid()const{
 if((dialect!=SkeletonDialect::bedrock&&dialect!=SkeletonDialect::geckolib4)||!protocol||(numeric_queries&~mod_numeric_query_mask)||!hash(manifest_sha256,64)||!hash(archive_sha512,128)||!member(geometry_path,".json")||!token(geometry_id)||!member(texture_path,".png")||clips.size()>8)return false;
 if(clips.empty())return animation_path.empty();
 if(!member(animation_path,".json"))return false;
 std::set<std::string_view> unique;for(const auto& c:clips)if(!token(c)||!unique.insert(c).second)return false;return true;
}
bool PreparedModSkeletalAsset::valid()const{
 if(!key.valid()||model.identifier!=key.geometry_id||model.dialect!=key.dialect||!model.width||!model.height||model.width!=texture.width||model.height!=texture.height||model.bones.empty()||model.bones.size()>mod_skeleton_max_bones||model.cubes>mod_skeleton_max_cubes||model.order.size()!=model.bones.size()||!texture.atlas.count()||texture.atlas.count()!=size_t(texture.columns)*texture.rows||texture.blended_tiles.size()!=texture.atlas.count()||clips.size()!=key.clips.size()||!resident_bytes||resident_bytes>ModSkeletalCache::max_single||resident_bytes!=estimate(*this))return false;
 for(size_t i=0;i<clips.size();++i)if(clips[i].name!=key.clips[i]||clips[i].model_identifier!=model.identifier||clips[i].dialect!=model.dialect||clips[i].expressions.size()>64)return false;else for(const auto& expression:clips[i].expressions)if(expression.queries&~key.numeric_queries||expression.code.empty()||expression.code.size()>64)return false;
 return true;
}
const ModSkeletalClip* PreparedModSkeletalAsset::clip(std::string_view exact)const noexcept{for(const auto& c:clips)if(c.name==exact)return &c;return nullptr;}
bool prepare_mod_skeletal_asset(const ModSkeletalAssetKey& key,ModSkeletalAssetRead read,const void* context,const std::atomic<bool>* cancel,std::shared_ptr<const PreparedModSkeletalAsset>& out){
 if(!key.valid()||!read||cancelled(cancel))return false;
 auto next=std::shared_ptr<PreparedModSkeletalAsset>(new(std::nothrow) PreparedModSkeletalAsset);if(!next)return false;next->key=key;
 std::vector<uint8_t> bytes;if(!read(context,key.geometry_path,256u*1024u,bytes,cancel)||bytes.empty()||bytes.size()>256u*1024u||cancelled(cancel)||!parse_mod_skeletal_geometry(bytes.data(),bytes.size(),key.geometry_id,next->model,key.dialect))return false;
 std::vector<uint8_t>().swap(bytes);
 if(!key.clips.empty()){
  if(!read(context,key.animation_path,512u*1024u,bytes,cancel)||bytes.empty()||bytes.size()>512u*1024u)return false;
  for(const auto& clip:key.clips){if(cancelled(cancel))return false;ModSkeletalClip c;if(!parse_mod_skeletal_animation(bytes.data(),bytes.size(),clip,next->model,c,key.numeric_queries))return false;next->clips.push_back(std::move(c));if(estimate(*next)>ModSkeletalCache::max_single)return false;}
  std::vector<uint8_t>().swap(bytes);
 }
 if(!read(context,key.texture_path,pack_png_max_bytes,bytes,cancel)||bytes.empty()||bytes.size()>pack_png_max_bytes||cancelled(cancel))return false;
 std::unique_ptr<ModelSheetPixels> sheet(new(std::nothrow) ModelSheetPixels);if(!sheet||!decode_model_sheet_png(bytes.data(),bytes.size(),*sheet)||sheet->width!=next->model.width||sheet->height!=next->model.height||cancelled(cancel))return false;
 std::vector<uint8_t>().swap(bytes);
 if(!prepare_mod_skeletal_texture(sheet->width,sheet->height,sheet->rgba.data(),size_t(sheet->width)*sheet->height*4,next->texture)||cancelled(cancel))return false;
 next->resident_bytes=estimate(*next);if(!next->valid())return false;out=std::move(next);return true;
}
bool ModSkeletalCache::begin(uint64_t epoch){if(!epoch||epoch<=epoch_)return false;for(const auto& e:entries_)if(e.asset.use_count()!=1)return false;entries_.clear();resident_=0;serial_=0;epoch_=epoch;return true;}
std::shared_ptr<const PreparedModSkeletalAsset> ModSkeletalCache::find(const ModSkeletalAssetKey& key,uint64_t epoch){if(!epoch||epoch!=epoch_)return {};for(auto& e:entries_)if(e.asset->key==key){e.used=++serial_;return e.asset;}return {};}
bool ModSkeletalCache::commit(std::shared_ptr<const PreparedModSkeletalAsset> a,uint64_t epoch){
 if(!a||!epoch||epoch!=epoch_||!a->valid()||a->resident_bytes>budget_)return false;
 for(auto& e:entries_)if(e.asset->key==a->key){e.used=++serial_;return true;}
 // First plan evictions transactionally. Pinned frame/worker assets remain in
 // the byte budget; no evict-while-referenced hidden memory growth.
 std::vector<size_t> remove;size_t next_bytes=resident_,next_count=entries_.size();
 while(next_count>=max_entries||a->resident_bytes>budget_-next_bytes){size_t least=entries_.size();for(size_t i=0;i<entries_.size();++i)if(entries_[i].asset.use_count()==1&&std::find(remove.begin(),remove.end(),i)==remove.end()&&(least==entries_.size()||entries_[i].used<entries_[least].used))least=i;if(least==entries_.size())return false;remove.push_back(least);next_bytes-=entries_[least].asset->resident_bytes;--next_count;}
 std::sort(remove.rbegin(),remove.rend());for(auto i:remove)entries_.erase(entries_.begin()+i);resident_=next_bytes+a->resident_bytes;entries_.push_back({++serial_,std::move(a)});return true;
}
}
