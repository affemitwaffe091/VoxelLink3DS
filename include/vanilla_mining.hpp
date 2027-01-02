#pragma once
#include "gameplay_controls.hpp"
#include <map>
namespace mc {
class VanillaToolMiningRules {
public:
    bool load(const uint8_t*,size_t,uint32_t protocol,const std::array<uint8_t,32>& source_digest);
    uint32_t ticks(uint32_t state,const ItemStack& stack)const;
    size_t count()const{return state_profiles_.empty()?rows_.size():state_profiles_.size();}
    size_t profile_count()const{return profiles_.empty()?0:profiles_.size()/(profile_tools_.size()+1);}
    size_t tool_count()const{return profile_tools_.size();}
    uint32_t bare_ticks(uint32_t state)const;
    uint32_t dynamic_ticks(uint32_t,const ItemStack&,bool bare,const MovementTuning&,bool on_ground,bool eye_water)const;
    bool dynamic_supported()const{return !hardness_.empty();}
    bool matches_tags(const std::map<std::string,std::vector<uint32_t>>& server)const;
    void bind(GameplayControls& controls,bool survival,bool modifiers_known_clear,const std::map<std::string,std::vector<uint32_t>>& server){
        const bool tags_match=matches_tags(server);
        controls.set_tool_mining(query,this,survival,modifiers_known_clear&&tags_match);
        controls.set_dynamic_mining(dynamic_query,this,survival&&tags_match&&dynamic_supported());
        if(!state_profiles_.empty())controls.set_bare_hand_mining(bare_query,this,survival,modifiers_known_clear);
    }
private:
    struct Row{uint32_t item,state,ticks;};std::vector<Row> rows_;
    std::map<std::string,std::vector<uint32_t>> tags_;
    std::map<uint32_t,uint32_t> durability_;
    std::vector<uint16_t> state_profiles_,profiles_;
    std::vector<uint32_t> profile_tools_;
    std::vector<float> hardness_,speed_;std::vector<uint8_t> suitable_;
    bool load_full(const uint8_t*,size_t,uint32_t,const std::array<uint8_t,32>&);
    static uint32_t query(void*p,uint32_t state,const ItemStack& stack){return static_cast<VanillaToolMiningRules*>(p)->ticks(state,stack);}
    static uint32_t dynamic_query(void*p,uint32_t state,const ItemStack& stack,bool bare,const MovementTuning&t,bool ground,bool eye){return static_cast<VanillaToolMiningRules*>(p)->dynamic_ticks(state,stack,bare,t,ground,eye);}
    static uint32_t bare_query(void*p,uint32_t state){return static_cast<VanillaToolMiningRules*>(p)->bare_ticks(state);}
};
class VanillaMiningRules {
public:
    bool load(const uint8_t*,size_t,uint32_t protocol,const std::array<uint8_t,32>& source_digest);
    uint32_t ticks(uint32_t state)const;
    size_t count()const{return rows_.size();}
    void bind(GameplayControls& controls,bool survival,bool modifiers_known_clear){controls.set_bare_hand_mining(query,this,survival,modifiers_known_clear);}
private:
    struct Row{uint32_t state,ticks;};std::vector<Row> rows_;
    static uint32_t query(void*p,uint32_t state){return static_cast<VanillaMiningRules*>(p)->ticks(state);}
};
}
