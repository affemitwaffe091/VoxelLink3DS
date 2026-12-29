#pragma once
#include <cstddef>
#include <cstdint>

namespace mc {
enum class AuthMetadataStatus : uint8_t {
    unavailable, invalid_trust_store, setup_failed, tls_rejected,
    network_failure, invalid_response, ok, clock_invalid
};
struct AuthMetadataResult {
    AuthMetadataStatus status = AuthMetadataStatus::unavailable;
    long http_status = 0;
    size_t received_bytes = 0;
};
// Optional credential-free HTTPS readiness check; no account or credential
// exchange. Uses only public Microsoft consumer identity discovery metadata.
// Invoke explicitly on a worker; caller must provision an app-controlled CA
// bundle and initialize libcurl once before use. Default build is disabled.
AuthMetadataResult probe_public_identity_metadata(const char* trusted_ca_file) noexcept;
#ifdef VOXELLINK_AUTH_LOCAL_TEST
// Host-only loopback TLS fixtures; never compile this API into production.
enum class AuthMetadataTestCase : uint8_t { success, redirect, non_json, oversized };
AuthMetadataResult probe_local_identity_fixture(const char* trusted_ca_file,
                                                uint16_t port,
                                                AuthMetadataTestCase which) noexcept;
#endif
}
