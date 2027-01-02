#include "actor_scale.hpp"
#include "actor_skins.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string_view>
namespace mc {
namespace {
bool u8(std::istream& i,uint8_t& v){int x=i.get();if(x<0)return false;v=uint8_t(x);return true;}
bool u16(std::istream& i,uint16_t& v){uint8_t a,b;if(!u8(i,a)||!u8(i,b))return false;v=uint16_t(a|(unsigned(b)<<8));return true;}
bool u32(std::istream& i,uint32_t& v){uint16_t a,b;if(!u16(i,a)||!u16(i,b))return false;v=uint32_t(a)|(uint32_t(b)<<16);return true;}
bool name(std::istream& in,std::string& s){
 uint8_t n;if(!u8(in,n)||n<11||n>64)return false;s.resize(n);
 if(!in.read(s.data(),n)||s.compare(0,10,"minecraft:")!=0)return false;
 return std::all_of(s.begin()+10,s.end(),[](char c){return (c>='a'&&c<='z')||c=='_';});
}
using P=std::array<double,3>;
P rotate_y(P p,double rad){const double c=std::cos(rad),s=std::sin(rad);return {p[0]*c+p[2]*s,p[1],-p[0]*s+p[2]*c};}
P rotate_x(P p,double rad){const double c=std::cos(rad),s=std::sin(rad);return {p[0],p[1]*c-p[2]*s,p[1]*s+p[2]*c};}
P rotate_z(P p,double rad){const double c=std::cos(rad),s=std::sin(rad);return {p[0]*c-p[1]*s,p[0]*s+p[1]*c,p[2]};}
constexpr double radians=3.14159265358979323846/180.;
}
bool sort_translucent_actor_faces(std::vector<TexturedVertex>& v,Vec3 direction){
 if(v.size()%6||v.size()>4096||!std::isfinite(direction.x)||!std::isfinite(direction.y)||!std::isfinite(direction.z))return false;
 struct Face{float depth;size_t offset;};std::vector<Face> order;order.reserve(v.size()/6);
 for(size_t i=0;i<v.size();i+=6){double d=0;for(size_t n=0;n<6;++n){const auto& a=v[i+n];d+=a.x*direction.x+a.y*direction.y+a.z*direction.z;}
  if(!std::isfinite(d))return false;
  order.push_back({float(d),i});}
 std::stable_sort(order.begin(),order.end(),[](auto& a,auto& b){return a.depth>b.depth;});
 std::vector<TexturedVertex> sorted;sorted.reserve(v.size());for(auto face:order)sorted.insert(sorted.end(),v.begin()+face.offset,v.begin()+face.offset+6);v.swap(sorted);return true;
}
bool ActorSkinCatalog::load(std::istream& in,uint32_t expected){
 char h[4];uint32_t protocol;uint8_t models,gear;uint16_t tiles;
 if(!expected||!in.read(h,4)||h[0]!='V'||h[1]!='A'||h[2]!='E'||(h[3]!='1'&&h[3]!='2')||!u32(in,protocol)||protocol!=expected||!u8(in,models)||!models||models>192||!u8(in,gear)||gear>64||!u16(in,tiles)||!tiles||tiles>3136)return false;
 ActorSkinCatalog fresh;fresh.models_.resize(models);fresh.gear_.resize(gear);
 auto face=[&](auto& ids){for(auto& id:ids)if(!u16(in,id)||id>=tiles)return false;return true;};
 for(auto& m:fresh.models_){
  uint8_t count;if(!name(in,m.name)||!u16(in,m.height_mm)||m.height_mm<200||m.height_mm>16000||!u8(in,m.nominal_height)||!m.nominal_height||m.nominal_height>64||!u8(in,count)||!count||count>16)return false;
  m.parts.resize(count);unsigned roles=0;
  auto coords=[&](auto& p){for(auto& n:p){uint8_t v;if(!u8(in,v))return false;int k=v>=128?int(v)-256:v;if(k< -48||k>64)return false;n=int8_t(k);}return true;};
  for(auto& p:m.parts){
   if(!coords(p.lo)||!coords(p.hi)||!coords(p.pivot)||!u8(in,p.group)||p.group>5||!u8(in,p.role)||p.role>15||!face(p.tiles))return false;
   if(roles&(1u<<p.role))return false;
   roles|=1u<<p.role;for(unsigned i=0;i<3;i++)if(p.lo[i]>=p.hi[i])return false;
  }
 }
 std::sort(fresh.models_.begin(),fresh.models_.end(),[](const auto& a,const auto& b){return a.name<b.name;});
 for(size_t i=1;i<fresh.models_.size();i++)if(fresh.models_[i-1].name==fresh.models_[i].name)return false;
 for(auto& g:fresh.gear_){
  uint8_t n;if(!u32(in,g.item)||!g.item||!u8(in,g.slot)||g.slot<2||g.slot>5||!u8(in,n)||!n||n>3)return false;
  if(h[3]=='2'&&(!u8(in,g.flags)||g.flags>2))return false;
  if(g.flags==1&&(!u32(in,g.default_tint)||g.default_tint>0xffffffu))return false;
  if(g.flags==2&&(g.slot!=4||n!=2))return false;
  g.parts.resize(n);unsigned roles=0;
  for(auto& p:g.parts){
   if(!u8(in,p.role)||(g.flags==2?(p.role<6||p.role>7):p.role>5)||(roles&(1u<<p.role))||!face(p.tiles))return false;
   if(g.flags==1&&!face(p.second))return false;
   roles|=1u<<p.role;
  }
 }
 for(size_t i=1;i<fresh.gear_.size();i++)if(fresh.gear_[i-1].item>=fresh.gear_[i].item)return false;
 fresh.skin_base_=tiles;fresh.skin_capacity_=tiles+skin_slots*72<=3136;
 fresh.item_base_=tiles+(fresh.skin_capacity_?skin_slots*72:0);
 fresh.item_capacity_=fresh.item_base_+item_slots<=3136;
 const unsigned base_total=fresh.item_base_+(fresh.item_capacity_?item_slots:0);
 if(!fresh.atlas_.initialize(base_total<=196?256:base_total<=784?512:1024,16))return false;
 fresh.trim_base_=uint16_t(base_total);fresh.trim_capacity_=uint16_t(std::min<size_t>(trim_slots,fresh.atlas_.capacity()-base_total));
 fresh.display_base_=uint16_t(base_total+fresh.trim_capacity_);
 fresh.display_capacity_=uint16_t(std::min<size_t>(display_slots,fresh.atlas_.capacity()-fresh.display_base_));
 fresh.map_base_=uint16_t(fresh.display_base_+fresh.display_capacity_);fresh.map_capacity_=unsigned(std::min<size_t>(map_cache_slots,(fresh.atlas_.capacity()-fresh.map_base_)/map_slots));
 const unsigned total=fresh.map_base_+fresh.map_capacity_*map_slots;
 fresh.alpha_.resize(total);std::array<uint8_t,1024> pixel{};
 for(unsigned i=0;i<tiles;i++){
  if(!in.read(reinterpret_cast<char*>(pixel.data()),pixel.size())||!fresh.atlas_.insert(i,pixel.data(),pixel.size()))return false;
  bool blend=false;for(size_t k=3;k<pixel.size();k+=4)blend|=pixel[k]!=0&&pixel[k]!=255;
  fresh.alpha_[i]=blend;
 }
 if(in.peek()!=EOF||in.bad())return false;
 pixel.fill(0);for(unsigned i=tiles;i<total;++i)if(!fresh.atlas_.insert(i,pixel.data(),pixel.size()))return false;
 *this=std::move(fresh);return true;
}

bool ActorSkinCatalog::attach_world_art(const WorldActorArt& art){
 if(art_count_||art.paintings()==0||art.tiles().empty()||art.tiles().size()>512||atlas_.count()+art.tiles().size()>atlas_.capacity())return false;
 const unsigned base=unsigned(atlas_.count()),count=unsigned(art.tiles().size());
 if(art.back_tile()>=count||art.orb_tile()+16u!=count)return false;
 alpha_.resize(base+count);
 for(unsigned i=0;i<count;++i){const auto& pixels=art.tiles()[i];if(!atlas_.insert(base+i,pixels.data(),pixels.size()))return false;
  bool blend=false;for(unsigned p=3;p<pixels.size();p+=4)blend|=pixels[p]!=0&&pixels[p]!=255;alpha_[base+i]=blend;}
 art_base_=uint16_t(base);art_count_=uint16_t(count);painting_back_=uint16_t(base+art.back_tile());orb_base_=uint16_t(base+art.orb_tile());++revision_;return true;
}
ActorSkinMesh ActorSkinCatalog::painting_mesh(const PaintingArt& art,unsigned direction,Vec3 center,Vec3 camera,size_t max)const{
 ActorSkinMesh out;auto& m=out.mesh;
 if(!art_count_||direction<2||direction>5||!art.width||!art.height||art.width>4||art.height>4||unsigned(art.first)+unsigned(art.width)*art.height>unsigned(painting_back_-art_base_))return out;
 const P origin={center.x-camera.x,center.y-camera.y,center.z-camera.z};for(auto d:origin)if(!std::isfinite(d)||std::abs(d)>64)return out;
 const P normal=direction==2?P{0,0,-1}:direction==3?P{0,0,1}:direction==4?P{-1,0,0}:P{1,0,0};const P right={normal[2],0,-normal[0]};
 std::vector<TexturedVertex> blend;max=std::min<size_t>(480,max);
 auto quad=[&](uint16_t tile,P a,P b,P c,P d,float shade){AtlasRect r{};if(tile>=alpha_.size()||!atlas_.find(tile,r)||m.vertices.size()+blend.size()+6>max)return false;
  auto& v=alpha_[tile]?blend:m.vertices;const P points[]={a,b,c,d};const float u[]={r.u0,r.u1,r.u1,r.u0},t[]={1-r.v1,1-r.v1,1-r.v0,1-r.v0};
  for(auto index:{0,1,2,0,2,3}){const auto& p=points[index];v.push_back({float(p[0]),float(p[1]),float(p[2]),shade,shade,shade,1,u[index],t[index]});}++m.stats.quads;++m.stats.faces;return true;};
 auto pos=[&](double x,double y,double n){return P{origin[0]+right[0]*x+normal[0]*n,origin[1]+y,origin[2]+right[2]*x+normal[2]*n};};
 constexpr double depth=1./32.;const double left=-art.width*.5,top=art.height*.5;
 for(unsigned y=0;y<art.height;++y)for(unsigned x=0;x<art.width;++x){const double l=left+x,h=top-y,b=h-1,r=l+1.;const auto tile=uint16_t(art_base_+art.first+y*art.width+x);
  if(!quad(tile,pos(l,b,depth),pos(r,b,depth),pos(r,h,depth),pos(l,h,depth),1)||
     !quad(painting_back_,pos(r,b,-depth),pos(l,b,-depth),pos(l,h,-depth),pos(r,h,-depth),.75f))return {};
  if(x==0&&!quad(painting_back_,pos(l,b,-depth),pos(l,b,depth),pos(l,h,depth),pos(l,h,-depth),.8f))return {};
  if(x+1==art.width&&!quad(painting_back_,pos(r,b,depth),pos(r,b,-depth),pos(r,h,-depth),pos(r,h,depth),.8f))return {};
  if(y==0&&!quad(painting_back_,pos(l,h,depth),pos(r,h,depth),pos(r,h,-depth),pos(l,h,-depth),1))return {};
  if(y+1==art.height&&!quad(painting_back_,pos(l,b,-depth),pos(r,b,-depth),pos(r,b,depth),pos(l,b,depth),.55f))return {};
 }
 m.stats.opaque_vertices=m.vertices.size();m.vertices.insert(m.vertices.end(),blend.begin(),blend.end());out.supported=true;return out;
}
ActorSkinMesh ActorSkinCatalog::experience_orb_mesh(unsigned sprite,Vec3 center,Vec3 camera,uint64_t now)const{
 ActorSkinMesh out;auto& m=out.mesh;if(!art_count_||sprite>=16)return out;
 const auto tile=uint16_t(orb_base_+sprite);AtlasRect rect{};if(!atlas_.find(tile,rect))return out;
 P origin={center.x-camera.x,center.y-camera.y+.12,center.z-camera.z};const double length=std::sqrt(origin[0]*origin[0]+origin[1]*origin[1]+origin[2]*origin[2]);if(!std::isfinite(length)||length<.05||length>32)return out;
 const double h=std::sqrt(origin[0]*origin[0]+origin[2]*origin[2]);if(h<.001)return out;const P right={-origin[2]/h,0,origin[0]/h};const P normal={-origin[0]/length,-origin[1]/length,-origin[2]/length};const P up={normal[1]*right[2]-normal[2]*right[1],normal[2]*right[0]-normal[0]*right[2],normal[0]*right[1]-normal[1]*right[0]};
 const float red=float(.55+.35*std::sin(double(now%4000)*.00157)),blue=.25f;const double half=.125;
 const double x[]={-half,half,half,-half},y[]={-half,-half,half,half};const float u[]={rect.u0,rect.u1,rect.u1,rect.u0},v[]={1-rect.v1,1-rect.v1,1-rect.v0,1-rect.v0};
 for(auto i:{0,1,2,0,2,3})m.vertices.push_back({float(origin[0]+x[i]*right[0]+y[i]*up[0]),float(origin[1]+x[i]*right[1]+y[i]*up[1]),float(origin[2]+x[i]*right[2]+y[i]*up[2]),red,1,blue,1,u[i],v[i]});
 m.stats.faces=m.stats.quads=1;m.stats.opaque_vertices=alpha_[tile]?0:6;out.supported=true;out.pose_approximate=true;return out;
}

bool ActorSkinCatalog::install_skin(unsigned slot,const PlayerSkinPixels& pixels,bool slim){
 if(!skin_capacity_||slot>=skin_slots||(pixels.height!=32&&pixels.height!=64))return false;
 const bool legacy=pixels.height==32;slim=slim&&!legacy;
 for(unsigned layer=0;layer<2;++layer)for(unsigned role=0;role<6;++role){
  const int widths[]={8,8,slim?3:4,slim?3:4,4,4},heights[]={8,12,12,12,12,12},depths[]={8,4,4,4,4,4};
  const int bases[6][2]={{0,0},{16,16},{32,48},{40,16},{16,48},{0,16}};
  const int outer[6][2]={{32,0},{16,32},{48,48},{40,32},{0,48},{0,32}};
  const bool mirrored=legacy&&(role==2||role==4);
  const unsigned src_role=mirrored?role+1:role;
  const auto* origin=layer?outer[src_role]:bases[src_role];
  const int u=origin[0],v=origin[1],w=widths[role],h=heights[role],d=depths[role];
  const int rect[6][4]={{u,v+d,u+d,v+d+h},{u+d+w,v+d,u+d+w+d,v+d+h},
      {u+d+w,v,u+d+w+w,v+d},{u+d,v,u+d+w,v+d},
      {u+d,v+d,u+d+w,v+d+h},{u+d+w+d,v+d,u+2*d+2*w,v+d+h}};
  for(unsigned face=0;face<6;++face){
   ModTexturePixels tile{};bool blend=false;
   const auto& rects=rect[mirrored&&face<2?1-face:face];
   if(!legacy||!layer||role==0){
    if(rects[2]>64||rects[3]>int(pixels.height))return false;
    for(int y=0;y<16;++y)for(int x=0;x<16;++x){
     const int sx=rects[0]+(2*(mirrored?15-x:x)+1)*(rects[2]-rects[0])/32;
     const int sy=rects[1]+(2*y+1)*(rects[3]-rects[1])/32;
     const auto* p=pixels.rgba.data()+(sy*64+sx)*4;
     auto* dst=tile.data()+(y*16+x)*4;std::copy_n(p,4,dst);
     if(!layer)dst[3]=255;
     blend|=dst[3]!=0&&dst[3]!=255;
    }
   }
   const unsigned id=skin_base_+slot*72+layer*36+role*6+face;
   if(!atlas_.replace16(id,tile.data(),tile.size()))return false;
   alpha_[id]=blend;
  }
 }
 skin_ready_[slot]=true;skin_slim_[slot]=slim;skin_legacy_[slot]=legacy;++revision_;return true;
}
int ActorSkinCatalog::item_tile(uint32_t item,const ModTexturePixels& pixels,bool block_swatch){
 if(!item||!item_capacity_)return -1;
 // Detect pack overrides between frames without embedding any proprietary
 // pixels in the catalog or trusting caller-provided item equality.
 uint32_t hash=2166136261u;for(auto b:pixels)hash=(hash^b)*16777619u;
 hash=(hash^uint32_t(block_swatch))*16777619u;
 for(unsigned i=0;i<item_slots;i++)if(item_ids_[i]==item&&item_hashes_[i]==hash){
  item_used_[i]=true;return item_base_+i;
 }
 for(unsigned i=0;i<item_slots;i++){
  unsigned k=(item_next_+i)%item_slots;if(item_used_[k])continue;
  const auto tile=item_base_+k;
  if(!atlas_.replace16(tile,pixels.data(),pixels.size()))return -1;
  bool blend=false;for(size_t n=3;n<pixels.size();n+=4)blend|=pixels[n]!=0&&pixels[n]!=255;
  alpha_[tile]=blend;item_used_[k]=true;item_ids_[k]=item;item_hashes_[k]=hash;item_next_=(k+1)%item_slots;
  ++revision_;return tile;
 }
 return -1;
}
int ActorSkinCatalog::trim_tile(const ModTexturePixels& pixels){
 if(!trim_capacity_)return -1;
 uint32_t hash=2166136261u;for(auto b:pixels)hash=(hash^b)*16777619u;
 auto equal=[&](unsigned slot){AtlasRect rect{};if(!atlas_.find(trim_base_+slot,rect))return false;
  for(unsigned y=0;y<16;++y){const auto* row=atlas_.pixels().data()+((rect.y+y)*atlas_.side()+rect.x)*4;
   if(std::memcmp(row,pixels.data()+y*64,64))return false;}return true;};
 for(unsigned i=0;i<trim_capacity_;++i)if(trim_valid_[i]&&trim_hashes_[i]==hash&&equal(i)){trim_used_[i]=true;return trim_base_+i;}
 for(unsigned n=0;n<trim_capacity_;++n){const unsigned k=(trim_next_+n)%trim_capacity_;if(trim_used_[k])continue;
  const unsigned id=trim_base_+k;if(!atlas_.replace16(id,pixels.data(),pixels.size()))return -1;
  alpha_[id]=false;trim_valid_[k]=trim_used_[k]=true;trim_hashes_[k]=hash;trim_next_=(k+1)%trim_capacity_;++revision_;return id;}
 return -1;
}
int ActorSkinCatalog::display_tile(const ModTexturePixels& pixels){
 if(!display_capacity_)return -1;
 uint32_t hash=2166136261u;for(auto b:pixels)hash=(hash^b)*16777619u;
 auto equal=[&](unsigned slot){AtlasRect rect{};if(!atlas_.find(display_base_+slot,rect))return false;
  for(unsigned y=0;y<16;++y){const auto* row=atlas_.pixels().data()+((rect.y+y)*atlas_.side()+rect.x)*4;if(std::memcmp(row,pixels.data()+y*64,64))return false;}return true;};
 for(unsigned i=0;i<display_capacity_;++i)if(display_valid_[i]&&display_hashes_[i]==hash&&equal(i)){display_used_[i]=true;return display_base_+i;}
 for(unsigned n=0;n<display_capacity_;++n){const unsigned k=(display_next_+n)%display_capacity_;if(display_used_[k])continue;
  const unsigned id=display_base_+k;if(!atlas_.replace16(id,pixels.data(),pixels.size()))return -1;
  bool blend=false;for(unsigned i=3;i<pixels.size();i+=4)blend|=pixels[i]!=0&&pixels[i]!=255;
  alpha_[id]=blend;display_valid_[k]=display_used_[k]=true;display_hashes_[k]=hash;display_next_=(k+1)%display_capacity_;++revision_;return id;}
 return -1;
}
bool ActorSkinCatalog::bind_trim(const ArmorTrimCatalog& catalog,std::string_view pattern,std::string_view material,std::string_view armor_item,uint32_t item,unsigned slot,ActorTrimLayers& out){
 if(slot<2||slot>5||!item||!trim_capacity_||!catalog.patterns())return false;
 const auto gear=std::lower_bound(gear_.begin(),gear_.end(),item,[](const auto& a,uint32_t b){return a.item<b;});
 if(gear==gear_.end()||gear->item!=item||gear->slot!=slot||gear->flags==2)return false;
 ActorTrimLayers next;ModTexturePixels pixels{};
 for(const auto& part:gear->parts){if(part.role>5)return false;
  for(unsigned face=0;face<6;++face){if(!catalog.tile(pattern,material,armor_item,slot,part.role,face,pixels))return false;
   const int tile=trim_tile(pixels);if(tile<0)return false;next.tiles[part.role][face]=uint16_t(tile);}
  next.role_mask|=uint8_t(1u<<part.role);
 }
 out=next;return true;
}
bool ActorSkinCatalog::map_cached(uint32_t id,uint64_t revision,uint64_t connection,uint64_t world,unsigned slot)const noexcept{
 if(slot>=map_capacity_)return false;
 const auto& map=maps_[slot];return map.valid&&map.id==id&&map.revision==revision&&map.connection==connection&&map.world==world;
}
bool ActorSkinCatalog::bind_map(uint32_t id,uint64_t revision,uint64_t connection,uint64_t world,const MapVisualPixels& map,const MapPresentedPixels* presentation,unsigned slot){
 if(slot>=map_capacity_||!map.known.any())return false;
 if(map_cached(id,revision,connection,world,slot))return true;
 auto& binding=maps_[slot];binding.valid=false;bool changed=false;
 for(unsigned ty=0;ty<8;++ty)for(unsigned tx=0;tx<8;++tx){ModTexturePixels pixels{};
  for(unsigned y=0;y<16;++y)for(unsigned x=0;x<16;++x){const unsigned gx=tx*16+x,gy=ty*16+y,index=gy*128+gx;auto* p=pixels.data()+(y*16+x)*4;
   if(presentation)std::copy_n(presentation->rgba.data()+index*4,4,p);
   else if(map.known.test(index)&&map.rgba[index*4+3])std::copy_n(map.rgba.data()+index*4,4,p);
   else if(map.known.test(index)){p[0]=226;p[1]=212;p[2]=174;p[3]=255;} // neutral paper for actual transparent NONE
   else{const bool stripe=((gx/8)^(gy/8))&1;p[0]=stripe?201:212;p[1]=stripe?188:199;p[2]=stripe?158:169;p[3]=255;} // explicitly unknown, not invented terrain
  }
  const unsigned tile=map_base_+slot*map_slots+ty*8+tx;AtlasRect rect{};if(!atlas_.find(tile,rect))return false;bool equal=true;
  for(unsigned y=0;y<16;++y)if(std::memcmp(atlas_.pixels().data()+((rect.y+y)*atlas_.side()+rect.x)*4,pixels.data()+y*64,64)){equal=false;break;}
  if(!equal){if(!atlas_.replace16(tile,pixels.data(),pixels.size()))return false;changed=true;}alpha_[tile]=false;
 }
 binding={true,id,revision,connection,world};if(changed)++revision_;return true;
}
ActorSkinMesh ActorSkinCatalog::build(const ActorSkinInput& input,Vec3 camera,size_t max_vertices)const{
 ActorSkinMesh out;auto& m=out.mesh;
 if(!input.exact_name||(!input.default_adult_scale_verified&&!input.allow_visual_default)||!std::isfinite(input.yaw)||!std::isfinite(input.head_yaw)||!std::isfinite(input.walk_phase)||!std::isfinite(input.head_pitch)||!std::isfinite(input.attack)||!std::isfinite(input.hurt)||!valid_actor_scale779(input.scale_multiplier))return out;
 const std::string_view type(input.exact_name);
 if(type=="minecraft:evoker_fangs"&&(!std::isfinite(input.effect_progress)||input.effect_progress<0||input.effect_progress>=1)){out.supported=true;out.hidden=true;return out;}
 const char* model_name=input.exact_name;
 if(input.animal_variant!=AnimalAppearance::temperate){
  const bool cold=input.animal_variant==AnimalAppearance::cold;
  if(type=="minecraft:cow")model_name=cold?"minecraft:cow_cold":"minecraft:cow_warm";
  else if(type=="minecraft:pig")model_name=cold?"minecraft:pig_cold":"minecraft:pig_warm";
  else if(type=="minecraft:chicken")model_name=cold?"minecraft:chicken_cold":"minecraft:chicken_warm";
 }
 if(input.named_variant){const std::string_view chosen(input.named_variant);if(chosen.size()>type.size()+1&&chosen.substr(0,type.size())==type&&chosen[type.size()]=='_')model_name=input.named_variant;}
 auto find=[&](const char* n){return std::lower_bound(models_.begin(),models_.end(),n,[](const auto& a,const char* b){return a.name<b;});};
 auto model=find(model_name);if(model==models_.end()||model->name!=model_name)model=find(input.exact_name);
 if(model==models_.end()||(model->name!=model_name&&model->name!=input.exact_name))return out;
 const P origin={input.position.x-camera.x,input.position.y-camera.y,input.position.z-camera.z};
 for(double p:origin)if(!std::isfinite(p)||std::abs(p)>64)return out;
 max_vertices=std::min<size_t>(max_vertices,4096);const bool player=type=="minecraft:player",stand=type=="minecraft:armor_stand",sheep=type=="minecraft:sheep",
 humanoid=player||type=="minecraft:mannequin"||type=="minecraft:zombie"||type=="minecraft:skeleton"||type=="minecraft:husk"||type=="minecraft:stray"||stand||
 type=="minecraft:drowned"||type=="minecraft:frostbite"||type=="minecraft:zombified_piglin"||type=="minecraft:piglin"||type=="minecraft:piglin_brute"||
 type=="minecraft:wither_skeleton"||type=="minecraft:bogged"||type=="minecraft:parched"||type=="minecraft:giant"||type=="minecraft:warden"||type=="minecraft:copper_golem";
 double yscale=1.;unsigned pose=0;uint8_t flags=0;out.pose_approximate=!input.default_adult_scale_verified;
 if(input.survival&&input.survival->visual.pose_known){
  pose=input.survival->visual.pose;
  if(player&&pose==5){yscale=1.5/1.8;out.pose_approximate=true;}
  else if(pose!=0)out.pose_approximate=true;
 }else out.pose_approximate=true;
 if(input.survival&&input.survival->visual.flags_known){
  flags=input.survival->visual.flags;
  if(flags&0x20){out.hidden=true;out.supported=true;return out;}
 }
 const bool custom=player&&input.skin_slot>=0&&skin_available(unsigned(input.skin_slot));
 const bool baby=input.baby_known&&input.baby&&!player;
 const bool small=stand&&input.armor_stand_flags_known&&(input.armor_stand_flags&1);
 const double scale=model->height_mm/(1000.*model->nominal_height)*(baby||small?.5:1.)*input.scale_multiplier;
 if(baby||small||input.scale_multiplier!=1.f)out.pose_approximate=true;
 const float wool[16][3]={{1,1,1},{.92f,.45f,.13f},{.75f,.25f,.76f},{.36f,.69f,.84f},{.96f,.80f,.17f},
  {.51f,.79f,.13f},{.91f,.52f,.64f},{.35f,.38f,.39f},{.62f,.64f,.62f},{.18f,.52f,.58f},{.49f,.24f,.69f},
  {.23f,.31f,.68f},{.46f,.29f,.19f},{.31f,.44f,.13f},{.69f,.19f,.17f},{.12f,.13f,.15f}};
 const double body=(180.-input.yaw)*radians,head=(input.yaw-input.head_yaw)*radians;
 const bool sprinting=input.sprinting||(flags&8);
 const bool resting=input.riding||input.rest_pose==ActorRestPose::sitting||input.rest_pose==ActorRestPose::lying||input.rest_pose==ActorRestPose::rolling||input.rest_pose==ActorRestPose::on_back;
 const double swing=input.moving&&!resting?std::sin(input.walk_phase)*(sprinting?.86:.55):0;
 const double ambient=input.ambient_phase_known&&std::isfinite(input.ambient_phase)?input.ambient_phase:input.walk_phase;
 if(input.rest_pose!=ActorRestPose::standing||input.riding)out.pose_approximate=true;
 const double attack=std::clamp(double(input.attack),0.,1.);
 const double hurt=std::clamp(double(input.hurt),0.,1.);
 const double pitch=std::clamp(double(input.head_pitch),-90.,90.)*radians;
 const bool flat=player&&(pose==1||pose==2||pose==3||pose==4||pose==7);
 std::vector<TexturedVertex> blended;out.supported=true;
 auto emit=[&](const Part& part,const std::array<uint16_t,6>& tiles,double inflate,std::array<float,3> modulation={1,1,1}){
  for(int axis=0;axis<3;axis++)for(int dir:{-1,1}){
   auto tile=tiles[axis*2+(dir>0)];AtlasRect rect;if(!atlas_.find(tile,rect))return false;
   if(m.vertices.size()+blended.size()+6>max_vertices)return false;
   P q[4]{};const unsigned u=(axis+1)%3,v=(axis+2)%3;
   const double lo_u=part.lo[u]-inflate,hi_u=part.hi[u]+inflate,lo_v=part.lo[v]-inflate,hi_v=part.hi[v]+inflate;
   for(auto& p:q)p[axis]=dir>0?part.hi[axis]+inflate:part.lo[axis]-inflate;
   q[0][u]=q[3][u]=lo_u;q[1][u]=q[2][u]=hi_u;q[0][v]=q[1][v]=lo_v;q[2][v]=q[3][v]=hi_v;
   // Actual cropped source rectangle, independent canonical face UV basis.
   float us[4],vs[4];
   for(unsigned k=0;k<4;k++){
    bool right=false,top=false;
    if(axis==0){right=(q[k][2]>(lo_v+hi_v)*.5)==(dir<0);top=q[k][1]>(lo_u+hi_u)*.5;}
    else if(axis==1){right=q[k][0]>(lo_v+hi_v)*.5;top=(q[k][2]>(lo_u+hi_u)*.5)==(dir<0);}
    else{right=(q[k][0]>(lo_u+hi_u)*.5)==(dir>0);top=q[k][1]>(lo_v+hi_v)*.5;}
    us[k]=right?rect.u1:rect.u0;vs[k]=1.f-(top?rect.v0:rect.v1);
   }
   for(auto& p:q){
    for(unsigned j=0;j<3;j++)p[j]-=part.pivot[j];
    const unsigned joint_role=stand&&(part.role==7||part.role==8)?1:part.role;
    if(stand&&joint_role<6&&(input.joint_mask&(1u<<joint_role))){
     auto joint=input.joint_pose[joint_role];if(!std::isfinite(joint[0])||!std::isfinite(joint[1])||!std::isfinite(joint[2]))return false;
     p=rotate_x(p,std::remainder(double(joint[0]),360.)*radians);
     p=rotate_y(p,std::remainder(double(joint[1]),360.)*radians);
     p=rotate_z(p,std::remainder(double(joint[2]),360.)*radians);
    }else if(type=="minecraft:evoker_fangs"&&part.role>0){
     // Independent jaw articulation during the observed attack envelope.
     const double close=std::clamp((double(input.effect_progress)-.16)*6.,0.,1.);
     const double side=(part.role==1||part.role==3)?1.:-1.;p=rotate_z(p,side*.8*(1.-close));
    }else if(part.group==1){p=rotate_x(p,pitch);p=rotate_y(p,head);}
    else if(part.group==6&&(part.role==6||part.role==7)){
     // Independent hinged wing approximation, folded normally, spread while
     // the actual observed player pose is fall-flying.
     const double side=part.role==6?-1.:1.;
     p=rotate_y(p,side*(pose==1?.18:.65));
     p=rotate_z(p,side*(pose==1?.62:.16));
     p=rotate_x(p,pose==1?.32:.08);
    }else if((type=="minecraft:blaze"||type=="minecraft:breeze")&&part.role>0){
     p=rotate_y(p,ambient*(part.role<5?1.:part.role<9?-.65:.4));
    }else if((type=="minecraft:bat"||type=="minecraft:phantom"||type=="minecraft:parrot")&&(part.role==2||part.role==3)){
     p=rotate_z(p,(part.role==2?-1.:1.)*.65*std::sin(ambient*4.));
    }else if(type=="minecraft:ender_dragon"&&(part.role==3||part.role==4)){
     p=rotate_z(p,(part.role==3?-1.:1.)*.3*std::sin(ambient*1.6));
    }else if((type=="minecraft:allay"||type=="minecraft:vex")&&(part.role==6||part.role==7)){
     p=rotate_y(p,(part.role==6?-1.:1.)*.65*std::sin(ambient*5.));
    }else if(type=="minecraft:bee"&&(part.role==3||part.role==4)){
     p=rotate_z(p,(part.role==3?1.:-1.)*(.2+.65*std::sin(ambient*7.)));
    }    else if(part.group>=2){
     double limb=(part.group==2||part.group==5)?swing:-swing;
     if(humanoid&&(part.group==2||part.group==3)){
      const bool left=part.group==2;
      if(pose==3){limb=std::sin(input.walk_phase+(left?0.:3.141592653589793))*1.1-.7;}
      else if(pose==1)limb=.1;
      else if(input.airborne)limb+=.13;
      if(left==input.offhand_attack)limb-=attack*1.55;
      if(input.use_hand>=0&&left==(input.use_hand==1)){
        switch(input.use_pose){
        case HeldUsePose::eat:case HeldUsePose::drink:limb=-1.65+.14*std::sin(ambient*2);break;
        case HeldUsePose::block:limb=-1.15;break;
        case HeldUsePose::bow:case HeldUsePose::crossbow:case HeldUsePose::scope:limb=-1.45;break;
        case HeldUsePose::spear:limb=-2.2;break;
        default:limb=-.65;break;
        }
      }else if(input.use_hand>=0&&(input.use_pose==HeldUsePose::bow||input.use_pose==HeldUsePose::crossbow))limb=-1.45;
     }else if(input.riding&&humanoid&&(part.group==4||part.group==5)){
      // Observed vehicle relation controls a seated visual only. Keep the
      // server/interpolated actor origin itself unchanged; no guessed seat
      // offsets or local vehicle physics are introduced by this renderer.
      limb=-1.24;p=rotate_z(p,part.group==4?.19:-.19);
     }else if(player&&input.airborne&&!input.riding&&pose!=3)limb+=part.group==4?.2:-.25;
     if(resting&&part.role>=4&&part.role<=7)limb=input.rest_pose==ActorRestPose::lying?-.9:(part.role>=6?1.0:.2);
     if((type=="minecraft:iron_golem"||type=="minecraft:snow_golem")&&(part.group==2||part.group==3))limb-=attack*1.6;
     if(input.rest_pose==ActorRestPose::pouncing&&part.role>=4&&part.role<=7)limb=part.role>=6?.5:-.6;
     p=rotate_x(p,limb);
    }
    for(unsigned j=0;j<3;j++)p[j]+=part.pivot[j];
    if(type=="minecraft:evoker_fangs"){
     const double phase=input.effect_progress,emerge=std::min({1.,phase*8.,(1.-phase)*5.});p[1]=p[1]*emerge-1.2*(1.-emerge);
    }
    if(flat){
     // Horizontally prone models pivot near their centre of mass, retaining
     // a low clearance from their observed position. Sleeping, swimming,
     // gliding and death are distinct visual approximations.
     const double pivot=model->nominal_height*.5;
     p[1]-=pivot;
     if(pose==7)p=rotate_z(p,-1.50);
     else p=rotate_x(p,pose==2?-1.57:1.45);
     p[1]+=model->nominal_height*.15;
    }
    if(input.rest_pose==ActorRestPose::rolling||input.rest_pose==ActorRestPose::on_back){
     const double center=model->nominal_height*.5;p[1]-=center;
     p=rotate_x(p,input.rest_pose==ActorRestPose::on_back?3.141592653589793:ambient*1.6);p[1]+=center;
    }
    if(input.rest_pose==ActorRestPose::sitting)p[1]*=.82;
    else if(input.rest_pose==ActorRestPose::lying)p[1]*=.45;
    else if(input.rest_pose==ActorRestPose::crouching)p[1]*=.73;
    p=rotate_y(p,body);p[1]*=yscale;
    for(unsigned j=0;j<3;j++)p[j]=p[j]*scale+origin[j];
   }
   auto& sink=alpha_[tile]?blended:m.vertices;
   const float shade=axis==1?(dir==1?1.f:.55f):axis==0?.75f:.86f;
   const int pos[]={0,1,2,0,2,3},neg[]={0,2,1,0,3,2};auto* order=dir>0?pos:neg;
   const bool fleece=sheep&&part.role>=9;
   const bool collar=(type=="minecraft:wolf"||type=="minecraft:cat")&&part.role==12;
   const auto dye=unsigned(collar?input.collar_dye:input.sheep_dye)&15;
   const bool tinted=fleece||collar;
   const float red=shade*modulation[0]*(tinted?wool[dye][0]:1.f),green=shade*modulation[1]*(tinted?wool[dye][1]:1.f),blue=shade*modulation[2]*(tinted?wool[dye][2]:1.f);
   for(unsigned i=0;i<6;i++){auto k=order[i];auto p=q[k];sink.push_back({float(p[0]),float(p[1]),float(p[2]),std::min(1.f,red+float(hurt)*.4f),green*float(1.-hurt*.65),blue*float(1.-hurt*.65),1,us[k],vs[k]});}
   ++m.stats.faces;++m.stats.quads;
  }
  return true;
 };
 auto fail=[&](){out.supported=false;m.stats.complete=false;m.vertices.clear();};
 auto part_for=[&](Part p){if(custom&&skin_slim_[input.skin_slot]){
    if(p.role==2)++p.lo[0];else if(p.role==3)--p.hi[0];
 }return p;};
 for(auto& base:model->parts){
  if(sheep&&input.sheep_wool_known&&input.sheared&&base.role>=9)continue;
  if((type=="minecraft:wolf"||type=="minecraft:cat")&&base.role==12&&!(input.collar_known&&input.tamed))continue;
  if(type=="minecraft:snow_golem"&&base.role==8&&input.pumpkin_known&&!input.pumpkin)continue;
  if(stand&&input.armor_stand_flags_known){
   if((base.role==2||base.role==3)&&!(input.armor_stand_flags&4))continue;
   if(base.role==6&&(input.armor_stand_flags&8))continue;
  }
  auto p=part_for(base);auto tiles=p.tiles;
  if(custom)for(unsigned f=0;f<6;++f)tiles[f]=skin_base_+input.skin_slot*72+p.role*6+f;
  if(!emit(p,tiles,0)){fail();return out;}
 }
 if(custom)for(auto& base:model->parts){
  auto p=part_for(base);if((p.role==0&&!input.hat)||(p.role!=0&&skin_legacy_[input.skin_slot]))continue;
  auto tiles=p.tiles;for(unsigned f=0;f<6;++f)tiles[f]=skin_base_+input.skin_slot*72+36+p.role*6+f;
  if(!emit(p,tiles,p.role==0?.5:.25)){fail();return out;}
 }
 if(humanoid&&input.survival)for(unsigned slot=2;slot<=5;slot++){
  if(!(input.survival->equipment_known&(1u<<slot)))continue;
  const auto& item=input.survival->equipment[slot];if(!item.item||item.count<=0)continue;
  auto gear=std::lower_bound(gear_.begin(),gear_.end(),item.item,[](const auto& a,uint32_t b){return a.item<b;});
  if(gear==gear_.end()||gear->item!=item.item||gear->slot!=slot){++out.equipment_held;continue;}
  bool any=false;
  if(gear->flags==2){
   for(auto& overlay:gear->parts){
    const bool left=overlay.role==6;Part wing{};wing.lo={int8_t(left?-10:0),6,3};wing.hi={int8_t(left?0:10),26,5};wing.pivot={0,24,3};wing.group=6;wing.role=overlay.role;
    if(!emit(wing,overlay.tiles,0)){fail();return out;}any=true;
   }
  }else for(auto& overlay:gear->parts)for(auto& part:model->parts)if(part.role==overlay.role){
   const double inflate=slot==3?.28:.5;
   std::array<float,3> tint={1,1,1};
   if(gear->flags==1){const auto rgb=(input.armor_dye_known&(1u<<slot))?input.armor_dye[slot]:gear->default_tint;
      tint={float((rgb>>16)&255)/255.f,float((rgb>>8)&255)/255.f,float(rgb&255)/255.f};}
   if(!emit(part_for(part),overlay.tiles,inflate,tint)){fail();return out;}any=true;
   if(gear->flags==1&&!emit(part_for(part),overlay.second,inflate+.035)){fail();return out;}
   const auto& trim=input.armor_trims[slot];
   if(trim.role_mask&(1u<<overlay.role)){
    const auto& ids=trim.tiles[overlay.role];
    const bool resident=std::all_of(ids.begin(),ids.end(),[&](uint16_t tile){return tile>=trim_base_&&tile<trim_base_+trim_capacity_&&trim_used_[tile-trim_base_];});
    // Optional trim may never make the base armor or player disappear.
    if(resident&&max_vertices>=actor_vertex_budget&&m.vertices.size()+blended.size()+36<=max_vertices)
      if(!emit(part_for(part),ids,inflate+(gear->flags==1?.075:.04))){fail();return out;}
   }
  }
  if(any)++out.equipment_drawn;
 }
 if(humanoid){
  auto held=[&](int tile,bool left,bool block){
   if(tile<item_base_||tile>=int(item_base_+item_slots)||!item_capacity_||!item_used_[tile-item_base_])return true;
   // Item icon-backed representation. Flat alpha silhouette or block
   // swatch cuboid. Component-specific geometry is not implied.
   for(auto& base:model->parts)if(base.role==(left?2:3)){
    Part p=part_for(base);const int center=(p.lo[0]+p.hi[0])/2;
    p.lo={int8_t(center-(block?3:4)),int8_t(p.lo[1]-5),int8_t(block?-6:-5)};
    p.hi={int8_t(center+(block?3:4)),int8_t(p.lo[1]+(block?6:9)),int8_t(block?0:-4)};
    std::array<uint16_t,6> tiles{};tiles.fill(uint16_t(tile));
    if(!emit(p,tiles,0))return false;
    ++out.equipment_drawn;return true;
   }
   return true;
  };
  if(!held(input.main_hand_tile,false,input.main_hand_block)||!held(input.off_hand_tile,true,input.off_hand_block)){fail();return out;}
 }
 m.stats.opaque_vertices=m.vertices.size();m.vertices.insert(m.vertices.end(),blended.begin(),blended.end());return out;
}
ActorSkinMesh ActorSkinCatalog::item_mesh(const ActorItemInput& input,Vec3 camera,size_t max)const{
 ActorSkinMesh out;auto& m=out.mesh;
 if(input.count<=0||input.tile<int(item_base_)||input.tile>=int(item_base_+item_slots)||!item_capacity_||
    !item_used_[input.tile-item_base_]||!std::isfinite(input.yaw)||!std::isfinite(input.pitch)||!std::isfinite(input.roll)||!std::isfinite(input.bob)||
    !std::isfinite(input.size)||input.size<.05f||input.size>2.f)return out;
 AtlasRect rect;if(!atlas_.find(input.tile,rect))return out;
 P origin={input.position.x-camera.x,input.position.y-camera.y,input.position.z-camera.z};
 for(double p:origin)if(!std::isfinite(p)||std::abs(p)>64)return out;
 max=std::min<size_t>(max,288);unsigned count=input.projectile?1:input.count>32?4:input.count>16?3:input.count>1?2:1;
 const unsigned per=input.block?36:input.crossed?12:6;
 if(per*count>max)return out;
 const double yaw=input.yaw*radians,pitch=std::clamp(double(input.pitch),-90.,90.)*radians,roll=std::remainder(double(input.roll),360.)*radians;
 for(unsigned layer=0;layer<count;layer++){
  const double half=input.size*.5;
  P offset={layer?(.033*layer):0.,input.projectile?0.:.16+input.bob,layer?.035*layer:0.};
  for(unsigned axis=0;axis<3;axis++)for(int dir:{-1,1}){
   if(!input.block&&(dir<0||(axis!=2&&!(input.crossed&&axis==0))))continue;
   const unsigned u=(axis+1)%3,v=(axis+2)%3;
   P q[4]{};
   for(auto& p:q)p[axis]=input.block?dir*half:0.;
   q[0][u]=q[3][u]=-half;q[1][u]=q[2][u]=half;q[0][v]=q[1][v]=-half;q[2][v]=q[3][v]=half;
   const float us[]={rect.u0,axis==0?rect.u0:rect.u1,rect.u1,axis==0?rect.u1:rect.u0};
   const float vs[]={1.f-rect.v1,axis==0?1.f-rect.v0:1.f-rect.v1,1.f-rect.v0,axis==0?1.f-rect.v1:1.f-rect.v0};
   for(auto& p:q){
    p=rotate_y(rotate_x(rotate_z(p,roll),pitch),yaw);
    for(unsigned j=0;j<3;j++)p[j]+=offset[j]+origin[j];
   }
   const unsigned pos[]={0,1,2,0,2,3},neg[]={0,2,1,0,3,2};
   const float shade=input.block?(axis==1?(dir==1?1.f:.55f):axis==0?.76f:.88f):1.f;
   for(unsigned n=0;n<6;n++){auto k=(dir>0?pos:neg)[n];auto& p=q[k];m.vertices.push_back({float(p[0]),float(p[1]),float(p[2]),shade,shade,shade,1,us[k],vs[k]});}
   ++m.stats.quads;++m.stats.faces;
  }
 }
 m.stats.opaque_vertices=alpha_[input.tile]?0:m.vertices.size();out.supported=true;return out;
}

ActorSkinMesh ActorSkinCatalog::framed_map_mesh(const ActorItemInput& input,Vec3 camera,size_t max)const{
 ActorSkinMesh out;auto& m=out.mesh;
 if(map_capacity_<2||!maps_[1].valid||max<map_slots*6||!std::isfinite(input.yaw)||!std::isfinite(input.pitch)||!std::isfinite(input.roll)||!std::isfinite(input.size)||input.size<.05f||input.size>2.f)return out;
 const P origin={input.position.x-camera.x,input.position.y-camera.y,input.position.z-camera.z};for(auto p:origin)if(!std::isfinite(p)||std::abs(p)>64)return out;
 const double yaw=input.yaw*radians,pitch=std::clamp(double(input.pitch),-90.,90.)*radians,roll=std::remainder(double(input.roll),360.)*radians;
 const double half=input.size*.5,step=input.size/8.;
 for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x){AtlasRect r{};if(!atlas_.find(map_base_+map_slots+y*8+x,r))return {};
  const double l=-half+x*step,right=l+step,high=half-y*step,low=high-step;
  P q[]={{l,low,0},{right,low,0},{right,high,0},{l,high,0}};const float u[]={r.u0,r.u1,r.u1,r.u0},v[]={1-r.v1,1-r.v1,1-r.v0,1-r.v0};
  for(auto& p:q){p=rotate_y(rotate_x(rotate_z(p,roll),pitch),yaw);for(unsigned i=0;i<3;++i)p[i]+=origin[i];}
  for(auto i:{0,1,2,0,2,3})m.vertices.push_back({float(q[i][0]),float(q[i][1]),float(q[i][2]),1,1,1,1,u[i],v[i]});
  ++m.stats.quads;++m.stats.faces;
 }
 m.stats.opaque_vertices=m.vertices.size();out.supported=true;return out;
}

