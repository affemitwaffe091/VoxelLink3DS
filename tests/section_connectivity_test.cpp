#include "section_connectivity.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <set>
using namespace mc;
static bool opaque(BlockState s,void*){return s==1;}
static bool has(const ConnectivityResult& r,SectionPos p){return std::binary_search(r.sections.begin(),r.sections.end(),p);}
int main(){
    World w(4*1024*1024,256);std::array<BlockState,4096> a{};
    for(int y=-2;y<=2;++y)for(int z=-2;z<=2;++z)for(int x=-2;x<=2;++x){
        a.fill(std::max({std::abs(x),std::abs(y),std::abs(z)})==1?1:0);assert(w.put_section({x,y,z},a.data()));
    }
    SectionConnectivity graph;
    auto fallback=graph.visible(w,{0,0,0},2,2,opaque,nullptr,0);
    assert(fallback.loaded_candidates==125&&fallback.sections.size()==125&&fallback.culled==0);
    auto closed=graph.visible(w,{0,0,0},2,2,opaque,nullptr,125);
    assert(closed.sections.size()==7&&closed.culled==118&&has(closed,{1,0,0})&&!has(closed,{2,0,0}));
    // Distinct pockets reaching opposite faces must not be conflated into
    // a through portal. Leave two solid cells between the pockets.
    for(int x=16;x<23;++x)assert(w.set_block(x,8,8,0));
    for(int x=25;x<32;++x)assert(w.set_block(x,8,8,0));
    graph.invalidate({1,0,0});
    assert(graph.visible(w,{0,0,0},2,2,opaque,nullptr,125).sections.size()==7);
    SectionConnectivity limited(1);
    auto uncertain=limited.visible(w,{0,0,0},2,2,opaque,nullptr,125);
    assert(uncertain.unknown>0&&uncertain.sections.size()>=closed.sections.size()&&limited.cached()==1);
    // An opening changes graph immediately on invalidation. Mixed material
    // models must not classify as opaque cubes (state2 passes).
    for(int x=16;x<32;++x)assert(w.set_block(x,8,8,2));
    graph.invalidate({1,0,0});
    auto open=graph.visible(w,{0,0,0},2,2,opaque,nullptr,125);
    assert(has(open,{2,0,0})&&open.sections.size()>closed.sections.size());
    for(int x=16;x<32;++x)assert(w.set_block(x,8,8,1));
    graph.invalidate({1,0,0});
    assert(graph.visible(w,{0,0,0},2,2,opaque,nullptr,125).sections.size()==7);
    assert(w.erase_section({1,0,0}));graph.erase({1,0,0});
    assert(has(graph.visible(w,{0,0,0},2,2,opaque,nullptr,125),{2,0,0}));
    // Independent fine-voxel reachability oracle. Seed every root cell
    // generously; mark opaque target surfaces but do not traverse them.
    constexpr int n=48;constexpr size_t total=n*n*n;
    std::vector<uint8_t> vox(total),seen(total);std::vector<uint32_t> queue;
    const auto id=[](int x,int y,int z){return uint32_t((y*n+z)*n+x);};
    const int d[6][3]={{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
    uint32_t seed=12345678;
    size_t witnessed=0;
    for(int trial=0;trial<16;++trial){
        w=World(4*1024*1024,256);graph.clear();
        for(int y=0;y<3;++y)for(int z=0;z<3;++z)for(int x=0;x<3;++x){
            for(unsigned ly=0;ly<16;++ly)for(unsigned lz=0;lz<16;++lz)for(unsigned lx=0;lx<16;++lx){
                seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
                const auto v=(seed%100)<unsigned(30+trial*4)?1u:0u;
                a[section_index(lx,ly,lz)]=v;vox[id(x*16+int(lx),y*16+int(ly),z*16+int(lz))]=uint8_t(v);
            }
            assert(w.put_section({x-1,y-1,z-1},a.data()));
        }
        queue.clear();std::fill(seen.begin(),seen.end(),0);
        for(int y=16;y<32;++y)for(int z=16;z<32;++z)for(int x=16;x<32;++x){auto i=id(x,y,z);seen[i]=1;queue.push_back(i);}
        std::set<SectionPos> oracle{{0,0,0}};
        for(size_t h=0;h<queue.size();++h){
            uint32_t i=queue[h];int x=int(i%n),z=int((i/n)%n),y=int(i/(n*n));
            for(auto& step:d){
                int nx=x+step[0],ny=y+step[1],nz=z+step[2];if(nx<0||nx>=n||ny<0||ny>=n||nz<0||nz>=n)continue;
                oracle.insert({nx/16-1,ny/16-1,nz/16-1});
                auto j=id(nx,ny,nz);if(!seen[j]&&!vox[j]){seen[j]=1;queue.push_back(j);}
            }
        }
        auto candidate=graph.visible(w,{0,0,0},1,1,opaque,nullptr,27);
        for(auto p:oracle){assert(has(candidate,p));++witnessed;}
    }
    std::printf("connectivity: enclosing shell %zu/%zu visible, open %zu; %zu oracle section witnesses across 16 random worlds PASS\n",closed.sections.size(),closed.loaded_candidates,open.sections.size(),witnessed);
}
