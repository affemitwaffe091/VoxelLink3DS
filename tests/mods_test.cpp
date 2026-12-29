#include "mods.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace mc;
static unsigned calls;
static bool consume(void* p,ModPhase phase,const uint8_t* d,size_t n) {
    assert(p==&calls && phase==ModPhase::play);
    if(n!=2 || d[0]!=7 || d[1]!=9)return false;
    ++calls;
    return true;
}
static void catalog_test() {
    ModAssetCatalog cat;
    std::istringstream s(
        "VLM1\n"
        "texture sample:block/basic assets/sample/textures/block/basic.png 16 16\n"
        "texture sample:block/other assets/sample/textures/block/other.png 32 32\n"
        "model sample:block/parent -\n"
        "bind sample:block/parent all #side\n"
        "bind sample:block/parent side sample:block/basic\n"
        "model sample:block/child sample:block/parent\n"
        "bind sample:block/child side sample:block/other\n"
        "state sample:lamp lit=true sample:block/child\n"
        "state sample:plain - sample:block/parent\n"
        "match sample:partial lit=true sample:block/child\n"
        "match sample:partial lit=false -\n"
        "match sample:conflict lit=true sample:block/child\n"
        "match sample:conflict facing=north sample:block/parent\n"
        "match sample:blocked lit=true sample:block/child\n"
        "match sample:blocked facing=north -\n"
        "model sample:alias -\n"
        "bind sample:alias a #b\n"
        "bind sample:alias b #a\n"
        "model sample:p1 sample:p2\n"
        "model sample:p2 sample:p1\n"
        "END\n");
    assert(cat.load(s) && cat.texture_count()==2 && cat.model_count()==5);
    assert(cat.resolve_texture("sample:block/child","all")->width==32);
    assert(cat.resolve_texture("sample:block/parent","all")->width==16);
    assert(*cat.block_model_id("sample:lamp","lit=true")=="sample:block/child");
    assert(*cat.block_model_id("sample:plain","anything=x")=="sample:block/parent");
    assert(!cat.block_model_id("sample:lamp","lit=false"));
    assert(!cat.block_model_id("sample:lamp","facing=north,lit=true")); // legacy exact
    assert(*cat.block_model_id("sample:partial","facing=south,lit=true")=="sample:block/child");
    assert(!cat.block_model_id("sample:partial","facing=south,lit=false"));
    assert(!cat.block_model_id("sample:partial","lit=trueish"));
    assert(!cat.block_model_id("sample:conflict","facing=north,lit=true"));
    assert(!cat.block_model_id("sample:blocked","facing=north,lit=true"));
    assert(!cat.resolve_texture("sample:alias","a"));
    assert(!cat.resolve_texture("sample:p1","a"));
    assert(!cat.resolve_texture("sample:unknown","a"));
    assert(!cat.block_model_id("sample:plain","z=a,a=b"));
    for(const std::string bad:{
        "VLM1\ntexture sample:foo ../foo 16 16\nEND\n",
        "VLM1\ntexture sample:foo assets/sample/textures/foo.png 9999 1\nEND\n",
        "VLM1\nmodel sample:a -\nbind sample:a k foo\nEND\n",
        "VLM1\nmodel sample:a -\nmodel sample:a -\nEND\n",
        "VLM1\nstate sample:foo z=x,a=x sample:model\nEND\n",
        "VLM1\nstate sample:foo a=x sample:model\nmatch sample:foo b=y -\nEND\n",
        "VLM1\nmatch sample:foo a=x -\nmatch sample:foo a=x sample:model\nEND\n",
        "VLM1\nEND\ntrailing\n",
        "VLM1\nmodel sample:a -\n"
    }) {
        std::istringstream malformed(bad);
        assert(!cat.load(malformed)&&cat.texture_count()==2);
    }
    std::istringstream huge("VLM1\n"+std::string(641,'a')+"\nEND\n");
    assert(!cat.load(huge));
}
static void registry_test() {
    assert(valid_mod_id("test-mod:block/fine.name"));
    for(auto invalid:{"test",":b","a:","a:b//c","a:/x","a:x/../y","a:.","..:x","a:b\\c","a:b:c","UP:v"})
        assert(!valid_mod_id(invalid));
    ModRegistry r;
    std::vector<ModEntry> first={{10,"demo:stone"},{1,"minecraft:air"},{100,"demo:moss"}};
    assert(r.replace("minecraft:block",first));
    assert(r.find_id("minecraft:block",10)->name=="demo:stone");
    assert(r.find_name("minecraft:block","demo:moss")->id==100);
    assert(!r.find_id("minecraft:block",2) && !r.find_id("demo:items",10));
    auto generation=r.generation();
    assert(!r.replace("minecraft:block",{{0,"a:b"},{0,"a:c"}}));
    assert(!r.replace("minecraft:block",{{0,"a:b"},{1,"a:b"}}));
    assert(!r.replace("minecraft:block",{{0x80000000,"a:b"}}));
    assert(r.generation()==generation && r.entry_count()==3 && r.find_id("minecraft:block",10));
    assert(r.replace("minecraft:block",{{2,"demo:new"}}) && !r.find_id("minecraft:block",10));
    assert(r.replace("minecraft:item",{{0,"demo:cup"}}));
    assert(r.entry_count()==2);
    assert(r.replace_ordered("minecraft:item",{"minecraft:air","demo:cup","demo:bowl"}));
    assert(r.find_id("minecraft:item",2)->name=="demo:bowl");
    assert(!r.replace_ordered("minecraft:item",{"demo:cup","demo:cup"}));
    assert(r.find_id("minecraft:item",2)->name=="demo:bowl");
    r.clear();
    assert(r.entry_count()==0 && !r.find_id("minecraft:block",2));
    std::vector<ModEntry> excessive(mod_max_registry_entries+1);
    assert(!r.replace("minecraft:block",excessive));
}
static void channel_test() {
    ChannelRegistry c;
    ChannelSpec spec{"demo:effect","v.3",2,4,true,consume,&calls};
    assert(c.add(spec) && !c.add(spec));
    assert(!c.add(ChannelSpec{"demo:bad","x",4,4,false,consume,&calls}));
    const uint8_t a[]={7,9};
    assert(c.dispatch("demo:effect",ModPhase::play,a,2)==ModDispatch::unsupported);
    assert(c.negotiate({{"demo:effect","v.2",2,true}})==ModNegotiation::incompatible);
    assert(c.negotiate({{"demo:effect","v.3",2,true},{"demo:unknown","1",2,true}})==ModNegotiation::incompatible);
    assert(c.active().empty());
    assert(c.negotiate({{"demo:effect","v.3",2,true},{"demo:unknown","1",1,false}})==ModNegotiation::accepted);
    assert(c.active().size()==1);
    assert(c.dispatch("demo:effect",ModPhase::configuration,a,2)==ModDispatch::unsupported);
    assert(c.dispatch("demo:unknown",ModPhase::play,a,2)==ModDispatch::unsupported);
    assert(c.dispatch("demo:effect",ModPhase::play,a,5)==ModDispatch::rejected);
    assert(c.dispatch("demo:effect",ModPhase::play,nullptr,2)==ModDispatch::rejected);
    const uint8_t b[]={7,1};
    assert(c.dispatch("demo:effect",ModPhase::play,b,2)==ModDispatch::rejected);
    assert(c.dispatch("demo:effect",ModPhase::play,a,2)==ModDispatch::handled && calls==1);
    assert(c.negotiate({{"demo:effect","v.3",2,true},{"demo:effect","v.3",2,false}})==ModNegotiation::malformed);
    assert(c.active().empty() && c.negotiate({})==ModNegotiation::incompatible);
}
int main(int argc,char** argv) {
    registry_test();
    channel_test();
    catalog_test();
    if(argc>1) {
        ModAssetCatalog cat;
        std::ifstream in(argv[1]);
        assert(cat.load(in));
        auto id=cat.block_model_id("demo:lamp","facing=north,lit=true");
        assert(id && *id=="demo:block/child");
        auto texture=cat.resolve_texture(*id,"all");
        assert(texture && texture->path=="assets/demo/textures/block/test.png" &&
            texture->width==1 && texture->height==1);
        assert(!cat.block_model_id("demo:lamp","facing=south,lit=true"));
        std::cout<<"asset catalog fixture roundtrip PASS\n";
    }
    std::cout<<"registry, channel, asset tests PASS\n";
}
