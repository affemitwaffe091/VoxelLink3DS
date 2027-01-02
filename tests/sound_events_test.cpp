#include "sound_events.hpp"
#include <cassert>
#include <cmath>
#include <fstream>
#include <sstream>
#include <cstdio>
using namespace mc;
static Bytes fromhex(const std::string& s){Bytes b;for(size_t i=0;i<s.size();i+=2)b.push_back(uint8_t(std::stoul(s.substr(i,2),nullptr,16)));return b;}
static bool entity(uint32_t n,std::array<double,3>& p,void*){if(n!=300)return false;p={8,0,0};return true;}
int main(int argc,char** argv){
 SoundEvent779 e;const auto fixed=fromhex("000b666978747572653a746170014100000004fffffff600000014ffffffe23f0000003fa00000000000000000002a");
 assert(decode_sound779(120,fixed,e)&&e.inline_name&&e.name=="fixture:tap"&&e.fixed_range&&e.range==8&&e.category==4&&e.position[0]==-1.25&&e.position[1]==2.5&&e.position[2]==-3.75&&e.volume==.5&&e.pitch==1.25&&e.seed==42);
 const auto variable=fromhex("000b666978747572653a7461700004fffffff600000014ffffffe23f0000003fa00000000000000000002a");assert(decode_sound779(120,variable,e)&&!e.fixed_range);
 const auto registered=fromhex("0104fffffff600000014ffffffe23f0000003fa00000000000000000002a");assert(decode_sound779(120,registered,e)&&!e.inline_name&&e.sound_id==0);
 const auto from_entity=fromhex("000b666978747572653a746170014100000004ac023f0000003fa00000000000000000002a");assert(decode_sound779(119,from_entity,e)&&e.entity&&e.entity_id==300);
 for(size_t n=0;n<fixed.size();++n){Bytes truncated(fixed.begin(),fixed.begin()+n);assert(!decode_sound779(120,truncated,e)&&e.entity_id==300);}
 auto extra=fixed;extra.push_back(0);assert(!decode_sound779(120,extra,e));StopSound779 stop;
 assert(decode_stop_sound779(fromhex("00"),stop)&&!stop.has_category&&!stop.has_name);
 assert(decode_stop_sound779(fromhex("0104"),stop)&&stop.has_category&&!stop.has_name&&stop.category==4);
 assert(decode_stop_sound779(fromhex("020b666978747572653a746170"),stop)&&!stop.has_category&&stop.has_name&&stop.name=="fixture:tap");
 assert(decode_stop_sound779(fromhex("03040b666978747572653a746170"),stop)&&stop.has_category&&stop.has_name);
 assert(!decode_stop_sound779({4},stop));
 SoundCueRegistry map;std::istringstream input("VSE1 779\n1433 minecraft:block.stone.step\nEND\n");
 assert(map.load(input,779,true));if(argc==2){std::ifstream actual(argv[1]);assert(map.load(actual,779,true));}
 e={};e.sound_id=1433;e.category=4;e.position={8,0,0};e.volume=1;RoutedCue cue;
 assert(map.route(e,{0,0,0},nullptr,nullptr,cue)&&cue.cue==AudioCue::step&&cue.gain==.5f);
 assert(!map.route(e,{32,0,0},nullptr,nullptr,cue));
 e.entity=true;e.entity_id=300;assert(map.route(e,{0,0,0},entity,nullptr,cue)&&cue.gain==.5f);
 e.category=1;assert(!map.route(e,{0,0,0},entity,nullptr,cue));e.category=4;e.entity_id=301;assert(!map.route(e,{0,0,0},entity,nullptr,cue));
 e.entity=false;e.inline_name=true;e.name="minecraft:music.game";assert(!map.route(e,{0,0,0},nullptr,nullptr,cue));
 e={};e.sound_id=315;e.category=8;e.volume=1;e.pitch=1;
 assert(map.route(e,{0,0,0},nullptr,nullptr,cue)&&cue.name=="minecraft:entity.cow.ambient"&&!cue.neutral_available);
 e.sound_id=1433;e.category=4;assert(map.route(e,{0,0,0},nullptr,nullptr,cue)&&cue.neutral_available);
 StopSound779 selective{true,true,4,"minecraft:block.stone.step"};assert(matches_stop(selective,cue));selective.category=3;assert(!matches_stop(selective,cue));
 SoundOwnerGate gate;
 assert(!gate.sync(1,true,false)&&gate.allows_server());
 RoutedCue active{AudioCue::step,.5f,4,"minecraft:block.stone.step"};
 StopSound779 exact_stop{true,true,4,"minecraft:block.stone.step"};
 gate.server_played(active);assert(gate.stop(exact_stop)&&!gate.stop(exact_stop));
 gate.server_played(active,1);gate.server_played(active,2);
 auto other=active;other.name="minecraft:block.wood.step";gate.server_played(other,3);
 assert(gate.stop(exact_stop)==6);assert(gate.stop({})==8); // only matching voices
 e={};e.sound_id=1433;e.category=4;e.position={8,0,0};e.volume=1;e.pitch=1.5f;
 assert(map.route(e,{0,0,0},nullptr,nullptr,cue,0)&&cue.pan== -1&&cue.pitch==1.5f);
 assert(map.route(e,{0,0,0},nullptr,nullptr,cue,180)&&cue.pan==1);
 gate.server_played(active);assert(gate.sync(1,true,true)&&!gate.allows_server()&&!gate.stop(exact_stop));
 assert(!gate.sync(1,true,false)&&gate.allows_server());
 gate.server_played(active);assert(gate.sync(2,true,false)); // same pump respawn
 gate.server_played(active);assert(gate.sync(2,false,false)&&!gate.allows_server()); // disconnect
 assert(!gate.sync(0,true,false));gate.server_played(active);assert(gate.sync(0,true,true));
 puts("Official 779 positional/entity/stop codec, exact sound IDs, neutral allowlist and spatial attenuation PASS");
}
