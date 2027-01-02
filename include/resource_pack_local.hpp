#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <istream>
#include <map>
#include <string>
#include <vector>
namespace mc {
struct ResourcePackOffer {
    std::array<uint8_t,16> id{};
    std::string url,sha1;
    bool required=false;
    uint64_t session_generation=0;
};
class ResourcePackConsent {
    ResourcePackOffer offer_{};bool pending_=false,approved_=false;
public:
    bool present(const ResourcePackOffer&);
    bool decide(const std::array<uint8_t,16>& id,uint64_t generation,bool allow);
    bool permits(const std::array<uint8_t,16>& id,uint64_t generation,const std::string& sha1)const;
    void clear(){offer_={};pending_=approved_=false;}
    const ResourcePackOffer* pending()const{return pending_?&offer_:nullptr;}
};
// Independent bounded immutable local ZIP reader. Does not extract paths,
// fetch URLs, execute content, accept or acknowledge a server pack.
class LocalResourcePack {
    struct Entry {uint32_t offset=0,packed=0,size=0,crc=0;uint16_t method=0;};
    std::vector<uint8_t> archive_;
    std::string verified_sha1_,verified_sha256_;
    std::map<std::string,Entry,std::less<>> entries_;
    size_t ignored_=0;
public:
    static constexpr size_t archive_cap=16u*1024u*1024u,entry_cap=4u*1024u*1024u;
    bool load(std::istream&,const std::string& expected_sha1,bool explicitly_authorized);
    // Same fail-closed archive replacement semantics; cooperative cancel.
    bool load(std::istream&,const std::string& expected_sha1,bool explicitly_authorized,const std::atomic<bool>* cancel);
    bool has_asset(const std::string& path)const{return entries_.count(path)!=0;}
    bool read_asset(const std::string&,std::vector<uint8_t>& out,size_t cap=entry_cap)const;
    std::vector<std::string> paths()const;
    size_t ignored_entries()const{return ignored_;}
    const std::string& verified_sha1()const{return verified_sha1_;}
    const std::string& verified_sha256()const{return verified_sha256_;}
    size_t entries()const{return entries_.size();}
    size_t archive_bytes()const{return archive_.size();}
    void clear(){std::vector<uint8_t>().swap(archive_);entries_.clear();verified_sha1_.clear();verified_sha256_.clear();ignored_=0;}
};
}
