#pragma once
#include "ui_text.hpp"
#include <algorithm>
#include <vector>
namespace mc {
enum class ConductReviewKey {none,previous,next,review,decline,touch};
enum class ConductChoice {none,accept,decline};
// A rules offer is never accepted automatically. Every page of the captured
// exact text is presented sequentially, then a distinct explicit confirmation
// is required. Unsupported text disables acceptance rather than truncating.
struct ConductReviewUi {
    using CanRender=bool(*)(char32_t);
    static constexpr size_t columns=47,visible_lines=18,text_cap=98301,line_cap=8192;
    uint64_t revision=0,generation=0;
    bool visible=false,displayable=false,confirm=false,reviewed_end=false;
    size_t page=0,reviewed_page=0;
    std::string text,note;
    std::vector<std::string> lines;
    ConductChoice choice=ConductChoice::none;
    void close(){*this={};}
    size_t page_count()const{return std::max<size_t>(1,(lines.size()+visible_lines-1)/visible_lines);}
    bool can_review()const{return visible&&displayable&&reviewed_end&&choice==ConductChoice::none;}
    static std::string escaped(char32_t cp){
        constexpr char hex[]="0123456789ABCDEF";std::string value;
        do{value+=hex[uint32_t(cp)&15];cp>>=4;}while(cp);std::reverse(value.begin(),value.end());return "U+"+value;
    }
    bool sync(uint64_t rev,uint64_t conn,std::string_view offered,CanRender render){
        if(!rev||!conn||offered.empty()){close();return false;}
        if(visible&&revision==rev&&generation==conn&&(text==offered||(!displayable&&text.empty()&&offered.size()>text_cap)))return false;
        close();visible=true;revision=rev;generation=conn;
        if(!render||offered.size()>text_cap){note="Rules cannot be displayed safely";return true;}
        text.assign(offered);displayable=true;std::string line;size_t glyphs=0;
        auto push=[&](){if(lines.size()>=line_cap)return false;lines.push_back(std::move(line));line={};glyphs=0;return true;};
        auto append=[&](std::string_view part,size_t count){
            if(glyphs&&glyphs+count>columns&&!push())return false;
            line.append(part);glyphs+=count;return true;
        };
        bool all=true;
        for(size_t p=0;p<offered.size();){
            size_t begin=p;const auto cp=ui_next(offered,p);
            if(cp=='\r'&&p<offered.size()&&offered[p]=='\n')continue;
            if(cp=='\n'||cp=='\r'){if(!push()){all=false;break;}continue;}
            if((cp=='?'&&offered[begin]!='?')||!ui_visible_scalar(cp)||!render(cp)){
                displayable=false;
                const auto token="["+escaped(cp)+"]";if(!append(token,token.size())){all=false;break;}
            }else if(!append(offered.substr(begin,p-begin),1)){all=false;break;}
        }
        if(all&&!push())all=false;
        if(!all){displayable=false;lines.clear();note="Rules exceed safe display capacity";}
        else if(!displayable)note="Some characters cannot be displayed. Decline.";
        reviewed_end=displayable&&page_count()==1;
        return true;
    }
    void input(ConductReviewKey key,int x=-1,int y=-1){
        if(!visible||choice!=ConductChoice::none)return;
        if(confirm){
            if(key==ConductReviewKey::decline||(key==ConductReviewKey::touch&&y>=200&&x<154)){confirm=false;return;}
            if((key==ConductReviewKey::review||(key==ConductReviewKey::touch&&y>=200&&x>=154))&&can_review())choice=ConductChoice::accept;
            return;
        }
        if(key==ConductReviewKey::touch&&y>=200){
            if(x<80)key=ConductReviewKey::previous;else if(x<160)key=ConductReviewKey::next;
            else if(x<240)key=ConductReviewKey::decline;else key=ConductReviewKey::review;
        }
        if(key==ConductReviewKey::decline)choice=ConductChoice::decline;
        else if(key==ConductReviewKey::previous&&page)--page;
        else if(key==ConductReviewKey::next&&page+1<page_count()){
            ++page;if(page==reviewed_page+1)reviewed_page=page;
            if(displayable&&reviewed_page+1==page_count())reviewed_end=true;
        }else if(key==ConductReviewKey::review&&can_review())confirm=true;
    }
};
}
