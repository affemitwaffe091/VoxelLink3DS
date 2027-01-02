#include "native_fabric_visual_preparation.hpp"
#include <algorithm>
namespace mc {
bool NativeFabricVisualPreparation::run(std::unique_ptr<PreparedVisualMaterials> base){
    discard();facts_job.prepared={};visual=std::move(base);
    auto fail=[&](){visual.reset();facts_job.prepared={};discard();facts_job.progress.error=ResourceError::integrity;facts_job.progress.state=facts_job.progress.cancel.load()?ResourceState::cancelled:ResourceState::failed;facts_job.done=true;return false;};
    if(!visual||!visual->generation||visual->root.empty()||!native_digest(visual->sha256,64)||!visual->materials.atlas().count()||
       requests.size()>native_fabric_module_cap||facts_job.progress.cancel.load()){return fail();}
    for(size_t i=0;i<requests.size();++i){
        const auto& id=requests[i].mod_id;
        if(!native_fabric_module_id(id)||std::find(facts_job.profile.modules.begin(),facts_job.profile.modules.end(),id)==facts_job.profile.modules.end()){
            return fail();
        }
        for(size_t j=0;j<i;++j)if(requests[j].mod_id==id){return fail();}
    }
    facts_job.visitor_context=this;
    facts_job.discard_prepared_assets=[](void* context){static_cast<NativeFabricVisualPreparation*>(context)->discard();};
    facts_job.visit_archive=[](void* context,const NativeGameplayFacts& facts,const NativeFabricAuditEntry& row,NativeModResourceArchive& archive,ResourceProgress& progress){
        auto& self=*static_cast<NativeFabricVisualPreparation*>(context);
        const auto request=std::find_if(self.requests.begin(),self.requests.end(),[&](const auto& wanted){return wanted.mod_id==row.artifact.mod_id;});
        if(request==self.requests.end())return true; // explicitly selected nonvisual module
        if(!self.visual||std::find(self.completed.begin(),self.completed.end(),row.artifact.mod_id)!=self.completed.end())return false;
        NativeModTerrainReport report;
        if(!bind_verified_native_mod_visuals(self.visual->materials,self.mod_icons,facts,self.facts_job.expected.identity,self.facts_job.expected.source_sha256,archive,*request,progress,report)||
           report.bound!=report.expected||report.items_bound!=report.items_expected||report.retained_bytes_estimate>6u*1024u*1024u)return false;
        self.completed.push_back(row.artifact.mod_id);self.reports.push_back(std::move(report));return true;
    };
    facts_job.done=false;facts_job.run();
    facts_job.visitor_context=nullptr;facts_job.visit_archive=nullptr;facts_job.discard_prepared_assets=nullptr;
    if(facts_job.progress.cancel.load()||facts_job.progress.state!=ResourceState::complete||!facts_job.prepared.ready()||completed.size()!=requests.size()){
        return fail();
    }
    valid=true;return true;
}
}
