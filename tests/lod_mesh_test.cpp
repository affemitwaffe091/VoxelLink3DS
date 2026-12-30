#include "bench_material.hpp"
#include "bench_worlds.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <tuple>
using namespace mc;
using Face=std::tuple<unsigned,int,int,int,int,uint32_t,int,int,int,int>;
struct Oracle{std::map<Face,unsigned> faces;std::vector<std::array<int,10>> exact;uint64_t error=0,samples=0;};
static uint32_t color(CompactVertex v){return uint32_t(v.r)<<24|uint32_t(v.g)<<16|uint32_t(v.b)<<8|v.a;}
static std::array<int,10> vertex(CompactVertex v){return {v.x,v.y,v.z,v.r,v.g,v.b,v.a,v.u,v.v,v.pad};}
static Oracle inspect(const CompactMesh&m,const TextureAtlas& atlas,unsigned cap){
    Oracle o;assert(m.stats.complete&&m.vertices.size()%6==0);
    for(size_t i=0;i<m.vertices.size();i+=6){
        const auto* v=m.vertices.data()+i;
        if(v[0].pad||i>=m.stats.opaque_vertices){for(unsigned j=0;j<6;++j)o.exact.push_back(vertex(v[j]));continue;}
        int lo[3]={v[0].x,v[0].y,v[0].z},hi[3]={lo[0],lo[1],lo[2]};
        int u0=v[0].u,u1=u0,v0=v[0].v,v1=v0;
        for(unsigned j=0;j<6;++j){
            assert(v[j].pad==0&&color(v[j])==color(v[0]));
            const int p[]={v[j].x,v[j].y,v[j].z};
            for(unsigned k=0;k<3;++k){lo[k]=std::min(lo[k],p[k]);hi[k]=std::max(hi[k],p[k]);}
            u0=std::min(u0,int(v[j].u));u1=std::max(u1,int(v[j].u));
            v0=std::min(v0,int(v[j].v));v1=std::max(v1,int(v[j].v));
        }
        unsigned axis=0;while(axis<3&&lo[axis]!=hi[axis])++axis;assert(axis<3);
        unsigned a=(axis+1)%3,b=(axis+2)%3;
        const int wx=hi[a]-lo[a],wy=hi[b]-lo[b];assert(wx>0&&wy>0&&wx<=int(cap)&&wy<=int(cap));
        const int x[]={v[1].x-v[0].x,v[1].y-v[0].y,v[1].z-v[0].z};
        const int y[]={v[2].x-v[0].x,v[2].y-v[0].y,v[2].z-v[0].z};
        const int dir=x[a]*y[b]-x[b]*y[a]>0?1:-1;
        for(int j=lo[b];j<hi[b];++j)for(int k=lo[a];k<hi[a];++k)++o.faces[{axis,dir,lo[axis],k,j,color(v[0]),u0,u1,v0,v1}];
        if(wx*wy<=1)continue;
        // Independent nominal point-sample texture error model at 4x4 samples
        // per original unit. Geometry and tile identity unchanged; this is
        // deliberately not an exact-pixel claim for stretched UV.
        auto pixel=[&](double u,double vv){
            const auto x=std::min(atlas.side()-1,unsigned(std::clamp(u/32767.,0.,1.)*atlas.side()));
            const auto y=std::min(atlas.side()-1,unsigned(std::clamp(1.-vv/32767.,0.,1.)*atlas.side()));
            return atlas.pixels().data()+(size_t(y)*atlas.side()+x)*4;
        };
        for(int y=0;y<wy*4;++y)for(int x=0;x<wx*4;++x){
            double f=(x+.5)/4.,g=(y+.5)/4.;
            auto* exact=pixel(u0+(f-std::floor(f))*(u1-u0),v0+(g-std::floor(g))*(v1-v0));
            auto* coarse=pixel(u0+f/wx*(u1-u0),v0+g/wy*(v1-v0));
            for(unsigned c=0;c<3;++c){o.error+=unsigned(std::abs(int(exact[c])-int(coarse[c])));++o.samples;}
        }
    }
    return o;
}
int main(int argc,char** argv){
    const unsigned radius=argc>1?unsigned(std::atoi(argv[1])):4;assert(radius==4||radius==6||radius==8);
    TextureAtlas atlas;assert(bench_atlas(atlas));std::array<BlockState,SECTION_VOLUME> data{};
    size_t total[3]={},hier_total=0;uint64_t errors[2]={},samples[2]={};
    for(unsigned scene=0;scene<unsigned(BenchWorld::count);++scene){
        auto kind=BenchWorld(scene);World w(24*1024*1024,16384);
        for(auto p:bench_positions(radius)){generate_bench_section(kind,p,data);assert(w.put_section(p,data.data()));}
        size_t local[3]={},hier=0;uint64_t err[2]={},samp[2]={};size_t checked=0;
        for(const auto& row:w.sections()){
            auto snap=capture_section_mesh(w,row.first);
            auto build=[&](unsigned merge){return build_compact_mesh(snap,atlas,48000,bench_style,nullptr,nullptr,nullptr,0,bench_geometry,nullptr,bench_alpha,nullptr,nullptr,nullptr,nullptr,nullptr,merge);};
            auto full=build(1),mid=build(2),far=build(4);
            auto a=inspect(full,atlas,1),b=inspect(mid,atlas,2),c=inspect(far,atlas,4);
            assert(a.faces==b.faces&&a.faces==c.faces&&a.exact==b.exact&&a.exact==c.exact);
            assert(full.stats.faces==mid.stats.faces&&full.stats.faces==far.stats.faces);
            assert(full.vertices.size()>=mid.vertices.size()&&full.vertices.size()>=far.vertices.size());
            local[0]+=full.vertices.size();local[1]+=mid.vertices.size();local[2]+=far.vertices.size();
            int d=std::max(std::abs(row.first.x),std::abs(row.first.z));hier+=d<=4?full.vertices.size():d<=6?mid.vertices.size():far.vertices.size();
            err[0]+=b.error;err[1]+=c.error;samp[0]+=b.samples;samp[1]+=c.samples;++checked;
        }
        for(unsigned i=0;i<3;++i){total[i]+=local[i];}hier_total+=hier;
        for(unsigned i=0;i<2;++i){errors[i]+=err[i];samples[i]+=samp[i];}
        std::printf("%s sections=%zu full=%zu medium=%zu strong=%zu hierarchy=%zu RGB_MAE_merged=%.3f/%.3f\n",bench_world_name(kind),checked,local[0],local[1],local[2],hier,samp[0]?double(err[0])/samp[0]:0.,samp[1]?double(err[1])/samp[1]:0.);
    }
    World mutable_world;for(int x=0;x<2;++x)for(int y=0;y<2;++y){
        SectionPos q{x,y,0};generate_bench_section(BenchWorld::buildings,q,data);assert(mutable_world.put_section(q,data.data()));}
    auto verify=[&](){
        for(const auto& row:mutable_world.sections()){
            auto snap=capture_section_mesh(mutable_world,row.first);
            auto mesh=[&](unsigned tier){return build_compact_mesh(snap,atlas,48000,bench_style,nullptr,nullptr,nullptr,0,bench_geometry,nullptr,bench_alpha,nullptr,nullptr,nullptr,nullptr,nullptr,tier);};
            auto full=inspect(mesh(1),atlas,1);
            for(unsigned tier:{2u,4u}){auto lod=inspect(mesh(tier),atlas,tier);assert(full.faces==lod.faces&&full.exact==lod.exact);}
        }
    };
    verify();for(int y=13;y<20;++y)for(int z=3;z<13;++z){
        assert(mutable_world.set_block(15,y,z,0));assert(mutable_world.set_block(16,y,z,6));}
    verify();assert(mutable_world.erase_section({1,1,0}));verify();
    generate_bench_section(BenchWorld::buildings,{1,1,0},data);assert(mutable_world.put_section({1,1,0},data.data()));verify();
    std::puts("mutable adjacent sections: exact coverage after boundary edits, neighbor removal and reload PASS");
    std::printf("hierarchy radius%u full-near4/medium6/strong8 source=%zu (%.2f%% full)\n",radius,hier_total,100.*hier_total/total[0]);
    std::printf("total full=%zu medium=%zu (%.2f%%) strong=%zu (%.2f%%) model RGB MAE %.3f/%.3f; exact face coverage/custom/alpha oracle PASS\n",
      total[0],total[1],100.*total[1]/total[0],total[2],100.*total[2]/total[0],double(errors[0])/samples[0],double(errors[1])/samples[1]);
}
