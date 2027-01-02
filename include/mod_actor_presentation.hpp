#pragma once
#include "mod_skeletal_cache.hpp"
#include "gameplay.hpp"
#include "section_lighting.hpp"
namespace mc {
class ModSkeletalWorker;
// This is an observation from a specifically bound compiled-in module and
// actual entity state. It is not a wire packet or a registry-ID guess.
struct ModActorAnimationObservation {std::string clip;double elapsed=0;float weight=1;ModNumericQueries queries{};};
struct ModActorAttachmentObservation {const ModSkeletalAssetKey* key=nullptr;std::string bone,locator;float scale=1;std::vector<ModActorAnimationObservation> animations;};
struct ModActorVisualObservation {
 int32_t entity_id=-1;uint64_t epoch=0;const ModSkeletalAssetKey* key=nullptr;
 Vec3 position{};float yaw=0,scale=1;bool visible=false;
 std::vector<ModActorAnimationObservation> animations;
 std::vector<ModActorAttachmentObservation> attachments;
};
struct ModActorDrawGroup {std::shared_ptr<const PreparedModSkeletalAsset> asset;TexturedMesh mesh;float furthest=0;};
struct ModActorFrame {
 uint64_t epoch=0;std::vector<ModActorDrawGroup> groups;std::vector<int32_t> drawn;
 unsigned missing=0,unsupported=0,budget_refused=0,attachments_drawn=0,requests=0;
};
struct ModActorFrameLimits {unsigned actors=16,materials=2,vertices=4096;};
// CPU frame admission: nearest actual visible module-observed entities only,
// exact cache hits, <=16 actors/4 materials (default2)/4096 total vertices. No fallback
// geometry, synchronous read, inferred animation or world mutation.
ModActorFrame prepare_mod_actor_frame(ModSkeletalCache&,const std::vector<ModActorVisualObservation>&,uint64_t epoch,Vec3 origin,Vec3 direction,const WorldLighting* lighting=nullptr,float daylight=1,ModActorFrameLimits limits={},ModSkeletalWorker* demand=nullptr);
}
#ifdef __3DS__
#include "dynamic_textured_batch.hpp"
namespace mc {
// Fenced GPU-owner side of the mod frame. At most four exact model texture
// slots, stock PICA batch, no GPU worker ownership. Never load resources here.
class ModActorPica {
 struct Slot {std::shared_ptr<const PreparedModSkeletalAsset> asset;DynamicTexturedBatchPica draw;bool active=false;float depth=0;};
 std::array<Slot,4> slots_{};uint64_t epoch_=0;
public:
 bool upload(const ModActorFrame&,bool owner_idle,shaderProgram_s* fallback);
 bool draw(const C3D_Mtx&,bool transparent);
 bool release(bool owner_idle,shaderProgram_s* fallback);
};
}
#endif
