#include "wire.hpp"
#include <cassert>
#include <cstdio>
int main(){
    using namespace mc;
    for(uint32_t v:{0u,127u,128u,255u,765u,0x7fffffffu,0xffffffffu}){
        Bytes b;put_var(b,v);size_t p=0;uint32_t x=0;
        assert(get_var(b,p,x)==Read::ok&&x==v&&p==b.size());
        for(size_t n=0;n<b.size();n++){Bytes cut(b.begin(),b.begin()+n);p=0;assert(get_var(cut,p,x)==Read::incomplete&&p==0);}
    }
    Bytes bad={255,255,255,255,16};size_t p=0;uint32_t id=0;assert(get_var(bad,p,id)==Read::invalid);
    Bytes payload={1,2,3},result;auto b=frame(7,payload);
    for(size_t n=0;n<b.size();n++){Bytes cut(b.begin(),b.begin()+n);p=0;assert(take_frame(cut,p,id,result)==Read::incomplete&&p==0);}
    p=0;assert(take_frame(b,p,id,result)==Read::ok&&id==7&&result==payload&&p==b.size());
    b={1,128,0};p=0;assert(take_frame(b,p,id,result)==Read::invalid&&p==0);
    b={0};p=0;assert(take_frame(b,p,id,result)==Read::invalid);
    b=status_handshake(765,"localhost",25565);p=0;
    assert(take_frame(b,p,id,result)==Read::ok&&id==0);
    assert(result==Bytes({0xfd,5,9,'l','o','c','a','l','h','o','s','t',0x63,0xdd,1}));
    assert(take_frame(b,p,id,result)==Read::ok&&id==0&&result.empty());
    assert(status_handshake(765,std::string(256,'a'),25565).empty());
    std::puts("wire tests passed");
}
