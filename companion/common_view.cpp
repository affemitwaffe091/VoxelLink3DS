#include "common_view.hpp"
#include <utility>
namespace companion {
void CommonView::close(){session_=0;sequence_=generation_=0;world_=mc::World(8u*1024u*1024u,256);gameplay_.reset();maps_=CommonMaps{};}
bool CommonView::begin(uint64_t id,const CommonMaps& maps){
 if(!id||id<=last_session_||session_||maps.block[0]!=0||maps.item[0]!=0)return false;
 maps_=maps;last_session_=session_=id;sequence_=generation_=0;return true;
}
bool CommonView::update(uint64_t id,const TcpFixtureClient& client){
 if(id!=session_||!id)return false;
 if(client.state().closed){close();return true;}
 if(!client.paired())return refuse();
 return neutral_snapshot(id,client.accepted_frames(),client.state());
}
bool CommonView::neutral_snapshot(uint64_t id,uint32_t sequence,const FixtureState& s){
 if(!id||id!=session_)return false; // stale other session never affects current owner
 if(!sequence||sequence<=sequence_)return false;
 if(s.closed||!s.generation||s.generation<generation_||s.sections.size()>256||s.entities.size()>mc::Gameplay::max_entities)return refuse();
 // Build a bounded transactional view. Entire synthetic snapshot rejected and
 // cleared on mapping/shape failure. A real streaming implementation should
 // batch deltas; no performance or render integration claim here.
 mc::World next_world(8u*1024u*1024u,256);mc::Gameplay next_game;
 auto lookup=[](const auto& map,uint32_t v,uint32_t& result){if(v>=map.size()||map[v]==UINT32_MAX)return false;result=map[v];return true;};
 std::array<mc::BlockState,mc::SECTION_VOLUME> cells{};
 for(const auto& row:s.sections){
  const auto& key=row.first;mc::SectionPos pos{std::get<0>(key),std::get<1>(key),std::get<2>(key)};
  if(!mc::World::valid_position(pos))return refuse();
  for(size_t i=0;i<cells.size();++i)if(!lookup(maps_.block,row.second[i],cells[i]))return refuse();
  if(!next_world.put_section(pos,cells.data()))return refuse();
 }
 for(const auto& row:s.entities){
  const auto& e=row.second;mc::EntityState v{};if(!row.first||row.first>4096||!lookup(maps_.entity,e.kind,v.type))return refuse();
  v.id=int32_t(row.first); // exact bounded neutral identifiers, not Java/Bedrock IDs
  v.position={e.x/1000.,e.y/1000.,e.z/1000.}; // neutral milliblock coordinates
  if(!next_game.upsert_entity(v,true))return refuse();
 }
 for(size_t i=0;i<s.inventory.size();++i)if(s.inventory_known[i]){
  const auto& item=s.inventory[i];mc::ItemStack v{};v.count=item.count;
  if(item.count>64||bool(item.item)!=bool(item.count)||!lookup(maps_.item,item.item,v.item)||!next_game.server_player_inventory_slot(i,v))return refuse();
 }
 // No spawn, active container, or emitter. View cannot authorize game actions.
 world_=std::move(next_world);gameplay_=std::move(next_game);sequence_=sequence;generation_=s.generation;return true;
}
}
