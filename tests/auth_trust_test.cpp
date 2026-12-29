#include "auth_trust.hpp"
#include <cassert>
#include <cstdio>
int main(int argc,char** argv){
    assert(argc==4);
    assert(mc::verify_reviewed_ca_bundle(argv[1]));
    assert(!mc::verify_reviewed_ca_bundle(argv[2]));
    assert(!mc::verify_reviewed_ca_bundle(argv[3]));
    assert(!mc::verify_reviewed_ca_bundle(nullptr));
    std::puts("Reviewed CA trust gate PASS: exact file, tamper, truncate, missing");
}
