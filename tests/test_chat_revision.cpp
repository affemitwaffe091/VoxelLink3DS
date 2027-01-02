#include "gameplay.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){Gameplay g;uint64_t a=0,b=0,c=0;assert(g.receive_chat("same text",&a)&&g.receive_chat("same text",&b)&&a&&b>a);auto revision=g.chat_history_revision();assert(g.delete_chat(b)&&g.chat_history_revision()!=revision&&g.chat_history().size()==2&&g.chat_history()[0]=="same text"&&g.chat_history()[1]=="[message deleted by server]"&&!g.delete_chat(b));assert(g.delete_chat(a)&&g.chat_history()[0]=="[message deleted by server]");
 assert(g.receive_chat("old",&c));for(size_t i=0;i<130;++i)assert(g.receive_chat("new"));assert(!g.delete_chat(c)&&g.chat_history().size()==128);uint64_t before=0;assert(g.receive_chat("session",&before));g.reset();assert(g.chat_history().empty()&&!g.delete_chat(before));uint64_t after=0;assert(g.receive_chat("session",&after)&&after>before&&!g.delete_chat(before)&&g.delete_chat(after));std::puts("PASS exact stable signed-message history tokens, duplicate/expired/session deletion guards");}
