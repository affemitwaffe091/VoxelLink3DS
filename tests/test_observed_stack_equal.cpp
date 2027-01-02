#include "gameplay.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){ItemStack a{},b{};assert(observed_stack_equal(a,b));a={1,1,true};b=a;assert(observed_stack_equal(a,b));b.count=2;assert(!observed_stack_equal(a,b));b=a;b.complete=false;assert(!observed_stack_equal(a,b)&&!observed_stack_equal(b,b));
 a={11,1,false};a.trim_present=a.trim_hash_known=true;a.trim_material=1;a.trim_pattern=1;a.trim_hash=0xe050a221;b=a;assert(observed_stack_equal(a,b));b.trim_hash^=1;assert(!observed_stack_equal(a,b));b=a;b.trim_pattern=2;assert(!observed_stack_equal(a,b));
 a={1396,1,false};auto book=std::make_shared<BookContent>();book->pages={"One"};book->editable=true;a.book=book;a.book_hash_known=true;a.book_hash=0xfaa48126;b=a;assert(observed_stack_equal(a,b));auto changed=std::make_shared<BookContent>(*book);changed->pages={"Two"};b.book=changed;assert(!observed_stack_equal(a,b));b=a;b.book_hash_known=false;assert(!observed_stack_equal(a,b));
 a={1,1,false};a.potion_present=a.potion_color_present=a.potion_hash_known=true;a.potion_base_present=false;a.potion_color=0xabcdef;a.potion_hash=0xdb499781;b=a;assert(observed_stack_equal(a,b));b.potion_color=0x123456;assert(!observed_stack_equal(a,b));
 a={1,1,false};a.use_cooldown_present=a.use_cooldown_hash_known=true;a.use_cooldown_seconds=.5f;a.use_cooldown_hash=0xcf3d9a25;b=a;assert(observed_stack_equal(a,b));b.use_cooldown_seconds=.75f;assert(!observed_stack_equal(a,b));
 a={1,1,false};auto target=std::make_shared<LodestoneTarget>();target->target_known=true;target->dimension="minecraft:overworld";target->pos={12,-54,-21};a.lodestone=target;a.lodestone_hash_known=true;a.lodestone_hash=0xe050a221;b=a;assert(observed_stack_equal(a,b));auto changed_target=std::make_shared<LodestoneTarget>(*target);changed_target->pos.x=13;b.lodestone=changed_target;assert(!observed_stack_equal(a,b));
 std::puts("PASS exact destructive UI stack freshness including trim, full book, potion color, cooldown, lodestone; unknown patches fail closed");}
