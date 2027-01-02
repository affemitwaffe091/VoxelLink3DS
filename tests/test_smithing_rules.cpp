#include "smithing_rules.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cstdio>
using namespace mc;
int main(int argc,char**argv){assert(argc==3);std::array<uint8_t,32> hash{};std::string h=argv[2];assert(h.size()==64);
 for(size_t i=0;i<32;++i){auto n=[](char c){assert((c>='0'&&c<='9')||(c>='a'&&c<='f'));return c<='9'?c-'0':c-'a'+10;};hash[i]=uint8_t(n(h[i*2])*16+n(h[i*2+1]));}
 std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)),{});SmithingRules rules;
 assert(rules.load(b.data(),b.size(),779,hash)&&rules.count()==9);std::array<ItemStack,3> grid{{{1607,1,true},{1075,1,true},{1046,1,true}}};
 assert(rules.permits(grid,{1080,1,true})&&rules.permits_slot(0,1607)&&!rules.permits_slot(1,1607));grid[1].complete=false;grid[1].component_flags=4;grid[1].damage=7;assert(rules.permits(grid,{1080,1,true}));grid[0].count=3;grid[2].count=4;assert(rules.permits(grid,{1080,1,true}));grid[1].count=2;assert(!rules.permits(grid,{1080,1,true}));grid[1].count=1;grid[1].unknown_removed=true;assert(!rules.permits(grid,{1080,1,true}));
 assert(!rules.load(b.data(),b.size()-1,779,hash)&&rules.count()==9);std::puts("PASS exact reviewed local smithing upgrades, damage-only and unknown remainder/component hold");
}
