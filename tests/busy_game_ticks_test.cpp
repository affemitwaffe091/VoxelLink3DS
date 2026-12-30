#include "gameplay.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
struct Count{unsigned emitted=0;};
static bool emit(void* c,const mc::GameplayEvent& e){if(e.kind==mc::EventKind::movement)++static_cast<Count*>(c)->emitted;return true;}
static mc::BlockCell block(void*,int32_t,int32_t y,int32_t){return y==0?mc::BlockCell{1,true,true,true}:mc::BlockCell{0,true,false,false};}
int main(){mc::Gameplay g;Count c;g.set_emitter(emit,&c);assert(g.spawn({.5,1,.5}));mc::WorldQuery w{nullptr,block,nullptr};mc::Input move{};move.forward=1;unsigned busy=0,normal=0;for(unsigned i=0;i<6000;++i){const auto n=g.update(.01,move,w);if(i%6==5)normal+=n;else busy+=n;}assert(busy+normal==1200&&c.emitted==1200&&busy>0&&normal>0);const auto pos=g.player().position;assert(pos.z>200);std::printf("60s synthetic owner clock 1200 ticks, busy=%u normal=%u, position %.3f (host only)\n",busy,normal,pos.z);}
