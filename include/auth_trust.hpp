#pragma once
#include <cstddef>
namespace mc {
// Pinned ordinary curl/Mozilla trust bundle, reviewed offline. New revisions
// require explicit review and updating the expected digest; any other PEM is
// refused. Disabled default (no crypto library linked).
constexpr size_t reviewed_ca_bytes=189475;
constexpr const char* reviewed_ca_sha256="e356a5219f234da64b8589947e3a6f1ed9fc0906358c8d354d804bf3c0ff2f12";
bool verify_reviewed_ca_bundle(const char* path) noexcept;
// Only installs the independently reviewed public root bundle; an existing
// invalid user file is never silently overwritten. No credentials involved.
bool seed_reviewed_ca_bundle(const char* path,const void* bytes,size_t length) noexcept;
// Explicit repair: retains invalid prior/partial files under bounded quarantine
// names and installs only the exact independently reviewed certificate data.
bool repair_reviewed_ca_bundle(const char* path,const void* bytes,size_t length,bool confirmed) noexcept;
#ifdef __3DS__
bool ensure_reviewed_ca_bundle(const char* path) noexcept;
bool repair_embedded_ca_bundle(const char* path,bool confirmed) noexcept;
#endif
}
