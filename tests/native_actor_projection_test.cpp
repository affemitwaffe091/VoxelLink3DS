#include "native_actor_projection.hpp"
#include "actor_skins.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
int main(int argc,char**argv){
 assert(argc==3);mc::ResourceProgress p;mc::NativeActorProjectionReport r;
 std::vector<uint8_t> result;
 assert(!mc::project_native_actor_catalog(argv[1],777,p,result,r)&&result.empty());
 assert(mc::project_native_actor_catalog(argv[1],779,p,result,r));
 std::ifstream expected(argv[2],std::ios::binary);
 std::vector<uint8_t> oracle((std::istreambuf_iterator<char>(expected)),{});
 assert(result==oracle);assert(r.actors==190&&r.armor==30&&r.tiles==1430);
 std::istringstream parser(std::string(result.begin(),result.end()),std::ios::binary);
 mc::ActorSkinCatalog actor;
 assert(actor.load(parser,779)&&actor.models()==r.actors&&actor.equipment()==r.armor);
 p.cancel.store(true);
 assert(!mc::project_native_actor_catalog(argv[1],779,p,result,r)&&result==oracle);
 printf("Native owned-JAR actor projection %u actors %u armor IDs %u tiles %zu bytes; byte-identical independent host oracle; bounded cancel PASS\n",r.actors,r.armor,r.tiles,result.size());
}
