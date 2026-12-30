#include "fluid_surface.hpp"
#include <string_view>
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
    if(!verified){states_.clear();return false;}
    char magic[4]{};uint32_t protocol=0,count=0;
    if(!in.read(magic,4)||std::string_view(magic,4)!="VFL1"||!u32(in,protocol)||!u32(in,count)||protocol!=expected||count==0||count>65536)return false;
    std::vector<uint8_t> next(count);
    if(!in.read(reinterpret_cast<char*>(next.data()),count)||in.get()!=std::char_traits<char>::eof()||in.bad())return false;
    for(uint8_t b:next)if(b>2&&(b<16||b>47))return false;
    states_.swap(next);return true;
}
FluidCell FluidStateTable::lookup(BlockState s)const{
    if(s>=states_.size())return {};
    const auto v=states_[s];
    if(v==1)return {FluidKind::open,0};
    if(v==2)return {FluidKind::complex,0};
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
}
