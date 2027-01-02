#include "item_icon_context.hpp"
#include <cmath>
namespace mc { namespace {
bool valid_dimension(std::string_view d){const auto colon=d.find(':');if(colon==d.npos||colon==0||colon+1==d.size()||d.size()>128||d.find(':',colon+1)!=d.npos)return false;for(char c:d)if(!(c>='a'&&c<='z')&&!(c>='0'&&c<='9')&&c!='_'&&c!='-'&&c!='.'&&c!='/'&&c!=':')return false;return true;}
template<class Context> auto observed_local_bearing_context(Context& c,std::string_view d,const PlayerState& p,int)->decltype(c.player_known,c.player_x,c.player_z,c.player_yaw,c.dimension,void()){
 if(!valid_dimension(d)||std::abs(p.position.x)>3e7||std::abs(p.position.z)>3e7)return;
 c.player_known=true;c.player_x=p.position.x;c.player_z=p.position.z;c.player_yaw=p.yaw;c.dimension=d;
}
template<class Context> void observed_local_bearing_context(Context&,std::string_view d,const PlayerState&,long){(void)valid_dimension(d);}
}}
namespace mc {
ItemIconContext observed_item_icon_context(const WorldMetadata779& world,const AtmosphereFrame& atmosphere,
                                             std::string_view dimension,const PlayerState& player,bool ready){
 ItemIconContext c;
 if(!ready||dimension.empty())return c;
 if(dimension=="minecraft:overworld"&&atmosphere.overworld&&atmosphere.clock_known&&std::isfinite(atmosphere.phase)&&atmosphere.phase>=0&&atmosphere.phase<1){
  c.clock_known=true;c.clock=atmosphere.phase;
 }
 if(!std::isfinite(player.position.x)||!std::isfinite(player.position.z)||!std::isfinite(player.yaw))return c;
 observed_local_bearing_context(c,dimension,player,0);
 if(world.spawn_known&&world.spawn_dimension==dimension)c.spawn_known=compass_icon_phase(player.position.x,player.position.z,player.yaw,double(world.spawn_x)+.5,double(world.spawn_z)+.5,c.spawn);
 if(world.last_death_known&&world.last_death_dimension==dimension)c.recovery_known=compass_icon_phase(player.position.x,player.position.z,player.yaw,double(world.last_death_x)+.5,double(world.last_death_z)+.5,c.recovery);
 return c;
}
}
