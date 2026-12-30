#pragma once
#include "world.hpp"
#include <array>
#include <vector>
namespace mc {
struct ViewCamera {
    double x=0,y=0,z=0;
    double yaw=0,pitch=0; // radians, forward = sin(yaw), +pitch, -cos(yaw)
    double vertical_fov=1.1344640138; // 65 degrees
    double aspect=400.0/240.0,near_z=.1,far_z=100.0;
};
class SectionFrustum {
public:
    // Invalid camera parameters disable culling; report false from initialize.
    bool initialize(const ViewCamera& camera) noexcept;
    // Conservative axis-aligned 16-cube test; never rejects an intersecting box
    // based solely on its center being outside a plane.
    bool visible(SectionPos pos) const noexcept;
    // Exact local geometry bounds; invalid input fails open.
    bool visible_local_box(SectionPos,const std::array<double,3>& min,const std::array<double,3>& max) const noexcept;
private:
    struct Plane {double x,y,z,d;};
    std::array<Plane,6> planes_{};
    bool valid_=false;
    double x_=0,y_=0,z_=0;
};
double section_distance_squared(SectionPos pos,const ViewCamera& camera) noexcept;
// Deterministic near-first opaque or far-first section ordering. This is
// section-level approximation for transparency, not per-face alpha sorting.
void sort_section_positions(std::vector<SectionPos>& sections,const ViewCamera& camera,bool far_to_near);
}
