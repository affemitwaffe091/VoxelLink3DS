#include "config_visual_swap.hpp"
#include <cassert>
#include <iostream>
#include <string>
int main(){
    mc::ConfigVisualOwnerFacts f{true,false,false,true,false,false};
    const std::string sha(64,'a');
    mc::ConfigVisualBindingView v{"derived","base",sha,17,{},false};v.item_digest[0]=1;
    auto ready=[&]{return mc::config_visual_owner_ready(f,"base",v,"derived",17,sha);};
    assert(ready());
    f.world_empty=false;assert(!ready());f.world_empty=true;
    f.dimension_known=true;assert(!ready());f.dimension_known=false;
    f.online_unknown=true;assert(!ready());f.online_unknown=false;
    f.gameplay_verified=false;assert(!ready());f.gameplay_verified=true;
    f.texture_patch=true;assert(!ready());f.texture_patch=false;
    f.item_overlay=true;assert(!ready());f.item_overlay=false;
    v.direct_base=true;assert(!ready());v.direct_base=false;
    v.base_root="wrong";assert(!ready());v.base_root="base";
    v.item_digest[0]=0;assert(!ready());v.item_digest[0]=1;
    v.generation=0;assert(!ready());v.generation=17;
    assert(!mc::config_visual_owner_ready(f,"base",v,"other",17,sha));
    assert(!mc::config_visual_owner_ready(f,"base",v,"derived",16,sha));
    assert(!mc::config_visual_owner_ready(f,"base",v,"derived",17,std::string(64,'b')));
    v.root="base";v.direct_base=true;
    assert(mc::config_visual_owner_ready(f,"base",v,"base",17,sha));
    std::cout<<"Config-only visual owner guard refuses authoritative world/overlay, stale root, generation and digest; direct base restoration PASS\n";
}
