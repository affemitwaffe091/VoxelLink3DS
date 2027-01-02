#include "launcher_versions.hpp"
#include <curl/curl.h>
#include <cassert>
#include <cstdio>
int main(int argc,char** argv){
    assert(argc==4);
    std::vector<mc::CatalogVersion> catalog;
    assert(mc::load_version_catalog(argv[1],catalog));
    auto* entry=mc::find_catalog_version(catalog,"26.4");
    assert(entry&&entry->playable()&&entry->protocol==778);
    assert(curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK);
    mc::ResourceProgress progress;
    mc::VersionInstallation version;
    mc::acquire_version_metadata(progress,argv[2],argv[3],*entry,"26.4.1",version);
    assert(progress.state.load()==mc::ResourceState::complete);
    assert(version.protocol==778&&version.wire_abi==779&&version.source_version=="26.4.1");
    assert(mc::load_version_installation(argv[3],*entry,version));
    printf("Official 26.4 metadata verified; per-version receipt protocol %u, shared content ABI %u; no game archive fetched\n",version.protocol,version.wire_abi);
    curl_global_cleanup();
}
