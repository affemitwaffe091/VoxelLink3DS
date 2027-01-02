#include "vanilla_mining.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace mc;
static void be(std::vector<uint8_t>& b,uint32_t v){for(int i=3;i>=0;--i)b.push_back(uint8_t(v>>(i*8)));}
struct Fixture{std::vector<EventKind> events;};
static BlockCell block(void*,int32_t,int32_t y,int32_t z){return y==0||(z==3&&y>=1&&y<4)?BlockCell{1,true,true,true}:BlockCell{0,true,false,false};}
static bool emit(void* c,const GameplayEvent& e){static_cast<Fixture*>(c)->events.push_back(e.kind);return true;}
int main(int argc,char**argv){
    std::array<uint8_t,32> hash{};hash[0]=42;std::vector<uint8_t> b{'V','M','T','2'};be(b,779);be(b,1);b.insert(b.end(),hash.begin(),hash.end());be(b,1);
    be(b,2);be(b,1);be(b,3);std::string key="minecraft:test";b.push_back(0);b.push_back(uint8_t(key.size()));b.insert(b.end(),key.begin(),key.end());be(b,2);be(b,1);be(b,2);
    VanillaToolMiningRules rule;assert(rule.load(b.data(),b.size(),779,hash)&&rule.ticks(1,{2,1,true})==3&&!rule.ticks(1,{2,1,false}));
    ItemStack damaged{2,1,false};damaged.component_flags=4;damaged.damage=5;
    assert(!rule.ticks(1,damaged)); // old VMT2 has no default durability proof
    auto v3=b;v3[3]='3';v3.insert(v3.begin()+48,{0,0,0,1});be(v3,2);be(v3,60);
    assert(rule.load(v3.data(),v3.size(),779,hash)&&rule.ticks(1,damaged)==3);
    damaged.damage=60;assert(!rule.ticks(1,damaged));damaged.damage=5;damaged.unknown_removed=true;assert(!rule.ticks(1,damaged));
    std::map<std::string,std::vector<uint32_t>> tags{{key,{2,1}}};assert(rule.matches_tags(tags));assert(!rule.matches_tags({{key,{1,3}}}));assert(!rule.load(b.data(),b.size()-1,779,hash)&&rule.count()==1);
    Fixture f;WorldQuery w{&f,block};Gameplay g;GameplayControls c;ControlFrame in;
    g.set_emitter(emit,&f);g.spawn({.5,1,.5});assert(g.server_player_inventory_slot(36,{2,1,true}));
    c.update(g,w,.05,in);assert(g.player().on_ground);rule.bind(c,true,true,tags);in.mine_held=true;
    assert(c.update(g,w,.05,in).mining);assert(c.update(g,w,.05,in).mining);assert(c.update(g,w,.05,in).mining);
    assert(!c.update(g,w,.05,in).mining&&f.events.back()==EventKind::dig_finish);
    in.mine_held=false;c.update(g,w,.05,in);rule.bind(c,true,true,{{key,{1,3}}});in.mine_held=true;
    for(int i=0;i<8;++i)assert(c.update(g,w,.05,in).mining);
    in.mine_held=false;assert(!c.update(g,w,.05,in).mining&&f.events.back()==EventKind::dig_cancel);
    if(argc==3){std::string hex=argv[2];assert(hex.size()==64);for(size_t i=0;i<32;++i){unsigned v;assert(std::sscanf(hex.c_str()+i*2,"%2x",&v)==1);hash[i]=uint8_t(v);}
        std::ifstream in(argv[1],std::ios::binary);assert(in);std::vector<uint8_t> raw((std::istreambuf_iterator<char>(in)),{});
        const bool dynamic=raw.size()>4&&raw[3]=='5';const bool full=raw.size()>4&&(raw[3]=='4'||dynamic);
        assert(rule.load(raw.data(),raw.size(),779,hash)&&rule.count()==(full?37840:44677));
        if(full){assert(rule.profile_count()==(dynamic?88:84)&&rule.tool_count()==38&&rule.bare_ticks(1)==150);assert(!rule.bare_ticks(37840));}

        if(dynamic){
            assert(rule.dynamic_supported());MovementTuning t{};t.mining_known=true;
            const ItemStack tool{1070,1,true};
            assert(rule.dynamic_ticks(1,{},true,t,true,false)==150);
            assert(rule.dynamic_ticks(1,tool,false,t,true,false)==8);
            assert(rule.dynamic_ticks(1,tool,false,t,false,false)==38);
            assert(rule.dynamic_ticks(1,tool,false,t,true,true)==38);
            t.haste_level=1;assert(rule.dynamic_ticks(1,tool,false,t,true,false)==7);
            t.haste_level=0;t.mining_fatigue_level=1;assert(rule.dynamic_ticks(1,tool,false,t,true,false)==25);
            t.mining_fatigue_level=0;t.mining_efficiency=5;assert(rule.dynamic_ticks(1,tool,false,t,true,false)==5);
            t.mining_efficiency=0;t.block_break_speed=2;assert(rule.dynamic_ticks(1,tool,false,t,true,false)==4);
            t.block_break_speed=1;ItemStack ench{1070,1,false};ench.component_flags=4;ench.damage=1;ench.enchant_present=true;ench.enchant_hash_known=true;ench.enchantments={{1,2}};
            assert(rule.dynamic_ticks(1,ench,false,t,true,false)==8);
            ench.unknown_removed=true;assert(!rule.dynamic_ticks(1,ench,false,t,true,false));
            t.mining_known=false;assert(!rule.dynamic_ticks(1,tool,false,t,true,false));t.mining_known=true;
            for(uint32_t state=0;state<37840;++state){
                assert(rule.dynamic_ticks(state,{},true,t,true,false)==rule.bare_ticks(state));
                for(size_t i=0;i<38;++i){const size_t pos=56+i*8;uint32_t item=(uint32_t(raw[pos])<<24)|(uint32_t(raw[pos+1])<<16)|(uint32_t(raw[pos+2])<<8)|raw[pos+3];ItemStack stack{item,1,true};
                    assert(rule.dynamic_ticks(state,stack,false,t,true,false)==rule.ticks(state,stack));}
            }
            assert(!rule.load(raw.data(),raw.size()-1,779,hash)&&rule.dynamic_supported());
            puts("PASS dynamic hardness/speed, haste, fatigue, efficiency, submerged and airborne exact formula, all 1,475,760 neutral state/tool pairs match");
        }
        assert(rule.ticks(1,{1050,1,true})==23&&rule.ticks(1,{1070,1,true})==8);ItemStack iron{1070,1,false};iron.component_flags=4;iron.damage=10;assert(rule.ticks(1,iron)==8);iron.damage=250;assert(!rule.ticks(1,iron));
    }
    puts("PASS verified tool-specific held mining, tag mismatch fail-closed, unknown component rejection");
}
