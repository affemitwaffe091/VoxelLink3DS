#include "local_settings.hpp"
#include "session_menu.hpp"
#include <cassert>
#include <sstream>
#include <fstream>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
 assert(serialize_local_settings(LocalSettings{}).rfind("VLS4\n",0)==0);
 LocalSettings initial;initial.input.invert_y=true;initial.volume=0;initial.mods.enabled=5;initial.resource_pack="example.zip";initial.online={12,2,17,0,1,false,true,true};
 std::istringstream input(serialize_local_settings(initial));LocalSettings parsed;
 assert(read_local_settings(input,parsed)&&parsed.input.invert_y&&parsed.volume==0&&parsed.mods.enabled==5&&parsed.mods.fov()==85.f&&parsed.resource_pack=="example.zip"&&parsed.online.server_distance==12&&parsed.online.skin_parts==17&&!parsed.online.chat_colors&&parsed.online.allows_listing);
 {std::istringstream old("VLS1\nVLINPUT1 15 135 110 0 0\nvolume 40\nEND\n");LocalSettings legacy;
 assert(read_local_settings(old,legacy)&&legacy.mods.enabled==0&&legacy.mods.fov()==65.f&&legacy.online.server_distance==8&&legacy.online.skin_parts==127&&!legacy.online.allows_listing);}
 {assert(!valid_resource_selection("../bad.zip")&&!valid_resource_selection("a\\b.zip")&&valid_resource_selection("example.zip"));}
 {std::istringstream bad("VLS2\nVLINPUT1 15 135 110 0 0\nvolume 40\nmods 32\nEND\n");assert(!read_local_settings(bad,parsed)&&parsed.mods.enabled==5);}
 for(auto bad:{"VLS1\nVLINPUT1 15 135 110 0 0\nvolume 101\nEND\n","VLS1\nVLINPUT1 15 135 110 0 0\nvolume -1\nEND\n","VLS1\nVLINPUT1 15 135 110 0 0\nvolume 40\nEND\nx"}){
    std::istringstream in(bad);assert(!read_local_settings(in,parsed)&&parsed.volume==0&&parsed.input.invert_y);
 }
 LocalSettings stacked=parsed;
 assert(set_resource_packs(stacked,{"base.zip","top.zip"})&&stacked.resource_pack=="top.zip");
 auto encoded=serialize_local_settings(stacked);assert(encoded.rfind("VLS5\n",0)==0);
 LocalSettings restored;std::istringstream stack_input(encoded);assert(read_local_settings(stack_input,restored)&&restored.resource_packs==stacked.resource_packs);
 assert(restored.online.server_distance==12&&restored.online.chat_visibility==2);
 auto old4=encoded;old4[3]='4';auto prefs=old4.find("online ");old4.erase(prefs,old4.find('\n',prefs)-prefs+1);
 std::istringstream old4input(old4);assert(read_local_settings(old4input,restored)&&restored.online.server_distance==8&&restored.resource_packs.size()==2);
 for(auto badline:{"online 1 0 127 1 2 1 1 0","online 8 3 127 1 2 1 1 0","online 8 0 128 1 2 1 1 0","online 8 0 127 1 2 1 2 0","online 8 0 127 1 2 1 1 0 0"}){
    auto malformed=encoded;auto off=malformed.find("online ");malformed.replace(off,malformed.find('\n',off)-off,badline);std::istringstream bad(malformed);assert(!read_local_settings(bad,restored));
 }
 assert(!set_resource_packs(stacked,{"base.zip","BASE.zip"})&&!set_resource_packs(stacked,{"../outside.zip"}));
 assert(stacked.resource_packs.size()==2);
 std::string legacy="VLS3\n"+serialize_input_profile(parsed.input)+"volume 40\nmods 0\npack legacy.zip\nEND\n";
 std::istringstream legacy_input(legacy);assert(read_local_settings(legacy_input,restored)&&restored.resource_packs==std::vector<std::string>{"legacy.zip"});
 // Fabric is a persistent native compatibility preference, not executable
 // readiness. Old VLS1–5 remain Vanilla/default and default writer stays VLS4.
 assert(parsed.fabric.defaults()&&restored.fabric.defaults());
 LocalSettings fabric_profile=stacked;fabric_profile.fabric={true,"1.21.1","0.16.14","0.116.12+1.21.1",{"reference_content","native_bridge"}};
 assert(fabric_profile.fabric.complete_selection());auto vls6=serialize_local_settings(fabric_profile);assert(vls6.rfind("VLS6\n",0)==0);
 std::istringstream fabric_input(vls6);assert(read_local_settings(fabric_input,restored)&&restored.fabric==fabric_profile.fabric&&restored.resource_packs==fabric_profile.resource_packs&&restored.online.server_distance==12);
 auto disabled=fabric_profile;disabled.fabric.enabled=false;assert(disabled.fabric.valid()&&!disabled.fabric.defaults()&&!disabled.fabric.complete_selection());
 std::istringstream disabled_input(serialize_local_settings(disabled));assert(read_local_settings(disabled_input,restored)&&restored.fabric==disabled.fabric);
 for(auto invalid:{"fabric 1 ../bad 0.1 0.2 0\nEND\n","fabric 2 1.21.1 0.1 0.2 0\nEND\n","fabric 1 1.21.1 0.1 0.2 2\nmodule reference\nmodule reference\nEND\n","fabric 1 1.21.1 0.1 0.2 1\nmodule ../bad\nEND\n","fabric 1 1.21.1 0.1 0.2 0\nEND\nx"}){
    auto bad=vls6;auto at=bad.find("fabric ");bad.replace(at,bad.size()-at,invalid);std::istringstream malformed(bad);assert(!read_local_settings(malformed,restored)&&restored.fabric==disabled.fabric);
 }
 auto full=fabric_profile;std::vector<std::string> long_packs;for(char c='a';c<'e';++c)long_packs.push_back(std::string(116,c)+".zip");assert(set_resource_packs(full,long_packs));full.fabric.modules.clear();for(char c='a';c<'i';++c)full.fabric.modules.push_back(std::string(64,c));
 auto full_record=serialize_local_settings(full);assert(full_record.size()>1024&&full_record.size()<=2048);std::istringstream full_in(full_record);assert(read_local_settings(full_in,restored)&&restored.fabric==full.fabric&&restored.resource_packs==full.resource_packs);
 LocalSettings bound=full;
 for(unsigned i=0;i<32;++i)bound.native_ui_bindings.push_back({std::string(60,'m')+std::to_string(i),std::string(60,'a')+std::to_string(i),uint16_t(4+i)});
 const auto vls7=serialize_local_settings(bound);assert(vls7.rfind("VLS7\n",0)==0&&vls7.size()>2048&&vls7.size()<=8192);
 std::istringstream bound_in(vls7);assert(read_local_settings(bound_in,restored)&&restored.fabric==bound.fabric&&serialize_native_ui_bindings(restored.native_ui_bindings)==serialize_native_ui_bindings(bound.native_ui_bindings));
 auto duplicate_binding=bound;duplicate_binding.native_ui_bindings[1].hid_usage=duplicate_binding.native_ui_bindings[0].hid_usage;assert(serialize_local_settings(duplicate_binding).empty());
 auto old_bound=vls7;old_bound[3]='6';std::istringstream bad_old(old_bound);assert(!read_local_settings(bad_old,restored));
 SessionMenu bound_menu;assert(bound_menu.set_settings(bound));bound_menu.reset_settings();assert(bound_menu.native_ui_bindings().size()==32);
 SessionMenu fabric_menu;assert(fabric_menu.set_settings(fabric_profile));fabric_menu.reset_settings();assert(fabric_menu.settings().fabric==fabric_profile.fabric&&fabric_menu.settings().online.server_distance==12);
 SessionMenu menu;assert(menu.set_settings(parsed));menu.open_settings();menu.touch(200,160);assert(menu.volume()==5);menu.touch(160,184);assert(menu.volume()==40&&!menu.input().invert_y&&menu.settings().resource_pack=="example.zip"&&menu.online().server_distance==12);
 if(argc==2){
    std::string path=argv[1];assert(save_local_settings(path,initial));
    assert(load_local_settings(path,parsed)&&parsed.volume==0);
    auto next=menu.settings();assert(save_local_settings(path,next));
    assert(load_local_settings(path,parsed)&&parsed.volume==40);
    // Two physical slots allow replacing old settings without FAT rename overwrite.
    assert(save_local_settings(path,initial));
    assert(load_local_settings(path,parsed)&&parsed.volume==0);
    // Simulate interrupted inactive write: retain newest valid settings and
    // refuse silently overwriting unrecognized content.
    {std::ofstream torn(path+".b",std::ios::binary|std::ios::trunc);torn<<"VLSJ1 4\nVLS1\n";}
    assert(load_local_settings(path,parsed)&&parsed.volume==0);
    assert(!save_local_settings(path,next));
    assert(load_local_settings(path,parsed)&&parsed.volume==0);
    std::remove((path+".a").c_str());std::remove((path+".b").c_str());
    {std::ofstream legacy(path);legacy<<serialize_local_settings(initial);}
    assert(load_local_settings(path,parsed)&&parsed.volume==0);
    assert(save_local_settings(path,next)&&load_local_settings(path,parsed)&&parsed.volume==40);
    {std::ifstream original(path);assert(read_local_settings(original,parsed)&&parsed.volume==0);}
    std::remove((path+".a").c_str());std::remove(path.c_str());
    {std::ofstream unrecognized(path);unrecognized<<"do not overwrite";}
    assert(!save_local_settings(path,initial));
    {std::ifstream original(path);std::string value;std::getline(original,value);assert(value=="do not overwrite");}
    std::remove(path.c_str());
    const auto fp=path+".fabric";assert(save_local_settings(fp,fabric_profile)&&load_local_settings(fp,parsed)&&parsed.fabric==fabric_profile.fabric);
    assert(save_local_settings(fp,disabled)&&load_local_settings(fp,parsed)&&parsed.fabric==disabled.fabric);
    assert(save_local_settings(fp,bound)&&load_local_settings(fp,parsed)&&parsed.native_ui_bindings.size()==32&&parsed.fabric==bound.fabric);
    std::remove((fp+".a").c_str());std::remove((fp+".b").c_str());
 }
 puts("Bounded validated native settings persistence, exact reset and volume, FAT-oriented alternating journal and legacy/invalid retention PASS");
}
