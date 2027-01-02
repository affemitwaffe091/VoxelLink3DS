#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace mc {
// Bounded plaintext projections of retained unnamed network NBT compounds.
// Component styles, translations, click/hover actions and URLs are not
// interpreted. Unsupported components remain explicitly marked.
struct SignVisualFace {
 std::array<std::string,4> messages{};
 std::string color;
 bool present=false,glowing=false,partial=false,literal_only=false;
};
struct SignVisual {SignVisualFace front,back;bool waxed=false;};
struct BannerVisualPattern {std::string pattern,color;};
struct BannerVisual {std::vector<BannerVisualPattern> patterns;bool present=false;};
// Type identity is the caller's responsibility; use exact server registry
// sign/hanging_sign or banner type. No remote content or commands executed.
bool decode_sign_visual(const std::uint8_t*,std::size_t,SignVisual&);
// Lossless editable face only: exact four literals, no styles/actions/extra,
// filtered alternate text, sanitization/truncation or waxed state.
bool decode_sign_editable(const std::uint8_t*,std::size_t,bool back,std::array<std::string,4>&);
bool decode_banner_visual(const std::uint8_t*,std::size_t,BannerVisual&);
// Actual matching moving-piston chunk update NBT (not a guessed state from
// the diagnostic moving_piston block ID). Omitted Properties are tracked.
struct PistonStateProperty {std::string key,value;};
struct MovingPistonVisual {
 std::string block_name;std::vector<PistonStateProperty> properties;
 float progress=0;uint8_t facing=0;bool extending=false,source=false,properties_present=false;
};
bool decode_moving_piston_visual(const std::uint8_t*,std::size_t,MovingPistonVisual&);
// Exact factual state resolver supplied by canonical registry adapter. The
// default flag is true only for actually omitted NBT Properties.
using PistonStateResolve=bool (*)(std::string_view,const std::vector<PistonStateProperty>&,bool use_exact_default,uint32_t&,const void*);
struct MovingPistonPart {uint32_t state=0;std::array<float,3> offset{};};
struct MovingPistonPlan {std::array<MovingPistonPart,2> parts{};unsigned count=0;};
bool plan_moving_piston_visual(const MovingPistonVisual&,PistonStateResolve,const void*,MovingPistonPlan&);
// Console-safe local preview, fixed four lines, printable ASCII only.
// Non-ASCII glyphs use ? until the separate world font renderer is available.
std::string sign_console_preview(const SignVisual&,bool back,std::size_t columns=36);
}
