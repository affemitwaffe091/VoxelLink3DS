#include "mod_material.hpp"
#include <cassert>
#include <sstream>
#include <cstdio>
using namespace mc;
namespace {bool raster(const ModTexture&,ModTexturePixels& p,void*){p.fill(255);return true;}}
int main(){std::ostringstream s;s<<"VLM1\n";const char* dirs[]={"west","east","down","up","north","south"};for(unsigned i=0;i<200;++i){auto n="neutral:block/t"+std::to_string(i);s<<"texture "<<n<<" assets/neutral/textures/block/t"<<i<<".png 16 16\nmodel "<<n<<" -\ngeometry "<<n<<" cube\n";for(auto d:dirs)s<<"face "<<n<<' '<<d<<' '<<n<<'\n';}s<<"END\n";ModAssetCatalog c;std::istringstream input(s.str());assert(c.load(input));ModMaterialAtlas small,big;assert(small.initialize()&&small.atlas().capacity()==196&&big.initialize(512)&&big.atlas().capacity()==784&&!big.initialize(1024));for(unsigned i=0;i<200;++i){auto n="neutral:block/t"+std::to_string(i);std::vector<ModSelectedModel> model{{n,{}}};assert(big.bind_models(0x10000000+i,c,model,raster,nullptr));assert(small.bind_models(0x10000000+i,c,model,raster,nullptr)==(i<195));}assert(small.atlas().count()==196&&big.atlas().count()==201&&big.alpha(200)==AtlasAlpha::opaque&&big.retained_bytes_estimate()>1024*1024);puts("Bounded optional 512 worker atlas admits 200 original distinct neutral textures; default256 retains195 cap and final terrain still independently bounded PASS");}
