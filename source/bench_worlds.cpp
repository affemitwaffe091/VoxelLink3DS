#include "bench_worlds.hpp"
#include <algorithm>
#include <cmath>
namespace mc {namespace {
unsigned hash(int x,int z){unsigned v=unsigned(x)*0x9e3779b9u^unsigned(z)*0x85ebca6bu;v^=v>>16;v*=0x7feb352du;return v^(v>>15);}
int mod(int x,int k){int n=x%k;return n<0?n+k:n;}
int height(BenchWorld w,int x,int z){
    const int ridges=std::abs(mod(x,64)-32)+std::abs(mod(z,64)-32);
    if(w==BenchWorld::mountains)return 9+(64-ridges)/2+int(hash(x/8,z/8)%8);
    if(w==BenchWorld::caves)return 35+int(hash(x/8,z/8)%4);
    return 7+int(hash(x/8,z/8)%3);
}
BlockState sample(BenchWorld w,int x,int y,int z){
    const int h=height(w,x,z);
    if(w==BenchWorld::caves&&y<h){
        // Connected axis corridors and chambers around y=18; preserve a visible floor.
        if(y>=18&&y<=24&&(mod(x,17)<6||mod(z,17)<6||((mod(x,23)<12)&&(mod(z,23)<12))))return 0;
        return y<3?3:(hash(x/4,z/4)%7==0?6:3);
    }
    if(y<h)return y==h-1?1:y<h-4?3:2;
    if(w==BenchWorld::forest){
        const int ax=x-mod(x,7)+3,az=z-mod(z,7)+3;
        const int bx=std::abs(x-ax),bz=std::abs(z-az),base=height(w,ax,az);
        const int trunk=4+int(hash(ax,az)%4);
        if(bx==0&&bz==0&&y>=base&&y<base+trunk)return 5;
        if(bx<=2&&bz<=2&&y>=base+trunk-2&&y<=base+trunk+2&&bx+bz+std::abs(y-(base+trunk))<=5)return 4;
    }
    if(w==BenchWorld::buildings){
        const int lx=mod(x,16),lz=mod(z,16),ly=y-9;
        if(ly>=0&&lx>=2&&lx<=13&&lz>=2&&lz<=13){
            const int floors=7+int(hash((x-lx)/16,(z-lz)/16)%9);
            if(ly==floors||ly==0)return 6;
            if(ly==1&&lx>=4&&lx<=11&&lz>=4&&lz<=11)return ((lx+lz)%3==0)?8:9;
            if(ly<floors&&(lx==2||lx==13||lz==2||lz==13))return (ly%4==2&&(lx%3==0||lz%3==0))?7:6;
        }
    }
    return 0;
}
}
const char* bench_world_name(BenchWorld w) noexcept {static constexpr const char* names[]={"plains","forest","mountains","caves","buildings","entities"};auto n=unsigned(w);return n<6?names[n]:"unknown";}
void generate_bench_section(BenchWorld w,SectionPos p,std::array<BlockState,SECTION_VOLUME>& data){
    for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x)data[section_index(x,y,z)]=sample(w,p.x*16+x,p.y*16+y,p.z*16+z);
}
BenchCamera bench_camera(BenchWorld w,double seconds) noexcept{
    const double t=std::max(0.,seconds),angle=t*.16;
    // Fixed deterministic tour; no physics claim, same path for matched renderer measurements.
    const double y=w==BenchWorld::caves?21.0:w==BenchWorld::mountains?55.0:w==BenchWorld::buildings?19.0:14.0;
    return {8+std::sin(angle)*10,y,8+std::cos(angle)*10,float(180.+t*12.),float(w==BenchWorld::caves?0.:22.)};
}
void generate_visual_probe_section(SectionPos p,std::array<BlockState,SECTION_VOLUME>& data){
    // Original, deliberately asymmetric, all scene pixels stable across modes.
    for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){
        const int X=p.x*16+x,Y=p.y*16+y,Z=p.z*16+z;BlockState state=0;
        if(Y==0)state=1;
        if(Z>=13&&Z<=16&&Y>=1&&Y<=5){
            if(X>=-1&&X<=1)state=3;
            if(X>=4&&X<=6)state=(Y==1||Y==5)?5:4;
            if(X>=9&&X<=11)state=7;
            if(X>=14&&X<=16)state=6;
        }
        if(Y==1&&Z>=10&&Z<=12&&X>=2&&X<=14)state=((X+Z)&1)?8:9;
        if(Z>=18&&Z<=21&&Y>=1&&Y<=3&&X>=2&&X<=14)state=((X+Y)&1)?2:5;
        data[section_index(x,y,z)]=state;
    }
}
BenchCamera visual_probe_camera() noexcept{return {8,6,6,0,9};}
std::vector<SectionPos> bench_positions(unsigned radius){
    radius=std::min(radius,10u);std::vector<SectionPos> result;int r=int(radius);
    for(int x=-r;x<=r;++x)for(int z=-r;z<=r;++z)for(int y=0;y<4;++y)result.push_back({x,y,z});
    std::sort(result.begin(),result.end(),[](auto a,auto b){int da=a.x*a.x+a.z*a.z,db=b.x*b.x+b.z*b.z;if(da!=db)return da<db;return a<b;});return result;
}
}
