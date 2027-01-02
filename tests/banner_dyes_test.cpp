#include "banner_patterns.hpp"
#include <cassert>
#include <fstream>
#include <map>
#include <sstream>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==2);std::ifstream in(argv[1],std::ios::binary);std::string bytes((std::istreambuf_iterator<char>(in)),{});std::istringstream s(bytes);
 BannerDyeTable d;assert(d.load(s,779)&&d.count()==320);std::map<std::string,unsigned> counts;
 for(unsigned i=0;i<65536;i++)if(auto* name=d.dye(i))++counts[name];
 assert(counts.size()==16);for(auto& row:counts)assert(row.second==20);
 for(size_t n=0;n<bytes.size();n++){std::istringstream bad(bytes.substr(0,n));assert(!d.load(bad,779)&&d.count()==320);}
 assert(!d.dye(0)&&!d.dye(65536));
 puts("320 exact banner states / 16 colors / 20 state variants each, malformed truncations transactional PASS");
}
