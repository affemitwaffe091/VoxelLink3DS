#pragma once
#include "trace_binary.hpp"
#include <string_view>
namespace mc {
// Single append-only disk record for both telemetry tables and interval trace.
// One bounded contiguous fwrite; CRC over exact payload, no secret data.
struct QaBundleWrite {size_t written=0,bytes=0;bool ok=false;};
inline QaBundleWrite append_qa_bundle(FILE* f,uint64_t run,bool trace,std::string_view summary,
    std::string_view telemetry_header,std::string_view telemetry,size_t trows,size_t tdrop,
    std::string_view coverage_header,std::string_view coverage,size_t crows,size_t cdrop,
    const std::vector<uint32_t>& samples,size_t dropped,size_t cap){
    QaBundleWrite out{};constexpr size_t limit=512u*1024u,header_size=64;
    if(!f||samples.size()>65536||dropped>UINT32_MAX||trows>UINT32_MAX||tdrop>UINT32_MAX||crows>UINT32_MAX||cdrop>UINT32_MAX||summary.size()>1024||telemetry.size()>limit||coverage.size()>limit||telemetry_header.size()>2048||coverage_header.size()>2048||(!trace&&(!summary.empty()||!samples.empty()||dropped))||(trace&&summary.empty()))return out;
    const size_t ts=telemetry.empty()?0:telemetry_header.size()+telemetry.size(),cs=coverage.empty()?0:coverage_header.size()+coverage.size(),fs=samples.size()*4;
    const size_t payload=summary.size()+ts+cs+fs,total=header_size+payload;
    if(std::fseek(f,0,SEEK_END)!=0)return out;
    const long pos=std::ftell(f);if(pos<0||size_t(pos)>cap||total>cap-size_t(pos))return out;
    const uint16_t endian=1;if(*reinterpret_cast<const uint8_t*>(&endian)!=1)return out;
    std::vector<uint8_t> bytes(total);auto* h=bytes.data();std::memcpy(h,"VXLQA18",7);binary_u64(h+8,run);
    uint32_t fields[]={uint32_t(trace),uint32_t(samples.size()),uint32_t(dropped),uint32_t(trows),uint32_t(tdrop),uint32_t(crows),uint32_t(cdrop),uint32_t(summary.size()),uint32_t(ts),uint32_t(cs),uint32_t(fs)};
    for(size_t i=0;i<11;++i)binary_u32(h+16+i*4,fields[i]);
    size_t at=header_size;
    auto copy=[&](std::string_view v){if(!v.empty()){std::memcpy(bytes.data()+at,v.data(),v.size());at+=v.size();}};
    copy(summary);if(ts){copy(telemetry_header);copy(telemetry);}if(cs){copy(coverage_header);copy(coverage);}if(fs)std::memcpy(bytes.data()+at,samples.data(),fs);
    binary_u32(h+60,uint32_t(crc32(0,bytes.data()+header_size,static_cast<uInt>(payload))));
    out.bytes=std::fwrite(bytes.data(),1,total,f);out.ok=out.bytes==total&&std::fflush(f)==0;out.written=out.ok?samples.size():0;return out;
}
}
