#include "native_item_projection.hpp"
#include "mod_texture.hpp"
#include "atlas.hpp"
#include "block_texture_animations.hpp"
#include <jansson.h>
#include <zlib.h>
#include <cstdio>
#include <map>
#include <set>
#include <cstring>
#include <algorithm>
#include <cmath>
#ifdef __3DS__
#include <mbedtls/sha256.h>
#else
#include <openssl/evp.h>
#endif
#include <sstream>
namespace mc {
namespace {
constexpr unsigned protocol_779=779;
constexpr uint8_t digest779[]={160,28,33,3,118,188,143,29,197,121,91,180,24,56,42,148,138,190,87,23,44,134,111,64,18,54,46,224,190,86,51,228};
struct RegistryItem {uint32_t id;const char* name;};
constexpr RegistryItem items779[]={
#include "vanilla_item_ids_779.inc"
};
constexpr uint32_t row_count=sizeof(items779)/sizeof(items779[0]);
constexpr size_t payload_cap=8*1024*1024;
bool identifier(const std::string& raw,const std::string& fallback,std::string& ns,std::string& path){
    const auto c=raw.find(':');ns=c==raw.npos?fallback:raw.substr(0,c);path=c==raw.npos?raw:raw.substr(c+1);
    auto simple=[](unsigned char c){return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.';};
    if(ns.empty()||ns.size()>64||!std::all_of(ns.begin(),ns.end(),simple)||path.empty()||path.size()>160||path.front()=='/'||path.back()=='/'||path.find("//")!=path.npos||path.find("..")!=path.npos)return false;
    return std::all_of(path.begin(),path.end(),[&](unsigned char c){return simple(c)||c=='/';});
}
uint16_t zip16(const uint8_t* p){return uint16_t(p[0]|(unsigned(p[1])<<8));}
uint32_t zip32(const uint8_t* p){return uint32_t(zip16(p))|(uint32_t(zip16(p+2))<<16);}
struct Entry {uint32_t local,packed,bytes,crc;uint16_t flags,method;};
struct Zip {
    FILE* file=nullptr;
    uint32_t central=0;
    std::map<std::string,Entry> entries;
    std::vector<const LocalResourcePack*> layers;
    NativeLayerReadAudit* audit=nullptr;
    bool note_layer_read(const std::string& path){if(!audit||audit->paths.count(path))return true;if(audit->paths.size()>=8192)return false;audit->paths.insert(path);return true;}
    ~Zip(){if(file)std::fclose(file);}
    bool read_at(uint32_t offset,uint8_t* data,size_t n){
        return offset<=official_resources[2].size&&n<=official_resources[2].size-offset&&
            std::fseek(file,long(offset),SEEK_SET)==0&&std::fread(data,1,n,file)==n;
    }
    bool open(const std::string& path,ResourceProgress& progress){
        // The caller already verified the exact official artifact. Read the
        // small central directory contiguously, avoiding tens of thousands of
        // SD-backed minizip seeks during setup. ZIP32, single disk only.
        file=std::fopen(path.c_str(),"rb");if(!file)return false;
        uint32_t size=official_resources[2].size;
        constexpr unsigned tail_cap=65557;
        std::vector<uint8_t> tail(std::min<size_t>(size,tail_cap));
        if(tail.size()<22||!read_at(size-uint32_t(tail.size()),tail.data(),tail.size()))return false;
        size_t end=tail.size()-22;
        for(;;){
            if(zip32(tail.data()+end)==0x06054b50&&zip16(tail.data()+end+20)==tail.size()-end-22)break;
            if(!end)return false;
            --end;
        }
        const uint8_t* e=tail.data()+end;
        unsigned count=zip16(e+10);uint32_t n=zip32(e+12);central=zip32(e+16);
        uint32_t end_offset=size-uint32_t(tail.size())+uint32_t(end);
        if(zip16(e+4)||zip16(e+6)||!count||zip16(e+8)!=count||count==65535||n>8*1024*1024||
           central>end_offset||n!=end_offset-central)return false;
        // Bound transient central metadata memory to 8MiB; exact JAR 3.66MiB.
        std::vector<uint8_t> dir(n);if(!read_at(central,dir.data(),dir.size()))return false;
        size_t pos=0;
        for(unsigned i=0;i<count;++i){
            if(progress.cancel.load()||dir.size()-pos<46)return false;
            const auto* r=dir.data()+pos;
            unsigned nl=zip16(r+28),xl=zip16(r+30),cl=zip16(r+32);
            if(zip32(r)!=0x02014b50||zip16(r+34)||size_t(nl)+xl+cl>dir.size()-pos-46)return false;
            Entry x{zip32(r+42),zip32(r+20),zip32(r+24),zip32(r+16),zip16(r+8),zip16(r+10)};
            if(x.local>central||x.packed>central-x.local||x.flags&~0x808||(x.method!=0&&x.method!=8))return false;
            if(nl<256&&nl>=7&&!std::memcmp(r+46,"assets/",7)){
                std::string key(reinterpret_cast<const char*>(r+46),nl);
                if(key.find(char(0))!=key.npos)return false;
                if(key.find("/blockstates/")!=key.npos||key.find("/items/")!=key.npos||key.find("/models/")!=key.npos||key.find("/textures/")!=key.npos||key.find("/font/")!=key.npos||key.find("/particles/")!=key.npos||key.find("/atlases/")!=key.npos){
                    if(!entries.emplace(std::move(key),x).second||entries.size()>24576)return false;
                }
            }
            pos+=46+size_t(nl)+xl+cl;
        }
        return pos==dir.size();
    }
    const LocalResourcePack* overlay(const std::string& path)const{
        for(auto it=layers.rbegin();it!=layers.rend();++it)if((*it)->has_asset(path))return *it;
        return nullptr;
    }
    bool has(const std::string& path)const{return overlay(path)||entries.count(path);}
    bool read(const std::string& path,size_t cap,std::vector<uint8_t>& out){
        if(auto* layer=overlay(path))return layer->read_asset(path,out,cap)&&note_layer_read(path);
        return read_base(path,cap,out);
    }
    bool read_base(const std::string& path,size_t cap,std::vector<uint8_t>& out){
        auto it=entries.find(path);
        if(it==entries.end()||!it->second.bytes||it->second.bytes>cap)return false;
        const auto& e=it->second;
        if(e.packed>cap+65536||e.local>central||central-e.local<30)return false;
        uint8_t h[30]{};
        if(!read_at(e.local,h,sizeof h)||zip32(h)!=0x04034b50||zip16(h+6)!=e.flags||zip16(h+8)!=e.method||zip16(h+26)!=path.size())return false;
        auto matches=[&](unsigned off,uint32_t expected){uint32_t got=zip32(h+off);return got==expected||((e.flags&8)&&got==0);};
        if(!matches(14,e.crc)||!matches(18,e.packed)||!matches(22,e.bytes))return false;
        uint32_t data=e.local+30;
        if(path.size()>central-data)return false;
        char actual[256]{};
        if(path.size()>=sizeof actual||!read_at(data,reinterpret_cast<uint8_t*>(actual),path.size())||std::memcmp(actual,path.data(),path.size()))return false;
        uint32_t skip=uint32_t(path.size())+zip16(h+28);
        if(skip>central-data)return false;
        data+=skip;
        if(e.packed>central-data)return false;
        std::vector<uint8_t> packed(e.packed),result(e.bytes);
        if(!read_at(data,packed.data(),packed.size()))return false;
        if(e.method==0){if(e.packed!=e.bytes)return false;result.swap(packed);}
        else{
            z_stream z{};z.next_in=packed.data();z.avail_in=e.packed;z.next_out=result.data();z.avail_out=e.bytes;
            if(inflateInit2(&z,-MAX_WBITS)!=Z_OK)return false;
            int rc=inflate(&z,Z_FINISH);bool ok=rc==Z_STREAM_END&&z.total_in==e.packed&&z.total_out==e.bytes;inflateEnd(&z);if(!ok)return false;
        }
        if(crc32(0,result.data(),result.size())!=e.crc)return false;
        out.swap(result);return true;
    }
};
struct Json {json_t* v=nullptr;~Json(){if(v)json_decref(v);}
    bool read(Zip& z,const std::string& path){
        std::vector<uint8_t> data;
        if(!z.read(path,64*1024,data))return false;
        unsigned depth=0;bool str=false,esc=false;
        for(auto c:data){
            if(str){if(esc)esc=false;else if(c==92)esc=true;else if(c=='"')str=false;continue;}
            if(c=='"')str=true;else if(c=='{'||c=='['){if(++depth>24)return false;}else if(c=='}'||c==']'){if(!depth)return false;--depth;}
        }
        if(depth||str)return false;
        json_error_t error{};v=json_loadb(reinterpret_cast<const char*>(data.data()),data.size(),JSON_REJECT_DUPLICATES,&error);return json_is_object(v);
    }
};
std::string value(json_t* v){
    if(!json_is_string(v)||json_string_length(v)>224)return {};
    return {json_string_value(v),json_string_length(v)};
}
bool fields(json_t* v,std::initializer_list<const char*> names){
    if(!json_is_object(v))return false;
    const char* key;json_t* val;
    json_object_foreach(v,key,val){
        bool ok=false;for(auto n:names)if(std::strcmp(n,key)==0){ok=true;break;}
        if(!ok)return false;
    }
    return true;
}
bool resolve(Zip& z,const std::string& item,std::string& texture,uint8_t& kind){
    std::string ns,path;if(!identifier(item,"minecraft",ns,path))return false;
    Json root;if(!root.read(z,"assets/"+ns+"/items/"+path+".json")||!fields(root.v,{"model"}))return false;
    auto* def=json_object_get(root.v,"model");
    if(!fields(def,{"type","model"})||value(json_object_get(def,"type"))!="minecraft:model")return false;
    auto ref=value(json_object_get(def,"model"));std::string parent_ns,parent_path;
    if(!identifier(ref,ns,parent_ns,parent_path))return false;
    std::map<std::string,std::string> textures;std::set<std::string> seen;
    std::string tex;kind=0;
    for(unsigned depth=0;depth<8;++depth){
        if(!seen.insert(parent_ns+":"+parent_path).second)return false;
        if(parent_ns=="minecraft"&&(parent_path=="item/generated"||parent_path=="item/handheld"||parent_path=="item/handheld_rod")){
            for(auto& t:textures)if(t.first!="layer0"&&t.first!="particle")return false;
            auto it=textures.find("layer0");if(it==textures.end())return false;
            tex=it->second;kind=1;break;
        }
        if(parent_ns=="minecraft"&&parent_path=="block/cube_all"){
            for(auto& t:textures)if(t.first!="all"&&t.first!="particle")return false;
            auto it=textures.find("all");if(it==textures.end())return false;
            tex=it->second;kind=2;break;
        }
        Json model;if(!model.read(z,"assets/"+parent_ns+"/models/"+parent_path+".json")||!fields(model.v,{"parent","textures","display","gui_light","ambientocclusion"}))return false;
        auto* t=json_object_get(model.v,"textures");
        if(t&&(!json_is_object(t)||json_object_size(t)>32))return false;
        if(t){const char* key;json_t* val;
            json_object_foreach(t,key,val){
                if(std::strlen(key)>64)return false;
                auto s=value(val);if(s.empty())return false;
                if(s[0]!='#'&&s.find(':')==s.npos)s=parent_ns+":"+s;
                textures.emplace(key,std::move(s));
            }
        }
        if(textures.size()>64)return false;
        auto next=value(json_object_get(model.v,"parent"));
        std::string n,p;if(!identifier(next,parent_ns,n,p))return false;parent_ns=std::move(n);parent_path=std::move(p);
    }
    if(!kind)return false;
    seen.clear();
    while(!tex.empty()&&tex.front()=='#'){
        if(!seen.insert(tex).second)return false;
        auto it=textures.find(tex.substr(1));if(it==textures.end())return false;tex=it->second;
    }
    if(!identifier(tex,parent_ns,ns,path))return false;
    texture="assets/"+ns+"/textures/"+path+".png";
    return !z.has(texture+".mcmeta");
}
void be32(std::vector<uint8_t>& b,uint32_t x){for(int i=24;i>=0;i-=8)b.push_back(uint8_t(x>>i));}
struct StateBlock {uint16_t first,count;const char* name;const char* properties;};
constexpr StateBlock blocks779[]={
#include "vanilla_block_ids_779.inc"
};
using Props=std::map<std::string,std::string>;
std::vector<std::string> split(const std::string& s,char d){
    std::vector<std::string> out;size_t at=0;
    while(true){auto n=s.find(d,at);out.push_back(s.substr(at,n==s.npos?s.size()-at:n-at));if(n==s.npos)break;at=n+1;}
    return out;
}
bool state_props(const StateBlock& b,unsigned local,Props& out){
    if(local>=b.count)return false;
    Props result;
    if(*b.properties){
        auto pp=split(b.properties,';');
        for(auto it=pp.rbegin();it!=pp.rend();++it){
            auto e=it->find('=');if(e==it->npos)return false;
            auto choices=split(it->substr(e+1),'|');if(choices.empty())return false;
            result[it->substr(0,e)]=choices[local%choices.size()];local/=choices.size();
        }
    }
    if(local)return false;
    out.swap(result);return true;
}
bool variant_matches(const char* variant,const Props& props){
    if(!*variant)return true;
    for(const auto& term:split(variant,',')){
        auto eq=term.find('=');if(eq==term.npos)return false;
        auto at=props.find(term.substr(0,eq));if(at==props.end())return false;
        auto values=split(term.substr(eq+1),'|');
        if(std::find(values.begin(),values.end(),at->second)==values.end())return false;
    }
    return true;
}
bool multipart_matches(json_t* cond,const Props& props,bool& valid,unsigned depth=0){
    if(!json_is_object(cond)||depth>16){valid=false;return false;}
    bool match=true;const char* k;json_t* v;
    json_object_foreach(cond,k,v){
        if(!std::strcmp(k,"OR")||!std::strcmp(k,"AND")){
            if(!json_is_array(v)||!json_array_size(v)||json_array_size(v)>64){valid=false;return false;}
            bool all=!std::strcmp(k,"AND"),m=all;
            for(size_t i=0;i<json_array_size(v);++i){
                bool x=multipart_matches(json_array_get(v,i),props,valid,depth+1);
                m=all?(m&&x):(m||x);
            }
            match&=m;
        }else{
            auto at=props.find(k);
            std::string s;if(json_is_boolean(v))s=json_is_true(v)?"true":"false";else s=value(v);
            if(s.empty()){valid=false;return false;}
            auto choices=split(s,'|');
            match&=at!=props.end()&&std::find(choices.begin(),choices.end(),at->second)!=choices.end();
        }
    }
    return valid&&match;
}
struct Variant {std::string ns,path;unsigned x=0,y=0,z=0;bool lock=false;};
bool selection(json_t* v,Variant& a,bool& weighted){
    if(json_is_array(v)){
        size_t n=json_array_size(v);if(!n||n>64)return false;
        weighted|=n>1;v=json_array_get(v,0);
    }
    if(!json_is_object(v)||!identifier(value(json_object_get(v,"model")),"minecraft",a.ns,a.path))return false;
    auto angle=[&](const char* key,unsigned& out){
        auto* v0=json_object_get(v,key);if(!v0){out=0;return true;}
        if(!json_is_integer(v0))return false;
        auto i=json_integer_value(v0);if(i<0||i>270||i%90)return false;out=unsigned(i/90);return true;
    };
    auto* lock=json_object_get(v,"uvlock");if(lock&&!json_is_boolean(lock))return false;
    a.lock=json_is_true(lock);
    return angle("x",a.x)&&angle("y",a.y)&&angle("z",a.z);
}
bool choose(json_t* v,const Props& props,std::vector<Variant>& out,bool& weighted,bool& multipart){
    auto* variants=json_object_get(v,"variants");auto* parts=json_object_get(v,"multipart");
    if(variants&&parts)return false;
    if(variants){
        if(!json_is_object(variants))return false;
        const char* k;json_t* val;unsigned hits=0;
        json_object_foreach(variants,k,val)if(variant_matches(k,props)){
            Variant a;if(++hits!=1||!selection(val,a,weighted))return false;
            out.push_back(std::move(a));
        }
        return hits==1;
    }
    if(parts){
        multipart=true;if(!json_is_array(parts)||json_array_size(parts)>64)return false;
        for(size_t i=0;i<json_array_size(parts);++i){
            auto* p=json_array_get(parts,i);if(!json_is_object(p))return false;
            auto* when=json_object_get(p,"when");bool valid=true;
            bool apply=!when||multipart_matches(when,props,valid);
            if(!valid)return false;
            if(apply){Variant a;if(!selection(json_object_get(p,"apply"),a,weighted))return false;out.push_back(std::move(a));}
        }
        return true;
    }
    return false;
}
struct WeightedVariant {std::vector<Variant> models;uint16_t weight=1;};
bool weighted_combinations(json_t* root,const Props& props,std::vector<WeightedVariant>& out){
    std::vector<WeightedVariant> next(1);bool varied=false;
    auto append=[&](json_t* input){
        std::vector<WeightedVariant> group;bool array=json_is_array(input);size_t n=array?json_array_size(input):1;
        if(!n||n>16||next.size()>16/n)return false;
        varied|=n>1;
        for(size_t i=0;i<n;++i){auto* v=array?json_array_get(input,i):input;WeightedVariant choice;Variant model;bool ignored=false;
            if(!json_is_object(v)||!selection(v,model,ignored))return false;
            auto* weight=json_object_get(v,"weight");if(weight){if(!json_is_integer(weight)||json_integer_value(weight)<1||json_integer_value(weight)>65535)return false;choice.weight=uint16_t(json_integer_value(weight));}
            choice.models.push_back(std::move(model));group.push_back(std::move(choice));}
        std::vector<WeightedVariant> combined;combined.reserve(next.size()*group.size());
        for(auto& existing:next)for(auto& part:group){unsigned w=unsigned(existing.weight)*part.weight;if(w>65535||existing.models.size()>=64)return false;WeightedVariant choice=existing;choice.weight=uint16_t(w);choice.models.push_back(part.models.front());combined.push_back(std::move(choice));}
        next.swap(combined);return true;
    };
    auto* variants=json_object_get(root,"variants"),*parts=json_object_get(root,"multipart");
    if(variants&&parts)return false;
    if(variants){if(!json_is_object(variants))return false;const char* key;json_t* val;unsigned hits=0;json_object_foreach(variants,key,val)if(variant_matches(key,props)){if(++hits!=1||!append(val))return false;}if(hits!=1)return false;}
    else if(parts){if(!json_is_array(parts)||json_array_size(parts)>64)return false;for(size_t i=0;i<json_array_size(parts);++i){auto* part=json_array_get(parts,i);if(!json_is_object(part))return false;auto* when=json_object_get(part,"when");bool valid=true;bool yes=!when||multipart_matches(when,props,valid);if(!valid||(yes&&!append(json_object_get(part,"apply"))))return false;}}
    else return false;
    if(!varied||next.size()<2)return false;
    out.swap(next);return true;
}
struct Model {
    std::map<std::string,std::string> textures;
    std::set<std::string> forced;
    json_t* elements=nullptr;
    ~Model(){if(elements)json_decref(elements);}
};
bool texture_value(json_t* v,const std::string& ns,std::string& out,bool& force){
    if(json_is_object(v)){
        auto* b=json_object_get(v,"force_translucent");
        if(!json_is_boolean(b)||!fields(v,{"sprite","force_translucent"}))return false;
        force=json_is_true(b);v=json_object_get(v,"sprite");
    }
    auto s=value(v);if(s.empty())return false;
    if(s.front()!='#'&&s.find(':')==s.npos)s=ns+":"+s;
    out=std::move(s);return true;
}
bool load_model(Zip& z,const Variant& a,Model& m){
    auto ns=a.ns,path=a.path;std::set<std::string> seen;
    for(unsigned depth=0;depth<32;++depth){
        if(!seen.insert(ns+":"+path).second)return false;
        Json j;if(!j.read(z,"assets/"+ns+"/models/"+path+".json"))return false;
        auto* tex=json_object_get(j.v,"textures");
        if(tex){
            if(!json_is_object(tex)||json_object_size(tex)>64)return false;
            const char* k;json_t* v;json_object_foreach(tex,k,v){
                if(std::strlen(k)>64)return false;
                if(!m.textures.count(k)){
                    std::string s;bool force=false;if(!texture_value(v,ns,s,force))return false;
                    m.textures.emplace(k,std::move(s));if(force)m.forced.insert(k);
                }
            }
        }
        auto* e=json_object_get(j.v,"elements");
        if(e&&!m.elements){
            if(!json_is_array(e)||!json_array_size(e)||json_array_size(e)>64)return false;
            m.elements=json_incref(e);
        }
        if(m.textures.size()>128)return false;
        auto* parent=json_object_get(j.v,"parent");
        if(!parent){
            // Exact early upper pitcher assets intentionally contain particle
            // metadata only. Do not generalize to missing dynamic BE models.
            if(!m.elements&&ns=="minecraft"&&path.rfind("block/pitcher_crop_top_stage_",0)==0&&path.size()==30&&path.back()>='0'&&path.back()<='2'&&m.textures.size()==1&&m.textures.count("particle"))m.elements=json_array();
            return m.elements!=nullptr;
        }
        std::string n,p;if(!identifier(value(parent),ns,n,p))return false;ns=std::move(n);path=std::move(p);
    }
    return false;
}
bool model_texture(const Model& m,json_t* field,const std::string& fallback,std::string& out,bool& force){
    std::string s;auto ref=value(field);
    if(!ref.empty()&&ref.find(':')==ref.npos&&ref.find('/')==ref.npos&&m.textures.count(ref))s="#"+ref;
    else if(!texture_value(field,fallback,s,force))return false;
    std::set<std::string> seen;
    while(!s.empty()&&s.front()=='#'){
        const auto key=s.substr(1);if(!seen.insert(key).second)return false;
        auto at=m.textures.find(key);if(at==m.textures.end())return false;
        force|=m.forced.count(key)!=0;s=at->second;
    }
    std::string n,p;if(!identifier(s,fallback,n,p))return false;
    out="assets/"+n+"/textures/"+p+".png";return true;
}
struct AnimatedTexture {
    std::vector<std::pair<uint8_t,uint16_t>> sequence;bool interpolate=false;
    std::vector<ModTexturePixels> frames;
};
bool animation(Zip& z,const std::string& path,AnimatedTexture& out){
    std::vector<uint8_t> png;Json meta;
    if(!z.read(path,pack_png_max_bytes,png)||!meta.read(z,path+".mcmeta"))return false;
    auto* a=json_object_get(meta.v,"animation");if(!json_is_object(a))return false;
    auto* interpolate=json_object_get(a,"interpolate");
    if(interpolate&&!json_is_boolean(interpolate))return false;
    auto strip=std::unique_ptr<TextureStripPixels>(new(std::nothrow) TextureStripPixels);
    if(!strip||!decode_texture_strip_png(png.data(),png.size(),*strip))return false;
    unsigned n=strip->height/strip->width;
    if(!n||n>64)return false;
    auto* width=json_object_get(a,"width");auto* height=json_object_get(a,"height");
    if(width&&(!json_is_integer(width)||json_integer_value(width)!=strip->width))return false;
    if(height&&(!json_is_integer(height)||json_integer_value(height)!=strip->width))return false;
    AnimatedTexture next;next.interpolate=json_is_true(interpolate);next.frames.resize(n);
    auto dur=json_object_get(a,"frametime");json_int_t duration=1;
    if(dur){if(!json_is_integer(dur))return false;duration=json_integer_value(dur);if(duration<=0||duration>1200)return false;}
    auto* seq=json_object_get(a,"frames");
    if(seq){
        if(!json_is_array(seq)||!json_array_size(seq)||json_array_size(seq)>128)return false;
        for(size_t i=0;i<json_array_size(seq);++i){
            auto* entry=json_array_get(seq,i);auto d=duration;json_int_t ix=-1;
            if(json_is_integer(entry))ix=json_integer_value(entry);
            else if(json_is_object(entry)){
                auto* index=json_object_get(entry,"index");if(!json_is_integer(index))return false;ix=json_integer_value(index);
                auto* time=json_object_get(entry,"time");if(time){if(!json_is_integer(time))return false;d=json_integer_value(time);}
            }else return false;
            if(ix<0||ix>=n||d<=0||d>1200)return false;
            next.sequence.emplace_back(uint8_t(ix),uint16_t(d));
        }
    }else for(unsigned i=0;i<n;++i)next.sequence.emplace_back(uint8_t(i),uint16_t(duration));
    unsigned side=strip->width;
    for(unsigned i=0;i<n;++i)for(unsigned y=0;y<16;++y)for(unsigned x=0;x<16;++x){
        unsigned sy=i*side+(2*y+1)*side/32,sx=(2*x+1)*side/32;
        const auto* src=strip->rgba.data()+(sy*side+sx)*4;
        std::copy_n(src,4,next.frames[i].data()+(y*16+x)*4);
    }
    out=std::move(next);return true;
}
struct Tiles {
    Zip& z;
    std::vector<ModTexturePixels> pixels;
    std::map<std::string,std::pair<uint16_t,uint8_t>> ids;
    unsigned animated=0;std::set<std::string> animations,resampled_direct;
    std::map<std::pair<std::string,std::array<int,4>>,std::pair<uint16_t,uint8_t>> crops;
    std::unique_ptr<ModelSheetPixels> sheet;
    std::map<std::pair<std::string,uint16_t>,uint16_t> tinted;
    std::string sheet_path;
    std::set<std::string> invalid_direct;
    std::map<uint16_t,AnimatedTexture> runtime;
    unsigned runtime_frames=0;
    static unsigned alpha_class(const ModTexturePixels& px){
        unsigned a=0;for(size_t i=3;i<px.size();i+=4){if(px[i]&&px[i]!=255)return 2;if(!px[i])a=1;}return a;
    }
    explicit Tiles(Zip& zip):z(zip){
        ModTexturePixels t{};for(size_t i=0;i<t.size();i+=4){t[i]=255;t[i+2]=255;t[i+3]=255;}
        pixels.push_back(t);
    }
    bool locate(const std::string& name,uint16_t& tile,uint8_t& alpha){
        if(auto at=ids.find(name);at!=ids.end()){tile=at->second.first;alpha=at->second.second;return true;}
        if(pixels.size()>=3136||invalid_direct.count(name))return false;
        std::vector<uint8_t> png;ModTexturePixels px{};AnimatedTexture animated_tex;
        bool static_tile=z.read(name,mod_png16_max_bytes,png)&&decode_mod_png16(png.data(),png.size(),px);
        if(!static_tile&&z.overlay(name)&&z.read(name,pack_png_max_bytes,png)&&decode_pack_png16(png.data(),png.size(),px)){
            static_tile=true;resampled_direct.insert(name);
        }
        if(!static_tile){
            if(!z.has(name+".mcmeta")||!animation(z,name,animated_tex)){if(invalid_direct.size()<4096)invalid_direct.insert(name);return false;}
            px=animated_tex.frames[animated_tex.sequence.front().first];++animated;animations.insert(name);
        }
        tile=uint16_t(pixels.size());alpha=0;
        for(size_t i=3;i<px.size();i+=4){
            if(px[i]&&px[i]!=255){alpha=2;break;}if(!px[i])alpha=1;
        }
        pixels.push_back(px);ids.emplace(name,std::make_pair(tile,alpha));
        if(!animated_tex.frames.empty()&&!animated_tex.interpolate&&name.find("/water_still.png")==name.npos&&name.find("/lava_still.png")==name.npos&&
           runtime.size()<BlockTextureAnimations::tile_cap&&animated_tex.frames.size()<=BlockTextureAnimations::frame_cap-runtime_frames&&
           std::all_of(animated_tex.frames.begin(),animated_tex.frames.end(),[&](const auto& frame){return alpha_class(frame)==alpha;})){
            runtime_frames+=unsigned(animated_tex.frames.size());
            runtime.emplace(tile,std::move(animated_tex));
        }
        return true;
    }
    bool sheet_image(const std::string& path){
        if(sheet&&sheet_path==path)return true;
        if(!sheet){sheet.reset(new(std::nothrow) ModelSheetPixels);if(!sheet)return false;}
        std::vector<uint8_t> png;
        if(!z.read(path,pack_png_max_bytes,png)||!decode_model_sheet_png(png.data(),png.size(),*sheet))return false;
        sheet_path=path;return true;
    }
    bool locate_face(const std::string& name,std::array<int,4>& uv,uint16_t& tile,uint8_t& alpha,bool& resampled){
        if(locate(name,tile,alpha)){resampled|=resampled_direct.count(name)!=0;return true;}
        // Exact normalized model UV crop sampled at 16x16 pixel centers.
        // Non-square sheets and higher resolution regions are explicitly
        // downsampled; animated sheet overrides remain unsupported here.
        auto key=std::make_pair(name,uv);
        if(auto at=crops.find(key);at!=crops.end()){
            tile=at->second.first;alpha=at->second.second;uv={0,0,256,256};resampled=true;return true;
        }
        if(pixels.size()>=3136)return false;
        if(z.has(name+".mcmeta")){Json meta;if(!meta.read(z,name+".mcmeta")||json_object_get(meta.v,"animation"))return false;}
        if(!sheet_image(name))return false;
        ModTexturePixels px{};
        for(int y=0;y<16;++y)for(int x=0;x<16;++x){
            int sx=(uv[0]*32+(uv[2]-uv[0])*(2*x+1))*int(sheet->width)/(256*32);
            int sy=(uv[1]*32+(uv[3]-uv[1])*(2*y+1))*int(sheet->height)/(256*32);
            sx=std::clamp(sx,0,int(sheet->width)-1);sy=std::clamp(sy,0,int(sheet->height)-1);
            const auto* src=sheet->rgba.data()+(size_t(sy)*sheet->width+size_t(sx))*4;
            std::copy_n(src,4,px.data()+(y*16+x)*4);
        }
        tile=uint16_t(pixels.size());alpha=uint8_t(alpha_class(px));pixels.push_back(px);crops.emplace(std::move(key),std::make_pair(tile,alpha));uv={0,0,256,256};resampled=true;
        return true;
    }

    bool tint(uint16_t input,const std::string& dye,uint16_t& output){
        auto key=std::make_pair(dye,input);
        if(auto at=tinted.find(key);at!=tinted.end()){output=at->second;return true;}
        if(input>=pixels.size()||pixels.size()>=3136)return false;
        uint16_t wool=0;uint8_t alpha=0;
        if(!locate("assets/minecraft/textures/block/"+dye+"_wool.png",wool,alpha)||pixels.size()>=3136)return false;
        unsigned mean[3]{};
        for(size_t i=0;i<1024;i+=4)for(unsigned c=0;c<3;++c)mean[c]+=pixels[wool][i+c];
        for(auto& c:mean)c/=256;
        auto px=pixels[input];
        for(size_t i=0;i<px.size();i+=4)for(unsigned c=0;c<3;++c)px[i+c]=uint8_t((px[i+c]*mean[c]+127)/255);
        output=uint16_t(pixels.size());pixels.push_back(px);tinted.emplace(std::move(key),output);return true;
    }

};
using Point=std::array<int,3>;
struct Face {uint16_t tile=0;std::array<int,4> uv{};uint8_t code=0,cull=0,alpha=0,tint=0;};
struct MaterialElement {Point lo{},hi{};bool shade=true,turned=false,sheet_resampled=false;std::array<Face,6> faces{};std::array<Point,24> transformed{};};
struct ElementRotation {
    std::array<double,3> origin{};
    std::array<double,3> sine{},cosine{1,1,1};
    bool rescale=false,turned=false;
    bool load(json_t* rotation){
        if(!rotation)return true;
        if(!json_is_object(rotation)||!fields(rotation,{"origin","axis","angle","rescale","x","y","z"}))return false;
        auto* p=json_object_get(rotation,"origin");if(!json_is_array(p)||json_array_size(p)!=3)return false;
        for(unsigned i=0;i<3;++i){
            auto* v=json_array_get(p,i);if(!json_is_number(v))return false;double n=json_number_value(v)*16;
            if(!std::isfinite(n)||n< -256||n>512)return false;
            origin[i]=n;
        }
        auto* r=json_object_get(rotation,"rescale");if(r&&!json_is_boolean(r))return false;rescale=json_is_true(r);
        std::array<double,3> angles{};
        auto* legacy_axis=json_object_get(rotation,"axis");auto* legacy_angle=json_object_get(rotation,"angle");
        if(legacy_axis||legacy_angle){
            auto a=value(legacy_axis);if(a.size()!=1||a[0]<'x'||a[0]>'z'||!json_is_number(legacy_angle))return false;
            double n=json_number_value(legacy_angle);if(!std::isfinite(n)||std::abs(n)>360)return false;
            if(rescale&&std::abs(n)!=0&&std::abs(n)!=22.5&&std::abs(n)!=45)return false;
            angles[unsigned(a[0]-'x')]=n;
        }else{
            if(rescale)return false;
            const char* names[]={"x","y","z"};
            for(unsigned i=0;i<3;++i)if(auto* v=json_object_get(rotation,names[i])){
                if(!json_is_number(v))return false;
                angles[i]=json_number_value(v);if(!std::isfinite(angles[i])||std::abs(angles[i])>360)return false;
            }
        }
        constexpr double rad=3.14159265358979323846/180;
        for(unsigned i=0;i<3;++i){turned|=angles[i]!=0;sine[i]=std::sin(angles[i]*rad);cosine[i]=std::cos(angles[i]*rad);}
        return true;
    }
    bool project(Point q,const Variant& a,Point& out)const{
        std::array<double,3> p{};
        for(unsigned i=0;i<3;++i)p[i]=q[i]-origin[i];
        for(unsigned i=0;i<3;++i){
            auto u=(i+1)%3,v=(i+2)%3;auto x=p[u],y=p[v];
            auto scale=rescale?1/cosine[i]:1;
            p[u]=scale*(x*cosine[i]-y*sine[i]);p[v]=scale*(x*sine[i]+y*cosine[i]);
        }
        for(unsigned i=0;i<3;++i)p[i]+=origin[i]-128;
        for(unsigned i=0;i<a.x;++i){double y=p[1];p[1]=p[2];p[2]=-y;}
        for(unsigned i=0;i<a.y;++i){double x=p[0];p[0]=-p[2];p[2]=x;}
        for(unsigned i=0;i<a.z;++i){double x=p[0];p[0]=p[1];p[1]=-x;}
        for(unsigned i=0;i<3;++i){
            auto n=p[i]+128;if(!std::isfinite(n)||n< -256.5||n>512.5)return false;
            out[i]=int(std::lround(n));if(out[i]< -256||out[i]>512)return false;
        }
        return true;
    }
};
int face_index(const std::string& s){
    static constexpr const char* names[]={"west","east","down","up","north","south"};
    for(int i=0;i<6;++i)if(s==names[i])return i;
    return -1;
}
bool fixed(json_t* v,int& q,int lo,int hi){
    if(!json_is_number(v))return false;
    double d=json_number_value(v)*16;
    if(!std::isfinite(d)||d<lo||d>hi)return false;
    q=int(std::lround(d));return true;
}
bool point(json_t* v,Point& p){
    if(!json_is_array(v)||json_array_size(v)!=3)return false;
    for(unsigned i=0;i<3;++i)if(!fixed(json_array_get(v,i),p[i],-256,512))return false;
    return true;
}
Point turn(Point p,const Variant& a){
    for(auto& k:p)k-=128;
    for(unsigned i=0;i<a.x;++i){int y=p[1];p[1]=p[2];p[2]=-y;}
    for(unsigned i=0;i<a.y;++i){int x=p[0];p[0]=-p[2];p[2]=x;}
    for(unsigned i=0;i<a.z;++i){int x=p[0];p[0]=p[1];p[1]=-x;}
    for(auto& k:p)k+=128;
    return p;
}
using Corners=std::array<Point,4>;
Corners face_points(Point l,Point h,int axis,int dir){
    Corners pts{};int u=(axis+1)%3,v=(axis+2)%3;
    for(unsigned i=0;i<4;++i){
        auto& p=pts[i];p[axis]=dir>0?h[axis]:l[axis];
        p[u]=(i==1||i==2)?h[u]:l[u];p[v]=(i>=2)?h[v]:l[v];
    }
    return pts;
}
std::array<int,2> uvpoint(int face,Point p){
    auto x=p[0],y=p[1],z=p[2];
    switch(face){
        case 0:return {z,256-y};case 1:return {256-z,256-y};case 2:return {x,256-z};
        case 3:return {x,z};case 4:return {256-x,256-y};default:return {x,256-y};
    }
}
std::array<int,4> uvbounds(const Corners& c,int face,std::array<std::array<int,2>,4>& uv){
    std::array<int,4> bounds{512,512,-256,-256};
    for(size_t i=0;i<4;++i){uv[i]=uvpoint(face,c[i]);for(int d=0;d<2;++d){bounds[d]=std::min(bounds[d],uv[i][d]);bounds[d+2]=std::max(bounds[d+2],uv[i][d]);}}
    return bounds;
}
bool element(json_t* v,const Variant& a,const Model& m,Tiles& tiles,MaterialElement& out){
    if(!json_is_object(v))return false;
    ElementRotation rotation;if(!rotation.load(json_object_get(v,"rotation")))return false;
    out.turned=rotation.turned;
    Point l{},h{};if(!point(json_object_get(v,"from"),l)||!point(json_object_get(v,"to"),h))return false;
    unsigned flat=0,reversed=0;for(int i=0;i<3;++i){reversed+=l[i]>h[i];flat+=l[i]==h[i];}if(flat>1||reversed>1)return false;
    const bool inward=reversed!=0;
    if(inward){
        // Vanilla inward-facing cutout shells are inset by less than a Q4
        // quantum. Preserve their original reversed winding, with a minimum
        // one-quantum inward separation from the outer shell to avoid z-fight.
        for(int i=0;i<3;++i){if(l[i]==0)l[i]=1;else if(l[i]==256)l[i]=255;if(h[i]==0)h[i]=1;else if(h[i]==256)h[i]=255;}
        out.turned=true;
    }
    Point nl{512,512,512},nh{-256,-256,-256};
    for(unsigned c=0;c<8;++c){Point p{};for(unsigned i=0;i<3;++i)p[i]=(c&(1<<i))?h[i]:l[i];p=turn(p,a);for(unsigned i=0;i<3;++i){nl[i]=std::min(nl[i],p[i]);nh[i]=std::max(nh[i],p[i]);}}
    out.lo=nl;out.hi=nh;
    if(auto* shade=json_object_get(v,"shade")){if(!json_is_boolean(shade))return false;out.shade=json_is_true(shade);}
    auto* faces=json_object_get(v,"faces");if(!json_is_object(faces)||json_object_size(faces)>6)return false;
    const char* name;json_t* fd;unsigned visible=0;
    json_object_foreach(faces,name,fd){
        int old=face_index(name);if(old<0||!json_is_object(fd))return false;
        int axis=old/2,dir=old%2?1:-1;bool degenerate=false;
        for(int i=0;i<3;++i)if(i!=axis&&l[i]==h[i])degenerate=true;
        if(degenerate)continue;
        Point probe{128,128,128};probe[axis]+=dir;
        probe=turn(probe,a);int ax=-1;
        for(int i=0;i<3;++i)if(probe[i]!=128)ax=i;
        if(ax<0)return false;
        int sgn=probe[ax]>128?1:-1,face=ax*2+(sgn>0);
        auto pts=face_points(l,h,axis,dir),canonical=face_points(nl,nh,ax,sgn),trans=pts;
        for(auto& q:trans)q=turn(q,a);
        if(inward)canonical=trans;
        std::array<std::array<int,2>,4> uv{};
        auto bounds=uvbounds(pts,old,uv),rect=bounds;
        if(auto* f=json_object_get(fd,"uv")){
            if(!json_is_array(f)||json_array_size(f)!=4)return false;
            for(unsigned i=0;i<4;++i)if(!fixed(json_array_get(f,i),rect[i],0,256))return false;
        }
        for(auto q:rect)if(q<0||q>256)return false;
        if(rect[0]==rect[2]||rect[1]==rect[3])return false;
        bool flipu=rect[0]>rect[2],flipv=rect[1]>rect[3];
        if(flipu)std::swap(rect[0],rect[2]);
        if(flipv)std::swap(rect[1],rect[3]);
        if(a.lock&&!inward)bounds=uvbounds(canonical,face,uv);
        int rot=0;if(auto* f=json_object_get(fd,"rotation")){if(!json_is_integer(f))return false;auto i=json_integer_value(f);if(i<0||i>270||i%90)return false;rot=int(i/90);}
        Face r;r.uv=rect;for(unsigned i=0;i<4;++i){
            auto at=std::find(trans.begin(),trans.end(),canonical[i]);
            if((!a.lock||inward)&&at==trans.end())return false;
            auto pair=uv[a.lock&&!inward?i:size_t(at-trans.begin())];
            if(flipu)pair[0]=bounds[0]+bounds[2]-pair[0];
            if(flipv)pair[1]=bounds[1]+bounds[3]-pair[1];
            bool left=std::abs(pair[0]-bounds[0])<=std::abs(pair[0]-bounds[2]);
            bool bottom=std::abs(pair[1]-bounds[3])<=std::abs(pair[1]-bounds[1]);
            int code=bottom?(left?0:1):(left?3:2);r.code|=uint8_t(((code+rot)%4)<<(2*i));
        }
        std::string tx;bool force=false;
        if(!model_texture(m,json_object_get(fd,"texture"),a.ns,tx,force)||!tiles.locate_face(tx,r.uv,r.tile,r.alpha,out.sheet_resampled))return false;
        if(force)r.alpha=2;
        if(auto* tint=json_object_get(fd,"tintindex")){if(!json_is_integer(tint))return false;auto t=json_integer_value(tint);if(t< -1||t>1)return false;
            if(t==1&&(value(json_object_get(fd,"texture"))!="#stem"||(tx!="assets/minecraft/textures/block/pink_petals_stem.png"&&tx!="assets/minecraft/textures/block/wildflowers_stem.png")))return false;
            r.tint=t>=0;}
        auto cull=value(json_object_get(fd,"cullface"));r.cull=!out.turned&&cull==name&&(sgn<0?nl[ax]==0:nh[ax]==256);
        if(out.turned){
            for(unsigned i=0;i<4;++i){
                auto at=std::find(trans.begin(),trans.end(),canonical[i]);
                if(at==trans.end()||!rotation.project(pts[size_t(at-trans.begin())],a,out.transformed[size_t(face)*4+i]))return false;
            }
            auto q=out.transformed.data()+size_t(face)*4;Point u{},w{};
            for(unsigned i=0;i<3;++i){u[i]=q[1][i]-q[0][i];w[i]=q[3][i]-q[0][i];}
            if(u[1]*w[2]-u[2]*w[1]==0&&u[2]*w[0]-u[0]*w[2]==0&&u[0]*w[1]-u[1]*w[0]==0)return false;
        }
        out.faces[face]=r;++visible;
    }
    return visible>0;
}
void le16(std::vector<uint8_t>& b,uint16_t v){b.push_back(uint8_t(v));b.push_back(uint8_t(v>>8));}
void le32(std::vector<uint8_t>& b,uint32_t v){le16(b,uint16_t(v));le16(b,uint16_t(v>>16));}
bool serialize_elements(const std::vector<MaterialElement>& e,std::vector<uint8_t>& bytes,unsigned& elements,bool& sheet,bool approx_dynamic=false){
    if(e.empty()){bytes={16,0};elements=0;return true;}
    bool cube=!approx_dynamic&&e.size()==1&&e[0].lo==Point{0,0,0}&&e[0].hi==Point{256,256,256}&&e[0].shade&&!e[0].turned;
    bool opaque=cube;
    for(auto& f:e[0].faces){
        cube&=f.tile&&f.cull&&f.uv==std::array<int,4>{0,0,256,256};
        opaque&=f.alpha==0;
    }
    bytes={uint8_t(1+(cube?4:0)+(cube&&opaque?2:0)+(approx_dynamic?8:0)),uint8_t(e.size())};elements=unsigned(e.size());
    for(const auto& r:e){
        sheet|=r.sheet_resampled;
        for(int q:r.lo)le16(bytes,uint16_t(q));
        for(int q:r.hi)le16(bytes,uint16_t(q));
        bytes.push_back(r.shade);bytes.push_back(r.turned);
        for(const auto& f:r.faces){le16(bytes,f.tile);for(int q:f.uv)le16(bytes,uint16_t(q));bytes.insert(bytes.end(),{f.code,f.cull,f.alpha,f.tint});}
        if(r.turned)for(const auto& q:r.transformed)for(int n:q)le16(bytes,uint16_t(n));
    }
    return true;
}
using ModelCache=std::map<std::string,std::unique_ptr<Model>>;
bool material_bytes(Zip& z,Tiles& tiles,const std::vector<Variant>& choices,std::vector<uint8_t>& bytes,unsigned& elements,bool& sheet,ModelCache& cached){
    std::vector<MaterialElement> e;
    for(const auto& a:choices){
        auto key=a.ns+":"+a.path;auto at=cached.find(key);
        if(at==cached.end()){
            if(cached.size()>=64)cached.clear();
            std::unique_ptr<Model> m(new(std::nothrow) Model);
            if(m&&!load_model(z,a,*m))m.reset();
            at=cached.emplace(std::move(key),std::move(m)).first;
        }
        if(!at->second)return false;
        const auto& m=*at->second;
        for(size_t i=0;i<json_array_size(m.elements);++i){
            MaterialElement row;if(e.size()>=64||!element(json_array_get(m.elements,i),a,m,tiles,row))return false;
            e.push_back(std::move(row));
        }
    }
    return serialize_elements(e,bytes,elements,sheet);
}

using UV=std::array<double,4>;
using UVFaces=std::array<UV,6>;
std::string chest_texture(std::string block){
    if(block.rfind("waxed_",0)==0)block=block.substr(6);
    static const std::pair<const char*,const char*> chest[]={{"chest","normal"},{"trapped_chest","trapped"},{"ender_chest","ender"},{"copper_chest","copper"},{"exposed_copper_chest","copper_exposed"},{"weathered_copper_chest","copper_weathered"},{"oxidized_copper_chest","copper_oxidized"}};
    for(auto& c:chest)if(block==c.first)return c.second;
    return {};
}
bool dye_color(const std::string& name){
    for(const char* color:{"white","orange","magenta","light_blue","yellow","lime","pink","gray","light_gray","cyan","purple","blue","brown","green","red","black"})if(name==color)return true;
    return false;
}
bool ends_with(const std::string& s,const std::string& suffix){return s.size()>=suffix.size()&&s.compare(s.size()-suffix.size(),suffix.size(),suffix)==0;}
std::string prop(const Props& p,const std::string& k){auto it=p.find(k);return it==p.end()?"":it->second;}
std::string head_texture(std::string n){
    auto at=n.find("_wall_");if(at!=n.npos)n.replace(at,6,"_");
    if(n=="skeleton_skull")return "entity/skeleton/skeleton";
    if(n=="wither_skeleton_skull")return "entity/skeleton/wither_skeleton";
    if(n=="creeper_head")return "entity/creeper/creeper";
    if(n=="zombie_head")return "entity/zombie/zombie";
    if(n=="player_head")return "entity/player/wide/steve"; // default proxy; dynamic profile not fabricated
    if(n=="piglin_head")return "entity/piglin/piglin";
    if(n=="dragon_head")return "entity/enderdragon/dragon";
    return {};
}
int heading(const std::string& s){
    if(s=="north")return 0;
    if(s=="east")return 1;
    if(s=="south")return 2;
    if(s=="west")return 3;
    return -1;
}
int angle_index(const std::string& s){
    if(s.empty()||s.size()>2)return -1;
    unsigned n=0;for(char c:s){if(c<'0'||c>'9')return -1;n=n*10+unsigned(c-'0');}
    return n<16?int(n):-1;
}
std::string copper_statue_texture(std::string name){
    if(name.rfind("waxed_",0)==0)name.erase(0,6);
    if(name=="copper_golem_statue")return "entity/copper_golem/copper_golem";
    for(auto* stage:{"exposed","weathered","oxidized"})if(name==std::string(stage)+"_copper_golem_statue")return "entity/copper_golem/copper_golem_"+std::string(stage);
    return {};
}
bool special_name(const std::string& path){
    if(!copper_statue_texture(path).empty()||path=="decorated_pot"||path=="conduit"||path=="end_portal"||path=="end_gateway")return true;
    if(!chest_texture(path).empty()||!head_texture(path).empty()||path=="shulker_box")return true;
    if(ends_with(path,"_shulker_box"))return dye_color(path.substr(0,path.size()-12));
    if(ends_with(path,"_wall_banner"))return dye_color(path.substr(0,path.size()-12));
    if(ends_with(path,"_banner"))return dye_color(path.substr(0,path.size()-7));
    return false;
}
json_t* numbers(const double* values,unsigned n){
    json_t* a=json_array();if(!a)return nullptr;
    for(unsigned i=0;i<n;++i){auto* v=json_real(values[i]);if(!v||json_array_append_new(a,v)){json_decref(a);return nullptr;}}
    return a;
}
bool set_json(json_t* object,const char* key,json_t* value0){return value0&&json_object_set_new(object,key,value0)==0;}
bool proxy_box(Tiles& tiles,const std::string& texture,const Point& lo,const Point& hi,const UVFaces& uv,const Variant& a,std::vector<MaterialElement>& result,double yangle=0,Point origin={8,8,8}){
    Json object;object.v=json_object();if(!object.v)return false;
    double l[]={double(lo[0]),double(lo[1]),double(lo[2])},h[]={double(hi[0]),double(hi[1]),double(hi[2])};
    if(!set_json(object.v,"from",numbers(l,3))||!set_json(object.v,"to",numbers(h,3)))return false;
    if(yangle!=0){
        auto* rotation=json_object();if(!rotation)return false;
        if(!set_json(object.v,"rotation",rotation))return false;
        double o[]={double(origin[0]),double(origin[1]),double(origin[2])};
        if(!set_json(rotation,"axis",json_string("y"))||!set_json(rotation,"angle",json_real(yangle))||!set_json(rotation,"origin",numbers(o,3)))return false;
    }
    auto* faces=json_object();if(!faces||!set_json(object.v,"faces",faces))return false;
    const char* names[]={"west","east","down","up","north","south"};
    std::string tex="minecraft:"+texture;
    for(unsigned i=0;i<6;++i){
        auto* f=json_object();if(!f||!set_json(faces,names[i],f))return false;
        if(!set_json(f,"texture",json_string(tex.c_str()))||!set_json(f,"uv",numbers(uv[i].data(),4)))return false;
    }
    Model m;MaterialElement e;if(!element(object.v,a,m,tiles,e))return false;result.push_back(std::move(e));return true;
}
UVFaces box_uv(Point lo,Point hi,int tx,int ty,unsigned sw=64,unsigned sh=64){
    int w=hi[0]-lo[0],h=hi[1]-lo[1],d=hi[2]-lo[2];
    UVFaces uv{{UV{double(tx),double(ty+d),double(tx+d),double(ty+d+h)},UV{double(tx+d+w),double(ty+d),double(tx+d+w+d),double(ty+d+h)},
      UV{double(tx+d+w),double(ty),double(tx+d+w+w),double(ty+d)},UV{double(tx+d),double(ty),double(tx+d+w),double(ty+d)},
      UV{double(tx+d),double(ty+d),double(tx+d+w),double(ty+d+h)},UV{double(tx+d+w+d),double(ty+d),double(tx+2*d+2*w),double(ty+d+h)}}};
    for(auto& f:uv){f[0]*=16.0/sw;f[2]*=16.0/sw;f[1]*=16.0/sh;f[3]*=16.0/sh;}
    return uv;
}
bool proxy_elements(Tiles& tiles,const std::string& name,const Props& props,std::vector<MaterialElement>& result){
    Variant a;a.ns="minecraft";
    auto chest=chest_texture(name);auto statue=copper_statue_texture(name);
    if(!statue.empty()){
        int y=heading(prop(props,"facing"));if(y<0)return false;a.y=unsigned(y);
        auto pose=prop(props,"copper_golem_pose");if(pose.empty())pose="standing";
        if(pose!="standing"&&pose!="sitting"&&pose!="running"&&pose!="star")return false;
        auto piece=[&](Point l,Point h,Point dims,int tx,int ty){return proxy_box(tiles,statue,l,h,box_uv({0,0,0},dims,tx,ty),a,result);};
        // Independent coarse silhouette, four static poses; texture regions
        // selected from the actual oxidation sheet, not copied model code.
        int b=pose=="sitting"?0:3;
        if(!piece({4,b+6,3},{12,b+12,13},{8,6,10},0,0)||!piece({5,b,5},{11,b+7,11},{8,8,6},0,14))return false;
        if(pose=="star"){
            if(!piece({1,5,6},{5,8,10},{4,6,4},36,16)||!piece({11,5,6},{15,8,10},{4,6,4},36,16))return false;
        }else if(!piece({3,b,6},{5,b+6,10},{4,6,4},36,16)||!piece({11,b,6},{13,b+6,10},{4,6,4},36,16))return false;
        if(pose=="sitting"){
            if(!piece({5,0,2},{8,3,7},{4,4,4},0,28)||!piece({8,0,2},{11,3,7},{4,4,4},16,28))return false;
        }else if(pose=="running"){
            if(!piece({5,0,3},{8,4,8},{4,4,4},0,28)||!piece({8,0,8},{11,4,13},{4,4,4},16,28))return false;
        }else if(!piece({5,0,6},{8,4,10},{4,4,4},0,28)||!piece({8,0,6},{11,4,10},{4,4,4},16,28))return false;
    }else if(name=="decorated_pot"){
        int y=heading(prop(props,"facing"));if(y<0)return false;a.y=unsigned(y);
        UVFaces side;side.fill(UV{0,0,16,16});
        if(!proxy_box(tiles,"entity/decorated_pot/decorated_pot_side",{2,1,2},{14,13,14},side,a,result))return false;
        UVFaces base;base.fill(UV{0,4,16,6});
        if(!proxy_box(tiles,"entity/decorated_pot/decorated_pot_base",{3,0,3},{13,1,13},base,a,result)||!proxy_box(tiles,"entity/decorated_pot/decorated_pot_base",{5,13,5},{11,16,11},base,a,result))return false;
    }else if(name=="end_portal"||name=="end_gateway"){
        // Static recognizable starfield from the exact local portal sheet.
        // No claim of the original multilayer shader or gateway beam effects.
        UVFaces uv;uv.fill(UV{0,0,4,4});Point l=name=="end_portal"?Point{0,12,0}:Point{0,0,0},h=name=="end_portal"?Point{16,12,16}:Point{16,16,16};
        if(!proxy_box(tiles,"entity/end_portal/end_portal",l,h,uv,a,result))return false;
    }else if(name=="conduit"){
        Point l{5,5,5},h{11,11,11};if(!proxy_box(tiles,"entity/conduit/base",l,h,box_uv(l,h,0,0,32,16),a,result))return false;
    }else if(!chest.empty()){
        int y=heading(prop(props,"facing"));if(y<0)return false;a.y=unsigned(y);
        auto kind=prop(props,"type");if(kind.empty())kind="single";
        if(kind!="single"&&kind!="left"&&kind!="right")return false;
        if(kind!="single")chest+="_"+kind;
        std::string tex="entity/chest/"+chest;
        int x0=kind=="right"?0:1,x1=kind=="left"?16:15;
        Point l{x0,0,1},h{x1,10,15};
        if(!proxy_box(tiles,tex,l,h,box_uv(l,h,0,19),a,result))return false;
        l={x0,10,1};h={x1,15,15};if(!proxy_box(tiles,tex,l,h,box_uv(l,h,0,0),a,result))return false;
        int lx0=kind=="single"?7:kind=="left"?15:0,lx1=kind=="single"?9:kind=="left"?16:1;
        l={lx0,8,0};h={lx1,12,1};if(!proxy_box(tiles,tex,l,h,box_uv(l,h,0,0),a,result))return false;
    }else if(name=="shulker_box"||ends_with(name,"_shulker_box")){
        auto color=name=="shulker_box"?std::string{}:name.substr(0,name.size()-12);
        if(!color.empty()&&!dye_color(color))return false;
        std::string tex="entity/shulker/shulker"+(color.empty()?std::string{}:"_"+color);
        std::string face=prop(props,"facing");
        if(face=="up"){}
        else if(face=="down")a.x=2;
        else if(face=="north")a.x=1;
        else if(face=="south")a.x=3;
        else if(face=="east"){a.x=1;a.y=1;}
        else if(face=="west"){a.x=3;a.y=1;}else return false;
        Point l{0,0,0},h{16,8,16};
        if(!proxy_box(tiles,tex,l,h,box_uv(l,h,0,28),a,result))return false;
        l={0,8,0};h={16,16,16};if(!proxy_box(tiles,tex,l,h,box_uv(l,h,0,0),a,result))return false;
    }else if(ends_with(name,"_banner")){
        bool wall=ends_with(name,"_wall_banner");auto dye=name.substr(0,name.size()-(wall?12:7));if(!dye_color(dye))return false;
        double turn=0;
        if(wall){int y=heading(prop(props,"facing"));if(y<0)return false;a.y=unsigned(y);}
        else{int angle=angle_index(prop(props,"rotation"));if(angle<0)return false;turn=-angle*22.5;}
        std::string tex="entity/banner/banner_base";
        UVFaces uv;uv.fill(UV{.25,.25,5.25,10.25});
        Point l=wall?Point{2,-16,14}:Point{2,0,7},h=wall?Point{14,15,15}:Point{14,31,8};
        if(!proxy_box(tiles,tex,l,h,uv,a,result,turn))return false;
        for(auto& face:result[0].faces)if(face.tile){
            uint16_t t;if(!tiles.tint(face.tile,dye,t))return false;face.tile=t;
        }
        uv.fill(UV{11,0,16,.5});l=wall?Point{1,14,13}:Point{1,30,6};h=wall?Point{15,16,16}:Point{15,32,9};
        if(!proxy_box(tiles,tex,l,h,uv,a,result,turn))return false;
        if(!wall){uv.fill(UV{11,1,12,8});if(!proxy_box(tiles,tex,{7,0,7},{9,32,9},uv,a,result,turn))return false;}
    }else{
        auto tex=head_texture(name);if(tex.empty())return false;
        if(!tiles.sheet_image("assets/minecraft/textures/"+tex+".png"))return false;
        bool wall=name.find("_wall_")!=name.npos;double turn=0;
        if(wall){int y=heading(prop(props,"facing"));if(y<0)return false;a.y=unsigned(y);}
        else{int angle=angle_index(prop(props,"rotation"));if(angle<0)return false;turn=180-angle*22.5;}
        if(tex=="entity/enderdragon/dragon"){
            Point l=wall?Point{2,3,6}:Point{2,0,3},hi=wall?Point{14,15,16}:Point{14,12,13};
            if(!proxy_box(tiles,tex,l,hi,box_uv({0,0,0},{16,16,16},0,0,256,256),a,result,turn,{8,4,8}))return false;
            l=wall?Point{4,5,2}:Point{4,2,0};hi=wall?Point{12,11,6}:Point{12,8,3};
            if(!proxy_box(tiles,tex,l,hi,box_uv({0,0,0},{12,8,16},0,32,256,256),a,result,turn,{8,4,8}))return false;
            return true;
        }
        if(tiles.sheet->width!=64||(tiles.sheet->height!=32&&tiles.sheet->height!=64))return false;
        UVFaces uv{{UV{0,8,8,16},UV{16,8,24,16},UV{16,0,24,8},UV{8,0,16,8},UV{8,8,16,16},UV{24,8,32,16}}};
        auto h=tiles.sheet->height;
        for(auto& u:uv){u[0]/=4;u[2]/=4;u[1]*=16.0/h;u[3]*=16.0/h;}
        Point l=wall?Point{4,4,8}:Point{4,0,4},hi=wall?Point{12,12,16}:Point{12,8,12};
        if(!proxy_box(tiles,tex,l,hi,uv,a,result,turn,{8,4,8}))return false;
        if(tex=="entity/piglin/piglin"){
            // Approximate snout protrusion and ears, actual sheet regions.
            Point snout=wall?Point{6,6,6}:Point{6,2,2},end=wall?Point{10,9,8}:Point{10,5,4};
            if(!proxy_box(tiles,tex,snout,end,box_uv({0,0,0},{4,3,2},0,0),a,result,turn,{8,4,8}))return false;
        }
    }
    return !result.empty();
}
bool proxy_material(Tiles& tiles,const std::string& name,const Props& props,std::vector<uint8_t>& bytes,unsigned& elements,bool& sheet){
    std::vector<MaterialElement> result;if(!proxy_elements(tiles,name,props,result))return false;
    return serialize_elements(result,bytes,elements,sheet,true);
}
bool fluid_material(Tiles& tiles,const std::string& name,const Props& props,std::vector<uint8_t>& bytes,unsigned& elements){
    auto at=props.find("level");if(at==props.end()&&name!="bubble_column")return false;
    const std::string value=at==props.end()?"0":at->second;
    unsigned level=0;for(char c:value){if(c<'0'||c>'9')return false;level=level*10+unsigned(c-'0');if(level>15)return false;}
    uint16_t tile=0;uint8_t alpha=0;
    bool water=name=="water"||name=="bubble_column";
    if(!tiles.locate("assets/minecraft/textures/block/"+std::string(water?"water":name)+"_still.png",tile,alpha))return false;
    unsigned height=level>=8?16u:unsigned(std::max(2,14-int(2*level)));
    bytes={1,1};elements=1;
    for(uint16_t q:{uint16_t(0),uint16_t(0),uint16_t(0),uint16_t(256),uint16_t(height*16),uint16_t(256)})le16(bytes,q);
    bytes.push_back(1);bytes.push_back(0);
    for(unsigned face=0;face<6;++face){
        le16(bytes,tile);le16(bytes,0);le16(bytes,(face==2||face==3)?0:uint16_t((16-height)*16));le16(bytes,256);le16(bytes,256);
        bytes.insert(bytes.end(),{0xe4,uint8_t((face!=3||height==16)?2:0),uint8_t(water?2:alpha),uint8_t(water?2:0)});
    }
    return true;
}
bool emit_animation(Tiles& tiles,NativeMaterialExtras& extras){
    std::vector<uint8_t> still={'V','F','A','1'},flow={'V','F','F','1'};le32(still,779);le32(flow,779);still.push_back(2);flow.push_back(2);
    for(const char* type:{"water","lava"}){
        std::string base="assets/minecraft/textures/block/"+std::string(type);
        uint16_t tile=0;uint8_t alpha=0;AnimatedTexture a,b;
        if(!tiles.locate(base+"_still.png",tile,alpha)||!animation(tiles.z,base+"_still.png",a)||!animation(tiles.z,base+"_flow.png",b))return false;
        auto emit=[](std::vector<uint8_t>& out,const AnimatedTexture& tex){
            out.push_back(uint8_t(tex.frames.size()));out.push_back(uint8_t(tex.sequence.size()));
            for(auto step:tex.sequence){out.push_back(step.first);le16(out,step.second);}
            for(const auto& frame:tex.frames)out.insert(out.end(),frame.begin(),frame.end());
        };
        le32(still,tile);emit(still,a);emit(flow,b);
    }
    extras.fluid_animation=std::move(still);extras.flow_sprites=std::move(flow);
    std::vector<uint8_t> block={'V','B','A','1'};le32(block,779);le16(block,uint16_t(tiles.runtime.size()));
    for(auto& row:tiles.runtime){
        le32(block,row.first);auto& a=row.second;block.push_back(uint8_t(a.frames.size()));block.push_back(uint8_t(a.sequence.size()));
        for(auto step:a.sequence){block.push_back(step.first);le16(block,step.second);}
        for(auto& frame:a.frames)block.insert(block.end(),frame.begin(),frame.end());
    }
    extras.block_animations=std::move(block);
    return true;
}
uint8_t biome_kind(const std::string& n){
    for(const char* k:{"grass_block","short_grass","tall_grass","fern","large_fern","pink_petals","wildflowers"})if(n==k)return 1;
    if(n=="water"||n=="bubble_column")return 2;
    for(const char* k:{"oak_leaves","jungle_leaves","acacia_leaves","dark_oak_leaves","mangrove_leaves","vine"})if(n==k)return 3;
    if(n=="leaf_litter")return 4;
    return 0;
}

void alpha_over(uint8_t* d,const uint8_t* s,unsigned shade=255,uint32_t tint=0xffffff){
    unsigned sa=s[3],da=d[3],out_a=sa+(da*(255-sa)+127)/255;
    for(unsigned c=0;c<3;++c){
        unsigned rgb=(uint32_t(s[c])*((tint>>(16-8*c))&255)*shade+32512)/65025;
        d[c]=out_a?uint8_t(std::min(255u,(rgb*sa+(unsigned(d[c])*da*(255-sa)+127)/255+out_a/2)/out_a)):0;
    }
    d[3]=uint8_t(out_a);
}
bool icon_tints(json_t* model,std::vector<uint32_t>& out){
    auto* list=json_object_get(model,"tints");if(!list)return true;
    if(!json_is_array(list)||json_array_size(list)>8)return false;
    for(size_t i=0;i<json_array_size(list);++i){
        auto* v=json_array_get(list,i);auto type=value(json_object_get(v,"type"));
        auto* color=json_object_get(v,type=="minecraft:constant"?"value":"default");
        if(type=="minecraft:constant"||type=="minecraft:dye"||type=="minecraft:potion"||type=="minecraft:firework"){
            if(!json_is_integer(color))return false;
            auto n=json_integer_value(color);if(n<INT32_MIN||n>UINT32_MAX)return false;
            out.push_back(uint32_t(n)&0xffffff);
        }else if(type=="minecraft:grass"){
            // Fixed default inventory approximation; terrain uses live biome
            // color. Never infer potion/trim/component-specific appearance.
            out.push_back(0x91c258);
        }else return false;
    }
    return true;
}
bool flat_layers(Zip& z,const Variant& a,const std::vector<uint32_t>& tint,ModTexturePixels& out){
    auto ns=a.ns,path=a.path;std::set<std::string> seen;std::map<std::string,std::string> textures;
    bool generated=false;
    for(unsigned depth=0;depth<16;++depth){
        if(!seen.insert(ns+":"+path).second)return false;
        if(ns=="minecraft"&&(path=="item/generated"||path=="item/handheld"||path=="item/handheld_rod")){generated=true;break;}
        Json j;if(!j.read(z,"assets/"+ns+"/models/"+path+".json")||json_object_get(j.v,"elements"))return false;
        auto* tex=json_object_get(j.v,"textures");
        if(tex){
            if(!json_is_object(tex)||json_object_size(tex)>32)return false;
            const char* k;json_t* v;json_object_foreach(tex,k,v){
                if(!textures.count(k)){std::string s;bool force=false;if(!texture_value(v,ns,s,force)||force)return false;textures.emplace(k,std::move(s));}
            }
        }
        std::string n,p;if(!identifier(value(json_object_get(j.v,"parent")),ns,n,p))return false;ns=std::move(n);path=std::move(p);
    }
    if(!generated||!textures.count("layer0"))return false;
    ModTexturePixels result{};
    for(unsigned i=0;i<8;++i){
        auto at=textures.find("layer"+std::to_string(i));if(at==textures.end()){
            if(i==0)return false;
            continue;
        }
        auto tex=at->second;seen.clear();
        while(!tex.empty()&&tex.front()=='#'){
            if(!seen.insert(tex).second)return false;
            auto found=textures.find(tex.substr(1));if(found==textures.end())return false;tex=found->second;
        }
        std::string n,p;if(!identifier(tex,ns,n,p))return false;
        std::string name="assets/"+n+"/textures/"+p+".png";
        std::vector<uint8_t> png;ModTexturePixels pixels{};
        if(!z.read(name,pack_png_max_bytes,png))return false;
        if(!decode_pack_png16(png.data(),png.size(),pixels)){
            AnimatedTexture a0;if(!animation(z,name,a0))return false;
            pixels=a0.frames[a0.sequence.front().first];
        }
        for(unsigned j=0;j<1024;j+=4)alpha_over(result.data()+j,pixels.data()+j,255,i<tint.size()?tint[i]:0xffffff);
    }
    out=result;return true;
}
// Screen coordinates retain Q12 subpixel precision; geometry projection uses
// fixed Q16 coefficients. Integer barycentric sampling avoids host/ARM float
// tie differences on shared edges and texture boundaries.
struct IconVertex{int64_t x,y,z;int u,v;};
struct IconFace{std::array<IconVertex,4> v;uint16_t tile;uint32_t tint;unsigned shade;int64_t depth;};
std::array<int64_t,3> project_icon(Point p){
    int64_t x=p[0]-128,y=p[1]-128,z=p[2]-128;
    return {(x-z)*46341,(x+z)*23170-y*56756,(x+z)*40132+y*32768};
}
bool bary(const IconVertex& a,const IconVertex& b,const IconVertex& c,int64_t x,int64_t y,int& sx,int& sy){
    int64_t den=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);
    if(!den)return false;
    int64_t w0=(b.y-c.y)*(x-c.x)+(c.x-b.x)*(y-c.y);
    int64_t w1=(c.y-a.y)*(x-c.x)+(a.x-c.x)*(y-c.y);
    if(den<0){den=-den;w0=-w0;w1=-w1;}
    int64_t w2=den-w0-w1;if(w0<0||w1<0||w2<0)return false;
    int64_t u=w0*a.u+w1*b.u+w2*c.u,v=w0*a.v+w1*b.v+w2*c.v;
    sx=std::clamp(int(u/(16*den)),0,15);sy=std::clamp(int(v/(16*den)),0,15);
    return true;
}
bool raster_elements_icon(Tiles& tiles,const std::vector<MaterialElement>& elements,const std::vector<uint32_t>& tint,ModTexturePixels& out){
    std::vector<IconFace> faces;int64_t xmin=INT64_MAX,ymin=INT64_MAX,xmax=INT64_MIN,ymax=INT64_MIN;
    for(const auto& e:elements){
        for(unsigned f=0;f<6;++f){
            const auto& face=e.faces[f];if(!face.tile)continue;
            if(face.tile>=tiles.pixels.size())return false;
            auto pts=face_points(e.lo,e.hi,int(f/2),(f%2)?1:-1);
            IconFace q{};q.tile=face.tile;q.tint=face.tint&& !tint.empty()?tint[0]:0xffffff;
            const unsigned shade[]={180,210,150,255,190,224};q.shade=e.shade?shade[f]:255;
            for(unsigned i=0;i<4;++i){
                auto p=project_icon(e.turned?e.transformed[f*4+i]:pts[i]);
                unsigned c=(face.code>>(2*i))&3;
                int u=face.uv[(c==0||c==3)?0:2];
                int v=face.uv[(c==0||c==1)?3:1];
                q.v[i]={p[0],p[1],p[2],u,v};q.depth+=p[2];
                xmin=std::min(xmin,p[0]);xmax=std::max(xmax,p[0]);ymin=std::min(ymin,p[1]);ymax=std::max(ymax,p[1]);
            }
            faces.push_back(q);
        }
    }
    if(faces.empty()||faces.size()>384||xmax<=xmin||ymax<=ymin)return false;
    constexpr int64_t screen_q=4096;
    int64_t span=std::max(xmax-xmin,ymax-ymin);
    for(auto& q:faces)for(auto& v:q.v){
        v.x=8*screen_q+(2*v.x-xmin-xmax)*7*screen_q/span;
        v.y=8*screen_q+(2*v.y-ymin-ymax)*7*screen_q/span;
    }
    std::stable_sort(faces.begin(),faces.end(),[](const IconFace& a0,const IconFace& b){return a0.depth<b.depth;});
    ModTexturePixels result{};
    for(auto& q:faces){
        const auto& tex=tiles.pixels[q.tile];
        for(unsigned y=0;y<16;++y)for(unsigned x=0;x<16;++x){
            int sx,sy;int64_t px=int64_t(x)*screen_q+screen_q/2,py=int64_t(y)*screen_q+screen_q/2;
            if(!bary(q.v[0],q.v[1],q.v[2],px,py,sx,sy)&&!bary(q.v[0],q.v[2],q.v[3],px,py,sx,sy))continue;
            alpha_over(result.data()+(y*16+x)*4,tex.data()+(sy*16+sx)*4,q.shade,q.tint);
        }
    }
    bool visible=false;for(size_t i=3;i<result.size();i+=4)visible|=result[i]!=0;
    if(!visible)return false;
    out=result;return true;
}
bool icon_elements(Zip& z,Tiles& tiles,const Variant& a,std::vector<MaterialElement>& elements){
    Model m;if(!load_model(z,a,m))return false;
    for(size_t k=0;k<json_array_size(m.elements);++k){
        MaterialElement e;if(elements.size()>=64||!element(json_array_get(m.elements,k),a,m,tiles,e))return false;elements.push_back(std::move(e));
    }
    return true;
}
bool raster_icon(Zip& z,Tiles& tiles,const Variant& a,const std::vector<uint32_t>& tint,ModTexturePixels& out){
    std::vector<MaterialElement> elements;
    return icon_elements(z,tiles,a,elements)&&raster_elements_icon(tiles,elements,tint,out);
}
bool translated_icon_parts(Zip& z,Tiles& tiles,json_t* models,const std::string& ns,ModTexturePixels& out){
    if(!json_is_array(models)||!json_array_size(models)||json_array_size(models)>16)return false;
    std::vector<MaterialElement> all;std::vector<uint32_t> tint;
    for(size_t i=0;i<json_array_size(models);++i){
        auto* child=json_array_get(models,i);
        if(!json_is_object(child)||value(json_object_get(child,"type"))!="minecraft:model"||json_object_get(child,"tints"))return false;
        Variant a;if(!identifier(value(json_object_get(child,"model")),ns,a.ns,a.path))return false;
        Point shift{};
        if(auto* tr=json_object_get(child,"transformation")){
            if(!fields(tr,{"left_rotation","right_rotation","scale","translation"}))return false;
            bool rotated=false;
            for(const char* k:{"left_rotation","right_rotation","scale"}){
                auto* v=json_object_get(tr,k);if(!v)continue;bool scale=std::strcmp(k,"scale")==0;
                if(!json_is_array(v)||json_array_size(v)!=(scale?3u:4u))return false;
                std::array<double,4> q{};for(size_t j=0;j<json_array_size(v);++j){auto* n=json_array_get(v,j);if(!json_is_number(n)||!std::isfinite(json_number_value(n)))return false;q[j]=json_number_value(n);}
                if(scale){if(std::abs(q[0]-1)>1e-5||std::abs(q[1]-1)>1e-5||std::abs(q[2]-1)>1e-5)return false;continue;}
                if(std::abs(q[0])+std::abs(q[1])+std::abs(q[2])<1e-5&&std::abs(std::abs(q[3])-1)<1e-5)continue;
                if(rotated)return false;
                int axis=-1;for(int j=0;j<3;++j)if(std::abs(q[j])>1e-5){if(axis>=0)return false;axis=j;}
                if(axis<0||std::abs(q[axis]*q[axis]+q[3]*q[3]-1)>1e-4)return false;
                double turn=2*std::atan2(q[axis],q[3])*180./3.14159265358979323846;int quarter=int(std::lround(turn/90));if(std::abs(turn-quarter*90)>1e-3)return false;
                // Variant Y/X/Z turns are the independent renderer convention;
                // a quaternion in this composite model uses the opposite sign.
                unsigned rotation=unsigned(((-quarter)%4+4)%4);if(axis==0)a.x=rotation;else if(axis==1)a.y=rotation;else a.z=rotation;rotated=true;
            }
            if(auto* v=json_object_get(tr,"translation")){
                if(!json_is_array(v)||json_array_size(v)!=3)return false;
                for(unsigned j=0;j<3;++j){auto* q=json_array_get(v,j);if(!json_is_number(q))return false;double n=json_number_value(q)*256;if(!std::isfinite(n)||n< -1024||n>1024)return false;shift[j]=int(std::lround(n));}
            }
        }
        auto before=all.size();if(!icon_elements(z,tiles,a,all))return false;
        for(size_t j=before;j<all.size();++j){auto& e=all[j];for(unsigned k=0;k<3;++k){e.lo[k]+=shift[k];e.hi[k]+=shift[k];if(e.turned)for(auto& pt:e.transformed)pt[k]+=shift[k];}}
    }
    return raster_elements_icon(tiles,all,tint,out);
}
bool choose_idle_model(json_t* def,json_t*& leaf,bool& idle,unsigned depth=0){
    if(!json_is_object(def)||depth>16)return false;
    if(json_object_get(def,"transformation"))return false;
    auto type=value(json_object_get(def,"type")),property=value(json_object_get(def,"property"));
    if(type=="minecraft:model"){leaf=def;return true;}
    if(type=="minecraft:condition"){
        if(property!="minecraft:using_item"&&property!="minecraft:broken"&&property!="minecraft:fishing_rod/cast"&&property!="minecraft:bundle/has_selected_item"&&!(property=="minecraft:has_component"&&value(json_object_get(def,"component"))=="minecraft:dyed_color"))return false;
        idle=true;return choose_idle_model(json_object_get(def,"on_false"),leaf,idle,depth+1);
    }
    if(type=="minecraft:select"){
        if(property=="minecraft:trim_material"||property=="minecraft:charge_type"||property=="minecraft:block_state"||property=="minecraft:display_context"){
            idle=true;
            if(property=="minecraft:display_context"){
                auto* cases=json_object_get(def,"cases");
                if(!json_is_array(cases)||json_array_size(cases)>128)return false;
                for(size_t i=0;i<json_array_size(cases);++i){
                    auto* c=json_array_get(cases,i);auto* when=json_object_get(c,"when");
                    bool gui=value(when)=="gui";
                    if(json_is_array(when)&&json_array_size(when)<=16)for(size_t j=0;j<json_array_size(when);++j)gui|=value(json_array_get(when,j))=="gui";
                    if(gui)return choose_idle_model(json_object_get(c,"model"),leaf,idle,depth+1);
                }
            }
            return choose_idle_model(json_object_get(def,"fallback"),leaf,idle,depth+1);
        }
    }
    if(type=="minecraft:range_dispatch"&&(property=="minecraft:use_cycle"||property=="minecraft:use_duration"||property=="minecraft:pull")){
        idle=true;return choose_idle_model(json_object_get(def,"fallback"),leaf,idle,depth+1);
    }
    return false;
}
struct DynamicIconFrame {uint16_t threshold=0;ModTexturePixels pixels{};};
json_t* dynamic_range(json_t* node,uint8_t& kind,unsigned depth=0){
    if(depth>12||!json_is_object(node))return nullptr;
    if(value(json_object_get(node,"type"))=="minecraft:range_dispatch"){
        auto property=value(json_object_get(node,"property"));
        if(property=="minecraft:time"&&value(json_object_get(node,"source"))=="daytime"){kind=1;return node;}
        if(property=="minecraft:compass"){auto target=value(json_object_get(node,"target"));if(target=="spawn"){kind=2;return node;}if(target=="recovery"){kind=3;return node;}}
    }
    auto* cases=json_object_get(node,"cases");if(json_is_array(cases)&&json_array_size(cases)<=32)for(size_t i=0;i<json_array_size(cases);++i){auto* c=json_array_get(cases,i);if(auto* found=dynamic_range(json_object_get(c,"model"),kind,depth+1))return found;}
    for(auto* key:{"on_false","on_true","fallback"})if(auto* found=dynamic_range(json_object_get(node,key),kind,depth+1))return found;
    return nullptr;
}
bool project_dynamic_icon(Zip& z,json_t* definition,const std::string& ns,uint8_t& kind,std::vector<DynamicIconFrame>& out){
    uint8_t property=0;auto* range=dynamic_range(definition,property);if(!range)return false;
    auto* scale=json_object_get(range,"scale"),*entries=json_object_get(range,"entries");if(!json_is_number(scale)||!json_is_array(entries)||json_array_size(entries)<2||json_array_size(entries)>128)return false;
    double factor=json_number_value(scale);if(!std::isfinite(factor)||factor<=0||factor>128)return false;
    std::vector<DynamicIconFrame> frames;
    for(size_t i=0;i<json_array_size(entries);++i){auto* entry=json_array_get(entries,i);auto* threshold=json_object_get(entry,"threshold"),*model=json_object_get(entry,"model");if(!json_is_number(threshold)||value(json_object_get(model,"type"))!="minecraft:model")return false;
        double q=json_number_value(threshold)/factor*65536.;if(!std::isfinite(q)||q<0||q>=65536)return false;unsigned t=unsigned(std::lround(q));if(t>=65536||(i==0&&t)||(i&&t<=frames.back().threshold))return false;
        Variant a;if(!identifier(value(json_object_get(model,"model")),ns,a.ns,a.path))return false;DynamicIconFrame frame;frame.threshold=uint16_t(t);std::vector<uint32_t> tint;
        if(!icon_tints(model,tint)||!flat_layers(z,a,tint,frame.pixels))return false;
        frames.push_back(std::move(frame));
    }
    kind=property;out.swap(frames);return true;
}
bool project_richer_icon(Zip& z,Tiles& tiles,const std::string& item,ModTexturePixels& out,uint8_t& kind,bool& idle,uint8_t& property,std::vector<DynamicIconFrame>& dynamic){
    std::string ns,path;if(!identifier(item,"minecraft",ns,path))return false;
    Json j;if(!j.read(z,"assets/"+ns+"/items/"+path+".json"))return false;
    auto* def=json_object_get(j.v,"model");
    if(project_dynamic_icon(z,def,ns,property,dynamic)){kind=1;idle=true;out=dynamic.front().pixels;return true;}
    // Independently model the idle shield base; banner/dye details remain
    // component-specific unsupported rather than fabricated patterns.
    auto* idle_special=def;if(value(json_object_get(def,"type"))=="minecraft:condition"&&value(json_object_get(def,"property"))=="minecraft:using_item")idle_special=json_object_get(def,"on_false");
    if(value(json_object_get(idle_special,"type"))=="minecraft:special"&&value(json_object_get(json_object_get(idle_special,"model"),"type"))=="minecraft:shield"){
        Variant a;a.ns="minecraft";std::vector<MaterialElement> pieces;Point l{2,-3,6},h{14,19,8};const std::string texture="entity/shield/shield_base_nopattern";
        if(proxy_box(tiles,texture,l,h,box_uv(l,h,0,0),a,pieces)&&proxy_box(tiles,texture,{6,4,8},{10,12,10},box_uv({0,0,0},{4,8,2},26,0),a,pieces)&&raster_elements_icon(tiles,pieces,{},out)){kind=3;idle=true;return true;}
    }
    if(special_name(path)){
        // Independently modeled default item proxy (actual local entity
        // texture, no fabricated dynamic skin, contents or enchantment).
        Props props{{"facing",ends_with(path,"shulker_box")?"up":"north"},{"type","single"},{"rotation","0"}};
        std::vector<MaterialElement> elements;
        if(proxy_elements(tiles,path,props,elements)&&raster_elements_icon(tiles,elements,{},out)){kind=3;return true;}
    }
    if(value(json_object_get(def,"type"))=="minecraft:composite"){
        if(translated_icon_parts(z,tiles,json_object_get(def,"models"),ns,out)){kind=3;return true;}
    }
    json_t* leaf=nullptr;if(!choose_idle_model(def,leaf,idle))return false;
    Variant a;if(!identifier(value(json_object_get(leaf,"model")),ns,a.ns,a.path))return false;
    std::vector<uint32_t> tint;if(!icon_tints(leaf,tint))return false;
    if(flat_layers(z,a,tint,out)){kind=1;return true;}
    if(raster_icon(z,tiles,a,tint,out)){kind=3;return true;}
    return false;
}
void png_chunk(std::vector<uint8_t>& out,const char* tag,const uint8_t* data,size_t n){
    be32(out,uint32_t(n));size_t begin=out.size();out.insert(out.end(),tag,tag+4);
    if(n)out.insert(out.end(),data,data+n);
    be32(out,uint32_t(crc32(0,out.data()+begin,unsigned(n+4))));
}
bool encode_icon(const ModTexturePixels& pixels,std::vector<uint8_t>& out){
    std::array<uint8_t,16*65> raw{};
    for(size_t y=0;y<16;++y)std::copy_n(pixels.data()+y*64,64,raw.data()+y*65+1);
    uLongf n=compressBound(raw.size());std::vector<uint8_t> compressed(n);
    if(compress2(compressed.data(),&n,raw.data(),raw.size(),Z_BEST_SPEED)!=Z_OK)return false;
    std::vector<uint8_t> png={137,80,78,71,13,10,26,10};
    uint8_t h[]={0,0,0,16,0,0,0,16,8,6,0,0,0};
    png_chunk(png,"IHDR",h,sizeof h);png_chunk(png,"IDAT",compressed.data(),n);png_chunk(png,"IEND",nullptr,0);
    out.swap(png);return true;
}
std::string selection_key(const std::vector<Variant>& variants){
    std::string key;
    for(auto& a:variants){key+=a.ns+":"+a.path;key+=' ';key+=char('0'+a.x);key+=char('0'+a.y);key+=char('0'+a.z);key+=a.lock?'T':'F';key+=';';}
    return key;
}

}
void composite_native_icon_layer(ModTexturePixels& dest,const ModTexturePixels& source){for(size_t i=0;i<dest.size();i+=4)alpha_over(dest.data()+i,source.data()+i);}
bool raster_native_atlas_icon(const TextureAtlas& atlas,const std::vector<AtlasGeometryElement>& geometry,ModTexturePixels& out){
    if(atlas.tile_size()!=16||!atlas.side()||atlas.count()>3136||geometry.empty()||geometry.size()>64)return false;
    Zip unused;Tiles tiles(unused);tiles.pixels.resize(atlas.count());const auto& pixels=atlas.pixels();
    for(size_t id=0;id<atlas.count();++id){AtlasRect r;if(!atlas.find(uint32_t(id),r)||r.size!=16||r.x+16>atlas.side()||r.y+16>atlas.side())return false;for(unsigned y=0;y<16;++y){auto offset=(size_t(r.y+y)*atlas.side()+r.x)*4;if(offset+64>pixels.size())return false;std::memcpy(tiles.pixels[id].data()+y*64,pixels.data()+offset,64);}}
    std::vector<MaterialElement> elements;elements.reserve(geometry.size());
    for(const auto& src:geometry){MaterialElement e;e.shade=src.shade;for(unsigned a=0;a<3;++a){e.lo[a]=src.precise_pos?src.from_q4[a]:16*src.from[a];e.hi[a]=src.precise_pos?src.to_q4[a]:16*src.to[a];if(e.lo[a]<-256||e.hi[a]>512||e.lo[a]>e.hi[a])return false;}if(!src.transformed.empty()){if(src.transformed.size()!=24)return false;e.turned=true;for(unsigned i=0;i<24;++i)for(unsigned a=0;a<3;++a){int v=src.transformed[i][a];if(v< -256||v>512)return false;e.transformed[i][a]=v;}}
        for(unsigned f=0;f<6;++f){const auto& a=src.faces[f];if(a.tile>=tiles.pixels.size()||a.tint_index)return false;auto& b=e.faces[f];b.tile=uint16_t(a.tile);b.code=a.uv_corners;for(unsigned i=0;i<4;++i)b.uv[i]=a.precise_uv?a.uv_q4[i]:16*a.uv[i];if(a.tile&&(b.uv[0]>=b.uv[2]||b.uv[1]>=b.uv[3]||b.uv[2]>256||b.uv[3]>256))return false;}elements.push_back(std::move(e));}
    return raster_elements_icon(tiles,elements,{},out);
}
struct NativeAssetArchive::Impl {Zip archive;};
NativeAssetArchive::NativeAssetArchive()=default;
NativeAssetArchive::~NativeAssetArchive()=default;
bool NativeAssetArchive::open_verified(const std::string& jar,uint32_t p,ResourceProgress& progress){
    if(p!=protocol_779||progress.cancel.load()||!verify_resource_file(jar,official_resources[2],&progress.cancel))return false;
    std::unique_ptr<Impl> next(new(std::nothrow) Impl);
    if(!next||!next->archive.open(jar,progress))return false;
    impl_=std::move(next);return true;
}
bool NativeAssetArchive::ready(uint32_t p)const{return p==protocol_779&&impl_!=nullptr;}
bool NativeAssetArchive::set_resource_layers(const std::vector<const LocalResourcePack*>& layers){
    if(!impl_||layers.size()>8)return false;
    size_t total=0;std::set<std::string> digests;
    for(const auto* layer:layers){
        if(!layer||layer->verified_sha256().size()!=64||layer->archive_bytes()>32u*1024u*1024u-total||
           !digests.insert(layer->verified_sha256()).second)return false;
        total+=layer->archive_bytes();
    }
    impl_->archive.layers=layers;return true;
}
void NativeAssetArchive::set_read_audit(NativeLayerReadAudit* audit){if(impl_)impl_->archive.audit=audit;}
bool NativeAssetArchive::item_source_digest(uint32_t protocol,std::array<uint8_t,32>& out)const{
    return ready(protocol)&&native_layer_source_digest(protocol,impl_->archive.layers,out);
}
bool native_layer_source_digest(uint32_t protocol,const std::vector<const LocalResourcePack*>& layers,std::array<uint8_t,32>& out){
    std::array<uint8_t,32> base{};return native_item_source_digest(protocol,base)&&native_layer_source_digest_for_base(base,layers,out);
}
bool native_layer_source_digest_for_base(const std::array<uint8_t,32>& base,const std::vector<const LocalResourcePack*>& layers,std::array<uint8_t,32>& out){
    if(layers.size()>8||std::all_of(base.begin(),base.end(),[](uint8_t v){return !v;}))return false;
    if(layers.empty()){out=base;return true;}
    std::vector<uint8_t> data(base.begin(),base.end());
    const char domain[]="VLAYER-SHA256-v1";data.insert(data.end(),domain,domain+sizeof(domain)-1);
    std::set<std::string> seen;size_t total=0;
    for(const auto* layer:layers){
        if(!layer||layer->verified_sha256().size()!=64||!seen.insert(layer->verified_sha256()).second||layer->archive_bytes()>32u*1024u*1024u-total)return false;
        total+=layer->archive_bytes();const auto& h=layer->verified_sha256();data.insert(data.end(),h.begin(),h.end());
    }
#ifdef __3DS__
    return mbedtls_sha256_ret(data.data(),data.size(),out.data(),0)==0;
#else
    unsigned n=0;return EVP_Digest(data.data(),data.size(),out.data(),&n,EVP_sha256(),nullptr)==1&&n==32;
#endif
}
bool NativeAssetArchive::contains(const std::string& path)const{return impl_&&impl_->archive.has(path);}
bool NativeAssetArchive::read(const std::string& path,size_t limit,std::vector<uint8_t>& out){
    return impl_&&limit<=1024*1024&&impl_->archive.read(path,limit,out);
}
bool NativeAssetArchive::read_sources(const std::string& path,size_t limit,std::vector<std::vector<uint8_t>>& out){
    if(!impl_||!limit||limit>128*1024)return false;
    std::vector<std::vector<uint8_t>> next;auto& z=impl_->archive;
    for(auto it=z.layers.rbegin();it!=z.layers.rend();++it)if((*it)->has_asset(path)){std::vector<uint8_t> b;if(!(*it)->read_asset(path,b,limit)||!z.note_layer_read(path))return false;next.push_back(std::move(b));}
    if(z.entries.count(path)){std::vector<uint8_t> b;if(!z.read_base(path,limit,b))return false;next.push_back(std::move(b));}
    if(next.empty())return false;
    out.swap(next);return true;
}
bool native_item_source_digest(uint32_t p,std::array<uint8_t,32>& d){
    if(p!=protocol_779)return false;
    std::copy(std::begin(digest779),std::end(digest779),d.begin());return true;
}
bool project_native_item_icons(const std::string& jar,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out,NativeIconProjectionReport& report,bool finalize,std::vector<NativeIconBinding>* bindings,std::vector<uint8_t>* coverage,std::vector<uint8_t>* dynamic_frames){
    progress.state.store(ResourceState::working);NativeAssetArchive archive;
    if(!archive.open_verified(jar,protocol,progress)){
        progress.error.store(ResourceError::integrity);if(finalize)progress.state.store(progress.cancel.load()?ResourceState::cancelled:ResourceState::failed);return false;
    }
    return project_native_item_icons(archive,protocol,progress,out,report,finalize,bindings,coverage,dynamic_frames);
}
bool project_native_item_icons(NativeAssetArchive& archive,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out,NativeIconProjectionReport& report,bool finalize,std::vector<NativeIconBinding>* bindings,std::vector<uint8_t>* coverage,std::vector<uint8_t>* dynamic_frames){
    auto finish=[&](ResourceError e){progress.error.store(e);if(finalize)progress.state.store(progress.cancel.load()?ResourceState::cancelled:e==ResourceError::none?ResourceState::complete:ResourceState::failed);return e==ResourceError::none&&!progress.cancel.load();};
    progress.state.store(ResourceState::working);progress.error.store(ResourceError::none);progress.bytes.store(0);progress.total.store(row_count);
    std::array<uint8_t,32> source{};
    if(!archive.item_source_digest(protocol,source)||progress.cancel.load()||!archive.ready(protocol))return finish(ResourceError::integrity);
    auto& z=archive.impl_->archive;
    std::vector<uint8_t> rows,payload,dynamic_payload;unsigned dynamic_count=0;
    std::map<std::string,std::pair<uint32_t,uint32_t>> offsets;
    NativeIconProjectionReport next{};std::vector<NativeIconBinding> next_bindings;Tiles icon_tiles(z);
    std::ostringstream listing;listing<<"VLCOVERAGE-ITEM1 779\nitem name status idle\n";
    auto record=[&](const RegistryItem& item,const char* status,bool idle){if(coverage)listing<<item.id<<' '<<item.name<<' '<<status<<' '<<idle<<'\n';};
    for(uint32_t i=0;i<row_count;++i){
        if(progress.cancel.load())return finish(ResourceError::none);
        progress.bytes.store(i+1);
        auto& item=items779[i];std::string tex;uint8_t kind=0;
        if(!item.id){++next.unsupported;record(item,"unsupported",false);continue;}
        bool direct=resolve(z,item.name,tex,kind),idle=false;
        std::vector<uint8_t> png;
        if(direct){
            ModTexturePixels pixels{};
            if(!z.read(tex,mod_png16_max_bytes,png)||!decode_mod_png16(png.data(),png.size(),pixels))direct=false;
        }
        if(!direct){
            ModTexturePixels pixels{};uint8_t property=0;std::vector<DynamicIconFrame> dynamic;
            if(!project_richer_icon(z,icon_tiles,item.name,pixels,kind,idle,property,dynamic)||!encode_icon(pixels,png)){if(!dynamic.empty())return finish(ResourceError::integrity);++next.unsupported;record(item,"unsupported",false);continue;}
            if(!dynamic.empty()){
                if(dynamic_count>=64||dynamic_payload.size()+6+dynamic.size()*1026>512*1024-44)return finish(ResourceError::integrity);
                be32(dynamic_payload,item.id);dynamic_payload.push_back(property);dynamic_payload.push_back(uint8_t(dynamic.size()));
                for(auto& frame:dynamic){dynamic_payload.push_back(uint8_t(frame.threshold>>8));dynamic_payload.push_back(uint8_t(frame.threshold));dynamic_payload.insert(dynamic_payload.end(),frame.pixels.begin(),frame.pixels.end());}++dynamic_count;++next.dynamic_items;
            }
            tex="#native:"+std::to_string(item.id);
            if(kind==1)++next.composed;else ++next.model_proxy;
            if(idle)++next.idle_variant;
            record(item,kind==1?"composed_flat":"model_proxy",idle);
        }else {++next.pack_mapped;record(item,kind==1?"direct_flat":"direct_swatch",false);}
        auto at=offsets.find(tex);
        if(at==offsets.end()){
            if(png.size()>payload_cap-payload.size())return finish(ResourceError::integrity);
            auto offset=uint32_t(payload.size()),length=uint32_t(png.size());
            payload.insert(payload.end(),png.begin(),png.end());at=offsets.emplace(tex,std::make_pair(offset,length)).first;++next.unique_images;
        }
        be32(rows,item.id);be32(rows,at->second.first);be32(rows,at->second.second);
        rows.push_back(kind);rows.insert(rows.end(),3,0);
        if(kind==1)++next.flat;else ++next.swatch;
        if(bindings&&direct)next_bindings.push_back({item.id,kind,tex});
    }
    if(progress.cancel.load()||rows.empty())return finish(ResourceError::integrity);
    std::vector<uint8_t> result={'V','I','I','1'};
    be32(result,protocol);be32(result,next.flat+next.swatch);be32(result,uint32_t(payload.size()));
    result.insert(result.end(),source.begin(),source.end());
    result.insert(result.end(),rows.begin(),rows.end());result.insert(result.end(),payload.begin(),payload.end());
    out.swap(result);report=next;if(bindings)bindings->swap(next_bindings);
    if(coverage){auto text=listing.str();coverage->assign(text.begin(),text.end());}
    if(dynamic_frames){std::vector<uint8_t> result={'V','I','F','1'};be32(result,protocol);result.insert(result.end(),source.begin(),source.end());be32(result,dynamic_count);result.insert(result.end(),dynamic_payload.begin(),dynamic_payload.end());dynamic_frames->swap(result);}
    return finish(ResourceError::none);
}
bool project_native_vanilla_materials(const std::string& jar,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out,NativeMaterialProjectionReport& report,bool finalize,NativeMaterialExtras* extras){
    progress.state.store(ResourceState::working);NativeAssetArchive archive;
    if(!archive.open_verified(jar,protocol,progress)){
        progress.error.store(ResourceError::integrity);if(finalize)progress.state.store(progress.cancel.load()?ResourceState::cancelled:ResourceState::failed);return false;
    }
    return project_native_vanilla_materials(archive,protocol,progress,out,report,finalize,extras);
}
bool project_native_vanilla_materials(NativeAssetArchive& archive,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out,NativeMaterialProjectionReport& report,bool finalize,NativeMaterialExtras* extras){
    auto finish=[&](ResourceError e){progress.error.store(e);if(finalize)progress.state.store(progress.cancel.load()?ResourceState::cancelled:e==ResourceError::none?ResourceState::complete:ResourceState::failed);return e==ResourceError::none&&!progress.cancel.load();};
    constexpr unsigned states=37840;progress.state.store(ResourceState::working);progress.error.store(ResourceError::none);progress.bytes.store(0);progress.total.store(states);
    if(protocol!=protocol_779||progress.cancel.load()||!archive.ready(protocol))return finish(ResourceError::integrity);
    auto& z=archive.impl_->archive;
    Tiles tiles(z);
    std::vector<uint16_t> state_ids(states);
    std::vector<std::vector<uint8_t>> materials{{1,0},{0,0}};
    std::map<std::vector<uint8_t>,uint16_t> ids;
    unsigned total_elements=0;
    struct WeightedCandidate {uint32_t state;std::vector<WeightedVariant> choices;};
    std::vector<WeightedCandidate> weighted_candidates;
    NativeMaterialProjectionReport next{};NativeMaterialExtras next_extras;
    std::ostringstream coverage;coverage<<"VLCOVERAGE1 779\nblock first states bound air unsupported weighted multipart sheet_resampled dynamic_proxy invisible_model\n";
    next_extras.biome_kinds={'V','T','K','1'};le32(next_extras.biome_kinds,779);le32(next_extras.biome_kinds,states);next_extras.biome_kinds.resize(12+states);
    for(const auto& b:blocks779){
        if(progress.cancel.load())return finish(ResourceError::none);
        std::string ns,path;if(!identifier(b.name,"minecraft",ns,path))return finish(ResourceError::integrity);
        bool air=path=="air"||path=="cave_air"||path=="void_air";
        bool fluid=path=="water"||path=="lava"||path=="bubble_column",special=special_name(path),invisible=path=="light"||path=="barrier"||path=="structure_void";
        Json block;bool available=fluid||special||invisible||(!air&&block.read(z,"assets/"+ns+"/blockstates/"+path+".json"));
        std::map<std::string,std::pair<uint16_t,bool>> cache;ModelCache model_cache;
        const auto before=next;
        for(unsigned i=0;i<b.count;++i){
            if(progress.cancel.load())return finish(ResourceError::none);
            unsigned id=b.first+i;if(id>=states)return finish(ResourceError::integrity);
            progress.bytes.store(id+1);next_extras.biome_kinds[12+id]=biome_kind(path);
            if(air){state_ids[id]=1;++next.air;continue;}
            if(!available){++next.unsupported;continue;}
            Props props;if(!state_props(b,i,props))return finish(ResourceError::integrity);
            std::vector<Variant> choices;bool weighted=false,multi=false;
            if(!fluid&&!special&&!invisible&&!choose(block.v,props,choices,weighted,multi)){++next.unsupported;continue;}
            auto level=props.find("level");if(fluid&&level==props.end()&&path!="bubble_column"){++next.unsupported;continue;}
            auto key=invisible?"invisible":fluid?(level==props.end()?"0":level->second):special?prop(props,"facing")+"|"+prop(props,"type")+"|"+prop(props,"rotation")+"|"+prop(props,"copper_golem_pose"):selection_key(choices);auto at=cache.find(key);uint16_t material=0;bool sheet=false;
            if(at!=cache.end()){material=at->second.first;sheet=at->second.second;}
            else{
                std::vector<uint8_t> bytes;unsigned elements=0;
                bool ok=false;
                if(invisible){bytes={16,0};ok=true;}
                else ok=fluid?fluid_material(tiles,path,props,bytes,elements):special?proxy_material(tiles,path,props,bytes,elements,sheet):material_bytes(z,tiles,choices,bytes,elements,sheet,model_cache);
                if(ok){
                    auto existing=ids.find(bytes);
                    if(existing!=ids.end())material=existing->second;
                    else if(materials.size()<65535&&elements<=65536-total_elements){
                        total_elements+=elements;material=uint16_t(materials.size());
                        ids.emplace(bytes,material);materials.push_back(std::move(bytes));
                    }
                }
                cache.emplace(std::move(key),std::make_pair(material,sheet));
            }
            state_ids[id]=material;
            if(!material)++next.unsupported;
            else{++next.bound;if(weighted)++next.weighted_representative;if(multi)++next.multipart;if(sheet)++next.sheet_resampled_states;if(special)++next.dynamic_approximate_states;if(materials[material][0]==16)++next.invisible_model_states;
                if(weighted&&(materials[material][0]==7||materials[material][0]==1)&&weighted_candidates.size()<4096){std::vector<WeightedVariant> alternatives;if(weighted_combinations(block.v,props,alternatives))weighted_candidates.push_back({id,std::move(alternatives)});}}

        }
        coverage<<b.name<<' '<<b.first<<' '<<b.count<<' '<<next.bound-before.bound<<' '<<next.air-before.air<<' '<<next.unsupported-before.unsupported
            <<' '<<next.weighted_representative-before.weighted_representative<<' '<<next.multipart-before.multipart
            <<' '<<next.sheet_resampled_states-before.sheet_resampled_states<<' '<<next.dynamic_approximate_states-before.dynamic_approximate_states<<' '<<next.invisible_model_states-before.invisible_model_states<<'\n';
    }
    if(state_ids[0]!=1||next.bound==0||next.air+next.bound+next.unsupported!=states||progress.cancel.load())return finish(ResourceError::integrity);
    // Base materials are completely admitted before optional visual variants,
    // so added weighted models can never evict a previously supported state.
    std::vector<uint8_t> weight_payload;ModelCache weight_models;
    std::map<std::string,std::vector<std::pair<uint16_t,uint16_t>>> weight_cache;
    auto compatible_geometry=[](const std::vector<uint8_t>& base,const std::vector<uint8_t>& other){
        if(base.empty()||other.empty()||base[0]!=other[0])return false;
        // Explicit nonoccluding static models never use the normal-cube
        // same-state cancellation. Their per-face alpha/tint is asset-driven.
        if(base[0]==1)return base.size()>2&&other.size()>2&&base[1]&&other[1];
        if(base.size()!=100||other.size()!=100||base[0]!=7)return false;
        // Per-face tint must retain the actual state semantics; color/UV choice may vary.
        for(unsigned i=0;i<6;++i)if(base[16+i*14+13]!=other[16+i*14+13])return false;
        return true;
    };
    for(auto& candidate:weighted_candidates){
        if(progress.cancel.load())return finish(ResourceError::none);
        std::string key=std::to_string(state_ids[candidate.state])+":";
        for(auto& choice:candidate.choices)key+=selection_key(choice.models)+std::to_string(choice.weight)+";";
        auto at=weight_cache.find(key);
        if(at==weight_cache.end()){
            std::vector<std::pair<uint16_t,uint16_t>> options;bool valid=true;
            for(auto& choice:candidate.choices){std::vector<uint8_t> bytes;unsigned elements=0;bool sheet=false;
                if(!material_bytes(z,tiles,choice.models,bytes,elements,sheet,weight_models)||!compatible_geometry(materials[state_ids[candidate.state]],bytes)){valid=false;break;}
                uint16_t material=0;auto found=ids.find(bytes);
                if(found!=ids.end())material=found->second;
                else if(materials.size()<65535&&elements<=65536-total_elements){total_elements+=elements;material=uint16_t(materials.size());ids.emplace(bytes,material);materials.push_back(std::move(bytes));}
                if(!material){valid=false;break;}
                auto duplicate=std::find_if(options.begin(),options.end(),[&](const auto& pair){return pair.first==material;});
                if(duplicate==options.end())options.emplace_back(material,choice.weight);
                else if(unsigned(duplicate->second)+choice.weight>65535){valid=false;break;}else duplicate->second=uint16_t(duplicate->second+choice.weight);
            }
            if(!valid||options.size()<2||!std::any_of(options.begin(),options.end(),[&](const auto& pair){return pair.first==state_ids[candidate.state];}))options.clear();
            at=weight_cache.emplace(std::move(key),std::move(options)).first;
        }
        if(at->second.empty())continue;
        le32(weight_payload,candidate.state);weight_payload.push_back(uint8_t(at->second.size()));
        for(auto& choice:at->second){le16(weight_payload,choice.first);le16(weight_payload,choice.second);}
        ++next.weighted_runtime;
    }
    next_extras.weighted_variants={'V','W','W','1'};le32(next_extras.weighted_variants,protocol);le32(next_extras.weighted_variants,states);le32(next_extras.weighted_variants,next.weighted_runtime);next_extras.weighted_variants.insert(next_extras.weighted_variants.end(),weight_payload.begin(),weight_payload.end());
    if(!emit_animation(tiles,next_extras))return finish(ResourceError::integrity);
    std::vector<uint8_t> result{'V','F','T','4'};
    le32(result,protocol);le32(result,states);le32(result,uint32_t(materials.size()));le32(result,uint32_t(tiles.pixels.size()));
    for(auto id:state_ids)le16(result,id);
    for(auto& m:materials)result.insert(result.end(),m.begin(),m.end());
    for(auto& t:tiles.pixels)result.insert(result.end(),t.begin(),t.end());
    next.material_count=uint32_t(materials.size());next.tile_count=uint32_t(tiles.pixels.size());next.animated_first_frame_tiles=tiles.animated;next.animated_runtime_tiles=uint32_t(tiles.runtime.size());
    if(extras){
        auto text=coverage.str();next_extras.coverage.assign(text.begin(),text.end());
        for(const auto& row:tiles.ids)if(!tiles.animations.count(row.first))
            next_extras.static_tiles.push_back({row.second.first,row.first});
        std::sort(next_extras.static_tiles.begin(),next_extras.static_tiles.end(),[](const auto& a,const auto& b){return a.tile<b.tile;});
    }
    out.swap(result);report=next;if(extras)*extras=std::move(next_extras);
    return finish(ResourceError::none);
}

}
