#pragma once
#include "gameplay_wire.hpp"
#include "ui_text.hpp"
#include <cmath>
namespace mc {
// UI copies only bounded visible display fields, not profile textures,
// signatures, keys or retained packet state. All rows derive from actual
// observed multiplayer data; no synthesized player count or score.
struct MultiplayerPanelRow {std::string label,value;float progress=0;uint8_t color=0,style=0;};
struct MultiplayerPanelView {
    unsigned tab=0;size_t offset=0,total=0;uint64_t revision=0;
    std::string title,header,footer;std::vector<MultiplayerPanelRow> rows;
    static constexpr size_t page_size(unsigned tab){return tab==2?5:7;}
    std::string key()const{return std::to_string(tab)+":"+std::to_string(revision)+":"+std::to_string(offset)+":"+title;}
};
// Objective selection and member decoration resolved by actual protocol's
// own team semantics. This adapter does not invent team relationships.
template<class Decorate> MultiplayerPanelView multiplayer_panel(const MultiplayerInfo779& data,unsigned tab,size_t& scroll,std::string_view sidebar,Decorate decorate){
    MultiplayerPanelView out;out.tab=std::min(tab,2u);out.revision=data.revision;
    const size_t page=MultiplayerPanelView::page_size(out.tab);auto window=[&](size_t total){out.total=total;scroll=std::min(scroll,total>page?total-page:0);out.offset=scroll;out.rows.reserve(std::min(page,total));};
    if(out.tab==0){
        std::vector<const PlayerInfo779*> sorted;for(const auto& row:data.players)if(row.second.listed)sorted.push_back(&row.second);
        std::sort(sorted.begin(),sorted.end(),[](auto a,auto b){return a->list_order!=b->list_order?a->list_order>b->list_order:a->name<b->name;});
        window(sorted.size());out.title="Players";out.header=ui_safe_line(data.tab_header,160);out.footer=ui_safe_line(data.tab_footer,160);
        for(size_t i=scroll;i<std::min(sorted.size(),scroll+page);++i){const auto& p=*sorted[i];out.rows.push_back({ui_safe_line(p.display_name.empty()?decorate(p.name):p.display_name,160),p.latency>=0?std::to_string(p.latency)+" ms":"--"});}
    }else if(out.tab==1){
        const auto found=data.objectives.find(std::string(sidebar));if(found==data.objectives.end()){window(0);return out;}
        const auto& objective=found->second;out.title=ui_safe_line(objective.title,160);
        using Entry=std::pair<const std::string,ScoreLine779>;std::vector<const Entry*> sorted;
        for(const auto& row:objective.scores)if(row.first.empty()||row.first.front()!='#')sorted.push_back(&row);
        std::sort(sorted.begin(),sorted.end(),[](auto a,auto b){return a->second.score!=b->second.score?a->second.score>b->second.score:a->first<b->first;});
        window(sorted.size());for(size_t i=scroll;i<std::min(sorted.size(),scroll+page);++i){const auto& row=*sorted[i];const auto& score=row.second;const auto& f=score.format.kind?score.format:objective.format;
            const std::string value=f.kind==1?"":f.kind==3?ui_safe_line(f.fixed,96):std::to_string(score.score);
            out.rows.push_back({ui_safe_line(score.display.empty()?decorate(row.first):score.display,160),value});}
    }else{
        window(data.bosses.size());out.title="Boss bars";auto it=data.bosses.begin();std::advance(it,scroll);
        for(size_t i=0;i<page&&it!=data.bosses.end();++i,++it){const auto& b=it->second;const float progress=std::isfinite(b.progress)?std::clamp(b.progress,0.f,1.f):0.f;out.rows.push_back({ui_safe_line(b.title,160),std::isfinite(b.progress)?std::to_string(unsigned(progress*100+.5f))+"%":"--",progress,b.color,b.style});}
    }return out;
}
}
