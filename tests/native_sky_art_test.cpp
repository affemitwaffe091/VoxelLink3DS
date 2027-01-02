#include "native_sky_art_projection.hpp"
#include "sky_art_catalog.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace mc;
int main(int argc,char** argv){assert(argc==3);ResourceProgress progress;NativeAssetArchive archive;assert(archive.open_verified(argv[1],779,progress));std::vector<uint8_t> bytes;NativeSkyArtReport report;assert(project_native_sky_art(archive,779,progress,bytes,report));assert(report.sheets==14&&report.tiles==244&&bytes.size()==12+244*1024+256*256*4);std::string data(bytes.begin(),bytes.end());std::istringstream input(data);SkyArtCatalog sky;assert(sky.load(input,779));assert(sky.tiles().size()==244);std::array<uint8_t,4> a{},b{};assert(sky.cloud(-1,-1,a)&&sky.cloud(255,255,b)&&a==b);unsigned opaque=0,trans=0;for(int z=0;z<256;z++)for(int x=0;x<256;x++){assert(sky.cloud(x,z,a));opaque+=a[3]>0;trans+=a[3]==0;}assert(opaque&&trans);auto prior=sky.tiles().front();std::istringstream trailing(data+"x");assert(!sky.load(trailing,779)&&sky.tiles().front()==prior);std::istringstream trunc(data.substr(0,data.size()-1));assert(!sky.load(trunc,779));progress.cancel=true;assert(!project_native_sky_art(archive,779,progress,bytes,report));std::ofstream output(argv[2],std::ios::binary);output.write(data.data(),data.size());assert(output);printf("Actual owner 14 environment sheets, 244 exact tiles + 256x256 cloud RGBA, %zu bytes, cloud opaque %u transparent %u, transactional/cancel PASS\n",bytes.size(),opaque,trans);}
