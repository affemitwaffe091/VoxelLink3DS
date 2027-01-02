#include "auth_worker.hpp"
#ifdef __3DS__
#include "account_save.hpp"
#include <3ds.h>
#include <cstdio>
#include <ctime>
#include <algorithm>
#include <cstring>
#include <cstdlib>
namespace mc {
namespace {
constexpr uint16_t rgb(unsigned r,unsigned g,unsigned b){return uint16_t((r>>3)<<11|(g>>2)<<5|(b>>3));}
constexpr auto bg=rgb(15,24,34),surface=rgb(29,43,56),line=rgb(57,78,95),ink=rgb(235,244,249),muted=rgb(164,184,199),green=rgb(94,205,151),blue=rgb(100,185,239),red=rgb(255,123,128),amber=rgb(246,199,112);
struct Canvas {
    uint16_t* fb;const ConsoleFont& font;
    void pixel(int x,int y,uint16_t c){if(x>=0&&x<320&&y>=0&&y<240)fb[x*240+239-y]=c;}
    void box(int x,int y,int w,int h,uint16_t c){
        for(int i=std::max(0,x);i<std::min(320,x+w);++i)
            for(int j=std::max(0,y);j<std::min(240,y+h);++j)fb[i*240+239-j]=c;
    }
    void text(int x,int y,const char* s,uint16_t c=ink,int scale=1,int max=36){
        if(!s||!font.gfx)return;
        for(int n=0;s[n]&&n<max;++n){
            const int k=static_cast<unsigned char>(s[n])-font.asciiOffset;
            if(k<0||k>=font.numChars)continue;
            const auto* glyph=font.gfx+k*8;
            for(int j=0;j<8;++j)for(int i=0;i<8;++i)
                if(glyph[j]&(0x80>>i))box(x+n*8*scale+i*scale,y+j*scale,scale,scale,c);
        }
    }
    void round(int x,int y,int w,int h,uint16_t c){
        box(x+3,y,w-6,h,c);box(x,y+3,w,h-6,c);
        box(x+1,y+1,2,2,c);box(x+w-3,y+1,2,2,c);box(x+1,y+h-3,2,2,c);box(x+w-3,y+h-3,2,2,c);
    }
    void button(int x,int y,const char* key,const char* label,bool on,uint16_t tint){
        round(x,y,148,23,on?surface:rgb(24,34,44));box(x+3,y+4,2,15,on?tint:line);
        text(x+10,y+8,key,on?tint:muted);text(x+35,y+8,label,on?ink:muted,1,13);
    }
};
uint16_t* framebuffer(){
    if(gfxGetScreenFormat(GFX_BOTTOM)!=GSP_RGB565_OES)return nullptr;
    u16 w=0,h=0;auto* fb=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,&w,&h);
    return fb&&w==240&&h==320?reinterpret_cast<uint16_t*>(fb):nullptr;
}
int stage(AuthStep s){
    switch(s){case AuthStep::device_start:case AuthStep::device_poll:case AuthStep::microsoft_refresh:return 0;
    case AuthStep::xbox_user:case AuthStep::xbox_service:return 1;case AuthStep::minecraft_token:return 2;
    case AuthStep::ownership:return 3;case AuthStep::profile:case AuthStep::profile_certificate:case AuthStep::session_join:return 4;}
    return 0;
}
const char* short_status(AuthStatus s){
    switch(s){case AuthStatus::starting:return "Requesting device code";case AuthStatus::waiting_for_browser:return "Continue on your phone or PC";
    case AuthStatus::exchanging_xbox:return "Verifying Xbox account";case AuthStatus::exchanging_service:return "Opening Minecraft session";
    case AuthStatus::verifying_ownership:return "Checking Java ownership";case AuthStatus::loading_profile:return "Loading Java profile";
    case AuthStatus::ready:return "Minecraft account ready";case AuthStatus::failed:return "Sign-in failed";case AuthStatus::refreshing:return "Renewing authorization";
    case AuthStatus::cancelled:return "Signed out";case AuthStatus::identity_verified:return "Microsoft identity verified";
    default:return "Connect your Microsoft account";}
}
}
AuthPanelAction auth_panel_3ds_input(uint32_t keys) noexcept {
    if(keys&KEY_TOUCH){touchPosition pos{};hidTouchRead(&pos);return auth_panel_touch(pos.px,pos.py);}
    if(keys&KEY_A)return AuthPanelAction::sign_in;
    if(keys&KEY_B)return AuthPanelAction::cancel;
    if(keys&KEY_X)return AuthPanelAction::sign_out;
    if(keys&KEY_Y)return AuthPanelAction::tls_probe;
    return AuthPanelAction::none;
}
void auth_panel_3ds_clear() noexcept {
    if(auto* fb=framebuffer()){std::fill_n(fb,320*240,uint16_t(0));GSPGPU_FlushDataCache(fb,320*240*2);}
}
void auth_panel_3ds_draw(const AuthSnapshot& snapshot,uint64_t now,bool reveal,AuthLocalClockView clock,bool provider_ready,const char* local_note) noexcept {
    auto* fb=framebuffer();auto* con=consoleGetDefault();if(!fb||!con)return;
    Canvas c{fb,con->font};const auto v=snapshot.view();const auto visual=auth_private_visual(v,now,reveal);
    const bool failed=v.status==AuthStatus::failed,ready=v.status==AuthStatus::ready,waiting=v.status==AuthStatus::waiting_for_browser;
    const bool active=v.status!=AuthStatus::idle&&v.status!=AuthStatus::cancelled;
    const auto accent=failed?red:ready?green:blue;
    c.box(0,0,320,240,bg);c.box(0,0,320,3,accent);
    c.text(12,10,"ACCOUNT",muted);c.text(12,22,short_status(v.status),ink);
    c.text(240,10,"JAVA",green);
    int current=stage(snapshot.last_step);
    if(v.status==AuthStatus::exchanging_xbox)current=1;
    if(v.status==AuthStatus::exchanging_service)current=2;
    if(v.status==AuthStatus::verifying_ownership)current=3;
    if(v.status==AuthStatus::loading_profile)current=4;
    const char* labels[]={"MS","Xbox","MC","Own","Profile"};
    for(int i=0;i<5;++i){
        int x=12+i*60;auto tint=active?(ready||i<current?green:i==current?accent:line):line;
        c.round(x,39,55,5,tint);c.text(x,49,labels[i],tint,1,7);
    }
    c.round(8,63,304,108,surface);
    char buf[64]{};
    auto clock_buttons=[&](int y){const char* labels[]={"-1h","-15m","+15m","+1h"};
        if(!auth_panel_clock_adjustable(v,clock))return;
        for(int i=0;i<4;++i){const int x=18+72*i;c.round(x,y,68,17,bg);c.text(x+(i==0||i==3?22:18),y+5,labels[i],blue);}
    };
    if(failed){
        c.box(8,69,3,96,red);
        c.text(18,71,auth_step_text(snapshot.last_step),ink);
        if(snapshot.last_http_status){std::snprintf(buf,sizeof buf,"HTTP %u",unsigned(snapshot.last_http_status));c.round(18,84,86,19,rgb(90,42,49));c.text(26,90,buf,red);}
        else c.text(18,89,"No HTTP response",amber);
        c.text(18,111,auth_detail_text(snapshot.last_detail),red,1,35);
        if(snapshot.last_aadsts_code){std::snprintf(buf,sizeof buf,"AADSTS%lu",(unsigned long)snapshot.last_aadsts_code);c.text(18,124,buf,muted);}
        else if(snapshot.last_detail==AuthDetail::minecraft_app_registration_invalid)c.text(18,124,"Check Minecraft app approval.",muted);
        else if(snapshot.last_detail==AuthDetail::non_json_response)c.text(18,124,"Unexpected response format.",muted);
        else if(snapshot.last_detail==AuthDetail::minecraft_exchange_forbidden)c.text(18,124,"Service rejected authorization.",muted);
        else if(v.error)c.text(18,124,v.error,muted,1,35);
        if(clock.consistent){
            const auto time=static_cast<time_t>(clock.unix_seconds);std::tm utc{};char timestamp[24]{};
            if(gmtime_r(&time,&utc))std::strftime(timestamp,sizeof(timestamp),"%Y-%m-%d %H:%M",&utc);
            const int off=std::abs(clock.offset_minutes);
            std::snprintf(buf,sizeof buf,"UTC %s (%c%02d:%02d)",timestamp,clock.offset_minutes<0?'-':'+',off/60,off%60);
            c.text(18,140,buf,clock.confirmed?green:amber);
            clock_buttons(151);
        }else c.text(18,140,"Correct console date/time first.",amber);
    }else if(waiting&&v.prompt){
        c.text(18,71,"Open the Microsoft page:",muted);
        c.text(18,84,v.prompt->display_uri(),blue);
        c.round(18,100,284,29,bg);
        if(visual==AuthPrivateVisual::device_code){
            const auto count=std::strlen(v.prompt->code.data());
            if(count<=17)c.text(26,107,v.prompt->code.data(),ink,2,17);
            else c.text(26,110,v.prompt->code.data(),ink,1,32);
        }else c.text(26,110,"Code expired",ink);
        const auto seconds=auth_prompt_remaining(v,now);
        std::snprintf(buf,sizeof buf,"Expires in %lu s",(unsigned long)seconds);c.text(18,136,buf,amber);
        c.text(18,150,"Never share your sign-in code.",muted);
    }else if(ready){
        c.text(18,73,"Java ownership confirmed",green);
        c.round(18,91,284,30,bg);
        if(visual==AuthPrivateVisual::profile_name&&v.profile)c.text(26,102,v.profile->name.data(),ink,1,16);
        else c.text(26,102,"Profile unavailable",ink);
        c.text(18,132,account::saved()&&!account::failed()?"Remembered on this console":"Sign-in could not be saved",account::failed()?amber:muted);
        c.text(18,148,"Sign out to switch accounts.",muted);
    }else if(v.cancel_enabled){
        c.text(18,75,short_status(v.status),blue);c.text(18,95,"Secure connection in progress",ink);
        const int offset=int(now%8)*28;c.box(18,116,284,5,line);c.box(18+offset,116,60,5,blue);
        c.text(18,142,"Cancel before leaving this screen.",muted);
    }else{
        c.text(18,71,"DEVICE TIME",muted);
        if(clock.consistent){
            const auto local=static_cast<time_t>(clock.raw_local_seconds),utc_time=static_cast<time_t>(clock.unix_seconds);
            std::tm raw{},utc{};char rawstamp[24]{},timestamp[24]{};
            if(gmtime_r(&local,&raw))std::strftime(rawstamp,sizeof(rawstamp),"%Y-%m-%d %H:%M",&raw);
            if(gmtime_r(&utc_time,&utc))std::strftime(timestamp,sizeof(timestamp),"%Y-%m-%d %H:%M",&utc);
            std::snprintf(buf,sizeof buf,"Local  %s",rawstamp);c.text(18,85,buf,ink);
            std::snprintf(buf,sizeof buf,"UTC    %s",timestamp);c.text(18,97,buf,ink);
            const int off=std::abs(clock.offset_minutes);
            std::snprintf(buf,sizeof buf,"Offset %c%02d:%02d",clock.offset_minutes<0?'-':'+',off/60,off%60);
            c.text(18,109,buf,blue);clock_buttons(118);
            c.text(18,137,clock.confirmed?"UTC confirmed locally":"Compare actual UTC, then press Y",clock.confirmed?green:amber);
            if(clock.confirmed&&!provider_ready)c.text(18,153,local_note?local_note:"Account provider unavailable",red,1,35);
            else c.text(18,153,account::saved()?"A Retry saved login    X Forget":"Sign in to remember this account.",muted);
        }else{c.text(18,91,"Console date/time is inconsistent.",red);c.text(18,107,"Correct system time before sign-in.",muted);}
    }
    if(account::failed()&&!ready&&!v.cancel_enabled){c.box(14,150,290,15,bg);c.text(18,153,"Save failed. X to retry removal.",red);}
    c.button(8,177,"A",failed?"Retry":"Sign in",v.sign_in_enabled&&clock.confirmed&&provider_ready,green);
    c.button(164,177,"B",auth_panel_may_close(v)?"Back":"Cancel",v.cancel_enabled||auth_panel_may_close(v),auth_panel_may_close(v)?blue:red);
    c.button(8,202,"X","Sign out",v.sign_out_enabled||(account::saved()&&!v.cancel_enabled),amber);
    c.button(164,202,"Y","Confirm UTC",clock.consistent&&!v.cancel_enabled&&!ready,blue);
    c.text(12,231,auth_panel_may_close(v)?"ZL Back  |  START Exit":"B Cancel before leaving",muted);
    GSPGPU_FlushDataCache(fb,320*240*2);
}
}
#endif
