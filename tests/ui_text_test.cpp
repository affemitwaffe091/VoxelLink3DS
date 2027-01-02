#include "ui_text.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    std::string s="Tür öffnen";
    assert(ui_length(s)==10&&ui_prefix(s,2)=="Tü"&&ui_ellipsize(s,6)=="Tür...");
    size_t pos=0;assert(ui_next(s,pos)=='T'&&ui_next(s,pos)==U'ü'&&pos==3);
    std::string bad="\xc0\x80\xed\xa0\x80\xf4\x90\x80\x80";
    pos=0;while(pos<bad.size())assert(ui_next(bad,pos)=='?');
    assert(ui_length("😀 A")==3&&ui_prefix("😀 A",1)=="😀");
    assert(ui_safe_line("Grüße\n世界")=="Grüße?世界");
    assert(ui_safe_line("A\xe2\x80\xae""B")=="A?B");
    assert(ui_safe_line(bad)=="?????????");
    assert(ui_safe_multiline("Grüße\r\n世界\tweiter")=="Grüße\n世界 weiter");
    puts("UTF-8 bounded UI scalar, glyph width and safe clipping PASS");
}
