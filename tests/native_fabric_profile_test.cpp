#include "native_fabric_profile.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){NativeFabricProfile p;assert(p.defaults()&&p.valid()&&!p.complete_selection());p.enabled=true;assert(!p.valid());p.target_game="1.21.1";assert(p.valid()&&!p.complete_selection());p.loader_version="0.16.14";p.api_version="0.116.12+1.21.1";p.modules={"reference_content","native_bridge"};assert(p.complete_selection());
 auto bytes=serialize_native_fabric_profile(p)+"END\n";NativeFabricProfile parsed;assert(parse_native_fabric_profile(bytes,parsed)&&parsed==p);
 auto disabled=p;disabled.enabled=false;assert(disabled.valid()&&!disabled.defaults()&&!disabled.complete_selection());assert(parse_native_fabric_profile(serialize_native_fabric_profile(disabled)+"END\n",parsed)&&parsed==disabled);
 for(auto bad:{"fabric 1 1.21.1 0.16.14 0.116 1\nmodule ../bad\nEND\n","fabric 1 1.21.1 0.16.14 0.116 2\nmodule xmod\nmodule xmod\nEND\n","fabric 1 1.21.1 0.16.14 0.116 0\nEND\nextra","fabric 1 1.21.1 0.16.14 0.116 0 \nEND\n","fabric 1 1.21.1 0.16.14 0.116 9\nEND\n"})assert(!parse_native_fabric_profile(bad,parsed)&&parsed==disabled);
 puts("PASS persistent native Fabric preference, exact bounded target/loader/API/module selections and invalid-record refusal");
}
