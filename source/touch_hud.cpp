#include "touch_hud.hpp"
#include <cmath>
#include <algorithm>
#include "actor_scale.hpp"

namespace mc {
CameraOffset follow_camera(Perspective view,Vec3 eye,Vec3 forward,const WorldQuery& world,double player_scale){
    if(view==Perspective::first||!world.block||!valid_actor_scale779(player_scale))return {};
    const double forward_len=std::sqrt(forward.x*forward.x+forward.y*forward.y+forward.z*forward.z);
    if(!std::isfinite(forward_len)||forward_len<.01)return {};
    forward={forward.x/forward_len,forward.y/forward_len,forward.z/forward_len};
    const bool front=view==Perspective::front;
    const double sign=front?1.:-1.;
    // Sweep a box around the eye-to-camera segment. Treat unloaded cells
    // conservatively, but honor verified fractional collision shapes. Search
    // the cell below too, because fences/walls may extend above their cell.
    Vec3 offset{};
    const double length=3.5*player_scale;
    const double extent=.2*std::clamp(player_scale,.25,1.);
    // Preserve the verified normal sweep. At larger observed scale use
    // <=.25-block steps (overlapping 0.4-block camera collision volume);
    // at tiny scale still sample the actual endpoint.
    const unsigned steps=std::max(1u,unsigned(std::ceil(length/std::min(player_scale>2?.25:.125,extent))));
    for(unsigned i=1;i<=steps;i++){
        const double t=sign*length*i/steps;
        Vec3 next{forward.x*t,forward.y*t,forward.z*t};
        const double x=eye.x+next.x,y=eye.y+next.y,z=eye.z+next.z;
        if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||
           std::abs(x)>1e8||std::abs(y)>1e8||std::abs(z)>1e8)return {};
        bool blocked=false;
        for(int a=int(std::floor(x-extent));!blocked&&a<=int(std::floor(x+extent));++a)
            for(int b=int(std::floor(y-extent))-1;!blocked&&b<=int(std::floor(y+extent));++b)
                for(int c=int(std::floor(z-extent));!blocked&&c<=int(std::floor(z+extent));++c){
                    auto cell=world.block(world.context,a,b,c);
                    if(cell.loaded&&!cell.solid)continue;
                    Box boxes[16];size_t n=1;boxes[0]=Box{};
                    if(cell.loaded&&world.shapes){
                        n=world.shapes(world.context,cell.state,boxes,16);
                        auto valid=[](const Box& q){
                            return std::isfinite(q.min_x)&&std::isfinite(q.min_y)&&std::isfinite(q.min_z)&&
                                std::isfinite(q.max_x)&&std::isfinite(q.max_y)&&std::isfinite(q.max_z)&&
                                q.min_x>=0&&q.min_y>=0&&q.min_z>=0&&q.max_x<=1&&q.max_y<=2&&q.max_z<=1&&
                                q.min_x<q.max_x&&q.min_y<q.max_y&&q.min_z<q.max_z;
                        };
                        if(n>16){n=1;boxes[0]=Box{};}
                        for(size_t j=0;j<n;++j)if(!valid(boxes[j])){n=1;boxes[0]=Box{};break;}
                    }
                    for(size_t j=0;j<n&&!blocked;++j){
                        const auto& q=boxes[j];
                        blocked=x+extent>=a+q.min_x&&x-extent<=a+q.max_x&&
                            y+extent>=b+q.min_y&&y-extent<=b+q.max_y&&
                            z+extent>=c+q.min_z&&z-extent<=c+q.max_z;
                    }
                }
        if(blocked)break;
        offset=next;
    }
    if(offset.x*offset.x+offset.y*offset.y+offset.z*offset.z<.81*player_scale*player_scale)return {};
    return {offset,front};
}
}
