#include "native_gameplay_facts.hpp"
#include "native_gameplay_binding.hpp"
#include "native_static_content.hpp"
#include "native_entity_gameplay.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <sstream>
#include <fstream>
#include <openssl/evp.h>
#include <unistd.h>
using namespace mc;
struct W {
 std::string x;
 void u8(uint8_t v){x+=char(v);}
 void u16(uint16_t v){u8(v>>8);u8(v);}
 void u32(uint32_t v){u16(v>>16);u16(v);}
 void f32(float v){uint32_t a;memcpy(&a,&v,4);u32(a);}
 void f64(double v){uint64_t a;memcpy(&a,&v,8);u32(a>>32);u32(a);}
 void str(const std::string& v){u16(v.size());x+=v;}
};
NativeCompatibilityIdentity identity(){return {"1.21.1","0.16.0","0.100.0+1.21.1",767,{{"fixture","1.0",1024,std::string(40,'a'),std::string(128,'b')}}};}
std::string make(bool duplicate=false,bool badshape=false,bool duplicate_id=false,bool v2=false,bool v3=false,bool static_ref=false,bool v4=false){
 W w;w.x="NFG1";w.u16(v4?4:v3?3:v2?2:1);auto i=identity();w.u32(i.protocol);w.str(i.game_version);w.str(i.fabric_loader);w.str(i.fabric_api);w.str(std::string(64,'c'));w.u16(1);auto& a=i.artifacts[0];w.str(a.mod_id);w.str(a.version);w.u32(a.size);w.str(a.sha1);w.str(a.sha512);
 w.u16(v3?4:3);w.str("minecraft:block");w.u32(1);w.u32(0x10000000);w.str("fixture:panel");
 w.str("minecraft:item");w.u32(v2?4:1);w.u32(0x10000000);w.str("fixture:hammer");if(v2){w.u32(0x10000001);w.str("fixture:material");w.u32(0x10000002);w.str("fixture:output");w.u32(0x10000003);w.str("fixture:remainder");}
 w.str("minecraft:entity_type");w.u32(static_ref?0:1);if(!static_ref){w.u32(0x10000000);w.str("fixture:actor");}
 if(v3){w.str("minecraft:attribute");w.u32(1);w.u32(0x10000000);w.str("fixture:size_factor");}
 w.u16(2);w.u8(0);w.u8(1);for(double f:{0.,0.,0.,1.,badshape?2.1:1.125,1.})w.f64(f);
 w.u32(1);w.u32(0x10000000);w.u8(2);w.str("open");w.u16(2);w.str("false");w.str("true");w.str("facing");w.u16(2);w.str("south");w.str("north");
 w.u32(0x10000103);w.u32(4);
 // Deliberately non-Cartesian ordering and nonnumeric state order.
 for(int k=0;k<4;++k){w.u32(0x10000100+(duplicate_id&&k==3?3:k^3));w.u8(k==0||k==3?0:1);w.u8(k==0||k==2?1:(duplicate&&k==3?1:0));w.u16(static_ref?1:k==0?1:k==1?0:65535);w.u16(static_ref?1:k==0?1:65535);w.f32(static_ref?2:k==0?2:-2);w.u8(static_ref?3:k==0?3:4);w.f32(.6);w.f32(1);w.f32(1);}
 w.u32(v2?4:1);w.u32(0x10000000);w.u16(1);w.u32(250);w.u8(0);if(v2)for(uint32_t id=0x10000001;id<=0x10000003;++id){w.u32(id);w.u16(64);w.u32(0);w.u8(0);}
 w.u16(static_ref?0:1);if(!static_ref){w.u32(0x10000000);w.f32(.5);w.f32(1);w.f32(.8);w.u8(1);}
 w.u32(1);w.u32(0x10000103);w.u32(0x10000000);w.f32(5);w.u8(1);
 if(!v2){w.u32(0);return w.x;}
 // A shapeless recipe with two overlapping alternatives (requires DP, not greedy),
 // exact invariant remainder on both alternatives.
 w.u32(1);w.str("fixture:recipe");w.str("minecraft:crafting_shapeless");w.u8(0);w.u8(1);w.u8(0);w.u8(0);w.u32(0x10000002);w.u16(2);w.u8(2);
 w.u16(2);w.u32(0x10000000);w.u32(0x10000001);w.u32(0x10000003);
 w.u16(1);w.u32(0x10000000);w.u32(0x10000003);
 w.u32(1);w.u32(0x10000000);w.u16(1);w.str("fixture:custom_component");std::string value="{\"witness\":true}";w.u32(value.size());w.x+=value;
 if(v3&&static_ref){
   w.u32(4);for(uint32_t id=0x10000100;id<=0x10000103;++id){w.u32(id);w.f32(0);w.f32(0);w.u8(4);w.f32(1);w.f32(1);w.u8(0);w.u8(0);}
   w.u32(4);for(uint32_t id=0x10000000;id<=0x10000003;++id){w.u32(id);w.u8(0);}
 }else if(v3){
   // two known environment observations (dry and waterlogged), other unknown
   w.u32(2);w.u32(0x10000102);w.f32(0);w.f32(0);w.u8(4);w.f32(1);w.f32(1);w.u8(0);w.u8(0);
   w.u32(0x10000103);w.f32(8.0f/9);w.f32(0);w.u8(4);w.f32(1);w.f32(1);w.u8(0);w.u8(1);
   w.u32(1);w.u32(0x10000000);w.u8(2);
 }
 if(v4){
   w.u16(2);w.str("minecraft:block");w.u32(1);w.str("minecraft:mineable/pickaxe");w.u32(1);w.u32(0x10000000);
   w.str("minecraft:item");w.u32(1);w.str("fixture:catalysts");w.u32(2);w.u32(0x10000000);w.u32(0x10000001);
 }
 return w.x;
}
bool load(NativeGameplayFacts& f,std::string bytes,NativeCompatibilityIdentity i=identity(),std::string d=std::string(64,'c')){std::istringstream s(bytes);return f.load(s,i,d);}
std::string hash(const std::string& data,const EVP_MD* md){
 unsigned char bytes[64]{};unsigned n=0;assert(EVP_Digest(data.data(),data.size(),bytes,&n,md,nullptr));std::string out;const char* hex="0123456789abcdef";for(unsigned i=0;i<n;++i){out+=hex[bytes[i]>>4];out+=hex[bytes[i]&15];}return out;
}
struct EntitySource {
 uint64_t world=0;bool reliable=true,attribute_known=true;
 static bool observe(void* p,const EntityState& e,NativeEntityObservation& o){auto& a=*static_cast<EntitySource*>(p);o.connection=5;o.world=a.world;o.entity=e.id;o.type=e.type;o.spawn_known=true;o.metadata_reliable=a.reliable;o.pose_known=true;o.pose=1;o.scale_known=true;o.scale=2;return true;}
 static bool attribute(void* p,int32_t id,uint32_t attr,double& out){auto& a=*static_cast<EntitySource*>(p);if(!a.attribute_known||id!=42||attr!=0x10000000)return false;out=.5;return true;}
 static bool scalar(void*,int32_t id,uint8_t index,uint32_t serializer,int64_t& out){if(id!=42||index!=17||serializer!=0)return false;out=1;return true;}
 static bool bounds(void*,const NativeEntityRuleContext& c,Box& b){double factor=0;int64_t flag=0;if(!c.observed.pose_known||c.observed.pose!=1||!c.attribute("fixture:size_factor",factor)||!c.scalar(17,0,flag)||flag!=1)return false;auto half=c.type->width*c.observed.scale*.5;b={-half,0,-half,half,c.type->height*c.observed.scale*factor,half};return true;}
};
int main(){
 NativeGameplayFacts f;assert(load(f,make()));assert(f.compatible(identity(),std::string(64,'c'))&&!f.receipt_verified()&&f.format()==1);
 uint32_t id=0;assert(f.entry("minecraft:block","fixture:panel",id)&&id==0x10000000);assert(f.name("minecraft:block",id)=="fixture:panel");
 std::vector<uint32_t> states;assert(f.ordered_states("minecraft:block","fixture:panel",states));assert((states==std::vector<uint32_t>{0x10000103,0x10000102,0x10000101,0x10000100}));
 std::string p;assert(f.canonical_properties(states[0],p)&&p=="facing=north,open=false");assert(f.block(id)->default_state==states[0]);
 auto* q=f.shape(states[0],false);assert(q&&q->size()==1&&(*q)[0].max_y==1.125);assert(f.shape(states[1],false)->empty());assert(!f.shape(states[2],false));
 assert(f.item(id)->max_damage==250&&f.item(id)->max_stack==1);assert(f.entity(id)->dynamic);assert(f.mining(states[0],id)->correct_tool);assert(!f.mining(states[1],id));assert(!f.entry("minecraft:block","fixture:missing",id));
 assert(!load(f,make(true))&&!f.valid());assert(load(f,make()));assert(!load(f,make(false,true)));assert(!load(f,make(false,false,true)));
 {std::istringstream tiny(make());assert(!f.load(tiny,identity(),std::string(64,'c'),1024)&&f.error()==NativeFactError::oversize&&!f.valid());}
 auto wrong=identity();wrong.artifacts[0].sha1=std::string(40,'d');assert(!load(f,make(),wrong));assert(!load(f,make(),identity(),std::string(64,'e')));
 auto v=make();assert(!load(f,v+"x"));for(size_t n=0;n<v.size();++n)assert(!load(f,v.substr(0,n)));
 assert(load(f,make(false,false,false,true)));
 auto* dc=f.default_components(0x10000000);assert(dc&&dc->values.size()==1&&dc->values[0].json=="{\"witness\":true}");
 auto cell=f.classify(0x10000103,true);assert(cell.loaded&&cell.solid&&cell.selectable&&cell.shape_overhang==8&&!cell.fluid_metadata_known);
 cell=f.classify(0x10000102,true);assert(cell.loaded&&!cell.solid&&!cell.selectable);
 cell=f.classify(0x10000101,true);assert(cell.loaded&&cell.solid&&!cell.selectable);
 Box box[16];assert(f.copy_shape(0x10000101,false,box,16)==1&&box[0].max_y==1);assert(f.copy_shape(0x10000101,true,box,16)==0);
 MovementTuning t;t.mining_known=true;ItemStack tool{0x10000000,1,true};assert(f.mining_ticks(0x10000103,tool,false,t,true,false)==12);assert(f.mining_ticks(0x10000103,tool,false,t,false,false)==60);assert(!f.mining_ticks(0x10000101,tool,false,t,true,false));
 std::array<ItemStack,4> grid{},rem{};grid[0]=tool;grid[1]={0x10000001,1,true};ItemStack result{0x10000002,2,true};assert(f.craft_grid_callback(&f,grid,result,rem));assert(rem[0].item==0x10000003&&rem[1].item==0x10000003&&!rem[2].count);
 grid[1].count=2;assert(!f.craft_grid_callback(&f,grid,result,rem));grid[1].count=1;result.count=1;assert(!f.craft_grid_callback(&f,grid,result,rem));
assert(load(f,make(false,false,false,true,true)));
 cell=f.classify(0x10000103,true);assert(cell.fluid_metadata_known&&cell.water_height>0.88&&cell.lava_height==0&&f.block_interaction(0x10000103)==1);
 assert(f.classify(0x10000102,true).fluid_metadata_known);assert(!f.classify(0x10000101,true).fluid_metadata_known);assert(f.item_interaction(0x10000000)==2&&f.item_interaction(0x10000001)==-1);
 assert(f.estimated_resident_bytes()>0&&f.estimated_resident_bytes()<native_fact_resident_cap);
 const auto data=make(false,false,false,true,true),sha1=hash(data,EVP_sha1()),sha512=hash(data,EVP_sha512());const auto path="/tmp/nfg-fixture-"+std::to_string(getpid())+".bin";
 {std::ofstream o(path,std::ios::binary);assert(o);o.write(data.data(),data.size());}
 assert(f.load_verified_file(path,identity(),std::string(64,'c'),data.size(),sha1,sha512)&&f.receipt_verified()&&f.format()==3);
 assert(f.entry_callback(&f,"minecraft:block","fixture:panel",id)&&f.states_callback(&f,"minecraft:block","fixture:panel",states));
 NativeModuleRegistry er;NativeModuleDescriptor ed{"fixture",identity(),native_behavior,native_behavior};
 NativeModuleHooks eh{};eh.configure=[](void*,const NativeModuleContext&){return true;};eh.disconnect=[](void*,const NativeModuleContext&){};
 NativeFabricProfile ep{true,"1.21.1","0.16.0","0.100.0+1.21.1",{"fixture"}};assert(er.add_compiled(ed,eh)&&er.configure(ep,identity(),5,8)&&er.enter_world(5,0,8));
 NativeEntityGameplay entity_rules;EntitySource es;assert(entity_rules.add_compiled("fixture","fixture:actor",EntitySource::bounds));
 assert(entity_rules.activate(f,identity(),std::string(64,'c'),er,{&es,EntitySource::observe,EntitySource::attribute,EntitySource::scalar},5,0));
 EntityState actor{};actor.id=42;actor.type=0x10000000;Box entity_box{};
 assert(entity_rules.resolve(actor,entity_box)&&entity_box.max_y==1&&entity_box.max_x==.5);
 es.attribute_known=false;assert(!entity_rules.resolve(actor,entity_box));es.attribute_known=true;es.reliable=false;assert(!entity_rules.resolve(actor,entity_box));es.reliable=true;
 assert(er.enter_world(5,1,8)&&entity_rules.advance_world(5,1)&&!entity_rules.resolve(actor,entity_box));es.world=1;assert(entity_rules.resolve(actor,entity_box));
 er.disconnect();assert(!entity_rules.resolve(actor,entity_box));entity_rules.retire();
 World world;std::vector<uint32_t> voxels(SECTION_VOLUME,0x10000103);assert(world.put_section({0,0,0},voxels.data()));
 NativeModuleRegistry br;assert(br.add_compiled(ed,eh)&&br.configure(ep,identity(),7,8)&&br.enter_world(7,0,8));
 NativeGameplayBinding binding;NativeGameplayAdmission admit{7,0,true,true,true,true};assert(binding.activate(f,world,identity(),std::string(64,'c'),admit,br)&&binding.active(7,0));
 auto query=binding.query();auto actual=query.block(query.context,0,0,0);assert(actual.loaded&&actual.state==0x10000103&&actual.water_height>0.88);
 assert(query.shapes(query.context,actual.state,box,16)==1&&box[0].max_y==1.125);
 assert(!query.block(query.context,16,0,0).loaded);Gameplay gameplay;GameplayControls controls;assert(binding.bind(gameplay,controls,7,0));
 World next;assert(br.enter_world(7,1,8)&&!binding.active(7,0)&&binding.advance_world(7,1,next)&&!binding.active(7,0)&&binding.active(7,1));assert(!query.block(query.context,0,0,0).loaded);
 assert(!binding.advance_world(8,2,world));binding.retire();assert(!binding.active(7,1)&&!query.block(query.context,0,0,0).loaded);
 admit.behavior_qualified=false;assert(!binding.activate(f,world,identity(),std::string(64,'c'),admit,br));
 assert(!f.load_verified_file(path,identity(),std::string(64,'c'),data.size(),std::string(40,'0'),sha512)&&!f.valid());
 assert(!f.load_verified_file(path,identity(),std::string(64,'c'),data.size(),sha1,std::string(128,'0'))&&!f.valid());
 // Actual static content contract covers complete owned namespace.
 const auto static_data=make(false,false,false,true,true,true,true);
 {std::ofstream o(path,std::ios::binary|std::ios::trunc);o.write(static_data.data(),static_data.size());}
 assert(f.load_verified_file(path,identity(),std::string(64,'c'),static_data.size(),hash(static_data,EVP_sha1()),hash(static_data,EVP_sha512())));
 assert(f.format()==4&&f.tag_contains("minecraft:item","fixture:catalysts",0x10000001)==1&&f.tag_contains("minecraft:item","fixture:catalysts",0x10000002)==0&&f.tag_contains("minecraft:item","fixture:missing",0x10000002)==-1);
 NativeFactTagTable blocks{{"minecraft:mineable/pickaxe",{0x10000000}}},items{{"fixture:catalysts",{0x10000001,0x10000000}}};
 assert(f.matches_tags("minecraft:block",blocks)&&f.matches_tags("minecraft:item",items));
 auto wrong_tags=items;wrong_tags.begin()->second[1]=0x10000001;assert(!f.matches_tags("minecraft:item",wrong_tags));
 br.disconnect();assert(br.configure(ep,identity(),8,8)&&br.enter_world(8,0,8));admit.connection=8;admit.behavior_qualified=true;assert(binding.activate(f,world,identity(),std::string(64,'c'),admit,br)&&binding.observe_tags(8,0,blocks,items));
 assert(!binding.observe_tags(8,0,blocks,wrong_tags));br.leave_world();assert(!binding.active(8,0));binding.retire();br.disconnect();
 NativeStaticContentContract c{"fixture","fixture",{{"fixture:panel",4,0}},{{"fixture:hammer",1,250,0},{"fixture:material",64,0,0},{"fixture:output",64,0,0},{"fixture:remainder",64,0,0}},{"fixture:recipe"}};
 NativeStaticContentModule module;auto incomplete=c;incomplete.items.pop_back();assert(!module.prepare(incomplete,f,identity(),std::string(64,'c')));
 assert(module.prepare(c,f,identity(),std::string(64,'c'))&&module.supports_state(0x10000101)&&module.supports_item(0x10000003));
 NativeModuleRegistry registry;NativeModuleDescriptor d{"fixture",identity(),native_gameplay_facts|native_behavior,native_gameplay_facts|native_behavior};
 assert(registry.add_compiled(d,module.hooks()));NativeFabricProfile profile{true,"1.21.1","0.16.0","0.100.0+1.21.1",{"fixture"}};
 assert(registry.configure(profile,identity(),17,8)&&!module.ready(17,0));assert(registry.enter_world(17,0,8)&&module.ready(17,0));
 assert(registry.enter_world(17,1,8)&&module.ready(17,1)&&!module.ready(17,0));registry.disconnect();assert(!module.ready(17,1));assert(!module.request_use(gameplay,query,0,17,1));
 unlink(path.c_str());
 std::cout<<"NFG1 exact instance identity, explicit state order, known/unknown shapes, item/entity/mining facts and strict rollback PASS\n";
 return 0;
}
