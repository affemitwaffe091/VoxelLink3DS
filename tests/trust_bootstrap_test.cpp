#include "auth_trust.hpp"
#include <cassert>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <iterator>
int main(int argc,char** argv){
    assert(argc==3);
    std::ifstream in(argv[1],std::ios::binary);
    std::string pem((std::istreambuf_iterator<char>(in)),{});
    const std::string root=argv[2], ca=root+"/ca.pem";
    assert(pem.size()==mc::reviewed_ca_bytes);
    assert(mc::seed_reviewed_ca_bundle(ca.c_str(),pem.data(),pem.size()));
    assert(mc::verify_reviewed_ca_bundle(ca.c_str()));
    assert(mc::seed_reviewed_ca_bundle(ca.c_str(),pem.data(),pem.size()));
    std::filesystem::remove(ca);
    {std::ofstream o(ca);o<<"unreviewed";}
    assert(!mc::seed_reviewed_ca_bundle(ca.c_str(),pem.data(),pem.size()));
    {std::ifstream i(ca);std::string s; i>>s;assert(s=="unreviewed");}
    assert(!mc::repair_reviewed_ca_bundle(ca.c_str(),pem.data(),pem.size(),false));
    assert(mc::repair_reviewed_ca_bundle(ca.c_str(),pem.data(),pem.size(),true));
    assert(mc::verify_reviewed_ca_bundle(ca.c_str()));
    {std::ifstream i(ca+".retained-1");std::string s;i>>s;assert(s=="unreviewed");}
    std::filesystem::remove(ca+".retained-1");
    std::filesystem::remove(ca);
    {std::ofstream o(ca+".bootstrap",std::ios::binary);o<<pem;}
    assert(mc::seed_reviewed_ca_bundle(ca.c_str(),pem.data(),pem.size()));
    assert(!std::filesystem::exists(ca+".bootstrap"));
    std::filesystem::remove(ca);
    pem[0]='X';
    assert(!mc::seed_reviewed_ca_bundle(ca.c_str(),pem.data(),pem.size()));
    assert(!std::filesystem::exists(ca));
    std::cout<<"fresh install, valid restart, untouched invalid CA, recovery and invalid embedded digest passed\n";
}
