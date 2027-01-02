#include "native_gameplay_binding.hpp"
#include "native_static_content.hpp"
#include "native_fixture_module.hpp"
#include "legacy_recipe_wire_767.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <fstream>
using namespace mc;
namespace {
bool event(void* p,const GameplayEvent& e){static_cast<std::vector<GameplayEvent>*>(p)->push_back(e);return true;}
void put(std::vector<uint8_t>& b,uint32_t v){do{b.push_back(uint8_t(v&127)|(v>127?128:0));v>>=7;}while(v);}
void text(std::vector<uint8_t>& b,std::string_view s){put(b,s.size());b.insert(b.end(),s.begin(),s.end());}
bool read_var(const std::vector<uint8_t>& b,size_t& pos,uint32_t& v){v=0;for(unsigned i=0;i<5;++i){if(pos>=b.size())return false;auto c=b[pos++];if(i==4&&(c&0xf8))return false;v|=uint32_t(c&127)<<(7*i);if(!(c&128))return !i||(c&127);}return false;}
bool read_slot(void*,const std::vector<uint8_t>& b,size_t& pos,ItemStack& out){uint32_t n=0,id=0,a=0,r=0;if(!read_var(b,pos,n)||!n||!read_var(b,pos,id)||!id||!read_var(b,pos,a)||!read_var(b,pos,r)||a||r)return false;out={id,int32_t(n),true};return true;}
bool serializer(void*,uint32_t raw,std::string& out){if(raw!=1)return false;out="minecraft:crafting_shapeless";return true;}
void item(std::vector<uint8_t>& b,uint32_t id,uint32_t count=1){put(b,count);put(b,id);put(b,0);put(b,0);}
}
int main(int argc,char** argv){
    assert(argc==2||argc==3); // exact private authorized runtime witness, never embedded
    NativeCompatibilityIdentity id{"1.21.1","0.15.11","0.116.19+1.21.1",767,{
        {"fabric-api","0.116.19+1.21.1",2453994,"4f99f687dd94ef664b6c43f7ad038f1cf861e8cf","f63299c1af20f56938b34cfdd800dceb867906cd02c4c9ff05181c5f2bf4b4511febe4e0ff47541ed22684db560974b4de93952c11cc5ea77165a7c614f26b82"},
        {"voxel_fixture","1.0.0",18907,"fbc15a5e6175467a0b88e4e20ce5cc21f58ad850","19f992f242df15a585242641a04de7e516f34110df64a0d08fc09e7e012d1bcfa3e8717afa47e5b3a36a1be0e458d92d5e69429c882543563824d01dab4fef42"}}};
    const std::string source="333e9701686c6da651c8182adbabc455ea08b54476dcd7cd74640085d596d526";
    NativeGameplayFacts f;
    assert(f.load_verified_file(argv[1],id,source,2280793,"ba262204cf6f3f2207f75ee136839131e1d472af","030202e7d11b6ae4c9e9a543a68087452afbada95810b5e561ebf63b57e024d1cd80aaad28480a298a1308f5b510820534c01cbaa25e83e74aac2aaa87376814"));
    assert(f.format()==4&&f.registry_count()==78&&f.state_count()==26690&&f.receipt_verified());
    std::array<uint8_t,32> order_digest{};assert(f.blockstate_order_digest(order_digest));std::string hex;const char* digits="0123456789abcdef";for(auto b:order_digest){hex+=digits[b>>4];hex+=digits[b&15];}
    assert(hex=="0abdf82a435f240266851080bd73bc58bd1deab4ab79e8a737e03ea3626ec2fe");
    std::cout<<"Exact complete actual StateManager order SHA256 "<<hex<<" PASS\n";
    if(argc==3){
        std::ifstream tags(argv[2]);assert(tags);
        std::map<std::string,NativeFactTagTable> observed;std::string reg,tag;uint32_t count=0;size_t rows=0,members=0;
        while(tags>>reg>>tag>>count){
            assert(++rows<=720&&count<=65536);
            auto& table=observed[reg];assert(!table.count(tag));auto& out=table[tag];
            for(uint32_t i=0;i<count;++i){std::string name;uint32_t local=0;assert(tags>>name&&f.entry(reg,name,local));out.push_back(local);}
            members+=count;
        }
        assert(tags.eof()&&rows==720&&members==7036);
        assert(observed["minecraft:block"].size()==301&&observed["minecraft:item"].size()==419);
        assert(f.matches_tags("minecraft:block",observed["minecraft:block"])&&f.matches_tags("minecraft:item",observed["minecraft:item"]));
        auto wrong=observed["minecraft:block"];wrong.erase(wrong.begin());assert(!f.matches_tags("minecraft:block",wrong));
        std::cout<<"Exact independently mapped all 720 actual runtime tags / "<<members<<" membership refs PASS\n";
    }
    uint32_t panel=0,token=0,stone_pick=0,wood_pick=0,redstone=0;
    assert(f.entry("minecraft:block","voxel_fixture:signal_panel",panel));
    assert(f.entry("minecraft:item","voxel_fixture:signal_panel",panel)); // same reserved rank in separate namespace
    assert(f.entry("minecraft:item","voxel_fixture:signal_token",token));
    assert(f.entry("minecraft:item","minecraft:stone_pickaxe",stone_pick)&&f.entry("minecraft:item","minecraft:wooden_pickaxe",wood_pick));
    assert(f.entry("minecraft:item","minecraft:redstone",redstone));
    assert(f.item(token)->max_stack==16&&f.item_interaction(token)==0);
    std::vector<uint32_t> states;assert(f.ordered_states("minecraft:block","voxel_fixture:signal_panel",states)&&states.size()==6);
    const char* canonical[6]={"type=top,waterlogged=true","type=top,waterlogged=false","type=bottom,waterlogged=true","type=bottom,waterlogged=false","type=double,waterlogged=true","type=double,waterlogged=false"};
    for(size_t i=0;i<6;++i){
        std::string p;assert(f.canonical_properties(states[i],p)&&p==canonical[i]);
        auto* shape=f.shape(states[i],false);assert(shape&&shape->size()==1);
        assert((*shape)[0].min_y==(i<2?.5:0)&&(*shape)[0].max_y==(i>=2&&i<4?.5:1));
        auto env=f.environment(states[i]);assert(env&&env->interaction==0);
        const auto c=f.classify(states[i],true);
        assert(c.loaded&&c.selectable&&c.solid&&c.fluid_metadata_known&&std::abs(c.water_height-((i%2)?0.f:8.f/9))<1e-5);
    }
    uint32_t block_panel=0;assert(f.entry("minecraft:block","voxel_fixture:signal_panel",block_panel)&&f.block(block_panel)->default_state==states[3]);
    assert(f.tag_contains("minecraft:block","minecraft:mineable/pickaxe",block_panel)==1);
    assert(f.tag_contains("minecraft:block","minecraft:needs_stone_tool",block_panel)==1);
    const auto* wood=f.mining(states[3],wood_pick);const auto* stone=f.mining(states[3],stone_pick);assert(wood&&stone&&wood->speed==2&&!wood->correct_tool&&stone->speed==4&&stone->correct_tool);
    MovementTuning t;t.mining_known=true;
    assert(f.mining_ticks(states[3],ItemStack{stone_pick,1,true},false,t,true,false)==12);
    assert(f.mining_ticks(states[3],ItemStack{wood_pick,1,true},false,t,true,false)==75);
    std::array<ItemStack,4> grid{},remainder{};grid[3]={redstone,1,true};assert(f.craft_grid_callback(&f,grid,{token,1,true},remainder)&&!remainder[3].count);
    assert(!f.craft_grid_callback(&f,grid,{token,2,true},remainder));
    // Neutral wire-format projection of the independently observed actual
    // reference recipe definition. Full genuine server codec witness is
    // separate and pending Agent5 next fixture version.
    std::vector<uint8_t> recipe;put(recipe,1);text(recipe,"voxel_fixture:signal_token");put(recipe,1);text(recipe,"");put(recipe,0);put(recipe,1);put(recipe,1);item(recipe,redstone);item(recipe,token);
    LegacyRecipeCatalog767 observed_recipes;assert(observed_recipes.decode(recipe,read_slot,serializer,nullptr));
    auto* observed=observed_recipes.find("voxel_fixture:signal_token");assert(observed&&observed->exact&&f.matches_crafting_definition(observed->fact));
    auto wrong_recipe=observed->fact;wrong_recipe.amount=2;assert(!f.matches_crafting_definition(wrong_recipe));
    std::vector<std::string> proof{"voxel_fixture:signal_token"},no_proof;assert(f.craft_grid_projection(grid,{token,1,true},remainder,&proof)&&!f.craft_grid_projection(grid,{token,1,true},remainder,&no_proof));
    NativeStaticContentContract c{"voxel_fixture","voxel_fixture",{{"voxel_fixture:signal_panel",6,0}},{{"voxel_fixture:signal_panel",64,0,2},{"voxel_fixture:signal_token",16,0,0}},{"voxel_fixture:signal_token"}};
    NativeStaticContentModule module;assert(module.prepare(c,f,id,source));
#ifdef VOXELLINK_PRIVATE_FABRIC_FIXTURE
    NativeCompatibilityIdentity reviewed;std::string reviewed_source;NativeStaticContentModule factory_module;NativeModuleDescriptor factory_descriptor;
    assert(native_reference_fixture_identity(reviewed,reviewed_source)&&reviewed==id&&reviewed_source==source);
    assert(native_reference_fixture_endpoint("127.0.0.1",25589)&&!native_reference_fixture_endpoint("127.0.0.1",25581)&&!native_reference_fixture_endpoint("example.invalid",25589));
    assert(prepare_native_reference_fixture(f,factory_module,factory_descriptor)&&factory_descriptor.implemented==(native_gameplay_facts|native_behavior)&&factory_descriptor.qualified==factory_descriptor.implemented);
#else
    assert(!native_reference_fixture_endpoint("127.0.0.1",25589));
#endif
    NativeModuleRegistry registry;assert(registry.add_compiled({"voxel_fixture",id,native_gameplay_facts|native_behavior,native_gameplay_facts|native_behavior},module.hooks()));
    NativeFabricProfile profile{true,"1.21.1","0.15.11","0.116.19+1.21.1",{"voxel_fixture"}};
    assert(registry.configure(profile,id,1,16)&&registry.enter_world(1,0,16)&&module.ready(1,0));
    // Actual reference-derived static collision and ordinary use through
    // production gameplay/world domain; a neutral local host event sink,
    // NOT a server receipt or an emulator multiplayer qualification.
    uint32_t air_block=0;assert(f.entry("minecraft:block","minecraft:air",air_block));auto air=f.block(air_block)->default_state;
    World world;std::vector<uint32_t> voxels(SECTION_VOLUME,air);voxels[section_index(1,2,4)]=states[3];assert(world.put_section({0,0,0},voxels.data()));
    NativeGameplayBinding bind;assert(bind.activate(f,world,id,source,{1,0,true,true,false,false},registry));assert(bind.observe_recipes(1,0,observed_recipes)==1);
    Gameplay game;GameplayControls controls;std::vector<GameplayEvent> emitted;game.set_emitter(event,&emitted);assert(game.spawn({1.5,.65,1.5},0,2));assert(bind.bind(game,controls,1,0));
    auto aim=game.target(bind.query());assert(aim.hit&&aim.state==states[3]&&aim.block.z==4);
    assert(module.request_use(game,bind.query(),0,1,0)&&emitted.back().kind==EventKind::use_block&&emitted.back().hit.state==states[3]);
    assert(world.block(1,2,4)==states[3]); // no fake local mutation
    registry.disconnect();bind.retire();assert(!module.request_use(game,bind.query(),0,1,0));
    std::cout<<"ACTUAL Fabric runtime 1.21.1 facts: "<<f.state_count()<<" ordered states, "<<f.registry_count()<<" registries, retained estimate "<<f.estimated_resident_bytes()<<" bytes; native slab geometry/fluid/tool/recipe/module callbacks host PASS\n";
}
