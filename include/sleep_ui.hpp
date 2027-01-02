#pragma once
#include "control_layout.hpp"
namespace mc {
enum class SleepUiAction {none,wake,chat};
// Actual server sleeping is supplied by caller. Only explicit user wake or
// chat input; no guessed sleeping state or automatic leave-bed packet.
struct SleepUi {
    static constexpr HudRect wake_button{10,180,146,45},chat_button{164,180,146,45};
    static SleepUiAction choose(bool observed_sleeping,bool pending,bool wake_key,bool chat_key,int x=-1,int y=-1){
        if(!observed_sleeping)return SleepUiAction::none;
        if(!pending&&(wake_key||wake_button.contains(x,y)))return SleepUiAction::wake;
        if(chat_key||chat_button.contains(x,y))return SleepUiAction::chat;
        return SleepUiAction::none;
    }
};
}
