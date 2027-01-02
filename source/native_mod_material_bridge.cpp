#include "native_mod_material_bridge.hpp"
#include "native_mod_visuals.hpp"
#include <algorithm>
#include <cmath>
#include <set>
namespace mc {
namespace {
bool full_xz(const Box& b){return b.min_x==0&&b.min_z==0&&b.max_x==1&&b.max_z==1;}
bool property(std::string_view all,std::string_view token){size_t start=0;while(start<all.size()){auto comma=all.find(',',start);auto n=all.substr(start,comma==all.npos?all.size()-start:comma-start);if(n==token)return true;if(comma==all.npos)break;start=comma+1;}return false;}
FluidKind fluid(const NativeGameplayFacts& facts,BlockState state,std::string_view properties){
 const auto* env=facts.environment(state);if(!env||!std::isfinite(env->water)||!std::isfinite(env->lava)||env->water<0||env->lava<0)return FluidKind::unknown;
 const auto* shape=facts.shape(state,false);if(!shape)return FluidKind::unknown;
 if(env->water==0&&env->lava==0)return shape->size()==1&&full_xz(shape->front())&&shape->front().min_y==0&&shape->front().max_y==1?FluidKind::solid:FluidKind::complex;
 if(env->lava!=0||std::abs(env->water-8.f/9.f)>.00001f||!property(properties,"waterlogged=true")||shape->size()!=1||!full_xz(shape->front()))return FluidKind::complex;
 const auto& b=shape->front();if(b.min_y==0&&b.max_y==.5)return FluidKind::waterlogged_bottom_slab;if(b.min_y==.5&&b.max_y==1)return FluidKind::waterlogged_top_slab;return FluidKind::complex;
}
}
bool bind_verified_native_mod_visuals(FullVanillaMaterials& materials,ItemIconOverlay& icons,const NativeGameplayFacts& facts,const NativeCompatibilityIdentity& identity,std::string_view source_digest,const NativeModResourceArchive& archive,const NativeModTerrainRequest& request,ResourceProgress& progress,NativeModTerrainReport& report){
 NativeModTerrainReport next;
 auto refuse=[&](std::string_view why){next.refusal=why;report=next;return false;};
 if(!identity.valid()||!facts.receipt_verified()||!facts.compatible(identity,source_digest)||request.block_namespaces.size()>8||request.item_namespaces.size()>8||progress.cancel.load())return refuse("incompatible or cancelled facts");
 const auto* actual_archive=archive.identity();if(!actual_archive)return refuse("unverified archive");
 const auto expected=std::find_if(identity.artifacts.begin(),identity.artifacts.end(),[&](const auto& a){return a.mod_id==request.mod_id;});
 if(expected==identity.artifacts.end()||expected->size!=actual_archive->bytes||expected->sha1!=actual_archive->sha1||expected->sha512!=actual_archive->sha512)return refuse("artifact identity");
 NativeFabricMetadata meta;if(!archive.fabric_metadata(meta,&progress.cancel)||meta.id!=expected->mod_id||meta.version!=expected->version)return refuse("artifact metadata");
 auto entries=[&](std::string_view registry,const std::vector<std::string>& namespaces,std::vector<uint32_t>& ids){std::set<std::string> unique;for(const auto& ns:namespaces){if(!native_fabric_module_id(ns)||ns=="minecraft"||!unique.insert(ns).second)return false;std::vector<uint32_t> selected;if(!facts.namespace_entries(registry,ns,selected)||selected.empty()||selected.size()>4096-ids.size())return false;ids.insert(ids.end(),selected.begin(),selected.end());}return true;};
 std::vector<uint32_t> blocks,items;if(!entries("minecraft:block",request.block_namespaces,blocks)||!entries("minecraft:item",request.item_namespaces,items)||(blocks.empty()&&items.empty()))return refuse("namespace facts");
 next.blocks=unsigned(blocks.size());next.items_expected=unsigned(items.size());
 std::vector<NativeModMaterialBinding> bindings;std::vector<NativeModStateVisualRequest> state_requests;std::vector<NativeModItemVisualRequest> item_requests;std::set<BlockState> seen;
 for(auto block:blocks){const auto name=facts.name("minecraft:block",block);std::vector<uint32_t> states;if(name.empty()||!facts.ordered_states("minecraft:block",name,states)||states.empty()||states.size()>4096-bindings.size())return refuse("block state facts");next.expected+=unsigned(states.size());
  for(auto state:states){if(progress.cancel.load())return refuse("cancelled");const NativeBlockFact* owner=nullptr;const auto* fact=facts.state(state,&owner);std::string properties;
   if(!fact||!owner||owner->id!=block||(state&0xf0000000u)!=0x10000000u||!seen.insert(state).second||!facts.canonical_properties(state,properties))return refuse("stable block state facts");
   bindings.push_back({state,fluid(facts,state,properties)});state_requests.push_back({state,std::string(name),std::move(properties)});
  }
 }
 seen.clear();for(auto item:items){const auto name=facts.name("minecraft:item",item);if((item&0xf0000000u)!=0x10000000u||!facts.item(item)||name.empty()||icons.count(item)||!seen.insert(item).second)return refuse("stable item facts or collision");item_requests.push_back({item,std::string(name)});}
 NativeModVisuals staged;NativeModArchiveIdentity exact{expected->size,expected->sha1,expected->sha512};
 if(!prepare_native_mod_visuals(archive,exact,state_requests,item_requests,progress,staged)||progress.cancel.load())return refuse("required static resources unavailable");
 constexpr size_t icon_budget=2*1024*1024,icon_node_estimate=sizeof(ItemIconOverlay::value_type)+64;
 if(staged.terrain.bound_states()!=bindings.size()||staged.icons.size()!=item_requests.size()||icons.size()>icon_budget/icon_node_estimate||staged.icons.size()>icon_budget/icon_node_estimate-icons.size())return refuse("incomplete visual set");
 for(const auto& item:item_requests)if(!staged.icons.count(item.local_item))return refuse("missing item icon");
 const auto previous=materials.atlas().count();if(!bindings.empty()&&!materials.bind_native_mod_materials(staged.terrain,bindings))return refuse("terrain atlas capacity or geometry");
 // Prevalidated disjoint map nodes move without another image allocation.
 icons.merge(staged.icons);next.bound=unsigned(bindings.size());next.items_bound=unsigned(item_requests.size());next.tiles=unsigned(materials.atlas().count()-previous);next.retained_bytes_estimate=materials.external_retained_bytes_estimate()+icons.size()*icon_node_estimate;report=next;return true;
}
}
