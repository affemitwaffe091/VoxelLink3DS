#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <string>
namespace mc {
inline uint64_t notice_clock_ms(){
    return uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}
struct NoticeView { std::string title,subtitle,action,chat,boss; float boss_progress=0; uint8_t boss_color=0; };
class ServerNotices {
    std::string title_,subtitle_,action_,chat_;
    uint64_t revision_=0;
    uint64_t title_end_=0,action_end_=0,chat_end_=0;
    std::array<uint32_t,3> times_{10,70,20};
    uint64_t duration()const{return uint64_t(times_[0]+times_[1]+times_[2])*50;}
public:
    void title(std::string s,uint64_t now){if(title_!=s)++revision_;title_=std::move(s);title_end_=now+duration();}
    void subtitle(std::string s){if(subtitle_!=s)++revision_;subtitle_=std::move(s);}
    void action(std::string s,uint64_t now){if(action_!=s)++revision_;action_=std::move(s);action_end_=now+3000;}
    void chat(std::string s,uint64_t now){if(chat_!=s)++revision_;chat_=std::move(s);chat_end_=now+10000;}
    void clear(bool reset){++revision_;title_.clear();subtitle_.clear();title_end_=0;if(reset)times_={10,70,20};}
    // Changes on content or expiry, not on repeated identical action bars.
    uint64_t presentation_key(uint64_t now)const{
        return (revision_<<3)|(now<title_end_?1u:0u)|(now<action_end_?2u:0u)|(now<chat_end_?4u:0u);
    }
    void timing(const std::array<int32_t,3>& t,uint64_t now){
        for(size_t i=0;i<3;++i)if(t[i]>=0)times_[i]=std::min<uint32_t>(uint32_t(t[i]),12000u);
        if(now<title_end_)title_end_=now+duration();
    }
    NoticeView view(uint64_t now)const{
        NoticeView v;if(now<title_end_){v.title=title_;v.subtitle=subtitle_;}
        if(now<action_end_)v.action=action_;
        if(now<chat_end_)v.chat=chat_;
        return v;
    }
};
}
