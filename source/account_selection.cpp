#include "account_selection.hpp"
#include <algorithm>
namespace mc::account {
namespace {
constexpr uint32_t v1=0x31534c41,v2=0x32534c41;
uint32_t read32(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
void put32(uint8_t* p,uint32_t n){for(unsigned i=0;i<4;++i)p[i]=uint8_t(n>>(8*i));}
uint32_t check(const uint8_t* p,size_t n){uint32_t h=2166136261u;for(size_t i=0;i<n;++i){h^=p[i];h*=16777619u;}return h;}
}
bool valid_account_label(std::string_view name){
    return name.size()<=16&&name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")==name.npos;
}
bool encode_account_selection(unsigned slot,const AccountLabels& labels,std::array<uint8_t,selector_v2_bytes>& out){
    if(slot>=slot_count)return false;
    for(const auto& name:labels)if(!valid_account_label(name))return false;
    out={};put32(out.data(),v2);put32(out.data()+4,slot);
    for(unsigned i=0;i<slot_count;++i)std::copy(labels[i].begin(),labels[i].end(),out.begin()+8+17*i);
    put32(out.data()+out.size()-4,check(out.data(),out.size()-4));return true;
}
bool decode_account_selection(const uint8_t* bytes,size_t size,unsigned& slot,AccountLabels& labels){
    if(!bytes||size<12)return false;
    const auto magic=read32(bytes),selected=read32(bytes+4);
    if(selected>=slot_count)return false;
    AccountLabels next;
    if(magic==v1&&size==12){
        if(read32(bytes+8)!=(v1^selected))return false;
    }else if(magic==v2&&size==selector_v2_bytes){
        if(read32(bytes+size-4)!=check(bytes,size-4))return false;
        for(unsigned i=0;i<slot_count;++i){
            const auto* field=bytes+8+17*i;
            size_t n=0;while(n<17&&field[n])++n;
            if(n>=17)return false;
            for(size_t j=n;j<17;++j)if(field[j])return false;
            next[i].assign(reinterpret_cast<const char*>(field),n);
            if(!valid_account_label(next[i]))return false;
        }
    }else return false;
    slot=selected;labels=std::move(next);return true;
}
}
