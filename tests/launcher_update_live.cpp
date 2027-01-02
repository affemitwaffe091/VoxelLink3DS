#include "launcher_updates.hpp"
#include "app_version.hpp"
#include <curl/curl.h>
#include <cassert>
#include <cstdio>
int main(int argc,char** argv){
    assert(argc==2);assert(curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK);
    mc::ResourceProgress progress;mc::AppUpdateRelease release;
    const auto result=mc::check_app_update(progress,argv[1],mc::application_revision,release);
    if(result==mc::AppUpdateCheck::available)printf("Verified metadata for stable newer release %s; no package acquired\n",release.tag.c_str());
    else if(result==mc::AppUpdateCheck::current)printf("Verified stable release %s not newer; no package acquired\n",release.tag.c_str());
    else if(result==mc::AppUpdateCheck::no_release)puts("Official project release endpoint: no stable release published");
    else printf("No verified release offer: %s\n",mc::resource_error_text(progress.error.load()));
    curl_global_cleanup();
    return result==mc::AppUpdateCheck::failed?2:0;
}
