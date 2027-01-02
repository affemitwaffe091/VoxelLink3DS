#include "gameplay.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
namespace {struct Sink{std::vector<GameplayEvent> events;};bool receive(void*c,const GameplayEvent&e){static_cast<Sink*>(c)->events.push_back(e);return true;}BlockCell cell(void*,int32_t,int32_t y,int32_t){return y==0?BlockCell{1,true,true,true}:BlockCell{0,true,false,false};}}
int main(){Gameplay g;Sink sink;g.set_emitter(receive,&sink);assert(g.spawn({0,1,0}));auto book=std::make_shared<BookContent>();book->written=true;book->title="Neutral title";book->author="Neutral author";book->pages={"First page","Second page"};ItemStack stack{1,1,false};stack.book=book;
 assert(book->bounded()&&!stack.hashable()&&g.open_container(6,0,1,0,18)&&g.lectern_container());assert(!g.lectern_book()&&!g.request_lectern_take());assert(g.container_snapshot(6,0,&stack,1,{})&&g.lectern_book()&&g.lectern_page()==-1);assert(g.container_property(6,0,0)&&g.lectern_page()==0);
 assert(g.request_lectern_page(1)&&sink.events.back().kind==EventKind::menu_button&&sink.events.back().value==101&&g.lectern_page()==0&&g.lectern_page_pending());assert(!g.request_lectern_page(2)&&!g.request_lectern_page(0));assert(g.container_property(6,0,1)&&g.lectern_page()==1&&!g.lectern_page_pending());
 assert(!g.menu_slot_actionable(0)&&!g.request_click(0,0,0));assert(g.request_lectern_take()&&g.lectern_take_pending()&&sink.events.back().value==3&&g.slots()[0].count==1&&!g.request_lectern_take());
 assert(g.container_slot(6,1,0,{})&&!g.lectern_book()&&!g.lectern_take_pending()&&!g.slots()[0].count);
 assert(g.container_slot(6,2,0,stack)&&g.request_lectern_take());WorldQuery w{nullptr,cell,nullptr};for(int i=0;i<100;++i)g.update(.05,{},w);assert(!g.lectern_take_pending()&&g.slots()[0].book);
 auto oversized=std::make_shared<BookContent>();oversized->pages={std::string(3073,'a')};stack.book=oversized;assert(!g.container_slot(6,3,0,stack)&&g.lectern_book()->title=="Neutral title");assert(g.server_close_container(6)&&!g.lectern_book());std::puts("PASS observed lectern read/page/take, server authority and bounded read-only book content");}
