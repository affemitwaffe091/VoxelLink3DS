#pragma once
#include "gamepad.hpp"
#include "control_layout.hpp"
#include <algorithm>
#include <cmath>

namespace mc {
enum class Perspective { first, rear, front };
enum class TouchControl : uint8_t { none,move,look,jump,use,attack };
struct TouchMotion {
    Input motion{};
    TouchControl action=TouchControl::none;
    bool consumed=false,pressed=false;
};
struct TouchHud {
    static constexpr HudRect l3{169,8,143,50},crouch{169,64,143,50};
    static constexpr HudRect inventory{8,66,72,25},craft{84,66,72,25},menu{8,96,50,23},server{60,96,40,23},chat{104,96,52,23};
    static constexpr HudRect view_toggle{64,8,44,26},map_preview{76,36,32,26},touch_toggle{110,8,46,26},touch_exit{264,96,48,23},mod_keyboard_toggle{110,36,46,26};
    static constexpr HudRect touch_move{8,8,148,54},touch_look{164,8,148,54};
    static constexpr HudRect touch_jump{164,66,46,25},touch_use{214,66,46,25},touch_attack{264,66,48,25};
    static constexpr HudRect touch_sprint{164,96,46,23},touch_sneak{214,96,46,23};
    ControlLayout layout{};
    bool visible=false,sprint=false,sneak=false,touch_controls=false;
    TouchControl captured=TouchControl::none;
    TouchMotion touch_input(bool held,bool pressed,int x,int y,double seconds){
        TouchMotion out;
        if(!visible||!touch_controls||!held){captured=TouchControl::none;return out;}
        if(pressed){
            captured=TouchControl::none;for(unsigned i=0;i<5;++i)if(layout.touch[i].contains(x,y)){captured=TouchControl(i+1);break;}
        }
        if(captured==TouchControl::none)return out;
        out.consumed=true;out.pressed=pressed;out.action=captured;
        const auto axis=[](float v){return std::clamp(std::abs(v)<.12f?0.f:v,-1.f,1.f);};
        if(captured==TouchControl::move||captured==TouchControl::look){
            const auto r=layout.touch[captured==TouchControl::move?0:1];
            const float dx=axis(float(x-r.x-r.w/2)/float(r.w/2-5)),dy=axis(float(y-r.y-r.h/2)/float(r.h/2-4));
            if(captured==TouchControl::move){float len=std::max(1.f,std::hypot(dx,dy));out.motion.strafe=dx/len;out.motion.forward=-dy/len;}
            else if(std::isfinite(seconds)&&seconds>0){const float dt=float(std::min(seconds,.2));out.motion.yaw_delta=dx*120.f*dt;out.motion.pitch_delta=dy*90.f*dt;}
        }
        return out;
    }
    void merge_motion(Input& input,const TouchMotion& t)const{
        if(t.action==TouchControl::move){input.forward=t.motion.forward;input.strafe=t.motion.strafe;}
        if(t.action==TouchControl::look){input.yaw_delta=t.motion.yaw_delta;input.pitch_delta=t.motion.pitch_delta;}
        if(t.action==TouchControl::jump)input.jump=true;
    }
    Perspective view=Perspective::first;
    ForwardSprint gesture{};
    // Called only for a new tap. Dragging across the buttons never toggles them.
    bool tap(int x,int y){
        if(!visible)return false;
        if((!touch_controls&&touch_toggle.contains(x,y))||(touch_controls&&touch_exit.contains(x,y))){
            touch_controls=!touch_controls;captured=TouchControl::none;
        }else if(!touch_controls&&view_toggle.contains(x,y)){cycle_view();}
        else if((touch_controls?layout.touch[5]:l3).contains(x,y)){sprint=!sprint;sneak=false;}
        else if((touch_controls?layout.touch[6]:crouch).contains(x,y)){sneak=!sneak;sprint=false;}
        else return false;
        return true;
    }
    void cycle_view(){
        if(!visible)return;
        view=view==Perspective::first?Perspective::rear:
             view==Perspective::rear?Perspective::front:Perspective::first;
    }
    void apply(Input& input)const{
        if(!visible)return;
        input.sneak|=sneak;
        input.sprint=!input.sneak&&(input.sprint||(sprint&&input.forward>0));
    }
    void movement(Input& input,uint64_t now){
        apply(input);
        if(visible)gesture.apply(input,now);
    }
    void hide(){visible=sprint=sneak=false;gesture={};captured=TouchControl::none;}
};

// Rendering only. Interactions and network updates use the player's actual pose.
struct CameraOffset {
    Vec3 delta{};
    bool reverse=false;
    bool external()const{return delta.x!=0||delta.y!=0||delta.z!=0;}
    Vec3 facing(Vec3 direction)const{
        return reverse?Vec3{-direction.x,-direction.y,-direction.z}:direction;
    }
};
CameraOffset follow_camera(Perspective view,Vec3 eye,Vec3 forward,const WorldQuery& world,double player_scale=1.);
}
