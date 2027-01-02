#include "session_menu.hpp"
#include <cassert>
#include <sstream>
#include <cstdio>
using namespace mc;
int main(){
 ServerProfiles p;std::istringstream profiles("VLP1\nlocal java fixture 127.0.0.1:25565\nother bedrock normal example.invalid:19132\nEND\n");assert(p.load(profiles));
 SessionMenu menu;assert(menu.set_profiles(p));
 assert(menu.console().find("Account: Not signed in / ZL")!=std::string::npos);
 menu.set_account_status(MenuAccountStatus::ready);assert(menu.console().find("Account: Signed in / ZL")!=std::string::npos);
 assert(menu.console().find("Controlled local fixture")!=std::string::npos);
 assert(menu.touch(10,48).action==SessionMenuAction::none&&menu.selection()==1);
 auto a=menu.touch(10,184);assert(a.action==SessionMenuAction::connect&&a.profile.edition==ServerEdition::bedrock&&a.profile.purpose==ServerPurpose::normal);
 assert(menu.navigate(-1)&&menu.activate().profile.id=="local"&&!menu.navigate(-1));
 menu.open_settings();assert(menu.settings_open()&&menu.activate().action==SessionMenuAction::none);menu.back();assert(!menu.settings_open());
 assert(menu.begin(42)&&!menu.update(41,MenuSessionPhase::play));
 assert(menu.update(42,MenuSessionPhase::loading,"loading",6,81)&&menu.console().find("6/81")!=std::string::npos);
 assert(menu.touch(10,208).action==SessionMenuAction::cancel);
 assert(menu.update(42,MenuSessionPhase::play));
 assert(menu.back().action==SessionMenuAction::none&&menu.phase()==MenuSessionPhase::play);
 assert(menu.console().find("[ Settings ]")!=std::string::npos);
 assert(menu.touch(10,184).action==SessionMenuAction::none&&menu.settings_open());
 menu.touch(200,160);assert(menu.volume()==45);
 assert(menu.back().action==SessionMenuAction::none&&!menu.settings_open()&&menu.phase()==MenuSessionPhase::play);
 assert(menu.touch(200,208).action==SessionMenuAction::disconnect);
 assert(menu.update(42,MenuSessionPhase::death));
 assert(menu.back().action==SessionMenuAction::none);a=menu.touch(10,208);assert(a.action==SessionMenuAction::respawn&&a.generation==42);
 assert(menu.touch(200,208).action==SessionMenuAction::disconnect);
 assert(menu.update(42,MenuSessionPhase::error,"disconnected")&&menu.touch(20,208).action==SessionMenuAction::none);
 auto before=menu.input().deadzone;menu.touch(200,40);assert(menu.input().deadzone==before+1);
 menu.touch(200,112);assert(menu.input().invert_y);
 menu.touch(20,208);assert(menu.begin(43)&&!menu.update(42,MenuSessionPhase::play));
 std::puts("native menu local actions, profiles/settings, exact lifecycle generation and death routing PASS");
}
