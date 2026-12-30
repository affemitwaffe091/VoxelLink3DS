#include "mesh_pass_bounds.hpp"
#include "bench_material.hpp"
#include "bench_worlds.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include <cstdlib>
using namespace mc;
static bool definitely_outside(const CompactMesh&m,SectionPos p,unsigned pass,const ViewCamera& c){
    // Independent per-vertex transform in camera coordinates (no AABB
    // envelope). For each culled pass require a common clipping plane.
    const double cy=std::cos(c.yaw),sy=std::sin(c.yaw),cp=std::cos(c.pitch),sp=std::sin(c.pitch);
    const double tv=std::tan(c.vertical_fov*.5),th=tv*c.aspect;
    std::array<double,6> maximum;maximum.fill(-std::numeric_limits<double>::infinity());
    const size_t start=pass?m.stats.opaque_vertices:0,end=pass?m.vertices.size():m.stats.opaque_vertices;
    for(size_t i=start;i<end;++i){const auto v=m.vertices[i];double scale=v.pad==1?1./16.:1.;
        double x=double(p.x)*16+v.x*scale-c.x,y=double(p.y)*16+v.y*scale-c.y,z=double(p.z)*16+v.z*scale-c.z;
        const double forward=x*sy*cp+y*sp-z*cy*cp,right=x*cy+z*sy,up=-x*sy*sp+y*cp+z*cy*sp;
        const double plane[6]={forward-c.near_z,c.far_z-forward,forward*th+right,forward*th-right,forward*tv+up,forward*tv-up};
        for(unsigned j=0;j<6;++j)maximum[j]=std::max(maximum[j],plane[j]);
    }
    for(double n:maximum)if(n<-1e-8)return true;
    return start==end;
}
int main(int argc,char**argv){
    unsigned radius=argc>1?unsigned(std::atoi(argv[1])):6;assert(radius==4||radius==6||radius==8);
    TextureAtlas atlas;assert(bench_atlas(atlas));std::array<BlockState,SECTION_VOLUME> data{};
    size_t overall_base=0,overall_saved=0,base_draw=0,saved_draw=0;
    for(unsigned scene=0;scene<unsigned(BenchWorld::count);++scene){
        auto kind=BenchWorld(scene);World w(24u*1024u*1024u,16384);
        for(auto p:bench_positions(radius+1)){generate_bench_section(kind,p,data);assert(w.put_section(p,data.data()));}
        std::array<ViewCamera,6> cams;std::array<SectionFrustum,6> fr;
        for(unsigned i=0;i<6;++i){auto c=bench_camera(kind,double(i)*6.);
            constexpr double deg=3.14159265358979323846/180.;
            cams[i]={c.x,c.y+1.62,c.z,double(c.yaw)*deg+3.14159265358979323846,-double(c.pitch)*deg,65*deg,400./240.,.1,std::max(96.,16.*(radius+1)*1.414214+16.)};
            assert(fr[i].initialize(cams[i]));}
        size_t vertices=0,draws=0,removed=0,removed_draws=0,actual_meshes=0;
        for(const auto& row:w.sections()){
            auto p=row.first;
            auto m=build_compact_mesh(capture_section_mesh(w,p),atlas,48000,bench_style,nullptr,nullptr,nullptr,0,bench_geometry,nullptr,bench_alpha,nullptr);
            assert(m.stats.complete);
            if(m.vertices.empty())continue;
            ++actual_meshes;auto b=compute_mesh_pass_bounds(m);
            for(unsigned pass=0;pass<2;++pass){
                size_t count=pass?m.vertices.size()-m.stats.opaque_vertices:m.stats.opaque_vertices;
                assert(b[pass].known&&b[pass].empty==(count==0));if(!count)continue;
                for(unsigned i=0;i<6;++i){
                    auto c=section_position(int32_t(std::floor(cams[i].x)),int32_t(std::floor(cams[i].y-1.62)),int32_t(std::floor(cams[i].z)));
                    if(std::abs(p.x-c.x)>int(radius)||std::abs(p.y-c.y)>3||std::abs(p.z-c.z)>int(radius))continue;
                    const bool old=fr[i].visible(p),tight=mesh_pass_visible(fr[i],p,b[pass]);
                    if(!tight)assert(definitely_outside(m,p,pass,cams[i]));
                    // Generated models stay within section; no baseline-cull
                    // geometry newly visible under tighter bounds.
                    assert(!tight||old);
                    if(old){vertices+=count;++draws;if(!tight){removed+=count;++removed_draws;}}
                }
            }
        }
        overall_base+=vertices;overall_saved+=removed;base_draw+=draws;saved_draw+=removed_draws;
        std::printf("%s r%u meshes=%zu source_vertices=%zu culled=%zu draws=%zu removed_draws=%zu\n",bench_world_name(kind),radius,actual_meshes,vertices,removed,draws,removed_draws);
    }
    CompactMesh unknown;unknown.vertices.resize(6);unknown.stats.opaque_vertices=6;unknown.vertices[0].pad=7;
    auto bounds=compute_mesh_pass_bounds(unknown);assert(!bounds[0].known&&bounds[1].empty);
    SectionFrustum fr;assert(mesh_pass_visible(fr,{0,0,0},bounds[0])&&!mesh_pass_visible(fr,{0,0,0},bounds[1]));
    std::printf("r%u total actual source vertices=%zu removed=%zu %.3f%%, draws=%zu removed=%zu %.3f%%, per-vertex plane oracle PASS\n",
       radius,overall_base,overall_saved,100.*overall_saved/overall_base,base_draw,saved_draw,100.*saved_draw/base_draw);
}
