#include "resource_pack_stack.hpp"
#include <cassert>
#include <fstream>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==3);ResourcePackStack stack;std::vector<PackState> retired;PackTicket a,b;PackReply reply;
 assert(stack.begin(10,retired)&&retired.empty());
 // Exact original codec UUID...01 + each enum ordinal, 17-byte body.
 PackTicket codec{};codec.id[15]=1;
 for(unsigned code=0;code<=7;++code){
    auto bytes=pack_reply_body({codec,static_cast<PackResponse779>(code)});
    assert(bytes.size()==17&&bytes[15]==1&&bytes[16]==code);
    for(unsigned i=0;i<15;++i)assert(bytes[i]==0);
 }
 ResourcePackOffer offer;offer.session_generation=10;offer.url="https://example.invalid/pack.zip";offer.sha1=argv[2];offer.id[0]=1;offer.required=true;
 assert(stack.offer(offer,a,retired)&&retired.empty());
 offer.id[0]=2;offer.required=false;assert(stack.offer(offer,b,retired)&&stack.entries().size()==2);
 assert(stack.decide(b,false,reply)&&reply.response==PackResponse779::declined&&pack_reply_body(reply).back()==1);
 assert(stack.decide(a,true,reply)&&reply.response==PackResponse779::accepted&&!stack.decide(a,true,reply));
 assert(!stack.applied(a,offer.sha1,1,reply));
 LocalResourcePack pack;std::ifstream input(argv[1],std::ios::binary);assert(pack.load(input,offer.sha1,true)&&pack.verified_sha1()==offer.sha1);
 assert(stack.verified_local(a,pack,reply)&&reply.response==PackResponse779::downloaded);
 assert(!stack.applied(a,"wrong",1,reply)&&!stack.applied(a,offer.sha1,0,reply));
 // Simulated explicit owner activation receipt; this test does not activate a GPU catalog.
 assert(stack.applied(a,offer.sha1,1,reply)&&reply.response==PackResponse779::successfully_loaded);
 assert(stack.pop(&a.id,retired)&&retired.size()==1&&retired[0].catalog_generation==1);
 assert(!stack.applied(a,offer.sha1,2,reply));
 offer.id[0]=1;PackTicket repeated;assert(stack.offer(offer,repeated,retired)&&repeated.revision!=a.revision);
 assert(!stack.decide(a,true,reply)&&stack.decide(repeated,true,reply));
 assert(stack.verified_local(repeated,pack,reply)&&!stack.applied(repeated,offer.sha1,1,reply));
 assert(stack.fail(repeated,PackResponse779::failed_reload,reply));
 offer.id[0]=2;PackTicket replacement;assert(stack.offer(offer,replacement,retired)&&retired.size()==1&&retired[0].ticket.revision==b.revision);
 assert(!stack.decide(b,true,reply)&&stack.decide(replacement,true,reply)&&stack.fail(replacement,PackResponse779::failed_download,reply));
 assert(stack.pop(nullptr,retired)&&retired.size()==2&&stack.entries().empty());
 assert(stack.begin(11,retired));assert(!stack.offer(offer,repeated,retired)&&!stack.decide(replacement,true,reply));
 offer.session_generation=11;offer.url="http://example.invalid";assert(stack.offer(offer,repeated,retired)&&stack.decide(repeated,true,reply)&&stack.fail(repeated,PackResponse779::failed_download,reply));
 offer.url="https://example.invalid";offer.sha1="";offer.id[0]=3;assert(stack.offer(offer,repeated,retired)&&stack.decide(repeated,true,reply)&&stack.verified_local(repeated,pack,reply)&&stack.applied(repeated,pack.verified_sha1(),1,reply));
 puts("Pack stack explicit multi-offer decisions, verified local digest, activation receipt, stale generation and removal PASS");
}
