#pragma once
#include "mc_versions.hpp"
#include "mod_texture.hpp"
namespace mc {
// Value-only status result shared by worker and launcher. No socket, account,
// or gameplay state is transferred to presentation.
struct LauncherServerCheck {
    ServerStatus status{};
    std::string endpoint;
    int latency=-1;
    bool ok=false,icon_known=false;
    ModTexturePixels icon{};
};
}
