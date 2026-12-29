#pragma once
#include "auth.hpp"
#include <array>
namespace mc {
// First-party Microsoft identity check only; no Minecraft/Xbox/Graph scopes,
// no usable token or identity claims exposed, no refresh or disk storage.
// Production requires VOXELLINK_MS_IDENTITY + a reviewed compile-time public
// VOXELLINK_MS_CLIENT_ID. No arbitrary endpoint or runtime client-ID selection.
class MicrosoftIdentityTransport final : public AuthTransport {
public:
    MicrosoftIdentityTransport(const char* trusted_ca_file, bool registration_verified,
                              int64_t unix_seconds) noexcept;
    ~MicrosoftIdentityTransport() override;
    MicrosoftIdentityTransport(const MicrosoftIdentityTransport&)=delete;
    MicrosoftIdentityTransport& operator=(const MicrosoftIdentityTransport&)=delete;
    bool approved_registration(std::string_view client_id) const override;
    AuthReply exchange(const AuthRequest&) override;
    void discard(uint64_t generation) noexcept override;
#ifdef VOXELLINK_MS_LOCAL_FIXTURE
    // Host-only loopback synthetic fixture; never shipped.
    void local_fixture_port(uint16_t port) noexcept { fixture_port_=port; }
#endif
private:
    std::array<char,512> ca_{};
    std::array<char,4097> device_secret_{};
    size_t device_length_=0;
    uint64_t generation_=0;
    bool registration_verified_=false;
#ifdef VOXELLINK_MS_LOCAL_FIXTURE
    uint16_t fixture_port_=0;
#endif
};
}
