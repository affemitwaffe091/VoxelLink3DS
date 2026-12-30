#pragma once
#include "gameplay.hpp"
#include "wire.hpp"
namespace mc {
// Factual game packet subset for protocol 779; movement/teleport session control stays in Protocol.
// Returns false on unsupported event; no partial output. Caller sends only while negotiated Play.
bool encode_gameplay779(const GameplayEvent&,uint32_t& packet_id,Bytes& payload);
// Exact unsigned packet encoder for explicitly authorized owner-only local QA
// with independently established empty LastSeen state. Never called by normal
// event dispatcher or used for signed/online chat. Reject commands.
bool encode_owner_local_chat779(const std::string&,uint64_t epoch_ms,uint64_t salt,Bytes&);
enum class GameplayWireResult { handled, ignored, unsupported, malformed, limit };
struct PlayerVitals { float health=0,saturation=0;uint32_t food=0;bool known=false;float experience_progress=0;uint32_t experience_level=0,experience_total=0;bool experience_known=false; };
class GameplayWire779 {
public:
    GameplayWireResult apply(uint32_t packet_id,const Bytes&,Gameplay&);
    void reset(){pending_container_=-1;pending_type_=0;title_.clear();vitals_={};}
    bool reset_dimension(uint8_t keep){if(keep&~uint8_t(3))return false;reset();return true;}
    const PlayerVitals& vitals()const{return vitals_;}
    const std::string& container_title()const{return title_;}
    uint32_t container_type()const{return pending_type_;}
private:
    int32_t pending_container_=-1;
    uint32_t pending_type_=0;
    std::string title_;
    PlayerVitals vitals_{};
};
}
