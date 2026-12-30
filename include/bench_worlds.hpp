#pragma once
#include "world.hpp"
#include <array>
#include <cstddef>
#include <vector>
namespace mc {
enum class BenchWorld : unsigned { plains=0,forest,mountains,caves,buildings,entities,count };
const char* bench_world_name(BenchWorld) noexcept;
struct BenchCamera {double x=8,y=16,z=8;float yaw=0,pitch=0;};
// Original synthetic voxel scenes: stable integer arithmetic, no copyrighted assets.
void generate_bench_section(BenchWorld,SectionPos,std::array<BlockState,SECTION_VOLUME>&);
BenchCamera bench_camera(BenchWorld,double seconds) noexcept;
// Fixed deterministic cross-material visual oracle, no gameplay/camera motion.
void generate_visual_probe_section(SectionPos,std::array<BlockState,SECTION_VOLUME>&);
BenchCamera visual_probe_camera() noexcept;
// Near-first square columns with bounded vertical coverage, deterministically ordered.
std::vector<SectionPos> bench_positions(unsigned radius);
}
