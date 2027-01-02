#pragma once
#include "world.hpp"
#include "gameplay.hpp"
#include <string>
namespace mc {
// The independent three-block 48x48x32 sandbox, never a server world or
// a Vanilla save. Exact fixed dimensions and bounded journal records.
struct SandboxPose {Vec3 pos{8,9,8};float yaw=0,pitch=12;unsigned slot=0;};
enum class SandboxLoad {missing,valid,invalid};
std::string sandbox_path(unsigned instance);
SandboxLoad load_sandbox(const std::string&,World&,SandboxPose&);
bool save_sandbox(const std::string&,const World&,const SandboxPose&);
}
