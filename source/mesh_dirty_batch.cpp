#include "mesh_dirty_batch.hpp"
#include <array>
namespace mc {
namespace {
constexpr int directions[6][3]={{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
SectionPos offset(SectionPos p,unsigned f){return {p.x+directions[f][0],p.y+directions[f][1],p.z+directions[f][2]};}
}
bool MeshDirtyBatch::record(SectionPos p,const SectionPos* affected,size_t n){
    if(!World::valid_position(p)||!cap_)return false;
    size_t add=0;
    for(size_t i=0;i<n;++i)if(World::valid_position(affected[i]))add+=affected_.count(affected[i])==0;
    if(add>cap_-affected_.size()||(!changed_.count(p)&&changed_.size()>=cap_))return false;
    changed_.insert(p);
    for(size_t i=0;i<n;++i)if(World::valid_position(affected[i])){affected_.insert(affected[i]);++raw_;}
    return true;
}
bool MeshDirtyBatch::section(SectionPos p){
    if(!World::valid_position(p))return false;
    if(diagonal_){std::array<SectionPos,27> out{};size_t n=0;
        for(int y=-1;y<=1;++y)for(int z=-1;z<=1;++z)for(int x=-1;x<=1;++x)out[n++]={p.x+x,p.y+y,p.z+z};
        return record(p,out.data(),n);
    }
    std::array<SectionPos,7> out{};out[0]=p;
    for(unsigned f=0;f<6;++f)out[f+1]=offset(p,f);
    return record(p,out.data(),out.size());
}
bool MeshDirtyBatch::block(int32_t x,int32_t y,int32_t z){
    auto p=section_position(x,y,z);if(!World::valid_position(p))return false;
    if(diagonal_){
        const unsigned local[]={unsigned(x)&15u,unsigned(y)&15u,unsigned(z)&15u};
        const int lo[]={local[0]==0?-1:0,local[1]==0?-1:0,local[2]==0?-1:0};
        const int hi[]={local[0]==15?1:0,local[1]==15?1:0,local[2]==15?1:0};
        std::array<SectionPos,8> out{};size_t n=0;
        for(int dy=lo[1];dy<=hi[1];++dy)for(int dz=lo[2];dz<=hi[2];++dz)for(int dx=lo[0];dx<=hi[0];++dx)out[n++]={p.x+dx,p.y+dy,p.z+dz};
        return record(p,out.data(),n);
    }
    std::array<SectionPos,7> out{};size_t n=1;out[0]=p;
    const unsigned xyz[]={unsigned(x)&15u,unsigned(y)&15u,unsigned(z)&15u};
    for(unsigned axis=0;axis<3;++axis){
        if(xyz[axis]==0)out[n++]=offset(p,axis*2);
        if(xyz[axis]==15)out[n++]=offset(p,axis*2+1);
    }
    return record(p,out.data(),n);
}
}
