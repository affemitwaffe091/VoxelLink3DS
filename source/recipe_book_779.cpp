#include "recipe_book_779.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <climits>
namespace mc {
namespace {
constexpr size_t max_frame=8*1024*1024,max_entries=4096,max_nodes=32768,max_choices=64,max_tags=8;
struct Reader {
    const std::vector<uint8_t>& bytes;size_t pos=0,nodes=0;RecipeTemplateRead779 templ=nullptr;void* context=nullptr;
    bool byte(uint8_t& v){if(pos>=bytes.size())return false;v=bytes[pos++];return true;}
    bool var(uint32_t& v){v=0;for(unsigned i=0;i<5;++i){uint8_t b;if(!byte(b)||(i==4&&(b&0xf8)))return false;v|=uint32_t(b&127)<<(7*i);if(!(b&128))return true;}return false;}
    bool boolean(bool& v){uint8_t b;if(!byte(b)||b>1)return false;v=b;return true;}
    bool name(std::string& out){uint32_t n;if(!var(n)||!n||n>192||n>bytes.size()-pos)return false;std::string value(reinterpret_cast<const char*>(bytes.data()+pos),n);pos+=n;
        if(value.find(':')==std::string::npos)return false;
        for(char c:value)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c=='/'||c==':'))return false;
        out=std::move(value);return true;}
    bool fp(float& out){if(bytes.size()-pos<4)return false;uint32_t n=0;for(unsigned i=0;i<4;++i)n=(n<<8)|bytes[pos++];std::memcpy(&out,&n,4);return std::isfinite(out);}
    bool item_template(ItemStack& out){
        if(templ){const size_t before=pos;return templ(context,bytes,pos,out)&&pos>before&&pos<=bytes.size()&&out.count>0&&out.count<=65535&&out.item>0&&out.item<=INT32_MAX;}
        uint32_t item=0,count=0,add=0,remove=0;if(!var(item)||!item||!var(count)||!count||count>65535||!var(add)||!var(remove)||add||remove)return false;out={item,int32_t(count),true};return true;
    }
    bool end()const{return pos==bytes.size();}
};
void choice(ServerRecipeSlot& out,uint32_t id){
    if(!id)return;
    if(!out.icon.count)out.icon={id,1,true};
    if(std::find(out.alternatives.begin(),out.alternatives.end(),id)==out.alternatives.end()){
        if(out.alternatives.size()<max_choices)out.alternatives.push_back(id);else out.approximate=true;
    }
}
void merge(ServerRecipeSlot& out,ServerRecipeSlot part){
    if(!out.icon.count&&part.icon.count)out.icon=std::move(part.icon);
    for(auto id:part.alternatives)choice(out,id);
    for(auto& tag:part.tags)if(std::find(out.tags.begin(),out.tags.end(),tag)==out.tags.end()){
        if(out.tags.size()<max_tags)out.tags.push_back(std::move(tag));else out.approximate=true;
    }
    out.approximate=out.approximate||part.approximate;
}
bool holder_set(Reader&r,ServerRecipeSlot* out){
    uint32_t token;if(!r.var(token)||token>1025)return false;
    if(!token){std::string tag;if(!r.name(tag))return false;if(out){out->tags.push_back(std::move(tag));out->approximate=true;}return true;}
    for(uint32_t i=1;i<token;++i){uint32_t id;if(!r.var(id)||!id)return false;if(out)choice(*out,id);}
    return true;
}
bool slot(Reader&r,ServerRecipeSlot& out,unsigned depth=0){
    uint32_t type;if(depth>8||++r.nodes>max_nodes||!r.var(type)||type>10)return false;
    uint32_t id=0;
    switch(type){
        case 0:return true;
        case 1:out.approximate=true;return true; // any fuel
        case 2:if(!slot(r,out,depth+1))return false;out.approximate=true;return true; // any potion
        case 3:if(!slot(r,out,depth+1)||!r.var(id)||id>4096)return false;out.approximate=true;return true; // required component
        case 4:if(!r.var(id))return false;choice(out,id);return true;
        case 5:{ItemStack stack;if(!r.item_template(stack))return false;out.icon={stack.item,stack.count,stack.complete};out.approximate=!stack.complete;choice(out,stack.item);return true;}
        case 6:return holder_set(r,&out);
        case 7:{ServerRecipeSlot dye;if(!slot(r,dye,depth+1)||!slot(r,out,depth+1))return false;out.approximate=true;return true;}
        case 8:{ServerRecipeSlot material;if(!slot(r,out,depth+1)||!slot(r,material,depth+1)||!r.var(id)||!id)return false;out.approximate=true;return true;} // registered trim holder id+1; direct unsupported
        case 9:{ServerRecipeSlot remainder;if(!slot(r,out,depth+1)||!slot(r,remainder,depth+1))return false;out.approximate=true;return true;}
        case 10:{uint32_t n;if(!r.var(n)||n>64)return false;for(uint32_t i=0;i<n;++i){ServerRecipeSlot part;if(!slot(r,part,depth+1))return false;merge(out,std::move(part));}if(n>1)out.approximate=true;return true;}
    }
    return false;
}
bool display(Reader&r,ServerRecipeEntry& e){
    uint32_t type=0,n=0,w=0,h=0;if(!r.var(type)||type>4)return false;e.type=uint8_t(type);
    if(type==0||type==1){
        if(type==1&&(!r.var(w)||!r.var(h)||!w||!h||w>3||h>3))return false;
        if(!r.var(n)||!n||n>9||(type==1&&n!=w*h))return false;
        if(type==0){w=n<=4?2:3;h=(n+w-1)/w;}
        e.width=uint8_t(w);e.height=uint8_t(h);e.ingredients.resize(n);for(auto& i:e.ingredients)if(!slot(r,i))return false;
    }else{
        n=type==2?2:type==3?1:3;e.ingredients.resize(n);e.width=uint8_t(n);e.height=1;
        for(auto& i:e.ingredients)if(!slot(r,i))return false;
    }
    ServerRecipeSlot station;
    if(!slot(r,e.result)||!slot(r,station))return false;
    e.station=station.icon.item;
    if(type==2){uint32_t duration=0;float exp=0;if(!r.var(duration)||duration>1000000||!r.fp(exp)||exp<0||exp>1000000)return false;}
    return true;
}
bool entry(Reader&r,ServerRecipeEntry& e){
    uint32_t group=0,category=0;bool requirements=false;
    if(!r.var(e.id)||!display(r,e)||!r.var(group)||!r.var(category)||category>12||!r.boolean(requirements))return false;
    e.group=group?int32_t(group-1):-1;e.category=uint8_t(category);
    if(requirements){uint32_t n;if(!r.var(n)||n>64)return false;for(uint32_t i=0;i<n;++i)if(!holder_set(r,nullptr))return false;}
    return r.byte(e.flags)&&!(e.flags&~3u);
}
}
bool decode_recipe_book_add779(const std::vector<uint8_t>& payload,std::vector<ServerRecipeEntry>& out,bool& replace,RecipeTemplateRead779 read,void* context){
    if(payload.size()>max_frame)return false;
    Reader r{payload,0,0,read,context};uint32_t n=0;if(!r.var(n)||n>max_entries)return false;
    std::vector<ServerRecipeEntry> rows;rows.reserve(n);size_t memory=0;
    for(uint32_t i=0;i<n;++i){ServerRecipeEntry e;if(!entry(r,e))return false;
        memory+=sizeof(ServerRecipeEntry)+sizeof(ServerRecipeSlot)*e.ingredients.size();
        auto count=[&](const ServerRecipeSlot& s){memory+=s.alternatives.size()*sizeof(uint32_t);for(const auto& t:s.tags)memory+=sizeof(std::string)+t.size();};
        count(e.result);for(const auto& s:e.ingredients)count(s);if(memory>4*1024*1024)return false;rows.push_back(std::move(e));}
    bool rep;if(!r.boolean(rep)||!r.end())return false;
    std::sort(rows.begin(),rows.end(),[](const auto&a,const auto&b){return a.id<b.id;});
    if(std::adjacent_find(rows.begin(),rows.end(),[](const auto&a,const auto&b){return a.id==b.id;})!=rows.end())return false;
    out.swap(rows);replace=rep;return true;
}
bool decode_recipe_book_remove779(const std::vector<uint8_t>& payload,std::vector<uint32_t>& out){
    if(payload.size()>max_frame)return false;
    Reader r{payload};uint32_t n;if(!r.var(n)||n>max_entries)return false;std::vector<uint32_t> ids;ids.reserve(n);
    for(uint32_t i=0;i<n;++i){uint32_t id;if(!r.var(id))return false;ids.push_back(id);}if(!r.end())return false;
    std::sort(ids.begin(),ids.end());if(std::adjacent_find(ids.begin(),ids.end())!=ids.end())return false;out.swap(ids);return true;
}
bool decode_ghost_recipe779(const std::vector<uint8_t>& payload,int32_t& container,ServerRecipeEntry& out,RecipeTemplateRead779 read,void* context){
    if(payload.size()>max_frame)return false;
    Reader r{payload,0,0,read,context};uint32_t id;if(!r.var(id)||id>INT32_MAX)return false;
    ServerRecipeEntry row;row.id=UINT32_MAX;if(!display(r,row)||!r.end())return false;container=int32_t(id);out=std::move(row);return true;
}
}
