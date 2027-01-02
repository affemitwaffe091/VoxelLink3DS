#include "server_dialog_779.hpp"
#include "gameplay_wire.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static void text(Bytes& b,const std::string& s){b.push_back(uint8_t(s.size()>>8));b.push_back(uint8_t(s.size()));b.insert(b.end(),s.begin(),s.end());}
static void field(Bytes& b,const std::string& k,const std::string& v){b.push_back(8);text(b,k);text(b,v);}
static Bytes notice(bool active=false,bool escape=true){
    Bytes b{10};field(b,"type","minecraft:notice");field(b,"title","Neutral notice");
    b.push_back(9);text(b,"body");b.insert(b.end(),{10,0,0,0,2});
    field(b,"type","minecraft:plain_message");field(b,"contents","First line");b.push_back(0);
    field(b,"type","minecraft:plain_message");field(b,"contents","Second line");b.push_back(0);
    b.push_back(1);text(b,"can_close_with_escape");b.push_back(escape?1:0);
    b.push_back(10);text(b,"action");field(b,"label","Close");
    if(active){b.push_back(10);text(b,"action");field(b,"type","minecraft:run_command");field(b,"command","/not-authorized");b.push_back(0);}
    b.push_back(0);b.push_back(0);return b;
}
int main(){
    ServerDialog779 dialog;auto bytes=notice();
    assert(decode_server_dialog779(bytes,dialog,decode_plain_notice779)&&dialog.supported&&dialog.title=="Neutral notice"&&dialog.body=="First line\nSecond line"&&dialog.escape_allowed&&dialog.close_button_allowed&&dialog.close_label=="Close");
    for(size_t n=0;n<bytes.size();++n){Bytes cut(bytes.begin(),bytes.begin()+n);assert(!decode_server_dialog779(cut,dialog,decode_plain_notice779)&&dialog.title=="Neutral notice");}
    assert(decode_server_dialog779(notice(true,false),dialog,decode_plain_notice779)&&!dialog.supported&&!dialog.escape_allowed&&!dialog.close_button_allowed&&!dialog.limitation.empty());
    Bytes minimal{10};field(minimal,"type","minecraft:notice");field(minimal,"title","Hello");minimal.push_back(0);
    assert(decode_server_dialog779(minimal,dialog,decode_plain_notice779)&&dialog.supported&&dialog.close_label=="OK"&&dialog.close_button_allowed);
    puts("PASS bounded literal server notice NBT, exact title/body, explicit local close only, active action and truncations refused");
}
