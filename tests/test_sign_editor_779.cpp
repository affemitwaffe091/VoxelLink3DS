#include "sign_editor_779.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    SignEditPosition779 target;Bytes offer{0xff,0xff,0xff,0xc0,0x00,0x00,0x3f,0xfe,1};
    assert(decode_sign_editor779(offer,target)&&target.pos.x==-1&&target.pos.y==-2&&target.pos.z==3&&target.front);
    auto malformed=offer;malformed.push_back(0);assert(!decode_sign_editor779(malformed,target));
    malformed=offer;malformed.back()=2;assert(!decode_sign_editor779(malformed,target));
    std::array<std::string,4> lines{{"one",u8"Grüße","","four"}};Bytes result;
    assert(encode_sign_update779(target,lines,result));
    Bytes expected(offer.begin(),offer.begin()+8);for(auto& line:lines)assert(put_string(expected,line,1152));expected.push_back(1);
    assert(result==expected);auto old=result;lines[0]=std::string(385,'a');assert(!encode_sign_update779(target,lines,result)&&result==old);
    lines[0]="\x1b";assert(!encode_sign_update779(target,lines,result));lines[0]="safe";assert(!encode_sign_update779(target,lines,result,774));
    target.front=false;assert(encode_sign_update779(target,lines,result,778)&&result.back()==0);
    puts("PASS exact signed-position 26.4.x sign editor codec, UTF16 bound, four fixed UTF8 lines and slot");
}
