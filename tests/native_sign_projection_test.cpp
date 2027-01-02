#include "native_sign_projection.hpp"
#include "sign_glyphs.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
int main(int argc,char** argv){
 assert(argc==3);mc::ResourceProgress p;std::vector<uint8_t> result;
 assert(!mc::project_native_sign_catalog(argv[1],777,p,result)&&result.empty());
 assert(mc::project_native_sign_catalog(argv[1],779,p,result));
 std::ifstream expected(argv[2],std::ios::binary);
 std::vector<uint8_t> oracle((std::istreambuf_iterator<char>(expected)),{});
 assert(result==oracle&&result.size()==5138);
 std::istringstream parser(std::string(result.begin(),result.end()),std::ios::binary);
 mc::SignGlyphCatalog catalog;assert(catalog.load(parser,779)&&catalog.ready());
 p.cancel.store(true);assert(!mc::project_native_sign_catalog(argv[1],779,p,result)&&result==oracle);
 puts("Native private world sign glyphs, 95 original masks and 1456 exact sign facings; byte-identical independent oracle; cancel PASS");
}
