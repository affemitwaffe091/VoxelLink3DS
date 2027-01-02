#include "server_dialog_779.hpp"
#include <algorithm>
#include <string_view>
#include <utility>
namespace mc {
namespace {
struct Value{uint8_t type=0;size_t begin=0,end=0;};
struct Field{std::string key;Value value;};
struct NbtView{
    const Bytes& data;size_t pos=0;unsigned nodes=0;
    bool byte(uint8_t& v){if(pos>=data.size())return false;v=data[pos++];return true;}
    bool number(unsigned size,uint32_t& v){if(size>data.size()-pos)return false;v=0;while(size--)v=(v<<8)|data[pos++];return true;}
    bool skip(size_t n){if(n>data.size()-pos)return false;pos+=n;return true;}
    bool text(std::string& out,size_t maximum){uint32_t n;if(!number(2,n)||n>maximum||n>data.size()-pos)return false;out.assign(reinterpret_cast<const char*>(data.data()+pos),n);pos+=n;return true;}
    bool value(uint8_t type,Value& out,unsigned depth=0){
        if(!type||type>12||depth>32||++nodes>4096)return false;
        Value current{type,pos,0};uint32_t n=0;uint8_t child=0;
        switch(type){
        case 1:case 2:case 3:case 4:case 5:case 6:{static constexpr unsigned sizes[]={0,1,2,4,8,4,8};if(!skip(sizes[type]))return false;break;}
        case 7:case 11:case 12:{const unsigned width=type==7?1:type==11?4:8;if(!number(4,n)||n>65536/width||!skip(size_t(n)*width))return false;break;}
        case 8:if(!number(2,n)||!skip(n))return false;break;
        case 9:
            if(!byte(child)||child>12||!number(4,n)||n>512||(!child&&n))return false;
            for(uint32_t i=0;i<n;++i){Value ignored;if(!value(child,ignored,depth+1))return false;}break;
        case 10:
            for(unsigned members=0;;++members){if(!byte(child)||child>12||members>256)return false;if(!child)break;
                std::string name;if(!text(name,256))return false;Value ignored;if(!value(child,ignored,depth+1))return false;}
            break;
        default:return false;
        }
        current.end=pos;out=current;return true;
    }
};
bool fields(const Bytes& data,const Value& value,std::vector<Field>& out){
    if(value.type!=10)return false;
    NbtView v{data,value.begin};while(v.pos<value.end){
        uint8_t t;if(!v.byte(t)||t>12)return false;if(!t)return v.pos==value.end;
        Field next;if(out.size()>=256||!v.text(next.key,256)||!v.value(t,next.value))return false;
        if(std::any_of(out.begin(),out.end(),[&](const Field& f){return f.key==next.key;}))return false;
        out.push_back(std::move(next));
    }return false;
}
const Value* find(const std::vector<Field>& fields,std::string_view key){for(const auto& f:fields)if(f.key==key)return &f.value;return nullptr;}
bool list(const Bytes& data,const Value& value,std::vector<Value>& out,size_t cap){
    if(value.type!=9)return false;
    NbtView v{data,value.begin};uint8_t t;uint32_t n;if(!v.byte(t)||t>12||!v.number(4,n)||n>cap||(!t&&n))return false;
    for(uint32_t i=0;i<n;++i){Value child;if(!v.value(t,child))return false;out.push_back(child);}
    return v.pos==value.end;
}
bool text_value(const Bytes& data,const Value& value,std::string& text,size_t cap=128){
    if(value.type!=8)return false;
    NbtView r{data,value.begin};return r.text(text,cap)&&r.pos==value.end;
}
bool bool_value(const Bytes& data,const Value* value,bool& out){
    if(!value)return true;
    if(value->type!=1||value->end!=value->begin+1||data[value->begin]>1)return false;
    out=data[value->begin]!=0;return true;
}
bool component(const Bytes& data,const Value& value,std::string& out,DialogComponentDecoder779 decoder){
    // Strict single literal or plain text field; no hidden click, hover,
    // translatable, score, selector or nested component content.
    Value exact=value;
    if(value.type==10){std::vector<Field> row;if(!fields(data,value,row)||row.size()!=1)return false;const auto* text=find(row,"text");if(!text||text->type!=8)return false;exact=*text;}
    if(exact.type!=8||exact.end-exact.begin>2048)return false;
    Bytes raw{8};raw.insert(raw.end(),data.begin()+exact.begin,data.begin()+exact.end);
    size_t pos=0;return decoder(raw,pos,out)&&pos==raw.size()&&out.size()<1024;
}
bool plain_body(const Bytes& data,const Value& value,std::string& text,DialogComponentDecoder779 decoder){
    if(value.type==8)return component(data,value,text,decoder);
    if(value.type!=10)return false;
    std::vector<Field> row;if(!fields(data,value,row))return false;
    const auto* type=find(row,"type");if(!type)return component(data,value,text,decoder);
    std::string name;if(!text_value(data,*type,name)||(name!="minecraft:plain_message"&&name!="plain_message"))return false;
    const auto* contents=find(row,"contents");if(!contents)return false;
    for(const auto& f:row)if(f.key!="type"&&f.key!="contents"&&f.key!="width")return false;
    return component(data,*contents,text,decoder);
}
}
bool decode_server_dialog779(const Bytes& bytes,ServerDialog779& out,DialogComponentDecoder779 decoder){
    if(!decoder||bytes.empty()||bytes.size()>65536||bytes[0]!=10)return false;
    NbtView r{bytes,1};Value root;if(!r.value(10,root)||r.pos!=bytes.size())return false;
    std::vector<Field> data;if(!fields(bytes,root,data))return false;
    ServerDialog779 result;result.escape_allowed=true;result.close_label="OK";
    if(!bool_value(bytes,find(data,"can_close_with_escape"),result.escape_allowed))return false;
    auto stop=[&](const char* reason){result.supported=false;result.close_button_allowed=false;result.limitation=reason;out=std::move(result);return true;};
    const auto* type=find(data,"type");std::string name;if(!type||!text_value(bytes,*type,name))return false;
    const auto* title=find(data,"title");if(!title)return false;
    if(!component(bytes,*title,result.title,decoder))return stop("Unsupported rich dialog title");
    if(name!="minecraft:notice"&&name!="notice")return stop("This server dialog type is not supported");
    for(const auto& field:data)if(field.key!="type"&&field.key!="title"&&field.key!="external_title"&&field.key!="body"&&field.key!="inputs"&&field.key!="can_close_with_escape"&&field.key!="pause"&&field.key!="after_action"&&field.key!="action")return stop("Unsupported dialog field");
    if(const auto* input=find(data,"inputs")){std::vector<Value> items;if(!list(bytes,*input,items,32))return false;if(!items.empty())return stop("Dialog input is not supported");}
    if(const auto* body=find(data,"body")){
        std::vector<Value> items;if(body->type==9){if(!list(bytes,*body,items,32))return false;}else items.push_back(*body);
        for(const auto& item:items){std::string line;if(!plain_body(bytes,item,line,decoder)||result.body.size()+line.size()+1>4096)return stop("Unsupported or oversized dialog body");
            if(!result.body.empty())result.body+='\n';
            result.body+=line;}
    }
    std::string after="close";if(const auto* action=find(data,"after_action"))if(!text_value(bytes,*action,after))return false;
    if(after!="close")return stop("Dialog completion action is not supported");
    if(const auto* button=find(data,"action")){
        std::vector<Field> row;if(!fields(bytes,*button,row))return false;
        if(find(row,"action"))return stop("Server dialog action is not supported");
        const auto* label=find(row,"label");if(!label||!component(bytes,*label,result.close_label,decoder))return stop("Unsupported dialog button");
        for(const auto& f:row)if(f.key!="label"&&f.key!="tooltip"&&f.key!="width")return stop("Unsupported dialog button field");
    }
    result.supported=true;result.close_button_allowed=true;out=std::move(result);return true;
}
}
