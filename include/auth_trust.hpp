#pragma once
#include <cstddef>
namespace mc {
// Pinned ordinary curl/Mozilla trust bundle, reviewed offline. New revisions
// require explicit review and updating the expected digest; any other PEM is
// refused. Disabled default (no crypto library linked).
constexpr size_t reviewed_ca_bytes=189475;
constexpr const char* reviewed_ca_sha256="e356a5219f234da64b8589947e3a6f1ed9fc0906358c8d354d804bf3c0ff2f12";
bool verify_reviewed_ca_bundle(const char* path) noexcept;
}
