#include "native_mod_material_bridge.hpp"
#include <cassert>
#include <fstream>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){assert(argc==4); // owner-local V17, original Fabric fixture JAR, exact generated NFG4
 NativeCompatibilityIdentity id{"1.21.1","0.15.11","0.116.19+1.21.1",767,{
 {"fabric-api","0.116.19+1.21.1",2453994,"4f99f687dd94ef664b6c43f7ad038f1cf861e8cf","f63299c1af20f56938b34cfdd800dceb867906cd02c4c9ff05181c5f2bf4b4511febe4e0ff47541ed22684db560974b4de93952c11cc5ea77165a7c614f26b82"},
 {"voxel_fixture","1.0.0",18907,"fbc15a5e6175467a0b88e4e20ce5cc21f58ad850","19f992f242df15a585242641a04de7e516f34110df64a0d08fc09e7e012d1bcfa3e8717afa47e5b3a36a1be0e458d92d5e69429c882543563824d01dab4fef42"}}};
 const std::string source="333e9701686c6da651c8182adbabc455ea08b54476dcd7cd74640085d596d526";
 NativeGameplayFacts f;assert(f.load_verified_file(argv[3],id,source,2280793,"ba262204cf6f3f2207f75ee136839131e1d472af","030202e7d11b6ae4c9e9a543a68087452afbada95810b5e561ebf63b57e024d1cd80aaad28480a298a1308f5b510820534c01cbaa25e83e74aac2aaa87376814"));
 ResourceProgress progress;NativeModResourceArchive archive;const auto& a=id.artifacts.at(1);assert(archive.open(argv[2],true,{a.size,a.sha1,a.sha512},progress));
 FullVanillaMaterials materials;std::ifstream vft(std::string(argv[1])+"/full-vanilla-native.vft",std::ios::binary);assert(materials.load(vft,779));const auto original=materials.atlas().count();ItemIconOverlay icons;NativeModTerrainReport report;
 NativeModTerrainRequest req{"voxel_fixture",{"voxel_fixture"},{"voxel_fixture"}};
 auto wrong=req;wrong.mod_id="fabric-api";assert(!bind_verified_native_mod_visuals(materials,icons,f,id,source,archive,wrong,progress,report));assert(materials.atlas().count()==original&&icons.empty());
 assert(!bind_verified_native_mod_visuals(materials,icons,f,id,std::string(64,'1'),archive,req,progress,report));assert(materials.atlas().count()==original&&icons.empty());
 progress.cancel.store(true);assert(!bind_verified_native_mod_visuals(materials,icons,f,id,source,archive,req,progress,report));progress.cancel.store(false);
 assert(bind_verified_native_mod_visuals(materials,icons,f,id,source,archive,req,progress,report));assert(report.blocks==1&&report.expected==6&&report.bound==6&&report.items_expected==2&&report.items_bound==2&&icons.size()==2&&materials.external_states()==6);
 uint32_t token=0,panel=0;assert(f.entry("minecraft:item","voxel_fixture:signal_token",token)&&f.entry("minecraft:item","voxel_fixture:signal_panel",panel));assert(icons.count(token)&&icons.count(panel));
 for(uint32_t state=0x10000000;state<0x10000006;++state){assert(materials.has_asset(state));std::string props;assert(f.canonical_properties(state,props));FluidCell fluid;assert(materials.external_fluid(state,fluid));if(props=="type=bottom,waterlogged=true")assert(fluid.kind==FluidKind::waterlogged_bottom_slab);if(props=="type=top,waterlogged=true")assert(fluid.kind==FluidKind::waterlogged_top_slab);}
 const auto committed=materials.atlas().count();assert(!bind_verified_native_mod_visuals(materials,icons,f,id,source,archive,req,progress,report)&&icons.size()==2&&materials.atlas().count()==committed);
 ItemIcons cache;cache.set_overlay(std::move(icons));ModTexturePixels sprite;ItemIconKind kind;assert(cache.lookup_static(token,sprite,kind)&&cache.lookup_static(panel,sprite,kind));
 printf("Exact receipt-validated NFG and original Fabric artifact: 6 mod states / 2 item icons, native atlas +%zu tiles, identity/cancel/duplicate transactional refusal PASS\n",committed-original);
}
