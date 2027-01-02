#pragma once
#include <cstdint>
#include <string_view>
namespace mc {
struct PackFormatVersion {uint16_t major=0,minor=0;};
enum class ResourcePackFormatStatus {unknown,compatible,incompatible,malformed};
// Declarative resource format only. A compatible statement does not guarantee
// model/texture coverage or authorize archive application. Old major-only
// declarations cover all minors of that major; current explicit tuples exact.
struct ResourcePackFormatReport {ResourcePackFormatStatus status=ResourcePackFormatStatus::unknown;PackFormatVersion minimum{},maximum{};bool declared=false;};
ResourcePackFormatReport parse_resource_pack_format(std::string_view metadata,PackFormatVersion target);
}
