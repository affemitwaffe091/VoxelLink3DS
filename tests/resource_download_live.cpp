// Explicit opt-in local download of official files; no credentials or redistribution.
#include "resource_download.hpp"
#include <curl/curl.h>
#include <cstdio>
int main(int argc,char** argv){
    if(argc!=3)return 2;
    if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK)return 3;
    mc::ResourceProgress p;p.state.store(mc::ResourceState::working);
    mc::download_official_resources(p,argv[1],argv[2]);
    curl_global_cleanup();
    std::printf("state=%u bytes=%u %s\n",unsigned(p.state.load()),p.bytes.load(),mc::resource_error_text(p.error.load()));
    return p.state.load()==mc::ResourceState::complete&&p.bytes.load()==mc::resource_total_bytes?0:1;
}
