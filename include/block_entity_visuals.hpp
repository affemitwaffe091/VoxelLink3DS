#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace mc {
// Bounded plaintext projections of retained unnamed network NBT compounds.
// Component styles, translations, click/hover actions and URLs are not
// interpreted. Unsupported components remain explicitly marked.
struct SignVisualFace {
 std::array<std::string,4> messages{};
 std::string color;
 bool present=false,glowing=false,partial=false;
};
struct SignVisual {SignVisualFace front,back;bool waxed=false;};
struct BannerVisualPattern {std::string pattern,color;};
struct BannerVisual {std::vector<BannerVisualPattern> patterns;bool present=false;};
// Type identity is the caller's responsibility; use exact server registry
// sign/hanging_sign or banner type. No remote content or commands executed.
bool decode_sign_visual(const std::uint8_t*,std::size_t,SignVisual&);
bool decode_banner_visual(const std::uint8_t*,std::size_t,BannerVisual&);
// Console-safe local preview, fixed four lines, printable ASCII only.
// Non-ASCII glyphs use ? until the separate world font renderer is available.
std::string sign_console_preview(const SignVisual&,bool back,std::size_t columns=36);
}
