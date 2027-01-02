#include "client_session.hpp"
#include "native_gameplay_binding.hpp"
#include "native_static_content.hpp"
#include "neutral_online_provider.hpp"
#include <cassert>
#include <chrono>
#include <cstdlib>
#include <cstdio>
#include <thread>
using namespace mc;
struct Harness {
 NativeGameplayFacts facts;NativeCompatibilityIdentity identity;
 std::string source="333e9701686c6da651c8182adbabc455ea08b54476dcd7cd74640085d596d526";
 NativeStaticContentModule module;NativeModuleRegistry modules;NativeGameplayBinding binding;GameplayControls controls;
 World world{1024*1024,16};Gameplay game;ModRegistry registry;ClientSession session;
 uint32_t panel=0,token=0;std::vector<uint32_t> states;bool installed=false,tags_match=false,notice=false,retired=false;
};
static bool install(void* p,const FabricRegistrySync767& sync,const NativeRegistryRemap767& remap,uint64_t epoch,uint64_t generation,uint64_t world){
 auto& h=*static_cast<Harness*>(p);uint32_t x;
 // This is a controlled neutral socket fixture generated from the exact
 // owner-local Fabric installation and independently verified fact receipt.
 // The oracle deliberately changes raw IDs. No public admission claim.
 if(sync.tables().size()!=2||!remap.inbound(epoch,"minecraft:block",1,x)||x!=h.panel||
    !remap.inbound(epoch,"minecraft:item",36,x)||x!=h.token||
    !remap.state_inbound(epoch,"minecraft:block",4,x)||x!=h.states[3])return false;
 h.installed=h.binding.activate(h.facts,h.world,h.identity,h.source,{generation,world,true,true,false,false})&&h.binding.bind(h.game,h.controls,generation,world);
 return h.installed;
}
static bool entered(void* p,uint64_t g,uint64_t w){auto& h=*static_cast<Harness*>(p);return h.binding.active(g,w)&&h.modules.enter_world(g,w,16);}
static void retire(void* p,uint64_t,uint64_t,bool disconnect){auto& h=*static_cast<Harness*>(p);h.binding.retire();if(disconnect)h.modules.disconnect();else h.modules.leave_world();h.retired=true;}
static void tags(void* p,const RegistryTags779& t,uint64_t g,uint64_t w){auto& h=*static_cast<Harness*>(p);auto b=t.find("minecraft:block"),i=t.find("minecraft:item");
 if(!h.binding.active(g,w)||b==t.end()||i==t.end())return;
 h.tags_match=h.binding.observe_tags(g,w,b->second,i->second);
}
static bool notice(void* p,FabricPhase767 phase,const uint8_t* bytes,size_t n){auto& h=*static_cast<Harness*>(p);h.notice=phase==FabricPhase767::play&&n==1&&bytes[0]==9;return h.notice;}
int main(int argc,char** argv){
 assert(argc==3);
 auto h=std::make_unique<Harness>();
 h->identity={"1.21.1","0.15.11","0.116.19+1.21.1",767,{
  {"fabric-api","0.116.19+1.21.1",2453994,"4f99f687dd94ef664b6c43f7ad038f1cf861e8cf","f63299c1af20f56938b34cfdd800dceb867906cd02c4c9ff05181c5f2bf4b4511febe4e0ff47541ed22684db560974b4de93952c11cc5ea77165a7c614f26b82"},
  {"voxel_fixture","1.0.0",18907,"fbc15a5e6175467a0b88e4e20ce5cc21f58ad850","19f992f242df15a585242641a04de7e516f34110df64a0d08fc09e7e012d1bcfa3e8717afa47e5b3a36a1be0e458d92d5e69429c882543563824d01dab4fef42"}}};
 assert(h->facts.load_verified_file(argv[2],h->identity,h->source,2280793,"ba262204cf6f3f2207f75ee136839131e1d472af","030202e7d11b6ae4c9e9a543a68087452afbada95810b5e561ebf63b57e024d1cd80aaad28480a298a1308f5b510820534c01cbaa25e83e74aac2aaa87376814"));
 assert(h->facts.entry("minecraft:block","voxel_fixture:signal_panel",h->panel)&&h->facts.entry("minecraft:item","voxel_fixture:signal_token",h->token)&&h->facts.ordered_states("minecraft:block","voxel_fixture:signal_panel",h->states));
 NativeStaticContentContract c{"voxel_fixture","voxel_fixture",{{"voxel_fixture:signal_panel",6,0}},{{"voxel_fixture:signal_panel",64,0,2},{"voxel_fixture:signal_token",16,0,0}},{"voxel_fixture:signal_token"}};
 assert(h->module.prepare(c,h->facts,h->identity,h->source));
 constexpr uint32_t qualified=native_gameplay_facts|native_behavior|native_registry|native_network; // neutral fixture only, not production descriptor
 assert(h->modules.add_compiled({"voxel_fixture",h->identity,qualified,qualified},h->module.hooks()));
 NeutralProvider provider;provider.legacy_mode=true;provider.make_neutral_certificate();
 Endpoint endpoint{"127.0.0.1",uint16_t(std::atoi(argv[1]))};
 assert(h->session.begin_online(endpoint,provider,h->world,h->game,h->registry,true,3000,767));
 const auto generation=h->session.connection_generation();
 NativeFabricProfile profile{true,"1.21.1","0.15.11","0.116.19+1.21.1",{"voxel_fixture"}};
 assert(h->modules.configure(profile,h->identity,generation,16));
 std::vector<FabricModuleChannel767> channels{{"voxel_fixture",{"voxel_fixture:neutral_notice",2,true,true,true},16,h.get(),notice}};
 FabricClientHooks767 hooks{h.get(),install,entered,retire,tags};
 assert(h->session.configure_fabric_767(h->facts,h->identity,h->source,h->modules,channels,hooks));
 assert(!h->session.configure_fabric_767(h->facts,h->identity,h->source,h->modules,channels,hooks));
 for(int n=0;n<2000&&(!h->notice||!h->game.ready()||!h->game.player_inventory_slot_known(36));++n){
  if(!h->session.pump()){std::fprintf(stderr,"Fabric fixture error: %s\n",h->session.error().c_str());std::abort();}
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
 }
 assert(h->installed&&h->tags_match&&h->notice&&h->session.online_authorized()&&h->game.ready()&&h->world.block(-31,0,48)==h->states[3]);
 assert(h->registry.find_id("minecraft:item",h->token)&&h->session.play_ready());
 assert(h->game.slots()[36].item==h->token&&h->game.slots()[36].count==3);
 assert(!h->session.send_fabric_payload_767(generation,FabricPhase767::play,"wrong","voxel_fixture:neutral_notice",Bytes{10}));
 assert(h->session.send_fabric_payload_767(generation,FabricPhase767::play,"voxel_fixture","voxel_fixture:neutral_notice",Bytes{10}));
 assert(h->game.request_click(36,0,0));
 for(int n=0;n<100&&h->session.active();++n){if(!h->session.pump())break;std::this_thread::sleep_for(std::chrono::milliseconds(3));}
 assert(h->game.cursor().item==h->token&&h->game.cursor().count==3&&h->world.block(-31,0,48)==h->states[1]);
 h->session.close();assert(h->retired&&!h->binding.active(generation,0));
 std::printf("NEUTRAL_DIGEST %s\n",provider.digest.c_str());
 std::puts("Exact owner-reference Fabric facts, actual neutral encrypted config/direct/complete, reordered state/chunk/tag/item wire and module payload roundtrip PASS");
}
