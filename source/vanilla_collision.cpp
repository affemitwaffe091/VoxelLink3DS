#include "vanilla_collision.hpp"
#include "context_collision.hpp"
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
    if(!p||size<header||size>max_size||!proto||be32(p+4)!=proto||
       std::all_of(digest.begin(),digest.end(),[](uint8_t x){return x==0;})||std::memcmp(p+12,digest.data(),digest.size()))return false;
    const bool indexed=!std::memcmp(p,"VCS2",4);
    if(!indexed&&std::memcmp(p,"VCS1",4))return false;
    size_t count=be32(p+8);if(!count||count>max_rows)return false;
    std::vector<uint16_t> mapping;size_t known=0,pos=header;
    if(indexed){
        if(size-pos<4||count>(size-pos-4)/2)return false;
        size_t profiles=be32(p+pos);pos+=4;if(!profiles||profiles>65535)return false;
        mapping.reserve(count);for(size_t i=0;i<count;++i){auto n=be16(p+pos);pos+=2;if(n>profiles)return false;mapping.push_back(n);known+=n!=0;}
        if(!known)return false;
        count=profiles;
    }
    std::vector<Row> rows;std::vector<Packed> boxes;rows.reserve(count);
    for(size_t i=0;i<count;++i){
        if(size-pos<16)return false;
        auto d=p+pos;pos+=16;
        Row r{be32(d),uint32_t(boxes.size()),fp(d+4),fp(d+8),d[13],d[14],d[12]};
        if((indexed&&r.state!=i+1)||r.state>0x7fffffffu||(i&&r.state<=rows.back().state)||!std::isfinite(r.friction)||r.friction<.1f||r.friction>1.f||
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
    rows_.swap(rows);boxes_.swap(boxes);mapping_.swap(mapping);known_=known;
    static constexpr uint8_t expected[32]={0xb5,0xf8,0xf0,0xb0,0x17,0x4f,0x27,0x8d,0x27,0x19,0x17,0xf2,0xda,0xc3,0xfe,0x8f,0xcc,0xf2,0x47,0xd0,0x20,0x24,0x99,0x9d,0x34,0xfc,0x0e,0x27,0x12,0xf7,0x9d,0x95};
    static constexpr uint8_t expected_full[32]={0xb9,0x16,0x6d,0x9a,0xba,0x1d,0x32,0x75,0x16,0xd3,0xa3,0xe9,0x3c,0x09,0xfa,0x50,0x37,0x8d,0xe4,0x4e,0x8e,0x9d,0x8b,0xa9,0x30,0x80,0x05,0x4f,0xfa,0xcd,0xb5,0xab};
    exact779_=proto==779&&std::equal(digest.begin(),digest.end(),indexed?expected_full:expected);return true;
}
const VanillaCollision::Row* VanillaCollision::find(uint32_t id)const{
    if(!mapping_.empty()){if(id>=mapping_.size()||!mapping_[id])return nullptr;return &rows_[mapping_[id]-1];}
    auto i=std::lower_bound(rows_.begin(),rows_.end(),id,[](const Row&r,uint32_t state){return r.state<state;});
    return i!=rows_.end()&&i->state==id?&*i:nullptr;
}
BlockCell VanillaCollision::classify(uint32_t state,bool loaded)const{
    if(!loaded)return {state,false,false,false};
    auto r=find(state);
    BlockCell cell=r?BlockCell{state,true,r->coll!=0,r->select!=0,r->water,r->friction,r->climb!=0}:BlockCell{state,true,true,false,0.f,.6f,false,false};
    if(exact779_){
    #include "vanilla_surface_metadata.inc"
    // 102 shulker states share the observed closed base. Open extension is
    // not projected; preserve full-base collision and allow real interaction.
    if(state>=17674&&state<=17775){cell.solid=true;cell.selectable=true;cell.fluid_metadata_known=true;}
    if(state>=24892&&state<=24923){cell.solid=true;cell.selectable=true;cell.dynamic_collision=1;cell.climbable=true;
        cell.scaffold_bottom_support=state>=24894&&state<=24907;cell.water_height=(state%2==0)?.8888889f:0.f;cell.fluid_metadata_known=true;}
    if(lectern_state(state)){cell.solid=true;cell.selectable=true;cell.fluid_metadata_known=true;cell.slipperiness=.6f;cell.water_height=0;}
    uint8_t overhang=0;if(protruding_shapes(state,false,nullptr,0,&overhang)){cell.solid=true;cell.selectable=true;cell.fluid_metadata_known=true;cell.slipperiness=.6f;cell.water_height=0;cell.shape_overhang=overhang;}
    if(state==32595){cell.solid=true;cell.selectable=true;cell.dynamic_collision=2;cell.fluid_metadata_known=true;cell.stuck_xz=.9f;}
    }
    return cell;
}
size_t VanillaCollision::decode(size_t first,size_t n,Box*out,size_t cap)const{
    if(n>cap||(!out&&n))return n;
    for(size_t i=0;i<n;++i){const auto*v=boxes_[first+i].v;out[i]={
        double(v[0])/4096,double(v[1])/4096,double(v[2])/4096,double(v[3])/4096,double(v[4])/4096,double(v[5])/4096};}
    return n;
}
size_t VanillaCollision::collision(uint32_t state,Box*out,size_t cap)const{
    if(exact779_){if(lectern_state(state))return lectern_shapes(state,false,out,cap);const size_t n=protruding_shapes(state,false,out,cap);if(n)return n;}
    auto r=find(state);if(!r){if(out&&cap)out[0]=Box{};return 1;}
    return decode(r->start,r->coll,out,cap);
}
size_t VanillaCollision::selection(uint32_t state,Box*out,size_t cap)const{
    if(exact779_){if(lectern_state(state))return lectern_shapes(state,true,out,cap);const size_t n=protruding_shapes(state,true,out,cap);if(n)return n;}
    if(exact779_&&((state>=17674&&state<=17775)||state==32595)){if(out&&cap)out[0]=Box{};return 1;}
    if(exact779_&&state>=24892&&state<=24923)return scaffold_shapes(state<=24907,out,cap);
    auto r=find(state);if(!r)return 0;
    return decode(r->start+r->coll,r->select,out,cap);
}
}
