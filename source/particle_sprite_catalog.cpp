#include "particle_sprite_catalog.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
namespace mc { namespace {uint32_t le(const uint8_t* v,unsigned n){uint32_t r=0;for(unsigned i=0;i<n;++i)r|=uint32_t(v[i])<<(8*i);return r;}}
bool ParticleSpriteCatalog::load(std::istream& in,uint32_t protocol){uint8_t h[12];if(protocol!=779||!in.read(reinterpret_cast<char*>(h),12)||std::memcmp(h,"VPT1",4)||le(h+4,4)!=protocol)return false;unsigned rows=le(h+8,2),tiles=le(h+10,2);if(!rows||rows>128||!tiles||tiles>512)return false;std::map<uint16_t,std::vector<uint16_t>> next;for(unsigned i=0;i<rows;++i){uint8_t b[3];if(!in.read(reinterpret_cast<char*>(b),3))return false;unsigned id=le(b,2),n=b[2];if(id>=128||!n||n>64||next.count(uint16_t(id)))return false;auto& row=next[uint16_t(id)];for(unsigned j=0;j<n;++j){uint8_t q[2];if(!in.read(reinterpret_cast<char*>(q),2)||le(q,2)>=tiles)return false;row.push_back(uint16_t(le(q,2)));}}std::vector<ModTexturePixels> images(tiles);for(auto& image:images)if(!in.read(reinterpret_cast<char*>(image.data()),image.size()))return false;if(in.peek()!=std::char_traits<char>::eof())return false;records_.swap(next);tiles_.swap(images);return true;}
bool ParticleSpriteCatalog::frame(uint32_t type,double age,uint16_t& tile)const{if(type>=128||!std::isfinite(age)||age<0||age>1)return false;auto row=records_.find(uint16_t(type));if(row==records_.end())return false;size_t index=std::min(row->second.size()-1,size_t(age*row->second.size()));tile=row->second[index];return true;}
}
