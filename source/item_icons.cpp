#include "item_icons.hpp"
#include <algorithm>
#include <cstring>
#include <cmath>
#ifdef __3DS__
#include <3ds.h>
#endif
namespace mc {
namespace {
uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}
// Source-only older resource worktrees remain buildable while the precise
// gameplay component domain is integrated independently. The current domain
// supplies the verified optional target and its bounded/hashable witness.
template<class Stack> auto observed_lodestone(const Stack& stack,const ItemIconContext& c,bool& present,double& phase,int)->decltype(bool(stack.lodestone),bool()){
    present=bool(stack.lodestone);if(!present)return false;const auto& target=*stack.lodestone;
    return !stack.complete&&stack.lodestone_hash_known&&target.target_known&&target.bounded()&&c.player_known&&target.dimension==c.dimension&&compass_icon_phase(c.player_x,c.player_z,c.player_yaw,double(target.pos.x)+.5,double(target.pos.z)+.5,phase);
}
template<class Stack> bool observed_lodestone(const Stack&,const ItemIconContext&,bool& present,double&,long){present=false;return false;}
}
bool ItemIcons::load(const uint8_t*p,size_t size,uint32_t proto,const std::array<uint8_t,32>&digest){
    constexpr size_t header=48,record=16,max_rows=8192,max_payload=8*1024*1024;
    if(!p||size<header||std::memcmp(p,"VII1",4)||!proto||be32(p+4)!=proto||
       std::all_of(digest.begin(),digest.end(),[](uint8_t v){return v==0;})||
       std::memcmp(p+16,digest.data(),digest.size()))return false;
    size_t n=be32(p+8),payload=be32(p+12);
    if(!n||n>max_rows||!payload||payload>max_payload||size!=header+n*record+payload)return false;
    std::vector<Row> candidate;candidate.reserve(n);
    for(size_t i=0;i<n;++i){
        auto r=p+header+i*record;Row v{be32(r),be32(r+4),be32(r+8),ItemIconKind(r[12])};
        if(!v.item||v.item>0x7fffffffu||!v.length||v.length>mod_png16_max_bytes||v.offset>payload||v.length>payload-v.offset||
           (v.kind!=ItemIconKind::flat&&v.kind!=ItemIconKind::block_swatch&&v.kind!=ItemIconKind::model_icon)||r[13]||r[14]||r[15]||
           (i&&v.item<=candidate.back().item))return false;
        candidate.push_back(v);
    }
    std::vector<uint8_t> data(p+header+n*record,p+size);
    rows_.swap(candidate);bytes_.swap(data);dynamic_.clear();dynamic_bytes_=0;dynamic_context_={};lodestone_frames_compatible_=false;source_digest_=digest;source_protocol_=proto;for(auto&c:cache_)c.valid=false;next_=0;return true;
}
bool ItemIcons::load_dynamic(const uint8_t* p,size_t size,uint32_t protocol,const std::array<uint8_t,32>& digest){
    constexpr size_t header=44; if(!p||size<header||size>512*1024||rows_.empty()||protocol!=source_protocol_||digest!=source_digest_||std::memcmp(p,"VIF1",4)||be32(p+4)!=protocol||std::memcmp(p+8,digest.data(),32))return false;
    auto count=be32(p+40);if(count>64)return false;size_t pos=header,total=0;std::map<uint32_t,DynamicRow> candidate;
    for(unsigned i=0;i<count;++i){if(size-pos<6)return false;auto item=be32(p+pos);auto property=p[pos+4],frames=p[pos+5];pos+=6;
        auto base=std::lower_bound(rows_.begin(),rows_.end(),item,[](const Row&e,uint32_t id){return e.item<id;});
        if(base==rows_.end()||base->item!=item||candidate.count(item)||property<1||property>3||frames<2||frames>128||frames>256-total||size_t(frames)*1026>size-pos)return false;
        DynamicRow row{DynamicIconProperty(property),{}};row.frames.resize(frames);uint16_t previous=0;
        for(unsigned j=0;j<frames;++j){auto threshold=uint16_t(uint16_t(p[pos])<<8|p[pos+1]);pos+=2;if((j==0&&threshold)||(j&&threshold<=previous))return false;previous=threshold;row.frames[j].threshold=threshold;std::copy_n(p+pos,1024,row.frames[j].image.begin());pos+=1024;}
        total+=frames;candidate.emplace(item,std::move(row));
    }
    if(pos!=size)return false;
    dynamic_.swap(candidate);dynamic_bytes_=total*sizeof(DynamicFrame);dynamic_context_={};lodestone_frames_compatible_=false;return true;
}
bool ItemIcons::set_mod_overlay(ItemIconOverlay next){
    if(next.size()>1024)return false;
    for(const auto& row:next){const auto& icon=row.second;if(row.first<0x10000000u||row.first>0x7fffffffu||(icon.kind!=ItemIconKind::flat&&icon.kind!=ItemIconKind::model_icon&&icon.kind!=ItemIconKind::block_swatch))return false;bool visible=false;for(size_t i=3;i<icon.pixels.size();i+=4)visible|=icon.pixels[i]!=0;if(!visible)return false;}
    mod_overlay_=std::move(next);return true;
}
bool ItemIcons::lookup_overlay(uint32_t item,ModTexturePixels& out,ItemIconKind& kind)const{
    auto pack=overlay_.find(item);if(pack!=overlay_.end()){out=pack->second.pixels;kind=pack->second.kind;return true;}
    auto mod=mod_overlay_.find(item);if(mod!=mod_overlay_.end()){out=mod->second.pixels;kind=mod->second.kind;return true;}return false;
}
bool ItemIcons::lookup_phase(uint32_t item,double phase,ModTexturePixels& out,ItemIconKind& kind)const{
    if(lookup_overlay(item,out,kind))return true;
    auto it=dynamic_.find(item);if(it==dynamic_.end()||!std::isfinite(phase)||phase<0||phase>=1)return false;
    uint16_t q=uint16_t(phase*65536.);const auto& frames=it->second.frames;
    auto chosen=std::upper_bound(frames.begin(),frames.end(),q,[](uint16_t value,const DynamicFrame& frame){return value<frame.threshold;});
    if(chosen==frames.begin())return false;
    out=(--chosen)->image;kind=ItemIconKind::flat;return true;
}
bool ItemIcons::contains(uint32_t item)const{
    if(has_overlay(item))return true;
    auto r=std::lower_bound(rows_.begin(),rows_.end(),item,[](const Row&e,uint32_t id){return e.item<id;});
    return r!=rows_.end()&&r->item==item;
}
bool compass_icon_phase(double px,double pz,double yaw,double tx,double tz,double& out){
    const double dx=tx-px,dz=tz-pz;if(!std::isfinite(dx)||!std::isfinite(dz)||!std::isfinite(yaw)||(std::abs(dx)<1e-6&&std::abs(dz)<1e-6))return false;
    double phase=std::fmod(std::atan2(-dx,dz)/(2*3.14159265358979323846)-yaw/360.,1.);if(phase<0)phase+=1.;if(phase>=1)phase=0;out=phase;return true;
}
bool ItemIcons::lookup_stack(const ItemStack& stack,ModTexturePixels& out,ItemIconKind& kind){
    if(has_overlay(stack.item))return lookup_static(stack.item,out,kind);
    auto d=dynamic_.find(stack.item);if(d!=dynamic_.end()){
        if(d->second.property==DynamicIconProperty::spawn_compass){bool tracked_stack=false;double phase=0;bool target=observed_lodestone(stack,dynamic_context_,tracked_stack,phase,0);
            if(tracked_stack)return lodestone_frames_compatible_&&target&&lookup_phase(stack.item,phase,out,kind)?true:lookup_static(stack.item,out,kind);
            if(stack.complete&&stack.hashable()&&dynamic_context_.spawn_known&&lookup_phase(stack.item,dynamic_context_.spawn,out,kind))return true;
        }else if(d->second.property==DynamicIconProperty::recovery_compass&&stack.complete&&stack.hashable()&&dynamic_context_.recovery_known&&lookup_phase(stack.item,dynamic_context_.recovery,out,kind))return true;
    }
    return lookup(stack.item,out,kind);
}
bool ItemIcons::lookup(uint32_t item,ModTexturePixels& out,ItemIconKind&kind){
    if(lookup_overlay(item,out,kind))return true;
    if(auto d=dynamic_.find(item);d!=dynamic_.end()){
        auto property=d->second.property;
        if(property==DynamicIconProperty::clock&&dynamic_context_.clock_known&&lookup_phase(item,dynamic_context_.clock,out,kind))return true;
    }
    return lookup_static(item,out,kind);
}
bool ItemIcons::lookup_static(uint32_t item,ModTexturePixels& out,ItemIconKind&kind){
    if(lookup_overlay(item,out,kind))return true;
    auto r=std::lower_bound(rows_.begin(),rows_.end(),item,[](const Row&e,uint32_t id){return e.item<id;});
    if(r==rows_.end()||r->item!=item)return false;
    for(const auto& c:cache_)if(c.valid&&c.offset==r->offset&&c.length==r->length){out=c.image;kind=r->kind;return true;}
    ModTexturePixels decoded{};
    if(!decode_mod_png16(bytes_.data()+r->offset,r->length,decoded))return false;
    auto& c=cache_[next_++%cache_.size()];c.offset=r->offset;c.length=r->length;c.image=decoded;c.valid=true;
    out=decoded;kind=r->kind;return true;
}
bool item_icon_placement(const UiCell& c,ItemIconPlacement& p){
    if(!c.known||!c.item.complete||!c.item.count||!c.item.item||c.x<0||c.y<0||c.w<=0||c.h<=0||
       c.x>320||c.y>240||c.w>320-c.x||c.h>240-c.y)return false;
    int side=std::min({16,c.w,c.h});p={c.x+(c.w-side)/2,c.y+(c.h-side)/2,side};return true;
}
bool composite_item_icon(const ModTexturePixels& src,ItemIconPlacement p,uint8_t* dst,
                         size_t bytes,size_t w,size_t h,size_t stride){
    if(!dst||!w||!h||w>4096||h>4096||stride<w*4||stride>16384||
       h>bytes/stride||p.x<0||p.y<0||p.size<1||p.size>16||
       size_t(p.x)>w||size_t(p.y)>h||size_t(p.size)>w-size_t(p.x)||size_t(p.size)>h-size_t(p.y))return false;
    for(int y=0;y<p.size;++y)for(int x=0;x<p.size;++x){
        const auto* s=src.data()+((y*16/p.size)*16+x*16/p.size)*4;
        auto* d=dst+(size_t(p.y+y)*stride+size_t(p.x+x)*4);
        unsigned a=s[3],inv=255-a,da=d[3],oa=a+(da*inv+127)/255;
        for(unsigned k=0;k<3;++k)d[k]=oa?uint8_t(std::min(255u,(unsigned(s[k])*a+(unsigned(d[k])*da*inv+127)/255+oa/2)/oa)):0;
        d[3]=uint8_t(oa);
    }
    return true;
}
bool console_icon_placement(const UiCell& c,ItemIconPlacement& p){
    if((c.kind!=UiCellKind::inventory&&c.kind!=UiCellKind::hotbar)||!c.known||!c.item.complete||
       !c.item.item||c.item.count<=0||c.item.count>99||c.x<0||c.y<30||c.w!=34||c.h!=34||
       c.x>320-c.w||c.y>240-c.h)return false;
    const int left=(c.x/8)*8, label_y=(c.y/8+1)*8;
    // ID row remains full-width; two-character count and prediction/selection
    // marker occupy the left 16 pixels of the subsequent two rows.
    p={left+16,label_y+8,16};
    return p.x>=c.x&&p.x+p.size<=c.x+c.w&&p.y>=c.y&&p.y+p.size<=c.y+c.h;
}
bool composite_console_icon(const ModTexturePixels& src,ItemIconPlacement p,uint16_t* dst,size_t pixels){
    constexpr int w=320,h=240;
    if(!dst||pixels!=size_t(w*h)||p.x<0||p.y<0||p.size<1||p.size>16||p.x>w-p.size||p.y>h-p.size)return false;
    for(int y=0;y<p.size;++y)for(int x=0;x<p.size;++x){
        const uint8_t* s=src.data()+((y*16/p.size)*16+x*16/p.size)*4;
        if(!s[3])continue;
        auto& d=dst[size_t(p.x+x)*h+size_t(h-1-(p.y+y))];
        unsigned old_r=((d>>11)&31)*255/31,old_g=((d>>5)&63)*255/63,old_b=(d&31)*255/31;
        unsigned a=s[3],inv=255-a;
        auto blend=[&](unsigned value,unsigned old){return (value*a+old*inv+127)/255;};
        d=uint16_t(((blend(s[0],old_r)*31+127)/255)<<11|((blend(s[1],old_g)*63+127)/255)<<5|((blend(s[2],old_b)*31+127)/255));
    }
    return true;
}
size_t draw_bottom_inventory_icons(ItemIcons& icons,const InventoryView& view,const void* console_fb){
#ifdef __3DS__
    if(!console_fb||gfxGetScreenFormat(GFX_BOTTOM)!=GSP_RGB565_OES)return 0;
    u16 width=0,height=0;
    auto* fb=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,&width,&height);
    if(!fb||fb!=console_fb||width!=240||height!=320)return 0;
    size_t count=0;
    for(size_t i=0;i<view.count&&i<view.cells.size();++i){
        ItemIconPlacement pos{};const auto& cell=view.cells[i];
        if(!console_icon_placement(cell,pos))continue;
        ModTexturePixels image{};ItemIconKind kind{};
        if(icons.lookup_stack(cell.item,image,kind)&&composite_console_icon(image,pos,reinterpret_cast<uint16_t*>(fb),size_t(width)*height))++count;
    }
    // Flush this ordinary software-rendered framebuffer once, never a GPU
    // context or unrelated screen. Caller retains normal console ownership.
    if(count)GSPGPU_FlushDataCache(fb,uint32_t(width)*height*2);
    return count;
#else
    (void)icons;(void)view;(void)console_fb;return 0;
#endif
}

}
