#include "mc_protocol.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace mc;
static void be(Bytes& b,uint64_t v,unsigned n){while(n)b.push_back(uint8_t(v>>(8*--n)));}
static void packet(Protocol&p,uint32_t id,const Bytes& b){auto a=frame(id,b);assert(p.feed(a.data(),a.size()));}
static Bytes spawninfo(){Bytes b;put_var(b,0);put_string(b,"fixture:world",512);b.insert(b.end(),{0,0,0,0,0,63});return b;}
static void setup(Protocol& p){
    std::array<uint8_t,16> uuid{};uuid[15]=1;assert(p.begin_local_login("127.0.0.1",12345,"VoxelFixture",uuid));p.take_outbound();
    Bytes b(uuid.begin(),uuid.end());put_string(b,"VoxelFixture",16);b.push_back(0);b.insert(b.end(),17,0);packet(p,2,b);
    b.clear();put_string(b,"minecraft:dimension_type",512);put_var(b,1);put_string(b,"fixture:dimension",512);b.insert(b.end(),{1,10});
    b.insert(b.end(),{3,0,5,'m','i','n','_','y'});be(b,uint32_t(-16),4);b.insert(b.end(),{3,0,6,'h','e','i','g','h','t'});be(b,32,4);b.push_back(0);packet(p,7,b);
    b.clear();put_string(b,"minecraft:world_clock",512);put_var(b,1);put_string(b,"neutral:clock",512);b.push_back(0);packet(p,7,b);
    packet(p,3,{});
    b.clear();be(b,1,4);b.push_back(0);put_var(b,1);put_string(b,"fixture:world",512);b.insert(b.end(),{1,4,4,0,1,0});auto spawn=spawninfo();b.insert(b.end(),spawn.begin(),spawn.end());b.insert(b.end(),{0,0});packet(p,51,b);p.take_outbound();
}
int main(){
    Protocol p;setup(p);
    size_t updates=0,unloads=0,resets=0;
    p.on_forget=[&](int32_t x,int32_t z){assert(x==-2&&z==3);unloads++;};
    p.on_block=[&](int32_t x,int32_t y,int32_t z,uint32_t state){assert(x==-31&&y==-1&&z==49&&state==7);updates++;};
    p.on_world_reset=[&](bool registry){assert(registry==(resets==1));resets++;};
    Bytes b;be(b,((uint64_t(-31)&0x3ffffff)<<38)|((uint64_t(49)&0x3ffffff)<<12)|(uint64_t(-1)&4095),8);put_var(b,7);packet(p,9,b);
    b.clear();be(b,((uint64_t(-2)&0x3fffff)<<42)|(uint64_t(3)<<20)|(uint64_t(-1)&0xfffff),8);put_var(b,1);put_var(b,(7<<12)|(1<<8)|(1<<4)|15);packet(p,87,b);assert(updates==2);
    b.clear();be(b,3,4);be(b,uint32_t(-2),4);packet(p,39,b);assert(unloads==1);
    auto respawn=spawninfo();respawn.push_back(0);packet(p,85,respawn);assert(resets==1);
    packet(p,121,{});assert(resets==2&&p.state()==State::config);p.take_outbound();
    for(uint8_t keep:{0,1,2,3,4,255}){
        Protocol d;setup(d);unsigned calls=0;
        d.on_respawn=[&](uint8_t flags){assert(flags==keep&&d.dimension_name()=="fixture:world"&&d.min_section_y()==-1);++calls;};
        auto f=spawninfo();f.push_back(keep);auto encoded=frame(85,f);
        bool valid=keep<=3;
        assert(d.feed(encoded.data(),encoded.size())==valid&&calls==unsigned(valid));
        assert(d.state()==(valid?State::play:State::failed));
    }
    Protocol q;setup(q);q.on_block=[&](int32_t,int32_t,int32_t,uint32_t){assert(false);};
    b.clear();be(b,0,8);put_var(b,2);put_var(b,7<<12);b.push_back(0x80);
    auto malformed=frame(87,b);assert(!q.feed(malformed.data(),malformed.size()));
    Protocol drain;setup(drain);Bytes input;
    for(int i=0;i<20;i++){auto f=frame(46,Bytes(8,0));input.insert(input.end(),f.begin(),f.end());}
    size_t processed=0;assert(drain.feed_bounded(input.data(),input.size(),8,processed)&&processed==8&&drain.pending_receive_bytes()>0);
    assert(drain.feed_bounded(nullptr,0,8,processed)&&processed==8);
    assert(drain.feed_bounded(nullptr,0,8,processed)&&processed==4&&drain.pending_receive_bytes()==0);
    Protocol lit;setup(lit);
    unsigned light_calls=0;
    lit.on_light=[&](int32_t x,int32_t z,int32_t base,const std::vector<SectionLightPatch>& p){
        assert(x==0&&z==0&&base==-2&&p.size()==4&&p[0].sky.kind==LightKind::data&&p[0].sky.bytes.size()==2048&&p[0].sky.bytes[0]==255);
        assert(p[1].sky.kind==LightKind::absent);++light_calls;
    };
    Bytes lighting{0,0,1,1,0,0,0,1};put_var(lighting,2048);
    lighting.insert(lighting.end(),2048,0xff);lighting.push_back(0);
    packet(lit,50,lighting);assert(lit.light_updates()==1&&light_calls==1);
    Protocol badlight;setup(badlight);
    badlight.on_light=[](int32_t,int32_t,int32_t,const std::vector<SectionLightPatch>&){assert(false);};
    lighting[3]=16; // dimension 2 sections + 2 boundary layers: bit 4 invalid
    auto bad=frame(50,lighting);assert(!badlight.feed(bad.data(),bad.size())&&badlight.light_updates()==0);
    Protocol rate;setup(rate);rate.take_outbound();
    assert(!rate.set_chunk_batch_rate(0)&&!rate.set_chunk_batch_rate(5)&&!rate.set_chunk_batch_rate(std::numeric_limits<float>::quiet_NaN()));
    assert(rate.set_chunk_batch_rate(.5f));packet(rate,12,Bytes{1});
    assert(rate.take_outbound()==frame(11,Bytes{0x3f,0,0,0}));
    auto with_biome=[](uint8_t bits,bool malformed,bool legacy_short=false){
        Bytes sections{0,0,0,0,0,0}; // section counters and singleton air
        sections.push_back(bits);
        if(bits<=8){sections.push_back(malformed?1:2);sections.push_back(36);if(!malformed)sections.push_back(2);}
        const size_t perword=64/bits,count=legacy_short?64:4096,words=(count+perword-1)/perword;
        for(size_t i=0;i<words;++i){
            uint64_t word=0;for(size_t j=0;j<perword&&i*perword+j<count;++j){
                size_t index=i*perword+j;
                const uint32_t v=bits<=8?uint32_t(index%2):uint32_t(index%2?300:36);
                word|=uint64_t(v)<<(j*bits);
            }be(sections,word,8);
        }
        sections.insert(sections.end(),{0,0,0,0,0,0,0,1}); // second singleton section
        Bytes chunk(8,0);put_var(chunk,0);put_var(chunk,uint32_t(sections.size()));chunk.insert(chunk.end(),sections.begin(),sections.end());
        chunk.insert(chunk.end(),7,0);return chunk;
    };
    for(uint8_t bits:{1,2,3,4,5,6,7,8,9}){
        Protocol biome;setup(biome);unsigned published=0;biome.on_section=[&](int32_t,int32_t,int32_t,const uint32_t* values,size_t n){assert(n==4096&&values[0]==0);++published;};
        unsigned biome_calls=0;biome.on_biomes=[&](SectionPos s,const SectionBiomes& values){
            assert(s.y==int32_t(biome_calls)-1);
            for(size_t i=0;i<4096;++i)assert(values.at(i)==(biome_calls?1u:(i%2?(bits<=8?2u:300u):36u)));
            ++biome_calls;
        };
        packet(biome,47,with_biome(bits,false));assert(published==2&&biome_calls==2);
    }
    for(bool legacy:{false,true}){
        Protocol invalid_biome;setup(invalid_biome);invalid_biome.on_section=[](int32_t,int32_t,int32_t,const uint32_t*,size_t){assert(false);};
        invalid_biome.on_biomes=[](SectionPos,const SectionBiomes&){assert(false);};
        auto wrong=frame(47,with_biome(1,!legacy,legacy));assert(!invalid_biome.feed(wrong.data(),wrong.size()));
    }
    Protocol metadata;setup(metadata);
    // Exact neutral public STREAM_CODEC outputs from installed 26.4.1.
    auto hex=[](const char* h){Bytes out;for(;*h;h+=2){unsigned v;assert(std::sscanf(h,"%2x",&v)==1);out.push_back(uint8_t(v));}return out;};
    packet(metadata,97,hex("feffffff0f03"));packet(metadata,98,hex("08"));packet(metadata,114,hex("05"));
    packet(metadata,100,hex("136d696e6563726166743a6f766572776f726c64fffffe400000cfc442b40000c1700000"));
    packet(metadata,11,hex("0301"));packet(metadata,40,hex("073e800000"));
    packet(metadata,45,hex("4029000000000000c01c0000000000004072c000000000004072c0000000000000f086a70e0305"));
    packet(metadata,116,hex("00000000000030390100c0bb013f0000003f800000"));
    const auto& m=metadata.world_metadata();assert(m.center_known&&m.center_x==-2&&m.center_z==3&&metadata.advertised_radius()==8&&m.simulation_distance==5);
    assert(m.spawn_known&&m.spawn_dimension=="minecraft:overworld"&&m.spawn_x==-7&&m.spawn_y==-60&&m.spawn_z==12&&m.spawn_yaw==90&&m.spawn_pitch==-15);
    assert(m.difficulty_known&&m.difficulty==3&&m.difficulty_locked&&m.rain_known&&m.rain_level==.25f);
    assert(m.border.center_known&&m.border.x==12.5&&m.border.z==-7&&m.border.new_size==300&&m.border.warning_blocks==3&&m.border.warning_seconds==5);
    assert(m.time_known&&m.game_time==12345&&m.clock_updates.size()==1&&m.clock_updates[0].id==0&&m.clock_updates[0].ticks==24000&&m.clock_updates[0].partial_tick==.5f&&m.clock_updates[0].rate==1);
    packet(metadata,93,hex("408f400000000000"));assert(m.border.new_size==1000);
    packet(metadata,94,Bytes{7});packet(metadata,95,Bytes{9});assert(m.border.warning_seconds==7&&m.border.warning_blocks==9);
    auto invalid=frame(116,hex("00000000000030390101c0bb013f0000003f800000"));
    assert(!metadata.feed(invalid.data(),invalid.size())&&m.clock_updates[0].ticks==24000&&m.game_time==12345);
    const auto tag=hex("0a0300076e65757472616c0000001700"); // neutral official compound codec witness
    auto entities_chunk=[&](bool duplicate,bool huge){
        Bytes chunk;be(chunk,uint32_t(-2),4);be(chunk,3,4);put_var(chunk,0);
        Bytes sections{0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1};
        put_var(chunk,uint32_t(sections.size()));chunk.insert(chunk.end(),sections.begin(),sections.end());
        put_var(chunk,2);chunk.push_back(0x1f);be(chunk,uint16_t(-1),2);put_var(chunk,7);
        if(huge){chunk.insert(chunk.end(),{10,7,0,1,'n'});be(chunk,65536,4);chunk.insert(chunk.end(),65536,0);chunk.push_back(0);}
        else chunk.insert(chunk.end(),tag.begin(),tag.end());
        chunk.push_back(duplicate?0x1f:0x02);be(chunk,uint16_t(-1),2);put_var(chunk,5);chunk.push_back(0);
        chunk.insert(chunk.end(),6,0);return chunk;
    };
    for(bool huge:{false,true}){
        Protocol e;setup(e);unsigned calls=0;
        e.on_block_entities=[&](int32_t x,int32_t z,const std::vector<BlockEntity779>& v,bool complete){
            assert(x==-2&&z==3&&complete&&v.size()==2);
            assert(v[0].x==-31&&v[0].y==-1&&v[0].z==63&&v[0].type==7&&v[0].tag_retained==!huge);
            assert(v[0].tag==(huge?Bytes{}:tag)&&v[1].x==-32&&v[1].y==-1&&v[1].z==50&&v[1].type==5&&v[1].tag.empty()&&v[1].tag_retained);++calls;
        };
        packet(e,47,entities_chunk(false,huge));assert(calls==1);
        e.on_block_entity=[&](const BlockEntity779& v){assert(v.x==-31&&v.y==-1&&v.z==63&&v.type==7&&v.tag==tag);++calls;};
        Bytes update;be(update,((uint64_t(-31)&0x3ffffff)<<38)|(uint64_t(63)<<12)|(uint64_t(-1)&4095),8);put_var(update,7);update.insert(update.end(),tag.begin(),tag.end());packet(e,7,update);assert(calls==2);
    }
    Protocol invalid_entity;setup(invalid_entity);invalid_entity.on_section=[](int32_t,int32_t,int32_t,const uint32_t*,size_t){assert(false);};
    auto duplicate=frame(47,entities_chunk(true,false));assert(!invalid_entity.feed(duplicate.data(),duplicate.size()));
    Protocol biome_update;setup(biome_update);unsigned calls=0;
    biome_update.on_section=[](int32_t,int32_t,int32_t,const uint32_t*,size_t){assert(false);};
    biome_update.on_biomes=[&](SectionPos s,const SectionBiomes& v){assert(s.x==-2&&s.z==3&&s.y==int32_t(calls)-1);for(size_t i=0;i<4096;++i)assert(v.at(i)==calls+1);++calls;};
    // Exact neutral public ChunkBiomeData/ChunksBiomes codec output.
    packet(biome_update,14,hex("0100000003fffffffe0400010002"));assert(calls==2&&biome_update.sections_received()==0);
    Protocol dense_biome;setup(dense_biome);unsigned dense_calls=0;
    dense_biome.on_biomes=[&](SectionPos pos,const SectionBiomes& v){
        assert(pos.x==-2&&pos.z==3&&pos.y==int(dense_calls)-1);
        for(size_t i=0;i<4096;++i)assert(v.at(i)==(dense_calls?1u:(i%2?2u:36u)));
        ++dense_calls;
    };
    Bytes payload{1,2,36,2};for(unsigned i=0;i<64;++i)be(payload,0xaaaaaaaaaaaaaaaaull,8);payload.insert(payload.end(),{0,1});
    Bytes biomes{1};be(biomes,(uint64_t(3)<<32)|uint32_t(-2),8);put_var(biomes,uint32_t(payload.size()));biomes.insert(biomes.end(),payload.begin(),payload.end());
    packet(dense_biome,14,biomes);assert(dense_calls==2&&dense_biome.sections_received()==0);
    Protocol malformed_biome;setup(malformed_biome);
    malformed_biome.on_biomes=[](SectionPos,const SectionBiomes&){assert(false);};
    // One valid record followed by truncated second record: atomic rejection.
    auto invalid_biomes=frame(14,hex("0200000003fffffffe040001000200000004fffffffe040003"));
    assert(!malformed_biome.feed(invalid_biomes.data(),invalid_biomes.size()));
    Protocol tags;setup(tags);
    packet(tags,138,hex("010e6d696e6563726166743a6974656d010b6e65757472616c3a7461670201ac02"));
    assert(tags.tags_revision()==1&&tags.registry_tags().at("minecraft:item").at("neutral:tag")==std::vector<uint32_t>({1,300}));
    auto malformed_tags=frame(138,hex("010e6d696e6563726166743a6974656d010b6e65757472616c3a7461670201ac"));
    assert(!tags.feed(malformed_tags.data(),malformed_tags.size())&&tags.tags_revision()==1);
    Protocol features;setup(features);packet(features,121,{});
    packet(features,13,hex("01116d696e6563726166743a76616e696c6c61"));
    packet(features,14,hex("010e6d696e6563726166743a6974656d010b6e65757472616c3a7461670201ac02"));
    assert(features.enabled_features()==std::vector<std::string>({"minecraft:vanilla"})&&features.tags_revision()==2);
    auto offer=hex("000000000000000000000000000000032068747470733a2f2f6578616d706c652e696e76616c69642f7061636b2e7a69700000010800074e65757472616c");
    auto decline=hex("0000000000000000000000000000000301");
    Protocol pack;setup(pack);packet(pack,83,offer);assert(pack.optional_packs_declined()==1&&pack.take_outbound()==frame(50,decline));
    packet(pack,82,Bytes{0});assert(pack.state()==State::play);
    packet(pack,121,{});pack.take_outbound();packet(pack,9,offer);assert(pack.optional_packs_declined()==2&&pack.take_outbound()==frame(6,decline));
    // Required offer must not claim DECLINED success or loaded resources.
    offer[50]=1;auto mandatory=frame(9,offer);
    assert(!pack.feed(mandatory.data(),mandatory.size())&&pack.required_pack_unsupported()&&pack.take_outbound().empty());
    std::puts("bounded update/unload/respawn/reconfig, exact world metadata, block entities, standalone biomes, tags/features, optional pack decline, 8+8+4 drain PASS");
}
