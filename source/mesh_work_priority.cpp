#include "mesh_work_priority.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <tuple>
namespace mc {
MeshWorkSelection choose_mesh_work(const std::set<SectionPos>& dirty,const MeshWorkRegion& region,
                                    const ViewCamera& camera,const MeshWorkPolicy& policy){
    MeshWorkSelection result{dirty.end()};
    const auto lo=region.min,hi=region.max;
    if(lo.x>hi.x||lo.y>hi.y||lo.z>hi.z||!World::valid_position(lo)||!World::valid_position(hi)||
       int64_t(hi.x)-lo.x>32||int64_t(hi.y)-lo.y>64||int64_t(hi.z)-lo.z>32)return result;
    SectionFrustum frustum,preview;frustum.initialize(camera);
    if(policy.predicted)preview.initialize(*policy.predicted);
    auto rank=[&](SectionPos p){
        const auto d=section_distance_squared(p,camera);
        const bool near=policy.near_first&&d<=32.*32.;
        const bool current=!policy.prefer_visible||frustum.visible(p);
        const bool future=policy.predicted&&preview.visible(p);
        // Current near geometry first, then current view, then predicted view,
        // then remaining fixed region. Legacy policy ranks exactly view/distance.
        const unsigned tier=near?0u:current?1u:future?2u:3u;
        return std::tuple<unsigned,double,SectionPos>{tier,d,p};
    };
    auto best_rank=std::tuple<unsigned,double,SectionPos>{std::numeric_limits<unsigned>::max(),0.,lo};
    // SectionPos sorts X,Y,Z. Starting at each X and first Y avoids far
    // vertical sections; per row lower_bound skips excluded Z tails.
    for(int32_t x=lo.x;x<=hi.x;++x){
        auto it=dirty.lower_bound({x,lo.y,lo.z});
        while(it!=dirty.end()&&it->x==x&&it->y<=hi.y){
            ++result.visited;
            if(it->z<lo.z){it=dirty.lower_bound({x,it->y,lo.z});continue;}
            if(it->z>hi.z){it=dirty.lower_bound({x,it->y+1,lo.z});continue;}
            ++result.eligible;
            auto score=rank(*it);
            if(result.selected==dirty.end()||score<best_rank){result.selected=it;best_rank=score;}
            ++it;
        }
    }
    return result;
}
}
