#include "mesh_pass_bounds.hpp"
#include <algorithm>
namespace mc {
std::array<MeshPassBounds,2> compute_mesh_pass_bounds(const CompactMesh& mesh){
    std::array<MeshPassBounds,2> result{};
    if(!mesh.stats.complete||mesh.stats.opaque_vertices>mesh.vertices.size()||
       mesh.vertices.size()%6||mesh.stats.opaque_vertices%6)return result;
    for(unsigned pass=0;pass<2;++pass){
        auto& b=result[pass];
        const size_t start=pass?mesh.stats.opaque_vertices:0,end=pass?mesh.vertices.size():mesh.stats.opaque_vertices;
        b.known=true;b.empty=start==end;
        for(size_t i=start;i<end;++i){
            const auto v=mesh.vertices[i];if(!compact_pad_valid(v)||compact_units(v)>1){b.known=false;break;}
            const int32_t scale=compact_units(v)?1:16;
            const std::array<int32_t,3> p{int32_t(v.x)*scale,int32_t(v.y)*scale,int32_t(v.z)*scale};
            if(i==start)b.min=b.max=p;
            else for(unsigned axis=0;axis<3;++axis){b.min[axis]=std::min(b.min[axis],p[axis]);b.max[axis]=std::max(b.max[axis],p[axis]);}
        }
    }
    return result;
}
bool mesh_pass_visible(const SectionFrustum& fr,SectionPos p,const MeshPassBounds& b)noexcept{
    if(!b.known)return true;
    if(b.empty)return false;
    return fr.visible_local_box(p,{b.min[0]/16.,b.min[1]/16.,b.min[2]/16.},
                                  {b.max[0]/16.,b.max[1]/16.,b.max[2]/16.});
}
}
