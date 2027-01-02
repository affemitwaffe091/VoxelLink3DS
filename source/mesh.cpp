#include "mesh.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace mc {
BlockStyle placeholder_style(BlockState id,void*) noexcept {
    if(id==0) return {0,0,0,0,false,false,false};
    // Original diagnostic material palette, no Minecraft texture assets.
    if(id==1) return {.40f,.69f,.27f,1,true,true,true};
    if(id==2) return {.49f,.31f,.16f,1,true,true,true};
    if(id==3) return {.58f,.59f,.61f,1,true,true,true};
    std::uint32_t h=id*2654435761u;
    return {0.25f+float(h&255u)/510.f,0.25f+float((h>>8)&255u)/510.f,0.25f+float((h>>16)&255u)/510.f,1,true,true,true};
}

struct Cell { BlockState state=0; BlockStyle style{}; bool show=false; std::uint16_t light_key=0; std::uint32_t color_key=0xffffff; };
static bool same(const Cell& a,const Cell& b) {
    return a.show&&b.show&&a.state==b.state&&a.style.merge&&b.style.merge&&a.light_key==b.light_key&&a.color_key==b.color_key;
}
static constexpr unsigned BORDER=18;
static std::size_t offset(int x,int y,int z) {
    return (std::size_t(y+1)*BORDER+std::size_t(z+1))*BORDER+std::size_t(x+1);
}
MeshSnapshot capture_section_mesh(const World& world,SectionPos pos,const WorldLighting* lighting,FluidClassify fluid,void* fluid_ctx) {
    MeshSnapshot snapshot;
    snapshot.pos=pos;
    if(!world.has_section(pos)) return snapshot;
    snapshot.states.resize(BORDER*BORDER*BORDER);
    if(lighting)snapshot.light=lighting->snapshot(pos);
    if(fluid){
        snapshot.fluid_cells.resize(BORDER*BORDER*BORDER);
        // All 27 known sections provide exact face/edge/corner slots; unloaded
        // slots remain unknown, not guessed air. Each section looked up once.
        for(int dy=-1;dy<=1;++dy)for(int dz=-1;dz<=1;++dz)for(int dx=-1;dx<=1;++dx){
            auto* section=world.section({pos.x+dx,pos.y+dy,pos.z+dz});if(!section)continue;
            const int lo[]={dx<0?-1:dx>0?16:0,dy<0?-1:dy>0?16:0,dz<0?-1:dz>0?16:0};
            const int hi[]={dx<0?-1:dx>0?16:15,dy<0?-1:dy>0?16:15,dz<0?-1:dz>0?16:15};
            for(int y=lo[1];y<=hi[1];++y)for(int z=lo[2];z<=hi[2];++z)for(int x=lo[0];x<=hi[0];++x){
                auto id=section->get(unsigned(x)&15,unsigned(y)&15,unsigned(z)&15);
                auto i=offset(x,y,z);snapshot.states[i]=id;snapshot.fluid_cells[i]=fluid(id,fluid_ctx);
            }
        }
        return snapshot;
    }
    const auto* center=world.section(pos);
    for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x)
        snapshot.states[offset(x,y,z)]=center->get(x,y,z);
    // Only face-neighbor planes are consulted by the mesher; corners/edge
    // slots intentionally remain air. This reduces associative lookups to
    // seven per snapshot rather than thousands.
    for(int axis=0;axis<3;++axis)for(int dir:{-1,1}){
        int p[3]={pos.x,pos.y,pos.z};p[axis]+=dir;
        const auto* neighbor=world.section({p[0],p[1],p[2]});
        if(!neighbor) continue;
        int u=(axis+1)%3,v=(axis+2)%3;
        for(int j=0;j<16;++j)for(int i=0;i<16;++i){
            int src[3]={0,0,0},dst[3]={0,0,0};
            src[u]=dst[u]=i;src[v]=dst[v]=j;
            src[axis]=dir<0?15:0;dst[axis]=dir<0?-1:16;
            snapshot.states[offset(dst[0],dst[1],dst[2])]=neighbor->get(src[0],src[1],src[2]);
        }
    }
    return snapshot;
}
static MeshStats visit_quads(const MeshSnapshot& snapshot,std::size_t max_vertices,BlockStyleResolver resolve,void* context,MeshQuadVisitor visitor,void* visitor_context,bool local,unsigned merge_cap=16,
    std::uint32_t (*face_color)(BlockState,int,int,int,int,int,void*)=nullptr,void* color_context=nullptr,bool ambient_occlusion=false) {
    MeshStats mesh;merge_cap=std::max(1u,std::min(16u,merge_cap));
    if(!resolve||!visitor||!snapshot.valid()) return mesh;
    // Immutable input, compact fixed scratch. Resolve styles before hot loops.
    struct Sample { BlockState state; BlockStyle style; };
    std::vector<Sample> samples(BORDER*BORDER*BORDER);
    auto pos=snapshot.pos;
    const int origin[3]={local?0:pos.x*16,local?0:pos.y*16,local?0:pos.z*16};
    // Resolvers are immutable for this snapshot. Bounded direct-mapped cache
    // avoids thousands of registry/map lookups for the typical small palette.
    struct Cached {BlockState id=0;BlockStyle style{};bool valid=false;};
    std::array<Cached,64> cache{};
    for(std::size_t i=0;i<samples.size();++i){
        auto id=snapshot.states[i];
        auto& entry=cache[(id^(id>>6)^(id>>12))&63u];
        if(!entry.valid||entry.id!=id)entry={id,resolve(id,context),true};
        samples[i]={id,entry.style};
    }
    std::array<Cell,256> mask{};
    const auto spare=max_vertices-(max_vertices%6);
    // Single output vector, process opaque then transparent to avoid extra mesh
    // storage. reserve incrementally by known bound; trim on overflow atomically.
    for(int pass=0;pass<2;++pass){
      for(int axis=0;axis<3;++axis)for(int dir:{-1,1}){
        const int u=(axis+1)%3,v=(axis+2)%3;
        for(int slice=0;slice<16;++slice) {
          for(int j=0;j<16;++j)for(int i=0;i<16;++i){
            int p[3]={0,0,0}; p[axis]=slice; p[u]=i; p[v]=j;
            auto own=samples[offset(p[0],p[1],p[2])];
            p[axis]+=dir;
            auto neighbor=samples[offset(p[0],p[1],p[2])];
            bool show=own.style.visible&&(((own.style.a<1.f)||own.style.blended)==(pass==1))&&
               !neighbor.style.occludes&&!(neighbor.style.visible&&neighbor.state==own.state);
            // Merge only matching actual known/unknown light levels. The
            // Equal packed channels preserve the same daytime shade and
            // independently observed sky contribution for this direction.
            std::uint16_t light_key=0;
            if(show&&snapshot.light.valid()){
                const auto light=snapshot.light.cells[offset(p[0],p[1],p[2])];
                if((light&768u)==768u)light_key=light;
            }
            p[axis]-=dir;
            const auto color_key=show&&face_color?face_color(own.state,p[0],p[1],p[2],axis,dir,color_context):0xffffffu;
            mask[std::size_t(j)*16+i]={own.state,own.style,show,light_key,color_key};
            if(show) ++mesh.faces;
          }
          for(int j=0;j<16;++j)for(int i=0;i<16;){
            auto key=mask[std::size_t(j)*16+i];
            if(!key.show){++i;continue;}
            int width=1,height=1;
            while(unsigned(width)<merge_cap&&i+width<16&&same(key,mask[std::size_t(j)*16+i+width])) ++width;
            while(unsigned(height)<merge_cap&&j+height<16){
                bool ok=true;
                for(int k=0;k<width;++k)
                    if(!same(key,mask[std::size_t(j+height)*16+i+k])) {ok=false;break;}
                if(!ok) break;
                ++height;
            }
            if(mesh.quads>=spare/6){
                mesh.complete=false;
                mesh.opaque_vertices=0;
                return mesh;
            }
            // Same material only. Flat diagnostic colors can merge, but
            // real tiled textures need a UV strategy or merge disabled.
            int p[4][3]={{0,0,0},{0,0,0},{0,0,0},{0,0,0}};
            for(auto& q:p) q[axis]=slice+(dir>0?1:0);
            p[0][u]=i;p[0][v]=j;
            p[1][u]=i+width;p[1][v]=j;
            p[2][u]=i+width;p[2][v]=j+height;
            p[3][u]=i;p[3][v]=j+height;
            float shade=axis==1?(dir==1?1.f:.55f):(axis==0?.75f:.86f);
            if(snapshot.light.valid()){
                int b[3]{};b[axis]=slice;b[u]=i;b[v]=j;
                shade*=face_light(snapshot.light,b[0],b[1],b[2],axis,dir);
            }
            const int positive[]={0,1,2,0,2,3},negative[]={0,2,1,0,3,2};
            auto* order=dir>0?positive:negative;
            // Classic inexpensive corner occlusion on single cube faces.
            // Unknown light or unobserved diagonal-border states fail open.
            // Distant merged rectangles use their existing uniform shade.
            float corner_shade[4]={shade,shade,shade,shade};
            if(ambient_occlusion&&snapshot.light.valid()&&width==1&&height==1&&key.style.occludes){
                auto occluded=[&](int a,int b){
                    int q[3]{};q[axis]=slice+dir;q[u]=i+a;q[v]=j+b;
                    if(snapshot.fluid_cells.empty()&&(q[0]<0||q[0]>15||q[1]<0||q[1]>15||q[2]<0||q[2]>15))return false;
                    const auto idx=offset(q[0],q[1],q[2]);
                    return (snapshot.light.cells[idx]&768)==768&&samples[idx].style.occludes;
                };
                for(int k=0;k<4;++k){
                    const int a=(k==1||k==2)?1:-1,b=k>=2?1:-1;
                    const bool sa=occluded(a,0),sb=occluded(0,b),diagonal=occluded(a,b);
                    corner_shade[k]*=corner_ambient_shade(sa,sb,diagonal);
                }
            }
            MeshVertex vertices[6];
            for(int k=0;k<6;++k){
                auto* q=p[order[k]];const float lit=corner_shade[order[k]];
                vertices[k]={float(origin[0]+q[0]),float(origin[1]+q[1]),float(origin[2]+q[2]),
                    key.style.r*lit*((key.color_key>>16&255u)/255.f),key.style.g*lit*((key.color_key>>8&255u)/255.f),key.style.b*lit*((key.color_key&255u)/255.f),key.style.a};
            }
            if(!visitor(key.state,axis,dir,static_cast<unsigned>(width),static_cast<unsigned>(height),vertices,visitor_context)){
                mesh.complete=false;mesh.opaque_vertices=0;return mesh;
            }
            ++mesh.quads;
            for(int y=0;y<height;++y)for(int x=0;x<width;++x) mask[std::size_t(j+y)*16+i+x].show=false;
            i+=width;
          }
        }
      }
      if(pass==0) mesh.opaque_vertices=mesh.quads*6;
    }
    return mesh;
}
MeshStats visit_snapshot_quads(const MeshSnapshot& s,std::size_t n,BlockStyleResolver r,void* c,MeshQuadVisitor v,void* u){return visit_quads(s,n,r,c,v,u,false);}
MeshStats visit_snapshot_quads_local(const MeshSnapshot& s,std::size_t n,BlockStyleResolver r,void* c,MeshQuadVisitor v,void* u,unsigned merge_cap,std::uint32_t (*face_color)(BlockState,int,int,int,int,int,void*),void* color_context,bool ambient_occlusion){return visit_quads(s,n,r,c,v,u,true,merge_cap,face_color,color_context,ambient_occlusion);}
Mesh build_snapshot_mesh(const MeshSnapshot& snapshot,std::size_t max_vertices,BlockStyleResolver resolve,void* context) {
    Mesh mesh;
    struct Output {std::vector<MeshVertex>* vertices;std::size_t cap;} out{&mesh.vertices,max_vertices};
    const auto emit=[](BlockState,int,int,unsigned,unsigned,const MeshVertex* six,void* user)->bool{
        auto& sink=*static_cast<Output*>(user);auto& vertices=*sink.vertices;
        if(vertices.capacity()-vertices.size()<6){
            auto next=std::min(sink.cap,std::max(vertices.size()+6,
                vertices.capacity()?vertices.capacity()*2:std::size_t(256)));
            vertices.reserve(next);
        }
        vertices.insert(vertices.end(),six,six+6);return true;
    };
    auto stats=visit_snapshot_quads(snapshot,max_vertices,resolve,context,emit,&out);
    mesh.faces=stats.faces;mesh.quads=stats.quads;mesh.opaque_vertices=stats.opaque_vertices;mesh.complete=stats.complete;
    if(!mesh.complete) std::vector<MeshVertex>().swap(mesh.vertices);
    return mesh;
}
Mesh build_section_mesh(const World& world,SectionPos pos,std::size_t max_vertices,BlockStyleResolver resolve,void* context) {
    return build_snapshot_mesh(capture_section_mesh(world,pos),max_vertices,resolve,context);
}
}
