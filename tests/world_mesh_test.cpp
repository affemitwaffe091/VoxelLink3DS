#include "world.hpp"
#include "mesh.hpp"
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
#include <limits>
using namespace mc;
static std::size_t brute(const World& world, SectionPos p) {
    std::size_t n=0;
    for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){
        int X=p.x*16+x,Y=p.y*16+y,Z=p.z*16+z;
        if(!world.block(X,Y,Z)) continue;
        n+=!world.block(X-1,Y,Z);n+=!world.block(X+1,Y,Z);
        n+=!world.block(X,Y-1,Z);n+=!world.block(X,Y+1,Z);
        n+=!world.block(X,Y,Z-1);n+=!world.block(X,Y,Z+1);
    }
    return n;
}
static float triangle_area(MeshVertex a,MeshVertex b,MeshVertex c) {
    float x=b.x-a.x,y=b.y-a.y,z=b.z-a.z,u=c.x-a.x,v=c.y-a.y,w=c.z-a.z;
    float cx=y*w-z*v,cy=z*u-x*w,cz=x*v-y*u;
    return .5f*std::sqrt(cx*cx+cy*cy+cz*cz);
}
static float mesh_area(const Mesh& mesh) {
    float total=0;
    for(size_t i=0;i<mesh.vertices.size();i+=3)
        total+=triangle_area(mesh.vertices[i],mesh.vertices[i+1],mesh.vertices[i+2]);
    return total;
}
int main(){
    std::vector<BlockState> src(SECTION_VOLUME), out(SECTION_VOLUME);
    Section s;
    for(unsigned palette: {1u,2u,3u,5u,17u,129u,1025u,4096u}) {
        for(size_t i=0;i<src.size();++i) src[i]=static_cast<BlockState>((i%palette)*92821u+0xff000001u);
        assert(s.assign(src.data(),src.size()));s.unpack(out.data());
        assert(src==out);
        // Exercise in-place storage on every width and cross-word slot.
        for(size_t i=0;i<src.size();++i){auto next=src[(i+1)%src.size()];assert(s.try_set_existing(i,next));src[i]=next;}
        s.unpack(out.data());assert(src==out);
        printf("palette %u bits %u storage %zu\n",palette,s.bits(),s.bytes());
    }
    assert(!s.assign(nullptr));assert(!s.assign(src.data(),4095));
    World w(100000,8);
    assert(w.set_block(-1,-17,-16,3));
    assert(w.block(-1,-17,-16)==3);
    auto p=section_position(-1,-17,-16);assert(p.x==-1&&p.y==-2&&p.z==-1);
    assert(w.set_block(-1,-17,-16,0));
    assert(w.block(-1,-17,-16)==0);
    assert(w.erase_section(p));assert(w.bytes()==0);
    assert(!w.set_block(std::numeric_limits<int>::max(),0,0,1));
    std::fill(src.begin(),src.end(),1);
    assert(w.put_section({0,0,0},src.data()));
    auto full=build_section_mesh(w,{0,0,0});
    assert(full.complete&&full.faces==1536&&full.quads==6&&full.vertices.size()==36);
    assert(mesh_area(full)==1536.f);
    assert(w.put_section({1,0,0},src.data()));
    auto connected=build_section_mesh(w,{0,0,0});
    assert(connected.faces==1280&&connected.quads==5&&connected.vertices.size()==30);
    assert(mesh_area(connected)==1280.f);
    assert(!build_section_mesh(w,{0,0,0},24).complete);
    assert(build_section_mesh(w,{0,0,0},24).vertices.empty());
    // Full six-direction boundary witness; center enclosed has no exposed faces.
    for(SectionPos p: {SectionPos{-1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}})
        assert(w.put_section(p,src.data()));
    assert(build_section_mesh(w,{0,0,0}).vertices.empty());
    assert(w.evict_outside({0,0,0},0,0)==6);
    assert(w.section_count()==1);
    World small(256,1);
    assert(small.put_section({0,0,0},src.data()));
    size_t before=small.bytes();
    for(size_t i=0;i<src.size();++i) src[i]=static_cast<BlockState>(i);
    assert(!small.put_section({0,0,0},src.data()));
    assert(small.bytes()==before&&small.block(0,0,0)==1);
    assert(!small.put_section({1,0,0},src.data()));
    World random_world;
    std::mt19937 rng(12345);
    std::size_t face_total=0,quad_total=0,section_bytes=0;
    auto start=std::chrono::steady_clock::now();
    for(int run=0;run<32;++run) {
        for(auto& x:src) x=(rng()%3==0)?0:static_cast<BlockState>(1+rng()%3);
        assert(random_world.put_section({0,0,0},src.data()));
        auto m=build_section_mesh(random_world,{0,0,0});
        assert(m.complete&&m.faces==brute(random_world,{0,0,0}));
        assert(mesh_area(m)==float(m.faces));
        assert(m.quads<=m.faces&&m.vertices.size()==6*m.quads);
        face_total+=m.faces;quad_total+=m.quads;section_bytes+=random_world.bytes();
    }
    auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    printf("32 random sections: %zu faces, %zu quads, %.2f avg charged bytes, %.2f ms (host incl brute/verification)\n",face_total,quad_total,double(section_bytes)/32,elapsed);
    // Material callback handles alternate air IDs and non-occluding cubes.
    auto translucent=[](BlockState id,void*)->BlockStyle{
        if(id==10) return {0,0,1,.5f,true,false,true};
        if(id==12) return {0,0,0,0,false,false,false};
        return placeholder_style(id);
    };
    World glass;
    assert(glass.set_block(0,0,0,10));
    assert(glass.set_block(1,0,0,10));
    assert(glass.set_block(2,0,0,12));
    auto m=build_section_mesh(glass,{0,0,0},98304,translucent);
    assert(m.faces==10&&m.quads==6&&m.opaque_vertices==0);
    puts("PASS world + greedy mesh");
}
