#pragma once
#include "wire.hpp"
#include <array>
#include <memory>
#include <string>
namespace mc {
// Minecraft Java 26.4.1 (779) ephemeral transport crypto, isolated from account auth.
// A caller must separately obtain legitimate account/session authorization when
// the server requests it; this class does not contact any external service.
// Strict RSA PKCS#1 signature verification over an explicitly assembled message.
bool verify_rsa_signature779(const Bytes& public_der,const Bytes& message,const uint8_t* signature,size_t signature_size,bool sha1=false);
struct KeyResponse779 {
    Bytes public_key_der;
    std::array<uint8_t,32> integrity{};
    std::string session_digest;
};
// Established legacy Java login transport (1.21.x through 26.3). This
// is a transport primitive only, not a claim that the rest of that protocol
// is supported. Provider still performs standard account/session admission.
struct LegacyKeyResponse {
    Bytes encrypted_secret,encrypted_challenge;
    std::string session_digest;
};
class Crypto779 {
public:
    Crypto779();
    ~Crypto779();
    Crypto779(Crypto779&&) noexcept;
    Crypto779& operator=(Crypto779&&) noexcept;
    Crypto779(const Crypto779&)=delete;
    Crypto779& operator=(const Crypto779&)=delete;
    bool prepare(const Bytes& server_key_der,const std::string& server_id,const std::string& username,uint64_t salt,bool authentication_requested,KeyResponse779&,uint32_t protocol=779);
    bool prepare_legacy(const Bytes& server_key_der,const std::string& server_id,const Bytes& challenge,LegacyKeyResponse&);
    bool ready() const;
    bool encrypt(Bytes&);
    bool decrypt(Bytes&);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
