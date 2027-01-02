#pragma once
#include "auth.hpp"
#include <array>
#include <memory>
namespace mc {
// Approved dedicated public-client device flow. Real endpoints fixed; no
// arbitrary credential/input API. All credentials stay within this object on
// the AuthWorker thread; only AuthReply's bounded public state crosses ABI.
class MinecraftAuthTransport final : public AuthTransport {
public:
    MinecraftAuthTransport(const char* trusted_ca_file,bool approved_registered,int64_t unix_seconds) noexcept;
    ~MinecraftAuthTransport() override;
    MinecraftAuthTransport(const MinecraftAuthTransport&)=delete;
    MinecraftAuthTransport& operator=(const MinecraftAuthTransport&)=delete;
    bool approved_registration(std::string_view client_id)const override;
    bool has_saved_account()const override;
    AuthReply exchange(const AuthRequest&)override;
    void discard(uint64_t generation)noexcept override;
    bool requires_profile_certificate()const override{return true;}
    bool public_chat_certificate(OnlineChatCertificate779&)const override;
    bool sign_chat(const ChatSignRequest779&,ChatSignResult779&)override;
#ifdef VOXELLINK_MC_LOCAL_FIXTURE
    void local_fixture_port(uint16_t port)noexcept{fixture_port_=port;}
#endif
private:
    struct Store;
    std::unique_ptr<Store> store_;
    std::array<char,512> ca_{};
    bool registration_verified_=false;
#ifdef VOXELLINK_MC_LOCAL_FIXTURE
    uint16_t fixture_port_=0;
#endif
};
}
