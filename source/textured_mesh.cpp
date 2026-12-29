#include "textured_mesh.hpp"
#include <algorithm>
#include <limits>
namespace mc {
TexturedMesh build_textured_snapshot_mesh(const MeshSnapshot& snapshot,const TextureAtlas& atlas,
    std::size_t max_vertices,BlockStyleResolver style,void* style_context,
    FaceTileResolver tile,void* tile_context,std::uint32_t fallback_tile) {
    TexturedMesh out;
    // Keep a strict 8 MiB aggregate mesh ceiling even with caller max override.
    constexpr std::size_t max_bytes=8u*1024u*1024u;
    max_vertices=std::min(max_vertices,max_bytes/sizeof(TexturedVertex));
    struct Style {BlockStyleResolver resolve;void* context;} st{style,style_context};
    const auto unmerged=[](BlockState state,void* ctx)->BlockStyle{
        auto& self=*static_cast<Style*>(ctx);
        auto s=self.resolve?self.resolve(state,self.context):placeholder_style(state);
        if(!self.resolve) s.r=s.g=s.b=1.f; // texture carries actual color
        s.merge=false;
        return s;
    };
    struct Output {
        TexturedMesh* out;const TextureAtlas* atlas;std::size_t cap;
        FaceTileResolver resolver;void* ctx;std::uint32_t fallback;
    } sink{&out,&atlas,max_vertices,tile,tile_context,fallback_tile};
    const auto emit=[](BlockState state,int axis,int dir,unsigned w,unsigned h,const MeshVertex* six,void* ctx)->bool{
        auto& o=*static_cast<Output*>(ctx);
        if(w!=1||h!=1)return false;
        AtlasRect rect;
        auto id=o.resolver?o.resolver(state,axis,dir,o.ctx):state;
        if(!o.atlas->find(id,rect)&&!o.atlas->find(o.fallback,rect))return false;
        auto& dst=o.out->vertices;
        if(dst.capacity()-dst.size()<6){
            dst.reserve(std::min(o.cap,std::max(dst.size()+6,
                dst.capacity()?dst.capacity()*2:std::size_t(256))));
        }
        // Quad corners follow the shared mesher order; reverse winding also
        // reverses UV order, not the physical texture rectangle. Atlas V is
        // top-down; PICA V is bottom-up while storage rows are top-down.
        const float u[]={rect.u0,rect.u1,rect.u1,rect.u0};
        const float v[]={1.f-rect.v1,1.f-rect.v1,1.f-rect.v0,1.f-rect.v0};
        const int positive[]={0,1,2,0,2,3},negative[]={0,2,1,0,3,2};
        const auto* order=dir>0?positive:negative;
        for(int i=0;i<6;++i){
            auto a=six[i];auto k=order[i];
            dst.push_back({a.x,a.y,a.z,a.r,a.g,a.b,a.a,u[k],v[k]});
        }
        return true;
    };
    out.stats=visit_snapshot_quads(snapshot,max_vertices,unmerged,&st,emit,&sink);
    if(!out.stats.complete) std::vector<TexturedVertex>().swap(out.vertices);
    return out;
}
bool pack_pica_atlas_rgba8(const TextureAtlas& atlas,std::uint8_t* out,std::size_t bytes) {
    const unsigned side=atlas.side();
    if(!side||side%8||!out||bytes!=std::size_t(side)*side*4||atlas.pixels().size()!=bytes)
        return false;
    const auto* source=atlas.pixels().data();
    const auto s= reinterpret_cast<std::uintptr_t>(source),d=reinterpret_cast<std::uintptr_t>(out);
    if(d==s||(d>s?d-s<bytes:s-d<bytes)) return false;
    // Independent straightforward address formula: tile rows first, then
    // recursively interleave the low three coordinate bits. RGBA8 stores
    // an RRGGBBAA word (ABGR byte order on little-endian ARM).
    for(unsigned y=0;y<side;++y)for(unsigned x=0;x<side;++x){
        // tex3ds raw RGBA8 places CPU top row first. V conversion is
        // handled once in mesh UVs; do not flip stored rows.
        const unsigned gy=y;
        unsigned morton=0;
        for(unsigned b=0;b<3;++b){
            morton|=((x>>b)&1u)<<(2*b);
            morton|=((gy>>b)&1u)<<(2*b+1);
        }
        const auto target=(std::size_t(gy/8)*(side/8)*64+(x/8)*64+morton)*4;
        const auto src=(std::size_t(y)*side+x)*4;
        for(unsigned c=0;c<4;++c) out[target+c]=source[src+3-c];
    }
    return true;
}
}
