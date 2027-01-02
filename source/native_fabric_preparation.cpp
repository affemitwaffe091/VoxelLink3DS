#include "native_fabric_preparation.hpp"
namespace mc {
void NativeFabricPreparationJob::run(){
    prepared={};if(discard_prepared_assets)discard_prepared_assets(visitor_context);
    auto finish=[&](ResourceError error){
        const bool cancelled=progress.cancel.load();
        if(cancelled||error!=ResourceError::none){prepared={};if(discard_prepared_assets)discard_prepared_assets(visitor_context);}
        progress.error=error;progress.state=cancelled?ResourceState::cancelled:error==ResourceError::none?ResourceState::complete:ResourceState::failed;
        done.store(true,std::memory_order_release);
    };
    progress.state=ResourceState::working;progress.error=ResourceError::none;
    if((visit_archive&&!discard_prepared_assets)||progress.cancel.load()||!expected.valid()||!expected.identity.matches_profile(profile)||instance>=4||!instance_generation||profile.modules.empty()||!resident_budget||resident_budget>native_fact_resident_cap){finish(ResourceError::integrity);return;}
    NativeFabricPrepared next;next.profile=profile;next.expected=expected;next.instance=instance;next.instance_generation=instance_generation;
    // Validate the independently reviewed payload first, but it stays worker
    // private until the complete actual active archive set matches. Reading
    // exact selected resource entries can then reuse each one-pass archive
    // fingerprint/index instead of hashing a 192 MiB JAR a second time.
    next.facts=std::make_unique<NativeGameplayFacts>();
    if(!load_installed_native_facts(managed_fact_root,expected,expected.identity,*next.facts,&progress.cancel,resident_budget)||progress.cancel.load()){finish(ResourceError::integrity);return;}
    struct Visit {NativeFabricPreparationJob* job;const NativeGameplayFacts* facts;} visit{this,next.facts.get()};
    auto verify_and_visit=[](void* context,const NativeFabricAuditEntry& row,NativeModResourceArchive& archive,ResourceProgress& progress){
        const auto& input=*static_cast<Visit*>(context);const auto& job=*input.job;
        bool exact=false,selected=false;
        for(const auto& a:job.expected.identity.artifacts)if(a==row.artifact)exact=true;
        for(const auto& id:job.profile.modules)if(id==row.artifact.mod_id)selected=true;
        return exact&&(!selected||!job.visit_archive||job.visit_archive(job.visitor_context,*input.facts,row,archive,progress));
    };
    if(!audit_native_fabric_profile(packages,profile,expected.identity.protocol,progress,next.audit,verify_and_visit,&visit)||!next.audit.identity_complete||
       !(next.audit.identity==expected.identity)||next.audit.exact_conflicts){finish(ResourceError::integrity);return;}
    // An exact runtime witness binds the entire artifact set; an unresolved
    // generic metadata expression cannot by itself authorize a different set.
    for(const auto& selected:profile.modules){
        bool exists=false;for(const auto& a:next.audit.identity.artifacts)if(a.mod_id==selected){exists=true;break;}
        if(!exists){finish(ResourceError::integrity);return;}
    }
    if(!next.ready()){finish(ResourceError::integrity);return;}
    prepared=std::move(next);finish(ResourceError::none);
}
}
