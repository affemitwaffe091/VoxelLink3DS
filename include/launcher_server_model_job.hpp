#pragma once
#include "native_server_model_pack.hpp"
#include "prepared_visual_materials.hpp"
#include "local_settings.hpp"
#include <set>
namespace mc {
struct LauncherServerModelInput {PackState state;std::string verified_sha256;};
inline bool same_server_model_ticket(const PackTicket& a,const PackTicket& b){return a.id==b.id&&a.session_generation==b.session_generation&&a.revision==b.revision;}
// Authoritative pack list may contain additional *offered* packs, but a
// prepared full-model candidate must cover every current verified/applied pack
// in exact priority order. No stale or mixed texture-only activation passes.
inline bool current_server_model_layers(const std::vector<LauncherServerModelInput>& captured,const std::vector<PackState>& actual,uint64_t session,std::vector<LauncherServerModelInput>& out){
    if(!session||captured.size()>ResourcePackStack::cap||actual.size()>ResourcePackStack::cap)return false;
    std::vector<LauncherServerModelInput> next;size_t n=0;
    for(const auto& state:actual){
        if(state.stage!=PackStage::verified_local&&state.stage!=PackStage::applied)continue;
        if(n>=captured.size())return false;
        const auto& expected=captured[n++];
        if((expected.state.stage!=PackStage::verified_local&&expected.state.stage!=PackStage::applied)||!same_server_model_ticket(expected.state.ticket,state.ticket)||state.ticket.session_generation!=session||state.offer.session_generation!=session||state.offer.id!=state.ticket.id||state.offer.sha1!=expected.state.offer.sha1||
           (expected.state.stage==PackStage::applied&&state.stage!=PackStage::applied)||expected.verified_sha256.size()!=64||expected.verified_sha256.find_first_not_of("0123456789abcdef")!=std::string::npos)return false;
        next.push_back({state,expected.verified_sha256});
    }
    if(n!=captured.size())return false;
    out=std::move(next);return true;
}

// CPU worker inputs captured by owner after actual downloaded_pack transition.
// No session/provider/World/GPU object, no network fetch or acknowledgement.
struct LauncherServerModelJob {
    ResourceProgress progress;
    unsigned instance=0;
    uint64_t session_generation=0;
    std::string package_root,version_root,projection_parent,server_cache_root,jar,expected_local_stack;
    std::vector<std::string> local_names;
    std::vector<LauncherServerModelInput> server;
    NativeServerModelPolicy policy;
    NativeServerModelCandidate candidate;
    std::unique_ptr<PreparedVisualMaterials> prepared;
    NativeServerModelStatus result=NativeServerModelStatus::invalid_stack;
    std::atomic<bool> done{true};
    static bool hex(const std::string& value,size_t size){return value.size()==size&&value.find_first_not_of("0123456789abcdef")==value.npos;}
    bool capture_valid()const{
        auto root=[](const std::string& path){return !path.empty()&&path.size()<=180&&path.back()!='/'&&path.find_first_of("\r\n") == path.npos;};
        if(instance>=4||!session_generation||!policy.no_authoritative_world||(!policy.configuration_phase&&!policy.explicit_offline_prepare)||
           !root(package_root)||!root(version_root)||!root(projection_parent)||!root(server_cache_root)||jar.empty()||jar.size()>240||
           !valid_resource_stack(local_names)||server.size()>ResourcePackStack::cap||local_names.size()+server.size()>8||
           (local_names.empty()?!expected_local_stack.empty():!hex(expected_local_stack,64)))return false;
        uint64_t revision=0;std::set<std::array<uint8_t,16>> ids;std::set<std::string> hashes;
        for(const auto& row:server){const auto& state=row.state;const auto& t=state.ticket;
            if(t.session_generation!=session_generation||state.offer.session_generation!=session_generation||t.id!=state.offer.id||
               t.revision<=revision||(state.stage!=PackStage::verified_local&&state.stage!=PackStage::applied)||!hex(state.offer.sha1,40)||
               !hex(row.verified_sha256,64)||!ids.insert(t.id).second||!hashes.insert(row.verified_sha256).second)return false;
            revision=t.revision;
        }
        return true;
    }
    bool matches_selection(unsigned active,uint64_t session,const std::string& packages,const std::vector<std::string>& names,const std::string& local_stack,bool configuration_phase,bool no_authoritative_world)const{
        return configuration_phase&&no_authoritative_world&&done.load(std::memory_order_acquire)&&!progress.cancel.load()&&result==NativeServerModelStatus::ready_for_owner&&candidate.owner_ready&&prepared&&
            active==instance&&session==session_generation&&candidate.session_generation==session&&packages==package_root&&names==local_names&&local_stack==expected_local_stack;
    }
    void run();
};
}
