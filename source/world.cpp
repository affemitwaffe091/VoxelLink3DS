#include "world.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>

namespace mc {
static std::int32_t floor16(std::int32_t n) noexcept {
    const std::int32_t q=n/16,r=n%16;
    return q-(r<0?1:0);
}
static unsigned local16(std::int32_t n) noexcept {
    return static_cast<unsigned>(n)&15u;
}
SectionPos section_position(std::int32_t x,std::int32_t y,std::int32_t z) noexcept {
    return {floor16(x),floor16(y),floor16(z)};
}
bool Section::assign(const BlockState* states,std::size_t count) {
    if(!states || count!=SECTION_VOLUME) return false;
    Section next;
    next.uniform_=states[0];
    if(std::all_of(states,states+count,[&](BlockState v){return v==next.uniform_;})) {
        *this=std::move(next); return true;
    }
    // Most natural sections have few distinct states. Collect up to sixteen
    // sorted IDs without allocating/sorting 4096 elements, then fall back to
    // the original general path for wider palettes. Preserve identical ordering.
    std::array<BlockState,16> small{};
    size_t small_size=1;small[0]=states[0];BlockState last=states[0];
    bool small_fit=true;
    for(size_t i=1;i<count;++i){
        auto v=states[i];if(v==last)continue;last=v;
        auto at=std::lower_bound(small.begin(),small.begin()+small_size,v);
        if(at!=small.begin()+small_size&&*at==v)continue;
        if(small_size==small.size()){small_fit=false;break;}
        std::move_backward(at,small.begin()+small_size,small.begin()+small_size+1);
        *at=v;++small_size;
    }
    std::vector<BlockState> wide;
    const BlockState* first=small.data();size_t unique_size=small_size;
    if(!small_fit){
        wide.assign(states,states+count);std::sort(wide.begin(),wide.end());
        wide.erase(std::unique(wide.begin(),wide.end()),wide.end());
        first=wide.data();unique_size=wide.size();
    }
    unsigned bits=1;
    while((std::size_t(1)<<bits)<unique_size) ++bits;
    std::size_t words=(count*bits+31)/32;
    if(words*sizeof(std::uint32_t)+unique_size*sizeof(BlockState)>=count*sizeof(BlockState)){
        next.bits_=32; next.data_.assign(states,states+count);
    } else {
        next.bits_=bits;
        next.palette_.assign(first,first+unique_size);
        next.data_.assign(words,0);
        std::uint32_t idx=static_cast<std::uint32_t>(std::lower_bound(first,first+unique_size,states[0])-first);
        last=states[0];
        for(std::size_t i=0;i<count;++i){
            if(states[i]!=last){last=states[i];idx=static_cast<std::uint32_t>(std::lower_bound(first,first+unique_size,last)-first);}
            const std::size_t bit=i*bits, w=bit>>5;
            const unsigned shift=static_cast<unsigned>(bit&31);
            next.data_[w] |= idx<<shift;
            if(shift+bits>32) next.data_[w+1] |= idx>>(32-shift);
        }
    }
    *this=std::move(next);
    return true;
}
BlockState Section::at(std::size_t i) const noexcept {
    if(i>=SECTION_VOLUME) return 0;
    if(!bits_) return uniform_;
    if(bits_==32) return data_[i];
    const std::size_t bit=i*bits_,w=bit>>5;
    const unsigned shift=static_cast<unsigned>(bit&31);
    std::uint32_t v=data_[w]>>shift;
    if(shift+bits_>32) v|=data_[w+1]<<(32-shift);
    return palette_[v&((1u<<bits_)-1u)];
}
BlockState Section::get(unsigned x,unsigned y,unsigned z) const noexcept {
    if(x>=16||y>=16||z>=16) return 0;
    return at(section_index(x,y,z));
}
bool Section::all_palette_states(bool (*predicate)(BlockState,void*),void* context) const {
    if(!predicate||bits_==32)return false;
    if(!bits_)return predicate(uniform_,context);
    return std::all_of(palette_.begin(),palette_.end(),[&](BlockState state){return predicate(state,context);});
}
void Section::unpack(BlockState* out) const noexcept {
    for(std::size_t i=0;i<SECTION_VOLUME;++i) out[i]=at(i);
}
bool Section::try_set_existing(std::size_t i,BlockState value) noexcept {
    if(i>=SECTION_VOLUME) return false;
    if(!bits_) return value==uniform_;
    if(bits_==32){data_[i]=value;return true;}
    auto found=std::lower_bound(palette_.begin(),palette_.end(),value);
    if(found==palette_.end()||*found!=value) return false;
    const auto index=static_cast<std::uint32_t>(found-palette_.begin());
    const auto mask=(1u<<bits_)-1u;
    std::size_t bit=i*bits_,w=bit>>5;
    unsigned shift=static_cast<unsigned>(bit&31);
    data_[w]=(data_[w]&~(mask<<shift))|(index<<shift);
    if(shift+bits_>32){
        const auto n=32u-shift;
        data_[w+1]=(data_[w+1]&~(mask>>n))|(index>>n);
    }
    return true;
}
bool Section::same_values(const Section& other)const noexcept{
    if(bits_==other.bits_&&uniform_==other.uniform_&&palette_==other.palette_&&data_==other.data_)return true;
    for(size_t i=0;i<SECTION_VOLUME;++i)if(at(i)!=other.at(i))return false;
    return true;
}
std::size_t Section::bytes() const noexcept {
    return sizeof(*this)+palette_.capacity()*sizeof(BlockState)+data_.capacity()*sizeof(std::uint32_t);
}
bool World::valid_position(SectionPos pos) noexcept {
    // Includes ordinary Java world border, bounds integer mesh coordinates away
    // from overflow. Dimension height limits are a protocol/registry concern.
    constexpr std::int32_t limit=1875000;
    return pos.x>=-limit&&pos.x<=limit&&pos.y>=-limit&&pos.y<=limit&&pos.z>=-limit&&pos.z<=limit;
}
bool World::put_section(SectionPos pos,const BlockState* states,std::size_t count) {
    if(!valid_position(pos)||!states||count!=SECTION_VOLUME) return false;
    auto it=sections_.find(pos);
    if(it==sections_.end()&&sections_.size()>=max_sections_) return false;
    Section fresh;
    if(!fresh.assign(states,count)) return false;
    const auto old=it==sections_.end()?0u:charge(it->second);
    const auto new_charge=charge(fresh);
    if(new_charge>budget_||bytes_-old>budget_-new_charge) return false;
    if(it==sections_.end()) sections_.emplace(pos,std::move(fresh));
    else it->second=std::move(fresh);
    bytes_=bytes_-old+new_charge;
    return true;
}
const Section* World::section(SectionPos pos) const noexcept {
    const auto it=sections_.find(pos);
    return it==sections_.end()?nullptr:&it->second;
}
BlockState World::block(std::int32_t x,std::int32_t y,std::int32_t z) const noexcept {
    auto* s=section(section_position(x,y,z));
    return s?s->get(local16(x),local16(y),local16(z)):0;
}
bool World::set_block(std::int32_t x,std::int32_t y,std::int32_t z,BlockState value) {
    auto pos=section_position(x,y,z);
    if(!valid_position(pos)) return false;
    auto it=sections_.find(pos);
    auto* old=it==sections_.end()?nullptr:&it->second;
    const auto index=section_index(local16(x),local16(y),local16(z));
    if(old&&old->try_set_existing(index,value)) return true;
    if(!old&&!value) return true;
    // Keep scratch on heap; the section recompression transient is bounded.
    std::vector<BlockState> data(SECTION_VOLUME,0);
    if(old) old->unpack(data.data());
    data[section_index(local16(x),local16(y),local16(z))]=value;
    return put_section(pos,data.data());
}
bool World::erase_section(SectionPos pos) noexcept {
    auto it=sections_.find(pos); if(it==sections_.end()) return false;
    bytes_-=charge(it->second);
    sections_.erase(it); return true;
}
std::size_t World::evict_outside(SectionPos center,unsigned horizontal,unsigned vertical) noexcept {
    std::size_t n=0;
    for(auto it=sections_.begin();it!=sections_.end();){
        const auto& p=it->first;
        auto d=[](std::int32_t a,std::int32_t b){
            auto diff=std::int64_t(a)-b;
            return static_cast<std::uint64_t>(diff<0?-diff:diff);
        };
        if(d(p.x,center.x)>horizontal||d(p.z,center.z)>horizontal||d(p.y,center.y)>vertical){
            bytes_-=charge(it->second); it=sections_.erase(it); ++n;
        }else ++it;
    }
    return n;
}
}
