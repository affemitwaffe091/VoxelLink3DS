#include "native_fabric_visual_preparation.hpp"
#include "native_fixture_receipt.hpp"
#include "texture_override.hpp"
#include <cassert>
#include <fstream>
#include <cstdio>
int main(int argc,char** argv){
    using namespace mc;
    assert(argc==5); // exact active packages, managed facts, V17 root, independent VFT SHA256
    NativeFactReceipt receipt;assert(native_reference_fixture_receipt(receipt));
    auto base=std::make_unique<PreparedVisualMaterials>();base->root=argv[3];base->path=base->root+"/full-vanilla-native.vft";base->generation=17;
    std::ifstream in(base->path,std::ios::binary);assert(in&&hash_vft_stream(in,base->sha256)&&base->sha256==argv[4]&&base->materials.load(in,779));
    const auto tiles=base->materials.atlas().count();
    NativeFabricVisualPreparation plan;
    plan.facts_job.profile={true,receipt.identity.game_version,receipt.identity.fabric_loader,receipt.identity.fabric_api,{"fabric-api","voxel_fixture"}};
    plan.facts_job.expected=receipt;plan.facts_job.packages=argv[1];plan.facts_job.managed_fact_root=argv[2];plan.facts_job.instance=1;plan.facts_job.instance_generation=9;plan.facts_job.resident_budget=8u*1024u*1024u;
    plan.requests={{"voxel_fixture",{"voxel_fixture"},{"voxel_fixture"}}};
    assert(plan.run(std::move(base))&&plan.ready()&&plan.visual->materials.external_states()==6&&plan.visual->materials.atlas().count()==tiles+1&&plan.mod_icons.size()==2);
    assert(plan.facts_job.prepared.matches_selection(1,9,plan.facts_job.profile));
    ItemIcons items;assert(items.set_mod_overlay(plan.mod_icons));uint32_t token=0;assert(plan.facts_job.prepared.facts->entry("minecraft:item","voxel_fixture:signal_token",token));
    ModTexturePixels sprite;ItemIconKind kind;assert(items.lookup_static(token,sprite,kind)&&items.has_mod_overlay(token));items.clear_mod_overlay();assert(!items.lookup_static(token,sprite,kind));
    assert(plan.reports.size()==1&&plan.reports[0].retained_bytes_estimate<=6u*1024u*1024u);
    printf("Actual complete Fabric preparation worker, six exact stable states/two icons, +1 atlas tile, retained visual estimate %zu, all identity/receipt gates PASS\n",plan.reports[0].retained_bytes_estimate);
    auto next=std::move(plan.visual);plan.cancel();assert(!plan.run(std::move(next))&&!plan.ready()&&!plan.facts_job.prepared.facts&&plan.mod_icons.empty());
}
