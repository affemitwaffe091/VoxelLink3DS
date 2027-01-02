#include "modpack_plan.hpp"
#include <curl/curl.h>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
    if(argc!=4||curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK)return 2;
    PackPlan p;if(!read_pack_plan(argv[1],p)||p.files.empty())return 3;
    ResourceProgress progress;progress.state.store(ResourceState::working);
    download_pack_plan(p,argv[2],argv[3],progress);
    curl_global_cleanup();
    std::printf("Files: %zu, expected: %u, verified: %u, state: %u (%s)\n",p.files.size(),p.bytes,progress.bytes.load(),unsigned(progress.state.load()),resource_error_text(progress.error.load()));
    return progress.state.load()==ResourceState::complete&&progress.bytes.load()==p.bytes?0:4;
}
