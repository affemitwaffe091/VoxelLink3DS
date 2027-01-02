#pragma once
#include <cstdint>
namespace mc {
// Vanilla-style double jump to toggle only the flight ability the server has
// actually granted. A modal, world change, disconnect or long pause invalidates
// the first edge; no held-key repetition can synthesize a request.
struct FlightGesture {
    uint64_t previous=0,connection=0,world=0;bool pending=false;
    void reset(){*this={};}
    bool observe(bool permitted,bool jump_edge,uint64_t conn,uint64_t dimension,uint64_t now){
        if(!permitted||!conn){reset();return false;}
        if(connection!=conn||world!=dimension){reset();connection=conn;world=dimension;}
        if(!jump_edge){if(pending&&(now<previous||now-previous>350))pending=false;return false;}
        if(pending&&now>=previous&&now-previous>=50&&now-previous<=350){pending=false;return true;}
        pending=true;previous=now;return false;
    }
};
}
