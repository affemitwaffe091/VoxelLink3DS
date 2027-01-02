#include "native_fact_install.hpp"
#include "native_fabric_audit.hpp"
#include "native_fabric_preparation.hpp"
#include "native_fixture_receipt.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <openssl/evp.h>
int main(int argc,char** argv){
    assert(argc==7); // actual independently reviewed receipt, digest, payload, package root, managed root, report digest
    std::ifstream in(argv[1],std::ios::binary);assert(in);
    std::string bytes((std::istreambuf_iterator<char>(in)),{});assert(bytes.size()<32768);
    unsigned char hash[32];unsigned n=0;assert(EVP_Digest(bytes.data(),bytes.size(),hash,&n,EVP_sha256(),nullptr)&&n==32);
    std::string digest;const char* h="0123456789abcdef";for(auto c:hash){digest+=h[c>>4];digest+=h[c&15];}assert(digest==argv[2]);
    mc::NativeFactReceipt receipt;assert(mc::decode_native_fact_receipt(bytes,receipt)&&receipt.source_sha256==argv[6]);
        mc::NativeFactReceipt pinned;
#ifdef VOXELLINK_PRIVATE_FABRIC_FIXTURE
    assert(mc::native_reference_fixture_receipt(pinned)&&mc::native_fact_receipt_matches(pinned,receipt));
#else
    assert(!mc::native_reference_fixture_receipt(pinned));
#endif
    mc::NativeFabricProfile profile{true,receipt.identity.game_version,receipt.identity.fabric_loader,receipt.identity.fabric_api,{"voxel_fixture"}};
    mc::ResourceProgress progress;mc::NativeFabricAudit audit;
    assert(mc::audit_native_fabric_profile(argv[4],profile,receipt.identity.protocol,progress,audit)&&audit.identity_complete&&audit.identity==receipt.identity);
    assert(mc::install_native_fact_file(argv[3],argv[5],receipt,audit.identity,progress));
    mc::NativeGameplayFacts facts;assert(mc::load_installed_native_facts(argv[5],receipt,audit.identity,facts)&&facts.receipt_verified());
    uint32_t panel=0,token=0;std::vector<uint32_t> states;
    assert(facts.entry("minecraft:block","voxel_fixture:signal_panel",panel)&&facts.ordered_states("minecraft:block","voxel_fixture:signal_panel",states)&&states.size()==6);
    assert(facts.entry("minecraft:item","voxel_fixture:signal_token",token)&&facts.item(token)&&facts.item(token)->max_stack==16);
    mc::NativeFabricPreparationJob job;job.profile=profile;job.expected=receipt;job.packages=argv[4];job.managed_fact_root=argv[5];job.instance=1;job.instance_generation=12;job.resident_budget=8u*1024u*1024u;
    unsigned visits=0;job.visitor_context=&visits;
    job.discard_prepared_assets=[](void* p){*static_cast<unsigned*>(p)=0;};
    job.visit_archive=[](void* p,const mc::NativeGameplayFacts& facts,const mc::NativeFabricAuditEntry& row,mc::NativeModResourceArchive& archive,mc::ResourceProgress& progress){
        std::vector<uint8_t> member;uint32_t item=0;
        if(!facts.receipt_verified()||row.artifact.mod_id!="voxel_fixture"||!archive.identity()||archive.identity()->sha512!=row.artifact.sha512||
           !facts.entry("minecraft:item","voxel_fixture:signal_token",item)||!archive.read("fabric.mod.json",32768,member,&progress.cancel))return false;
        ++*static_cast<unsigned*>(p);return !member.empty();
    };
    job.done=false;job.run();assert(visits==1);
    assert(job.prepared.matches_selection(1,12,profile)&&!job.prepared.matches_selection(1,13,profile));
    auto changed=profile;changed.loader_version="0.15.12";assert(!job.prepared.matches_selection(1,12,changed));
    job.progress.cancel=true;job.done=false;job.run();assert(visits==0&&!job.prepared.ready()&&job.progress.state==mc::ResourceState::cancelled);
    std::cout<<"Actual exact native compatibility receipt + two archive identity + managed install PASS; states="<<facts.state_count()<<" registry="<<facts.registry_count()<<" retained estimate="<<facts.estimated_resident_bytes()<<" bytes\n";
}
