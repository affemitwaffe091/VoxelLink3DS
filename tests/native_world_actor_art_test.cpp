#include "native_world_actor_art.hpp"
#include "world_actor_art.hpp"
#include <cassert>
#include <fstream>
#include <sstream>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){assert(argc==3);ResourceProgress progress;NativeAssetArchive archive;assert(archive.open_verified(argv[1],779,progress));std::vector<uint8_t> result;NativeWorldActorArtReport report;assert(project_native_world_actor_art(archive,779,progress,result,report));std::ifstream in(argv[2],std::ios::binary);std::vector<uint8_t> oracle((std::istreambuf_iterator<char>(in)),{});assert(result==oracle&&report.paintings==51&&report.tiles==338&&report.bytes==346717);progress.cancel.store(true);assert(!project_native_world_actor_art(archive,779,progress,result,report)&&result==oracle);puts("Owner-local VPA1 native projector exact independent 51-painting/338-tile oracle, cancellation PASS");}
