#include "enchant_rules.hpp"
#include "player_transfer_rules.hpp"
#include "anvil_repair_rules.hpp"
#include "component_hash.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cstdio>
using namespace mc;
std::array<uint8_t,32> digest(const char*hex){std::string h=hex;assert(h.size()==64);std::array<uint8_t,32> out{};for(size_t i=0;i<32;++i){auto n=[](char c){assert((c>='0'&&c<='9')||(c>='a'&&c<='f'));return c<='9'?c-'0':c-'a'+10;};out[i]=uint8_t(n(h[i*2])*16+n(h[i*2+1]));}return out;}
std::vector<uint8_t> read(const char*p){std::ifstream f(p,std::ios::binary);assert(f);return {(std::istreambuf_iterator<char>(f)),{}};}
int main(int argc,char**argv){assert(argc==7);EnchantRules e;PlayerTransferRules t;AnvilRepairRules a;auto b=read(argv[1]);auto d=digest(argv[2]);assert(e.load(b.data(),b.size(),779,d)&&e.count()==77&&e.permits(1070)&&!e.permits(1));assert(!e.load(b.data(),b.size()-1,779,d)&&e.count()==77);
 b=read(argv[3]);d=digest(argv[4]);assert(t.load(b.data(),b.size(),779,d)&&t.count()==1601&&t.permits(1)&&t.permits(1070));assert(t.equipment_slot(1107)==5&&t.equipment_slot(1471)==45&&t.max_damage(1070)==250&&t.max_damage(1)==0&&!t.storage_fit(678)&&t.storage_fit(1));assert(t.fuel(1033,0)==1&&t.fuel(1,0)==0&&t.fuel(0,0)==-1);assert(t.bare_hand_equivalent(74)&&!t.bare_hand_equivalent(1060)&&!t.bare_hand_equivalent(0));assert(t.item_interaction(1031)==1&&(t.item_interaction(74)&2)&&t.block_interaction(1)==0&&t.block_interaction(37840)==-1);
 b=read(argv[5]);d=digest(argv[6]);assert(a.load(b.data(),b.size(),779,d)&&a.count()==255&&a.durability(1070,0)==250&&a.durability(1070,1041)==250&&!a.durability(1070,1));
 uint32_t hash=0;assert(ComponentHash::map({{0xce548f36,0xe237f49d},{0x48657cd9,0x3f725e25}},hash)&&hash==0x1db8ae84);assert(!ComponentHash::map({{1,2},{1,3}},hash));
 std::puts("PASS exact local enchantability, non-equippable transfer and repair relations plus neutral hash oracle");
}
