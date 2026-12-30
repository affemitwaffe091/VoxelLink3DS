#include "full_vanilla_materials.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cmath>
#include <fstream>
#include <map>
#include <tuple>
using namespace mc;
using Face=std::tuple<unsigned,int,int,int,int,uint32_t,std::array<int,8>>;
struct Proof {std::map<Face,unsigned> surfaces;std::vector<std::array<int,10>> exact;uint64_t error=0,samples=0;};
static uint32_t color(CompactVertex v){return uint32_t(v.r)<<24|uint32_t(v.g)<<16|uint32_t(v.b)<<8|v.a;}
static std::array<int,10> vertex(CompactVertex v){return {v.x,v.y,v.z,v.r,v.g,v.b,v.a,v.u,v.v,v.pad};}
static Proof inspect(const CompactMesh&m,unsigned cap,const TextureAtlas& atlas){
    Proof proof;assert(m.stats.complete&&m.vertices.size()%6==0);
    for(size_t i=0;i<m.vertices.size();i+=6){
        const auto* v=m.vertices.data()+i;
        if(v[0].pad||i>=m.stats.opaque_vertices){for(unsigned j=0;j<6;++j)proof.exact.push_back(vertex(v[j]));continue;}
        int lo[3]={v[0].x,v[0].y,v[0].z},hi[3]={lo[0],lo[1],lo[2]};
        for(unsigned j=0;j<6;++j){assert(v[j].pad==0&&color(v[j])==color(v[0]));const int p[]={v[j].x,v[j].y,v[j].z};
            for(unsigned k=0;k<3;++k){lo[k]=std::min(lo[k],p[k]);hi[k]=std::max(hi[k],p[k]);}}
        unsigned axis=0;while(axis<3&&lo[axis]!=hi[axis])++axis;assert(axis<3);
        unsigned a=(axis+1)%3,b=(axis+2)%3;
        assert(hi[a]>lo[a]&&hi[b]>lo[b]&&hi[a]-lo[a]<=int(cap)&&hi[b]-lo[b]<=int(cap));
        const int x[]={v[1].x-v[0].x,v[1].y-v[0].y,v[1].z-v[0].z};
        const int y[]={v[2].x-v[0].x,v[2].y-v[0].y,v[2].z-v[0].z};
        const int dir=x[a]*y[b]-x[b]*y[a]>0?1:-1;
        std::array<int,8> uv{};unsigned seen=0;
        for(unsigned j=0;j<6;++j){const int p[]={v[j].x,v[j].y,v[j].z};
            assert((p[a]==lo[a]||p[a]==hi[a])&&(p[b]==lo[b]||p[b]==hi[b]));
            unsigned corner=unsigned(p[a]==hi[a])+2u*unsigned(p[b]==hi[b]);
            if(seen&(1u<<corner)){assert(uv[corner*2]==v[j].u&&uv[corner*2+1]==v[j].v);}
            else{seen|=1u<<corner;uv[corner*2]=v[j].u;uv[corner*2+1]=v[j].v;}}
        assert(seen==15);
        for(int j=lo[b];j<hi[b];++j)for(int k=lo[a];k<hi[a];++k)++proof.surfaces[{axis,dir,lo[axis],k,j,color(v[0]),uv}];
        const int wx=hi[a]-lo[a],wy=hi[b]-lo[b];
        if(wx*wy<=1)continue;
        // Exact per-face UV orientation, nearest texture point model. Compare
        // repeated unit texels to stretched rectangle at nominal sample grid.
        auto pixel=[&](double f,double g){
            auto coord=[&](unsigned k){return (1.-g)*((1.-f)*uv[k]+f*uv[2+k])+g*((1.-f)*uv[4+k]+f*uv[6+k]);};
            const double u=coord(0),v=coord(1);
            const auto x=std::min(atlas.side()-1,unsigned(std::clamp(u/32767.,0.,1.)*atlas.side()));
            const auto y=std::min(atlas.side()-1,unsigned(std::clamp(1.-v/32767.,0.,1.)*atlas.side()));
            return atlas.pixels().data()+(size_t(y)*atlas.side()+x)*4;
        };
        for(int y=0;y<wy*4;++y)for(int x=0;x<wx*4;++x){
            double f=(x+.5)/4.,g=(y+.5)/4.;
            auto* exact=pixel(f-std::floor(f),g-std::floor(g));auto* coarse=pixel(f/wx,g/wy);
            for(unsigned k=0;k<3;++k){proof.error+=unsigned(std::abs(int(exact[k])-int(coarse[k])));++proof.samples;}
        }
    }return proof;
}
static uint32_t u32(std::istream& in){
    std::array<uint8_t,4> b{};in.read(reinterpret_cast<char*>(b.data()),4);assert(in);
    return uint32_t(b[0])|uint32_t(b[1])<<8|uint32_t(b[2])<<16|uint32_t(b[3])<<24;
}
int main(int argc,char**argv){
    assert(argc==3);
    std::ifstream world_file(argv[1],std::ios::binary),materials_file(argv[2],std::ios::binary);
    char magic[4]{};world_file.read(magic,4);assert(std::string(magic,4)=="VLS1");
    auto count=u32(world_file);assert(count&&count<=4096);
    FullVanillaMaterials materials;assert(materials.load(materials_file,779));
    World w(24*1024*1024,16384);std::array<BlockState,SECTION_VOLUME> data{};
    size_t unknown=0,air=0;
    for(uint32_t n=0;n<count;++n){
        SectionPos p{int32_t(u32(world_file)),int32_t(u32(world_file)),int32_t(u32(world_file))};
        for(auto& id:data){id=u32(world_file);unknown+=!materials.known(id);air+=materials.is_air(id);}
        assert(!w.has_section(p)&&w.put_section(p,data.data()));
    }
    assert(world_file.peek()==std::char_traits<char>::eof());
    size_t total[3]={},checked=0,incomplete=0;uint64_t errors[2]={},samples[2]={};
    for(const auto& row:w.sections()){
        auto snap=capture_section_mesh(w,row.first);
        auto build=[&](unsigned merge){
            return build_compact_mesh(snap,materials.atlas(),48000,
                FullVanillaMaterials::style_cb,&materials,FullVanillaMaterials::tile_cb,&materials,0,
                FullVanillaMaterials::geometry_cb,&materials,FullVanillaMaterials::alpha_cb,&materials,
                FullVanillaMaterials::tint_cb,&materials,FullVanillaMaterials::uv_cb,&materials,merge);
        };
        auto full=build(1),mid=build(2),far=build(4);
        if(!full.stats.complete||!mid.stats.complete||!far.stats.complete){++incomplete;continue;}
        auto a=inspect(full,1,materials.atlas()),b=inspect(mid,2,materials.atlas()),c=inspect(far,4,materials.atlas());
        assert(a.surfaces==b.surfaces&&a.surfaces==c.surfaces&&a.exact==b.exact&&a.exact==c.exact);
        assert(full.stats.faces==mid.stats.faces&&full.stats.faces==far.stats.faces);
        total[0]+=full.vertices.size();total[1]+=mid.vertices.size();total[2]+=far.vertices.size();++checked;errors[0]+=b.error;errors[1]+=c.error;samples[0]+=b.samples;samples[1]+=c.samples;
    }
    assert(checked&&total[0]);
    std::printf("private persisted-city nominal merged RGB MAE %.3f/%.3f across %llu/%llu channel samples (not physical pixels)\n",samples[0]?double(errors[0])/samples[0]:0.,samples[1]?double(errors[1])/samples[1]:0.,(unsigned long long)samples[0],(unsigned long long)samples[1]);
    std::printf("private persisted-city sections=%u checked=%zu incomplete=%zu unknown_voxels=%zu air_voxels=%zu world_bytes=%zu full=%zu medium=%zu (%.2f%%) strong=%zu (%.2f%%) exact surfaces+UV orientation/custom/alpha PASS\n",
      count,checked,incomplete,unknown,air,w.bytes(),total[0],total[1],100.*total[1]/total[0],total[2],100.*total[2]/total[0]);
}
