#pragma once
#include "gameplay.hpp"
#include "wire.hpp"
namespace mc {
// Factual game packet subset for protocol 779; movement/teleport session control stays in Protocol.
// Returns false on unsupported event; no partial output. Caller sends only while negotiated Play.
bool encode_gameplay779(const GameplayEvent&,uint32_t& packet_id,Bytes& payload);
enum class GameplayWireResult { handled, ignored, unsupported, malformed, limit };
struct PlayerVitals { float health=0,saturation=0;uint32_t food=0;bool known=false; };
class GameplayWire779 {
public:
    GameplayWireResult apply(uint32_t packet_id,const Bytes&,Gameplay&);
    void reset(){pending_container_=-1;pending_type_=0;title_.clear();vitals_={};}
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
