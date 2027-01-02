#pragma once
#include <cstddef>
#include <array>
#include <cstdint>
#include <istream>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace mc {
constexpr size_t mod_max_id = 192;
constexpr size_t mod_max_registry_entries = 65536;
constexpr size_t mod_max_registries = 64;
constexpr size_t mod_max_name_bytes = 4 * 1024 * 1024;
constexpr size_t mod_max_channels = 128;
constexpr size_t mod_max_payload = 1024 * 1024;
bool valid_mod_id(std::string_view id); // explicitly namespaced; strict safe resource path subset
struct ModEntry { uint32_t id; std::string name; };
class ModRegistry {
    std::map<std::string, std::vector<ModEntry>, std::less<>> entries_;
    size_t entry_count_ = 0, name_bytes_ = 0;
    uint64_t generation_ = 0;
public:
    bool replace(std::string_view registry, const std::vector<ModEntry>& entries);
    // Vanilla registry-data packets assign ordinal ids from the decoded list.
    bool replace_ordered(std::string_view registry, const std::vector<std::string>& names);
    const ModEntry* find_id(std::string_view registry, uint32_t id) const;
    const ModEntry* find_name(std::string_view registry, std::string_view name) const;
    size_t entry_count() const { return entry_count_; }
    uint64_t generation() const { return generation_; }
    void clear();
};

// These are normalized capabilities produced by a version-specific loader
// adapter; this is NOT itself Fabric/Forge/NeoForge wire negotiation.
enum class ModPhase : uint8_t { configuration = 1, play = 2 };
using ModHandler = bool (*)(void*, ModPhase, const uint8_t*, size_t);
struct ChannelSpec {
    std::string id;
    std::string version; // exact opaque schema version, not guessed loader semver
    uint8_t phases;
    size_t max_payload;
    bool required;
    ModHandler handler;
    void* context;
};
struct ChannelOffer { std::string id, version; uint8_t phases; bool required; };
enum class ModNegotiation { accepted, malformed, incompatible };
enum class ModDispatch { handled, unsupported, rejected };
class ChannelRegistry {
    std::vector<ChannelSpec> specs_;
    std::vector<ChannelOffer> active_;
public:
    bool add(const ChannelSpec&);
    // Must run per peer/session; failure invalidates active negotiations.
    ModNegotiation negotiate(const std::vector<ChannelOffer>& peer);
    void clear_peer() { active_.clear(); }
    const std::vector<ChannelOffer>& active() const { return active_; }
    ModDispatch dispatch(std::string_view id, ModPhase phase, const uint8_t* data, size_t size) const;
};
struct ModVariantTransform {uint8_t x=0,y=0,z=0;bool uvlock=false;bool rotated()const{return x||y||z;} };
struct ModTexture { std::string path; uint16_t width, height; };
enum class ModGeometry : uint8_t { inherit, cube, elements, unsupported };
struct ModElementFace { std::array<uint8_t,4> uv{}; std::string texture; bool cull=false;uint8_t rotation=0;bool precise_uv=false;std::array<uint16_t,4> uv_q4{}; };
struct ModElementRotation {bool present=false;uint8_t axis=0;int8_t angle_steps=0;std::array<int16_t,3> origin_q4{};bool rescale=false;};
struct ModElement { std::array<uint8_t,3> from{},to{};std::array<ModElementFace,6> faces{};bool precise_pos=false;std::array<int16_t,3> from_q4{},to_q4{};bool shade=true;ModElementRotation rotation{}; };
struct ResolvedModFace { std::array<uint8_t,4> uv{}; const ModTexture* texture=nullptr;bool cull=false;uint8_t rotation=0;bool precise_uv=false;std::array<uint16_t,4> uv_q4{}; };
struct ResolvedModElement { std::array<uint8_t,3> from{},to{};std::array<ResolvedModFace,6> faces{};bool precise_pos=false;std::array<int16_t,3> from_q4{},to_q4{};bool shade=true;ModElementRotation rotation{}; };
struct ModModel { std::string parent; std::map<std::string,std::string,std::less<>> textures;
    ModGeometry geometry=ModGeometry::inherit;
    // axis x,y,z and direction -,+: west,east,down,up,north,south.
    std::array<std::string,6> faces{};
    std::vector<ModElement> elements{};
};
// Compact text projection of locally supplied pack metadata, no Java/JSON
// execution on device. Missing/unsupported model metadata must remain a fallback.
class ModAssetCatalog {
    std::map<std::string,ModTexture,std::less<>> textures_;
    std::map<std::string,ModModel,std::less<>> models_;
    std::map<std::string,std::map<std::string,std::string,std::less<>>,std::less<>> blockstates_,matchstates_;
    std::map<std::string,std::map<std::string,ModVariantTransform,std::less<>>,std::less<>> matchtransforms_;
public:
    bool load(std::istream& stream);
    const ModTexture* find_texture(std::string_view id) const;
    const ModModel* find_model(std::string_view id) const;
    // Canonical sorted property string. Legacy state records match exactly;
    // new complete match inventories allow one unambiguous subset match,
    // with unsupported variants explicitly represented. Null = no support.
    const std::string* block_model_id(std::string_view block, std::string_view state,ModVariantTransform* transform=nullptr) const;
    // parent- and alias-aware binding resolution; null means absent/unsupported.
    const ModTexture* resolve_texture(std::string_view model, std::string_view slot) const;
    const ModTexture* resolve_cube_face(std::string_view model,int axis,int direction) const;
    // Axis aligned integer element model. Missing face has null texture.
    bool resolve_elements(std::string_view model,std::vector<ResolvedModElement>& out) const;
    size_t texture_count() const { return textures_.size(); }
    size_t model_count() const { return models_.size(); }
};
}
