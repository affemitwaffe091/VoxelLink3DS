#pragma once
#include "tcp_client.hpp"
#include "world.hpp"
#include "gameplay.hpp"
#include <array>
namespace companion {
// Deliberate opt-in synthetic-only registry projection, not real-game state IDs.
// Value UINT32_MAX means unmapped. Explicit map supplied by neutral fixture owner.
struct CommonMaps {
 std::array<uint32_t,256> block{},item{};
 std::array<uint32_t,32> entity{};
 CommonMaps(){block.fill(UINT32_MAX);item.fill(UINT32_MAX);entity.fill(UINT32_MAX);}
};
// Holds its own independent common World/Gameplay. Never accepts an existing
// direct session's mutable state, never binds an emitter or makes a player ready.
class CommonView {
public:
 bool begin(uint64_t local_session,const CommonMaps&);
 bool update(uint64_t local_session,const TcpFixtureClient&);
 // No real networking/input path. Neutral validated decoder state only;
 // callable in deterministic unit fixtures. Reject stale session/sequence.
 bool neutral_snapshot(uint64_t local_session,uint32_t sequence,const FixtureState&);
 void close();
 const mc::World& world()const{return world_;}
 const mc::Gameplay& gameplay()const{return gameplay_;}
 uint32_t generation()const{return generation_;}
 uint64_t session()const{return session_;}
private:
 CommonMaps maps_{};uint64_t last_session_=0,session_=0;uint32_t sequence_=0,generation_=0;
 mc::World world_{8u*1024u*1024u,256};mc::Gameplay gameplay_{};
 bool refuse(){close();return false;}
};
}
