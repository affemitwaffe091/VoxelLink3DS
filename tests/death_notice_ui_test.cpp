#include "death_notice_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){DeathNoticeUi ui;assert(!ui.sync(""));std::string reason="Tödliche Begegnung\n"+std::string(400,'x');assert(ui.sync(reason)&&ui.lines.size()>DeathNoticeUi::visible_lines);assert(ui.lines.front()=="Tödliche Begegnung");assert(ui.move(5)&&ui.scroll==5);assert(!ui.sync(reason)&&ui.scroll==5);assert(ui.sync("Other cause")&&ui.scroll==0&&ui.lines.size()==1);ui.clear();assert(ui.source.empty()&&ui.lines.empty());puts("Server death cause inert Unicode, page scroll and reset PASS");}
