#include "gameplay_wire.hpp"
#include "chat_utf8.hpp"
#include "book_hash.hpp"
#include "item_extra_hash.hpp"
#include <cassert>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
using namespace mc;
namespace {
void be(Bytes&b,uint64_t v,int n){for(int i=n-1;i>=0;--i)b.push_back(uint8_t(v>>(i*8)));}
void fp(Bytes&b,float f){uint32_t v;std::memcpy(&v,&f,4);be(b,v,4);}
void dp(Bytes&b,double d){uint64_t v;std::memcpy(&v,&d,8);be(b,v,8);}
void raw_slot(Bytes&b,uint32_t item,uint32_t count){put_var(b,count);if(count){put_var(b,item);put_var(b,0);put_var(b,0);}}
struct Transport {uint32_t id=0;Bytes payload;};
bool emit(void*c,const GameplayEvent&e){auto&t=*static_cast<Transport*>(c);if(e.kind==EventKind::teleport_confirm)return true;return encode_gameplay779(e,t.id,t.payload);}
void plain(Bytes&b,const char*s){size_t n=std::strlen(s);b.push_back(8);be(b,n,2);b.insert(b.end(),s,s+n);}
}
int main(){
    GameplayEvent e{};uint32_t id=999;Bytes out{0xff};
    {GameplayEvent nonpredicting{};nonpredicting.kind=EventKind::click_slot;nonpredicting.server_directed_click=true;nonpredicting.container=0;nonpredicting.state=2;nonpredicting.slot=9;nonpredicting.mode=1;nonpredicting.slot_item={9,1,false};nonpredicting.slot_item.unknown_removed=true;
     assert(encode_gameplay779(nonpredicting,id,out)&&id==18&&out==Bytes({0,2,0,9,0,1,0,0}));
     nonpredicting.carried={7,1,true};assert(!encode_gameplay779(nonpredicting,id,out));nonpredicting.carried={};nonpredicting.mode=0;assert(!encode_gameplay779(nonpredicting,id,out));
     nonpredicting.server_directed_cursor_hint=true;
     assert(encode_gameplay779(nonpredicting,id,out)&&id==18&&out==Bytes({0,2,0,9,0,0,0,0}));
     nonpredicting.carried=nonpredicting.slot_item;nonpredicting.slot_item={};nonpredicting.slot=10;
     assert(encode_gameplay779(nonpredicting,id,out)&&out==Bytes({0,2,0,10,0,0,0,1,9,1,0,0}));
     nonpredicting.slot=1;assert(!encode_gameplay779(nonpredicting,id,out));nonpredicting.slot=10;
     nonpredicting.slot_item={10,1,true};assert(!encode_gameplay779(nonpredicting,id,out));nonpredicting.slot_item={};
     nonpredicting.container=3;nonpredicting.generic_chest_slots=27;nonpredicting.shulker_menu=true;nonpredicting.slot=0;
     assert(!encode_gameplay779(nonpredicting,id,out));nonpredicting.slot=28;assert(encode_gameplay779(nonpredicting,id,out));
     nonpredicting.mode=1;assert(!encode_gameplay779(nonpredicting,id,out));
    }
    {GameplayEvent actual{};actual.kind=EventKind::click_slot;actual.container=0;actual.state=3;actual.slot=0;
     actual.server_directed_click=actual.server_directed_cursor_hint=actual.server_directed_result_take=true;
     actual.slot_item={75,4,true};
     assert(encode_gameplay779(actual,id,out,767)&&id==18&&out==Bytes({0,3,0,0,0,0,0,0}));
     assert(encode_gameplay779(actual,id,out,779)&&id==18&&out==Bytes({0,3,0,0,0,0,0,0}));
     actual.slot_item.complete=false;actual.slot_item.unknown_removed=true;
     assert(!encode_gameplay779(actual,id,out,767)&&encode_gameplay779(actual,id,out,779));
     actual.button=1;assert(!encode_gameplay779(actual,id,out,779));actual.button=0;
     actual.slot=9;assert(!encode_gameplay779(actual,id,out,779));actual.slot=0;
     actual.mode=1;actual.server_directed_result_take=actual.server_directed_cursor_hint=false;
     assert(encode_gameplay779(actual,id,out,767)&&out==Bytes({0,3,0,0,0,1,0,0}));
    }
    e.kind=EventKind::select_slot;e.value=7;assert(encode_gameplay779(e,id,out)&&id==54&&out==Bytes({0,7}));
    e.kind=EventKind::dig_start;e.sequence=3;e.hit={true,{-1,-64,2},Face::north,{-1,-63.5,2},5};
    assert(encode_gameplay779(e,id,out)&&id==41&&out.size()==11);
    assert(out==Bytes({0,0xff,0xff,0xff,0xc0,0,0,0x2f,0xc0,2,3}));
    e.kind=EventKind::dig_cancel;assert(encode_gameplay779(e,id,out)&&out[0]==2);
    e.kind=EventKind::dig_finish;assert(encode_gameplay779(e,id,out)&&out[0]==3);
    e.kind=EventKind::drop_selected;e.value=0;
    assert(encode_gameplay779(e,id,out)&&id==41&&out==Bytes({5,0,0,0,0,0,0,0,0,0,0}));
    e.value=1;assert(encode_gameplay779(e,id,out)&&out[0]==4);
    e.value=2;assert(!encode_gameplay779(e,id,out));
    e.kind=EventKind::use_block;e.value=0;assert(encode_gameplay779(e,id,out)&&id==66&&out.size()==25);
    e.hit.point.y=e.hit.block.y+1.125;assert(encode_gameplay779(e,id,out)&&id==66&&out[14]==0x3f&&out[15]==0x90&&out[16]==0&&out[17]==0);
    e.hit.point.y=e.hit.block.y+1.5001;assert(!encode_gameplay779(e,id,out));e.hit.point.y=e.hit.block.y+.5;
    e.kind=EventKind::attack_entity;e.value=300;assert(encode_gameplay779(e,id,out)&&id==1&&out==Bytes({0xac,2}));
    e={};e.kind=EventKind::use_item;e.value=0;e.sequence=7;e.player.yaw=20;e.player.pitch=5;
    assert(encode_gameplay779(e,id,out)&&id==67&&out==Bytes({0,7,0x41,0xa0,0,0,0x40,0xa0,0,0}));
    e.kind=EventKind::release_item;assert(encode_gameplay779(e,id,out)&&id==41&&out==Bytes({6,0,0,0,0,0,0,0,0,0,0}));
    e.kind=EventKind::interact_entity;e.value=300;e.button=0;e.mode=0;e.entity_offset={.125,.5,.25};
    assert(encode_gameplay779(e,id,out)&&id==26&&out==Bytes({0xac,2,0,0xf9,0x3f,0x9f,0xff,0x7f,0xfe,0}));
    assert(encode_gameplay779(e,id,out,774)&&id==26&&out==Bytes({0xac,2,2,0x3e,0,0,0,0x3f,0,0,0,0x3e,0x80,0,0,0,0}));
    e.kind=EventKind::attack_entity;e.player.crouching=true;assert(encode_gameplay779(e,id,out,774)&&id==26&&out==Bytes({0xac,2,1,1}));
    e.kind=EventKind::punch;assert(encode_gameplay779(e,id,out,774)&&id==46&&out==Bytes({0}));e.kind=EventKind::interact_entity;
    e.entity_offset.x=5;assert(!encode_gameplay779(e,id,out));
    e.kind=EventKind::punch;assert(encode_gameplay779(e,id,out)&&id==46&&out.empty());
    e.kind=EventKind::swing;assert(!encode_gameplay779(e,id,out)&&id==46&&out.empty());
    e.kind=EventKind::chat;assert(!encode_gameplay779(e,id,out));
    e={};e.kind=EventKind::creative_set_slot;e.slot=36;e.slot_item={7,32,true};
    assert(encode_gameplay779(e,id,out)&&id==57&&out==Bytes({0,36,32,7,0,0}));
    e.slot_item={};assert(encode_gameplay779(e,id,out)&&out==Bytes({0,36,0}));
    e.slot=-1;assert(!encode_gameplay779(e,id,out));e.slot=36;e.slot_item={7,101,true};assert(!encode_gameplay779(e,id,out));
    e={};e.kind=EventKind::beacon_effect;e.container=4;e.state=1;e.beacon_menu=true;e.beacon_input_verified=true;e.slot_item={7,1,true};e.value=0;e.button=9;
    assert(encode_gameplay779(e,id,out)&&id==53&&out==Bytes({1,0,1,9}));
    e.button=-1;assert(encode_gameplay779(e,id,out)&&out==Bytes({1,0,0}));
    e.button=4;assert(!encode_gameplay779(e,id,out));e.button=0;e.beacon_input_verified=false;assert(!encode_gameplay779(e,id,out));

    e={};e.kind=EventKind::place_recipe;e.container=7;e.value=42;e.mode=1;
    assert(encode_gameplay779(e,id,out)&&id==39&&out==Bytes({7,42,1}));
    e.mode=2;assert(!encode_gameplay779(e,id,out));e.mode=0;assert(!encode_gameplay779(e,id,out,774));
    e={};e.kind=EventKind::vehicle_move;e.value=42;e.button=1;e.mode=0;e.player.position={1.25,63.5,-2.75};e.player.yaw=90;e.player.pitch=-15;
    assert(encode_gameplay779(e,id,out)&&id==34&&out==Bytes({0x3f,0xf4,0,0,0,0,0,0,0x40,0x4f,0xc0,0,0,0,0,0,0xc0,0x06,0,0,0,0,0,0,0x42,0xb4,0,0,0xc1,0x70,0,0,0}));
    e.button=2;assert(!encode_gameplay779(e,id,out));
    e={};e.kind=EventKind::flight_mode;e.value=1;assert(encode_gameplay779(e,id,out)&&id==40&&out==Bytes({2}));
    e.value=0;assert(encode_gameplay779(e,id,out)&&out==Bytes({0}));e.value=2;assert(!encode_gameplay779(e,id,out));


    assert(valid_chat_utf8(u8"Grüße aus Thüringen")&&valid_chat_utf8(u8"😀"));
    assert(!valid_chat_utf8("\xc0\x80")&&!valid_chat_utf8("\xed\xa0\x80")&&!valid_chat_utf8("a\xe2\x80\xae" "b")&&!valid_chat_utf8("a\n"));
    std::string german;for(unsigned i=0;i<256;++i)german+=u8"ä";
    assert(valid_chat_utf8(german)&&!valid_chat_utf8(german+u8"ä"));
    size_t off=77;assert(chat_utf16_offset(u8"a😀b",3,off)&&off==5&&!chat_utf16_offset(u8"a😀b",2,off)&&off==5);
    Bytes unicode;assert(encode_chat_command779(u8"/me Grüße",unicode));
    CommandSuggestions779 completed;completed.start=4;completed.length=2;completed.choices={u8"ä"};
    std::string result;assert(apply_suggestion779(u8"/me 😀",completed,0,result)&&result==u8"/me ä");
    completed.start=5;completed.length=1;assert(!apply_suggestion779(u8"/me 😀",completed,0,result));
    Bytes suggestion;assert(encode_suggestion_request779(5,"/he",suggestion)&&suggestion==Bytes({5,3,'/','h','e'}));
    CommandSuggestions779 response;assert(decode_suggestions779(Bytes{5,1,2,1,4,'h','e','l','p',0},response));
    std::string completion;assert(apply_suggestion779("/he",response,0,completion)&&completion=="/help");
    assert(!apply_suggestion779("/",response,0,completion)&&!decode_suggestions779(Bytes{5,1,2,1,4,'h','e','l','p'},response));
    // Actual 26.4.x command grammar: root -> literal me, literal msg,
    // alias tell redirect msg -> entity recipient -> greedy signed message.
    CommandTree779 command_tree;Bytes graph;
    put_var(graph,7);
    auto node=[&](uint8_t flags,std::initializer_list<uint32_t> children,const char* name,uint32_t type=UINT32_MAX,uint32_t redirect=UINT32_MAX){
        graph.push_back(flags);put_var(graph,children.size());for(auto child:children)put_var(graph,child);
        if(flags&8)put_var(graph,redirect);
        if(flags&3)put_string(graph,name,256);
        if((flags&3)==2){put_var(graph,type);if(type==12)graph.push_back(3);}
    };
    node(0,{1,2,3,6},"");node(1,{4},"me");node(1,{5},"msg");node(9,{},"tell",UINT32_MAX,2);
    node(6,{},"message",33);node(2,{4},"targets",12);node(5,{},"help");put_var(graph,0);
    assert(command_tree.decode(graph));
    auto plan=command_tree.plan("/me neutral proof");assert(plan.state==CommandSignState779::signed_argument&&plan.name=="message"&&plan.value=="neutral proof");
    plan=command_tree.plan("/tell NeutralOwner hello there");assert(plan.state==CommandSignState779::signed_argument&&plan.value=="hello there");
    assert(command_tree.plan("/help").state==CommandSignState779::unsigned_command);
    assert(command_tree.plan("/me  ambiguous").state==CommandSignState779::unsupported);
    plan=command_tree.plan("/msg @a[name=example] hello");assert(plan.state==CommandSignState779::signed_argument&&plan.value=="hello");
    plan=command_tree.plan(R"(/msg @a[nbt={CustomName:'{"text":"A B"}'}] hello there)");assert(plan.state==CommandSignState779::signed_argument&&plan.value=="hello there");
    assert(command_tree.plan("/msg @a[name=example hello").state==CommandSignState779::unsupported);
    assert(command_tree.plan("/msg @a[nbt={] hello").state==CommandSignState779::unsupported);
    assert(command_tree.plan("/not_registered").state==CommandSignState779::unknown);
    graph.pop_back();assert(!command_tree.decode(graph)&&command_tree.plan("/me neutral proof").state==CommandSignState779::signed_argument);
    Bytes old_graph;put_var(old_graph,3);old_graph.insert(old_graph.end(),{0,1,1,1,1,2});put_string(old_graph,"me",32);
    old_graph.insert(old_graph.end(),{6,0});put_string(old_graph,"action",16);put_var(old_graph,20);put_var(old_graph,0);
    CommandTree779 old_tree;assert(old_tree.decode(old_graph,777));
    assert(old_tree.plan("/me neutral proof").state==CommandSignState779::signed_argument&&old_tree.plan("/me neutral proof").name=="action");

    Bytes command;assert(encode_chat_command779("/help",command)&&command==Bytes({4,'h','e','l','p'}));
    assert(!encode_chat_command779("/",command)&&!encode_chat_command779("help",command)&&!encode_chat_command779("//help",command)&&!encode_chat_command779("/ help",command));
    Bytes chat;assert(encode_owner_local_chat779("fixture hello",123456789,42,chat));
    assert(chat==Bytes({13,'f','i','x','t','u','r','e',' ','h','e','l','l','o',0,0,0,0,7,0x5b,0xcd,0x15,0,0,0,0,0,0,0,42,0,0,0,0,0,1}));
    assert(!encode_owner_local_chat779("/command",123,42,chat)&&!encode_owner_local_chat779("",123,42,chat));
    assert(!encode_owner_local_chat779("a",0,42,chat)&&!encode_owner_local_chat779(std::string(257,'a'),123,42,chat));
    e.kind=EventKind::click_slot;e.container=0;e.state=4;e.slot=9;e.button=0;e.mode=0;e.slot_item={2,64,true};e.carried={};
    assert(encode_gameplay779(e,id,out)&&id==18);
    assert(out==Bytes({0,4,0,9,0,0,1,0,9,0,1,2,64,0,0}));
    e.carried={3,1,true};assert(encode_gameplay779(e,id,out)&&id==18);
    assert(out==Bytes({0,4,0,9,0,0,1,0,9,1,3,1,0,0,1,2,64,0,0}));
    e.carried={2,1,true};assert(!encode_gameplay779(e,id,out));
    e.stack_limit=64;assert(!encode_gameplay779(e,id,out)); // full slot
    e.slot_item.count=63;e.carried.count=2;assert(encode_gameplay779(e,id,out));
    assert(out==Bytes({0,4,0,9,0,0,1,0,9,1,2,64,0,0,1,2,1,0,0}));
    e.slot_item.count=62;assert(encode_gameplay779(e,id,out));
    assert(out==Bytes({0,4,0,9,0,0,1,0,9,1,2,64,0,0,0}));
    e.carried.count=65;assert(!encode_gameplay779(e,id,out));
    e.stack_limit=0;
    e.button=1;e.slot_item={2,5,true};e.carried={};
    assert(encode_gameplay779(e,id,out)&&out==Bytes({0,4,0,9,1,0,1,0,9,1,2,2,0,0,1,2,3,0,0}));
    e.slot_item={};e.carried={2,3,true};
    assert(encode_gameplay779(e,id,out)&&out==Bytes({0,4,0,9,1,0,1,0,9,1,2,1,0,0,1,2,2,0,0}));
    e.slot_item={2,2,true};e.carried={2,1,true};e.stack_limit=3;
    assert(encode_gameplay779(e,id,out)&&out==Bytes({0,4,0,9,1,0,1,0,9,1,2,3,0,0,0}));
    e.stack_limit=0;assert(!encode_gameplay779(e,id,out));
    e.button=0;
    e.carried={3,1,false};assert(!encode_gameplay779(e,id,out));
    e.kind=EventKind::close_container;e.container=128;assert(encode_gameplay779(e,id,out)&&id==19&&out==Bytes({0x80,1}));
    e={};e.kind=EventKind::click_slot;e.container=0;e.state=9;e.slot=0;e.craft_input_slot=1;e.craft_input={9,1,true};e.slot_item={10,4,true};
    assert(!encode_gameplay779(e,id,out));
    e.craft_rule_verified=true;assert(encode_gameplay779(e,id,out)&&id==18);
    assert(out==Bytes({0,9,0,0,0,0,2,0,0,0,0,1,0,1,10,4,0,0}));
    e.craft_input.count=2;assert(encode_gameplay779(e,id,out)&&out==Bytes({0,9,0,0,0,0,1,0,1,1,9,1,0,0,1,10,4,0,0}));
    e.craft_input_mask=15;e.craft_grid.fill({10,1,true});e.slot_item={12,1,true};
    assert(encode_gameplay779(e,id,out)&&out==Bytes({0,9,0,0,0,0,5,0,0,0,0,1,0,0,2,0,0,3,0,0,4,0,1,12,1,0,0}));
    e.craft_grid[2].count=2;assert(encode_gameplay779(e,id,out)&&out==Bytes({0,9,0,0,0,0,5,0,0,0,0,1,0,0,2,0,0,3,1,10,1,0,0,0,4,0,1,12,1,0,0}));
    e={};e.kind=EventKind::click_slot;e.container=0;e.state=3;e.slot=0;e.craft_rule_verified=true;e.craft_input_mask=1;e.craft_grid[0]={9,1,true};e.craft_grid_remainders[0]={10,1,true};e.slot_item={12,2,true};
    assert(encode_gameplay779(e,id,out)&&out==Bytes({0,3,0,0,0,0,2,0,0,0,0,1,1,10,1,0,0,1,12,2,0,0}));
    e={};e.kind=EventKind::click_slot;e.container=4;e.state=4;e.slot=2;e.grindstone_menu=true;e.grindstone_take_verified=true;e.craft_grid[0]={10,1,true};e.craft_grid[1]={10,1,true};e.slot_item={10,1,true};
    assert(encode_gameplay779(e,id,out)&&out==Bytes({4,4,0,2,0,0,3,0,0,0,0,1,0,0,2,0,1,10,1,0,0}));
    e.grindstone_take_verified=false;assert(!encode_gameplay779(e,id,out));
    e={};e.kind=EventKind::click_slot;e.container=5;e.state=1;e.slot=0;e.mode=1;e.generic_chest_slots=9;e.stack_limit=64;
    e.transfer_before.resize(45);e.transfer_before[0]={2,5,true};e.transfer_before[43]={2,63,true};
    assert(encode_gameplay779(e,id,out)&&id==18&&out==Bytes({5,1,0,0,0,1,3,0,0,0,0,43,1,2,64,0,0,0,44,1,2,4,0,0,0}));
    e.mode=2;e.button=1;assert(encode_gameplay779(e,id,out)&&out==Bytes({5,1,0,0,1,2,2,0,0,0,0,37,1,2,5,0,0,0}));
    e.transfer_before[37].complete=false;assert(!encode_gameplay779(e,id,out));
    e={};e.kind=EventKind::click_slot;e.container=7;e.state=2;e.slot=0;e.generic_chest_slots=5;e.slot_item={2,3,true};e.mode=4;
    assert(encode_gameplay779(e,id,out)&&out==Bytes({7,2,0,0,0,4,1,0,0,1,2,2,0,0,0}));
    e.slot=-999;e.mode=0;e.button=1;e.slot_item={};e.carried={2,3,true};
    assert(encode_gameplay779(e,id,out)&&out==Bytes({7,2,0xfc,0x19,1,0,0,1,2,2,0,0}));
    e.slot=0;e.mode=5;e.button=1;e.carried={2,3,true};e.generic_chest_slots=27;e.shulker_menu=true;
    assert(!encode_gameplay779(e,id,out));e.storage_insert_verified=true;assert(encode_gameplay779(e,id,out));
    e={};e.kind=EventKind::click_slot;e.container=0;e.state=1;e.slot=9;e.slot_item={7,1,false};
    e.slot_item.component_flags=14;e.slot_item.damage=7;e.slot_item.max_damage=300;
    assert(encode_gameplay779(e,id,out)&&out==Bytes({0,1,0,9,0,0,1,0,9,0,1,7,1,3,2,0x7f,0x17,0xa9,0x44,3,0x99,0x15,0xc5,0x6e,4,0xc5,0x74,0xb4,0xc8,0}));
    e.slot_item.unknown_removed=true;assert(!encode_gameplay779(e,id,out));
    e={};e.kind=EventKind::click_slot;e.container=8;e.state=1;e.slot=0;e.crafting_table_menu=true;e.craft_rule_verified=true;e.craft_table_mask=1;e.craft_table.resize(1);e.craft_table[0].grid[0]={9,1,true};e.craft_table[0].remainders[0]={10,1,true};e.slot_item={12,3,true};
    assert(encode_gameplay779(e,id,out)&&out==Bytes({8,1,0,0,0,0,2,0,0,0,0,1,1,10,1,0,0,1,12,3,0,0}));
    e.craft_table[0].remainders[1]={10,1,true};assert(!encode_gameplay779(e,id,out));
    e.craft_table.clear();assert(!encode_gameplay779(e,id,out));
    e.craft_table.resize(2);assert(!encode_gameplay779(e,id,out));
    // Previous-version normalized inventory and outbound wire item IDs.
    {Gameplay legacy;GameplayWire779 adapter;assert(adapter.set_protocol(777));
     Bytes inventory;put_var(inventory,0);put_var(inventory,1);put_var(inventory,46);
     for(unsigned slot=0;slot<46;++slot){if(slot==36)raw_slot(inventory,163,3);else if(slot==37)raw_slot(inventory,1052,1);else raw_slot(inventory,0,0);}
     raw_slot(inventory,0,0);
     assert(adapter.apply(19,inventory,legacy)==GameplayWireResult::handled&&legacy.player_inventory()[36].item==175&&legacy.player_inventory()[37].item==1075);
     GameplayEvent click{};click.kind=EventKind::click_slot;click.container=0;click.state=1;click.slot=36;click.slot_item={175,3,true};
     Bytes payload;uint32_t packet=0;
     assert(encode_gameplay779(click,packet,payload,777)&&packet==18&&payload==Bytes({0,1,0,36,0,0,1,0,36,0,1,0xa3,1,3,0,0}));
     GameplayEvent creative{};creative.kind=EventKind::creative_set_slot;creative.slot=36;creative.slot_item={1075,1,true};
     assert(encode_gameplay779(creative,packet,payload,777)&&packet==57&&payload==Bytes({0,36,1,0x9c,8,0,0}));
    }
    // Official public local MapId and DyeColor HashOps CRC witnesses.
    {GameplayEvent m{};m.kind=EventKind::click_slot;m.container=0;m.state=1;m.slot=9;m.slot_item={1262,1,false};m.slot_item.map_present=true;m.slot_item.map_id=42;
     Bytes payload;uint32_t packet=0;
     assert(encode_gameplay779(m,packet,payload)&&payload==Bytes({0,1,0,9,0,0,1,0,9,0,1,0xee,9,1,1,49,0x1e,0x13,0x29,0x48,0}));
     const auto map=m.slot_item;m.slot_item={1,1,false};m.slot_item.base_color_present=true;m.slot_item.base_color=0;
     assert(encode_gameplay779(m,packet,payload)&&payload==Bytes({0,1,0,9,0,0,1,0,9,0,1,1,1,1,76,0x4c,0xa6,0xe6,0x91,0}));
     m.slot_item=map;m.slot_item.map_post_present=true;m.slot_item.map_post=1;assert(!encode_gameplay779(m,packet,payload));
     m.slot_item={1,1,false};m.slot_item.dyed_color_present=true;m.slot_item.dyed_color=0xff0000;
     assert(encode_gameplay779(m,packet,payload)&&payload==Bytes({0,1,0,9,0,0,1,0,9,0,1,1,1,1,48,0x23,0xf6,0x59,0x27,0}));
     m.slot_item.dyed_color=0x1000000;assert(!encode_gameplay779(m,packet,payload));

     m.slot_item={1442,1,false};m.slot_item.banner_present=true;m.slot_item.banner_layers={{17,14}};
     assert(!encode_gameplay779(m,packet,payload));m.slot_item.banner_hash_known=true;m.slot_item.banner_hash=0x641075e5;
     assert(encode_gameplay779(m,packet,payload)&&payload==Bytes({0,1,0,9,0,0,1,0,9,0,1,0xa2,11,1,1,75,0x64,0x10,0x75,0xe5,0}));
     GameplayEvent clone{};clone.kind=EventKind::click_slot;clone.container=16;clone.state=1;clone.slot=2;clone.cartography_menu=true;clone.cartography_take_verified=true;
     clone.craft_grid[0]=map;clone.craft_grid[1]={1407,3,true};clone.slot_item=map;clone.slot_item.count=2;
     assert(encode_gameplay779(clone,packet,payload)&&packet==18&&payload==Bytes({16,1,0,2,0,0,3,0,0,0,0,1,1,0xff,10,2,0,0,0,2,0,1,0xee,9,2,1,49,0x1e,0x13,0x29,0x48,0}));
     clone.slot_item.map_id=43;assert(!encode_gameplay779(clone,packet,payload));
    }
    {GameplayEvent stone{};stone.kind=EventKind::click_slot;stone.container=8;stone.state=1;stone.slot=1;stone.stonecut_menu=true;stone.stonecut_result_verified=true;stone.craft_input={7,3,true};stone.slot_item={9,2,true};stone.stack_limit=64;
     assert(encode_gameplay779(stone,id,out)&&id==18&&out==Bytes({8,1,0,1,0,0,1,0,0,1,7,2,0,0,1,9,2,0,0}));
    }
    {Gameplay bookgame;GameplayWire779 adapter;bookgame.spawn({0,1,0});
     Bytes opening;put_var(opening,7);put_var(opening,18);plain(opening,"Lectern");
     assert(adapter.apply(61,opening,bookgame)==GameplayWireResult::handled);
     Bytes content;put_var(content,7);put_var(content,1);put_var(content,1);put_var(content,1);put_var(content,1397);put_var(content,1);put_var(content,0);put_var(content,58);
     const char* text="09526177207469746c65010a53616665207469746c650e4e65757472616c20617574686f72010208000c4e65757472616c20706167650008000852617720706167650108000d46696c7465726564207061676501";
     auto digit=[](char c){return c<='9'?c-'0':c-'a'+10;};while(*text){content.push_back(uint8_t(digit(text[0])*16+digit(text[1])));text+=2;}
     content.push_back(0);assert(adapter.apply(19,content,bookgame)==GameplayWireResult::handled&&bookgame.lectern_container());
     const auto* book=bookgame.lectern_book();assert(book&&book->written&&book->title=="Safe title"&&book->author=="Neutral author"&&book->pages==std::vector<std::string>({"Neutral page","Filtered page"})&&bookgame.slots()[0].hashable());
     const auto& observed=bookgame.slots()[0];uint32_t title=0,p1=0,p2=0,expected=0;std::string_view safe_title="Safe title",filtered_page="Filtered page";
     assert(book_filterable_hash("Raw title",&safe_title,title)&&book_filterable_hash("Neutral page",nullptr,p1)&&book_filterable_hash("Raw page",&filtered_page,p2));
     assert(written_literal_book_hash(title,"Neutral author",1,{p1,p2},true,expected)&&observed.book_hash==expected);
    }
    {Gameplay bookgame;GameplayWire779 adapter;bookgame.spawn({0,1,0});Bytes content;
     put_var(content,0);put_var(content,1);put_var(content,46);
     for(unsigned i=0;i<46;++i)if(i==9){put_var(content,1);put_var(content,1396);put_var(content,1);put_var(content,0);put_var(content,57);
         put_var(content,1);put_string(content,"Neutral page",3072);content.push_back(0);
     }else content.push_back(0);
     content.push_back(0);assert(adapter.apply(19,content,bookgame)==GameplayWireResult::handled);
     const auto& observed=bookgame.slots()[9];assert(observed.book&&observed.book_hash_known&&observed.book_hash==0xfaa48126u&&observed.hashable()&&observed.book->editable);
     GameplayEvent move{};move.kind=EventKind::click_slot;move.container=0;move.state=1;move.slot=9;move.slot_item=observed;move.stack_limit=1;
     assert(encode_gameplay779(move,id,out)&&id==18);
     const Bytes checksum{57,0xfa,0xa4,0x81,0x26};assert(std::search(out.begin(),out.end(),checksum.begin(),checksum.end())!=out.end());
     GameplayEvent edit{};edit.kind=EventKind::edit_book;edit.slot=0;edit.slot_item=observed;edit.book_pages={"line\nnext",u8"Grüße"};
     Bytes expected{0,2};put_string(expected,edit.book_pages[0],3072);put_string(expected,edit.book_pages[1],3072);expected.push_back(0);
     assert(encode_gameplay779(edit,id,out)&&id==24&&out==expected);
     edit.slot=40;edit.mode=1;edit.text="Title";expected[0]=40;expected.back()=1;put_string(expected,"Title",96);
     assert(encode_gameplay779(edit,id,out)&&id==24&&out==expected);
     edit.slot=9;assert(!encode_gameplay779(edit,id,out));edit.slot=0;edit.text.clear();assert(!encode_gameplay779(edit,id,out));

    }
    {Gameplay items;GameplayWire779 adapter;items.spawn({0,1,0});Bytes content;
     put_var(content,0);put_var(content,2);put_var(content,46);
     for(unsigned i=0;i<46;++i){
         if(i==9)raw_slot(content,1396,1);
         else if(i==10){put_var(content,1);put_var(content,900);put_var(content,1);put_var(content,0);put_var(content,26);fp(content,1.5f);content.push_back(1);put_string(content,"minecraft:example",192);}
         else if(i==11){put_var(content,1);put_var(content,900);put_var(content,1);put_var(content,0);put_var(content,54);content.insert(content.end(),{0,1});be(content,0x123456,4);content.insert(content.end(),{0,0});}
         else content.push_back(0);
     }
     content.push_back(0);assert(adapter.apply(19,content,items)==GameplayWireResult::handled);
     const auto& default_book=items.slots()[9];assert(default_book.book_default_content&&default_book.book->editable&&default_book.book_hash==0xc574b4c8u&&default_book.hashable());
     GameplayEvent move{};move.kind=EventKind::click_slot;move.container=0;move.state=2;move.slot=9;move.slot_item=default_book;move.stack_limit=1;
     assert(encode_gameplay779(move,id,out)&&id==18&&out==Bytes({0,2,0,9,0,0,1,0,9,0,1,0xf4,10,1,0,0}));
     const auto& cooldown=items.slots()[10];uint32_t expected=0;
     assert(use_cooldown_component_hash(1.5f,"minecraft:example",expected)&&cooldown.use_cooldown_present&&cooldown.use_cooldown_hash==expected&&cooldown.hashable());
     Bytes packet;put_string(packet,"minecraft:example",192);put_var(packet,20);assert(adapter.apply(23,packet,items)==GameplayWireResult::handled&&items.item_cooldown_ticks(cooldown)==20);
     const auto& potion=items.slots()[11];assert(simple_potion_contents_hash({},true,0x123456,expected)&&potion.potion_present&&!potion.potion_base_present&&potion.potion_color==0x123456&&potion.potion_hash==expected&&potion.hashable());
    }
    {Gameplay g;GameplayWire779 wire;g.spawn({0,1,0});wire.set_local_entity_id(1);
     Bytes ability{0};fp(ability,.05f);fp(ability,.1f);assert(wire.apply(66,ability,g)==GameplayWireResult::handled);
     Bytes use{1,8,0,3,255};assert(wire.apply(102,use,g)==GameplayWireResult::handled);
     auto movement=wire.observed_movement(true,true,0);assert(movement.using_item_known&&movement.using_item&&movement.active_use_hand==1);
     Bytes attrs{1,4};for(auto pair:std::array<std::pair<uint32_t,double>,4>{{{30,2.0},{25,.6},{37,.4},{33,2.5}}}){put_var(attrs,pair.first);dp(attrs,pair.second);put_var(attrs,0);}
     assert(wire.apply(135,attrs,g)==GameplayWireResult::handled);movement=wire.observed_movement(true,true,0);
     assert(movement.scale_known&&movement.scale==2&&movement.movement_efficiency_known&&movement.movement_efficiency==.6&&movement.water_movement_efficiency_known&&movement.water_movement_efficiency==.4&&(movement.known&16)&&movement.step==2.5);

     use[3]=0;assert(wire.apply(102,use,g)==GameplayWireResult::handled);movement=wire.observed_movement(true,true,0);assert(movement.using_item_known&&!movement.using_item&&movement.active_use_hand==-1);
     Bytes sleep{1,6,20,2,255};assert(wire.apply(102,sleep,g)==GameplayWireResult::handled);movement=wire.observed_movement(true,true,0);assert(movement.sleeping_known&&movement.sleeping);
     sleep[3]=0;assert(wire.apply(102,sleep,g)==GameplayWireResult::handled);movement=wire.observed_movement(true,true,0);assert(movement.sleeping_known&&!movement.sleeping);
     assert(wire.apply(136,Bytes{1,7,1,80,0},g)==GameplayWireResult::handled&&wire.apply(136,Bytes{1,14,0,80,0},g)==GameplayWireResult::handled);
     movement=wire.observed_movement(true,true,0);assert(movement.jump_boost_level==2&&movement.blindness);
     assert(wire.apply(80,Bytes{1,7},g)==GameplayWireResult::handled&&wire.apply(80,Bytes{1,14},g)==GameplayWireResult::handled);movement=wire.observed_movement(true,true,0);assert(!movement.jump_boost_level&&!movement.blindness);


    }
    {Gameplay g;GameplayWire779 wire;g.spawn({0,1,0});wire.set_local_entity_id(1);
     Bytes horse{55};horse.insert(horse.end(),16,0);put_var(horse,68);dp(horse,0);dp(horse,64);dp(horse,0);horse.insert(horse.end(),{0,0,0,0,0});
     assert(wire.apply(1,horse,g)==GameplayWireResult::handled);
     assert(wire.apply(110,Bytes{55,1,1},g)==GameplayWireResult::handled);
     auto cap=wire.mount_capabilities(g);assert(cap.vehicle==55&&cap.kind==1&&!cap.jump&&!cap.inventory);
     assert(wire.apply(102,Bytes{55,17,8,1,255},g)==GameplayWireResult::handled);
     assert(!wire.mount_capabilities(g).inventory);
     assert(wire.apply(102,Bytes{55,18,0,2,255},g)==GameplayWireResult::handled);
     cap=wire.mount_capabilities(g);assert(cap.inventory&&!cap.jump);
     Bytes saddle{55,7};raw_slot(saddle,972,1);assert(wire.apply(105,saddle,g)==GameplayWireResult::handled);
     cap=wire.mount_capabilities(g);assert(cap.inventory&&cap.jump);
     assert(wire.apply(110,Bytes{55,2,2,1},g)==GameplayWireResult::handled);
     cap=wire.mount_capabilities(g);assert(cap.inventory&&!cap.jump);
     assert(wire.apply(110,Bytes{55,0},g)==GameplayWireResult::handled);cap=wire.mount_capabilities(g);assert(cap.vehicle==-1&&!cap.inventory&&!cap.jump);
     assert(wire.apply(43,Bytes{4,1,0,0,0,55},g)==GameplayWireResult::handled&&g.mount_container()&&g.mount_columns()==1);
     Bytes content{4,11,41};content.insert(content.end(),42,0);assert(wire.apply(19,content,g)==GameplayWireResult::handled&&g.container_state()==11);
     assert(wire.apply(43,Bytes{4,6,0,0,0,55},g)==GameplayWireResult::malformed&&g.mount_container());
     assert(wire.apply(43,Bytes{4,1,0,0,0,56},g)==GameplayWireResult::unsupported&&g.mount_container());
    }
    {Gameplay g;GameplayWire779 wire;g.spawn({0,1,0});Bytes packet;
     auto pos=[](int x,int y,int z){return ((uint64_t(x)&0x3ffffff)<<38)|((uint64_t(z)&0x3ffffff)<<12)|(uint64_t(y)&4095);};
     put_var(packet,42);be(packet,pos(-5,-54,7),8);packet.push_back(4);
     assert(wire.apply(6,packet,g,100)==GameplayWireResult::handled);
     const auto observed=wire.block_destruction().at(42);assert(observed.stage==4&&observed.pos.x==-5&&observed.pos.y==-54&&observed.pos.z==7&&observed.observed_ms==100);
     auto cut=packet;cut.pop_back();assert(wire.apply(6,cut,g,200)==GameplayWireResult::unsupported&&wire.block_destruction().at(42).stage==4);
     packet.back()=255;assert(wire.apply(6,packet,g,300)==GameplayWireResult::handled&&wire.block_destruction().empty());
     packet.back()=9;assert(wire.apply(6,packet,g,400)==GameplayWireResult::handled);assert(wire.reset_dimension(0)&&wire.block_destruction().empty());
    }
    {Gameplay g;GameplayWire779 wire;g.spawn({0,1,0});Bytes packet{0};put_var(packet,1);put_var(packet,46);
     auto patch=[&](uint32_t item,uint32_t comp){put_var(packet,1);put_var(packet,item);put_var(packet,1);put_var(packet,0);put_var(packet,comp);};
     for(unsigned i=0;i<46;++i){
         if(i==9){patch(900,52);put_var(packet,2);put_var(packet,2);put_var(packet,1);put_var(packet,0);put_var(packet,0);put_var(packet,3);put_var(packet,2);put_var(packet,0);put_var(packet,0);}
         else if(i==10){patch(900,78);put_var(packet,2);packet.push_back(0);packet.push_back(1);put_var(packet,4);put_var(packet,3);put_var(packet,0);put_var(packet,0);}
         else if(i==11){patch(900,84);put_var(packet,1);}
         else if(i==12){patch(900,70);packet.push_back(1);put_string(packet,"minecraft:overworld",192);be(packet,(uint64_t(12)<<38)|((uint64_t(-21)&0x3ffffff)<<12)|(uint64_t(-54)&4095),8);packet.push_back(1);}
         else if(i==13)raw_slot(packet,8,2);
         else if(i==14){patch(900,24);fp(packet,1.5f);put_var(packet,1);packet.push_back(1);put_var(packet,1);packet.push_back(1);put_var(packet,2);put_var(packet,2);put_var(packet,3);fp(packet,10);packet.push_back(0);}
         else if(i==15){patch(900,32);put_var(packet,4);packet.insert(packet.end(),{0,0,0,0,1,1,1,0,0,0});}
         else if(i==16){patch(900,36);put_var(packet,1);put_var(packet,2);}
         else if(i==17){patch(900,5);packet.insert(packet.end(),{1,0});fp(packet,1);}
         else if(i==18){put_var(packet,1);put_var(packet,900);put_var(packet,0);put_var(packet,1);put_var(packet,5);}
         else if(i==19){patch(900,22);packet.insert(packet.end(),{10,0});}
         else if(i==20){patch(900,80);put_var(packet,1);put_var(packet,1);put_var(packet,5);put_var(packet,10);}
         else if(i==21){patch(900,119);for(int line=0;line<4;++line)plain(packet,"line");packet.insert(packet.end(),{0,15,0});}
         else if(i==22){patch(900,15);put_var(packet,1);packet.insert(packet.end(),{1,0});put_string(packet,"minecraft:mineable/pickaxe",192);packet.push_back(1);put_var(packet,1);put_string(packet,"axis",256);packet.push_back(1);put_string(packet,"y",256);packet.insert(packet.end(),{0,0,0});}
         else packet.push_back(0);
     }
     packet.push_back(0);assert(wire.apply(19,packet,g)==GameplayWireResult::handled);
     for(unsigned i=9;i<=11;++i)assert(g.slots()[i].item==900&&!g.slots()[i].hashable());
     const auto& lodestone=g.slots()[12];assert(lodestone.lodestone&&lodestone.lodestone_hash_known&&lodestone.hashable()&&lodestone.lodestone_hash==0xe050a221u);
     assert(lodestone.lodestone->pos.x==12&&lodestone.lodestone->pos.y==-54&&lodestone.lodestone->pos.z==-21&&lodestone.lodestone->tracked);
     assert(g.slots()[13].item==8&&g.slots()[13].count==2);
     for(unsigned i=14;i<=16;++i)assert(g.slots()[i].item==900&&!g.slots()[i].hashable());
     const auto& fx=g.slots()[17];assert(fx.use_effects_present&&fx.use_effects_hash_known&&fx.use_effects_hash==0x9619e224u&&fx.hashable());
     assert(g.slots()[18].use_effects_removed&&g.slots()[18].hashable());
     for(unsigned i=19;i<=22;++i)assert(g.slots()[i].item==900&&!g.slots()[i].hashable());
     Bytes bad=packet;bad.pop_back();assert(wire.apply(19,bad,g)!=GameplayWireResult::handled&&!g.player_inventory_known());
    }
    {Gameplay names;GameplayWire779 adapter;names.spawn({0,1,0});Bytes content;
     put_var(content,0);put_var(content,1);put_var(content,46);
     for(unsigned i=0;i<46;++i)if(i==9){put_var(content,1);put_var(content,900);put_var(content,1);put_var(content,0);put_var(content,6);plain(content,"Grüße \xed\xa0\xbd\xed\xb8\x80");}else content.push_back(0);
     content.push_back(0);assert(adapter.apply(19,content,names)==GameplayWireResult::handled);
     const auto& item=names.slots()[9];const std::string name=u8"Grüße 😀";
     assert(item.hashable()&&(item.extra_component_flags&1)&&std::string(item.custom_name.data(),item.custom_name_length)==name);
     uint32_t hash=0;assert(book_text_hash(name,hash));GameplayEvent move{};move.kind=EventKind::click_slot;move.container=0;move.state=1;move.slot=9;move.slot_item=item;move.stack_limit=1;
     assert(encode_gameplay779(move,id,out)&&id==18);
     Bytes expected{6};be(expected,hash,4);assert(std::search(out.begin(),out.end(),expected.begin(),expected.end())!=out.end());
     GameplayEvent rename{};rename.kind=EventKind::anvil_rename;rename.container=2;rename.text=name;
     expected.clear();put_string(expected,name,150);assert(encode_gameplay779(rename,id,out)&&id==49&&out==expected);
     rename.text.clear();assert(encode_gameplay779(rename,id,out)&&out==Bytes{0});
    }
    {Gameplay armor;GameplayWire779 adapter;armor.spawn({0,1,0});
     armor.set_trim_queries([](void*,uint32_t id,std::string& n){if(id)return false;n="minecraft:gold";return true;},[](void*,uint32_t id,std::string& n){if(id)return false;n="minecraft:sentry";return true;});
     Bytes content;put_var(content,0);put_var(content,1);put_var(content,46);
     for(unsigned i=0;i<46;++i)if(i==9){put_var(content,1);put_var(content,1);put_var(content,1);put_var(content,0);put_var(content,59);put_var(content,1);put_var(content,1);}else content.push_back(0);
     content.push_back(0);assert(adapter.apply(19,content,armor)==GameplayWireResult::handled);
     const auto& observed=armor.slots()[9];assert(observed.trim_present&&observed.trim_hash_known&&observed.trim_hash==0x8c9319e2u&&observed.hashable());
     Bytes entity;put_var(entity,42);entity.insert(entity.end(),16,0);put_var(entity,5);dp(entity,0);dp(entity,64);dp(entity,0);entity.insert(entity.end(),{0,0,0,0});put_var(entity,0);
     assert(adapter.apply(1,entity,armor)==GameplayWireResult::handled);Bytes equipment{42,0x85};
     put_var(equipment,1);put_var(equipment,1103);equipment.insert(equipment.end(),{1,0,59,1,2,4});
     put_var(equipment,1);put_var(equipment,1104);equipment.insert(equipment.end(),{1,0,59,2,3});
     assert(adapter.apply(105,equipment,armor)==GameplayWireResult::handled);
     const auto* meta=adapter.survival(42);assert(meta&&(meta->equipment_known&0x30)==0x30);
     assert(meta->equipment[5].item==1103&&meta->equipment[5].trim_present&&meta->equipment[5].trim_material==0&&meta->equipment[5].trim_pattern==1&&!meta->equipment[5].trim_hash_known);
     assert(meta->equipment[4].item==1104&&meta->equipment[4].trim_present&&meta->equipment[4].trim_material==1&&meta->equipment[4].trim_pattern==2);

    }
    {Gameplay recipe;GameplayWire779 adapter;recipe.spawn({0,1,0});Bytes settings{1,0,0,1,1,1,0,0};
     assert(adapter.apply(78,settings,recipe)==GameplayWireResult::handled&&adapter.recipe_book_settings().known&&adapter.recipe_book_settings().open[0]&&adapter.recipe_book_settings().filtering[1]&&!adapter.recipe_book_settings().open[3]);
     settings.back()=2;assert(adapter.apply(78,settings,recipe)==GameplayWireResult::unsupported&&adapter.recipe_book_settings().open[0]);
    }
    {Gameplay view;GameplayWire779 adapter;assert(view.spawn({1,64,2}));adapter.set_local_entity_id(1);
     Bytes rotation;fp(rotation,90);rotation.push_back(0);fp(rotation,15);rotation.push_back(0);
     assert(adapter.apply(75,rotation,view)==GameplayWireResult::handled&&std::abs(view.player().yaw-90)<1e-4&&std::abs(view.player().pitch-15)<1e-4);
     Bytes target{1};dp(target,1);dp(target,65.62);dp(target,12);target.push_back(0);
     assert(adapter.apply(73,target,view)==GameplayWireResult::handled&&std::abs(view.player().yaw)<1e-4);
     assert(adapter.apply(96,Bytes{7},view)==GameplayWireResult::handled&&adapter.camera_entity_id()==7);
     assert(adapter.apply(96,Bytes{1},view)==GameplayWireResult::handled&&adapter.camera_entity_id()==-1);
     Bytes death{1};plain(death,"Neutral death");assert(adapter.apply(70,death,view)==GameplayWireResult::handled&&adapter.death_message()=="Neutral death");
     Bytes health;fp(health,20);put_var(health,20);fp(health,5);assert(adapter.apply(107,health,view)==GameplayWireResult::handled&&adapter.death_message().empty());
    }
    {ParticleEvent779 particle;Bytes old{0,1};dp(old,1);dp(old,64);dp(old,-2);fp(old,.1f);fp(old,.2f);fp(old,.3f);fp(old,.4f);be(old,12,4);put_var(old,60);
     assert(decode_particle779(old,particle,774)&&particle.options.type==72&&particle.count==12&&particle.randomization==0&&particle.always_show&&std::abs(particle.speed.z-.4)<1e-5);
     old.pop_back();assert(!decode_particle779(old,particle,774)&&particle.count==12);
    }
    {Gameplay old;GameplayWire779 adapter;old.spawn({0,1,0});adapter.set_local_entity_id(1);assert(adapter.set_protocol(774));
     Bytes metadata;put_var(metadata,1);metadata.insert(metadata.end(),{6,20,1,30,22,2,31,36});fp(metadata,0);fp(metadata,0);fp(metadata,0);fp(metadata,1);metadata.push_back(255);
     assert(adapter.apply(102,metadata,old)==GameplayWireResult::handled);const auto* m=adapter.survival(1);
     assert(m&&m->visual.pose_known&&m->visual.pose==1&&m->scalar_metadata(30)->serializer==23&&m->scalar_metadata(30)->value==2&&m->scalar_metadata(31)->serializer==40&&m->scalar_metadata(31)->quaternion[3]==1);
    }
    {Gameplay displays;GameplayWire779 adapter;displays.spawn({0,1,0});
     auto spawn=[&](uint32_t id,uint32_t type,uint32_t data){Bytes b;put_var(b,id);b.insert(b.end(),16,0);put_var(b,type);dp(b,0);dp(b,64);dp(b,0);b.insert(b.end(),{0,0,0,0});put_var(b,data);assert(adapter.apply(1,b,displays)==GameplayWireResult::handled);};
     spawn(1,52,7);assert(adapter.survival(1)->spawn_block_state_known&&adapter.survival(1)->spawn_block_state==7);
     spawn(2,75,0);Bytes item;put_var(item,2);item.insert(item.end(),{13,40});fp(item,0);fp(item,0);fp(item,0);fp(item,1);
     item.insert(item.end(),{23,7});raw_slot(item,9,1);item.push_back(255);assert(adapter.apply(102,item,displays)==GameplayWireResult::handled);
     const auto* md=adapter.survival(2);assert(md->item_metadata_known&&md->item_metadata_index==23&&md->item_metadata.item==9&&md->scalar_metadata(13)->quaternion[3]==1);
     spawn(3,137,0);Bytes text;put_var(text,3);text.insert(text.end(),{23,5});plain(text,"Neutral display");text.push_back(255);
     assert(adapter.apply(102,text,displays)==GameplayWireResult::handled&&adapter.survival(3)->display_text=="Neutral display");
     spawn(5,161,0);Bytes avatar{5,6,20,5,255};assert(adapter.apply(102,avatar,displays)==GameplayWireResult::handled);
     Bytes props{5,1,30};dp(props,2);put_var(props,0);assert(adapter.apply(135,props,displays)==GameplayWireResult::handled);
     const auto avatar_entity=displays.entities().back();assert(avatar_entity.id==5);
     Box bounds;double eye=0;assert(adapter.verified_avatar_camera_bounds(avatar_entity,true,bounds,eye)&&std::abs(bounds.max_y-3)<1e-8&&std::abs(eye-2.54)<1e-8);
     assert(adapter.verified_avatar_bounds(avatar_entity,true,bounds)&&std::abs(bounds.max_x-.6)<1e-8);
     avatar[3]=2;assert(adapter.apply(102,avatar,displays)==GameplayWireResult::handled&&adapter.verified_avatar_camera_bounds(avatar_entity,true,bounds,eye)&&bounds.max_y==.2&&eye==.2);
     avatar[3]=7;assert(adapter.apply(102,avatar,displays)==GameplayWireResult::handled&&adapter.verified_avatar_camera_bounds(avatar_entity,true,bounds,eye)&&bounds.max_y==.2&&eye==1.62&&!adapter.verified_avatar_bounds(avatar_entity,true,bounds));
     spawn(4,96,2);Bytes art{4,8,12,2,9,34,2,255};assert(adapter.apply(102,art,displays)==GameplayWireResult::handled&&adapter.survival(4)->scalar_metadata(9)->value==1&&adapter.survival(4)->spawn_data==2);
     art={4,9,34,0,255};assert(adapter.apply(102,art,displays)==GameplayWireResult::unsupported&&!adapter.survival(4)->metadata_reliable);
    }
    Gameplay gp;GameplayWire779 wire;gp.spawn({.5,1,.5});
    using W=GameplayWireResult;
    Bytes b;put_var(b,9);b.insert(b.end(),16,0);put_var(b,7);
    dp(b,1);dp(b,2);dp(b,3);b.push_back(0);b.push_back(4);b.push_back(64);b.push_back(0);put_var(b,0);
    assert(wire.apply(1,b,gp)==W::handled&&gp.entities().size()==1&&gp.entities()[0].yaw==90);
    b.clear();put_var(b,9);put_var(b,1);be(b,4096,2);be(b,0xffff,2);be(b,8192,2);
    assert(wire.apply(55,b,gp)==W::handled&&gp.entities()[0].position.x==2&&gp.entities()[0].position.z==5);
    b.push_back(0);assert(wire.apply(55,b,gp)==W::malformed&&gp.entities()[0].position.x==2);
    b.clear();put_var(b,9);put_var(b,4);b.push_back(1);put_var(b,2);be(b,2048,2);be(b,0,2);be(b,0,2);put_var(b,3);be(b,2048,2);be(b,0,2);be(b,0,2);b.push_back(128);b.push_back(0);
    assert(wire.apply(56,b,gp)==W::handled&&gp.entities()[0].position.x==3&&gp.entities()[0].yaw==180);
    b={9,4,2};assert(wire.apply(128,b,gp)==W::handled&&gp.pickup_notice().known&&gp.pickup_notice().amount==2);
    assert(gp.entities().size()==1); // partial pickup notification does not prove removal
    b={9,4,0};assert(wire.apply(128,b,gp)==W::malformed&&gp.pickup_notice().amount==2);
    b={1,9};assert(wire.apply(79,b,gp)==W::handled&&gp.entities().empty());
    // Exact neutral public STREAM_CODEC fixtures from installed 26.4.1.
    assert(gp.upsert_entity({300,74,{0,0,0},0,0}));
    auto hex=[](const char* s){Bytes b;while(*s){auto v=[](char c){return c<='9'?c-'0':c-'a'+10;};b.push_back(uint8_t(v(s[0])*16+v(s[1])));s+=2;}return b;};
    b=hex("ac02f93fbffebffe");assert(wire.apply(104,b,gp)==W::handled&&gp.entities()[0].velocity_known);
    Vec3 motion=gp.entities()[0].velocity;
    assert(std::abs(motion.x-.125)<.0001&&std::abs(motion.y+.25)<.0001&&std::abs(motion.z-.5)<.0001);
    assert(wire.apply(2,b,gp)==W::handled&&std::abs(gp.entities()[0].velocity.x-.25)<.0002);
    b=hex("ac02fc7f00017ffd04");assert(wire.apply(104,b,gp)==W::handled);
    motion=gp.entities()[0].velocity;assert(std::abs(motion.x+4)<.002&&std::abs(motion.y-8)<.002&&std::abs(motion.z+16)<.002);
    b.pop_back();assert(wire.apply(104,b,gp)==W::malformed&&gp.entities()[0].velocity.z==motion.z);
    b={0xac,2,0};assert(wire.apply(104,b,gp)==W::handled&&gp.entities()[0].velocity.z==0);
    b=hex("ac02003ff40000000000004004000000000000c00e00000000000041a0000040a000004234000001");
    assert(wire.apply(36,b,gp)==W::handled&&gp.entities()[0].position.x==1.25&&gp.entities()[0].position.z==-3.75&&gp.entities()[0].head_yaw==45&&gp.entities()[0].on_ground);
    b=hex("ac0201023ff40000000000004004000000000000c00e000000000000003ff80000000000004006000000000000c00c000000000000020041a0000040a000004234000000");
    assert(wire.apply(36,b,gp)==W::handled&&gp.entities()[0].position.x==1.5&&gp.entities()[0].position.z==-3.5&&!gp.entities()[0].on_ground);
    b.pop_back();assert(wire.apply(36,b,gp)==W::malformed&&gp.entities()[0].position.x==1.5);
    assert(gp.remove_entity(300));
    b={8};assert(wire.apply(108,b,gp)==W::handled&&gp.selected_slot()==8);
    b.clear();put_var(b,2);raw_slot(b,4,3);
    assert(wire.apply(111,b,gp)==W::handled&&gp.player_inventory_slot_known(38)&&gp.player_inventory()[38].count==3);
    assert(!gp.player_inventory_known()&&!gp.player_inventory_slot_known(37));
    b.clear();put_var(b,36);raw_slot(b,6,1);
    assert(wire.apply(111,b,gp)==W::handled&&gp.player_inventory_slot_known(8)&&gp.player_inventory()[8].item==6);
    b={41,0};assert(wire.apply(111,b,gp)==W::unsupported);
    b.clear();fp(b,18.5f);put_var(b,15);fp(b,1.25f);assert(wire.apply(107,b,gp)==W::handled&&wire.vitals().known&&wire.vitals().health==18.5f);
    assert(wire.apply(106,{0x3e,0x80,0,0,7,123},gp)==W::handled&&wire.vitals().experience_known&&wire.vitals().experience_level==7&&wire.vitals().experience_total==123&&wire.vitals().experience_progress==.25f);
    assert(wire.apply(106,{0x3e,0x80,0,0,7},gp)==W::malformed&&wire.vitals().experience_total==123);
    assert(wire.apply(107,b,gp)==W::handled&&wire.vitals().experience_known);
    b.clear();plain(b,"hello");b.push_back(0);assert(wire.apply(125,b,gp)==W::handled&&gp.chat_history().back()=="hello");
    b.clear();plain(b,"server greeting");put_var(b,1);plain(b,"Server");b.push_back(0);
    assert(wire.apply(34,b,gp)==W::handled&&gp.chat_history().back()=="Server: server greeting");
    b.clear();put_var(b,0);b.insert(b.end(),16,0);put_var(b,0);b.push_back(1);b.insert(b.end(),256,7);
    put_string(b,"signed greeting",256);b.insert(b.end(),16,0);put_var(b,0);b.push_back(0);put_var(b,0);put_var(b,1);plain(b,"Player");b.push_back(0);
    ChatSignature779 sig{};bool signed_message=false;assert(player_chat_signature779(b,sig,signed_message)&&signed_message&&sig[255]==7);
    assert(wire.apply(67,b,gp)==W::handled&&wire.chat_visible()&&gp.chat_history().back()=="[unverified] Player: signed greeting");
    b.clear();put_var(b,0);put_var(b,4);put_var(b,46);
    for(int i=0;i<46;++i)raw_slot(b,i==9?2:0,i==9?64:0);
    raw_slot(b,0,0);
    assert(wire.apply(19,b,gp)==W::handled&&gp.container_id()==0&&gp.slots()[9].count==64);
    Transport tx;gp.set_emitter(emit,&tx);
    BlockHit dig{true,{0,1,1},Face::north,{.5,1.5,1},1};
    assert(gp.dig(EventKind::dig_start,dig)&&gp.pending_block_actions()==1);
    assert(wire.apply(5,{2},gp)==W::ignored&&gp.pending_block_actions()==1);
    assert(wire.apply(5,{1,0},gp)==W::malformed);
    assert(wire.apply(5,{1},gp)==W::handled&&gp.pending_block_actions()==0);
    assert(gp.request_click(9,0,0)&&tx.id==18&&tx.payload==Bytes({0,4,0,9,0,0,1,0,9,0,1,2,64,0,0}));
    assert(gp.slots()[9].count==0&&gp.cursor().count==64&&gp.slot_predicted(9)&&gp.cursor_predicted());
    b.clear();put_var(b,0);put_var(b,5);be(b,9,2);raw_slot(b,0,0);
    assert(wire.apply(21,b,gp)==W::handled&&!gp.slot_predicted(9));
    b.clear();raw_slot(b,2,64);assert(wire.apply(99,b,gp)==W::handled&&gp.cursor().count==64&&!gp.cursor_predicted());
    assert(gp.request_click(10,0,0)&&tx.id==18);

    { Gameplay lobby; GameplayWire779 adapter;
      Bytes contents{0,1,46};contents.insert(contents.end(),36,0);
      // One decorated item with compound name, custom data, lore and glint.
      Bytes item{1,7,4,0,6,10,8,0,4,'t','e','x','t',0,1,'X',0,0,10,0,11,1,8,0,1,'Y',21,1};
      contents.insert(contents.end(),item.begin(),item.end());contents.insert(contents.end(),10,0);
      assert(adapter.apply(19,contents,lobby)==W::handled);
      ItemStack stack;bool predicted=false;
      assert(lobby.hotbar_item(0,stack,predicted)&&stack.item==7&&!stack.hashable());
      assert(stack.custom_name_length==1&&stack.custom_name[0]=='X');
      assert(!lobby.request_click(36,0,0));
      // Two flags precede TooltipDisplay's component collection.
      assert(adapter.apply(111,{1,1,7,2,0,18,0,1,1,6,21,1},lobby)==W::handled);
      assert(lobby.hotbar_item(1,stack,predicted)&&stack.item==7&&!stack.hashable());
      assert(adapter.apply(111,{1,1,7,1,0,18,0},lobby)==W::unsupported);
      assert(adapter.last_slot_component()==18&&!lobby.hotbar_item(1,stack,predicted));
    }
    // New unsupported component invalidates an existing authoritative window rather than mutating its state.
    b.clear();put_var(b,0);put_var(b,6);be(b,9,2);put_var(b,1);put_var(b,2);put_var(b,1);put_var(b,0);put_var(b,5);
    assert(wire.apply(21,b,gp)==W::unsupported&&gp.container_state()==5&&gp.slots()[9].count==0);
    b.clear();put_var(b,4);put_var(b,2);plain(b,"Chest");assert(wire.apply(61,b,gp)==W::handled&&wire.container_title()=="Chest");
    b={4,0,2,0,0,0};assert(wire.apply(19,b,gp)==W::handled&&gp.container_id()==4&&gp.slot_count()==2);
    b.clear();put_var(b,0);put_var(b,7);put_var(b,46);
    for(int i=0;i<46;++i)raw_slot(b,i==36?3:0,i==36?5:0);
    raw_slot(b,0,0);
    assert(wire.apply(19,b,gp)==W::handled&&gp.container_id()==4&&gp.slot_count()==2);
    assert(gp.player_inventory_known()&&gp.player_inventory()[36].count==5);
    b.clear();put_var(b,0);put_var(b,8);be(b,36,2);raw_slot(b,3,7);
    assert(wire.apply(21,b,gp)==W::handled&&gp.player_inventory()[36].count==7);
    assert(gp.container_id()==4);
    b={4};assert(wire.apply(18,b,gp)==W::handled&&gp.container_id()==-1);
    assert(gp.player_inventory_known()&&!gp.request_click(36,0,0));
    b.clear();put_var(b,0);raw_slot(b,5,8);
    assert(wire.apply(111,b,gp)==W::handled&&gp.player_inventory()[36].item==5);
    assert(gp.player_inventory_known()&&gp.container_id()==-1);
    // Exact official DataComponentPatch STREAM_CODEC witness: damage7,
    // max damage300, Unit unbreakable, no removals. Observation only; hash
    // projection remains incomplete and cannot authorize click actions.
    b={0,1,7,3,0,3,7,2,0xac,2,4};
    assert(wire.apply(111,b,gp)==W::handled&&gp.player_inventory()[36].damage==7&&gp.player_inventory()[36].max_damage==300&&gp.player_inventory()[36].component_flags==14&&!gp.player_inventory()[36].complete);
    b={0,1,7,1,0,3,7};assert(wire.apply(111,b,gp)==W::handled&&gp.player_inventory()[36].only_damage_patch());
    b={0,1,7,1,1,3,7,13};assert(wire.apply(111,b,gp)==W::handled&&!gp.player_inventory()[36].only_damage_patch()&&gp.player_inventory()[36].unknown_removed);
    b={0,1,7,1,0,3};assert(wire.apply(111,b,gp)==W::malformed&&!gp.player_inventory_slot_known(36));
    // Exact 779 generic_9x1 with storage/player slot count matched. Slot 0
    // is ordinary storage, not crafting; output correction invalidates stale projection.
    b.clear();put_var(b,5);put_var(b,0);plain(b,"Chest");assert(wire.apply(61,b,gp)==W::handled);
    b.clear();put_var(b,5);put_var(b,1);put_var(b,45);
    for(int i=0;i<45;++i)raw_slot(b,i==0?2:0,i==0?3:0);
    raw_slot(b,0,0);assert(wire.apply(19,b,gp)==W::handled&&gp.ordinary_container());
    assert(gp.request_click(0,0,0)&&tx.payload==Bytes({5,1,0,0,0,0,1,0,0,0,1,2,3,0,0}));
    assert(gp.request_click(36,1,0)&&gp.slot_predicted(36)&&gp.cursor().count==2);
    b.clear();put_var(b,5);put_var(b,2);be(b,36,2);raw_slot(b,2,2);
    assert(wire.apply(21,b,gp)==W::handled&&!gp.container_known()&&!gp.request_click(35,0,0));
    assert(gp.player_inventory()[36].count==2&&gp.player_inventory_slot_known(36));
    b.clear();put_var(b,6);put_var(b,15);plain(b,"Furnace");assert(wire.apply(61,b,gp)==W::handled);
    b.clear();put_var(b,6);put_var(b,1);put_var(b,39);
    for(int i=0;i<39;++i)raw_slot(b,i==2?7:0,i==2?3:0);
    raw_slot(b,0,0);assert(wire.apply(19,b,gp)==W::handled&&gp.furnace_container());
    assert(wire.apply(20,{6,0,2,4,0xd2},gp)==W::handled);int32_t prop=0;
    assert(gp.menu_property(2,prop)&&prop==1234&&!gp.menu_property(3,prop));
    assert(wire.apply(20,{5,0,2,0,1},gp)==W::ignored&&gp.menu_property(2,prop)&&prop==1234);
    assert(gp.request_click(2,0,0)&&tx.payload==Bytes({6,1,0,2,0,0,1,0,2,0,1,7,3,0,0}));
    assert(!gp.request_click(1,0,0));
    gp.set_furnace_slot_query([](void*,uint32_t t,size_t slot,uint32_t item){return t==15&&slot==1&&item==7;});
    assert(gp.request_click(1,1,0)&&gp.slots()[1].count==1&&gp.cursor().count==2);
    assert(!gp.request_click(1,0,0)); // same item merge requires registry limit; furnace input accepts arbitrary items
    assert(gp.request_click(30,0,0));
    b.clear();put_var(b,6);put_var(b,2);be(b,30,2);raw_slot(b,7,2);
    assert(wire.apply(21,b,gp)==W::handled&&gp.player_inventory()[36].item==7&&gp.player_inventory()[36].count==2);
    // Server-owned autonomous fuel consumption conflicts with a prior local
    // projection. Do not invent cursor acceptance: require ordinary close /
    // reopen, then new actual full snapshot to authorize collection.
    b.clear();put_var(b,6);put_var(b,3);be(b,1,2);raw_slot(b,0,0);
    assert(wire.apply(21,b,gp)==W::handled&&!gp.container_known()&&!gp.request_click(2,0,0));
    assert(gp.request_close_container()&&!gp.menu_property(2,prop));
    b.clear();put_var(b,7);put_var(b,15);plain(b,"Furnace");assert(wire.apply(61,b,gp)==W::handled);
    b.clear();put_var(b,7);put_var(b,1);put_var(b,39);
    for(int i=0;i<39;++i)raw_slot(b,i==2?7:0,i==2?1:0);
    raw_slot(b,0,0);assert(wire.apply(19,b,gp)==W::handled&&gp.container_known());
    assert(gp.request_click(2,0,0)&&gp.cursor().count==1);
    assert(gp.request_click(30,0,0)&&gp.request_close_container());
    // Fresh authority separate from earlier predicted player slot.
    assert(gp.server_player_inventory_slot(36,{7,2,true}));
    b.clear();put_var(b,8);put_var(b,13);plain(b,"Crafting");assert(wire.apply(61,b,gp)==W::handled);
    b.clear();put_var(b,8);put_var(b,1);put_var(b,46);
    for(int i=0;i<46;++i)raw_slot(b,i==0?419:i>=1&&i<=9&&i!=5?74:0,i==0||(i>=1&&i<=9&&i!=5)?1:0);
    raw_slot(b,0,0);assert(wire.apply(19,b,gp)==W::handled&&gp.table_container()&&!gp.can_take_crafting_result());
    gp.set_craft_table_rule_query([](void*,const std::array<ItemStack,9>& grid,ItemStack result){
        if(result.item!=419||result.count!=1)return false;
        for(size_t i=0;i<9;++i)if(i!=4&&grid[i].item!=74)return false;
        return !grid[4].count;
    });
    assert(gp.can_take_crafting_result()&&gp.request_click(0,0,0)&&gp.cursor().item==419);
    assert(tx.payload==Bytes({8,1,0,0,0,0,9,0,0,0,0,1,0,0,2,0,0,3,0,0,4,0,0,6,0,0,7,0,0,8,0,0,9,0,1,0xa3,3,1,0,0}));
    // Multi-ingredient removal can send an intermediate authoritative recipe
    // result before the final empty output. Do not lose ordinary cursor access.
    b.clear();put_var(b,8);put_var(b,2);be(b,0,2);raw_slot(b,12,1);
    assert(wire.apply(21,b,gp)==W::handled&&gp.container_known()&&!gp.can_take_crafting_result());
    b.clear();put_var(b,8);put_var(b,3);be(b,0,2);raw_slot(b,0,0);
    assert(wire.apply(21,b,gp)==W::handled&&gp.container_known());
    assert(gp.request_click(37,0,0)&&gp.slots()[37].item==419&&gp.request_close_container());
    ItemStack closed_item{};bool closed_projection=false;
    assert(gp.hotbar_item(0,closed_item,closed_projection)&&closed_projection&&closed_item.item==419);
    assert(gp.action_hotbar_item(0,closed_item)&&!gp.player_inventory_slot_known(36));
    assert(gp.server_player_inventory_slot(36,{7,2,true}));
    assert(gp.hotbar_item(0,closed_item,closed_projection)&&!closed_projection&&closed_item.item==7);
    assert(gp.server_player_inventory_slot(36,{7,2,true}));
    // Exact 779 public UpdateRecipes codec witness, property set and one
    // selectable recipe with direct holder set [stone1,cobblestone74] and
    // ItemStackTemplate output367x2. Selection uses filtered server order.
    b=hex("01176d696e6563726166743a6675726e6163655f696e70757402014a0103014a05ef02020000");
    assert(wire.apply(137,b,gp)==W::handled&&gp.recipe_property_accepts("minecraft:furnace_input",74));
    b.clear();put_var(b,9);put_var(b,25);plain(b,"Stonecutter");assert(wire.apply(61,b,gp)==W::handled);
    b.clear();put_var(b,9);put_var(b,1);put_var(b,38);
    for(int i=0;i<38;++i)raw_slot(b,i==0?1:0,i==0?1:0);
    raw_slot(b,0,0);
    assert(wire.apply(19,b,gp)==W::handled&&gp.stonecutter_container()&&gp.stonecut_option_count()==1);
    ItemStack option{};assert(gp.stonecut_option(0,option)&&option.item==367&&option.count==2);
    assert(!gp.request_stonecut_option(1)&&gp.request_stonecut_option(0)&&tx.id==17&&tx.payload==Bytes({9,0}));
    assert(!gp.request_click(1,0,0));b.clear();put_var(b,9);put_var(b,2);be(b,1,2);raw_slot(b,367,2);
    assert(wire.apply(21,b,gp)==W::handled&&gp.request_click(1,0,0)&&gp.cursor().count==2);
    assert(tx.payload==Bytes({9,2,0,1,0,0,2,0,0,0,0,1,0,1,0xef,2,2,0,0}));
    assert(gp.request_click(29,0,0)&&gp.slots()[29].item==367&&gp.request_close_container());
    assert(gp.server_player_inventory_slot(36,{7,2,true}));
    // Exact base potion codec observed (water0100000000, awkward0103000000)
    // with local official HashOps oracle. Brewing menu uses current property
    // sets, exact bottle cap, and actual authoritative server output.
    gp.set_recipe_catalog({{"minecraft:brewing_inputs",{1295}},{"minecraft:brewing_reagents",{1293}}},{});
    gp.set_potion_hash_query([](void*,uint32_t id,uint32_t&h){if(id==0){h=0x4e27b9a3;return true;}if(id==3){h=0xc414722c;return true;}return false;});
    gp.set_furnace_slot_query([](void*,uint32_t t,size_t slot,uint32_t item){return t==12&&slot==4&&item==1298;});
    b.clear();put_var(b,10);put_var(b,12);plain(b,"Brewing");assert(wire.apply(61,b,gp)==W::handled);
    b.clear();put_var(b,10);put_var(b,1);put_var(b,41);
    for(int i=0;i<41;++i){if(i==32){put_var(b,1);put_var(b,1295);put_var(b,1);put_var(b,0);put_var(b,54);b.insert(b.end(),{1,0,0,0,0});}else raw_slot(b,i==33?1293:i==34?1298:0,i==33||i==34?1:0);}
    raw_slot(b,0,0);assert(wire.apply(19,b,gp)==W::handled&&gp.brewing_container()&&gp.slots()[32].potion_hash_known);
    assert(gp.request_click(32,0,0)&&gp.cursor().potion_id==0&&gp.cursor().hashable());
    assert(gp.request_click(0,0,0)&&gp.slots()[0].potion_present);
    assert(gp.request_click(33,0,0)&&gp.request_click(3,0,0));
    assert(gp.request_click(34,0,0)&&gp.request_click(4,0,0));
    // Server brewed potion correction may invalidate projection; normal fresh
    // actual full snapshot required, no fictitious acceptance.
    b.clear();put_var(b,10);put_var(b,2);be(b,0,2);put_var(b,1);put_var(b,1295);put_var(b,1);put_var(b,0);put_var(b,54);b.insert(b.end(),{1,3,0,0,0});
    assert(wire.apply(21,b,gp)==W::handled&&!gp.container_known()&&gp.slots()[0].potion_id==3&&gp.slots()[0].potion_hash_known);
    assert(gp.request_close_container());assert(gp.server_player_inventory_slot(36,{7,2,true}));
    gp.set_smithing_queries([](void*,size_t s,uint32_t item){return s<3&&item==std::array<uint32_t,3>{1607,1075,1046}[s];},
        [](void*,const std::array<ItemStack,3>& in,ItemStack out){return in[0].item==1607&&in[1].item==1075&&in[2].item==1046&&out.item==1080;});
    b.clear();put_var(b,11);put_var(b,22);plain(b,"Smithing");assert(wire.apply(61,b,gp)==W::handled);
    b.clear();put_var(b,11);put_var(b,1);put_var(b,40);
    for(int i=0;i<40;++i)raw_slot(b,i<4?std::array<uint32_t,4>{1607,1075,1046,1080}[i]:0,i<4?1:0);
    raw_slot(b,0,0);assert(wire.apply(19,b,gp)==W::handled&&gp.smithing_container()&&gp.can_take_smithing_result());
    assert(gp.request_click(3,0,0)&&gp.cursor().item==1080);
    assert(tx.payload==Bytes({11,1,0,3,0,0,4,0,0,0,0,1,0,0,2,0,0,3,0,1,0xb8,8,1,0,0}));
    assert(gp.request_click(31,0,0)&&gp.slots()[31].item==1080&&gp.request_close_container());
    assert(gp.server_player_inventory_slot(36,{7,2,true}));
    // Actual public literal custom-name/repair-cost patch codec. Rename-only
    // requires actual base, explicit typed name, observed output and cost + XP.
    b.clear();put_var(b,12);put_var(b,9);plain(b,"Anvil");assert(wire.apply(61,b,gp)==W::handled);
    b.clear();put_var(b,12);put_var(b,1);put_var(b,39);for(int i=0;i<39;++i)raw_slot(b,i==0?1075:0,i==0?1:0);raw_slot(b,0,0);
    assert(wire.apply(19,b,gp)==W::handled&&gp.anvil_container()&&!gp.can_take_anvil_result());
    assert(wire.apply(106,{0x3e,0x80,0,0,7,123},gp)==W::handled);
    assert(gp.request_anvil_rename("Fixture Tool")&&tx.id==49&&tx.payload==hex("0c4669787475726520546f6f6c"));
    assert(!gp.request_click(2,0,0));
    b.clear();put_var(b,12);put_var(b,2);be(b,2,2);put_var(b,1);put_var(b,1075);
    auto patch=hex("02000608000c4669787475726520546f6f6c1301");b.insert(b.end(),patch.begin(),patch.end());
    assert(wire.apply(21,b,gp)==W::handled&&gp.slots()[2].hashable()&&!gp.can_take_anvil_result());
    assert(wire.apply(20,{12,0,0,0,1},gp)==W::handled&&gp.can_take_anvil_result());
    assert(gp.request_click(2,0,0)&&gp.cursor().item==1075);
    assert(tx.payload==hex("0c02000200000200000000020001b308010206a46680bb135d50d71c00"));
    assert(gp.request_click(30,0,0)&&gp.slots()[30].extra_component_flags==3&&gp.request_close_container());
    assert(gp.server_player_inventory_slot(36,{7,2,true}));
    // Official installed MerchantOffers public STREAM_CODEC neutral fixture;
    // two offers (base3 demand4 mult.25 special-1 =>5; base5 demand2
    // mult.1 special+2 =>8, second cost1 emerald), second initially stocked out.
    b.clear();put_var(b,7);put_var(b,20);plain(b,"Villager");assert(wire.apply(61,b,gp)==W::handled);
    b=hex("0702010300028c0800000000000000010000000a00000005ffffffff3e800000000000044a050002010000018c08010001000000040000000400000007000000023dcccccd0000000202110100");
    assert(wire.apply(54,b,gp)==W::handled);
    b.clear();put_var(b,7);put_var(b,1);put_var(b,39);for(int i=0;i<39;++i)raw_slot(b,0,0);raw_slot(b,0,0);
    assert(wire.apply(19,b,gp)==W::handled&&gp.merchant_container()&&gp.merchant_offer_count()==2);
    gp.set_stack_limit_query([](void*,uint32_t item)->uint32_t{return item==1||item==74||item==1036?64:0;});
    MerchantOfferView trade{};assert(gp.merchant_offer(0,trade)&&trade.adjusted_a==5&&trade.available&&trade.offer.result.count==2);
    assert(gp.merchant_offer(1,trade)&&trade.adjusted_a==8&&!trade.available&&gp.merchant_status().level==2&&gp.merchant_status().xp==17);
    assert(!gp.request_trade_offer(1)&&gp.request_trade_offer(0)&&tx.id==52&&tx.payload==Bytes({0}));
    assert(!gp.can_take_trade_result());
    b.clear();put_var(b,7);put_var(b,2);be(b,0,2);raw_slot(b,1,5);assert(wire.apply(21,b,gp)==W::handled);
    b.clear();put_var(b,7);put_var(b,3);be(b,2,2);raw_slot(b,1036,2);assert(wire.apply(21,b,gp)==W::handled&&gp.can_take_trade_result());
    assert(gp.request_click(2,0,0)&&gp.cursor().item==1036&&gp.cursor().count==2);
    assert(tx.payload==hex("07030002000002000000000200018c08020000"));
    assert(gp.request_click(30,0,0)&&gp.slots()[30].item==1036);
    // Fresh actual offer list with second trade available. Selection itself
    // does not mutate slots; actual two-cost inputs/result must arrive.
    b=hex("0702010300028c0800000000000000010000000a00000005ffffffff3e800000000000044a050002010000018c08010000000000020000000400000007000000023dcccccd0000000202110100");
    assert(wire.apply(54,b,gp)==W::handled);
    // Real fresh full menu content clears earlier no-echo projection; an
    // unrelated offer update does not fabricate acceptance of prior clicks.
    b.clear();put_var(b,7);put_var(b,3);put_var(b,39);for(int i=0;i<39;++i)raw_slot(b,i==30?1036:0,i==30?2:0);raw_slot(b,0,0);
    assert(wire.apply(19,b,gp)==W::handled&&gp.request_trade_offer(1)&&tx.payload==Bytes({1}));
    b.clear();put_var(b,7);put_var(b,4);be(b,0,2);raw_slot(b,74,8);assert(wire.apply(21,b,gp)==W::handled);
    b.clear();put_var(b,7);put_var(b,5);be(b,1,2);raw_slot(b,1036,1);assert(wire.apply(21,b,gp)==W::handled);
    b.clear();put_var(b,7);put_var(b,6);be(b,2,2);raw_slot(b,1,2);assert(wire.apply(21,b,gp)==W::handled&&gp.can_take_trade_result());
    assert(gp.request_click(2,0,0)&&gp.cursor().item==1&&gp.cursor().count==2);
    assert(tx.payload==hex("070600020000030000000001000002000101020000"));
    assert(gp.request_click(31,0,0));
    // Unsupported exact predicate and truncated fresh list invalidate old
    // selectable indices; never silently skip an unknown row.
    b={7,1,1,3,1};assert(wire.apply(54,b,gp)==W::unsupported&&!gp.merchant_offer_count()&&!gp.request_trade_offer(0));
    b={7,0x81};assert(wire.apply(54,b,gp)==W::limit&&!gp.merchant_offer_count());
    assert(gp.request_close_container());assert(!gp.merchant_offer_count());
    assert(gp.server_player_inventory_slot(36,{7,2,true}));
    // Exact 779 enchantment menu data positions and explicit ID17 option.
    // Neutral installed public codec with synthetic registry fixture names.
    gp.set_enchant_item_query([](void*,uint32_t item){return item==1070;});
    gp.set_enchantment_name_query([](void*,uint32_t id,std::string& name){if(id>1)return false;name=id?"fixture:beta":"fixture:alpha";return true;});
    b.clear();put_var(b,13);put_var(b,14);plain(b,"Enchant");assert(wire.apply(61,b,gp)==W::handled);
    b.clear();put_var(b,13);put_var(b,1);put_var(b,38);for(int i=0;i<38;++i)raw_slot(b,i==0?1070:i==1?1037:0,i==0?1:i==1?3:0);raw_slot(b,0,0);
    assert(wire.apply(19,b,gp)==W::handled&&gp.enchanting_container());
    assert(wire.apply(106,{0x3e,0x80,0,0,7,123},gp)==W::handled);
    assert(!gp.request_enchant_option(0));
    assert(wire.apply(20,{13,0,0,0,3},gp)==W::handled);
    assert(wire.apply(20,{13,0,4,0,0},gp)==W::handled);
    assert(wire.apply(20,{13,0,7,0,2},gp)==W::handled);
    assert(gp.request_enchant_option(0)&&tx.id==17&&tx.payload==Bytes({13,0})&&!gp.request_enchant_option(0));
    assert(gp.slots()[0].complete&&gp.slots()[1].count==3); // no local enchant/XP/lapis fabrication
    b.clear();put_var(b,13);put_var(b,2);be(b,0,2);put_var(b,1);put_var(b,1070);put_var(b,1);put_var(b,0);put_var(b,13);b.insert(b.end(),{2,0,2,1,3});
    assert(wire.apply(21,b,gp)==W::handled&&gp.slots()[0].enchant_hash_known&&gp.slots()[0].enchant_hash==0x1db8ae84);
    b.clear();put_var(b,13);put_var(b,3);be(b,1,2);raw_slot(b,1037,2);assert(wire.apply(21,b,gp)==W::handled);
    assert(gp.request_click(0,0,0)&&gp.cursor().enchant_hash==0x1db8ae84);
    assert(tx.payload==hex("0d03000000000100000001ae0801010d1db8ae8400"));
    assert(gp.request_click(29,0,0)&&gp.slots()[29].enchant_present&&gp.request_close_container());assert(gp.server_player_inventory_slot(36,{7,2,true}));
    // Actual public QUICK_CRAFT packet masks and neutral 5-item distribution.
    b.clear();put_var(b,5);put_var(b,0);plain(b,"Chest");assert(wire.apply(61,b,gp)==W::handled);
    b.clear();put_var(b,5);put_var(b,2);put_var(b,45);for(int i=0;i<45;++i)raw_slot(b,0,0);raw_slot(b,1,5);
    assert(wire.apply(19,b,gp)==W::handled&&gp.ordinary_container());gp.set_stack_limit_query([](void*,uint32_t item)->uint32_t{return item==1?64:0;});
    assert(gp.begin_drag(false)&&tx.payload==hex("0502fc190005000101050000"));
    assert(gp.add_drag_slot(0)&&tx.payload==hex("050200000105000101050000"));
    assert(gp.add_drag_slot(0)); // dedup; no additional packet
    assert(gp.add_drag_slot(1)&&gp.end_drag()&&tx.payload==hex("0502fc1902050200000101020000000101010200000101010000"));
    assert(gp.slots()[0].count==2&&gp.slots()[1].count==2&&gp.cursor().count==1);
    assert(gp.begin_drag(true)&&gp.add_drag_slot(2)&&!gp.add_drag_slot(3)&&gp.end_drag());
    assert(gp.slots()[2].count==1&&!gp.cursor().count&&!gp.drag_active());
    // Fresh content and unexpected server mutation during drag: local menu
    // authority is retired and close/reopen required instead of stale end.
    b.clear();put_var(b,5);put_var(b,3);put_var(b,45);for(int i=0;i<45;++i)raw_slot(b,0,0);raw_slot(b,1,5);
    assert(wire.apply(19,b,gp)==W::handled&&gp.begin_drag(false));
    b.clear();put_var(b,5);put_var(b,4);be(b,0,2);raw_slot(b,1,1);
    assert(wire.apply(21,b,gp)==W::handled&&!gp.drag_active()&&!gp.container_known()&&!gp.end_drag());
    assert(gp.request_close_container());assert(gp.server_player_inventory_slot(36,{7,2,true}));
    // Exact local max durability and repair material relation. Actual server
    // output must match ordinary 1/4 material or 12% combine semantics.
    gp.set_anvil_repair_query([](void*,uint32_t base,uint32_t material)->uint32_t{return base==1070&&(material==0||material==1041)?250:0;});
    auto damaged=[&](Bytes& out,uint32_t damage){put_var(out,1);put_var(out,1070);put_var(out,1);put_var(out,0);put_var(out,3);put_var(out,damage);};
    b.clear();put_var(b,14);put_var(b,9);plain(b,"Anvil");assert(wire.apply(61,b,gp)==W::handled);
    b.clear();put_var(b,14);put_var(b,1);put_var(b,39);damaged(b,100);raw_slot(b,1041,1);damaged(b,38);for(int i=3;i<39;++i)raw_slot(b,0,0);raw_slot(b,0,0);
    assert(wire.apply(19,b,gp)==W::handled&&gp.anvil_container());assert(wire.apply(106,{0x3e,0x80,0,0,7,123},gp)==W::handled);
    assert(wire.apply(20,{14,0,0,0,1},gp)==W::handled&&gp.can_take_anvil_result());
    assert(gp.request_click(2,0,0)&&gp.cursor().damage==38&&!gp.slots()[0].count&&!gp.slots()[1].count);
    assert(gp.request_click(30,0,0)&&gp.request_close_container());
    b.clear();put_var(b,15);put_var(b,9);plain(b,"Anvil");assert(wire.apply(61,b,gp)==W::handled);
    b.clear();put_var(b,15);put_var(b,1);put_var(b,39);damaged(b,100);damaged(b,210);damaged(b,30);for(int i=3;i<39;++i)raw_slot(b,0,0);raw_slot(b,0,0);
    assert(wire.apply(19,b,gp)==W::handled&&wire.apply(106,{0x3e,0x80,0,0,7,123},gp)==W::handled);
    assert(wire.apply(20,{15,0,0,0,2},gp)==W::handled&&gp.can_take_anvil_result());
    assert(gp.request_click(2,0,0)&&gp.cursor().damage==30&&gp.request_click(30,0,0)&&gp.request_close_container());
    // Ordinary player main-to-hotbar and hotbar swap never auto-equip: exact
    // non-equippable source table required for QUICK_MOVE.
    b.clear();put_var(b,0);put_var(b,1);put_var(b,46);for(int i=0;i<46;++i)raw_slot(b,i==9?1:0,i==9?5:0);raw_slot(b,0,0);
    assert(wire.apply(19,b,gp)==W::handled);gp.set_stack_limit_query([](void*,uint32_t id)->uint32_t{return id==1?64:0;});
    assert(!gp.request_click(9,0,1));gp.set_player_transfer_query([](void*,uint32_t item){return item==1;});
    assert(gp.request_click(9,0,1)&&gp.slots()[36].count==5&&!gp.slots()[9].count);
    assert(gp.request_click(36,1,2)&&gp.slots()[37].count==5&&!gp.slots()[36].count);
    assert(gp.server_close_container(0));assert(gp.server_player_inventory_slot(36,{7,2,true}));
    // Same connection transition resets world-specific readiness/menus,
    // independent exact inventory cache, and retained transport/sequence.
    assert(gp.spawn({.5,1,.5},30,10));assert(gp.upsert_entity({12,74,{1,2,3},0,0}));assert(!gp.reset_dimension(4)&&gp.ready());
    assert(!wire.reset_dimension(4)&&wire.vitals().known);
    assert(gp.reset_dimension(3)&&wire.reset_dimension(3));
    assert(!gp.ready()&&gp.entities().empty()&&gp.container_id()==-1&&!gp.pickup_notice().known&&gp.pending_block_actions()==0);
    assert(!wire.vitals().known&&gp.player_inventory_slot_known(36)&&gp.player_inventory()[36].count==2);
    assert(!gp.request_click(36,0,0)&&!gp.dig(EventKind::dig_start,dig));
    assert(gp.server_teleport_motion(50,{.5,1,.5},{},15,-5,24)&&gp.ready()&&gp.player().yaw==45&&gp.player().pitch==5);assert(gp.dig(EventKind::dig_start,dig)&&gp.pending_block_actions()==1);
    assert(gp.reset_dimension(0)&&!gp.player_inventory_slot_known(36)&&!gp.ready());
    assert(gp.spawn({.5,1,.5}));assert(!gp.request_respawn());
    b.clear();fp(b,0);put_var(b,15);fp(b,0);assert(wire.apply(107,b,gp)==W::handled&&gp.dead());
    assert(gp.update(.05,{},WorldQuery{})==0&&!gp.punch()&&!gp.select_slot(1));
    assert(gp.request_respawn()&&tx.id==12&&tx.payload==Bytes({0})&&!gp.request_respawn());
    assert(gp.reset_dimension(3)&&!gp.dead()&&!gp.ready()&&!gp.request_respawn());
    // Neutral server presentation packet fixtures; monotonic expiry is deterministic.
    wire.reset();
    b.clear();plain(b,"Welcome");assert(wire.apply(117,b,gp,100)==W::handled);
    b.clear();plain(b,"Choose a server");assert(wire.apply(115,b,gp,101)==W::handled);
    b.clear();plain(b,"Lobby");b.push_back(1);assert(wire.apply(125,b,gp,102)==W::handled);
    auto n=wire.notices().view(103);assert(n.title=="Welcome"&&n.subtitle=="Choose a server"&&n.action=="Lobby");
    assert(wire.notices().view(3102).action.empty());
    b.clear();plain(b,"Hello");b.push_back(0);assert(wire.apply(125,b,gp,200)==W::handled);
    assert(wire.notices().view(201).chat=="Hello"&&wire.notices().view(10200).chat.empty());
    // Exact bytes produced by installed Java 26.4.1 STREAM_CODEC for
    // Component.literal("Welcome ").append(Component.literal("player")).
    Bytes rich={10,9,0,5,'e','x','t','r','a',8,0,0,0,1,0,6,'p','l','a','y','e','r',
                8,0,4,'t','e','x','t',0,8,'W','e','l','c','o','m','e',' ',0,0};
    assert(wire.apply(125,rich,gp,202)==W::handled);
    assert(wire.notices().view(203).chat=="Welcome player");
    rich.pop_back();assert(wire.apply(125,rich,gp,204)==W::unsupported);
    assert(wire.notices().view(205).chat=="Welcome player");

    auto action_component=[](std::string kind,std::string field,std::string value,bool overlay=false){
        Bytes text{10};
        auto ns=[&](const std::string& n){be(text,n.size(),2);text.insert(text.end(),n.begin(),n.end());};
        auto str=[&](const std::string& k,const std::string& v){text.push_back(8);ns(k);ns(v);};
        // Order independent: actual style first, text afterwards.
        text.push_back(10);ns("click_event");str(field,value);str("action",kind);text.push_back(0);
        str("text","Action label");text.push_back(0);text.push_back(overlay?1:0);return text;
    };
    auto action=action_component("run_command","command","/help");
    assert(wire.apply(125,action,gp,206)==W::handled&&wire.chat_actions().size()==1);
    auto first_action=wire.chat_actions().back();
    assert(first_action.revision&&first_action.message=="Action label"&&first_action.actions.size()==1);
    assert(first_action.actions[0].kind==ChatActionKind779::run_command&&first_action.actions[0].value=="/help"&&first_action.actions[0].label=="Action label");
    assert(wire.apply(125,action_component("suggest_command","command","/msg "),gp,207)==W::handled&&wire.chat_actions().size()==2);
    assert(wire.apply(125,action_component("open_url","url","https://example.invalid/path"),gp,208)==W::handled&&wire.chat_actions().back().actions[0].kind==ChatActionKind779::open_url);
    assert(wire.apply(125,action_component("copy_to_clipboard","value","sample text"),gp,209)==W::handled&&wire.chat_actions().size()==4);
    assert(wire.apply(125,action_component("run_command","command","/help",true),gp,210)==W::handled&&wire.chat_actions().size()==4);
    assert(wire.apply(125,action_component("open_url","url","file:///tmp/secret"),gp,211)==W::handled&&wire.chat_actions().size()==4);
    assert(wire.apply(125,action_component("run_command","command","/help\n"),gp,212)==W::handled&&wire.chat_actions().size()==4);
    assert(wire.apply(125,action_component("open_file","value","/tmp/secret"),gp,213)==W::handled&&wire.chat_actions().size()==4);
    action.pop_back();assert(wire.apply(125,action,gp,214)==W::unsupported&&wire.chat_actions().size()==4);
    assert(wire.reset_dimension(3)&&wire.chat_actions().size()==4);wire.reset();assert(wire.chat_actions().empty());
    // Re-seed original title for timing tests after intentional reset.
    b.clear();plain(b,"Welcome");assert(wire.apply(117,b,gp,100)==W::handled);

    assert(wire.apply(118,{0,0,0,0,0,0,0,20,0,0,0,0},gp,300)==W::handled);
    assert(wire.notices().view(1299).title=="Welcome"&&wire.notices().view(1300).title.empty());
    b.clear();plain(b,"Next");assert(wire.apply(117,b,gp,1400)==W::handled);
    assert(wire.apply(15,{1},gp,1401)==W::handled&&wire.notices().view(1401).title.empty());
    assert(wire.apply(90,{8,0,10,'x'},gp,1500)==W::unsupported);
    // Multiplayer UI state is transactional, survives dimension changes, and clears on logout.
    b={0x19,1};b.insert(b.end(),16,7);put_string(b,"Player",64);put_var(b,0);b.push_back(1);put_var(b,42);
    assert(wire.apply(72,b,gp)==W::handled&&wire.multiplayer_info().listed()==1);
    auto invalid=b;invalid.pop_back();assert(wire.apply(72,invalid,gp)==W::unsupported&&wire.multiplayer_info().listed()==1);
    b.assign(16,3);put_var(b,0);plain(b,"Boss");fp(b,.65f);put_var(b,2);put_var(b,0);b.push_back(0);
    assert(wire.apply(10,b,gp)==W::handled&&wire.multiplayer_info().bosses.size()==1);
    b.assign(16,3);put_var(b,2);fp(b,.25f);
    assert(wire.apply(10,b,gp)==W::handled&&wire.multiplayer_info().bosses.begin()->second.progress==.25f);
    b.clear();put_string(b,"obj",128);b.push_back(0);plain(b,"Score");put_var(b,0);b.push_back(0);
    assert(wire.apply(109,b,gp)==W::handled);
    b={1};put_string(b,"obj",128);assert(wire.apply(101,b,gp)==W::handled);
    b.clear();put_string(b,"Alpha",128);put_string(b,"obj",128);put_var(b,17);b.insert(b.end(),{0,0});
    assert(wire.apply(113,b,gp)==W::handled&&wire.multiplayer_info().objectives.at("obj").scores.at("Alpha").score==17);
    auto team_packet=[](const char* team,uint8_t op,const char* member){
        Bytes pkt;put_string(pkt,team,128);pkt.push_back(op);
        if(op==0||op==2){plain(pkt,"Team");plain(pkt,"[T] ");plain(pkt,"!");put_var(pkt,2);put_var(pkt,0);pkt.push_back(1);put_var(pkt,12);pkt.push_back(3);}
        if(op==0||op==3||op==4){put_var(pkt,member?1:0);if(member)put_string(pkt,member,128);}
        return pkt;
    };
    b=team_packet("red",0,"Alpha");assert(wire.apply(112,b,gp)==W::handled);
    assert(wire.multiplayer_info().team_for("Alpha")->color==12&&wire.multiplayer_info().decorate_name("Alpha")=="[T] Alpha!");
    assert(!wire.multiplayer_info().name_tag_visible("Alpha","Other")&&wire.multiplayer_info().name_tag_visible("Alpha","Alpha"));
    b=team_packet("blue",0,"Alpha");assert(wire.apply(112,b,gp)==W::handled);
    assert(wire.multiplayer_info().teams.at("red").members.empty());
    b=team_packet("blue",4,"Alpha");b.pop_back();assert(wire.apply(112,b,gp)==W::unsupported&&wire.multiplayer_info().team_for("Alpha"));
    b=team_packet("blue",4,"Alpha");assert(wire.apply(112,b,gp)==W::handled&&!wire.multiplayer_info().team_for("Alpha"));
    b=team_packet("blue",1,nullptr);assert(wire.apply(112,b,gp)==W::handled&&!wire.multiplayer_info().teams.count("blue"));
    assert(wire.reset_dimension(0)&&wire.multiplayer_info().listed()==1);
    b.clear();put_string(b,"Alpha",128);b.push_back(1);put_string(b,"obj",128);
    assert(wire.apply(81,b,gp)==W::handled&&wire.multiplayer_info().objectives.at("obj").scores.empty());
    b.clear();put_string(b,"obj",128);b.push_back(1);
    assert(wire.apply(109,b,gp)==W::handled&&wire.multiplayer_info().displays[1].empty());
    b.assign(16,3);put_var(b,1);assert(wire.apply(10,b,gp)==W::handled&&wire.multiplayer_info().bosses.empty());
    b={1,1};b.insert(b.end(),16,7);put_string(b,"Player",64);put_var(b,1);put_string(b,"textures",64);put_string(b,"property",16384);b.push_back(0);
    assert(wire.apply(72,b,gp)==W::handled&&wire.multiplayer_info().appearances.at(PlayerUuid779{7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7}).texture_value=="property");
    b={1};b.insert(b.end(),16,7);assert(wire.apply(71,b,gp)==W::handled&&wire.multiplayer_info().players.empty());
    assert(wire.multiplayer_info().appearances.size()==1);
    wire.reset();assert(wire.notices().view(1501).chat.empty());
    mc::ServerNotices live;
    live.action("Lobby",100);auto key=live.presentation_key(100);
    live.action("Lobby",200);assert(live.presentation_key(200)==key);
    live.chat("Welcome",300);assert(live.presentation_key(300)!=key);
    key=live.presentation_key(3199);assert(live.presentation_key(3200)!=key);
    live.title("Title",3500);key=live.presentation_key(3500);
    live.clear(false);assert(live.presentation_key(3500)!=key);
    std::puts("PASS server title/action/chat presentation, lifetime, reset and malformed optional packet handling");
    std::puts("PASS 779 explicit dig/use/held/attack/punch/limited pickup bytes; entity/step/removal/health/held/chat/container packet state and invalidation");
}
