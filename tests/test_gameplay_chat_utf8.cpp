#include "gameplay.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
namespace {struct Sink{std::vector<GameplayEvent> events;};bool receive(void*c,const GameplayEvent&e){static_cast<Sink*>(c)->events.push_back(e);return true;}}
int main(){Gameplay g;Sink sink;g.set_emitter(receive,&sink);assert(g.spawn({0,1,0}));std::string german;for(int i=0;i<256;++i)german+="\xc3\xa4";assert(g.send_chat(german)&&sink.events.back().kind==EventKind::chat&&sink.events.back().text==german);assert(!g.send_chat(german+"x"));std::string supplementary;for(int i=0;i<128;++i)supplementary+="\xf0\x9f\x8c\xb2";assert(g.send_chat(supplementary)&&!g.send_chat(supplementary+"x"));assert(!g.send_chat("\xe2\x80\xae")&&!g.send_chat("\xc0\xaf")&&!g.send_chat("hello\nworld"));std::puts("PASS ordinary send_chat UTF16 units, exact UTF8 payload and prohibited control rejection");}
