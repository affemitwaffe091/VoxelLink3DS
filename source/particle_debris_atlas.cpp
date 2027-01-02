#include "particle_debris_atlas.hpp"
#include <algorithm>
namespace mc {
bool ParticleDebrisAtlas::initialize(TextureAtlas& atlas,unsigned static_count){
 reset();if(atlas.count()!=static_count||atlas.capacity()<static_count+capacity||static_count>512)return false;
 ModTexturePixels blank{};for(unsigned i=0;i<capacity;++i)if(!atlas.insert(static_count+i,blank.data(),blank.size()))return false;
 base_=static_count;count_=capacity;return true;
}
bool ParticleDebrisAtlas::bind(TextureAtlas& atlas,const ModTexturePixels& pixels,uint64_t now,uint16_t& tile){
 if(!count_)return false;
 bool visible=false;for(unsigned i=3;i<pixels.size();i+=4)visible|=pixels[i]!=0;if(!visible)return false;
 const auto retire=now>UINT64_MAX-2000?UINT64_MAX:now+2000;
 for(unsigned i=0;i<count_;++i){auto& slot=slots_[i];if(slot.valid&&slot.pixels==pixels){slot.used_until=std::max(slot.used_until,retire);tile=uint16_t(base_+i);return true;}}
 for(unsigned i=0;i<count_;++i){auto& slot=slots_[i];if(!slot.valid||now>=slot.used_until){const unsigned id=base_+i;if(!atlas.replace16(id,pixels.data(),pixels.size()))return false;slot.pixels=pixels;slot.used_until=retire;slot.valid=true;tile=uint16_t(id);++revision_;return true;}}
 return false;
}
}
