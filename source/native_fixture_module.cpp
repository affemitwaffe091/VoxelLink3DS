#include "native_fixture_module.hpp"
namespace mc {
bool native_reference_fixture_identity(NativeFixtureRevision rev,NativeCompatibilityIdentity& out,std::string& source){
#ifdef VOXELLINK_PRIVATE_FABRIC_FIXTURE
    NativeCompatibilityIdentity id{"1.21.1","0.15.11","0.116.19+1.21.1",767,{
        {"fabric-api","0.116.19+1.21.1",2453994,"4f99f687dd94ef664b6c43f7ad038f1cf861e8cf","f63299c1af20f56938b34cfdd800dceb867906cd02c4c9ff05181c5f2bf4b4511febe4e0ff47541ed22684db560974b4de93952c11cc5ea77165a7c614f26b82"},
        {"voxel_fixture","1.0.0",18907,"fbc15a5e6175467a0b88e4e20ce5cc21f58ad850","19f992f242df15a585242641a04de7e516f34110df64a0d08fc09e7e012d1bcfa3e8717afa47e5b3a36a1be0e458d92d5e69429c882543563824d01dab4fef42"}}};
    if(rev==NativeFixtureRevision::identity_handshake){
        id.artifacts[1]={"voxel_fixture","1.1.0",42346,"76b53d3b323dabdd708f2af60bcc60238451b6b3","e5b3a9a41f4c6738961546c95402e2d34644d61dc21d50ea043aeb9f5ccbb2dd65c3b19f40433c13bdbb07c6b301c32ee0a6352d34224d191797c8f760a09e8f"};
        source="a1a8a7c79070db4f96a3798320f0afc137fbc66ce5f9fd1f0b3b7e36059ecc60";
    }else if(rev==NativeFixtureRevision::initial)source="333e9701686c6da651c8182adbabc455ea08b54476dcd7cd74640085d596d526";
    else {out={};source.clear();return false;}
    if(!id.valid())return false;
    out=std::move(id);return true;
#else
    (void)rev;out={};source.clear();return false;
#endif
}
bool native_reference_fixture_identity(NativeCompatibilityIdentity& out,std::string& source){return native_reference_fixture_identity(NativeFixtureRevision::initial,out,source);}
bool native_reference_fixture_contract(NativeFixtureRevision rev,NativeStaticContentContract& out){
#ifdef VOXELLINK_PRIVATE_FABRIC_FIXTURE
    out={"voxel_fixture","voxel_fixture",{{"voxel_fixture:signal_panel",6,0}},{{"voxel_fixture:signal_panel",64,0,2},{"voxel_fixture:signal_token",16,0,0}},{"voxel_fixture:signal_token"}};
    if(rev==NativeFixtureRevision::identity_handshake){
        out.blocks.push_back({"voxel_fixture:signal_switch",8,1,true,true});out.items.push_back({"voxel_fixture:signal_switch",64,0,2});out.recipes.push_back("voxel_fixture:signal_switch");
    }else if(rev!=NativeFixtureRevision::initial){out={};return false;}
    return true;
#else
    (void)rev;out={};return false;
#endif
}
bool native_reference_fixture_contract(NativeStaticContentContract& out){return native_reference_fixture_contract(NativeFixtureRevision::initial,out);}
bool native_reference_fixture_endpoint(NativeFixtureRevision rev,std::string_view host,uint16_t port){
#ifdef VOXELLINK_PRIVATE_FABRIC_FIXTURE
    return host=="127.0.0.1"&&((rev==NativeFixtureRevision::initial&&port==25589)||(rev==NativeFixtureRevision::identity_handshake&&port==25590));
#else
    (void)rev;(void)host;(void)port;return false;
#endif
}
bool native_reference_fixture_endpoint(std::string_view host,uint16_t port){return native_reference_fixture_endpoint(NativeFixtureRevision::initial,host,port);}
bool prepare_native_reference_fixture(NativeGameplayFacts& f,NativeStaticContentModule& module,NativeModuleDescriptor& out){
    out={};
#ifdef VOXELLINK_PRIVATE_FABRIC_FIXTURE
    NativeCompatibilityIdentity id;std::string source;
    if(!f.receipt_verified()||f.format()!=4)return false;
    auto rev=NativeFixtureRevision::initial;
    if(!native_reference_fixture_identity(rev,id,source)||!f.compatible(id,source)){
        rev=NativeFixtureRevision::identity_handshake;
        if(!native_reference_fixture_identity(rev,id,source)||!f.compatible(id,source))return false;
    }
    NativeStaticContentContract c;if(!native_reference_fixture_contract(rev,c)||!module.prepare(c,f,id,source))return false;
    // These two capabilities have exact actual reference-data host tests and
    // ARM compilation. Network, rendering/UI and authenticated live status
    // remain separately qualified; never infer or manufacture their masks.
    constexpr uint32_t mask=native_gameplay_facts|native_behavior;
    out={c.module_id,std::move(id),mask,mask};return out.valid();
#else
    (void)f;(void)module;(void)out;return false;
#endif
}
}
