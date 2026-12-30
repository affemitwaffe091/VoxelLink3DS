#include "mesh_work_priority.hpp"
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <tuple>
using namespace mc;
static bool same(SectionPos a,SectionPos b){return !(a<b)&&!(b<a);}
static bool inside(SectionPos p,MeshWorkRegion r){return p.x>=r.min.x&&p.x<=r.max.x&&p.y>=r.min.y&&p.y<=r.max.y&&p.z>=r.min.z&&p.z<=r.max.z;}
int main(){
    using Clock=std::chrono::steady_clock;
    for(int radius:{4,6,8}){
        std::set<SectionPos> dirty;
        for(int x=-8;x<=8;++x)for(int z=-8;z<=8;++z)for(int y=-4;y<20;++y)dirty.insert({x,y,z});
        size_t examined=0,eligible=0,baseline=0;double indexed_ms=0,scan_ms=0;
        for(int i=0;i<60;++i){
            const int cx=i%3-1,cz=i%5-2,cy=4;
            ViewCamera cam;cam.x=cx*16+8.;cam.y=cy*16+5.;cam.z=cz*16+8.;cam.yaw=i*.13;cam.far_z=16.*(radius+2);
            MeshWorkRegion r{{cx-radius,cy-3,cz-radius},{cx+radius,cy+3,cz+radius}};
            auto start=Clock::now();auto got=choose_mesh_work(dirty,r,cam,{true,false,nullptr});
            indexed_ms+=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            SectionFrustum fr;fr.initialize(cam);auto expected=dirty.end();double best=1e30;size_t count=0;
            start=Clock::now();
            for(auto it=dirty.begin();it!=dirty.end();++it){++baseline;if(!inside(*it,r))continue;++count;
                const double score=section_distance_squared(*it,cam)+(fr.visible(*it)?0.:1e12);
                if(score<best){best=score;expected=it;}}
            scan_ms+=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            assert(got.selected!=dirty.end()&&expected!=dirty.end()&&same(*got.selected,*expected));
            assert(got.eligible==count);examined+=got.visited;eligible+=got.eligible;
        }
        // Drain all eligible work with new ordering, leave out-of-region exactly.
        MeshWorkRegion r{{-radius,1,-radius},{radius,7,radius}};
        ViewCamera cam;cam.y=64;ViewCamera predicted=cam;predicted.z=32;predicted.yaw=1.5;
        size_t expected=0,drained=0;for(auto p:dirty)expected+=inside(p,r);
        for(;;){auto next=choose_mesh_work(dirty,r,cam,{true,true,&predicted});if(next.selected==dirty.end())break;
            assert(inside(*next.selected,r));dirty.erase(next.selected);++drained;}
        assert(drained==expected);for(auto p:dirty)assert(!inside(p,r));
        std::printf("radius%d: exact legacy selection 60/60, visited=%zu of baseline=%zu eligible=%zu drain=%zu indexed_ms=%.3f scan_ms=%.3f\n",radius,examined,baseline,eligible,drained,indexed_ms,scan_ms);
    }
}
