#include "launcher_client_preferences.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    LocalSettings settings{};
    auto d=launcher_client_preferences(settings);
    assert(d.locale=="en_us"&&d.view_distance==8&&d.chat_visibility==0&&d.skin_parts==127&&d.main_hand==1&&d.particles==2&&d.chat_colors&&d.text_filtering&&!d.allows_listing);
    settings.input.layout.german=true;settings.online.server_distance=4;settings.online.chat_visibility=2;settings.online.skin_parts=0x41;
    settings.online.main_hand=0;settings.online.particles=0;settings.online.chat_colors=false;settings.online.text_filtering=false;settings.online.allows_listing=true;
    auto p=launcher_client_preferences(settings);
    assert(p.locale=="de_de"&&p.view_distance==4&&p.chat_visibility==2&&p.skin_parts==0x41&&p.main_hand==0&&p.particles==0&&!p.chat_colors&&!p.text_filtering&&p.allows_listing);
    puts("PASS active instance locale and actual client-information setting mapping");
}
