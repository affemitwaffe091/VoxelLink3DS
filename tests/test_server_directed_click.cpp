#include "gameplay.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
namespace {struct Sink{std::vector<GameplayEvent> events;unsigned attempts=0;bool reject=false;};bool receive(void*c,const GameplayEvent&e){auto&s=*static_cast<Sink*>(c);++s.attempts;if(s.reject)return false;s.events.push_back(e);return true;}uint32_t limit(void*,uint32_t){return 64;}BlockCell cell(void*,int32_t,int32_t y,int32_t){return y==0?BlockCell{1,true,true,true}:BlockCell{0,true,false,false};}}
int main(){Gameplay g;Sink sink;g.set_emitter(receive,&sink);g.set_stack_limit_query(limit);assert(g.spawn({0,1,0}));WorldQuery w{nullptr,cell,nullptr};auto settle=[&](){assert(g.update(.05,{},w)==1);assert(g.server_directed_pending());assert(g.update(.05,{},w)==1&&!g.server_directed_pending());};
 std::array<ItemStack,46>s{};s[0]={100,2,false};s[1]={101,1,true};assert(g.open_container(0,5,46)&&g.container_snapshot(0,5,s.data(),46,{}));
 assert(!g.request_click(0,0,1)&&sink.attempts==0&&g.server_directed_actionable(0,0,1));assert(g.request_click(0,0,1,true)&&sink.attempts==1&&sink.events.back().server_directed_click&&sink.events.back().state==5&&sink.events.back().carried.count==0&&g.slots()[0].count==2&&g.slots()[1].count==1&&!g.cursor().count&&g.server_directed_pending());
 assert(!g.request_click(0,0,1,true)&&!g.menu_slot_actionable(1)&&!g.request_close_container());assert(g.server_player_inventory_slot(37,{42,1,true}));for(int i=0;i<3;++i)assert(g.update(.05,{},w)==1&&g.server_directed_pending());assert(g.container_slot(0,6,0,{})&&g.container_slot(0,7,1,{})&&g.server_player_inventory_slot(36,{100,2,false}));settle();assert(g.container_known()&&g.slots()[0].count==0&&g.slots()[36].count==2&&!g.slots()[36].hashable());
 assert(g.request_click(36,1,4,true)&&g.slots()[36].count==2&&sink.events.back().server_directed_click);assert(g.container_slot(0,8,36,{})&&g.server_directed_pending());settle();assert(!g.slots()[36].count);
 s={};s[0]={100,2,false};assert(g.open_container(7,0,45,9,0)&&g.container_snapshot(7,0,s.data(),45,{}));assert(g.request_click(0,0,2,true)&&sink.events.back().server_directed_click&&g.slots()[0].count==2&&!g.slots()[36].count);assert(g.container_slot(7,1,0,{}));for(int i=0;i<3;++i)assert(g.update(.05,{},w)==1&&g.server_directed_pending());assert(g.container_slot(7,2,36,{100,2,false}));settle();assert(g.slots()[36].count==2);
 s={};s[0]={1,1,true};assert(g.open_container(8,0,45,9,0)&&g.container_snapshot(8,0,s.data(),45,{}));sink.reject=true;unsigned prior=sink.attempts;assert(!g.request_click(0,0,1,true)&&sink.attempts==prior+1&&!g.server_directed_pending()&&g.slots()[0].count==1);sink.reject=false;
 s[0]={100,1,false};assert(g.container_snapshot(8,0,s.data(),45,{}));assert(g.request_click(0,0,1,true));for(int i=0;i<100;++i)assert(g.update(.05,{},w)==1);assert(!g.server_directed_pending()&&g.server_directed_timed_out()&&!g.container_known()&&g.slots()[0].count==1&&!g.request_click(0,0,1,true));assert(g.container_snapshot(8,1,s.data(),45,{})&&g.container_known()&&!g.server_directed_timed_out());
 assert(!g.server_directed_actionable(-999,0,1)&&g.server_directed_actionable(0,0,0)&&!g.server_directed_actionable(0,99,2));
 ItemStack carried{1,1,true};assert(g.container_snapshot(8,2,s.data(),45,carried)&&!g.server_directed_actionable(0,0,1));
 // Native rich-stack pickup and deposit await both actual slot AND cursor.
 s={};s[36]={100,2,false};s[37]={42,1,true};assert(g.open_container(9,0,45,9,0)&&g.container_snapshot(9,0,s.data(),45,{}));
 assert(!g.request_click(36,0,0)&&g.server_directed_actionable(36,0,0));assert(g.request_click(36,0,0,true)&&sink.events.back().server_directed_cursor_hint&&sink.events.back().carried.count==0&&g.slots()[36].count==2&&!g.cursor().count);
 assert(g.container_slot(9,1,36,{})&&g.server_directed_pending());for(int i=0;i<3;++i)assert(g.update(.05,{},w)==1&&g.server_directed_pending());assert(g.server_cursor({100,2,false}));settle();assert(g.cursor().count==2&&!g.cursor().hashable());
 assert(!g.server_directed_actionable(37,0,0)&&!g.server_directed_actionable(0,0,1));assert(g.server_directed_actionable(0,1,0)&&g.request_click(0,1,0,true)&&sink.events.back().server_directed_cursor_hint&&sink.events.back().carried.count==2&&!g.slots()[0].count&&g.cursor().count==2);
 assert(g.server_cursor({100,1,false}));for(int i=0;i<3;++i)assert(g.update(.05,{},w)==1&&g.server_directed_pending());assert(g.container_slot(9,2,0,{100,1,false}));settle();assert(g.cursor().count==1&&g.slots()[0].count==1);
 assert(g.request_click(1,0,0,true)&&sink.events.back().server_directed_cursor_hint&&g.server_cursor({})&&g.container_slot(9,3,1,{100,1,false}));settle();assert(!g.cursor().count&&g.slots()[1].count==1);
 // Ordinary output click may take a genuinely observed unknown recipe/result
 // into actual empty cursor; no projected result, ingredient or hash.
 s={};s[0]={100,2,false};s[1]={101,2,true};assert(g.open_container(0,20,46)&&g.container_snapshot(0,20,s.data(),46,{}));
 assert(g.server_directed_result_source(0)&&g.server_directed_actionable(0,0,0)&&!g.server_directed_actionable(0,1,0));
 prior=sink.attempts;assert(!g.request_click(0,0,0)&&sink.attempts==prior);sink.reject=true;assert(!g.request_click(0,0,0,true)&&sink.attempts==prior+1&&!g.server_directed_pending());sink.reject=false;
 assert(g.request_click(0,0,0,true)&&sink.events.back().server_directed_result_take&&sink.events.back().server_directed_cursor_hint&&sink.events.back().carried.count==0&&g.slots()[0].count==2&&g.slots()[1].count==2&&!g.cursor().count);
 assert(g.server_cursor({100,2,false}));for(int i=0;i<3;++i)assert(g.update(.05,{},w)==1&&g.server_directed_pending());
 assert(g.container_slot(0,21,1,{101,1,true}));settle();assert(g.slots()[0].count==2&&g.slots()[1].count==1&&g.cursor().count==2&&!g.server_directed_actionable(0,0,0));
 // Hashable but unknown local recipe is equally server-authoritative.
 s={};s[0]={200,1,true};s[1]={201,1,true};assert(g.container_snapshot(0,22,s.data(),46,{}));assert(g.request_click(0,0,0,true)&&sink.events.back().server_directed_result_take);
 assert(g.container_slot(0,23,0,{})&&g.container_slot(0,24,1,{}));for(int i=0;i<3;++i)assert(g.update(.05,{},w)==1&&g.server_directed_pending());assert(g.server_cursor({200,1,true}));settle();
 std::puts("PASS explicit server-authoritative no-prediction shift/swap/throw and rich pickup/deposit, actual slot+cursor receipts, settle/timeout, no duplicate on transport failure");
}
