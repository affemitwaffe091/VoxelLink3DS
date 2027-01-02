#include "launcher_versions.hpp"
#include <curl/curl.h>
#include <cassert>
#include <cstdio>
int main(int argc,char** argv){
    assert(argc==3);
    assert(curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK);
    mc::ResourceProgress p;std::vector<mc::CatalogVersion> catalog;
    mc::refresh_version_catalog(p,argv[1],argv[2],catalog);
    if(p.state.load()!=mc::ResourceState::complete){
        fprintf(stderr,"strict official metadata request failed: %s (%u bytes)\n",mc::resource_error_text(p.error.load()),p.bytes.load());return 2;
    }
    const auto* supported=mc::find_catalog_version(catalog,"26.4.1");
    assert(supported&&supported->playable()&&supported->protocol==779);
    std::vector<mc::CatalogVersion> cached;
    assert(mc::load_version_catalog(argv[2],cached)&&cached.size()==catalog.size());
    size_t playable=0;for(const auto& version:catalog)if(version.playable())++playable;
    printf("Official manifest HTTPS and cache verified: %zu records, %zu implemented adapter(s); first release/snapshot %s\n",catalog.size(),playable,catalog.front().id.c_str());
    curl_global_cleanup();
}
