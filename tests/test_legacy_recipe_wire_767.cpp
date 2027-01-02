#include "legacy_recipe_wire_767.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace mc;
using Bytes=std::vector<uint8_t>;
namespace {
void var(Bytes& b,uint32_t v){do{b.push_back(uint8_t(v&127)|(v>127?128:0));v>>=7;}while(v);}
void str(Bytes& b,std::string_view s){var(b,s.size());b.insert(b.end(),s.begin(),s.end());}
void item(Bytes& b,uint32_t id,uint32_t count=1){var(b,count);if(count){var(b,id);var(b,0);var(b,0);}}
void ingredient(Bytes& b,std::initializer_list<uint32_t> ids){var(b,ids.size());for(auto id:ids)item(b,id);}
void fp(Bytes& b,float x){uint32_t bits;std::memcpy(&bits,&x,4);for(int i=3;i>=0;--i)b.push_back(uint8_t(bits>>(i*8)));}
bool get_var(const Bytes& b,size_t& pos,uint32_t& v){v=0;for(unsigned i=0;i<5;++i){if(pos>=b.size())return false;auto c=b[pos++];if(i==4&&(c&0xf8))return false;v|=uint32_t(c&127)<<(7*i);if(!(c&128))return !i||(c&127);}return false;}
bool slot(void*,const Bytes& b,size_t& pos,ItemStack& out){uint32_t count=0,id=0,a=0,r=0;if(!get_var(b,pos,count)||!count||!get_var(b,pos,id)||!id||!get_var(b,pos,a)||!get_var(b,pos,r)||a||r)return false;out={id,int32_t(count),true};return true;}
const char* names[]={
 "minecraft:crafting_shaped","minecraft:crafting_shapeless","minecraft:crafting_special_armordye",
 "minecraft:crafting_special_bookcloning","minecraft:crafting_special_mapcloning","minecraft:crafting_special_mapextending",
 "minecraft:crafting_special_firework_rocket","minecraft:crafting_special_firework_star","minecraft:crafting_special_firework_star_fade",
 "minecraft:crafting_special_tippedarrow","minecraft:crafting_special_bannerduplicate","minecraft:crafting_special_shielddecoration",
 "minecraft:crafting_special_shulkerboxcoloring","minecraft:crafting_special_suspiciousstew","minecraft:crafting_special_repairitem",
 "minecraft:smelting","minecraft:blasting","minecraft:smoking","minecraft:campfire_cooking","minecraft:stonecutting","minecraft:smithing_transform","minecraft:smithing_trim","minecraft:crafting_decorated_pot"};
bool serializer(void*,uint32_t raw,std::string& out){if(raw<23)out=names[raw];else if(raw==123)out="fixture:unknown";else return false;return true;}
void row(Bytes& b,unsigned type,std::string_view name){
 str(b,name);var(b,type);
 if(type==0){str(b,"group");var(b,1);var(b,2);var(b,1);ingredient(b,{10});ingredient(b,{});item(b,20,4);b.push_back(1);}
 else if(type==1){str(b,"");var(b,3);var(b,2);ingredient(b,{11,10});ingredient(b,{10});item(b,21);}
 else if(type>=15&&type<=18){str(b,"");var(b,1);ingredient(b,{10});item(b,20);fp(b,.5);var(b,200);}
 else if(type==19){str(b,"");ingredient(b,{10});item(b,20,2);}
 else if(type==20||type==21){ingredient(b,{10});ingredient(b,{11});ingredient(b,{12});if(type==20)item(b,20);}
 else var(b,3);
}
}
int main(){
 Bytes b;var(b,23);for(unsigned i=0;i<23;++i)row(b,i,"fixture:r"+std::to_string(i));
 LegacyRecipeCatalog767 c;assert(c.decode(b,slot,serializer,nullptr)&&c.valid()&&c.rows().size()==23);
 auto* shaped=c.find("fixture:r0");assert(shaped&&shaped->exact&&shaped->fact.kind==0&&shaped->fact.width==2&&shaped->fact.height==1&&shaped->fact.amount==4&&shaped->notification&&shaped->fact.ingredients[1].alternatives.empty());
 ServerRecipeEntry display;assert(c.display(shaped->display_id,display)&&display.type==1&&display.width==2&&display.height==1&&display.ingredients.size()==2);
 auto* shapeless=c.find("fixture:r1");assert(shapeless&&shapeless->fact.kind==1&&shapeless->fact.ingredients[0].alternatives==std::vector<uint32_t>({10,11}));assert(c.display(shapeless->display_id,display)&&display.type==0&&display.width==2&&display.height==1);
 for(unsigned i=15;i<=18;++i){auto* r=c.find("fixture:r"+std::to_string(i));assert(r&&r->duration==200&&r->experience==.5f&&r->fact.amount==1);}
 assert(c.display(c.find("fixture:r15")->display_id,display)&&display.type==2&&display.category==5&&display.ingredients.size()==2);
 assert(c.display(c.find("fixture:r16")->display_id,display)&&display.category==7);
 assert(c.display(c.find("fixture:r17")->display_id,display)&&display.category==9);
 assert(!c.display(c.find("fixture:r18")->display_id,display));
 assert(c.display(c.find("fixture:r19")->display_id,display)&&display.type==3&&display.ingredients.size()==1);
 assert(c.display(c.find("fixture:r20")->display_id,display)&&display.type==4&&display.ingredients.size()==3);
 assert(!c.display(c.find("fixture:r21")->display_id,display));
 for(unsigned i=2;i<=14;++i)assert(!c.find("fixture:r"+std::to_string(i))->exact);
 assert(!c.find("fixture:r22")->exact);
 // Unknown serializer has no independent payload length: invalidate all.
 Bytes unknown;var(unknown,1);str(unknown,"fixture:bad");var(unknown,123);assert(!c.decode(unknown,slot,serializer,nullptr)&&!c.valid()&&c.rows().empty()&&c.error()==LegacyRecipeError767::unsupported_serializer&&c.refused_serializer()=="fixture:unknown");
 assert(c.decode(b,slot,serializer,nullptr));
 for(size_t n=0;n<b.size();++n){Bytes truncated(b.begin(),b.begin()+n);assert(!c.decode(truncated,slot,serializer,nullptr)&&!c.valid());}
 auto trailing=b;trailing.push_back(0);assert(!c.decode(trailing,slot,serializer,nullptr));Bytes duplicate;var(duplicate,2);row(duplicate,0,"fixture:same");row(duplicate,1,"fixture:same");assert(!c.decode(duplicate,slot,serializer,nullptr));
 Bytes many;var(many,1);str(many,"fixture:many");var(many,1);str(many,"");var(many,0);var(many,1);var(many,65);for(uint32_t i=1;i<=65;++i)item(many,i);item(many,99);
 assert(c.decode(many,slot,serializer,nullptr));assert(c.find("fixture:many")->fact.ingredients[0].alternatives.size()==65);assert(c.display(1,display)&&display.ingredients[0].alternatives.size()==64&&display.ingredients[0].approximate);
 Bytes book;var(book,0);for(unsigned i=0;i<8;++i)book.push_back(i%2);var(book,2);str(book,"fixture:r0");str(book,"fixture:r1");var(book,1);str(book,"fixture:r1");LegacyRecipeBookDelta767 delta;assert(decode_legacy_recipe_book_767(book,delta)&&delta.action==0&&delta.settings[1]&&delta.recipes.size()==2&&delta.highlights[0]=="fixture:r1");
 book.pop_back();assert(!decode_legacy_recipe_book_767(book,delta)&&delta.recipes.size()==2);
 Bytes add;var(add,1);for(unsigned i=0;i<8;++i)add.push_back(0);var(add,1);str(add,"fixture:r1");assert(decode_legacy_recipe_book_767(add,delta)&&delta.action==1&&delta.highlights.empty());
 Bytes out;assert(encode_legacy_place_recipe_767(2,"fixture:r1",true,out));Bytes expected{2};str(expected,"fixture:r1");expected.push_back(1);assert(out==expected&&!encode_legacy_place_recipe_767(128,"fixture:r1",false,out));
 std::puts("PASS exact legacy767 all 23 serializer layouts, bounded unknown/truncation, stable keys, unlock/settings/place codecs");
}
