#pragma once
#include "launcher_server_model_job.hpp"
namespace mc {
// Owner-only small binding. Never holds archive bytes, never acknowledges a
// packet. Configuration-only model swaps cannot coexist with texture-patch
// stacks; live removal must disconnect rather than leave stale visuals.
struct ServerModelOwnerSession {
    uint64_t session=0;
    NativeLayeredInstall lower;
    bool lower_direct=false;
    std::vector<std::string> local_names;
    std::vector<LauncherServerModelInput> active;
    bool initialized()const{return session!=0;}
    void clear(){*this=ServerModelOwnerSession{};}
    std::string local_digest()const{return lower_direct?std::string{}:lower.stack_digest;}
    bool begin(uint64_t fresh,const NativeLayeredInstall& prior,bool direct,const std::vector<std::string>& names,bool config,bool world_empty,bool no_texture_patch){
        if(!fresh||session||!config||!world_empty||!no_texture_patch||!valid_resource_stack(names)||prior.generation==0||
           prior.visual_root.empty()||prior.base_asset_root.empty()||!LauncherServerModelJob::hex(prior.vft_sha256,64)||
           direct!=(prior.visual_root==prior.base_asset_root)||direct!=names.empty()||(!direct&&!LauncherServerModelJob::hex(prior.stack_digest,64)))return false;
        session=fresh;lower=prior;lower_direct=direct;local_names=names;return true;
    }
    bool propose(const PackState& next,const std::string& sha256,const std::vector<PackState>& actual,std::vector<LauncherServerModelInput>& out)const{
        if(!session||next.stage!=PackStage::verified_local||next.ticket.session_generation!=session||!LauncherServerModelJob::hex(sha256,64)||
           active.size()+local_names.size()>=8)return false;
        auto requested=active;
        for(const auto& row:requested)if(same_server_model_ticket(row.state.ticket,next.ticket)||row.verified_sha256==sha256)return false;
        requested.push_back({next,sha256});
        return current_server_model_layers(requested,actual,session,out);
    }
    bool current(const std::vector<PackState>& actual,uint64_t fresh)const{
        if(!session||session!=fresh)return false;
        // A newly accepted/downloaded offer may be processed by the candidate
        // worker; never allow a missing or restaged previously applied layer.
        for(const auto& row:active){
            bool found=false;for(const auto& state:actual)if(same_server_model_ticket(row.state.ticket,state.ticket)&&state.stage==PackStage::applied&&state.offer.sha1==row.state.offer.sha1){found=true;break;}
            if(!found)return false;
        }
        return true;
    }
    bool candidate_current(const NativeServerModelCandidate& candidate,const std::vector<LauncherServerModelInput>& proposed,const std::vector<PackState>& actual,uint64_t fresh,const std::vector<std::string>& names,bool config,bool empty)const{
        if(!config||!empty||names!=local_names||!current(actual,fresh)||!candidate.owner_ready||candidate.session_generation!=session||proposed.size()!=active.size()+1)return false;
        std::vector<LauncherServerModelInput> current_layers;if(!current_server_model_layers(proposed,actual,session,current_layers))return false;
        std::vector<NativeServerModelCurrentLayer> verified;verified.reserve(current_layers.size());
        for(const auto& row:current_layers)verified.push_back({row.state,row.verified_sha256});
        return native_server_model_candidate_current(candidate,candidate.ordered_local_sha256,verified,session);
    }
    bool commit_after_ack(const std::vector<LauncherServerModelInput>& proposed,const std::vector<PackState>& actual){
        if(!session||proposed.size()!=active.size()+1)return false;
        std::vector<LauncherServerModelInput> current_layers;
        if(!current_server_model_layers(proposed,actual,session,current_layers))return false;
        for(const auto& row:current_layers)if(row.state.stage!=PackStage::applied)return false;
        active=std::move(current_layers);return true;
    }
};
// In-memory review for explicitly approved local preparation after cache miss.
// No old URL, account information, protocol object or authority to reconnect.
struct ServerModelOfflineReview {
    unsigned instance=0;uint64_t instance_generation=0,old_session=0;
    std::string endpoint,package_root,version_root,projection_parent,server_cache_root,jar,local_stack;
    std::vector<std::string> names;
    std::vector<LauncherServerModelInput> layers;
    bool available=false;
    void clear(){*this=ServerModelOfflineReview{};}
    bool capture(const LauncherServerModelJob& job,uint64_t generation,const std::string& server){
        if(!job.done.load(std::memory_order_acquire)||job.result!=NativeServerModelStatus::cache_miss||job.progress.cancel.load()||!job.capture_valid()||
           !generation||server.empty()||server.size()>270||job.server.empty())return false;
        clear();instance=job.instance;instance_generation=generation;old_session=job.session_generation;endpoint=server;
        package_root=job.package_root;version_root=job.version_root;projection_parent=job.projection_parent;server_cache_root=job.server_cache_root;jar=job.jar;local_stack=job.expected_local_stack;
        names=job.local_names;layers=job.server;for(auto& row:layers)row.state.offer.url.clear();
        available=true;return true;
    }
    bool matches(unsigned slot,uint64_t generation,const std::string& packages,const std::vector<std::string>& selected)const{
        return available&&instance==slot&&instance_generation==generation&&package_root==packages&&names==selected;
    }
    bool prepare_job(LauncherServerModelJob& job)const{
        if(!available)return false;
        job.instance=instance;job.session_generation=old_session;job.package_root=package_root;job.version_root=version_root;job.projection_parent=projection_parent;
        job.server_cache_root=server_cache_root;job.jar=jar;job.expected_local_stack=local_stack;job.local_names=names;job.server=layers;
        job.policy={false,true,true,true,0};return job.capture_valid();
    }
};

}
