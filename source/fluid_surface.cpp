#include "fluid_surface.hpp"
#include <string_view>
#include <cmath>
namespace mc {
namespace {
bool u32(std::istream& in,uint32_t& v){
    v=0;for(unsigned i=0;i<4;++i){auto c=in.get();if(c<0)return false;v|=uint32_t(c)<<(i*8);}
    return true;
}
bool fluid(FluidKind k){return k==FluidKind::water||k==FluidKind::lava;}
bool known(FluidCell c){return c.kind==FluidKind::open||c.kind==FluidKind::solid|| (fluid(c.kind)&&c.level<=15);}
struct Height {unsigned amount=0;bool valid=false,solid=false;};
Height height(FluidQuery query,void* ctx,FluidKind k,int x,int y,int z){
    const auto c=query(x,y,z,ctx);
    if(!known(c)|| (fluid(c.kind)&&c.kind!=k))return {};
    if(c.kind==FluidKind::solid)return {0,true,true};
    if(c.kind==FluidKind::open)return {0,true,false};
    const auto above=query(x,y+1,z,ctx);
    if(!known(above))return {};
    if(above.kind==k)return {9,true,false};
    const unsigned amount=c.level>=8?8:8-c.level;
    return {amount,true,false};
}
}
bool FluidStateTable::load(std::istream& in,uint32_t expected,bool verified){
    if(!verified){states_.clear();water_source_=0;return false;}
    char magic[4]{};uint32_t protocol=0,count=0;
    if(!in.read(magic,4)||std::string_view(magic,4)!="VFL1"||!u32(in,protocol)||!u32(in,count)||protocol!=expected||count==0||count>65536)return false;
    std::vector<uint8_t> next(count);
    if(!in.read(reinterpret_cast<char*>(next.data()),count)||in.get()!=std::char_traits<char>::eof()||in.bad())return false;
    BlockState source=0;for(size_t i=0;i<next.size();++i){auto b=next[i];if(b>4&&(b<16||b>47))return false;if(b==16){if(source||!i)return false;source=BlockState(i);}}
    states_.swap(next);water_source_=source;return true;
}
FluidCell FluidStateTable::lookup(BlockState s)const{
    if(s>=states_.size())return {};
    const auto v=states_[s];
    if(v==1)return {FluidKind::open,0};
    if(v==2)return {FluidKind::complex,0};
    if(v==3)return {FluidKind::waterlogged_bottom_slab,0};
    if(v==4)return {FluidKind::waterlogged_top_slab,0};
    if(v>=16&&v<=31)return {FluidKind::water,uint8_t(v-16)};
    if(v>=32&&v<=47)return {FluidKind::lava,uint8_t(v-32)};
    return {};
}
FluidSurface sample_fluid_surface(FluidQuery query,void* ctx,int x,int y,int z){
    FluidSurface out;
    // At most ±1 in x/z and +1/-1 in y, reject arithmetic edge.
    if(!query||x==INT32_MIN||x==INT32_MAX||y==INT32_MIN||y==INT32_MAX||z==INT32_MIN||z==INT32_MAX)return out;
    auto c=query(x,y,z,ctx);if(!fluid(c.kind)||c.level>15)return out;
    out.kind=c.kind;
    const int dx[6]={-1,1,0,0,0,0},dy[6]={0,0,-1,1,0,0},dz[6]={0,0,0,0,-1,1};
    for(unsigned i=0;i<6;++i){
        auto n=query(x+dx[i],y+dy[i],z+dz[i],ctx);
        if(!known(n)||(fluid(n.kind)&&n.kind!=c.kind))continue;
        out.known_faces|=uint8_t(1u<<i);
        if(n.kind==FluidKind::open)out.visible_faces|=uint8_t(1u<<i);
    }
    const auto center=height(query,ctx,c.kind,x,y,z);
    if(!center.valid)return out;
    constexpr int ox[4]={-1,1,1,-1},oz[4]={-1,-1,1,1};
    for(unsigned i=0;i<4;++i){
        // Symmetric corner gather: same four cells for neighboring fluid blocks.
        // Solid cells excluded, open contributes zero; >=8/9 has weight 10.
        // This is a bounded height approximation, not the complete Java flow model.
        const std::array<Height,4> hh{{center,height(query,ctx,c.kind,x+ox[i],y,z),height(query,ctx,c.kind,x,y,z+oz[i]),height(query,ctx,c.kind,x+ox[i],y,z+oz[i])}};
        unsigned sum=0,weight=0;bool valid=true,full=false;
        for(auto h:hh){
            if(!h.valid){valid=false;break;}
            if(h.solid)continue;
            if(h.amount==9)full=true;
            const unsigned w=h.amount>=8?10:1;
            sum+=h.amount*w;weight+=w;
        }
        // Exact integer accumulation makes the shared border independent
        // of which adjacent block is sampled first.
        if(valid&&weight){
            out.known_corners|=uint8_t(1u<<i);
            out.heights[i]=full?1.f:float(sum)/float(9*weight);
        }
    }
    return out;
}
FluidKind immersion_at_camera(FluidQuery query,void* ctx,double x,double y,double z){
 if(!query||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>3e7||std::abs(y)>4096||std::abs(z)>3e7)return FluidKind::unknown;
 const int bx=int(std::floor(x)),by=int(std::floor(y)),bz=int(std::floor(z));
 const auto c=query(bx,by,bz,ctx);const double ly=y-by;
 if(c.kind==FluidKind::waterlogged_bottom_slab||c.kind==FluidKind::waterlogged_top_slab){
   auto slab=sample_waterlogged_slab(query,ctx,bx,by,bz);
   if(slab.supported&&ly>=slab.low/256.&&ly<slab.high/256.)return FluidKind::water;
   return FluidKind::unknown;
 }
 if(!fluid(c.kind))return FluidKind::unknown;
 if(query(bx,by+1,bz,ctx).kind==c.kind)return c.kind;
 auto surface=sample_fluid_surface(query,ctx,bx,by,bz);
 if(surface.known_corners!=15)return FluidKind::unknown;
 const double lx=x-bx,lz=z-bz;
 const double a=surface.heights[0]*(1-lx)+surface.heights[1]*lx,b=surface.heights[3]*(1-lx)+surface.heights[2]*lx;
 return ly<a*(1-lz)+b*lz?c.kind:FluidKind::unknown;
}
WaterloggedSlabSurface sample_waterlogged_slab(FluidQuery query,void* ctx,int x,int y,int z){
 WaterloggedSlabSurface out;
 if(!query||x==INT32_MIN||x==INT32_MAX||y==INT32_MIN||y==INT32_MAX||z==INT32_MIN||z==INT32_MAX)return out;
 auto cell=query(x,y,z,ctx);const auto kind=cell.kind;
 if(kind!=FluidKind::waterlogged_bottom_slab&&kind!=FluidKind::waterlogged_top_slab)return out;
 constexpr int dx[6]={-1,1,0,0,0,0},dy[6]={0,0,-1,1,0,0},dz[6]={0,0,0,0,-1,1};
 std::array<FluidKind,6> adjacent{};
 for(unsigned i=0;i<6;i++){
  adjacent[i]=query(x+dx[i],y+dy[i],z+dz[i],ctx).kind;
  if(adjacent[i]!=FluidKind::open&&adjacent[i]!=FluidKind::solid&&adjacent[i]!=FluidKind::waterlogged_top_slab&&adjacent[i]!=FluidKind::waterlogged_bottom_slab)return out;
 }
 const bool bottom=kind==FluidKind::waterlogged_bottom_slab;
 // Exact half-cube complement. A bottom slab with non-open above may
 // require source-height/occlusion semantics not demonstrated here; hold.
 if(bottom&&adjacent[3]!=FluidKind::open)return out;
 if(!bottom&&adjacent[2]!=FluidKind::open&&adjacent[2]!=FluidKind::solid)return out;
 out.low=bottom?128:0;out.high=bottom?227:128;
 for(unsigned i:{0u,1u,4u,5u})if(adjacent[i]==FluidKind::open)out.visible_faces|=uint8_t(1u<<i);
 if(bottom)out.visible_faces|=8;
 else if(adjacent[2]==FluidKind::open)out.visible_faces|=4;
 out.supported=true;return out;
}
bool fluid_downhill_uv(const FluidSurface& s,std::array<std::array<float,2>,4>& out){
 if(s.known_corners!=15)return false;
 for(auto h:s.heights)if(!std::isfinite(h)||h<0||h>1)return false;
 const float x=(s.heights[0]+s.heights[3])-(s.heights[1]+s.heights[2]);
 const float z=(s.heights[0]+s.heights[1])-(s.heights[2]+s.heights[3]);
 if(std::abs(x)+std::abs(z)<1.f/256)return false;
 const float len=std::sqrt(x*x+z*z);
 // Sample centered rotated half-size square to remain within atlas gutters.
 // The local texture vertical axis follows downhill x/z direction.
 const float dx=x/len,dz=z/len;
 constexpr float a[4]={-1,1,1,-1},b[4]={-1,-1,1,1};
 for(unsigned i=0;i<4;i++)out[i]={.5f+.25f*(a[i]*dz-b[i]*dx),.5f+.25f*(a[i]*dx+b[i]*dz)};
 return true;
}

}
