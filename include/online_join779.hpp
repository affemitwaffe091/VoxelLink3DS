#pragma once
#include "auth.hpp"
#include <vector>
namespace mc {
// The dedicated approved authentication provider owns all credentials and
// session-service I/O. Transport receives only a validated profile and an
// opaque, epoch-bound, asynchronous join receipt. No tokens cross this ABI.
enum class AuthJoinReceipt : uint8_t { pending,accepted,refused };
struct AuthJoinDiagnostic {AuthJoin reason=AuthJoin::not_ready;uint16_t http=0;AuthDetail detail=AuthDetail::none;bool dispatched=false;};
struct OnlineChatCertificate779 {
    std::array<uint8_t,16> session_uuid{};
    uint64_t expires_at_ms=0;
    std::vector<uint8_t> public_key_der,signature;
    // Official player-certificate authority roots fetched without account credentials
    // through the provider's normal validated HTTPS transport. Not sent to the server.
    std::vector<std::vector<uint8_t>> player_certificate_roots;
};
class OnlineJoin779 {
public:
    virtual ~OnlineJoin779()=default;
    virtual bool online_profile(AuthProfile&,uint64_t& epoch) const=0;
    virtual bool request_session_join(const AuthProfile&,uint64_t expected_epoch,
            std::string_view digest,uint64_t& ticket,bool locally_requested,AuthSessionDigest)=0;
    virtual AuthJoinReceipt session_join_result(uint64_t ticket) const=0;
    virtual void cancel_session_join(uint64_t ticket)=0;
    virtual AuthJoinDiagnostic session_join_diagnostic(uint64_t)const{return {}; }
    virtual bool request_chat_signature(uint64_t,const ChatSignRequest779&,uint64_t&){return false;}
    virtual AuthJoinReceipt chat_signature_result(uint64_t,ChatSignResult779&){return AuthJoinReceipt::refused;}
    virtual void cancel_chat_signature(uint64_t){}
    // Public, per-join session certificate only. Provider retains private key.
    virtual bool online_chat_certificate(uint64_t expected_epoch,OnlineChatCertificate779&)const{(void)expected_epoch;return false;}
};
}
