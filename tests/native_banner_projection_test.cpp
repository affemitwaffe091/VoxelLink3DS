#include "native_banner_projection.hpp"
#include "banner_patterns.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
static std::vector<uint8_t> file(const char* path){std::ifstream in(path,std::ios::binary);return {(std::istreambuf_iterator<char>(in)),{}};}
int main(int argc,char**argv){
 assert(argc==4);mc::ResourceProgress p;std::vector<uint8_t> patterns,dyes;
 assert(!mc::project_native_banner_catalog(argv[1],777,p,patterns,dyes));
 assert(mc::project_native_banner_catalog(argv[1],779,p,patterns,dyes));
 auto op=file(argv[2]),od=file(argv[3]);assert(patterns==op&&dyes==od);
 std::istringstream ps(std::string(patterns.begin(),patterns.end()),std::ios::binary),ds(std::string(dyes.begin(),dyes.end()),std::ios::binary);
 mc::BannerPatternCatalog cat;mc::BannerDyeTable states;assert(cat.load(ps,779)&&cat.patterns()==43&&cat.has_back()&&states.load(ds,779)&&states.count()==320);
 p.cancel.store(true);assert(!mc::project_native_banner_catalog(argv[1],779,p,patterns,dyes)&&patterns==op&&dyes==od);
 puts("Native private VBP2 banner projection and VBD2 state facings exact independent owner oracle, 43 patterns/320 states, cancel PASS");
}
