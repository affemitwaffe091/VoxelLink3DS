#include "map_art_bridge.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <memory>
using namespace mc;
int main(int argc,char** argv){assert(argc==2);MapArtCatalog catalog;std::ifstream in(argv[1],std::ios::binary);assert(catalog.load(in,779)&&catalog.count()==40);MapSpriteView background{},checker{},marker{};assert(map_art_background(false,background,&catalog)&&background.width==64);assert(map_art_background(true,checker,&catalog)&&checker.width==128);assert(map_art_decoration(25,marker,&catalog)&&marker.width==8);assert(!map_art_decoration(255,marker,&catalog));auto raw=std::make_unique<MapVisualPixels>();raw->known.set(0);auto output=std::make_unique<MapPresentedPixels>();compose_map_presentation779(*raw,{{25,0,0,3},{255,10,10,0}},*output,map_art_background,map_art_decoration,&catalog);assert(output->markers==1&&output->unsupported_markers==1);puts("Actual owner MapArtCatalog callbacks compose original background, checker and exact marker with unsupported reporting PASS");}
