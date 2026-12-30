#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <vector>
#include <zlib.h>
namespace mc {
// Fixed little-endian, append-only QA record. 128-byte VXLTRC1 header,
// followed by exact unsigned 32-bit submitted interval microseconds.
// Header: magic8, run_ms Q, count I, dropped I, payload CRC32 I,
// mode length I, zero-padded mode96. No replay or externally sourced data.
struct TraceWrite {size_t expected=0,written=0,bytes=0;bool ok=false;};
inline void binary_u32(uint8_t* p,uint32_t v){for(unsigned i=0;i<4;++i)p[i]=uint8_t(v>>(i*8));}
inline void binary_u64(uint8_t* p,uint64_t v){for(unsigned i=0;i<8;++i)p[i]=uint8_t(v>>(i*8));}
inline TraceWrite append_trace_binary(FILE* f,uint64_t run_ms,std::string_view mode,const std::vector<uint32_t>& samples,size_t dropped,size_t file_cap){
 TraceWrite r{samples.size(),0,0,false};
 if(!f||mode.empty()||mode.size()>96||samples.size()>65536||dropped>UINT32_MAX)return r;
 for(char c:mode)if(c<'!'||c>'~'||c==',')return r;
 if(std::fseek(f,0,SEEK_END)!=0)return r;
 const long offset=std::ftell(f);const size_t payload=samples.size()*sizeof(uint32_t);
 if(offset<0||size_t(offset)>file_cap||128>file_cap-size_t(offset)||payload>file_cap-size_t(offset)-128)return r;
 std::array<uint8_t,128> h{};std::memcpy(h.data(),"VXLTRC1",7);binary_u64(h.data()+8,run_ms);binary_u32(h.data()+16,uint32_t(samples.size()));binary_u32(h.data()+20,uint32_t(dropped));
 // Native ARM11 and host test targets are little-endian. Keep explicit guard.
 const uint16_t endian=1;if(*reinterpret_cast<const uint8_t*>(&endian)!=1)return r;
 const auto crc=crc32(0,reinterpret_cast<const Bytef*>(samples.data()),static_cast<uInt>(payload));binary_u32(h.data()+24,uint32_t(crc));binary_u32(h.data()+28,uint32_t(mode.size()));std::memcpy(h.data()+32,mode.data(),mode.size());
 if(std::fwrite(h.data(),1,h.size(),f)!=h.size())return r;
 r.bytes=h.size();
 if(payload){r.written=std::fwrite(samples.data(),sizeof(uint32_t),samples.size(),f);r.bytes+=r.written*sizeof(uint32_t);if(r.written!=samples.size())return r;}
 r.ok=std::fflush(f)==0;return r;
}
}