ActorSkinMesh ActorSkinCatalog::viewmodel(const ActorViewInput& input,size_t max)const{
 ActorSkinMesh out;auto& m=out.mesh;
 if(!std::isfinite(input.phase)||!std::isfinite(input.swing)||!std::isfinite(input.raise)||!std::isfinite(input.use_elapsed))return out;
 auto model=std::lower_bound(models_.begin(),models_.end(),"minecraft:player",[](const auto& a,const char* b){return a.name<b;});
 if(model==models_.end()||model->name!="minecraft:player")return out;
 const bool custom=input.skin_slot>=0&&skin_available(unsigned(input.skin_slot));
 max=std::min<size_t>(max,viewmodel_vertex_budget);
 const double overall_swing=std::clamp(double(input.swing),0.,1.),overall_raise=std::clamp(double(input.raise),0.,1.);
 const double walk=input.moving?.028*std::sin(input.phase):0.;
 std::vector<TexturedVertex> blend;
 auto arm=[&](bool left,int tile,bool block){
  const unsigned role=left?2:3;
  const auto part=std::find_if(model->parts.begin(),model->parts.end(),[&](const auto& p){return p.role==role;});
  if(part==model->parts.end())return false;
  const double side=left?1.:-1.;
  const bool active=input.use_hand>=0&&left==(input.use_hand==1);
  const bool support=input.use_hand>=0&&!active&&(input.use_pose==HeldUsePose::bow||input.use_pose==HeldUsePose::crossbow);
  const double raise=(active||support)?overall_raise:0.;
  const double swing=left==input.offhand_swing?overall_swing:0.;
  const double width=custom&&skin_slim_[input.skin_slot]?.078:.104;
  double center=0,up=0,forward=0,tilt=0,roll=0,size=0;
  if(active)switch(input.use_pose){
   case HeldUsePose::eat:case HeldUsePose::drink:center=.23;up=.16+.03*std::sin(input.use_elapsed*18);forward=-.16;tilt=.42;break;
   case HeldUsePose::block:center=.22;up=.18;forward=.04;tilt=.34;roll=12;size=.12;break;
   case HeldUsePose::bow:case HeldUsePose::crossbow:center=.17;up=.11;forward=-.07;tilt=.28;roll=side*12;size=.06;break;
   case HeldUsePose::scope:center=.30;up=.20;forward=-.19;tilt=.4;break;
   case HeldUsePose::spear:center=.09;up=.18;forward=-.10;tilt=.75;break;
   default:up=.05;break;
  }else if(support){center=.18;up=.08;forward=-.04;tilt=.22;}
  const P base={side*(.43-.06*swing-center*raise),-.36+.06*swing+(.09+up)*raise+walk,.93-.08*swing+forward*raise};
  const auto transform=[&](P p,double inflate){
   (void)inflate;
   p=rotate_x(p,-.78-.78*swing-(.32+tilt)*raise);
   p=rotate_z(p,side*.20);
   for(unsigned k=0;k<3;k++)p[k]+=base[k];
   return p;
  };
  auto layer=[&](const std::array<uint16_t,6>& tiles,double inflate){
   P lo={-width*.5-inflate,-.34-inflate,-.06-inflate},
     hi={width*.5+inflate,.06+inflate,.06+inflate};
   for(unsigned axis=0;axis<3;axis++)for(int dir:{-1,1}){
    if(m.vertices.size()+blend.size()+6>max)return false;
    const auto id=tiles[axis*2+(dir>0)];AtlasRect rect;if(!atlas_.find(id,rect))return false;
    P q[4]{};const unsigned u=(axis+1)%3,v=(axis+2)%3;
    for(auto& p:q)p[axis]=dir>0?hi[axis]:lo[axis];
    q[0][u]=q[3][u]=lo[u];q[1][u]=q[2][u]=hi[u];q[0][v]=q[1][v]=lo[v];q[2][v]=q[3][v]=hi[v];
    float us[4],vs[4];
    for(unsigned k=0;k<4;k++){
     bool right=false,top=false;
     if(axis==0){right=(q[k][2]>(lo[v]+hi[v])*.5)==(dir<0);top=q[k][1]>(lo[u]+hi[u])*.5;}
     else if(axis==1){right=q[k][0]>(lo[v]+hi[v])*.5;top=(q[k][2]>(lo[u]+hi[u])*.5)==(dir<0);}
     else{right=(q[k][0]>(lo[u]+hi[u])*.5)==(dir>0);top=q[k][1]>(lo[v]+hi[v])*.5;}
     us[k]=right?rect.u1:rect.u0;vs[k]=1.f-(top?rect.v0:rect.v1);
    }
    const unsigned pos[]={0,1,2,0,2,3},neg[]={0,2,1,0,3,2};
    const float shade=axis==1?(dir==1?1.f:.65f):axis==0?.80f:.92f;
    auto& sink=alpha_[id]?blend:m.vertices;
    for(unsigned k=0;k<6;k++){unsigned i=(dir>0?pos:neg)[k];auto p=transform(q[i],inflate);sink.push_back({float(p[0]),float(p[1]),float(p[2]),shade,shade,shade,1,us[i],vs[i]});}
    ++m.stats.quads;++m.stats.faces;
   }
   return true;
  };
  auto tiles=part->tiles;if(custom)for(unsigned f=0;f<6;f++)tiles[f]=skin_base_+input.skin_slot*72+role*6+f;
  if(!layer(tiles,0.))return false;
  if(custom&&!skin_legacy_[input.skin_slot]){
   for(unsigned f=0;f<6;f++)tiles[f]=skin_base_+input.skin_slot*72+36+role*6+f;
   if(!layer(tiles,.007))return false;
  }
  if(tile>=0){
   const auto at=transform({0,.09,0},0.);
   ActorItemInput item;item.position={at[0]+side*.035,at[1]+.035+raise*.06,at[2]-.018};
   item.tile=tile;item.block=block;item.projectile=true;item.size=block?(left?.18f:.24f):(left?.22f:.30f);
   item.pitch=float(-12+raise*(24+tilt*24));item.yaw=float(side*18-swing*20);item.roll=float(roll*raise);item.size+=float(size*raise);
   auto icon=item_mesh(item,{},max-m.vertices.size()-blend.size());
   if(icon.supported){
    auto split=icon.mesh.vertices.begin()+icon.mesh.stats.opaque_vertices;
    m.vertices.insert(m.vertices.end(),icon.mesh.vertices.begin(),split);blend.insert(blend.end(),split,icon.mesh.vertices.end());
    m.stats.quads+=icon.mesh.stats.quads;m.stats.faces+=icon.mesh.stats.faces;
   }
  }
  return true;
 };
 const bool map=input.map_ready&&maps_[0].valid&&input.map_hand>=0&&input.map_hand<=1;
 if(!arm(false,map&&input.map_hand==0?-1:input.tile,input.block)||((input.offhand_tile>=0||input.use_hand==1||(input.use_hand==0&&(input.use_pose==HeldUsePose::bow||input.use_pose==HeldUsePose::crossbow))||(map&&(input.map_hand==1||input.map_two_handed)))&&!arm(true,map&&input.map_hand==1?-1:input.offhand_tile,input.offhand_block)))return {};
 if(map&&m.vertices.size()+blend.size()+map_slots*6<=max){
  // Native held-map plane with exact 128x128 observed pixels, no local
  // terrain simulation. Two-hand/single-hand composition is approximate.
  const double width=input.map_two_handed?.58:.39,center=input.map_two_handed?0.:input.map_hand==1?.26:-.26;
  const double left=center-width*.5,top=input.map_two_handed?.16:.06,z=.69;const double step=width/8.;
  for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x){AtlasRect r{};if(!atlas_.find(map_base_+y*8+x,r))return {};
   const float l=float(left+x*step),right=float(left+(x+1)*step),high=float(top-y*step+walk),low=float(top-(y+1)*step+walk);
   TexturedVertex q[]={{l,low,float(z),1,1,1,1,r.u0,1-r.v1},{right,low,float(z),1,1,1,1,r.u1,1-r.v1},{right,high,float(z),1,1,1,1,r.u1,1-r.v0},{l,high,float(z),1,1,1,1,r.u0,1-r.v0}};
   for(auto i:{0,1,2,0,2,3})m.vertices.push_back(q[i]);
   ++m.stats.quads;++m.stats.faces;
  }
 }
 // Viewmodel is submitted after world geometry. Painter ordering uses bounded
 // triangle records in camera space with depth disabled, leaving world depth
 // untouched. Opaque/cutout and alpha blended groups remain separate.
 auto sort_depth=[](std::vector<TexturedVertex>& vertices){
  struct Triangle{std::array<TexturedVertex,3> v;float z;};std::vector<Triangle> triangles;
  triangles.reserve(vertices.size()/3);
  for(size_t i=0;i<vertices.size();i+=3)triangles.push_back({{vertices[i],vertices[i+1],vertices[i+2]},vertices[i].z+vertices[i+1].z+vertices[i+2].z});
  std::stable_sort(triangles.begin(),triangles.end(),[](auto& a,auto& b){return a.z>b.z;});
  size_t i=0;for(auto& t:triangles)for(auto v:t.v)vertices[i++]=v;
 };
 sort_depth(m.vertices);sort_depth(blend);
 m.stats.opaque_vertices=m.vertices.size();m.vertices.insert(m.vertices.end(),blend.begin(),blend.end());
 out.supported=true;return out;
}

}
