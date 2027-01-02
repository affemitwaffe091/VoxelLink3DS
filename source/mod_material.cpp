#include "mod_material.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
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
bool commit(TextureAtlas& atlas,TextureIds& textures,std::vector<ModAlpha>& alpha,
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
using Point=std::array<int,3>;using Corners=std::array<Point,4>;
constexpr int unit=256,mid=128;
Point turn(Point p,const ModVariantTransform& t){for(auto& n:p)n-=mid;for(unsigned i=0;i<t.x;++i){int y=p[1];p[1]=p[2];p[2]=-y;}for(unsigned i=0;i<t.y;++i){int x=p[0];p[0]=-p[2];p[2]=x;}for(unsigned i=0;i<t.z;++i){int x=p[0];p[0]=p[1];p[1]=-x;}for(auto& n:p)n+=mid;return p;}
Corners corners(Point lo,Point hi,unsigned axis,int sign){Corners pts{};unsigned u=(axis+1)%3,v=(axis+2)%3;for(unsigned i=0;i<4;++i){pts[i][axis]=sign>0?hi[axis]:lo[axis];pts[i][u]=(i==1||i==2)?hi[u]:lo[u];pts[i][v]=i>=2?hi[v]:lo[v];}return pts;}
std::array<int,2> uvpoint(unsigned face,Point p){const auto x=p[0],y=p[1],z=p[2];switch(face){case 0:return {z,unit-y};case 1:return {unit-z,unit-y};case 2:return {x,unit-z};case 3:return {x,z};case 4:return {unit-x,unit-y};default:return {x,unit-y};}}
bool rotated_point(Point original,const ModElementRotation& r,const ModVariantTransform& t,Point& out){
 if(!r.present){out=turn(original,t);return true;}if(r.axis>2||!r.angle_steps||std::abs(int(r.angle_steps))>2)return false;
 const double radians=r.angle_steps*0.3926990816987241548,cosine=std::cos(radians),sine=std::sin(radians),scale=r.rescale?1.0/cosine:1.0;
 std::array<double,3> v{};for(unsigned i=0;i<3;++i)v[i]=original[i]-r.origin_q4[i];const unsigned a=(r.axis+1)%3,b=(r.axis+2)%3;const double old=v[a];v[a]=(old*cosine-v[b]*sine)*scale;v[b]=(old*sine+v[b]*cosine)*scale;
 for(unsigned i=0;i<3;++i)v[i]+=r.origin_q4[i]-mid;
 for(unsigned i=0;i<t.x;++i){double y=v[1];v[1]=v[2];v[2]=-y;}
 for(unsigned i=0;i<t.y;++i){double x=v[0];v[0]=-v[2];v[2]=x;}
 for(unsigned i=0;i<t.z;++i){double x=v[0];v[0]=v[1];v[1]=-x;}
 // Round only once, after both transforms, as in the precise native terrain
 // projector. Rounding before a cardinal sign flip can differ by one Q4 unit.
 for(unsigned i=0;i<3;++i){const double x=v[i]+mid;if(!std::isfinite(x)||x<-256.5||x>512.5)return false;out[i]=int(std::lround(x));if(out[i]<-256||out[i]>512)return false;}return true;
}
bool transform_geometry(ModAtlasElement& out,const ResolvedModElement& box,const ModVariantTransform& t,const std::array<uint32_t,6>& tiles){
 Point lo{},hi{},nlo{512,512,512},nhi{-256,-256,-256};for(unsigned a=0;a<3;++a){lo[a]=box.precise_pos?box.from_q4[a]:box.from[a]*16;hi[a]=box.precise_pos?box.to_q4[a]:box.to[a]*16;if(lo[a]<-256||hi[a]>512||lo[a]>hi[a])return false;}
 for(unsigned m=0;m<8;++m){Point p{};for(unsigned a=0;a<3;++a)p[a]=(m&(1u<<a))?hi[a]:lo[a];p=turn(p,t);for(unsigned a=0;a<3;++a){nlo[a]=std::min(nlo[a],p[a]);nhi[a]=std::max(nhi[a],p[a]);}}
 out.precise_pos=box.precise_pos||box.rotation.present;out.shade=box.shade;for(unsigned a=0;a<3;++a){out.from_q4[a]=int16_t(nlo[a]);out.to_q4[a]=int16_t(nhi[a]);out.from[a]=uint8_t(std::clamp(nlo[a]/16,0,16));out.to[a]=uint8_t(std::clamp(nhi[a]/16,0,16));out.overhang|=nlo[a]<0||nhi[a]>unit;}
 if(box.rotation.present)out.transformed.resize(24);
 bool visible=false;
 for(unsigned old=0;old<6;++old){const auto& face=box.faces[old];if(!face.texture)continue;unsigned axis=old/2;int sign=old%2?1:-1;
  if(lo[(axis+1)%3]==hi[(axis+1)%3]||lo[(axis+2)%3]==hi[(axis+2)%3])continue;
  Point probe{mid,mid,mid};probe[axis]+=sign;probe=turn(probe,t);unsigned ax=0;while(ax<3&&probe[ax]==mid)++ax;if(ax>=3)return false;int sgn=probe[ax]>mid?1:-1;unsigned new_face=ax*2+(sgn>0);auto pts=corners(lo,hi,axis,sign),canonical=corners(nlo,nhi,ax,sgn),trans=pts;for(auto& p:trans)p=turn(p,t);
  std::array<std::array<int,2>,4> uv{};int left=std::numeric_limits<int>::max(),top=left,right=std::numeric_limits<int>::min(),bottom=right;
  for(unsigned i=0;i<4;++i){uv[i]=t.uvlock?uvpoint(new_face,canonical[i]):uvpoint(old,pts[i]);left=std::min(left,uv[i][0]);right=std::max(right,uv[i][0]);top=std::min(top,uv[i][1]);bottom=std::max(bottom,uv[i][1]);}if(left==right||top==bottom)return false;
  auto& dst=out.faces[new_face];dst.uv=face.uv;dst.precise_uv=face.precise_uv;dst.uv_q4=face.uv_q4;dst.cull=face.cull&&!box.rotation.present;dst.tile=tiles[old];dst.uv_corners=0;visible=true;
  for(unsigned i=0;i<4;++i){auto at=std::find(trans.begin(),trans.end(),canonical[i]);if(at==trans.end())return false;const auto original=size_t(at-trans.begin());auto pair=uv[t.uvlock?i:original];bool l=pair[0]==left,b=pair[1]==bottom;unsigned code=b?(l?0:1):(l?3:2);dst.uv_corners|=uint8_t(((code+face.rotation)&3u)<<(2*i));
   if(box.rotation.present){Point transformed;if(!rotated_point(pts[original],box.rotation,t,transformed))return false;for(unsigned j=0;j<3;++j){out.transformed[new_face*4+i][j]=int16_t(transformed[j]);out.overhang|=transformed[j]<0||transformed[j]>unit;}}
  }
  if(box.rotation.present){const auto* q=out.transformed.data()+new_face*4;Point a{},b{};for(unsigned i=0;i<3;++i){a[i]=q[1][i]-q[0][i];b[i]=q[3][i]-q[0][i];}if(a[1]*b[2]-a[2]*b[1]==0&&a[2]*b[0]-a[0]*b[2]==0&&a[0]*b[1]-a[1]*b[0]==0)return false;}
 }
 return visible;
}

}
bool ModMaterialAtlas::initialize(unsigned side) {
    if(side!=256&&side!=512)return false;
    TextureAtlas fresh;
    if(!fresh.initialize(side,16))return false;
    auto fallback=diagnostic_tile(0);
    if(!fresh.insert(0,fallback.data(),fallback.size()))return false;
    atlas_=std::move(fresh);
    states_.clear();textures_.clear();elements_.clear();
    element_count_=0;alpha_.assign(atlas_.capacity(),ModAlpha::opaque);
    return true;
}
bool ModMaterialAtlas::bind(uint32_t state,const ModAssetCatalog& catalog,std::string_view block,
                            std::string_view properties,ModRasterLoader load,void* ctx) {
    if(!load||!atlas_.side()||bound_states()>=4096||states_.count(state)||elements_.count(state))return false;
    ModVariantTransform transform;auto model=catalog.block_model_id(block,properties,&transform);
    if(!model||transform.rotated())return false;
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
    ModVariantTransform transform;auto model=catalog.block_model_id(block,properties,&transform);
    if(!model)return false;
    if(!transform.rotated()){std::vector<ResolvedModElement> check;if(!catalog.resolve_elements(*model,check))return false;}
    return bind_models(state,catalog,{{*model,transform}},load,ctx);
}
bool ModMaterialAtlas::bind_models(uint32_t state,const ModAssetCatalog& catalog,const std::vector<ModSelectedModel>& models,ModRasterLoader load,void* ctx){
    if(!load||!atlas_.side()||models.empty()||models.size()>32||bound_states()>=4096||states_.count(state)||elements_.count(state))return false;
    std::vector<ModAtlasElement> geometry;std::vector<Pending> pending;
    for(const auto& selected:models){const auto& model=selected.model;const auto& transform=selected.transform;
        if(transform.x>3||transform.y>3||transform.z>3)return false;
        std::vector<ResolvedModElement> resolved;
        if(!catalog.resolve_elements(model,resolved)){ResolvedModElement cube;cube.to={16,16,16};for(unsigned i=0;i<6;++i){auto* tex=catalog.resolve_cube_face(model,int(i/2),i%2?1:-1);if(!tex)return false;cube.faces[i]={{0,0,16,16},tex,true};}resolved.push_back(cube);}
        if(resolved.empty()||resolved.size()>8192-element_count_-geometry.size()||resolved.size()+geometry.size()>256)return false;
        for(const auto& box:resolved){ModAtlasElement out{};std::array<uint32_t,6> tiles{};
            for(size_t i=0;i<6;++i){const auto& face=box.faces[i];if(face.texture&&!stage(face.texture,atlas_,textures_,pending,load,ctx,tiles[i]))return false;}
            if(!transform_geometry(out,box,transform,tiles))return false;
            geometry.push_back(out);
        }
    }
    if(!commit(atlas_,textures_,alpha_,pending))return false;
    element_count_+=geometry.size();elements_.emplace(state,std::move(geometry));return true;
}
size_t ModMaterialAtlas::retained_bytes_estimate()const{
    size_t n=sizeof(*this)+atlas_.pixels().capacity()+alpha_.capacity()*sizeof(ModAlpha)+atlas_.count()*128+states_.size()*128;
    for(const auto& row:textures_)n+=128+row.first.capacity();
    for(const auto& row:elements_){n+=128+row.second.capacity()*sizeof(ModAtlasElement);for(const auto& element:row.second)n+=element.transformed.capacity()*sizeof(std::array<int16_t,3>);}
    return n;
}
const std::vector<ModAtlasElement>* ModMaterialAtlas::geometry(uint32_t state) const {
    auto s=elements_.find(state);
    return s==elements_.end()?nullptr:&s->second;
}
ModAlpha ModMaterialAtlas::alpha(uint32_t tile) const {
    return tile<atlas_.count()&&tile<alpha_.size()?alpha_[tile]:ModAlpha::opaque;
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
