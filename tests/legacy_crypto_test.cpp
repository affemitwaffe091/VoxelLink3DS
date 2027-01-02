#include "mc_crypto779.hpp"
#include <cassert>
#include <iostream>
using namespace mc;
static std::string hex(const Bytes& bytes){std::string s;const char* h="0123456789abcdef";for(auto c:bytes){s+=h[c>>4];s+=h[c&15];}return s;}
static Bytes unhex(const std::string&s){assert(!(s.size()%2));Bytes b;for(size_t i=0;i<s.size();i+=2)b.push_back(uint8_t(std::stoul(s.substr(i,2),nullptr,16)));return b;}
int main(int argc,char** argv){
    assert(argc==2);auto key=unhex(argv[1]);LegacyKeyResponse response;Crypto779 crypto;
    assert(!crypto.prepare_legacy({1},"fixture",{1,2,3,4},response)&&!crypto.ready());
    assert(!crypto.prepare_legacy(key,"fixture",{1,2},response)&&!crypto.ready());
    assert(crypto.prepare_legacy(key,"fixture",{1,2,3,4},response)&&crypto.ready());
    Bytes a{'a','b','c'},b{'d','e','f','g','h','i'};
    assert(crypto.encrypt(a)&&crypto.encrypt(b));a.insert(a.end(),b.begin(),b.end());
    std::cout<<hex(response.encrypted_secret)<<"\n"<<hex(response.encrypted_challenge)<<"\n"<<response.session_digest<<"\n"<<hex(a)<<std::endl;
    std::string line;assert(std::getline(std::cin,line));Bytes inbound=unhex(line),head(inbound.begin(),inbound.begin()+2),tail(inbound.begin()+2,inbound.end());
    assert(crypto.decrypt(head)&&crypto.decrypt(tail));head.insert(head.end(),tail.begin(),tail.end());assert(head==Bytes({'r','e','t','u','r','n','-','p','a','c','k','e','t'}));
    std::cout<<"legacy segmentation PASS"<<std::endl;
}
