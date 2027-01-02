#pragma once
#include "instance_slots.hpp"
#include <cstdint>
#include <vector>
namespace mc {
struct InstanceEntry {
    bool present=false;
    uint64_t generation=0; // 0 = preserved legacy paths; others are isolated
    std::string name,version="26.4.1";
};
class InstanceRegistry {
public:
    using Entries=std::array<InstanceEntry,instance_count>;
    explicit InstanceRegistry(std::string root="sdmc:/voxellink-instances");
    // missing records may be initialized from the legacy names/paths, but
    // malformed records never silently become empty or overwrite data.
    bool load(const InstanceNames& legacy,unsigned legacy_active);
    const Entries& entries()const{return entries_;}
    bool ready()const{return ready_;}
    unsigned active()const{return active_;}
    bool create(unsigned slot,const std::string& name);
    bool duplicate(unsigned source,unsigned dest,const std::string& name);
    bool rename(unsigned slot,const std::string& name);
    bool select(unsigned slot);
    bool set_version(unsigned slot,const std::string& id);
    // Retire only non-active instances; original files retained in generation
    // path, never reused. Explicit cleanup remains a separate operation.
    bool retire(unsigned slot,bool confirmed);
    std::string settings_path(unsigned slot)const;
    std::string servers_path(unsigned slot)const;
    std::string packages_path(unsigned slot)const;
    std::string sandbox_path(unsigned slot)const;
    struct ExportInfo{std::string key,name,version;uint64_t bytes=0;bool digest_manifest=false;};
    std::vector<ExportInfo> list_exports(const std::string& root)const;
    // Local portable export: config, server list, independent local sandbox,
    // inert package archives and enablement markers. No account data, native
    // scripts, proprietary base resources or authentication-specific files.
    bool export_instance(unsigned slot,const std::string& root,std::string& key)const;
    bool import_instance(unsigned vacant,const std::string& root,const std::string& key,const std::string& name,bool confirmed);
    uint64_t storage_bytes(unsigned slot)const;
    struct RetiredStorage{unsigned count=0;uint64_t bytes=0;};
    RetiredStorage retired_storage()const;
    // Conservative exact app-owned active/retired and legacy visual roots.
    // Failure leaves output untouched; cleanup must preserve every possible base.
    bool catalog_projection_parents(std::vector<std::string>& out)const;
    // Explicit confirmed purge only of inactive, marked application-owned
    // generation directories. Legacy data and unrecognized trees untouched.
    bool purge_retired(bool confirmed);
private:
    bool commit(const Entries&,unsigned active,uint64_t serial);
    std::string dir(unsigned slot,const InstanceEntry&)const;
    std::string root_;
    Entries entries_{};
    uint64_t serial_=0;
    unsigned active_=0;
    bool ready_=false;
};
}
