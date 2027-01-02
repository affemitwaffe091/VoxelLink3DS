#include "legacy_recipe_wire_767.hpp"
#include "native_fixture_module.hpp"
#include "native_gameplay_binding.hpp"
#include "native_block_observation.hpp"
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
using namespace mc;
namespace {
struct Wire {
    NativeGameplayFacts* facts=nullptr;
    std::map<uint32_t,std::string> items,serializers;
    NativeFactTagTable block_tags,item_tags;
    static bool var(const std::vector<uint8_t>& b,size_t& pos,uint32_t& v){
        v=0;for(unsigned i=0;i<5;++i){if(pos>=b.size())return false;auto c=b[pos++];if(i==4&&(c&0xf8))return false;v|=uint32_t(c&127)<<(7*i);if(!(c&128))return !i||(c&127);}return false;
    }
    // Actual official1.21.1 packet witness contains default item stacks only.
    // Refuse component-bearing slots rather than inventing a codec. Agent3
    // independently integrates the ordinary full production slot decoder.
    static bool slot(void* p,const std::vector<uint8_t>& bytes,size_t& pos,ItemStack& out){
        auto& self=*static_cast<Wire*>(p);uint32_t count=0,raw=0,added=0,removed=0,local=0;
        if(!var(bytes,pos,count)||!count||count>99||!var(bytes,pos,raw)||!var(bytes,pos,added)||!var(bytes,pos,removed)||added||removed)return false;
        auto found=self.items.find(raw);if(found==self.items.end()||!self.facts->entry("minecraft:item",found->second,local))return false;
        out={local,int32_t(count),true};return true;
    }
    static bool serializer(void* p,uint32_t raw,std::string& out){auto& rows=static_cast<Wire*>(p)->serializers;auto i=rows.find(raw);if(i==rows.end())return false;out=i->second;return true;}
    bool load(const char* path){
        std::ifstream in(path);std::string reg,name,kind;size_t lines=0,members=0;uint32_t value=0;
        while(in>>kind>>reg>>value>>name){
            ++lines;
            if(kind=="entry"){auto& rows=reg=="minecraft:item"?items:serializers;if(!rows.emplace(value,name).second)return false;}
            else if(kind=="tag"){
                auto& table=reg=="minecraft:block"?block_tags:item_tags;if(table.count(name))return false;auto& ids=table[name];
                for(uint32_t i=0;i<value;++i){std::string member;uint32_t id=0;if(!(in>>member)||!facts->entry(reg,member,id))return false;ids.push_back(id);}members+=value;
            }else return false;
        }
        return in.eof()&&items.size()==1336&&serializers.size()==23&&block_tags.size()==301&&item_tags.size()==419&&members==7037&&lines==2079;
    }
};
bool emitted(void* p,const GameplayEvent& e){static_cast<std::vector<GameplayEvent>*>(p)->push_back(e);return true;}
std::string hex(const std::array<uint8_t,32>& b){std::string o;const char* h="0123456789abcdef";for(auto v:b){o+=h[v>>4];o+=h[v&15];}return o;}
}
int main(int argc,char** argv){
    assert(argc==4);
    NativeCompatibilityIdentity id;std::string source;
    assert(native_reference_fixture_identity(NativeFixtureRevision::identity_handshake,id,source));
    assert(id.artifacts.size()==2&&id.artifacts[1].version=="1.1.0"&&id.artifacts[1].size==42346&&source=="a1a8a7c79070db4f96a3798320f0afc137fbc66ce5f9fd1f0b3b7e36059ecc60");
    assert(native_reference_fixture_endpoint(NativeFixtureRevision::identity_handshake,"127.0.0.1",25590)&&!native_reference_fixture_endpoint(NativeFixtureRevision::identity_handshake,"127.0.0.1",25589));
    NativeGameplayFacts facts;
    assert(facts.load_verified_file(argv[1],id,source,2282784,"6231baaea3349d000ea48a436c3da9c752221937","911d7eeb06bca7504930871b625dcd54a6de1417055411ed8e9bf8ec2bdb0759df587f64e6e9d94d769d14fc02591446eec981a4e63a9a1dc064e1b7c3ca742e",8*1024*1024));
    assert(facts.state_count()==26698&&facts.registry_count()==78);
    std::array<uint8_t,32> order{};assert(facts.blockstate_order_digest(order)&&hex(order)=="3a58d40f5a3554630173a751ef76e7dbdc9b65d4c8734f31394c65fd290a162a");
    Wire wire;wire.facts=&facts;assert(wire.load(argv[3]));
    assert(facts.matches_tags("minecraft:block",wire.block_tags)&&facts.matches_tags("minecraft:item",wire.item_tags));
    std::ifstream input(argv[2],std::ios::binary|std::ios::ate);assert(input&&input.tellg()==108361);std::vector<uint8_t> bytes(108361);input.seekg(0);assert(input.read(reinterpret_cast<char*>(bytes.data()),bytes.size()));
    LegacyRecipeCatalog767 catalog;
    if(!catalog.decode(bytes,Wire::slot,Wire::serializer,&wire)){std::cerr<<"actual codec failed "<<int(catalog.error())<<" "<<catalog.refused_serializer()<<"\n";return 1;}
    assert(catalog.valid()&&catalog.rows().size()==1292);
    size_t standard=0,match=0;
    for(auto& r:catalog.rows())if(r.fact.kind<2){++standard;if(r.exact&&facts.matches_crafting_definition(r.fact))++match;else std::cerr<<"recipe mismatch "<<r.fact.id<<"\n";}
    assert(standard==889&&match==889);
    assert(catalog.find("voxel_fixture:signal_token")&&catalog.find("voxel_fixture:signal_switch")&&facts.matches_crafting_definition(catalog.find("voxel_fixture:signal_switch")->fact));
    NativeStaticContentModule module;NativeModuleDescriptor descriptor;assert(prepare_native_reference_fixture(facts,module,descriptor));
    NativeModuleRegistry modules;assert(modules.add_compiled(descriptor,module.hooks()));
    NativeFabricProfile profile{true,"1.21.1","0.15.11","0.116.19+1.21.1",{"voxel_fixture"}};assert(modules.configure(profile,id,2,16)&&modules.enter_world(2,0,16));
    uint32_t switch_block=0,switch_item=0,panel_item=0,redstone=0,stone_pick=0,air_block=0;
    assert(facts.entry("minecraft:block","voxel_fixture:signal_switch",switch_block)&&facts.entry("minecraft:item","voxel_fixture:signal_switch",switch_item)&&facts.entry("minecraft:item","voxel_fixture:signal_panel",panel_item)&&facts.entry("minecraft:item","minecraft:redstone",redstone)&&facts.entry("minecraft:item","minecraft:stone_pickaxe",stone_pick)&&facts.entry("minecraft:block","minecraft:air",air_block));
    std::vector<uint32_t> states;assert(facts.ordered_states("minecraft:block","voxel_fixture:signal_switch",states)&&states.size()==8);
    auto off=facts.block(switch_block)->default_state;assert(off==states[1]);std::string properties;assert(facts.canonical_properties(off,properties)&&properties=="facing=north,powered=false");
    const auto* shape=facts.shape(off,false);assert(shape&&shape->size()==1&&(*shape)[0].min_y==.125&&(*shape)[0].max_z==.25&&facts.block_interaction(off)==1);
    assert(module.custom_mining(off,2,0)&&!module.custom_mining(off,2,1));
    MovementTuning t;t.mining_known=true;
    assert(!facts.mining_ticks(off,{},true,t,true,false));assert(facts.mining_ticks(off,{},true,t,true,false,true)==30);
    assert(facts.mining_ticks(off,{stone_pick,1,true},false,t,true,false,true)==8);
    World world;std::vector<uint32_t> voxels(SECTION_VOLUME,facts.block(air_block)->default_state);voxels[section_index(1,2,4)]=off;assert(world.put_section({0,0,0},voxels.data()));
    NativeGameplayBinding binding;assert(binding.activate(facts,world,id,source,{2,0,true,true,false,false},modules)&&binding.observe_tags(2,0,wire.block_tags,wire.item_tags)&&binding.observe_recipes(2,0,catalog)==889);
    assert(binding.set_custom_mining_policy(NativeStaticContentModule::custom_mining_callback,&module,2,0));
    std::array<ItemStack,4> grid{},remainder{};grid[0]={panel_item,1,true};grid[1]={redstone,1,true};std::vector<std::string> proof{"voxel_fixture:signal_switch"};
    assert(facts.craft_grid_projection(grid,{switch_item,1,true},remainder,&proof));
    Gameplay game;GameplayControls control;std::vector<GameplayEvent> events;game.set_emitter(emitted,&events);assert(game.spawn({1.5,.65,1.5})&&binding.bind(game,control,2,0));
    auto aim=game.target(binding.query());assert(aim.hit&&aim.state==off&&aim.block.z==4);
    assert(module.request_use(game,binding.query(),0,2,0)&&events.back().kind==EventKind::use_block&&world.block(1,2,4)==off);
    modules.leave_world();assert(!binding.active(2,0)&&!module.custom_mining(off,2,0)&&!module.request_use(game,binding.query(),0,2,0));
    // Neutral typed-payload cache regression only; actual fixture1.1 does not
    // implement the proposed future meter channel. Do not mark the ordinary
    // descriptor as network-qualified merely for this host-only test.
    NativeModuleRegistry neutral;NativeModuleHooks hooks{};hooks.configure=[](void*,const NativeModuleContext&){return true;};hooks.disconnect=[](void*,const NativeModuleContext&){};
    auto simulated=descriptor;simulated.implemented|=native_network;simulated.qualified|=native_network;
    assert(neutral.add_compiled(simulated,hooks)&&neutral.configure(profile,id,3,8)&&neutral.enter_world(3,0,8));
    NativeBlockPropertyCache cache;assert(cache.add_compiled("voxel_fixture","voxel_fixture:signal_switch","powered")&&cache.activate(facts,id,source,neutral,3,0));
    NativePropertyObservation packet{};BlockPos pos{1,2,4};
    assert(!cache.observe("voxel_fixture","voxel_fixture:signal_switch","powered",pos,"invalid",3,0));
    assert(cache.observe("voxel_fixture","voxel_fixture:signal_switch","powered",pos,"true",3,0));
    assert(cache.read(world,"voxel_fixture","voxel_fixture:signal_switch","powered",pos,3,0,packet)==NativePropertyReceipt::pending&&world.block(1,2,4)==off);
    assert(world.set_block(1,2,4,states[0])); // neutral simulated actual world update
    assert(cache.read(world,"voxel_fixture","voxel_fixture:signal_switch","powered",pos,3,0,packet)==NativePropertyReceipt::confirmed&&packet.value=="true");
    assert(neutral.enter_world(3,1,8)&&cache.advance_world(3,1)&&cache.read(world,"voxel_fixture","voxel_fixture:signal_switch","powered",pos,3,0,packet)==NativePropertyReceipt::missing);
    neutral.disconnect();assert(!cache.observe("voxel_fixture","voxel_fixture:signal_switch","powered",pos,"false",3,1));
    std::cout<<"ACTUAL official Fabric1.1.0 767 recipe packet "<<catalog.rows().size()<<"/1292 parsed, "<<match<<"/889 exact crafting definitions matched (including custom switch and token). Actual eight ordered switch states and compiled server-authoritative use/mining policy host PASS; no actual player interaction claim. Native facts retained "<<facts.estimated_resident_bytes()<<" bytes\n";
}
