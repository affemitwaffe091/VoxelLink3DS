#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
#include <string>
namespace mc {
using Bytes = std::vector<uint8_t>;
enum class Read { ok, incomplete, invalid };
constexpr size_t max_frame = 2*1024*1024;
void put_var(Bytes&, uint32_t);
Read get_var(const Bytes&, size_t&, uint32_t&);
bool put_string(Bytes&, const std::string&, size_t limit);
Bytes frame(uint32_t id, const Bytes& payload);
Read take_frame(const Bytes&, size_t&, uint32_t&, Bytes&);
Bytes status_handshake(uint32_t version, const std::string& host, uint16_t port);
}
