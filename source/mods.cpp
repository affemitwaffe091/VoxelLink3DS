#include "mods.hpp"
#include <algorithm>
#include <limits>
#include <set>
#include <utility>
namespace mc {
namespace {
bool base_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c=='_' || c=='-' || c=='.';
}
bool valid_path(std::string_view path) {
    if (path.empty()) return false;
    size_t off=0;
    for (;;) {
        auto sep=path.find('/',off);
        auto part=path.substr(off,sep==path.npos?path.size()-off:sep-off);
        if (part.empty() || part=="." || part==".." ||
            !std::all_of(part.begin(),part.end(),base_char)) return false;
        if (sep==path.npos) return true;
        off=sep+1;
    }
}
bool valid_slot(std::string_view s) {
    return !s.empty() && s.size()<=64 &&
        std::all_of(s.begin(),s.end(),base_char);
}
bool valid_state(std::string_view s) {
    if(s.empty()) return true;
    if(s.size()>192) return false;
    size_t off=0;
    std::string_view previous;
    for(;;) {
        auto sep=s.find(',',off), end=sep==s.npos?s.size():sep;
        auto pair=s.substr(off,end-off);
        auto eq=pair.find('=');
        if(eq==pair.npos||!valid_slot(pair.substr(0,eq))||!valid_slot(pair.substr(eq+1))) return false;
        auto key=pair.substr(0,eq);
        if(!previous.empty()&&key<=previous) return false;
        previous=key;
        if(sep==s.npos)return true;
        off=sep+1;
    }
}
bool valid_version(std::string_view s) {
    return !s.empty() && s.size()<=64 && std::all_of(s.begin(),s.end(),[](char c) {
        return c>=33 && c<=126;
    });
}
bool valid_phases(uint8_t p) { return p && (p & ~3u)==0; }
size_t names_size(const std::vector<ModEntry>& entries) {
    size_t n=0;
    for (const auto& e:entries) n+=e.name.size();
    return n;
}
constexpr size_t max_catalog_bytes=2*1024*1024, max_catalog_line=640;
constexpr size_t max_textures=4096, max_models=4096, max_bindings=8192;

enum class Line { ok, done, invalid };
Line line_read(std::istream& in,std::string& line,size_t& total) {
    line.clear();
    for (;;) {
        int c=in.get();
        if (c==std::istream::traits_type::eof())
            return in.eof() && line.empty() ? Line::done : Line::invalid;
        if (++total>max_catalog_bytes) return Line::invalid;
        if (c=='\n') return Line::ok;
        if (c<32 || c>126 || line.size()>=max_catalog_line) return Line::invalid;
        line.push_back(static_cast<char>(c));
    }
}
size_t tokens(std::string_view line,std::string_view (&out)[12]) {
    size_t n=0, p=0;
    for (;;) {
        auto end=line.find(' ',p);
        auto t=line.substr(p,end==line.npos?line.size()-p:end-p);
        if (t.empty() || n>=12) return 0;
        out[n++]=t;
        if (end==line.npos) return n;
        p=end+1;
    }
}
bool signed_integer(std::string_view s,int lo,int hi,int& out){if(s.empty()||s.size()>5)return false;bool negative=s[0]=='-';size_t i=negative?1:0;if(i==s.size())return false;int n=0;for(;i<s.size();++i){if(s[i]<'0'||s[i]>'9')return false;n=n*10+s[i]-'0';}if(negative)n=-n;if(n<lo||n>hi)return false;out=n;return true;}
bool dimension(std::string_view s,uint16_t& out) {
    if (s.empty() || s.size()>4) return false;
    unsigned n=0;
    for (char c:s) {
        if(c<'0'||c>'9') return false;
        n=n*10u+unsigned(c-'0');
    }
    if (!n || n>1024) return false;
    out=static_cast<uint16_t>(n);
    return true;
}
std::string texture_path(std::string_view id) {
    auto split=id.find(':');
    return "assets/"+std::string(id.substr(0,split))+"/textures/"+std::string(id.substr(split+1))+".png";
}
}
bool valid_mod_id(std::string_view id) {
    if (id.empty() || id.size()>mod_max_id) return false;
    auto split=id.find(':');
    if (split==id.npos || split==0 || split+1>=id.size()) return false;
    auto ns=id.substr(0,split);
    if(ns=="." || ns==".." || !std::all_of(ns.begin(),ns.end(),base_char)) return false;
    return valid_path(id.substr(split+1));
}
bool ModRegistry::replace(std::string_view registry,const std::vector<ModEntry>& entries) {
    if (!valid_mod_id(registry) || entries.size()>mod_max_registry_entries ||
        generation_==std::numeric_limits<uint64_t>::max()) return false;
    auto old=entries_.find(registry);
    const bool exists=old!=entries_.end();
    if (!exists && entries_.size()==mod_max_registries) return false;
    const size_t other_count=entry_count_-(exists?old->second.size():0);
    const size_t other_names=name_bytes_-(exists?names_size(old->second):0);
    if(entries.size()>mod_max_registry_entries-other_count) return false;
    size_t bytes=0;
    std::set<std::string_view> unique;
    for(const auto& e:entries) {
        if(e.id>0x7fffffffu || !valid_mod_id(e.name) ||
           e.name.size()>mod_max_name_bytes-other_names-bytes ||
           !unique.insert(e.name).second) return false;
        bytes+=e.name.size();
    }
    auto sorted=entries;
    std::sort(sorted.begin(),sorted.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    for(size_t i=1;i<sorted.size();++i)
        if(sorted[i-1].id==sorted[i].id) return false;
    if(exists) old->second.swap(sorted);
    else entries_.emplace(std::string(registry),std::move(sorted));
    entry_count_=other_count+entries.size();
    name_bytes_=other_names+bytes;
    ++generation_;
    return true;
}
bool ModRegistry::replace_ordered(std::string_view registry,const std::vector<std::string>& names) {
    if(!valid_mod_id(registry)||names.size()>mod_max_registry_entries) return false;
    size_t bytes=0;
    for(const auto& name:names) {
        if(!valid_mod_id(name)||name.size()>mod_max_name_bytes-bytes) return false;
        bytes+=name.size();
    }
    std::vector<ModEntry> entries;
    entries.reserve(names.size());
    for(size_t i=0;i<names.size();++i)
        entries.push_back(ModEntry{static_cast<uint32_t>(i),names[i]});
    return replace(registry,entries);
}
const ModEntry* ModRegistry::find_id(std::string_view registry,uint32_t id) const {
    auto it=entries_.find(registry);
    if(it==entries_.end()) return nullptr;
    auto r=std::lower_bound(it->second.begin(),it->second.end(),id,
        [](const ModEntry& a,uint32_t b){return a.id<b;});
    return r!=it->second.end()&&r->id==id ? &*r : nullptr;
}
const ModEntry* ModRegistry::find_name(std::string_view registry,std::string_view name) const {
    auto it=entries_.find(registry);
    if(it==entries_.end()) return nullptr;
    auto r=std::find_if(it->second.begin(),it->second.end(),[&](const ModEntry& e){return e.name==name;});
    return r==it->second.end()?nullptr:&*r;
}
void ModRegistry::clear() {
    entries_.clear();
    entry_count_=name_bytes_=0;
    if(generation_!=std::numeric_limits<uint64_t>::max()) ++generation_;
}
bool ChannelRegistry::add(const ChannelSpec& s) {
    if (!active_.empty() || specs_.size()>=mod_max_channels || !valid_mod_id(s.id) ||
        !valid_version(s.version)||!valid_phases(s.phases)||!s.max_payload||
        s.max_payload>mod_max_payload||!s.handler) return false;
    for(const auto& e:specs_) if(e.id==s.id) return false;
    specs_.push_back(s);
    return true;
}
ModNegotiation ChannelRegistry::negotiate(const std::vector<ChannelOffer>& peer) {
    active_.clear();
    if(peer.size()>mod_max_channels) return ModNegotiation::malformed;
    std::set<std::string_view> names;
    for(const auto& p:peer)
        if(!valid_mod_id(p.id)||!valid_version(p.version)||!valid_phases(p.phases)||
            !names.insert(p.id).second) return ModNegotiation::malformed;
    std::vector<ChannelOffer> next;
    for(const auto& p:peer) {
        auto it=std::find_if(specs_.begin(),specs_.end(),[&](const ChannelSpec& s){return s.id==p.id;});
        uint8_t phases=it!=specs_.end()&&it->version==p.version ?
                static_cast<uint8_t>(it->phases&p.phases):0;
        if(p.required && phases!=p.phases) return ModNegotiation::incompatible;
        if(phases) next.push_back(ChannelOffer{p.id,p.version,phases,p.required||it->required});
    }
    for(const auto& s:specs_) {
        if(s.required && std::none_of(next.begin(),next.end(),[&](const ChannelOffer& p){
            return p.id==s.id && p.phases==s.phases;
        })) return ModNegotiation::incompatible;
    }
    active_.swap(next);
    return ModNegotiation::accepted;
}
ModDispatch ChannelRegistry::dispatch(std::string_view id,ModPhase phase,const uint8_t* data,size_t n) const {
    auto p=static_cast<uint8_t>(phase);
    if((p!=1&&p!=2)||!valid_mod_id(id)||(!data&&n)||n>mod_max_payload) return ModDispatch::rejected;
    auto active=std::find_if(active_.begin(),active_.end(),[&](const ChannelOffer& o){return o.id==id;});
    if(active==active_.end() || !(active->phases&p)) return ModDispatch::unsupported;
    auto spec=std::find_if(specs_.begin(),specs_.end(),[&](const ChannelSpec& s){return s.id==id;});
    if(spec==specs_.end()||n>spec->max_payload) return ModDispatch::rejected;
    return spec->handler(spec->context,phase,data,n)?ModDispatch::handled:ModDispatch::rejected;
}
bool ModAssetCatalog::load(std::istream& in) {
    ModAssetCatalog next;
    std::string line;
    size_t total=0,binding_count=0,state_count=0,element_count=0;
    if(line_read(in,line,total)!=Line::ok||(line!="VLM1"&&line!="VLM2"))return false;
    const bool precise=line=="VLM2";
    while(line_read(in,line,total)==Line::ok) {
        if(line=="END") {
            if(line_read(in,line,total)!=Line::done) return false;
            textures_.swap(next.textures_);
            models_.swap(next.models_);
            blockstates_.swap(next.blockstates_);
            matchstates_.swap(next.matchstates_);
            matchtransforms_.swap(next.matchtransforms_);
            return true;
        }
        std::string_view t[12];
        auto n=tokens(line,t);
        if(n==5 && t[0]=="texture") {
            uint16_t w=0,h=0;
            if(next.textures_.size()>=max_textures||!valid_mod_id(t[1])||
                t[2]!=texture_path(t[1])||!dimension(t[3],w)||!dimension(t[4],h)||
                !next.textures_.emplace(std::string(t[1]),ModTexture{std::string(t[2]),w,h}).second)
                return false;
        } else if(n==3&&t[0]=="model") {
            if(next.models_.size()>=max_models||!valid_mod_id(t[1])||
                (t[2]!="-"&&!valid_mod_id(t[2]))||
                !next.models_.emplace(std::string(t[1]),ModModel{t[2]=="-"?"":std::string(t[2]),{}}).second)
                return false;
        } else if(n==4&&t[0]=="bind") {
            auto m=next.models_.find(t[1]);
            bool ref=!t[3].empty()&&t[3][0]=='#'?valid_slot(t[3].substr(1)):valid_mod_id(t[3]);
            if(binding_count>=max_bindings||m==next.models_.end()||!valid_slot(t[2])||!ref||
                !m->second.textures.emplace(std::string(t[2]),std::string(t[3])).second)
                return false;
            ++binding_count;
        } else if(n==3&&t[0]=="geometry") {
            auto m=next.models_.find(t[1]);
            if(m==next.models_.end()||m->second.geometry!=ModGeometry::inherit) return false;
            if(t[2]=="cube") m->second.geometry=ModGeometry::cube;
            else if(t[2]=="elements") m->second.geometry=ModGeometry::elements;
            else if(t[2]=="unsupported") m->second.geometry=ModGeometry::unsupported;
            else return false;
        } else if(n==4&&t[0]=="face") {
            auto m=next.models_.find(t[1]);
            constexpr std::string_view directions[]={"west","east","down","up","north","south"};
            auto dir=std::find(std::begin(directions),std::end(directions),t[2]);
            bool ref=!t[3].empty()&&t[3][0]=='#'?valid_slot(t[3].substr(1)):valid_mod_id(t[3]);
            if(m==next.models_.end()||m->second.geometry!=ModGeometry::cube||dir==std::end(directions)||!ref)return false;
            auto& target=m->second.faces[dir-directions];
            if(!target.empty())return false;
            target=t[3];
        } else if(precise&&n==10&&t[0]=="boxq4") {
            auto m=next.models_.find(t[1]);int index=0;
            if(m==next.models_.end()||m->second.geometry!=ModGeometry::elements||m->second.elements.size()>=64||element_count>=8192||!signed_integer(t[2],0,63,index)||size_t(index)!=m->second.elements.size()||(t[9]!="0"&&t[9]!="1"))return false;
            ModElement e{};e.precise_pos=true;e.shade=t[9]=="1";unsigned flat=0;
            for(unsigned a=0;a<3;++a){int lo=0,hi=0;if(!signed_integer(t[3+a],-256,512,lo)||!signed_integer(t[6+a],-256,512,hi)||lo>hi)return false;flat+=lo==hi;e.from_q4[a]=int16_t(lo);e.to_q4[a]=int16_t(hi);e.from[a]=uint8_t(std::clamp(lo/16,0,16));e.to[a]=uint8_t(std::clamp(hi/16,0,16));}
            if(flat>1)return false;
            m->second.elements.push_back(std::move(e));++element_count;
        } else if(precise&&n==9&&t[0]=="boxrotation") {
            auto m=next.models_.find(t[1]);int index=0,axis=0,angle=0;
            if(m==next.models_.end()||m->second.geometry!=ModGeometry::elements||!signed_integer(t[2],0,63,index)||size_t(index)>=m->second.elements.size()||!signed_integer(t[6],0,2,axis)||!signed_integer(t[7],-2,2,angle)||!angle||(t[8]!="0"&&t[8]!="1"))return false;
            auto& e=m->second.elements[index];if(!e.precise_pos||e.rotation.present)return false;for(unsigned a=0;a<3;++a){int origin=0;if(!signed_integer(t[3+a],-256,512,origin))return false;e.rotation.origin_q4[a]=int16_t(origin);}
            e.rotation.present=true;e.rotation.axis=uint8_t(axis);e.rotation.angle_steps=int8_t(angle);e.rotation.rescale=t[8]=="1";
        } else if(precise&&n==11&&t[0]=="boxfaceq4") {
            auto m=next.models_.find(t[1]);int index=0,dir=0,rotation=0;
            if(m==next.models_.end()||m->second.geometry!=ModGeometry::elements||!signed_integer(t[2],0,63,index)||size_t(index)>=m->second.elements.size()||!signed_integer(t[3],0,5,dir)||(t[4]!="0"&&t[4]!="1")||!signed_integer(t[10],0,3,rotation))return false;
            auto& e=m->second.elements[index];auto& f=e.faces[dir];if(!e.precise_pos||!f.texture.empty())return false;f.cull=t[4]=="1";if(f.cull&&(dir%2?e.to_q4[dir/2]:e.from_q4[dir/2])!=(dir%2?256:0))return false;
            for(unsigned k=0;k<4;++k){int uv=0;if(!signed_integer(t[5+k],0,256,uv))return false;f.uv_q4[k]=uint16_t(uv);f.uv[k]=uint8_t(uv/16);}
            if(f.uv_q4[0]>=f.uv_q4[2]||f.uv_q4[1]>=f.uv_q4[3]||(t[9][0]=='#'?!valid_slot(t[9].substr(1)):!valid_mod_id(t[9])))return false;
            f.precise_uv=true;f.rotation=uint8_t(rotation);f.texture=t[9];
        } else if(n==9&&t[0]=="box") {
            auto m=next.models_.find(t[1]);
            auto integer=[](std::string_view s,uint8_t& x){if(s.empty()||s.size()>2)return false;unsigned v=0; for(char c:s){if(c<'0'||c>'9')return false;v=v*10+c-'0';}if(v>16)return false;x=static_cast<uint8_t>(v);return true;};
            uint8_t index=0;
            if(m==next.models_.end()||m->second.geometry!=ModGeometry::elements||
               m->second.elements.size()>=16||element_count>=8192||!integer(t[2],index)||index!=m->second.elements.size())return false;
            ModElement e{};
            for(unsigned a=0;a<3;++a)
                if(!integer(t[3+a],e.from[a])||!integer(t[6+a],e.to[a])||e.from[a]>=e.to[a])return false;
            m->second.elements.push_back(std::move(e));++element_count;
        } else if((n==10||n==11)&&t[0]=="boxface") {
            auto m=next.models_.find(t[1]);
            auto integer=[](std::string_view s,uint8_t& x){if(s.empty()||s.size()>2)return false;unsigned v=0;for(char c:s){if(c<'0'||c>'9')return false;v=v*10+c-'0';}if(v>16)return false;x=static_cast<uint8_t>(v);return true;};
            uint8_t index=0,dir=0;
            if(m==next.models_.end()||m->second.geometry!=ModGeometry::elements||
               !integer(t[2],index)||index>=m->second.elements.size()||!integer(t[3],dir)||dir>=6)return false;
            auto& e=m->second.elements[index];auto& f=e.faces[dir];
            if(e.precise_pos||!f.texture.empty()||(t[4]!="0"&&t[4]!="1"))return false;
            f.cull=t[4]=="1";
            if(f.cull&&((dir%2?e.to[dir/2]:e.from[dir/2])!=(dir%2?16:0)))return false;
            for(unsigned u=0;u<4;++u)if(!integer(t[5+u],f.uv[u]))return false;
            if(f.uv[0]>=f.uv[2]||f.uv[1]>=f.uv[3])return false;
            if(t[9][0]=='#'?!valid_slot(t[9].substr(1)):!valid_mod_id(t[9]))return false;
            if(n==11&&(t[10].size()!=1||t[10][0]<'0'||t[10][0]>'3'))return false;
            f.rotation=n==11?uint8_t(t[10][0]-'0'):0;f.texture=t[9];
        } else if((n==4&&(t[0]=="state"||t[0]=="match"))||(n==8&&t[0]=="matchrot")) {
            bool rotated=t[0]=="matchrot",match=t[0]=="match"||rotated;
            if(state_count>=8192||!valid_mod_id(t[1])||
               (!valid_mod_id(t[3])&&!(match&&!rotated&&t[3]=="-"))) return false;
            auto key=t[2]=="-" ? std::string_view{} : t[2];
            auto& target=match?next.matchstates_:next.blockstates_;
            const auto& other=match?next.blockstates_:next.matchstates_;
            if(other.count(std::string(t[1]))||!valid_state(key)||!target[std::string(t[1])]
                .emplace(std::string(key),std::string(t[3])).second) return false;
            if(rotated){for(unsigned i=4;i<=6;++i)if(t[i].size()!=1||t[i][0]<'0'||t[i][0]>'3')return false;if(t[7]!="0"&&t[7]!="1")return false;ModVariantTransform tr{uint8_t(t[4][0]-'0'),uint8_t(t[5][0]-'0'),uint8_t(t[6][0]-'0'),t[7]=="1"};if(!next.matchtransforms_[std::string(t[1])].emplace(std::string(key),tr).second)return false;}
            ++state_count;
        } else return false;
    }
    return false;
}
const ModTexture* ModAssetCatalog::find_texture(std::string_view id) const {
    auto it=textures_.find(id);
    return it==textures_.end()?nullptr:&it->second;
}
const ModModel* ModAssetCatalog::find_model(std::string_view id) const {
    auto it=models_.find(id);
    return it==models_.end()?nullptr:&it->second;
}
const std::string* ModAssetCatalog::block_model_id(std::string_view block,std::string_view state,ModVariantTransform* transform) const {
    if(transform)*transform={};
    if(!valid_mod_id(block)||!valid_state(state)) return nullptr;
    auto exact=matchstates_.find(block);
    if(exact!=matchstates_.end()) {
        auto subset=[](std::string_view required,std::string_view actual) {
            // Both are validated sorted key=value strings. Compare whole
            // pairs only, never prefixes (lit=true vs lit=trueish).
            while(!required.empty()) {
                auto i=required.find(',');
                auto pair=required.substr(0,i);
                bool found=false;
                while(!actual.empty()) {
                    auto j=actual.find(',');
                    auto p=actual.substr(0,j);
                    actual=j==actual.npos?std::string_view{}:actual.substr(j+1);
                    if(p==pair){found=true;break;}
                    if(p.substr(0,p.find('='))>pair.substr(0,pair.find('=')))return false;
                }
                if(!found)return false;
                required=i==required.npos?std::string_view{}:required.substr(i+1);
            }
            return true;
        };
        const std::string* result=nullptr;std::string_view matched;
        for(const auto& v:exact->second)if(subset(v.first,state)) {
            if(result||v.second=="-")return nullptr;
            result=&v.second;matched=v.first;
        }
        if(result&&transform){auto b=matchtransforms_.find(block);if(b!=matchtransforms_.end()){auto v=b->second.find(matched);if(v!=b->second.end())*transform=v->second;}}
        return result;
    }
    auto b=blockstates_.find(block);
    if(b==blockstates_.end()) return nullptr;
    auto v=b->second.find(state);
    // Unconditional variants may be used for any valid state.
    if(v==b->second.end()) v=b->second.find("");
    return v==b->second.end() ? nullptr : &v->second;
}
const ModTexture* ModAssetCatalog::resolve_cube_face(std::string_view model,int axis,int direction) const {
    if(!valid_mod_id(model)||axis<0||axis>2||(direction!=-1&&direction!=1))return nullptr;
    auto current=model;
    for(unsigned depth=0;depth<32;++depth) {
        auto m=find_model(current);
        if(!m||m->geometry==ModGeometry::unsupported||m->geometry==ModGeometry::elements)return nullptr;
        if(m->geometry==ModGeometry::cube) {
            for(const auto& f:m->faces)if(f.empty())return nullptr;
            const auto& ref=m->faces[static_cast<size_t>(axis*2+(direction>0))];
            return ref[0]=='#'?resolve_texture(model,std::string_view(ref).substr(1)):find_texture(ref);
        }
        if(m->parent.empty())return nullptr;
        current=m->parent;
    }
    return nullptr;
}
bool ModAssetCatalog::resolve_elements(std::string_view model,std::vector<ResolvedModElement>& out) const {
    if(!valid_mod_id(model))return false;
    auto current=model;
    for(unsigned depth=0;depth<32;++depth) {
        auto m=find_model(current);
        if(!m||m->geometry==ModGeometry::unsupported||m->geometry==ModGeometry::cube)return false;
        if(m->geometry==ModGeometry::elements) {
            if(m->elements.empty())return false;
            std::vector<ResolvedModElement> next;
            for(const auto& e:m->elements) {
                ResolvedModElement dst{};dst.from=e.from;dst.to=e.to;dst.precise_pos=e.precise_pos;dst.from_q4=e.from_q4;dst.to_q4=e.to_q4;dst.shade=e.shade;dst.rotation=e.rotation;bool any=false;
                for(size_t i=0;i<6;++i) {
                    auto& f=e.faces[i];if(f.texture.empty())continue;
                    const auto* t=f.texture[0]=='#'?resolve_texture(model,std::string_view(f.texture).substr(1)):find_texture(f.texture);
                    if(!t)return false;
                    dst.faces[i]={f.uv,t,f.cull,f.rotation,f.precise_uv,f.uv_q4};any=true;
                }
                if(!any)return false;
                next.push_back(dst);
            }
            out.swap(next);return true;
        }
        if(m->parent.empty())return false;
        current=m->parent;
    }
    return false;
}
const ModTexture* ModAssetCatalog::resolve_texture(std::string_view model,std::string_view slot) const {
    if(!valid_mod_id(model)||!valid_slot(slot)) return nullptr;
    // Alias expansion always starts at the most-derived model; parent
    // and alias depth caps also stop cycles (no recursion).
    for(unsigned aliases=0;aliases<32;++aliases) {
        auto current=model;
        bool found=false;
        for(unsigned parents=0;parents<32;++parents) {
            auto m=find_model(current);
            if(!m) return nullptr;
            auto binding=m->textures.find(slot);
            if(binding!=m->textures.end()) {
                auto& v=binding->second;
                if(v[0]!='#') return find_texture(v);
                slot=std::string_view(v).substr(1);
                found=true;
                break;
            }
            if(m->parent.empty()) return nullptr;
            current=m->parent;
        }
        if(!found) return nullptr;
    }
    return nullptr;
}
}
