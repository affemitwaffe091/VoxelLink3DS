#pragma once
#include "resource_download.hpp"
#include <map>
#include <string>
#include <vector>
namespace mc {
// This catalog includes non-musical, non-streaming short sound effects only.
// Parsing metadata does not download the indexed sounds or license redistribution.
extern const ResourceArtifact official_sound_definitions;
struct IndexedEffect {
    std::string object,sha1,filename,url;uint32_t bytes=0;
    ResourceArtifact artifact()const{return {filename.c_str(),url.c_str(),sha1.c_str(),bytes};}
};
struct EffectSelection {const IndexedEffect* effect=nullptr;float volume=1,pitch=1;};
struct EffectCatalogReport {unsigned events=0,files=0,excluded_events=0,excluded_choices=0,selected_files=0,installed_files=0;uint64_t total_bytes=0,selected_bytes=0,installed_bytes=0;};
class SoundEffectCatalog {
    struct Choice {std::string target;unsigned weight=1;float volume=1,pitch=1;bool event=false;};
    struct Event {std::vector<Choice> choices;};
    std::map<std::string,IndexedEffect> files_;std::map<std::string,Event> events_;
public:
    // Generic bounded parser is for local fixtures; production calls load_official.
    bool parse(const std::string& definitions,const std::string& index,EffectCatalogReport&);
    bool load_official(const std::string& definitions,const std::string& index,EffectCatalogReport&);
    bool select(const std::string& event,uint64_t seed,EffectSelection&)const;
    bool contains(const std::string& event)const{return events_.count(event)!=0;}
    // Explicit opt-in installation plan, deduplicated by actual object hash;
    // caller owns returned descriptors and must use ordinary reviewed TLS downloader.
    std::vector<IndexedEffect> install_plan(size_t max_files,uint64_t max_bytes)const;
};
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
// Explicit user-invoked library preparation, bounded and resumable using
// exact official metadata and the ordinary reviewed HTTPS downloader.
void download_official_sound_library(ResourceProgress&,const char* ca,const std::string& download_root,size_t max_files,uint64_t max_bytes,EffectCatalogReport&);
#endif
bool nonmusical_sound_event(const std::string& name);
}
