#include "server_notice_dialog_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static bool render(char32_t cp){return cp>=32&&cp<127;}
int main(){ServerNoticeDialogUi ui;std::string body(4000,'x');assert(ui.sync(1,2,true,true,false,"Title",body,"Close","",render));
 assert(ui.text.page_count()>1&&ui.choice==ServerNoticeDialogAction::none);
 ui.touch(120,215);assert(ui.text.page==1);ui.input(ServerNoticeDialogAction::escape);assert(ui.choice==ServerNoticeDialogAction::none);ui.touch(200,215);assert(ui.choice==ServerNoticeDialogAction::close);
 assert(ui.sync(2,2,false,false,false,"Unsupported","","","Action required",render));ui.touch(200,215);assert(ui.choice==ServerNoticeDialogAction::none);ui.touch(278,215);assert(ui.choice==ServerNoticeDialogAction::disconnect);
 assert(ui.sync(3,2,true,false,true,"Notice","body","","",render));ui.input(ServerNoticeDialogAction::escape);assert(ui.choice==ServerNoticeDialogAction::escape);
 assert(!ui.sync(0,0,false,false,false,"","","","",render)&&!ui.visible);puts("Bounded inert server notice pages, actual close/escape only, explicit disconnect PASS");}
