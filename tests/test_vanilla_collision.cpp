#include "vanilla_collision.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace mc;
void be(std::vector<uint8_t>& b,uint32_t n){b.insert(b.end(),{uint8_t(n>>24),uint8_t(n>>16),uint8_t(n>>8),uint8_t(n)});}
int main(int argc,char**argv){
    std::vector<uint8_t> b{'V','C','S','1'};be(b,779);be(b,1);
    std::array<uint8_t,32> hash{};hash[0]=42;b.insert(b.end(),hash.begin(),hash.end());
    be(b,1);be(b,0x3f19999a);be(b,0);b.insert(b.end(),{0,1,1,0});
    b.insert(b.end(),{0,0,0,0,0,0,16,0,8,0,16,0,0,0,0,0,0,0,16,0,8,0,16,0});
    VanillaCollision coll;assert(coll.load(b.data(),b.size(),779,hash)&&coll.count()==1);
    auto c=coll.classify(1);assert(c.loaded&&c.solid&&c.selectable);
    Box boxes[16]{};assert(coll.collision(1,boxes,8)==1&&boxes[0].max_y==.5);
    assert(coll.classify(9).solid&&!coll.classify(9).selectable&&coll.collision(9,boxes,8)==1&&boxes[0].max_y==1);
    assert(!coll.classify(1,false).loaded&&!coll.classify(1,false).solid);
    assert(!coll.load(b.data(),b.size()-1,779,hash)&&coll.count()==1);
    assert(!coll.load(b.data(),b.size(),778,hash));
    auto idx=b;idx[3]='2';idx[11]=3;idx.insert(idx.begin()+44,{0,0,0,1,0,0,0,1,0,1});
    assert(coll.load(idx.data(),idx.size(),779,hash)&&coll.count()==2);
    assert(coll.collision(2,boxes,8)==1&&boxes[0].max_y==.5);
    assert(!coll.classify(0).selectable&&coll.classify(0).solid);
    auto bad=idx;bad[49]=2;assert(!coll.load(bad.data(),bad.size(),779,hash)&&coll.count()==2);
    bad=idx;bad[57]=2;assert(!coll.load(bad.data(),bad.size(),779,hash)&&coll.count()==2);
    assert(!coll.load(idx.data(),idx.size()-1,779,hash)&&coll.count()==2);
    assert(coll.load(b.data(),b.size(),779,hash)&&coll.count()==1&&!coll.classify(2).selectable);
    std::puts("PASS bounds, distinct shapes and conservative unknown");
    if(argc==3){
        std::string hex=argv[2];assert(hex.size()==64);std::array<uint8_t,32> expected{};
        for(size_t i=0;i<32;++i){auto nibble=[](char c){assert((c>='0'&&c<='9')||(c>='a'&&c<='f'));return c<='9'?c-'0':c-'a'+10;};expected[i]=uint8_t(nibble(hex[2*i])*16+nibble(hex[2*i+1]));}
        std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<uint8_t> real((std::istreambuf_iterator<char>(f)),{});
        assert(coll.load(real.data(),real.size(),779,expected)&&coll.count()>=1110);
        assert(!coll.classify(0).solid&&!coll.classify(19479).solid&&coll.classify(1).solid);
        assert(coll.collision(16005,boxes,8)==1&&boxes[0].max_y==.5);
        assert(coll.collision(9079,boxes,8)==1&&boxes[0].max_y==1.5);
        assert(coll.selection(9079,boxes,8)==1&&boxes[0].max_y==1.);
        assert(coll.classify(7308).climbable&&coll.classify(7308).selectable);
        assert(coll.classify(89).water_height>.8f&&!coll.classify(89).solid);
        assert(coll.classify(8597).slipperiness>.9f);
        if(hex=="b5f8f0b0174f278d271917f2dac3fe8fccf247d02024999d34fc0e2712f79d95"||hex=="b9166d9aba1d327516d3a3e93c09fa50378de44e8e9d8ba93080054ffacdb5ab"){
            assert(coll.classify(105).lava_height>.8f&&!coll.classify(105).solid);
            assert(coll.classify(112).lava_height<.2f&&!coll.classify(112).solid);
            assert(coll.classify(19480).bubble==-1&&coll.classify(19481).bubble==1);
            assert(coll.classify(9081).motion_factor==.4f&&coll.classify(26002).jump_factor==.5f);
            assert(coll.classify(14792).bounce&&coll.classify(2362).stuck_xz==.25f&&coll.classify(25127).stuck_y==.75f);
            assert(coll.classify(24892).climbable&&coll.classify(25163).climbable);
            std::puts("PASS exact official lava height, bubble currents, surface speed/jump, web/berry, slime and climb metadata");
        }
        if(real[3]=='2'){
            assert(coll.count()==37570&&coll.storage_bytes()<180000);
            assert(coll.classify(13493).selectable&&coll.collision(13493,boxes,16)==13&&coll.selection(13493,boxes,16)==13);
            assert(coll.classify(24958).selectable&&coll.collision(24958,boxes,16)==7);
            assert(!coll.classify(37840).selectable&&coll.classify(37840).solid);
            assert(coll.classify(17674).selectable&&coll.selection(17674,boxes,16)==1&&boxes[0].max_y==1);
            assert(coll.classify(24894).dynamic_collision==1&&coll.classify(24894).scaffold_bottom_support&&coll.classify(24894).water_height>.8f);
            assert(coll.classify(24895).water_height==0&&coll.selection(24894,boxes,16)==8&&coll.selection(24908,boxes,16)==7);
            assert(coll.classify(32595).dynamic_collision==2&&coll.classify(32595).selectable&&coll.selection(32595,boxes,16)==1);
            std::puts("PASS VCS2 broad exact hopper/grindstone, unknown fail closed and bounded deduplicated storage");
        }
        if(coll.count()>1110){assert(coll.collision(11607,boxes,16)==15);assert(coll.selection(11607,boxes,16)==15);assert(coll.classify(12800).selectable);}
        std::printf("PASS actual local reviewed %zu states, storage %zu B, slab/fence/ladder/water/ice\n",coll.count(),coll.storage_bytes());
    }
}
