#include "world_atmosphere.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
 ModRegistry registry;assert(registry.replace_ordered("minecraft:world_clock",{"minecraft:the_end","minecraft:overworld"}));
 WorldMetadata779 m;m.time_known=true;m.game_time=1;m.clock_updates={{1,6000,0,0}};
 BiomeEnvironment b;b.known_sky=true;b.sky={140,195,235};AtmosphereClock clock;
 auto day=clock.sample(m,registry,"minecraft:overworld",b,10);assert(day.clock_known&&day.daylight==1&&day.stars==0&&day.moon_phase_known&&day.moon_phase==0);
 m.game_time=2;m.clock_updates={{1,18000,0,0}};
 auto night=clock.sample(m,registry,"minecraft:overworld",b,20);assert(night.clock_known&&night.daylight==0&&night.stars==1&&night.clear!=day.clear);
 assert(!build_sky_visuals(night,{0,64,0},20).empty());
 m.game_time=3;m.clock_updates={{1,96000+18000,0,0}};auto moon=clock.sample(m,registry,"minecraft:overworld",b,30);assert(moon.moon_phase_known&&moon.moon_phase==4&&moon.daylight==0);
 m.game_time=4;m.clock_updates={{1,-6000,0,0}};auto negative=clock.sample(m,registry,"minecraft:overworld",b,30);assert(negative.moon_phase==7&&negative.daylight==0);
 m.raining_known=m.raining=true;m.rain_known=true;m.rain_level=1;
 auto wet=clock.sample(m,registry,"minecraft:overworld",b,30);assert(wet.rain==1&&wet.stars==0);
 assert(vanilla_precipitation("minecraft:plains")==Precipitation::rain);
 assert(vanilla_precipitation("minecraft:snowy_plains")==Precipitation::snow);
 assert(vanilla_precipitation("minecraft:desert")==Precipitation::none);
 assert(vanilla_precipitation("example:unknown")==Precipitation::unknown);
 auto nether=clock.sample(m,registry,"minecraft:the_nether",b,30);assert(!nether.overworld&&!nether.rain&&!nether.clock_known);
 WorldLighting light;WorldQuery world{nullptr,[](void*,int32_t,int32_t,int32_t){return BlockCell{0,true,false,false};}};
 assert(build_precipitation(wet,registry,light,world,{0,64,0},30).empty());
 assert(registry.replace_ordered("minecraft:worldgen/biome",{"minecraft:plains"}));
 std::vector<uint32_t> ids(SECTION_VOLUME,0);SectionBiomes biomes;assert(biomes.assign(ids.data(),ids.size()));
 std::vector<SectionLightPatch> planes(3);for(auto& plane:planes)plane.sky={LightKind::data,std::vector<uint8_t>(2048,0xff)};
 std::vector<SectionPos> changed;bool different=false;
 for(int x=-1;x<=0;x++)for(int z=-1;z<=0;z++){
  assert(light.apply_column(x,z,3,planes,changed));
  for(int y=3;y<=5;y++)assert(light.set_biomes({x,y,z},biomes,different));
 }
 auto rain=build_precipitation(wet,registry,light,world,{0,64,0},30);assert(!rain.empty()&&rain.size()<=600);
 assert(registry.replace_ordered("minecraft:worldgen/biome",{"minecraft:desert"}));
 assert(build_precipitation(wet,registry,light,world,{0,64,0},30).empty());
 assert(registry.replace_ordered("minecraft:worldgen/biome",{"minecraft:snowy_plains"}));
 auto snow=build_precipitation(wet,registry,light,world,{0,64,0},30);assert(!snow.empty());

 puts("Observed clock identity, day/night, wet-sky and unknown-precipitation refusal PASS");
}
