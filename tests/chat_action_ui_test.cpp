#include "chat_action_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    ChatActionUi::Records rows={{7,"Test",{{ChatActionKind779::run_command,"/help","Help"},{ChatActionKind779::suggest_command,"/msg ","Suggest"},{ChatActionKind779::open_url,"https://example.org","Link"}}}};
    ChatActionUi ui;assert(ui.open(rows,4)&&ui.sync(rows,4));
    assert(ui.touch(rows,200,215)==ChatActionDecision::none&&ui.page==ChatActionPage::actions);
    assert(ui.touch(rows,40,44)==ChatActionDecision::none);
    assert(ui.touch(rows,200,215)==ChatActionDecision::none&&ui.page==ChatActionPage::confirm);
    ui.back();assert(ui.page==ChatActionPage::actions);
    assert(ui.activate(rows)==ChatActionDecision::none&&ui.page==ChatActionPage::confirm);
    assert(ui.activate(rows)==ChatActionDecision::run&&ui.revision==7&&ui.generation==4);
    ui.back();ui.move(rows,1);assert(ui.activate(rows)==ChatActionDecision::suggest);
    ui.move(rows,1);assert(ui.activate(rows)==ChatActionDecision::none&&ui.page==ChatActionPage::value);
    assert(ui.activate(rows)==ChatActionDecision::none&&ui.page==ChatActionPage::actions);
    rows.clear();assert(!ui.sync(rows,4)&&!ui.visible);
    puts("Chat action UI explicit separate confirmation, no link action and stale record reset PASS");
}
