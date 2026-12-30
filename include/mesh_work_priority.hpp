#pragma once
#include "visibility.hpp"
#include <set>
namespace mc {
struct MeshWorkRegion {SectionPos min,max;};
struct MeshWorkSelection {
    std::set<SectionPos>::const_iterator selected;
    size_t visited=0,eligible=0;
};
struct MeshWorkPolicy {
    bool prefer_visible=false,near_first=false;
    const ViewCamera* predicted=nullptr; // optional bounded caller-owned near-future camera
};
// Enumerate ordered X/Y slabs, then Z range; never remove candidates. A
// fixed requested region retains exact coverage independent of priority.
MeshWorkSelection choose_mesh_work(const std::set<SectionPos>&,const MeshWorkRegion&,
                                    const ViewCamera&,const MeshWorkPolicy& = {});
}
