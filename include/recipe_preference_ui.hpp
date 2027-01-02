#pragma once
#include "gameplay_wire.hpp"
#include <optional>
namespace mc {
struct RecipePreferenceIntent {uint8_t type=0;bool open=false,filtering=false;uint64_t connection=0;};
// Only ordinary explicit recipe UI entry/exit creates a preference packet.
// Preserve the server's observed filter bit; no speculative craftability,
// no automatic opening, and no fabricated server acknowledgement.
struct RecipePreferenceUi {
    uint64_t connection=0,world=0;int type=-1;
    bool active()const{return type>=0;}
    void clear(){*this={};}
    std::optional<RecipePreferenceIntent> begin(int menu_type,const RecipeBookSettings779& observed,uint64_t conn,uint64_t dim,bool explicit_action){
        // Initial admitted world generation is 0; connection is the validity sentinel.
        clear();if(!explicit_action||!conn||menu_type<0||menu_type>3||!observed.known)return {};
        type=menu_type;connection=conn;world=dim;return RecipePreferenceIntent{uint8_t(type),true,observed.filtering[size_t(type)],conn};
    }
    std::optional<RecipePreferenceIntent> finish(int menu_type,const RecipeBookSettings779& observed,uint64_t conn,uint64_t dim,bool explicit_action){
        const bool valid=active()&&explicit_action&&observed.known&&type==menu_type&&connection==conn&&world==dim;
        const int captured=type;clear();if(!valid)return {};
        return RecipePreferenceIntent{uint8_t(captured),false,observed.filtering[size_t(captured)],conn};
    }
};
}
