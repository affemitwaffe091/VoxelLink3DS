#include "account_selection.hpp"
#include <cassert>
#include <iostream>
using namespace mc::account;
int main(){
    AccountLabels names{"Owner_One","Other2",""};
    std::array<uint8_t,selector_v2_bytes> bytes{};
    assert(encode_account_selection(1,names,bytes));
    unsigned slot=0;AccountLabels decoded;
    assert(decode_account_selection(bytes.data(),bytes.size(),slot,decoded)&&slot==1&&decoded==names);
    auto damaged=bytes;damaged[9]^=1;assert(!decode_account_selection(damaged.data(),damaged.size(),slot,decoded));
    assert(!decode_account_selection(bytes.data(),bytes.size()-1,slot,decoded));
    names[1]="invalid:name";assert(!encode_account_selection(1,names,bytes));
    const uint8_t legacy[]={0x41,0x4c,0x53,0x31, 2,0,0,0, 0x43,0x4c,0x53,0x31};
    assert(decode_account_selection(legacy,sizeof legacy,slot,decoded)&&slot==2&&decoded[0].empty());
    std::cout<<"Private selector v1 migration, display labels and damaged-record rejection passed\n";
}
