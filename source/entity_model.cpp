#include "entity_model.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
namespace mc {
namespace {
bool finite(Vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
struct Candidate {size_t index;double distance;};
bool valid(const EntityModelInput&e){
    return finite(e.position)&&std::isfinite(e.width)&&std::isfinite(e.height)&&
        e.width>0&&e.width<=16&&e.height>0&&e.height<=16&&
        std::isfinite(e.yaw)&&std::isfinite(e.phase);
}
uint32_t shade(uint32_t color,unsigned n){
    uint32_t r=((color>>24)*n/255)&255,g=(((color>>16)&255)*n/255)&255,b=(((color>>8)&255)*n/255)&255;
    return (r<<24)|(g<<16)|(b<<8)|(color&255);
}
}
EntityModelInput entity_proxy(const char* name,const EntityState& e){
    EntityModelInput out;
    out.id=e.id;out.position=e.visual_position;out.yaw=e.visual_yaw;
    out.width=.30f;out.height=.30f;out.color=0x9ca9b9ff;
    if(!name)return out;
    struct DefaultShape {const char* name;float width,height;};
    static constexpr DefaultShape shapes[]={
#include "entity_bounds_visual_779.inc"
    };
    auto found=std::lower_bound(std::begin(shapes),std::end(shapes),name,[](const auto& a,const char* b){return std::strcmp(a.name,b)<0;});
    if(found!=std::end(shapes)&&std::strcmp(found->name,name)==0){out.width=found->width;out.height=found->height;}
    static constexpr const char* humanoids[]={"minecraft:player","minecraft:zombie","minecraft:skeleton","minecraft:husk","minecraft:stray",
      "minecraft:drowned","minecraft:wither_skeleton","minecraft:armor_stand","minecraft:piglin","minecraft:piglin_brute",
      "minecraft:zombified_piglin","minecraft:pillager","minecraft:vindicator","minecraft:evoker","minecraft:illusioner"};
    out.articulated=std::any_of(std::begin(humanoids),std::end(humanoids),[&](const char* n){return std::strcmp(name,n)==0;});
    if(std::strcmp(name,"minecraft:item")==0)out.color=0xc4a36aff;
    else if(std::strcmp(name,"minecraft:zombie")==0||std::strcmp(name,"minecraft:drowned")==0)out.color=0x658553ff;
    out.moving=e.velocity_known&&(std::abs(e.velocity.x)+std::abs(e.velocity.z)>.001);
    return out;
}
bool proxy_contains_camera(const EntityModelInput& e,Vec3 camera,double margin){
    if(!valid(e)||!finite(camera)||!std::isfinite(margin)||margin<0||margin>.25)return false;
    // Articulated limb positions can project beyond the nominal box.
    const double half=double(e.width)*(e.articulated?.80:.50)+margin;
    return std::abs(camera.x-e.position.x)<=half && std::abs(camera.z-e.position.z)<=half &&
        camera.y>=e.position.y-margin && camera.y<=e.position.y+e.height+margin;
}
size_t build_entity_parts(const EntityModelInput* in,size_t count,Vec3 camera,
                          EntityPart*out,size_t capacity,EntityModelStats&stats,double distance){
    stats={};
    if(!in||!out||!finite(camera)||!std::isfinite(distance)||distance<=0||distance>256)return 0;
    count=std::min(count,Gameplay::max_entities);
    std::array<Candidate,Gameplay::max_entities> candidates{};
    size_t n=0;
    for(size_t i=0;i<count;++i){
        if(!valid(in[i])){++stats.invalid;continue;}
        double x=in[i].position.x-camera.x,y=in[i].position.y-camera.y,z=in[i].position.z-camera.z;
        double d=x*x+y*y+z*z;
        if(!std::isfinite(d)||d>distance*distance){++stats.culled;continue;}
        candidates[n++]={i,d};
    }
    std::sort(candidates.begin(),candidates.begin()+n,[](const Candidate&a,const Candidate&b){
        return a.distance<b.distance||(a.distance==b.distance&&a.index<b.index);
    });
    if(n>capacity){stats.budget_dropped=n-capacity;n=capacity;}
    size_t used=0;
    for(size_t i=0;i<n;++i){
        auto& e=in[candidates[i].index];
        size_t extra=capacity-used-(n-i); // reserve at least one for every remaining visible model
        EntityDetail detail=EntityDetail::far;
        if(e.articulated&&candidates[i].distance<=144.&&extra>=5)detail=EntityDetail::near;
        else if(e.articulated&&candidates[i].distance<=576.&&extra>=2)detail=EntityDetail::mid;
        const double w=e.width,h=e.height;
        // Only visual proxy transformations; authoritative collision never changes.
        const double yaw=double(e.yaw)*3.14159265358979323846/180.;
        const double cosine=detail==EntityDetail::near?std::cos(yaw):1.;
        const double sine=detail==EntityDetail::near?std::sin(yaw):0.;
        auto add=[&](double right,double up,double front,double width,double height,uint32_t color){
            double x=-cosine*right-sine*front;
            double z=-sine*right+cosine*front;
            out[used++]={{e.position.x+x,e.position.y+up,e.position.z+z},float(width),float(height),color,e.id,detail};
        };
        if(detail==EntityDetail::near){
            ++stats.near_count;
            float phase=e.moving?std::clamp(e.phase,-1.f,1.f):0.f;
            const double stride=w*.30*phase;
            add(0,h*.48,0,w*.67,h*.31,e.color);
            add(0,h*.79,0,w*.59,h*.21,shade(e.color,255));
            add(-w*.43,h*.44,stride,w*.24,h*.32,shade(e.color,205));
            add(w*.43,h*.44,-stride,w*.24,h*.32,shade(e.color,205));
            add(-w*.18,0,-stride,w*.30,h*.48,shade(e.color,165));
            add(w*.18,0,stride,w*.30,h*.48,shade(e.color,165));
        }else if(detail==EntityDetail::mid){
            ++stats.mid_count;
            add(0,0,0,w*.65,h*.48,shade(e.color,165));
            add(0,h*.48,0,w,h*.31,e.color);
            add(0,h*.79,0,w*.59,h*.21,e.color);
        }else{
            ++stats.far_count;out[used++]={e.position,e.width,e.height,e.color,e.id,detail};
        }
    }
    return used;
}
}
