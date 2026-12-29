#include "world.hpp"
#include "mesh.hpp"
#include "visibility.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <numeric>
#include <vector>
#include <cassert>
using namespace mc;
static BlockState block_gen(int x,int y,int z) {
    // Smooth deterministic landscape and broad cave pockets, original fixture.
    int h=74+int(9*std::sin(x*.057)+7*std::cos(z*.071)+4*std::sin((x+z)*.12));
    if(y>h)return 0;
    if(y==h)return 1;
    if(y>h-4)return 2;
    if(y<55&&y>-50){
        const double v=std::sin(x*.11)+std::cos(z*.09)+std::sin(y*.17);
        if(v>1.82)return 0;
    }
    const auto hash=std::uint32_t(x)*73856093u ^ std::uint32_t(y)*19349663u ^ std::uint32_t(z)*83492791u;
    return (hash%71==0)?4:3;
}
int main(){
    using clk=std::chrono::steady_clock;
    World world(24*1024*1024,2048);
    std::vector<BlockState> src(SECTION_VOLUME);
    auto start=clk::now();
    for(int cz=-4;cz<=4;++cz)for(int cx=-4;cx<=4;++cx)for(int sy=-4;sy<20;++sy){
        for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x)
            src[section_index(x,y,z)]=block_gen(cx*16+x,sy*16+y,cz*16+z);
        assert(world.put_section({cx,sy,cz},src.data()));
    }
    auto built=clk::now();
    size_t faces=0,quads=0,vertex_bytes=0,max_section=0,nonempty=0,incomplete=0;
    std::size_t view_bytes[5]={},view_sections[5]={},view_quads[5]={};
    std::size_t visible_bytes[5]={},visible_sections[5]={},visible_quads[5]={};
    ViewCamera cam;cam.x=8;cam.y=80;cam.z=8;cam.far_z=80;
    SectionFrustum frustum;assert(frustum.initialize(cam));
    for(const auto& item:world.sections()){
        auto mesh=build_section_mesh(world,item.first);
        if(!mesh.complete){++incomplete;continue;}
        faces+=mesh.faces;quads+=mesh.quads;
        std::size_t bytes=mesh.vertices.size()*sizeof(MeshVertex);
        vertex_bytes+=bytes;max_section=std::max(max_section,bytes);
        if(bytes)++nonempty;
        // Player Y around 80, +/-3 sections; square distance shells.
        int horizontal=std::max(std::abs(item.first.x),std::abs(item.first.z));
        if(std::abs(item.first.y-5)<=3&&bytes)for(int r=horizontal;r<=4;++r){
            view_bytes[r]+=bytes;view_sections[r]++;view_quads[r]+=mesh.quads;
            if(frustum.visible(item.first)){visible_bytes[r]+=bytes;++visible_sections[r];visible_quads[r]+=mesh.quads;}
        }
    }
    auto after=clk::now();
    assert(world.section_count()==1944);
    printf("124MiB representative 9x9 columns / 24 sections: %zu stored sections, charged %zu bytes, %zu nonempty meshes, %zu failed\n",world.section_count(),world.bytes(),nonempty,incomplete);
    printf("all faces %zu, quads %zu, vertex bytes %zu, largest section %zu, generation %.2fms host, mesh %.2fms host\n",
           faces,quads,vertex_bytes,max_section,
           std::chrono::duration<double,std::milli>(built-start).count(),
           std::chrono::duration<double,std::milli>(after-built).count());
    for(unsigned r=1;r<=4;++r){
        printf("near-player square radius %u, vertical 7 sections: %zu drawn sections, %zu quad count, %zu vertex bytes\n",r,view_sections[r],view_quads[r],view_bytes[r]);
        printf("  frustum-visible: %zu sections, %zu quads, %zu vertex bytes\n",visible_sections[r],visible_quads[r],visible_bytes[r]);
    }
    World checker;
    for(int y=0;y<16;y++)for(int z=0;z<16;z++)for(int x=0;x<16;x++)
        src[section_index(x,y,z)]=(x+y+z)%2?1:0;
    assert(checker.put_section({0,0,0},src.data()));
    auto m=build_section_mesh(checker,{0,0,0});
    assert(m.complete&&m.faces==12288&&m.quads==12288);
    printf("checkerboard: %zu bytes world charged, %zu vertices %zu GPU bytes, cap refuses at 48k verts=%d\n",
        checker.bytes(),m.vertices.size(),m.vertices.size()*sizeof(MeshVertex),
        !build_section_mesh(checker,{0,0,0},48000).complete);
}
