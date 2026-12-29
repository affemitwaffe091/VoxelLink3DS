#pragma once
#include "wire.hpp"
#include <array>
#include <memory>
#include <string>
namespace mc {
// Minecraft Java 26.4.1 (779) ephemeral transport crypto, isolated from account auth.
// A caller must separately obtain legitimate account/session authorization when
// the server requests it; this class does not contact any external service.
struct KeyResponse779 {
    Bytes public_key_der;
    std::array<uint8_t,32> integrity{};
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
    bool prepare(const Bytes& server_key_der,const std::string& server_id,const std::string& username,uint64_t salt,bool authentication_requested,KeyResponse779&);
    bool ready() const;
    bool encrypt(Bytes&);
    bool decrypt(Bytes&);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
