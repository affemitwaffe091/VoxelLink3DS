#include "native_armor_trim_projection.hpp"
#include "armor_trim_visuals.hpp"
#include <cassert>
#include <fstream>
#include <sstream>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==3);ResourceProgress progress;NativeAssetArchive archive;assert(archive.open_verified(argv[1],779,progress));
 std::vector<uint8_t> data;NativeArmorTrimReport report;assert(project_native_armor_trims(archive,779,progress,data,report));
 std::ifstream expected(argv[2],std::ios::binary);std::vector<uint8_t> oracle((std::istreambuf_iterator<char>(expected)),{});
 assert(data==oracle&&report.patterns==18&&report.palettes==16&&report.bytes==74504);
 ArmorTrimCatalog actual;std::string bytes(data.begin(),data.end());std::istringstream input(bytes,std::ios::binary);assert(actual.load(input,779));
 ModTexturePixels iron{},dark{},gold{},legs{};unsigned visible=0;
 for(unsigned face=0;face<6;++face){assert(actual.tile("minecraft:silence","minecraft:iron","minecraft:diamond_helmet",5,0,face,iron));assert(actual.tile("minecraft:silence","minecraft:iron","minecraft:iron_helmet",5,0,face,dark));assert(actual.tile("minecraft:silence","minecraft:gold","minecraft:diamond_helmet",5,0,face,gold));
  bool any=false;for(unsigned i=3;i<iron.size();i+=4){assert(iron[i]==0||iron[i]==255);assert(iron[i]==dark[i]&&iron[i]==gold[i]);any|=iron[i]!=0;}if(any){assert(iron!=dark&&iron!=gold);++visible;}}
 assert(visible>0&&actual.tile("minecraft:bolt","minecraft:resin","minecraft:iron_leggings",3,4,0,legs));
 assert(!actual.tile("other:silence","minecraft:iron","minecraft:iron_helmet",5,0,0,iron));assert(!actual.tile("minecraft:silence","minecraft:unknown","minecraft:iron_helmet",5,0,0,iron));assert(!actual.tile("minecraft:silence","minecraft:iron","minecraft:iron_helmet",5,4,0,iron));
 std::istringstream trailing(bytes+"X",std::ios::binary);assert(!actual.load(trailing,779)&&actual.patterns()==18);
 progress.cancel.store(true);assert(!project_native_armor_trims(archive,779,progress,data,report)&&data==oracle);
 puts("Owned armor trim native projector equals independent oracle: 18 patterns x 16 palettes, exact alpha, matching-metal darker and bounded refusal PASS");
}
