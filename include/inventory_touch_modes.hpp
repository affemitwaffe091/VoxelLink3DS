#pragma once
#include <cstdint>
namespace mc {
enum class InventoryTapMode { normal, split, quick, spread };
struct InventoryTouchModes {
    InventoryTapMode mode=InventoryTapMode::normal;
    uint64_t connection=0,world=0;int32_t window=-1;
    void clear(){*this={};}
    void sync(bool open,uint64_t conn,uint64_t dimension,int32_t id){
        if(!open||!conn||id<0){clear();return;}
        if(connection!=conn||world!=dimension||window!=id){
            clear();connection=conn;world=dimension;window=id;
        }
    }
    void toggle_quick(){mode=mode==InventoryTapMode::quick?InventoryTapMode::normal:InventoryTapMode::quick;}
    void cycle_one_spread(bool cursor_ready){
        if(mode==InventoryTapMode::split)mode=cursor_ready?InventoryTapMode::spread:InventoryTapMode::normal;
        else if(mode==InventoryTapMode::spread)mode=InventoryTapMode::normal;
        else mode=InventoryTapMode::split;
    }
    bool split()const{return mode==InventoryTapMode::split;}
    bool quick()const{return mode==InventoryTapMode::quick;}
    bool spread()const{return mode==InventoryTapMode::spread;}
    bool allow_pickup_all()const{return mode==InventoryTapMode::normal;}
    int button(bool output)const{return split()&&!output?1:0;}
    int click_mode()const{return quick()?1:0;}
};
}
