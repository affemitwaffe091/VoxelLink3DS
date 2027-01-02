#include "section_lighting.hpp"
#include <algorithm>
namespace mc {
size_t WorldLighting::charge(const Record& r){return sizeof(Record)+64u+r.sky.bytes.capacity()+r.block.bytes.capacity()+r.biomes.bytes()-sizeof(SectionBiomes);}
int WorldLighting::value(const Plane& p,size_t index){
    if(p.bytes.empty())return p.uniform;
    return (p.bytes[index/2]>>((index&1)*4))&15;
}
bool WorldLighting::apply_column(int32_t x,int32_t z,int32_t base_y,const std::vector<SectionLightPatch>& patch,std::vector<SectionPos>& changed){
    if(patch.empty()||patch.size()>66||!World::valid_position({x,base_y,z})||
       !World::valid_position({x,base_y+int32_t(patch.size()-1),z}))return false;
    auto valid=[](const LightPlanePatch& p){return (p.kind==LightKind::absent||p.kind==LightKind::zero)?p.bytes.empty():
         p.kind==LightKind::data&&p.bytes.size()==light_nibbles;};
    for(const auto& p:patch)if(!valid(p.sky)||!valid(p.block))return false;
    std::vector<std::pair<SectionPos,Record>> staged;staged.reserve(patch.size());
    size_t new_bytes=bytes_,new_count=records_.size();
    auto apply=[](Plane& plane,const LightPlanePatch& p){
        if(p.kind==LightKind::absent)return false;
        int8_t uniform=0;std::vector<uint8_t> bytes;
        if(p.kind==LightKind::data){
            uint8_t sample=p.bytes[0];
            if((sample&15)==(sample>>4)&&std::all_of(p.bytes.begin(),p.bytes.end(),[sample](uint8_t b){return b==sample;}))
                uniform=int8_t(sample&15);
            else {uniform=-1;bytes=p.bytes;}
        }
        if(plane.uniform==uniform&&plane.bytes==bytes)return false;
        plane.uniform=uniform;plane.bytes.swap(bytes);return true;
    };
    for(size_t i=0;i<patch.size();++i){
        SectionPos pos{x,base_y+int32_t(i),z};const auto& p=patch[i];
        if(p.sky.kind==LightKind::absent&&p.block.kind==LightKind::absent)continue;
        auto found=records_.find(pos);Record next=found==records_.end()?Record{}:found->second;
        bool a=apply(next.sky,p.sky),b=apply(next.block,p.block);
        if(!a&&!b)continue;
        if(found==records_.end())++new_count;else new_bytes-=charge(found->second);
        const size_t cost=charge(next);
        if(cost>budget_||new_bytes>budget_-cost||new_count>max_sections_)return false;
        new_bytes+=cost;staged.emplace_back(pos,std::move(next));
    }
    std::vector<SectionPos> result;result.reserve(staged.size());
    for(auto& row:staged){result.push_back(row.first);records_.insert_or_assign(row.first,std::move(row.second));}
    bytes_=new_bytes;changed.swap(result);return true;
}
bool WorldLighting::set_biomes(SectionPos pos,const SectionBiomes& values,bool& changed){
    if(!World::valid_position(pos))return false;
    auto found=records_.find(pos);
    if(found!=records_.end()&&found->second.has_biome&&found->second.biomes.same_values(values)){
        changed=false;return true;
    }
    // Stage exact compact copy and charge actual allocated capacity before replacing.
    Record next=found!=records_.end()?found->second:Record{};
    next.has_biome=true;next.biomes=values;
    size_t cost=charge(next),prior=found!=records_.end()?charge(found->second):0;
    if(cost>budget_||bytes_-prior>budget_-cost||(found==records_.end()&&records_.size()>=max_sections_))return false;
    records_.insert_or_assign(pos,std::move(next));bytes_=bytes_-prior+cost;changed=true;return true;
}
bool WorldLighting::erase_biomes(SectionPos pos){
    auto found=records_.find(pos);if(found==records_.end()||!found->second.has_biome)return false;
    auto& r=found->second;bytes_-=charge(r);r.has_biome=false;r.biomes=SectionBiomes{};
    if(r.sky.uniform<0&&r.sky.bytes.empty()&&r.block.uniform<0&&r.block.bytes.empty())records_.erase(found);
    else bytes_+=charge(r);
    return true;
}
uint16_t WorldLighting::sample(int32_t x,int32_t y,int32_t z)const{
    const auto pos=section_position(x,y,z);
    auto rec=records_.find(pos);if(rec==records_.end())return 0;
    auto i=section_index(unsigned(x)&15,unsigned(y)&15,unsigned(z)&15);
    int sky=value(rec->second.sky,i),block=value(rec->second.block,i);
    return (sky>=0?uint16_t(sky|256):0)|(block>=0?uint16_t((block<<4)|512):0);
}
bool WorldLighting::biome(SectionPos pos,unsigned x,unsigned y,unsigned z,uint32_t& id)const{
    if(x>=16||y>=16||z>=16)return false;
    auto it=records_.find(pos);if(it==records_.end()||!it->second.has_biome)return false;
    id=it->second.biomes.get(x,y,z);return true;
}
SectionLightSnapshot WorldLighting::snapshot(SectionPos pos)const{
    SectionLightSnapshot out;out.pos=pos;if(!World::valid_position(pos))return out;
    const Record* neighbors[3][3][3]={};bool any=false;
    for(int y=-1;y<=1;++y)for(int z=-1;z<=1;++z)for(int x=-1;x<=1;++x){
        auto it=records_.find({pos.x+x,pos.y+y,pos.z+z});
        if(it!=records_.end()){neighbors[y+1][z+1][x+1]=&it->second;
            any=any||it->second.sky.uniform>=0||!it->second.sky.bytes.empty()||it->second.block.uniform>=0||!it->second.block.bytes.empty();}
    }
    if(auto center=neighbors[1][1][1];center&&center->has_biome){out.biomes=center->biomes;out.has_biomes=true;}
    if(!any)return out;
    out.cells.resize(18u*18u*18u);
    for(int y=-1;y<=16;++y)for(int z=-1;z<=16;++z)for(int x=-1;x<=16;++x){
        auto d=[](int n){return n<0?0:n>=16?2:1;};
        auto rec=neighbors[d(y)][d(z)][d(x)];if(!rec)continue;
        auto i=section_index(unsigned(x)&15,unsigned(y)&15,unsigned(z)&15);
        int sky=value(rec->sky,i),block=value(rec->block,i);
        uint16_t cell=(sky>=0?uint16_t(sky|256):0)|(block>=0?uint16_t((block<<4)|512):0);
        out.cells[((y+1)*18+z+1)*18+x+1]=cell;
    }
    return out;
}
bool WorldLighting::invalidate_block_light(int32_t x,int32_t y,int32_t z,unsigned radius,std::vector<SectionPos>& changed){
    if(radius==0||radius>15||!World::valid_position(section_position(x,y,z)))return false;
    const auto lo=section_position(x-int32_t(radius),y-int32_t(radius),z-int32_t(radius));
    const auto hi=section_position(x+int32_t(radius),y+int32_t(radius),z+int32_t(radius));
    auto distance=[](int32_t n,int32_t s){int32_t a=s*16,b=a+15;return n<a?a-n:n>b?n-b:0;};
    std::vector<SectionPos> result;result.reserve(27);
    for(int32_t sx=lo.x;sx<=hi.x;++sx)for(int32_t sy=lo.y;sy<=hi.y;++sy)for(int32_t sz=lo.z;sz<=hi.z;++sz){
        if(unsigned(distance(x,sx)+distance(y,sy)+distance(z,sz))>radius)continue;
        const SectionPos pos{sx,sy,sz};
        auto it=records_.find(pos);if(it==records_.end())continue;
        auto& r=it->second;
        if(r.block.uniform<0&&r.block.bytes.empty())continue;
        bytes_-=charge(r);r.block=Plane{};
        if(!r.has_biome&&r.sky.uniform<0&&r.sky.bytes.empty())records_.erase(it);
        else bytes_+=charge(r);
        result.push_back(pos);
    }
    changed.swap(result);return true;
}
void WorldLighting::erase_column(int32_t x,int32_t z,std::vector<SectionPos>* invalidated){
    auto it=records_.lower_bound({x,-1875000,-1875000});
    while(it!=records_.end()&&it->first.x==x){
        if(it->first.z==z){if(invalidated)invalidated->push_back(it->first);bytes_-=charge(it->second);it=records_.erase(it);}else ++it;
    }
}
static uint16_t face_light_cell(const SectionLightSnapshot& s,int x,int y,int z,int axis,int dir){
    if(!s.valid()||x<0||x>=16||y<0||y>=16||z<0||z>=16||axis<0||axis>2||(dir!=1&&dir!=-1))return 0;
    if(axis==0)x+=dir;else if(axis==1)y+=dir;else z+=dir;
    return s.cells[((y+1)*18+z+1)*18+x+1];
}
uint16_t face_sky_loss(const SectionLightSnapshot& s,int x,int y,int z,int axis,int dir){
    const auto cell=face_light_cell(s,x,y,z,axis,dir);
    if((cell&768)!=768)return 0;
    const unsigned sky=cell&15,block=(cell>>4)&15;
    if(sky<=block)return 0;
    // Existing exact daytime curve .1 + .9*level/15 = (5+3*level)/50.
    // Quantized fraction permits a uniform day/night change on GPU without
    // touching worker geometry or reducing actual block illumination.
    const unsigned denom=5+3*sky;
    return uint16_t((256u*3*(sky-block)+denom/2)/denom);
}
float face_light(const SectionLightSnapshot& s,int x,int y,int z,int axis,int dir){
    if(!s.valid()||x<0||x>=16||y<0||y>=16||z<0||z>=16||axis<0||axis>2||(dir!=1&&dir!=-1))return 1.f;
    if(axis==0)x+=dir;else if(axis==1)y+=dir;else z+=dir;
    uint16_t cell=s.cells[((y+1)*18+z+1)*18+x+1];
    if((cell&768)!=768)return 1.f;
    // Explicit simple daylight curve, not vanilla AO/time-of-day shader.
    return .1f+.9f*float(std::max<unsigned>(cell&15,(cell>>4)&15))/15.f;
}
}
