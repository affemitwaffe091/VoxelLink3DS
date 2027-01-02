#include "native_version_assets.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <chrono>
static std::string read(const std::string& p){std::ifstream in(p,std::ios::binary);assert(in);std::ostringstream s;s<<in.rdbuf();return s.str();}
int main(int argc,char** argv){assert(argc==4);std::string root=argv[2],fresh=argv[3];mc::NativeVersionReport prior,now;std::array<uint8_t,32> digest{};bool latest=false;assert(mc::validate_native_runtime_version(root,779,prior,digest,latest)&&(prior.generation>=12&&prior.generation<=16)&&!latest);auto receipt=read(prior.asset_root+"/receipt.txt");mc::ResourceProgress p;auto start=std::chrono::steady_clock::now();assert(mc::generate_native_version(argv[1],779,p,root,now)&&now.generation==17&&now.gui.sprites==503&&now.trims.patterns==18&&now.actors.actors==190&&now.art.paintings==51&&now.particles.represented==115&&now.maps.decorations==40&&now.item_styles.styles==353&&now.sky.tiles==244);auto end=std::chrono::steady_clock::now();assert(read(prior.asset_root+"/receipt.txt")==receipt);assert(read(now.asset_root+"/receipt.txt")==read(fresh+"/receipt.txt"));printf("Validated prior→v17 migration exact fresh receipt and all hashes, predecessor unchanged, %lld ms host\n",(long long)std::chrono::duration_cast<std::chrono::milliseconds>(end-start).count());}
