#pragma once
#include <cstddef>
namespace mc {
// Match bounded M5 World owner capacity; map entries allocated on demand.
// GPU bytes and transient replacements remain separately bounded.
constexpr std::size_t max_resident_mesh_sections=16384;
constexpr std::size_t mesh_linear_guard=4u*1024u*1024u;
inline bool mesh_section_admissible(std::size_t count,bool replacing)noexcept{
 return count<=max_resident_mesh_sections&&(replacing||count<max_resident_mesh_sections);
}
inline bool mesh_linear_admissible(std::size_t demand,std::size_t current,std::size_t cap,std::size_t free)noexcept{
 return current<=cap&&demand<=cap-current&&free>=mesh_linear_guard&&demand<=free-mesh_linear_guard;
}
}
