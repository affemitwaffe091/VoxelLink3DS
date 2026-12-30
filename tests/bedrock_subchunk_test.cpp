#include "bedrock_subchunk.hpp"
#include "mesh.hpp"
#include <cassert>
#include <iostream>
using namespace mc;
static void zig(std::vector<uint8_t>& v,uint32_t x){
    x=(x<<1)^(0u-(x>>31));
    while(x>=128){v.push_back(uint8_t(x&127)|128);x>>=7;}
    v.push_back(uint8_t(x));
}
static std::vector<uint8_t> fixture(unsigned bits,uint32_t runtime){
    std::vector<uint8_t> v={9,1,255,uint8_t(bits*2+1)};
    if(!bits){zig(v,runtime);return v;}
    unsigned lanes=32/bits;
    for(unsigned start=0;start<4096;start+=lanes){
        uint32_t word=0;
        for(unsigned j=0;j<lanes&&start+j<4096;++j)if((start+j)%17==7)word|=1u<<(j*bits);
        for(int k=0;k<4;++k)v.push_back(uint8_t(word>>(8*k)));
    }
    zig(v,2);zig(v,19);zig(v,runtime);return v;
}
int main(){
    constexpr uint32_t runtime=0xfedcba98u;
    BedrockWorldAdapter map;
    BedrockStateMap states[]={{19,0},{runtime,5}};
    assert(map.configure(bedrock_research_protocol,4,states,2));
    World w,ref;
    SectionPos pos{-1,-1,2};
    for(unsigned bits:{0,1,2,3,4,5,6,8,16}){
        auto v=fixture(bits,runtime);
        BedrockDecodedSubchunk out;
        assert(decode_bedrock_subchunk_v9(v.data(),v.size(),-1,out));
        assert(out.palette.back()==runtime&&out.indices.size()==4096);
        for(unsigned i=0;i<4096;++i)assert(out.indices[i]==(bits&&i%17==7?1:0));
        assert(apply_bedrock_subchunk_v9(w,map,4,pos,v.data(),v.size()));
        std::vector<BlockState> canonical(4096);
        for(unsigned x=0;x<16;++x)for(unsigned z=0;z<16;++z)for(unsigned y=0;y<16;++y)
            canonical[section_index(x,y,z)]=(!bits||((x*16+z)*16+y)%17==7)?5:0;
        assert(ref.put_section(pos,canonical.data()));
        for(unsigned i=0;i<4096;++i)assert(w.section(pos)->at(i)==ref.section(pos)->at(i));
        auto before=w.bytes();
        for(size_t cut:{size_t(0),size_t(1),size_t(3),v.size()-1}){
            assert(!apply_bedrock_subchunk_v9(w,map,4,pos,v.data(),cut));
            assert(w.bytes()==before);
        }
        v.push_back(0);assert(!decode_bedrock_subchunk_v9(v.data(),v.size(),-1,out));
        assert(out.palette.back()==runtime);
    }
    auto v=fixture(3,runtime);v[1]=2;
    assert(!apply_bedrock_subchunk_v9(w,map,4,pos,v.data(),v.size()));
    v=fixture(3,runtime);v[3]&=254;
    assert(!apply_bedrock_subchunk_v9(w,map,4,pos,v.data(),v.size()));
    v=fixture(3,runtime);v[4]=7;
    assert(!apply_bedrock_subchunk_v9(w,map,4,pos,v.data(),v.size()));
    v=fixture(0,777);
    assert(!apply_bedrock_subchunk_v9(w,map,4,pos,v.data(),v.size()));
    v=fixture(0,runtime);
    assert(!apply_bedrock_subchunk_v9(w,map,3,pos,v.data(),v.size()));
    assert(!apply_bedrock_subchunk_v9(w,map,4,{pos.x,0,pos.z},v.data(),v.size()));
    const uint8_t malformed[]={9,1,255,1,0x80,0x80,0x80,0x80,0x10};
    BedrockDecodedSubchunk out;
    assert(!decode_bedrock_subchunk_v9(malformed,sizeof(malformed),-1,out));
    const auto a=build_section_mesh(w,pos),b=build_section_mesh(ref,pos);
    assert(a.complete&&a.vertices.size()==b.vertices.size()&&a.faces==b.faces);
    for(size_t i=0;i<a.vertices.size();++i){
        auto x=a.vertices[i],y=b.vertices[i];
        assert(x.x==y.x&&x.y==y.y&&x.z==y.z&&x.r==y.r&&x.g==y.g&&x.b==y.b&&x.a==y.a);
    }
    std::cout<<"generated isolated v9 payload 9 palette widths -> exact shared World/mesh "<<a.vertices.size()<<" vertices PASS\n";
}
