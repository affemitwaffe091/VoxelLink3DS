#pragma once
#include "ui_text.hpp"
#include <algorithm>
#include <vector>
namespace mc {
// Scalar-boundary caret, not byte offsets supplied by callers. All mutation
// occurs only after the owner has validated the full input for its purpose.
struct UiTextCaret {
    size_t byte=0;
    void end(std::string_view text){byte=text.size();}
    void bound(std::string_view text){
        byte=std::min(text.size(),byte);while(byte<text.size()&&byte&&(uint8_t(text[byte])&0xc0)==0x80)--byte;
    }
    bool move(std::string_view text,int delta){
        bound(text);const size_t old=byte;
        while(delta<0&&byte){--byte;while(byte&&(uint8_t(text[byte])&0xc0)==0x80)--byte;++delta;}
        while(delta>0&&byte<text.size()){ui_next(text,byte);--delta;}
        return old!=byte;
    }
    bool erase(std::string& text){
        bound(text);const size_t end=byte;if(!move(text,-1))return false;text.erase(byte,end-byte);return true;
    }
    void insert(std::string& text,std::string_view part){bound(text);text.insert(byte,part);byte+=part.size();}
};
struct UiTextViewport {
    std::vector<std::string> lines;
    std::vector<size_t> starts;
    size_t row=0,column=0,first=0;
};
// Compute visual lines and caret from exact scalar boundaries. CR/LF and
// tabs remain in the draft; the visual tab uses one cell, CRLF one break.
inline UiTextViewport ui_text_viewport(std::string_view text,size_t byte,size_t columns=50,size_t rows=4){
    columns=std::clamp<size_t>(columns,1,80);rows=std::clamp<size_t>(rows,1,20);
    UiTextCaret caret{byte};caret.bound(text);UiTextViewport view;view.lines.emplace_back();view.starts.push_back(0);size_t glyphs=0;
    for(size_t p=0;;){
        // If a line is exactly full, a following newline terminates that
        // same line; do not manufacture a blank line before it.
        if(glyphs==columns&&(p>=text.size()||(text[p]!='\r'&&text[p]!='\n'))){view.lines.emplace_back();view.starts.push_back(p);glyphs=0;}
        if(p==caret.byte){view.row=view.lines.size()-1;view.column=glyphs;}
        if(p>=text.size())break;
        const auto start=p;const auto cp=ui_next(text,p);
        if(cp=='\r'&&p<text.size()&&text[p]=='\n')continue;
        if(cp=='\n'||cp=='\r'){view.lines.emplace_back();view.starts.push_back(p);glyphs=0;continue;}
        if(cp=='\t')view.lines.back()+=' ';
        else if(!ui_visible_scalar(cp))view.lines.back()+='?';
        else view.lines.back().append(text.substr(start,p-start));
        ++glyphs;
    }
    view.first=view.row>=rows?view.row-rows+1:0;return view;
}
inline size_t ui_text_cell_byte(std::string_view text,const UiTextViewport& view,size_t row,size_t column){
    if(view.starts.empty())return 0;
    row=std::min(row,view.starts.size()-1);size_t p=view.starts[row];
    while(column&&p<text.size()){const auto start=p;const auto cp=ui_next(text,p);if(cp=='\r'||cp=='\n'){p=start;break;}--column;}
    return p;
}
}
