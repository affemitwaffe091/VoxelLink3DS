#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <istream>
#include <string>
#include <vector>
namespace mc {
struct TextureOverrideManifest {std::string pack_sha1,base_sha256,candidate_sha256;};
struct TextureTilePatch {uint32_t id=0;std::array<uint8_t,1024> before{},after{};};
struct TextureOverridePatch {std::vector<TextureTilePatch> tiles;uint32_t catalog_tiles=0;};
constexpr size_t texture_override_cap=128;
constexpr size_t native_texture_override_cap=1280;
bool read_texture_override_manifest(std::istream&,TextureOverrideManifest&);
bool hash_vft_stream(std::istream&,std::string&); // bounded 32 MiB, rewinds seekable input
// Cancellation checks at each bounded read; never publishes partial digest.
bool hash_vft_stream(std::istream&,std::string&,const std::atomic<bool>* cancel);
bool verify_texture_override(std::istream& base,std::istream& candidate,const TextureOverrideManifest&,TextureOverridePatch&);
}
