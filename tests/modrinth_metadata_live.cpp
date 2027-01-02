#include "modrinth_store.hpp"
#include <curl/curl.h>
#include <cassert>
#include <cstdio>
int main(int argc,char** argv){
    assert(argc==2||argc==3);assert(curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK);
    using namespace mc;ResourceProgress progress;
    const std::string query=argc==3?argv[2]:"Fabric API";
    StoreFilter filter{"26.4.1","fabric"};std::vector<StoreProject> projects;
    if(!browse_store(StoreKind::mod,argv[1],progress,projects,query,0,filter)){
        fprintf(stderr,"Modrinth supported-version metadata query failed: %s\n",resource_error_text(progress.error.load()));return 2;
    }
    printf("Modrinth actual Fabric mod search, 26.4.1: %zu records\n",projects.size());
    // If latest version has no matching published projects yet, keep that
    // truthful outcome and separately qualify browse-only older metadata.
    if(projects.empty()){
        filter.game="1.21.1";
        if(!browse_store(StoreKind::mod,argv[1],progress,projects,query,0,filter))return 2;
        printf("Modrinth browse-only older metadata 1.21.1: %zu records\n",projects.size());
    }
    if(!projects.empty()){
        const StoreProject* chosen=&projects.front();
        for(const auto& item:projects)if(item.title==query){chosen=&item;break;}
        StoreFile file;
        if(!resolve_store_file(*chosen,StoreKind::mod,argv[1],progress,file,filter)){
            fprintf(stderr,"No compatible verified file for actual project metadata\n");return 2;
        }
        StoreLookupContext context{argv[1],&progress};StoreInstallPlan plan;
        auto result=plan_store_dependencies(file,filter,lookup_store_dependency,&context,plan);
        printf("Actual project %s, matching digest-bearing metadata %u bytes, dependency plan %u, %zu required/%zu optional; no archive acquired or executed\n",chosen->title.c_str(),file.size,unsigned(result),plan.required.size(),plan.optional.size());
        assert(result==StorePlanError::none&&validate_store_plan(plan));
    }
    curl_global_cleanup();
}
