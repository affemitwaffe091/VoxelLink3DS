#include "book_hash.hpp"
#include "gameplay.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
namespace {uint32_t filter(std::string_view raw,const std::string_view* f=nullptr){uint32_t h=0;assert(book_filterable_hash(raw,f,h));return h;}struct Sink{std::vector<GameplayEvent> events;};bool receive(void*c,const GameplayEvent&e){static_cast<Sink*>(c)->events.push_back(e);return true;}uint32_t limit(void*,uint32_t){return 1;}}
int main(){const std::string_view fp="Filtered page",ft="Safe title";uint32_t a=0,b=0,c=0,d=0;
 assert(writable_book_hash({},a)&&writable_book_hash({filter("Neutral page")},b)&&writable_book_hash({filter("Neutral page"),filter("Raw page",&fp)},c)&&writable_book_hash({filter("ä 🌲")},d));assert(a==0xc574b4c8u&&b==0xfaa48126u&&c==0xde5e3e7eu&&d==0x05c057adu);
 uint32_t e=0,f=0,h=0,i=0;assert(written_literal_book_hash(filter("Title"),"Author",0,{},false,e)&&written_literal_book_hash(filter("Title"),"Author",0,{filter("Neutral page")},false,f)&&written_literal_book_hash(filter("Raw title",&ft),"Neutral author",1,{filter("Neutral page"),filter("Raw page",&fp)},true,h)&&written_literal_book_hash(filter("ä"),"Ü",2,{filter("ä 🌲")},true,i));assert(e==0x845682aeu&&f==0x0b4faa53u&&h==0x0e51a968u&&i==0x73c9ad87u);
 uint32_t rejected=0;assert(!book_text_hash("\xc0\xaf",rejected)&&!written_literal_book_hash(0,"x",4,{},false,rejected));
 Gameplay g;Sink sink;g.set_emitter(receive,&sink);assert(g.spawn({0,1,0}));g.set_stack_limit_query(limit);std::array<ItemStack,46> slots{};auto book=std::make_shared<BookContent>();book->pages={"Neutral page"};slots[36]={1,1,false};slots[36].book=book;assert(!slots[36].hashable());slots[36].book_hash_known=true;slots[36].book_hash=b;assert(slots[36].hashable()&&g.open_container(0,0,46)&&g.container_snapshot(0,0,slots.data(),46,{}));assert(g.request_click(36,0,0)&&g.cursor().book_hash==b&&g.request_click(37,0,0));assert(g.slots()[37].book_hash==b&&!g.slots()[36].count);
 std::puts("PASS exact known book hash permits ordinary inventory move; unsupported data remains unhashable");}
