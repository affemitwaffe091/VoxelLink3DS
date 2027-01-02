#include "resource_pack_local.hpp"
#include <cassert>
#include <fstream>
#include <cstdio>
int main(int argc,char** argv){
    assert(argc>=4);mc::ResourcePackOffer offer;offer.id[0]=42;offer.session_generation=7;offer.url="https://example.invalid/pack.zip";offer.sha1=argv[2];
    mc::ResourcePackConsent consent;assert(consent.present(offer)&&!consent.permits(offer.id,7,offer.sha1));
    assert(!consent.decide(offer.id,6,true)&&consent.decide(offer.id,7,true)&&consent.permits(offer.id,7,offer.sha1));
    assert(!consent.permits(offer.id,8,offer.sha1));
    mc::LocalResourcePack pack;
    std::ifstream denied(argv[1],std::ios::binary);assert(!pack.load(denied,offer.sha1,false));
    std::ifstream valid(argv[1],std::ios::binary);assert(pack.load(valid,offer.sha1,true)&&pack.entries()==2);
    std::vector<uint8_t> v;
    assert(pack.read_asset("pack.mcmeta",v)&&std::string(v.begin(),v.end())=="{}");
    assert(pack.read_asset("assets/demo/models/test.json",v)&&std::string(v.begin(),v.end())=="{\"a\":1}");
    assert(!pack.read_asset("assets/demo/shaders/evil.txt",v));
    consent.clear();assert(!consent.permits(offer.id,7,offer.sha1));
    for(int i=3;i+1<argc;i+=2){std::ifstream bad(argv[i],std::ios::binary);assert(!pack.load(bad,argv[i+1],true)&&pack.entries()==0);}
    std::puts("Explicit session-bound consent, exact local ZIP digest/inert reads, unsafe paths/duplicates/malformed archives rejected PASS");
}
