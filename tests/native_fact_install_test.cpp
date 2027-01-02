#define main native_gameplay_facts_domain_test_main
#include "native_gameplay_facts_test.cpp"
#undef main
#include "native_fact_install.hpp"
#include <fstream>
#include <openssl/evp.h>
std::string hash_bytes(const std::string& data,const EVP_MD* md){
    unsigned char result[EVP_MAX_MD_SIZE];unsigned n=0;assert(EVP_Digest(data.data(),data.size(),result,&n,md,nullptr));
    std::string out;constexpr char hex[]="0123456789abcdef";for(unsigned i=0;i<n;++i){out+=hex[result[i]>>4];out+=hex[result[i]&15];}return out;
}
int main(int argc,char** argv){
    assert(argc==2);auto bytes=make(false,false,false,true);
    NativeFactReceipt r{identity(),2,uint32_t(bytes.size()),std::string(64,'c'),hash_bytes(bytes,EVP_sha1()),hash_bytes(bytes,EVP_sha512())};
    std::string encoded;assert(encode_native_fact_receipt(r,encoded));NativeFactReceipt decoded;
    assert(decode_native_fact_receipt(encoded,decoded)&&native_fact_receipt_matches(r,decoded));
    assert(!decode_native_fact_receipt(encoded+"x",decoded));
    auto path=std::string(argv[1])+"/facts.nfg";{std::ofstream f(path,std::ios::binary);f.write(bytes.data(),bytes.size());}
    NativeGameplayFacts f;assert(load_native_fact_file(path,r,identity(),f)&&f.valid());
    const auto root=std::string(argv[1])+"/managed";ResourceProgress progress;
    assert(install_native_fact_file(path,root,r,identity(),progress)&&progress.state==ResourceState::complete);
    assert(load_installed_native_facts(root,r,identity(),f)&&f.valid());
    {std::ofstream corrupt(root+"/facts.vnf",std::ios::binary);corrupt<<"bad";}
    assert(!load_installed_native_facts(root,r,identity(),f)&&!f.valid());
    assert(!install_native_fact_file(path,root,r,identity(),progress)&&progress.error==ResourceError::existing_invalid);
    progress.repair_invalid=true;assert(install_native_fact_file(path,root,r,identity(),progress));
    std::ifstream retained(root+"/facts.vnf.retained-1");std::string old;retained>>old;assert(old=="bad");
    auto wrong=identity();wrong.artifacts.front().sha1[0]='e';assert(!load_native_fact_file(path,r,wrong,f)&&!f.valid());
    auto wrong_format=r;wrong_format.format=1;assert(!load_native_fact_file(path,wrong_format,identity(),f));
    std::atomic<bool> cancel{true};assert(!load_native_fact_file(path,r,identity(),f,&cancel));
    bytes.back()^=1;{std::ofstream f(path,std::ios::binary);f.write(bytes.data(),bytes.size());}
    assert(!load_native_fact_file(path,r,identity(),f)&&!f.valid());
}
