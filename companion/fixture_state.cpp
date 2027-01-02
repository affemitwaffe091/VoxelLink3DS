#include "fixture_state.hpp"
#include <limits>
namespace companion{
static uint32_t u32(const uint8_t*p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];}
static uint16_t u16(const uint8_t*p){return uint16_t(p[0])<<8|p[1];}
static int32_t i32(const uint8_t*p){auto u=u32(p);return u<=0x7fffffffu?int32_t(u):int32_t(int64_t(u)-0x100000000ll);}
bool FixtureState::apply(uint8_t k,const uint8_t*p,size_t n){
 if(closed||(!p&&n))return false;
 if(k==1){if(n!=8||!u32(p)||u32(p)<=generation||u32(p+4))return false;generation=u32(p);tick=0;sections.clear();entities.clear();inventory={};inventory_known={};resource={};resource_pending=resource_ready=false;return true;}
 if(!generation)return false;
 if(k==2||k==3){
  if(n!=(k==2?8204u:12u))return false;
  auto x=i32(p),y=i32(p+4),z=i32(p+8);if(x<-128||x>128||y<-16||y>31||z<-128||z>128)return false;
  Key key{x,y,z};if(k==3){sections.erase(key);return true;}
  if(sections.size()>=256&&!sections.count(key))return false;
  Section section{};for(size_t i=0;i<4096;i++)section[i]=u16(p+12+i*2);sections.insert_or_assign(key,section);return true;
 }
 if(k==4){if(n!=20)return false;auto id=u32(p),type=u32(p+16);auto x=i32(p+4),y=i32(p+8),z=i32(p+12);if(!id||id>4096||type>31||x<-1000000||x>1000000||y<-1000000||y>1000000||z<-1000000||z>1000000||(!entities.count(id)&&entities.size()>=256))return false;entities.insert_or_assign(id,Entity{x,y,z,type});return true;}
 if(k==5){if(n!=4||p[0]>=inventory.size()||p[3]>64||bool(u16(p+1))!=bool(p[3]))return false;inventory[p[0]]={u16(p+1),p[3]};inventory_known[p[0]]=true;return true;}
 if(k==7){if(n!=36||u32(p)!=1024)return false;resource_pending=true;resource_ready=false;return true;}
 if(k==10){if(n!=1024||!resource_pending)return false; // caller has authenticated and verified SHA-256
  for(size_t i=0;i<n;++i)resource[i]=p[i];
  resource_pending=false;resource_ready=true;return true;
 }
 if(k==9){if(n!=12||u32(p)!=generation||!u32(p+4)||u32(p+4)<=tick||u32(p+8))return false;tick=u32(p+4);return true;}
 if(k==8&&n==0){closed=true;sections.clear();entities.clear();inventory={};inventory_known={};resource={};resource_pending=resource_ready=false;return true;}
 return false;
}
}
