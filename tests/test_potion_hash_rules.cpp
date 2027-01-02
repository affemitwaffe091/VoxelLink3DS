#include "potion_hash_rules.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cstdio>
using namespace mc;
int main(int argc,char**argv){assert(argc==3);std::array<uint8_t,32> hash{};std::string h=argv[2];assert(h.size()==64);
 for(size_t i=0;i<32;++i){auto n=[](char c){assert((c>='0'&&c<='9')||(c>='a'&&c<='f'));return c<='9'?c-'0':c-'a'+10;};hash[i]=uint8_t(n(h[i*2])*16+n(h[i*2+1]));}
 std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)),{});PotionHashRules rules;
 assert(rules.load(b.data(),b.size(),779,hash)&&rules.count()==48);uint32_t val=0;assert(rules.lookup(0,val)&&val==0x4e27b9a3);assert(rules.lookup(3,val)&&val==0xc414722c);assert(!rules.lookup(48,val));assert(!rules.load(b.data(),b.size()-1,779,hash)&&rules.count()==48);
 std::puts("PASS exact local base potion hash registry and transactional bounds");
}
