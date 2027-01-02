#include "sign_editor_779.hpp"
#include "chat_utf8.hpp"
namespace mc {
namespace {
bool supported(uint32_t p){return p==778||p==779;}
bool valid(BlockPos p){return p.x>=-30000000&&p.x<=30000000&&p.z>=-30000000&&p.z<=30000000&&p.y>=-2048&&p.y<=2047;}
int32_t signed_field(uint64_t v,unsigned n){const auto sign=int64_t(1)<<(n-1);return int32_t((int64_t(v&((uint64_t(1)<<n)-1))^sign)-sign);}
}
bool decode_sign_editor779(const Bytes& data,SignEditPosition779& out,uint32_t protocol){
    if(!supported(protocol)||data.size()!=9||data[8]>1)return false;
    uint64_t raw=0;for(size_t i=0;i<8;++i)raw=(raw<<8)|data[i];
    SignEditPosition779 next{{signed_field(raw>>38,26),signed_field(raw,12),signed_field(raw>>12,26)},data[8]==1};
    if(!valid(next.pos))return false;
    out=next;return true;
}
bool encode_sign_update779(const SignEditPosition779& target,const std::array<std::string,4>& lines,Bytes& out,uint32_t protocol){
    if(!supported(protocol)||!valid(target.pos))return false;
    const auto& p=target.pos;
    const uint64_t raw=((uint64_t(p.x)&0x3ffffffull)<<38)|((uint64_t(p.z)&0x3ffffffull)<<12)|(uint64_t(p.y)&0xfffull);
    Bytes next;for(int n=56;n>=0;n-=8)next.push_back(uint8_t(raw>>n));
    for(const auto& line:lines)if(!valid_chat_utf8(line,384,true)||!put_string(next,line,384*3))return false;
    next.push_back(target.front?1:0);out.swap(next);return true;
}
}
