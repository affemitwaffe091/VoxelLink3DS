#pragma once
#include "ui_text.hpp"
#include <algorithm>
#include <vector>
namespace mc {
// Inert server-authored text. Retain the full bounded result for scrolling;
// do not invent a death cause, parse actions, or mutate the server state.
struct DeathNoticeUi {
    static constexpr size_t visible_lines=5;
    std::string source;
    std::vector<std::string> lines;
    size_t scroll=0;
    void clear(){*this={};}
    bool sync(std::string_view incoming){
        if(source==incoming)return false;
        clear();source=std::string(incoming);auto plain=ui_safe_multiline(incoming,4096);size_t start=0;
        while(start<plain.size()){
            auto end=plain.find('\n',start);if(end==std::string::npos)end=plain.size();
            auto line=std::string_view(plain).substr(start,end-start);
            do{const auto part=ui_prefix(line,47);lines.emplace_back(part);line.remove_prefix(part.size());}while(!line.empty());
            start=end+1;
        }
        return true;
    }
    bool move(int delta){const size_t next=size_t(std::clamp(int(scroll)+delta,0,int(lines.size()>visible_lines?lines.size()-visible_lines:0)));if(next==scroll)return false;scroll=next;return true;}
};
}
