#include "section_connectivity.hpp"
#include "bench_worlds.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
using namespace mc;
static bool opaque(BlockState s,void*){return s==1||s==2||s==3||s==5||s==6;}
static bool has(const ConnectivityResult& r,SectionPos p){return std::binary_search(r.sections.begin(),r.sections.end(),p);}
static std::set<SectionPos> oracle(const World&w,SectionPos center,unsigned radius,unsigned vertical){
    const int nx=int(2*radius+1)*16,ny=int(2*vertical+1)*16,nz=nx;
    const auto index=[&](int x,int y,int z){return uint32_t((y*nz+z)*nx+x);};
    const auto pos=[&](int x,int y,int z){return SectionPos{center.x-int(radius)+x/16,center.y-int(vertical)+y/16,center.z-int(radius)+z/16};};
    const size_t count=size_t(nx)*ny*nz;
    std::vector<uint8_t> vox(count,0);
    for(int sy=0;sy<ny;sy+=16)for(int sz=0;sz<nz;sz+=16)for(int sx=0;sx<nx;sx+=16){
        if(auto* section=w.section(pos(sx,sy,sz)))for(unsigned y=0;y<16;++y)for(unsigned z=0;z<16;++z)for(unsigned x=0;x<16;++x)
            vox[index(sx+int(x),sy+int(y),sz+int(z))]=opaque(section->get(x,y,z),nullptr)?1:0;
    }
    std::vector<uint32_t> todo;todo.reserve(count/2);
    for(int y=int(vertical)*16;y<(int(vertical)+1)*16;++y)for(int z=int(radius)*16;z<(int(radius)+1)*16;++z)for(int x=int(radius)*16;x<(int(radius)+1)*16;++x){
        auto i=index(x,y,z);vox[i]=2;todo.push_back(i);
    }
    std::set<SectionPos> result;
    const int delta[6]={-1,1,-nx*nz,nx*nz,-nx,nx};
    for(size_t h=0;h<todo.size();++h){
        auto i=todo[h];int x=int(i%nx),z=int((i/nx)%nz),y=int(i/(nx*nz));
        const int valid[6]={x>0,x<nx-1,y>0,y<ny-1,z>0,z<nz-1};
        const auto p=pos(x,y,z);
        result.insert(p);
        for(unsigned f=0;f<6;++f)if(valid[f]){
            const auto j=uint32_t(int64_t(i)+delta[f]);if(vox[j]==2||vox[j]==3)continue;
            if(vox[j]==1){vox[j]=3;auto ox=int(j%nx),oz=int((j/nx)%nz),oy=int(j/(nx*nz));result.insert(pos(ox,oy,oz));}
            else {vox[j]=2;todo.push_back(j);}
        }
    }
    for(auto it=result.begin();it!=result.end();)if(!w.has_section(*it))it=result.erase(it);else ++it;
    return result;
}
int main(int argc,char** argv){
    using Clock=std::chrono::steady_clock;
    const unsigned radius=argc>1?unsigned(std::atoi(argv[1])):4,vertical=2;
    assert(radius==4||radius==6||radius==8);
    for(unsigned scene=0;scene<unsigned(BenchWorld::count);++scene){
        auto mode=BenchWorld(scene);World w(12*1024*1024,8192);
        std::array<BlockState,SECTION_VOLUME> a{};
        for(auto p:bench_positions(radius+1)){generate_bench_section(mode,p,a);assert(w.put_section(p,a.data()));}
        SectionConnectivity graph;size_t candidates=0,visible=0,exact=0,working=0,retained=0,unknown=0;
        double cold=0,warm=0;size_t rebuilds=0;
        for(double t:{0.,12.,24.}){
            auto cam=bench_camera(mode,t);auto center=section_position(int32_t(std::floor(cam.x)),int32_t(std::floor(cam.y)),int32_t(std::floor(cam.z)));
            auto start=Clock::now();auto r=graph.visible(w,center,radius,vertical,opaque,nullptr,8192);
            cold+=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            auto expected=oracle(w,center,radius,vertical);
            for(auto p:expected)assert(has(r,p));
            candidates+=r.loaded_candidates;visible+=r.sections.size();exact+=expected.size();unknown+=r.unknown;rebuilds+=r.rebuilt;
            working=std::max(working,r.working_bytes);retained=std::max(retained,r.retained_bytes_estimate);
            start=Clock::now();auto again=graph.visible(w,center,radius,vertical,opaque,nullptr,8192);
            warm+=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            assert(again.rebuilt==0&&again.sections.size()==r.sections.size());
            // Replace one neighboring section and invalidate, then independently
            // verify every occupied oracle section after mutation and retirement.
            SectionPos changed{center.x+1,center.y,center.z};
            if(w.has_section(changed)){
                a.fill(0);assert(w.put_section(changed,a.data()));graph.invalidate(changed);
                auto edited=graph.visible(w,center,radius,vertical,opaque,nullptr,1);
                for(auto p:oracle(w,center,radius,vertical))assert(has(edited,p));
                assert(w.erase_section(changed));graph.erase(changed);
                auto erased=graph.visible(w,center,radius,vertical,opaque,nullptr,1);
                for(auto p:oracle(w,center,radius,vertical))assert(has(erased,p));
                generate_bench_section(mode,changed,a);assert(w.put_section(changed,a.data()));graph.invalidate(changed);
            }
        }
        std::printf("%s route samples=3 candidates=%zu pvs=%zu oracle=%zu rebuilt=%zu unknown=%zu cold_total_ms=%.3f warm_total_ms=%.3f peak_work=%zu retained_est=%zu\n",bench_world_name(mode),candidates,visible,exact,rebuilds,unknown,cold,warm,working,retained);
    }
}
