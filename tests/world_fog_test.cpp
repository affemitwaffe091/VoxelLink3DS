#include "world_atmosphere.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
struct Water{bool full=false,unknown=false;};
static FluidCell query(int x,int y,int z,void* context){
 auto& w=*static_cast<Water*>(context);
 if(w.unknown&&x<0)return {};
 if(y==0||(w.full&&y==1))return {FluidKind::water,0};
 return {FluidKind::open,0};
}
int main(){
 AtmosphereFrame a;a.overworld=true;a.daylight=1;a.clear=0x8bc6edff;
 BiomeEnvironment b;b.known_fog=true;b.fog={100,150,200};b.known_water_fog=true;b.water_fog={21,48,90};
 auto f=world_distance_fog(a,b,"minecraft:overworld",80,FluidKind::unknown);assert(f.enabled&&f.start>40&&f.end==80&&f.color==0x6496c8ff);
 a.rain=1;a.thunder=1;auto storm=world_distance_fog(a,b,"minecraft:overworld",80,FluidKind::unknown);assert(storm.end<f.end&&storm.color!=f.color);
 auto water=world_distance_fog(a,b,"minecraft:overworld",80,FluidKind::water);assert(water.enabled&&water.color==0x15305aff&&water.end==16);
 auto lava=world_distance_fog(a,b,"minecraft:the_nether",80,FluidKind::lava);assert(lava.end==5);
 a.overworld=false;assert(!world_distance_fog(a,b,"custom:unknown",80,FluidKind::unknown).enabled);
 Water w;assert(immersion_at_camera(query,&w,.5,.5,.5)==FluidKind::water);
 assert(immersion_at_camera(query,&w,.5,.99,.5)==FluidKind::unknown);
 w.full=true;assert(immersion_at_camera(query,&w,.5,.99,.5)==FluidKind::water);
 w.full=false;w.unknown=true;assert(immersion_at_camera(query,&w,.1,.1,.1)==FluidKind::unknown);
 puts("Observed biome fog, storm range, known water/lava and conservative surface immersion PASS");
}
