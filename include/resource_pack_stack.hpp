#pragma once
#include "resource_pack_local.hpp"
#include "wire.hpp"
namespace mc {
// Official 779 statuses, response body UUID then VarInt action.
enum class PackResponse779:uint8_t {successfully_loaded=0,declined=1,failed_download=2,accepted=3,downloaded=4,invalid_url=5,failed_reload=6,discarded=7};
enum class PackStage:uint8_t {offered,accepted,verified_local,applied,declined,failed};
struct PackTicket {
    std::array<uint8_t,16> id{};
    uint64_t session_generation=0,revision=0;
};
struct PackState {PackTicket ticket;ResourcePackOffer offer;PackStage stage=PackStage::offered;uint64_t catalog_generation=0;};
struct PackReply {PackTicket ticket;PackResponse779 response;};
Bytes pack_reply_body(const PackReply&);
class ResourcePackStack {
    std::vector<PackState> entries_;
    uint64_t session_=0,next_revision_=0,last_catalog_=0;
    PackState* find(const PackTicket&);
public:
    static constexpr size_t cap=8;
    // Caller retires returned applied catalogs at safe owner/GPU boundary.
    bool begin(uint64_t fresh_session,std::vector<PackState>& retired);
    bool offer(const ResourcePackOffer&,PackTicket&,std::vector<PackState>& retired);
    bool decide(const PackTicket&,bool allow,PackReply&);
    bool verified_local(const PackTicket&,const LocalResourcePack&,PackReply&);
    // Owner calls ONLY after actual catalog activation and safe previous-user
    // retirement, with matching digest and strictly new catalog generation.
    bool applied(const PackTicket&,const std::string& digest,uint64_t catalog_generation,PackReply&);
    bool fail(const PackTicket&,PackResponse779,PackReply&);
    bool pop(const std::array<uint8_t,16>* id,std::vector<PackState>& retired);
    const std::vector<PackState>& entries()const{return entries_;}
};
}
