#include "section_connectivity.hpp"
#include <algorithm>
#include <limits>
namespace mc {
namespace {
constexpr int directions[6][3]={{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
constexpr uint8_t all_faces=63;
struct OpenContext{OpaqueFullCube opaque;void* context;};
bool is_open(BlockState state,void* raw){auto& c=*static_cast<OpenContext*>(raw);return !c.opaque||!c.opaque(state,c.context);}
}
SectionConnectivity::Links SectionConnectivity::build(const Section& section,OpaqueFullCube opaque,void* context,size_t& inspected){
    Links links{};
    if(!opaque){links.through.fill(all_faces);return links;}
    if(section.all_palette_states(opaque,context))return links;
    OpenContext test{opaque,context};
    if(section.all_palette_states(is_open,&test)){links.through.fill(all_faces);return links;}
    marks_.resize(SECTION_VOLUME);flood_.resize(SECTION_VOLUME);inspected+=SECTION_VOLUME;
    for(size_t i=0;i<SECTION_VOLUME;++i)marks_[i]=opaque(section.at(i),context)?1:0;
    for(unsigned i=0;i<SECTION_VOLUME;++i){
        if(marks_[i])continue;
        size_t read=0,write=0;uint8_t faces=0;
        flood_[write++]=uint16_t(i);marks_[i]=1;
        while(read<write){
            unsigned index=flood_[read++],x=index&15,y=index>>8,z=(index>>4)&15;
            for(unsigned f=0;f<6;++f){
                int nx=int(x)+directions[f][0],ny=int(y)+directions[f][1],nz=int(z)+directions[f][2];
                if(nx<0||nx>15||ny<0||ny>15||nz<0||nz>15){faces|=uint8_t(1u<<f);continue;}
                auto n=section_index(unsigned(nx),unsigned(ny),unsigned(nz));
                if(!marks_[n]){marks_[n]=1;flood_[write++]=uint16_t(n);}
            }
        }
        for(unsigned f=0;f<6;++f)if(faces&(1u<<f))links.through[f]|=faces;
    }
    return links;
}
ConnectivityResult SectionConnectivity::visible(const World&w,SectionPos center,unsigned radius,unsigned vertical,OpaqueFullCube opaque,void* context,size_t budget){
    ConnectivityResult result{};
    if(radius>8||vertical>24||!World::valid_position(center))return result;
    if(opaque!=opaque_||context!=context_){clear();opaque_=opaque;context_=context;}
    if(!region_valid_||center.x!=last_center_.x||center.y!=last_center_.y||center.z!=last_center_.z||
       radius!=last_radius_||vertical!=last_vertical_){
        // Keep only current requested rectangular region, so repeated streaming
        // does not occupy cache with distant retired geometry.
        for(auto it=cache_.begin();it!=cache_.end();){
            const auto p=it->first;
            if(p.x<center.x-int(radius)||p.x>center.x+int(radius)||p.z<center.z-int(radius)||p.z>center.z+int(radius)||
               p.y<center.y-int(vertical)||p.y>center.y+int(vertical))it=cache_.erase(it);else ++it;
        }
        region_valid_=true;last_center_=center;last_radius_=radius;last_vertical_=vertical;
    }
    const int nx=int(radius*2+1),ny=int(vertical*2+1),nz=nx;
    const size_t count=size_t(nx)*ny*nz;
    auto index=[&](int x,int y,int z){return size_t((y*nz+z)*nx+x);};
    auto pos=[&](size_t i){return SectionPos{center.x-int(radius)+int(i%nx),center.y-int(vertical)+int(i/(nx*nz)),center.z-int(radius)+int((i/nx)%nz)};};
    struct Cell{uint8_t in=0,out=0;bool loaded=false,prepared=false;Links links{};};
    std::vector<Cell> cells(count);
    for(size_t i=0;i<count;++i){cells[i].loaded=w.has_section(pos(i));result.loaded_candidates+=cells[i].loaded;}
    struct Step{uint16_t id;uint8_t face;};
    std::vector<Step> work;work.reserve(count);
    const auto root=index(int(radius),int(vertical),int(radius));
    cells[root].in=all_faces;work.push_back({uint16_t(root),6});
    for(size_t head=0;head<work.size();++head){
        const auto step=work[head];const auto i=size_t(step.id);auto& cell=cells[i];
        if(!cell.prepared){
            cell.prepared=true;
            const auto p=pos(i);
            if(i==root||!cell.loaded){cell.links.through.fill(all_faces);}
            else {
                const auto found=cache_.find(p);
                if(found!=cache_.end())cell.links=found->second;
                else if(budget&&cache_.size()<max_cached_){
                    --budget;++result.rebuilt;
                    cell.links=build(*w.section(p),opaque,context,result.visited_voxels);
                    cache_.emplace(p,cell.links);
                }else{++result.unknown;cell.links.through.fill(all_faces);}
            }
        }
        uint8_t out=step.face==6?all_faces:cell.links.through[step.face];
        out&=uint8_t(~cell.out);cell.out|=out;
        const int x=int(i%nx),z=int((i/nx)%nz),y=int(i/(nx*nz));
        for(unsigned f=0;f<6;++f)if(out&(1u<<f)){
            int a=x+directions[f][0],b=y+directions[f][1],c=z+directions[f][2];
            if(a<0||a>=nx||b<0||b>=ny||c<0||c>=nz)continue;
            const auto j=index(a,b,c);const uint8_t entry=uint8_t(f^1),mask=uint8_t(1u<<entry);
            if(cells[j].in&mask)continue;
            cells[j].in|=mask;work.push_back({uint16_t(j),entry});
        }
    }
    for(size_t i=0;i<count;++i)if(cells[i].loaded&&cells[i].in)result.sections.push_back(pos(i));
    std::sort(result.sections.begin(),result.sections.end());
    result.culled=result.loaded_candidates-result.sections.size();
    result.working_bytes=cells.capacity()*sizeof(Cell)+work.capacity()*sizeof(Step)+result.sections.capacity()*sizeof(SectionPos);
    // Map node overhead is an estimate, unlike exact vector capacities.
    result.retained_bytes_estimate=cache_.size()*(sizeof(SectionPos)+sizeof(Links)+64)+
        marks_.capacity()*sizeof(uint8_t)+flood_.capacity()*sizeof(uint16_t);
    return result;
}
}
