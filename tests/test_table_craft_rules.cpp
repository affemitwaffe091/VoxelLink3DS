#include "table_craft_rules.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cstdio>
using namespace mc;
int main(int argc,char**argv){
 assert(argc==3);std::array<uint8_t,32> hash{};std::string h=argv[2];assert(h.size()==64);
 for(size_t i=0;i<32;++i){auto n=[](char c){assert((c>='0'&&c<='9')||(c>='a'&&c<='f'));return c<='9'?c-'0':c-'a'+10;};hash[i]=uint8_t(n(h[i*2])*16+n(h[i*2+1]));}
 std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)),{});TableCraftRules rules;
 assert(rules.load(b.data(),b.size(),779,hash)&&(rules.count()==39||rules.count()==47));
 auto be32=[](const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];};
 size_t count=rules.count(),record=b[3]=='2'?80:44;
 for(size_t i=0;i<count;++i){auto p=b.data()+44+i*record;std::array<ItemStack,9> grid{};for(size_t j=0;j<9;++j){auto id=be32(p+4+j*4);grid[j]={id,id?1:0,true};}ItemStack result{be32(p+40),int32_t((uint32_t(p[2])<<8)|p[3]),true};assert(rules.permits(grid,result));result.complete=false;assert(!rules.permits(grid,result));}
 if(record==80){std::array<ItemStack,9> grid{{{1158,1,true},{1158,1,true},{1158,1,true},{1241,1,true},{1172,1,true},{1241,1,true},{1089,1,true},{1089,1,true},{1089,1,true}}},remaining{};
    assert(rules.project(grid,{1242,1,true},remaining));for(unsigned i=0;i<9;++i)assert(i<3?remaining[i].item==1151&&remaining[i].count==1:remaining[i].count==0);
    grid={};grid[8]={1559,1,true};assert(rules.project(grid,{1241,3,true},remaining)&&remaining[8].item==1294);
 }
 assert(!rules.load(b.data(),b.size()-1,779,hash)&&rules.count()==count);
 std::puts("PASS exact reviewed local 3x3 patterns and transactional table bounds");
}
