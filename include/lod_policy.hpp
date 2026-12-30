#pragma once
#include "world.hpp"
namespace mc {
// Distance quality policy for caller-owned resident generation. Never asks
// for lower quality than the current 0..4/5..6/7+ distance requirement.
// Fixed qualification ignores predictive/hysteresis. Only geometry already
// received and selected by owner's fixed region is considered.
unsigned lod_merge_for_section(SectionPos pos,SectionPos center,const SectionPos* predicted,
                               unsigned resident_tier,bool enabled,bool fixed_quality)noexcept;
}
