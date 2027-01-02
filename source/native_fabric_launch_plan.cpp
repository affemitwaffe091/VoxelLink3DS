#include "native_fabric_launch_plan.hpp"
#include <algorithm>
namespace mc {
bool NativeFabricLaunchSpec::valid()const{
    const auto root=[](const std::string& path){return !path.empty()&&path.size()<=220&&path.find('\0')==path.npos&&path.find_first_of("\r\n")==path.npos&&path.find("..")==path.npos;};
    Endpoint parsed;
    if(!parse_endpoint(endpoint_text(endpoint),parsed)||!matches_endpoint(parsed)||instance>=4||!instance_generation||!root(packages)||!root(managed_facts)||packages==managed_facts||!fact_budget||fact_budget>native_fact_resident_cap||
       !receipt.valid()||!receipt.identity.matches_profile(profile)||profile.modules.empty()||visuals.size()>native_fabric_module_cap)return false;
    for(size_t i=0;i<visuals.size();++i){
        const auto& id=visuals[i].mod_id;if(std::find(profile.modules.begin(),profile.modules.end(),id)==profile.modules.end())return false;
        for(size_t j=0;j<i;++j)if(visuals[j].mod_id==id)return false;
    }
    return true;
}
bool make_private_reference_launch_spec(const NativeFabricProfile& profile,const Endpoint& endpoint,unsigned instance,uint64_t generation,const std::string& packages,const std::string& managed,size_t budget,NativeFabricLaunchSpec& out){
    NativeFabricLaunchSpec next;NativeStaticContentContract content;
    if(!endpoint.explicit_port||!native_reference_fixture_endpoint(endpoint.host,endpoint.port)||!native_reference_fixture_receipt(next.receipt)||
       !native_reference_fixture_contract(content)||profile.modules.size()!=2||
       std::find(profile.modules.begin(),profile.modules.end(),"fabric-api")==profile.modules.end()||
       std::find(profile.modules.begin(),profile.modules.end(),content.module_id)==profile.modules.end())return false;
    next.profile=profile;next.endpoint=endpoint;next.instance=instance;next.instance_generation=generation;next.packages=packages;next.managed_facts=managed;next.fact_budget=budget;
    NativeModTerrainRequest request;request.mod_id=content.module_id;if(!content.blocks.empty())request.block_namespaces={content.name_space};if(!content.items.empty())request.item_namespaces={content.name_space};
    if(!request.block_namespaces.empty()||!request.item_namespaces.empty())next.visuals.push_back(std::move(request));
    if(!next.valid())return false;
    out=std::move(next);return true;
}
bool install_reviewed_reference_facts(const NativeFabricLaunchSpec& spec,const std::string& source,ResourceProgress& progress){
    NativeFactReceipt compiled;
    if(!spec.valid()||!native_reference_fixture_receipt(compiled)||!native_fact_receipt_matches(compiled,spec.receipt)||progress.cancel.load())return false;
    NativeFabricAudit audit;
    if(!audit_native_fabric_profile(spec.packages,spec.profile,spec.receipt.identity.protocol,progress,audit)||
       !audit.identity_complete||!(audit.identity==spec.receipt.identity)||audit.exact_conflicts)return false;
    return install_native_fact_file(source,spec.managed_facts,spec.receipt,audit.identity,progress);
}
std::unique_ptr<NativeFabricVisualPreparation> make_native_fabric_visual_preflight(const NativeFabricLaunchSpec& spec){
    if(!spec.valid())return {};
    auto out=std::make_unique<NativeFabricVisualPreparation>();
    auto& facts=out->facts_job;facts.profile=spec.profile;facts.expected=spec.receipt;facts.packages=spec.packages;facts.managed_fact_root=spec.managed_facts;facts.instance=spec.instance;
    facts.instance_generation=spec.instance_generation;facts.resident_budget=spec.fact_budget;out->requests=spec.visuals;return out;
}
}
