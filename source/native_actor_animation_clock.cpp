#include "native_actor_animation_clock.hpp"
namespace mc {
bool NativeActorAnimationClock::begin(uint64_t connection,uint64_t world){if(!connection||(connection==connection_&&world<=world_))return false;rows_.clear();connection_=connection;world_=world;return true;}
bool NativeActorAnimationClock::remove(uint64_t connection,uint64_t world,int32_t entity){return connection_&&connection==connection_&&world==world_&&rows_.erase(entity)!=0;}
bool NativeActorAnimationClock::observe(uint64_t connection,uint64_t world,int32_t entity,const std::array<uint8_t,16>& uuid,uint32_t state,uint64_t revision,uint64_t now,double& elapsed){
 if(!connection_||connection!=connection_||world!=world_||entity<0)return false;
 auto row=rows_.find(entity);if(row==rows_.end()){if(rows_.size()>=capacity)return false;row=rows_.emplace(entity,Row{uuid,state,revision,now,now}).first;elapsed=0;return true;}
 auto& old=row->second;if(now<old.last_ms)return false;
 if(old.uuid!=uuid||old.state!=state||(revision&&revision!=old.revision)){old={uuid,state,revision,now,now};elapsed=0;return true;}
 old.last_ms=now;elapsed=double(now-old.start_ms)*.001;return true;
}
}
