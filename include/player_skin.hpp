#pragma once
#include "mod_texture.hpp"
#include <atomic>
#include <string>
namespace mc {
struct PlayerSkinRequest {std::string hash;bool slim=false;};
// A server-provided texture property is untrusted appearance data, not proof
// of identity. Only the exact Mojang texture CDN and a content hash are allowed.
bool parse_player_skin_property(const std::string&,PlayerSkinRequest&);
enum class SkinFetch {failed,cached,downloaded};
SkinFetch fetch_player_skin(const PlayerSkinRequest&,const char* ca,const char* root,const std::atomic<bool>& cancel,PlayerSkinPixels&);
}
