#include "visibility.hpp"
#include <algorithm>
#include <cmath>

namespace mc {
bool SectionFrustum::initialize(const ViewCamera& c) noexcept {
    valid_=false;
    if(!std::isfinite(c.x)||!std::isfinite(c.y)||!std::isfinite(c.z)||
       !std::isfinite(c.yaw)||!std::isfinite(c.pitch)||!std::isfinite(c.vertical_fov)||
       !std::isfinite(c.aspect)||!std::isfinite(c.near_z)||!std::isfinite(c.far_z)||
       c.vertical_fov<=.001||c.vertical_fov>=3.13||c.aspect<=0||c.near_z<=0||c.far_z<=c.near_z)
        return false;
    x_=c.x;y_=c.y;z_=c.z;
    const auto cy=std::cos(c.yaw),sy=std::sin(c.yaw),cp=std::cos(c.pitch),sp=std::sin(c.pitch);
    const double f[3]={sy*cp,sp,-cy*cp},r[3]={cy,0,sy},u[3]={-sy*sp,cp,cy*sp};
    const double tv=std::tan(c.vertical_fov*.5),th=tv*c.aspect;
    if(!std::isfinite(th)) return false;
    planes_[0]={f[0],f[1],f[2],-c.near_z};
    planes_[1]={-f[0],-f[1],-f[2],c.far_z};
    planes_[2]={th*f[0]+r[0],th*f[1]+r[1],th*f[2]+r[2],0};
    planes_[3]={th*f[0]-r[0],th*f[1]-r[1],th*f[2]-r[2],0};
    planes_[4]={tv*f[0]+u[0],tv*f[1]+u[1],tv*f[2]+u[2],0};
    planes_[5]={tv*f[0]-u[0],tv*f[1]-u[1],tv*f[2]-u[2],0};
    valid_=true;return true;
}
bool SectionFrustum::visible(SectionPos pos) const noexcept {
    if(!valid_) return true;
    const double x=double(pos.x)*16+8-x_,y=double(pos.y)*16+8-y_,z=double(pos.z)*16+8-z_;
    for(auto p:planes_){
        // Maximal dot product over this AABB's vertices. Planes do not need
        // normalization because the radius is in corresponding plane units.
        const auto radius=8*(std::abs(p.x)+std::abs(p.y)+std::abs(p.z));
        if(p.x*x+p.y*y+p.z*z+p.d+radius < -1e-8*(1+radius)) return false;
    }
    return true;
}
bool SectionFrustum::visible_local_box(SectionPos pos,const std::array<double,3>& lo,const std::array<double,3>& hi)const noexcept{
    if(!valid_)return true;
    for(unsigned i=0;i<3;++i)if(!std::isfinite(lo[i])||!std::isfinite(hi[i])||lo[i]>hi[i])return true;
    const double x=double(pos.x)*16+(lo[0]+hi[0])*.5-x_;
    const double y=double(pos.y)*16+(lo[1]+hi[1])*.5-y_;
    const double z=double(pos.z)*16+(lo[2]+hi[2])*.5-z_;
    for(auto p:planes_){
        const double radius=.5*((hi[0]-lo[0])*std::abs(p.x)+(hi[1]-lo[1])*std::abs(p.y)+(hi[2]-lo[2])*std::abs(p.z));
        if(p.x*x+p.y*y+p.z*z+p.d+radius < -1e-8*(1+radius))return false;
    }
    return true;
}
double section_distance_squared(SectionPos pos,const ViewCamera& c) noexcept {
    double x=double(pos.x)*16+8-c.x,y=double(pos.y)*16+8-c.y,z=double(pos.z)*16+8-c.z;
    return x*x+y*y+z*z;
}
void sort_section_positions(std::vector<SectionPos>& sections,const ViewCamera& c,bool far_to_near) {
    std::sort(sections.begin(),sections.end(),[&](SectionPos a,SectionPos b){
        double da=section_distance_squared(a,c),db=section_distance_squared(b,c);
        if(!std::isfinite(da)||!std::isfinite(db)){
            if(std::isfinite(da)!=std::isfinite(db)) return std::isfinite(da);
            return a<b;
        }
        if(da==db) return a<b;
        return far_to_near?da>db:da<db;
    });
}
}
