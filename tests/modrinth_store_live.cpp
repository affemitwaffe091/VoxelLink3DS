#include "modrinth_store.hpp"
#include <curl/curl.h>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
    if((argc!=3&&argc!=4)||curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK)return 2;
    const auto kind=argc==4?StoreKind::resourcepack:StoreKind::modpack;
    ResourceProgress p;std::vector<StoreProject> hits;StoreFile f;
    if(!browse_store(kind,argv[1],p,hits,argc==4?argv[3]:"")||hits.empty())return 3;
    std::printf("Projects: %zu / first: %s\n",hits.size(),hits[0].title.c_str());
    if(!resolve_store_file(hits[0],kind,argv[1],p,f))return 4;
    std::printf("File: %s (%u bytes)\n",f.filename.c_str(),f.size);
    p.state.store(ResourceState::working);
    download_store_file(f,kind,argv[1],argv[2],p);
    curl_global_cleanup();
    std::printf("Result: %u bytes=%u %s\n",unsigned(p.state.load()),p.bytes.load(),resource_error_text(p.error.load()));
    return p.state.load()==ResourceState::complete&&p.bytes.load()==f.size?0:5;
}
