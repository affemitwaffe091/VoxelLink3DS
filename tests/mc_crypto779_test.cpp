#include "mc_crypto779.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace mc;
static std::string hex(const Bytes& b){std::string s;const char* h="0123456789abcdef";for(uint8_t x:b){s+=h[x>>4];s+=h[x&15];}return s;}
static Bytes unhex(const std::string&s){Bytes b;assert(s.size()%2==0);for(size_t i=0;i<s.size();i+=2){auto digit=[](char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1;};int a=digit(s[i]),z=digit(s[i+1]);assert(a>=0&&z>=0);b.push_back(uint8_t(a*16+z));}return b;}
int main(int argc,char**argv){
    assert(argc==2||argc==3);auto server=unhex(argv[1]);const uint32_t protocol=argc==3?uint32_t(std::stoul(argv[2])):779;KeyResponse779 response;
    Crypto779 bad;assert(!bad.prepare(Bytes{1},"fixture","VoxelFixture",3,false,response));assert(!bad.ready());
    auto zero=server;for(size_t i=12;i<zero.size();i++)zero[i]=0;assert(!bad.prepare(zero,"fixture","VoxelFixture",3,false,response));
    Crypto779 crypto;assert(crypto.prepare(server,"fixture","VoxelFixture",0xab0123456789cdefull,false,response,protocol));
    assert(crypto.ready()&&response.public_key_der.size()==44&&response.session_digest.size()==40);
    Bytes a{'a','b','c'},b{'d','e','f','g','h','i'};
    assert(crypto.encrypt(a)&&crypto.encrypt(b));a.insert(a.end(),b.begin(),b.end());
    std::cout << hex(response.public_key_der)<<"\n"<<hex(Bytes(response.integrity.begin(),response.integrity.end()))<<"\n"<<response.session_digest<<"\n"<<hex(a)<<std::endl;
    std::string line;assert(std::getline(std::cin,line));auto received=unhex(line);
    Bytes first(received.begin(),received.begin()+2),rest(received.begin()+2,received.end());
    assert(crypto.decrypt(first)&&crypto.decrypt(rest));first.insert(first.end(),rest.begin(),rest.end());assert(first==Bytes({'r','e','t','u','r','n','-','p','a','c','k','e','t'}));
    std::cout<<"decryption segmentation PASS"<<std::endl;
}
