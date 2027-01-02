#include "sleep_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){assert(SleepUi::choose(false,false,true,false)==SleepUiAction::none);assert(SleepUi::choose(true,false,false,false)==SleepUiAction::none);assert(SleepUi::choose(true,false,false,false,80,202)==SleepUiAction::wake);assert(SleepUi::choose(true,true,false,false,80,202)==SleepUiAction::none);assert(SleepUi::choose(true,true,false,false,240,202)==SleepUiAction::chat);assert(SleepUi::choose(true,false,true,false)==SleepUiAction::wake);puts("Actual sleeping UI explicit wake only, pending block and chat retained PASS");}
