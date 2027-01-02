#include "block_entity_visuals.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
using Bytes=std::vector<uint8_t>;
static void u16(Bytes& b,unsigned n){b.push_back(n>>8);b.push_back(n);}
static void u32(Bytes& b,unsigned n){b.push_back(n>>24);b.push_back(n>>16);b.push_back(n>>8);b.push_back(n);}
static void str(Bytes& b,const std::string& s){u16(b,s.size());b.insert(b.end(),s.begin(),s.end());}
static void field(Bytes& b,uint8_t t,const std::string& k){b.push_back(t);str(b,k);}
static void string_field(Bytes& b,const std::string& k,const std::string& v){field(b,8,k);str(b,v);}
int main(){
 Bytes sign{10};field(sign,10,"front_text");field(sign,9,"messages");sign.push_back(10);u32(sign,4);
 // Ordinary plaintext + extras; active click data must not be interpreted.
 field(sign,10,"click_event");string_field(sign,"action","run_command");string_field(sign,"command","/ignored");sign.push_back(0);
 field(sign,9,"extra");sign.push_back(8);u32(sign,1);str(sign," world");
 string_field(sign,"text","Hello");sign.push_back(0);
 string_field(sign,"text","\xc3\xa4\x01\xed\xa0\xbd\xed\xb8\x80Q\xed\xa0\x80Z");sign.push_back(0);
 string_field(sign,"translate","example.unresolved");sign.push_back(0);
 string_field(sign,"text","four");sign.push_back(0);
 string_field(sign,"color","red");field(sign,1,"has_glowing_text");sign.push_back(1);sign.push_back(0);
 field(sign,10,"back_text");field(sign,9,"messages");sign.push_back(8);u32(sign,4);
 str(sign,"back");str(sign,"");str(sign,"");str(sign,"");sign.push_back(0);
 field(sign,1,"is_waxed");sign.push_back(1);sign.push_back(0);
 SignVisual result;assert(decode_sign_visual(sign.data(),sign.size(),result));
 assert(result.front.present&&result.back.present&&result.waxed&&result.front.glowing&&result.front.partial&&result.front.color=="red");
 assert(result.front.messages[0]=="Hello world"&&result.front.messages[1]=="\xc3\xa4\xf0\x9f\x98\x80QZ"&&result.front.messages[2].empty()&&result.front.messages[3]=="four"&&result.back.messages[0]=="back");
 assert(sign_console_preview(result,false,5)=="Sign front\nHello\n??QZ\n\nfour\nPartial text\n");
 for(size_t n=0;n<sign.size();++n)assert(!decode_sign_visual(sign.data(),n,result)&&result.front.messages[0]=="Hello world");
 std::array<std::string,4> editable;assert(!result.front.literal_only&&result.back.literal_only&&!decode_sign_editable(sign.data(),sign.size(),true,editable));
 auto unwaxed=sign;unwaxed[unwaxed.size()-2]=0;assert(decode_sign_editable(unwaxed.data(),unwaxed.size(),true,editable)&&editable[0]=="back"&&!decode_sign_editable(unwaxed.data(),unwaxed.size(),false,editable));
 Bytes literal{10};field(literal,10,"front_text");field(literal,9,"messages");literal.push_back(8);u32(literal,4);str(literal,"hello");str(literal,"\xc3\xa4\xed\xa0\xbd\xed\xb8\x80");str(literal,"");str(literal,"");literal.push_back(0);literal.push_back(0);
 assert(decode_sign_editable(literal.data(),literal.size(),false,editable)&&editable[1]=="\xc3\xa4\xf0\x9f\x98\x80");
 Bytes filtered=literal;filtered.resize(filtered.size()-2);field(filtered,9,"filtered_messages");filtered.push_back(8);u32(filtered,4);for(int i=0;i<4;i++)str(filtered,"");filtered.push_back(0);filtered.push_back(0);assert(!decode_sign_editable(filtered.data(),filtered.size(),false,editable));
 Bytes banner{10};field(banner,9,"patterns");banner.push_back(10);u32(banner,2);
 string_field(banner,"pattern","minecraft:stripe_top");string_field(banner,"color","white");banner.push_back(0);
 string_field(banner,"pattern","example:custom");string_field(banner,"color","black");banner.push_back(0);banner.push_back(0);
 BannerVisual b;assert(decode_banner_visual(banner.data(),banner.size(),b)&&b.present&&b.patterns.size()==2&&b.patterns[1].pattern=="example:custom");
 for(size_t n=0;n<banner.size();++n)assert(!decode_banner_visual(banner.data(),n,b)&&b.patterns.size()==2);
 banner.push_back(0);assert(!decode_banner_visual(banner.data(),banner.size(),b));
 Bytes deep{10};for(unsigned i=0;i<20;++i)field(deep,10,"nested");for(unsigned i=0;i<21;++i)deep.push_back(0);assert(!decode_banner_visual(deep.data(),deep.size(),b));
 printf("bounded sign/front/back and banner pattern NBT PASS; %zu truncations, ignored action data and depth rejection\n",sign.size()+banner.size()-1);
}
