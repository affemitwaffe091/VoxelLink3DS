#include "mc_protocol.hpp"
#include "pack_review_menu.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace mc;
static void packet(Protocol&p,uint32_t id,const Bytes& b){auto a=frame(id,b);assert(p.feed(a.data(),a.size()));}
static Bytes offer(unsigned id,bool required,const std::string& hash=std::string(40,'a')){
 Bytes b(16,0);b[15]=uint8_t(id);put_string(b,"https://example.invalid/pack.zip",32767);put_string(b,hash,40);b.push_back(required);b.push_back(0);return b;
}
static bool reply(const Bytes& data,uint32_t id,unsigned uuid){
 size_t off=0;uint32_t t;Bytes b;
 return take_frame(data,off,t,b)==Read::ok&&off==data.size()&&t==id&&b.size()==17&&b[15]==uuid&&b[16]==1;
}
int main(int argc,char** argv){
 Protocol p;std::array<uint8_t,16> uuid{};uuid[15]=1;assert(p.begin_local_login("127.0.0.1",12345,"VoxelFixture",uuid)&&p.enable_pack_review(10));p.take_outbound();
 Bytes login(uuid.begin(),uuid.end());put_string(login,"VoxelFixture",16);login.push_back(0);login.insert(login.end(),17,0);packet(p,2,login);p.take_outbound();
 packet(p,9,offer(1,false,argc==3?argv[2]:std::string(40,'a')));packet(p,9,offer(2,true));
 assert(p.pending_packs().size()==2&&p.take_outbound().empty());
 PackReviewMenu menu;assert(menu.sync(p.pending_packs())&&menu.console().find("Optional")!=std::string::npos);auto first=*menu.ticket();
 if(argc==3){std::ifstream pack(argv[1],std::ios::binary);assert(menu.inspect_local(pack,first)&&p.take_outbound().empty());}
 assert(p.decline_pack(first)&&reply(p.take_outbound(),6,1)&&p.optional_packs_declined()==1);
 assert(menu.sync(p.pending_packs())&&menu.console().find("REQUIRED")!=std::string::npos);
 assert(!p.decline_pack(first));if(argc==3){std::ifstream pack(argv[1],std::ios::binary);assert(!menu.inspect_local(pack,first));}auto required=*menu.ticket();
 assert(p.decline_pack(required)&&reply(p.take_outbound(),6,2)&&p.required_pack_unsupported()&&!menu.sync(p.pending_packs()));
 // Exact removal: old ticket inert; same UUID later gets unique revision.
 packet(p,9,offer(3,false));assert(menu.sync(p.pending_packs()));auto stale=*menu.ticket();
 Bytes pop(17,0);pop[0]=1;pop[16]=3;packet(p,8,pop);assert(!menu.sync(p.pending_packs())&&!p.decline_pack(stale));
 packet(p,9,offer(3,false));assert(menu.sync(p.pending_packs())&&menu.ticket()->revision!=stale.revision);
 // Finish config is held until explicit decision.
 auto pending=*menu.ticket();packet(p,3,{});assert(p.state()==State::config&&p.take_outbound().empty());assert(p.decline_pack(pending));
 auto outbound=p.take_outbound();size_t off=0;uint32_t id;Bytes body;
 assert(take_frame(outbound,off,id,body)==Read::ok&&id==6&&body[15]==3&&body[16]==1);
 assert(take_frame(outbound,off,id,body)==Read::ok&&id==3&&off==outbound.size()&&p.pending_packs().empty());
 packet(p,83,offer(4,false));assert(menu.sync(p.pending_packs())&&p.decline_pack(*menu.ticket())&&reply(p.take_outbound(),50,4));
 packet(p,83,offer(5,true));packet(p,82,{0});assert(!menu.sync(p.pending_packs())&&p.take_outbound().empty());
 if(argc==3){
  LocalResourcePack archive;std::ifstream input(argv[1],std::ios::binary);assert(archive.load(input,argv[2],true));
  auto status=[&](unsigned uuid,unsigned code){auto data=p.take_outbound();size_t pos=0;uint32_t t;Bytes b;
   assert(take_frame(data,pos,t,b)==Read::ok&&pos==data.size()&&t==50&&b.size()==17&&b[15]==uuid&&b[16]==code);};
  packet(p,83,offer(6,false,argv[2]));packet(p,83,offer(7,false,argv[2]));
  auto a=p.pending_packs()[0].ticket,b=p.pending_packs()[1].ticket;
  assert(p.accept_pack(a));status(6,3);assert(!p.applied_pack(a,argv[2],1));
  assert(p.downloaded_pack(a,archive));status(6,4);assert(p.applied_pack(a,argv[2],1));status(6,0);
  assert(p.accept_pack(b));status(7,3);assert(p.downloaded_pack(b,archive));status(7,4);assert(p.applied_pack(b,argv[2],2));status(7,0);
  assert(p.pack_states().size()==2&&p.pending_packs().empty());
  packet(p,83,offer(7,false,argv[2]));auto replacement=p.pending_packs().front().ticket;
  assert(replacement.revision!=b.revision&&!p.applied_pack(b,argv[2],3));
  assert(p.accept_pack(replacement));status(7,3);assert(p.failed_pack(replacement,PackResponse779::discarded));status(7,7);
  assert(p.pack_states().size()==1&&p.pack_states()[0].ticket.id==a.id);
  Bytes remove(17,0);remove[0]=1;remove[16]=6;packet(p,82,remove);
  assert(p.pack_states().empty()&&p.take_outbound().empty());
 }
 p.close();assert(p.pending_packs().empty());
 puts("Explicit pending pack menu and protocol decline lifecycle: config/play IDs, required refusal, stale/pop/reconfigure PASS");
}
