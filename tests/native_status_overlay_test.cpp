#include "native_status_overlay.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
namespace {struct Data{bool stale=false;bool invalid=false;bool unknown=false;};bool observe(void* ptr,uint64_t c,uint64_t w,NativeOverlaySnapshot& out){auto& data=*static_cast<Data*>(ptr);out={c,w+uint64_t(data.stale),"Controlled switch",{{"powered",data.unknown?"false":"true",data.unknown?NativeOverlayState::pending:NativeOverlayState::confirmed,data.invalid?0u:2u}}};return true;}}
int main(){NativeArtifactIdentity a{"sample_native","1",100,std::string(40,'a'),std::string(128,'b')};NativeCompatibilityIdentity identity{"1.21.1","0.16","0.1",767,{a}};NativeModuleRegistry runtime;
 NativeModuleHooks hooks;hooks.configure=[](void*,const NativeModuleContext&){return true;};hooks.disconnect=[](void*,const NativeModuleContext&){};NativeModuleDescriptor d{"sample_native",identity,native_ui|native_behavior|native_network,native_ui|native_behavior|native_network};assert(runtime.add_compiled(d,hooks));
 Data data;NativeOverlayProvider provider{{"sample_native","Meter",{{"powered","Powered"}},true},observe,&data};NativeStatusOverlay out;assert(!refresh_native_status_overlay(runtime,provider,1,0,out));
 NativeFabricProfile profile{true,"1.21.1","0.16","0.1",{"sample_native"}};assert(runtime.configure(profile,identity,1,100));assert(!refresh_native_status_overlay(runtime,provider,1,0,out));assert(runtime.enter_world(1,0,100));
 assert(refresh_native_status_overlay(runtime,provider,1,0,out)&&native_status_overlay_current(out,runtime,1,0)&&out.snapshot.values[0].value=="true");
 data.unknown=true;assert(refresh_native_status_overlay(runtime,provider,1,0,out)&&out.snapshot.values[0].value.empty()&&out.snapshot.values[0].revision==0);data.unknown=false;
 data.invalid=true;assert(!refresh_native_status_overlay(runtime,provider,1,0,out)&&!out.visible);data.invalid=false;data.stale=true;assert(!refresh_native_status_overlay(runtime,provider,1,0,out));data.stale=false;
 assert(refresh_native_status_overlay(runtime,provider,1,0,out));assert(runtime.enter_world(1,1,100)&&!native_status_overlay_current(out,runtime,1,0));assert(!refresh_native_status_overlay(runtime,provider,1,0,out));assert(refresh_native_status_overlay(runtime,provider,1,1,out));runtime.disconnect();assert(!native_status_overlay_current(out,runtime,1,1));
 puts("Native status overlay exact compiled capability, world0, confirmed-only observation and pending/stale rejection PASS");}
