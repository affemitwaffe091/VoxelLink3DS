#include "bedrock_adapter.hpp"
#include "mesh.hpp"
#include <array>
#include <cassert>
#include <iostream>
using namespace mc;
int main() {
    BedrockWorldAdapter adapter;
    constexpr uint64_t session=27;
    const BedrockStateMap ids[]={{77,5},{19,0},{42,3}};
    assert(!adapter.configure(0,session,ids,3));
    assert(adapter.configure(bedrock_research_protocol,session,ids,3));
    assert(!adapter.configure(bedrock_research_protocol,session,ids,3));
    const BedrockStateMap duplicate[]={{19,0},{19,1}};
    assert(!adapter.configure(bedrock_research_protocol,28,duplicate,2));
    assert(adapter.session()==session);
    World neutral,reference;
    SectionPos pos{-1,0,2};
    const uint32_t palette[]={19,42,77};
    std::array<uint16_t,SECTION_VOLUME> bedrock{},common{};
    std::array<BlockState,SECTION_VOLUME> exact{};
    for(unsigned y=0;y<16;++y)for(unsigned z=0;z<16;++z)for(unsigned x=0;x<16;++x) {
        unsigned p=(y==0)?1u:(x==3&&z==7&&y<6)?2u:0u;
        bedrock[(x*16u+z)*16u+y]=p;common[section_index(x,y,z)]=p;
        exact[section_index(x,y,z)]=p==1?3:p==2?5:0;
    }
    assert(reference.put_section(pos,exact.data()));
    assert(adapter.put_section(neutral,session,pos,DecodedOrder::xyz_y_fastest,1,palette,3,bedrock.data(),bedrock.size()));
    assert(neutral.block(-13,5,39)==5 && neutral.block(-13,6,39)==0);
    const auto a=build_section_mesh(neutral,pos),b=build_section_mesh(reference,pos);
    assert(a.complete&&a.quads==b.quads&&a.faces==b.faces&&a.vertices.size()==b.vertices.size());
    for(size_t i=0;i<a.vertices.size();++i) {
        const auto& x=a.vertices[i];const auto& y=b.vertices[i];
        assert(x.x==y.x&&x.y==y.y&&x.z==y.z&&x.r==y.r&&x.g==y.g&&x.b==y.b&&x.a==y.a);
    }
    assert(adapter.put_section(neutral,session,pos,DecodedOrder::yzx_x_fastest,1,palette,3,common.data(),common.size()));
    size_t before=neutral.bytes();
    bedrock[4095]=65535;
    assert(!adapter.put_section(neutral,session,pos,DecodedOrder::xyz_y_fastest,1,palette,3,bedrock.data(),bedrock.size()));
    assert(!adapter.put_section(neutral,session,pos,DecodedOrder::xyz_y_fastest,2,palette,3,common.data(),common.size()));
    assert(!adapter.put_section(neutral,session+1,pos,DecodedOrder::yzx_x_fastest,1,palette,3,common.data(),common.size()));
    const uint32_t unknown[]={19,42,999};
    assert(!adapter.put_section(neutral,session,pos,DecodedOrder::yzx_x_fastest,1,unknown,3,common.data(),common.size()));
    assert(neutral.bytes()==before&&neutral.block(-13,5,39)==5);
    assert(!adapter.update(neutral,session,-13,5,39,19,1));
    assert(!adapter.update(neutral,session,-13,5,39,999,0));
    assert(adapter.update(neutral,session,-13,5,39,19,0)&&neutral.block(-13,5,39)==0);
    adapter.clear();
    assert(!adapter.update(neutral,session,-13,5,39,77,0));
    assert(!adapter.configure(bedrock_research_protocol,session,ids,3));
    assert(adapter.configure(bedrock_research_protocol,session+1,ids,3));
    assert(!adapter.update(neutral,session,-13,5,39,77,0));
    std::cout<<"offline decoded palette -> shared World -> exact mesh parity "<<a.vertices.size()<<" vertices PASS\n";
}
