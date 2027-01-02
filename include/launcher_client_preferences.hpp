#pragma once
#include "local_settings.hpp"
#include "mc_protocol.hpp"
namespace mc {
// The renderer's local chunk budget is independent of the requested server
// distance. Only the actual validated online preferences are sent on connect.
inline ClientPreferences779 launcher_client_preferences(const LocalSettings& settings){
    const auto& p=settings.online;
    ClientPreferences779 out;
    out.locale=settings.input.layout.german?"de_de":"en_us";
    if(!p.valid())return out;
    out.view_distance=p.server_distance;out.chat_visibility=p.chat_visibility;
    out.skin_parts=p.skin_parts;out.main_hand=p.main_hand;out.particles=p.particles;
    out.chat_colors=p.chat_colors;out.text_filtering=p.text_filtering;
    out.allows_listing=p.allows_listing;return out;
}
}
