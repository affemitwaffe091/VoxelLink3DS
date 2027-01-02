#pragma once
#include "gameplay.hpp"
#include <algorithm>
namespace mc {
// Numeric public local 26.4.1 shape witness, no copied implementation.
inline constexpr Box scaffold_stable_boxes[]={
 {0,0,0,.125,1,.125},{0,0,.875,.125,1,1},{.875,0,0,1,1,.125},{.875,0,.875,1,1,1},
 {0,.875,.125,1,1,.875},{.125,.875,0,.875,1,.125},{.125,.875,.875,.875,1,1}
};
inline constexpr Box scaffold_bottom_outline[]={
 {0,0,0,1,.125,1},{0,.125,0,.125,1,.125},{0,.125,.875,.125,1,1},
 {.875,.125,0,1,1,.125},{.875,.125,.875,1,1,1},{0,.875,.125,1,1,.875},
 {.125,.875,0,.875,1,.125},{.125,.875,.875,.875,1,1}
};
inline size_t scaffold_shapes(bool bottom,Box*out,size_t cap){
    if(bottom){if(out&&cap>=8)std::copy(std::begin(scaffold_bottom_outline),std::end(scaffold_bottom_outline),out);return 8;}
    if(out&&cap>=7)std::copy(std::begin(scaffold_stable_boxes),std::end(scaffold_stable_boxes),out);
    return 7;
}
// These sixteen exact states were intentionally excluded from VCS2 because
// their public selection shapes include non-1/4096 fractional bounds.
#include "lectern_shapes.inc"
inline bool lectern_state(uint32_t state){return state>=24970&&state<=24985;}
template<size_t N> inline size_t copy_boxes(const Box(&src)[N],Box*out,size_t cap){if(out&&cap>=N)std::copy(std::begin(src),std::end(src),out);return N;}
inline size_t lectern_shapes(uint32_t state,bool selection,Box*out,size_t cap){
    if(!lectern_state(state))return 0;
    if(!selection)return copy_boxes(lectern_collision_boxes,out,cap);
    switch((state-24970)/4){
      case 0:return copy_boxes(lectern_outline_0,out,cap);
      case 1:return copy_boxes(lectern_outline_1,out,cap);
      case 2:return copy_boxes(lectern_outline_2,out,cap);
      case 3:return copy_boxes(lectern_outline_3,out,cap);
    }return 0;
}
// Exact signed/out-of-cell shape overlays; direction mask applies only to
// the observed owner block and cannot make an unloaded neighbor targetable.
#include "protruding_shapes.inc"
// Returns false for shapes without a reviewed local-player context policy.
// The caller then retains the ordinary conservative collision table behavior.
inline bool local_context_shapes(const WorldQuery&w,const BlockCell&cell,double feet,int32_t y,Box*out,size_t cap,size_t& n){
    if(!w.local_collision_context||!cell.loaded||!cell.dynamic_collision)return false;
    if(cell.dynamic_collision==1){
        if(feet>=y+1-1e-5&&!w.descending){n=scaffold_shapes(false,out,cap);return true;}
        if(cell.scaffold_bottom_support&&feet>=y-1e-5){if(out&&cap)out[0]={0,0,0,1,.125,1};n=1;return true;}
        n=0;return true;
    }
    if(cell.dynamic_collision==2){
        if(w.fall_distance>2.5){if(out&&cap)out[0]={0,0,0,1,.8999999761581421,1};n=1;return true;}
        if(!w.powder_boots_known)return false;
        if(w.powder_boots&&!w.descending&&feet>=y+1-1e-5){if(out&&cap)out[0]=Box{};n=1;return true;}
        n=0;return true;
    }
    return false;
}
}
