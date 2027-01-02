#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <tuple>
namespace companion {
// Typed neutral fixture decoder only. Caller must authenticate complete frames.
// Deliberate bounded storage, no network/asset/account access.
class FixtureState {
public:
 using Key=std::tuple<int32_t,int32_t,int32_t>;
 using Section=std::array<uint16_t,4096>;
 struct Entity {int32_t x,y,z;uint32_t kind;};
 struct Item {uint16_t item=0;uint8_t count=0;};
 uint32_t generation=0,tick=0;
 bool closed=false;
 std::map<Key,Section> sections;
 std::map<uint32_t,Entity> entities;
 std::array<Item,46> inventory{};
 std::array<bool,46> inventory_known{};
 std::array<uint8_t,1024> resource{};
 bool resource_pending=false,resource_ready=false;
 bool apply(uint8_t kind,const uint8_t* p,size_t n);
};
}
