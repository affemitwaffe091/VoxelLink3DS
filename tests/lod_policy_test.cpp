#include "lod_policy.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    SectionPos c{0,0,0},p{5,0,0},pred{1,0,0};
    for(int x=-8;x<=8;++x)for(int z=-8;z<=8;++z){
        SectionPos q{x,12,z};unsigned expected=(x>=-4&&x<=4&&z>=-4&&z<=4)?1u:(x>=-6&&x<=6&&z>=-6&&z<=6)?2u:4u;
        assert(lod_merge_for_section(q,c,&pred,1,true,true)==expected);
        assert(lod_merge_for_section(q,c,&pred,4,true,false)<=expected);
        assert(lod_merge_for_section(q,c,nullptr,4,false,false)==1);
    }
    assert(lod_merge_for_section(p,c,nullptr,4,true,false)==2);
    assert(lod_merge_for_section(p,c,&pred,4,true,false)==1);
    SectionPos impossible{8,0,0};assert(lod_merge_for_section(p,c,&impossible,4,true,false)==2);
    size_t fixed_changes=0,adaptive_changes=0;unsigned fixed=1,adaptive=1;
    for(int i=0;i<100;++i){
        SectionPos center{i%2,0,0};
        auto f=lod_merge_for_section(p,center,nullptr,fixed,true,true);
        auto a=lod_merge_for_section(p,center,nullptr,adaptive,true,false);
        fixed_changes+=f!=fixed;adaptive_changes+=a!=adaptive;fixed=f;adaptive=a;
    }
    assert(fixed_changes==100&&adaptive_changes==0);
    std::printf("LOD threshold 289 positions; boundary oscillation fixed=%zu adaptive=%zu transitions PASS\n",fixed_changes,adaptive_changes);
}
