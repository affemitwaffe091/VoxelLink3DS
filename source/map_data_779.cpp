#include "map_data_779.hpp"
#include <algorithm>
namespace mc {
bool decode_map_update779(const Bytes& data,MapUpdate779& out,MapLabelReader779 label,uint32_t protocol){
    if((protocol!=778&&protocol!=779)||data.size()>128*1024)return false;
    size_t pos=0;MapUpdate779 next;
    auto byte=[&](uint8_t& value){if(pos>=data.size())return false;value=data[pos++];return true;};
    auto boolean=[&](bool& value){uint8_t b;if(!byte(b)||b>1)return false;value=b;return true;};
    auto var=[&](uint32_t& value){return get_var(data,pos,value)==Read::ok&&value<=INT32_MAX;};
    if(!var(next.id)||!byte(next.scale)||next.scale>4||!boolean(next.locked)||!boolean(next.decorations_present))return false;
    if(next.decorations_present){
        uint32_t count;if(!var(count)||count>256)return false;
        next.decorations.reserve(count);
        for(uint32_t i=0;i<count;++i){MapMark779 mark;uint8_t x,y;bool named;
            if(!var(mark.type)||!byte(x)||!byte(y)||!byte(mark.rotation)||mark.rotation>15||!boolean(named))return false;
            mark.x=static_cast<int8_t>(x);mark.y=static_cast<int8_t>(y);
            if(named&&(!label||!label(data,pos,mark.label)||mark.label.size()>1024||pos>data.size()))return false;
            next.decorations.push_back(std::move(mark));
        }
    }
    if(!byte(next.width)||next.width>128)return false;
    if(next.width){
        uint32_t count;
        if(!byte(next.height)||!next.height||next.height>128||!byte(next.x)||!byte(next.y)||unsigned(next.x)+next.width>128||unsigned(next.y)+next.height>128||
           !var(count)||count!=uint32_t(next.width)*next.height||count>data.size()-pos)return false;
        next.colors.assign(data.begin()+pos,data.begin()+pos+count);pos+=count;
    }
    if(pos!=data.size())return false;
    out=std::move(next);return true;
}
bool MapCache779::apply(const MapUpdate779& u){
    if(u.id>INT32_MAX||u.scale>4||u.decorations.size()>256||(!u.decorations_present&&!u.decorations.empty())||
       u.width>128||u.height>128||bool(u.width)!=bool(u.height)||unsigned(u.x)+u.width>128||unsigned(u.y)+u.height>128||u.colors.size()!=size_t(u.width)*u.height)return false;
    for(const auto& mark:u.decorations)if(mark.type>INT32_MAX||mark.rotation>15||mark.label.size()>1024)return false;
    auto it=maps_.find(u.id);
    // Keep at most eight received maps (~148 KiB color+known mask,
    // plus bounded decoration labels). Retire oldest actual update first.
    if(it==maps_.end()){
        if(maps_.size()>=8){auto oldest=std::min_element(maps_.begin(),maps_.end(),[](const auto& a,const auto& b){return a.second.revision<b.second.revision;});maps_.erase(oldest);}
        it=maps_.try_emplace(u.id).first;
    }
    auto& image=it->second;image.scale=u.scale;image.locked=u.locked;image.revision=++revision_;
    if(u.decorations_present){image.decorations=u.decorations;image.decorations_known=true;}
    for(unsigned y=0;y<u.height;++y)for(unsigned x=0;x<u.width;++x){size_t i=(u.y+y)*128+u.x+x;image.colors[i]=u.colors[y*u.width+x];image.known.set(i);}
    return true;
}
}
