#include "mod_material.hpp"
namespace mc {
namespace {
ModAlpha classify(const ModTexturePixels& p) {
    bool zero=false;
    for(size_t i=3;i<p.size();i+=4) {
        if(p[i]==0)zero=true;
        else if(p[i]!=255)return ModAlpha::blended;
    }
    return zero?ModAlpha::cutout:ModAlpha::opaque;
}
struct Pending {std::string path;uint32_t id;ModTexturePixels rgba;};
using TextureIds=std::map<std::string,uint32_t,std::less<>>;
bool stage(const ModTexture* tex,const TextureAtlas& atlas,const TextureIds& known,
           std::vector<Pending>& pending,ModRasterLoader load,void* ctx,uint32_t& tile) {
    if(!tex||tex->width!=16||tex->height!=16)return false;
    auto found=known.find(tex->path);
    if(found!=known.end()){tile=found->second;return true;}
    for(const auto& p:pending)if(p.path==tex->path){tile=p.id;return true;}
    if(atlas.count()+pending.size()>=atlas.capacity())return false;
    Pending next{tex->path,static_cast<uint32_t>(atlas.count()+pending.size()),{}};
    if(!load(*tex,next.rgba,ctx))return false;
    tile=next.id;
    pending.push_back(std::move(next));
    return true;
}
bool commit(TextureAtlas& atlas,TextureIds& textures,std::array<ModAlpha,196>& alpha,
            const std::vector<Pending>& pending) {
    // All unique paths and data are prevalidated. The private atlas is
    // single-owner and sequential tile ids fit checked capacity.
    for(const auto& p:pending) {
        if(!atlas.insert(p.id,p.rgba.data(),p.rgba.size()))return false;
        textures.emplace(p.path,p.id);
        alpha[p.id]=classify(p.rgba);
    }
    return true;
}
}
bool ModMaterialAtlas::initialize() {
    TextureAtlas fresh;
    if(!fresh.initialize(256,16))return false;
    auto fallback=diagnostic_tile(0);
    if(!fresh.insert(0,fallback.data(),fallback.size()))return false;
    atlas_=std::move(fresh);
    states_.clear();textures_.clear();elements_.clear();
    element_count_=0;alpha_.fill(ModAlpha::opaque);
    return true;
}
bool ModMaterialAtlas::bind(uint32_t state,const ModAssetCatalog& catalog,std::string_view block,
                            std::string_view properties,ModRasterLoader load,void* ctx) {
    if(!load||!atlas_.side()||bound_states()>=4096||states_.count(state)||elements_.count(state))return false;
    auto model=catalog.block_model_id(block,properties);
    if(!model)return false;
    std::array<uint32_t,6> tiles{};
    std::vector<Pending> pending;
    pending.reserve(6);
    for(unsigned i=0;i<6;++i) {
        auto tex=catalog.resolve_cube_face(*model,int(i/2),(i&1)?1:-1);
        if(!stage(tex,atlas_,textures_,pending,load,ctx,tiles[i]))return false;
    }
    if(!commit(atlas_,textures_,alpha_,pending))return false;
    states_.emplace(state,tiles);
    return true;
}
bool ModMaterialAtlas::bind_elements(uint32_t state,const ModAssetCatalog& catalog,std::string_view block,
                                    std::string_view properties,ModRasterLoader load,void* ctx) {
    if(!load||!atlas_.side()||bound_states()>=4096||states_.count(state)||elements_.count(state))return false;
    auto model=catalog.block_model_id(block,properties);
    if(!model)return false;
    std::vector<ResolvedModElement> resolved;
    if(!catalog.resolve_elements(*model,resolved)||resolved.empty()||resolved.size()>8192-element_count_)return false;
    std::vector<ModAtlasElement> geometry;
    geometry.reserve(resolved.size());
    std::vector<Pending> pending;
    pending.reserve(resolved.size()*6);
    for(const auto& box:resolved) {
        ModAtlasElement out{};out.from=box.from;out.to=box.to;
        for(size_t i=0;i<6;++i) {
            const auto& face=box.faces[i];
            if(!face.texture)continue;
            auto& target=out.faces[i];
            target.uv=face.uv;target.cull=face.cull;
            if(!stage(face.texture,atlas_,textures_,pending,load,ctx,target.tile))return false;
        }
        geometry.push_back(out);
    }
    if(!commit(atlas_,textures_,alpha_,pending))return false;
    element_count_+=geometry.size();
    elements_.emplace(state,std::move(geometry));
    return true;
}
const std::vector<ModAtlasElement>* ModMaterialAtlas::geometry(uint32_t state) const {
    auto s=elements_.find(state);
    return s==elements_.end()?nullptr:&s->second;
}
ModAlpha ModMaterialAtlas::alpha(uint32_t tile) const {
    return tile<atlas_.count()?alpha_[tile]:ModAlpha::opaque;
}
uint32_t ModMaterialAtlas::tile(uint32_t state,int axis,int direction) const {
    if(axis<0||axis>2||(direction!=-1&&direction!=1))return 0;
    auto s=states_.find(state);
    return s==states_.end()?0:s->second[axis*2+(direction>0)];
}
uint32_t ModMaterialAtlas::resolve(uint32_t state,int axis,int direction,void* context) {
    return context?static_cast<ModMaterialAtlas*>(context)->tile(state,axis,direction):0;
}
}
