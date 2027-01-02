#include "gameplay_wire.hpp"
#include "fabric_registry_sync_767.hpp"
#include "native_gameplay_facts.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace mc;
static Bytes load(const char* path){std::ifstream s(path,std::ios::binary);assert(s);return Bytes(std::istreambuf_iterator<char>(s),{});}
int main(int argc,char** argv){
 assert(argc==4);
 NativeCompatibilityIdentity identity{"1.21.1","0.15.11","0.116.19+1.21.1",767,{
 {"fabric-api","0.116.19+1.21.1",2453994,"4f99f687dd94ef664b6c43f7ad038f1cf861e8cf","f63299c1af20f56938b34cfdd800dceb867906cd02c4c9ff05181c5f2bf4b4511febe4e0ff47541ed22684db560974b4de93952c11cc5ea77165a7c614f26b82"},
 {"voxel_fixture","1.1.0",42346,"76b53d3b323dabdd708f2af60bcc60238451b6b3","e5b3a9a41f4c6738961546c95402e2d34644d61dc21d50ea043aeb9f5ccbb2dd65c3b19f40433c13bdbb07c6b301c32ee0a6352d34224d191797c8f760a09e8f"}}};
 NativeGameplayFacts facts;
 assert(facts.load_verified_file(argv[1],identity,"a1a8a7c79070db4f96a3798320f0afc137fbc66ce5f9fd1f0b3b7e36059ecc60",2282784,"6231baaea3349d000ea48a436c3da9c752221937","911d7eeb06bca7504930871b625dcd54a6de1417055411ed8e9bf8ec2bdb0759df587f64e6e9d94d769d14fc02591446eec981a4e63a9a1dc064e1b7c3ca742e"));
 FabricRegistrySync767 sync;sync.begin(1);const auto sync_data=load(argv[2]);
 assert(sync.receive(1,sync_data.data(),sync_data.size())==FabricFragment767::more&&sync.receive(1,nullptr,0)==FabricFragment767::complete);
 NativeRegistryRemap767 remap;assert(remap.install(1,sync,{&facts,NativeGameplayFacts::entry_callback,NativeGameplayFacts::states_callback}));
 GameplayWire779 wire;Gameplay game;assert(wire.set_protocol(767));wire.set_registry_mapping(remap.view(1));
 const auto result=wire.apply(137,load(argv[3]),game);
 if(result!=GameplayWireResult::handled){std::fprintf(stderr,"actual recipe decode refused: result=%u error=%u component=%u serializer=%.*s\n",unsigned(result),unsigned(wire.legacy_recipe_catalog().error()),wire.last_slot_component(),int(wire.legacy_recipe_catalog().refused_serializer().size()),wire.legacy_recipe_catalog().refused_serializer().data());return 2;}
 auto& catalog=wire.legacy_recipe_catalog();assert(catalog.valid()&&catalog.rows().size()==1292);
 auto* token=catalog.find("voxel_fixture:signal_token");auto* sw=catalog.find("voxel_fixture:signal_switch");assert(token&&sw&&token->exact&&sw->exact);
 Bytes unlock{0,0,0,0,0,0,0,0,0,2};put_string(unlock,token->fact.id,256);put_string(unlock,sw->fact.id,256);unlock.push_back(0);
 assert(wire.apply(202,unlock,game)==GameplayWireResult::handled);
 GameplayEvent e{};e.kind=EventKind::place_recipe;e.container=2;e.value=token->display_id;e.mode=1;Bytes encoded;
 assert(wire.encode_legacy_place(e,encoded));Bytes expected{2};put_string(expected,token->fact.id,256);expected.push_back(1);assert(encoded==expected);
 Bytes remove{2,0,0,0,0,0,0,0,0,1};put_string(remove,token->fact.id,256);
 assert(wire.apply(202,remove,game)==GameplayWireResult::handled&&!wire.encode_legacy_place(e,encoded));
 std::puts("Actual 1292 official 767 recipes through production stack decode and remapped items; exact unlock/legacy place/removal PASS");
}
