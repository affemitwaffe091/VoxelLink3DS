#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
namespace mc {
// Visual elapsed time only, reset by actual observed state/revision changes.
// A compiled module supplies an exact state token from authoritative metadata
// or actual server event, never a speculative gameplay outcome. Caller must
// remove IDs on actual despawn; world/connection retirement clears all clocks.
class NativeActorAnimationClock {
 struct Row{std::array<uint8_t,16> uuid{};uint32_t state=0;uint64_t revision=0,start_ms=0,last_ms=0;};
 std::map<int32_t,Row> rows_;uint64_t connection_=0,world_=0;
public:
 static constexpr std::size_t capacity=128;
 bool begin(uint64_t connection,uint64_t world);
 void retire(){rows_.clear();connection_=world_=0;}
 bool remove(uint64_t connection,uint64_t world,int32_t entity);
 // `revision` is zero when no retriggerable actual server event exists; a
 // verified different nonzero revision restarts even the same observed state.
 bool observe(uint64_t connection,uint64_t world,int32_t entity,const std::array<uint8_t,16>& uuid,uint32_t state,uint64_t revision,uint64_t monotonic_ms,double& elapsed);
 std::size_t size()const{return rows_.size();}
};
}
