#include "biome_tints.hpp"
#include <cassert>
#include <fstream>
#include <sstream>
#include <iostream>
using namespace mc;
int main(int argc,char** argv){
    BiomeTintTable table;
    std::istringstream input("VBT1 779\ndemo:forest 112233 445566 778899 aabbcc ddee00\ndemo:other - 010203 - - -\nEND\n");
    assert(table.load(input,779)&&table.names()==2);
    ModRegistry registry;
    assert(registry.replace_ordered("minecraft:worldgen/biome",{"demo:unknown","demo:other","demo:forest"}));
    assert(!table.bind(registry,false)&&table.bindings()==0);
    assert(table.bind(registry,true)&&table.bindings()==2&&table.generation()==registry.generation());
    BiomeRGB c{};assert(table.color(2,BiomeTintKind::grass,c)&&c==BiomeRGB({0x11,0x22,0x33}));
    assert(table.color(2,BiomeTintKind::water,c)&&c==BiomeRGB({0x44,0x55,0x66}));
    assert(!table.color(1,BiomeTintKind::grass,c)&&!table.color(0,BiomeTintKind::water,c));
    WorldLighting lighting;SectionBiomes samples;std::vector<uint32_t> values(biome_cells,1);values[section_index(8,4,12)]=2;assert(samples.assign(values.data(),values.size()));bool changed=false;
    assert(lighting.set_biomes({-1,-1,2},samples,changed));
    auto snap=lighting.snapshot({-1,-1,2});assert(snap.has_biomes&&!snap.valid());
    assert(table.color(snap,8,4,12,BiomeTintKind::foliage,c)&&c==BiomeRGB({0x77,0x88,0x99}));
    assert(!table.color(snap,9,4,12,BiomeTintKind::foliage,c)); // adjacent cell, same old quart
    assert(!table.color(snap,16,4,12,BiomeTintKind::foliage,c));
    for(auto raw:{"VBT1 778\nEND\n","VBT1 779\ndemo:a ffffff - - -\nEND\n","VBT1 779\ndemo:a 123xyz - - - -\nEND\n",
                  "VBT1 779\ndemo:a - - - - -\ndemo:a - - - - -\nEND\n","VBT1 779\nEND\nextra"}){
        std::istringstream bad(raw);assert(!table.load(bad,779)&&table.bindings()==2);
    }
    auto old_env=table.environment(lighting,-8,-12,44);
    assert(old_env.known_sky&&!old_env.known_fog&&!old_env.known_water_fog);
    std::istringstream v2("VBT2 779\ndemo:forest 112233 445566 778899 aabbcc ddee00 121212 343434\nEND\n");
    assert(table.load(v2,779)&&table.bind(registry,true));
    auto env=table.environment(lighting,-8,-12,44);
    assert(env.known_sky&&env.known_fog&&env.known_water_fog&&env.sky==BiomeRGB({0xdd,0xee,0})&&env.fog==BiomeRGB({0x12,0x12,0x12}));
    assert(!table.environment(lighting,-8,-12,45+16).known_sky);
    assert(!table.environment(lighting,INT32_MIN,INT32_MAX,INT32_MIN).known_sky);
    std::istringstream truncated("VBT2 779\ndemo:forest - - - - - -\nEND\n");
    assert(!table.load(truncated,779)&&table.environment(lighting,-8,-12,44).known_water_fog);
    if(argc==2){
        std::ifstream private_table(argv[1]);BiomeTintTable real;assert(real.load(private_table,779));
        assert(real.names()==68);
        // Actual registry order remains session-specific; test deliberately reordered.
        assert(registry.replace_ordered("minecraft:worldgen/biome",{"minecraft:swamp","minecraft:plains","minecraft:badlands"}));
        assert(real.bind(registry,true)&&real.bindings()==3);
        assert(!real.color(0,BiomeTintKind::grass,c));
        assert(real.color(1,BiomeTintKind::grass,c)&&real.color(1,BiomeTintKind::water,c));
        assert(real.color(2,BiomeTintKind::grass,c));
        std::cout<<"private matching table: 68 names, runtime ID binding and unknown positional modifier PASS\n";
    }
    std::cout<<"bounded biome RGB table, exact registry names, immutable exact block sample PASS\n";
}
