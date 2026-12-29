#include "stream_bench.hpp"
#include <array>
namespace mc {
bool StreamBench::advance(World& world,std::vector<SectionPos>& changed){
    changed.clear();
    if(tick_>=480) return false;
    ++tick_;
    const int center=int(camera_x()/16.);
    std::vector<SectionPos> erase;
    for(const auto& entry:world.sections()){
        const auto p=entry.first;
        if(p.x<center-3 || p.x>center+3 || p.z<-3 || p.z>3 || p.y<0 || p.y>1)erase.push_back(p);
    }
    for(auto p:erase){world.erase_section(p);changed.push_back(p);++retired_;}
    std::array<BlockState,SECTION_VOLUME> data;
    for(int dx: {0,1,-1,2,-2,3,-3})for(int z: {0,1,-1,2,-2,3,-3})for(int y=0;y<2;++y){
        const int x=center+dx;
        SectionPos p{x,y,z};
        if(world.has_section(p))continue;
        data.fill(0);
        for(unsigned lz=0;lz<16;++lz)for(unsigned lx=0;lx<16;++lx){
            const auto wx=uint32_t(x*16+int(lx)), wz=uint32_t(z*16+int(lz));
            const unsigned h=3+((wx*17u+wz*13u)^(wx>>2)^(wz>>3))%5;
            for(unsigned ly=0;ly<16;++ly){
                const unsigned wy=unsigned(y)*16u+ly;
                if(wy<h)data[section_index(lx,ly,lz)]=wy+1==h?1:wy<2?3:2;
            }
        }
        if(world.put_section(p,data.data())){++inserted_;changed.push_back(p);}else ++refused_;
        // Bound each update, including initial population, rather than building 98 sections at once.
        return true;
    }
    return true;
}
}
