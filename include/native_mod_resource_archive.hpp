#pragma once
#include "resource_download.hpp"
#include <memory>
#include <string_view>
#include <vector>
namespace mc {
constexpr uint32_t native_mod_archive_cap=192u*1024u*1024u;
constexpr unsigned native_mod_directory_cap=65535;
enum class NativeModMemberKind { metadata, blockstate, model, geometry, animation, texture, data, presentation };
struct NativeModMember {std::string name;NativeModMemberKind kind;uint32_t bytes;};
struct NativeModArchiveIdentity {uint32_t bytes=0;std::string sha1,sha512;};
struct NativeFabricRequirement {std::string id;std::vector<std::string> versions;bool negative=false;};
struct NativeFabricMetadata {
    std::string id,version,environment;
    std::vector<NativeFabricRequirement> requirements; // depends + breaks only (hard constraints)
    std::vector<NativeFabricRequirement> recommends,suggests,conflicts; // advisory, not admission authority
    std::vector<std::string> provides,licenses,nested_jar_paths,entrypoint_keys;
    unsigned nested_jars=0;bool has_entrypoints=false;
};
// Indexed read-only owner-verified JAR. Single worker owns the handle; no
// extraction, Java execution, music, or arbitrary archive member exposure.
class NativeModResourceArchive {
    struct Impl;std::unique_ptr<Impl> p_;
    bool open_impl(const std::string&,bool,const NativeModArchiveIdentity*,ResourceProgress&);
public:
    NativeModResourceArchive();~NativeModResourceArchive();
    NativeModResourceArchive(NativeModResourceArchive&&) noexcept;
    NativeModResourceArchive& operator=(NativeModResourceArchive&&) noexcept;
    bool open(const std::string&,bool explicitly_authorized,const NativeModArchiveIdentity&,ResourceProgress&);
    // Explicit local inert import: computes identity, never grants trust.
    bool open_local(const std::string&,bool explicitly_authorized,ResourceProgress&);
    bool read(std::string_view exact_path,size_t limit,std::vector<uint8_t>&,const std::atomic<bool>* cancel=nullptr)const;
    const std::vector<NativeModMember>& entries()const;
    const NativeModArchiveIdentity* identity()const;
    bool fabric_metadata(NativeFabricMetadata&,const std::atomic<bool>* cancel=nullptr)const;
    unsigned archive_entries()const;
};
}
