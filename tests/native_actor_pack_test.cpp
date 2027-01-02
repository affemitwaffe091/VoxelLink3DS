#include "native_actor_projection.hpp"
#include <cassert>
#include <fstream>
#include <algorithm>
#include <cstdio>
int main(int argc,char** argv){assert(argc==3);mc::ResourceProgress p;mc::NativeAssetArchive archive;assert(archive.open_verified(argv[1],779,p));std::vector<uint8_t> base,layer;mc::NativeActorProjectionReport report;assert(mc::project_native_actor_catalog(archive,779,p,base,report)&&report.actors==190&&report.armor==30);
 std::string root=argv[2];mc::LocalResourcePack low,high,bad;std::ifstream a(root+"/low.zip",std::ios::binary),b(root+"/high.zip",std::ios::binary),c(root+"/bad.zip",std::ios::binary);assert(low.load(a,"",true)&&high.load(b,"",true)&&bad.load(c,"",true));assert(archive.set_resource_layers({&low,&high})&&mc::project_native_actor_catalog(archive,779,p,layer,report)&&layer!=base);
 std::array<uint8_t,1024> green{},red{};for(unsigned i=0;i<1024;i+=4){green[i]=19;green[i+1]=225;green[i+2]=17;green[i+3]=255;red[i]=225;red[i+1]=19;red[i+2]=17;red[i+3]=255;}
 assert(std::search(layer.begin(),layer.end(),green.begin(),green.end())!=layer.end()&&std::search(layer.begin(),layer.end(),red.begin(),red.end())==layer.end());auto saved=layer;assert(archive.set_resource_layers({&low,&bad})&&!mc::project_native_actor_catalog(archive,779,p,layer,report)&&layer==saved);puts("Authorized VAE2 same-dimension equipment layer priority and mismatched sheet transactional refusal PASS");}
