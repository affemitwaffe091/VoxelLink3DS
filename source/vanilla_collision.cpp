#include "vanilla_collision.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
namespace mc {
namespace {
uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}
float fp(const uint8_t*p){uint32_t n=be32(p);float f;std::memcpy(&f,&n,4);return f;}
uint16_t be16(const uint8_t*p){return uint16_t(uint16_t(p[0])<<8)|p[1];}
}
bool VanillaCollision::load(const uint8_t*p,size_t size,uint32_t proto,const std::array<uint8_t,32>&digest){
    constexpr size_t header=44,max_rows=65536,max_size=8*1024*1024;
    if(!p||size<header||size>max_size||std::memcmp(p,"VCS1",4)||!proto||be32(p+4)!=proto||
       std::all_of(digest.begin(),digest.end(),[](uint8_t x){return x==0;})||std::memcmp(p+12,digest.data(),digest.size()))return false;
    size_t count=be32(p+8);if(!count||count>max_rows)return false;
    std::vector<Row> rows;std::vector<Packed> boxes;rows.reserve(count);size_t pos=header;
    for(size_t i=0;i<count;++i){
        if(size-pos<16)return false;
        auto d=p+pos;pos+=16;
        Row r{be32(d),uint32_t(boxes.size()),fp(d+4),fp(d+8),d[13],d[14],d[12]};
        if(r.state>0x7fffffffu||(i&&r.state<=rows.back().state)||!std::isfinite(r.friction)||r.friction<.1f||r.friction>1.f||
           !std::isfinite(r.water)||r.water<0||r.water>1||r.climb>1||r.coll>16||r.select>16||d[15])return false;
        size_t n=size_t(r.coll)+r.select;
        if(n>(size-pos)/12)return false;
        for(size_t j=0;j<n;++j){Packed box{};for(size_t k=0;k<6;++k)box.v[k]=be16(p+pos+k*2);pos+=12;
            const auto*v=box.v;
            if(v[0]>=v[3]||v[1]>=v[4]||v[2]>=v[5]||v[3]>4096||v[4]>8192||v[5]>4096)return false;
            boxes.push_back(box);
        }
        rows.push_back(r);
    }
    if(pos!=size)return false;
    rows_.swap(rows);boxes_.swap(boxes);return true;
}
const VanillaCollision::Row* VanillaCollision::find(uint32_t id)const{
    auto i=std::lower_bound(rows_.begin(),rows_.end(),id,[](const Row&r,uint32_t state){return r.state<state;});
    return i!=rows_.end()&&i->state==id?&*i:nullptr;
}
BlockCell VanillaCollision::classify(uint32_t state,bool loaded)const{
    if(!loaded)return {state,false,false,false};
    auto r=find(state);if(!r)return {state,true,true,false};
    return {state,true,r->coll!=0,r->select!=0,r->water,r->friction,r->climb!=0};
}
size_t VanillaCollision::decode(size_t first,size_t n,Box*out,size_t cap)const{
    if(n>cap||(!out&&n))return n;
    for(size_t i=0;i<n;++i){const auto*v=boxes_[first+i].v;out[i]={
        double(v[0])/4096,double(v[1])/4096,double(v[2])/4096,double(v[3])/4096,double(v[4])/4096,double(v[5])/4096};}
    return n;
}
size_t VanillaCollision::collision(uint32_t state,Box*out,size_t cap)const{
    auto r=find(state);if(!r){if(out&&cap)out[0]=Box{};return 1;}
    return decode(r->start,r->coll,out,cap);
}
size_t VanillaCollision::selection(uint32_t state,Box*out,size_t cap)const{
    auto r=find(state);if(!r)return 0;
    return decode(r->start+r->coll,r->select,out,cap);
}
}
