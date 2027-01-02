#include "native_mod_assets.hpp"
#include <jansson.h>
#include <algorithm>
#include <cstring>
#include <cmath>
#include <functional>
#include <set>
#include <sstream>
namespace mc {
namespace {
constexpr size_t max_catalog=2*1024*1024,max_texture=2048,max_model=4096,max_variants=8192,max_json=64*1024;
struct Json {json_t* v=nullptr;~Json(){if(v)json_decref(v);}};
struct VariantRecord {std::string block,state,model;ModVariantTransform transform;};
std::string string_of(json_t* v){if(!json_is_string(v)||json_string_length(v)>224)return {};return {json_string_value(v),json_string_length(v)};}
bool slot(const std::string& s){return !s.empty()&&s.size()<=64&&std::all_of(s.begin(),s.end(),[](char c){return(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.';});}
std::string id(std::string s){if(s.find(':')==s.npos)s="minecraft:"+s;return valid_mod_id(s)?s:std::string{};}
std::string reference(json_t* v){auto s=string_of(v);if(s.empty())return {};if(s.front()=='#')return slot(s.substr(1))?s:std::string{};return id(s);}
bool fields(json_t* v,std::initializer_list<const char*> names){if(!json_is_object(v))return false;const char* k;json_t* x;json_object_foreach(v,k,x){bool ok=false;for(auto* n:names)if(std::strcmp(n,k)==0){ok=true;break;}if(!ok)return false;}return true;}
bool shallow(const std::vector<uint8_t>& b){unsigned depth=0;bool str=false,escape=false;for(auto c:b){if(str){if(escape)escape=false;else if(c==92)escape=true;else if(c=='"')str=false;continue;}if(c=='"')str=true;else if(c=='{'||c=='['){if(++depth>24)return false;}else if(c=='}'||c==']'){if(!depth)return false;--depth;}}return !depth&&!str;}
bool object(const NativeModResourceArchive& archive,std::string_view path,Json& j,const std::atomic<bool>* cancel){std::vector<uint8_t> b;if(!archive.read(path,max_json,b,cancel)||!shallow(b))return false;j.v=json_loadb(reinterpret_cast<const char*>(b.data()),b.size(),JSON_REJECT_DUPLICATES,nullptr);return json_is_object(j.v);}
// Returns kind 1 texture, 2 model, 3 blockstate. Exact safe namespaced
// resource IDs only, and the original member name is never a host path.
unsigned asset(const std::string& name,std::string& out){if(name.rfind("assets/",0)!=0)return 0;auto sep=name.find('/',7);if(sep==name.npos)return 0;auto second=name.find('/',sep+1);if(second==name.npos)return 0;auto dir=name.substr(sep+1,second-sep-1),path=name.substr(second+1);unsigned kind=0;std::string ext;
    if(dir=="textures"){kind=1;ext=".png";}else if(dir=="models"){kind=2;ext=".json";}else if(dir=="blockstates"){kind=3;ext=".json";}else return 0;
    if(path.size()<=ext.size()||path.compare(path.size()-ext.size(),ext.size(),ext))return 0;
    out=name.substr(7,sep-7)+":"+path.substr(0,path.size()-ext.size());return valid_mod_id(out)?kind:4;}
using I3=std::array<int,3>;using I4=std::array<int,4>;
// Model coordinates are expressed in sixteenths of a block; Q4 retains
// exact 1/16-model-unit fractions (1/256 block). Unsupported precision is
// deliberately diagnosed rather than silently rounded to a different shape.
bool q4(json_t* v,int min,int max,int& out){if(!json_is_number(v))return false;double n=json_number_value(v)*16.;if(!std::isfinite(n)||n<min||n>max)return false;double rounded=std::round(n);if(std::abs(n-rounded)>1e-6)return false;out=int(rounded);return true;}
template<size_t N> bool coords(json_t* v,std::array<int,N>& out,int min,int max){if(!json_is_array(v)||json_array_size(v)!=N)return false;for(unsigned i=0;i<N;++i)if(!q4(json_array_get(v,i),min,max,out[i]))return false;return true;}
constexpr const char* dirs[]={"west","east","down","up","north","south"};
int direction(const std::string& name){for(unsigned i=0;i<6;++i)if(name==dirs[i])return int(i);return -1;}
I4 default_uv(I3 l,I3 h,int d){constexpr int n=256;switch(d){case 0:return {l[2],n-h[1],h[2],n-l[1]};case 1:return {n-h[2],n-h[1],n-l[2],n-l[1]};case 2:return {l[0],n-h[2],h[0],n-l[2]};case 3:return {l[0],l[2],h[0],h[2]};case 4:return {n-h[0],n-h[1],n-l[0],n-l[1]};default:return {l[0],n-h[1],h[0],n-l[1]};}}
bool quarter(json_t* v,uint8_t& out){if(!v){out=0;return true;}if(!json_is_integer(v))return false;auto n=json_integer_value(v);if(n<0||n>270||n%90)return false;out=uint8_t(n/90);return true;}
struct Face {std::string texture;I4 uv{};bool cull=false;uint8_t rotation=0;};
struct Rotation {I3 origin{};int axis=0,steps=0;bool rescale=false;};
struct Box {I3 lo{},hi{};std::array<Face,6> faces{};Rotation rotation;bool shade=true;};
struct GeometryObservation {bool precise=false;unsigned rotations=0,unculled=0;};
bool parse_rotation(json_t* v,Rotation& out){if(!v)return true;if(!fields(v,{"origin","axis","angle","rescale"})||!coords(json_object_get(v,"origin"),out.origin,-256,512))return false;auto axis=string_of(json_object_get(v,"axis"));if(axis=="x")out.axis=0;else if(axis=="y")out.axis=1;else if(axis=="z")out.axis=2;else return false;auto* angle=json_object_get(v,"angle");if(!json_is_number(angle))return false;double steps=json_number_value(angle)/22.5;if(!std::isfinite(steps)||std::abs(steps-std::round(steps))>1e-6||steps< -2||steps>2)return false;out.steps=int(std::round(steps));auto* rescale=json_object_get(v,"rescale");if(rescale&&!json_is_boolean(rescale))return false;out.rescale=json_is_true(rescale);return true;}
bool geometry(json_t* model,const std::string& name,std::ostream& out,GeometryObservation& observation){
    if(!fields(model,{"parent","textures","elements","ambientocclusion","display","gui_light"}))return false;
    if(auto* ao=json_object_get(model,"ambientocclusion"))if(!json_is_boolean(ao))return false;
    auto* elements=json_object_get(model,"elements");if(!elements)return true;if(!json_is_array(elements)||!json_array_size(elements)||json_array_size(elements)>64)return false;
    std::vector<Box> boxes;GeometryObservation observed;
    for(size_t i=0;i<json_array_size(elements);++i){auto* e=json_array_get(elements,i);Box b;auto* shade=json_object_get(e,"shade");
        if(!fields(e,{"from","to","faces","shade","rotation"})||(shade&&!json_is_boolean(shade))||!coords(json_object_get(e,"from"),b.lo,-256,512)||!coords(json_object_get(e,"to"),b.hi,-256,512)||!parse_rotation(json_object_get(e,"rotation"),b.rotation))return false;
        b.shade=!shade||json_is_true(shade);unsigned flat=0;
        for(unsigned j=0;j<3;++j){if(b.lo[j]>b.hi[j])return false;flat+=b.lo[j]==b.hi[j];observed.precise|=(b.lo[j]%16||b.hi[j]%16||b.lo[j]<0||b.hi[j]>256);}
        if(flat>1)return false;
        observed.precise|=flat||!b.shade||b.rotation.steps;if(b.rotation.steps)++observed.rotations;
        auto* faces=json_object_get(e,"faces");if(!json_is_object(faces)||!json_object_size(faces)||json_object_size(faces)>6)return false;const char* k;json_t* v;
        json_object_foreach(faces,k,v){int d=direction(k);if(d<0||!fields(v,{"texture","uv","rotation","cullface"})||!quarter(json_object_get(v,"rotation"),b.faces[d].rotation))return false;
            auto& f=b.faces[d];f.texture=reference(json_object_get(v,"texture"));if(f.texture.empty())return false;
            auto* uv=json_object_get(v,"uv");if(uv){if(!coords(uv,f.uv,0,256))return false;}else f.uv=default_uv(b.lo,b.hi,d);
            if(f.uv[0]<0||f.uv[1]<0||f.uv[2]>256||f.uv[3]>256||f.uv[0]>=f.uv[2]||f.uv[1]>=f.uv[3])return false;
            for(int u:f.uv)observed.precise|=u%16!=0;
            auto* cull=json_object_get(v,"cullface");if(cull){int requested=direction(string_of(cull));if(requested<0)return false;if(b.rotation.steps){++observed.unculled;f.cull=false;}else{if(requested!=d||(d%2?b.hi[d/2]:b.lo[d/2])!=(d%2?256:0))return false;f.cull=true;}}
        }boxes.push_back(std::move(b));
    }
    bool cube=boxes.size()==1&&boxes[0].lo==I3{0,0,0}&&boxes[0].hi==I3{256,256,256}&&boxes[0].shade&&!boxes[0].rotation.steps;for(auto& f:boxes[0].faces)cube&=!f.texture.empty()&&f.cull&&!f.rotation&&f.uv==I4{0,0,256,256};
    if(cube){out<<"geometry "<<name<<" cube\n";for(unsigned i=0;i<6;++i)out<<"face "<<name<<' '<<dirs[i]<<' '<<boxes[0].faces[i].texture<<'\n';observation=observed;return true;}
    out<<"geometry "<<name<<" elements\n";for(unsigned i=0;i<boxes.size();++i){auto& b=boxes[i];out<<"boxq4 "<<name<<' '<<i;for(int n:b.lo)out<<' '<<n;for(int n:b.hi)out<<' '<<n;out<<' '<<b.shade<<'\n';if(b.rotation.steps){out<<"boxrotation "<<name<<' '<<i;for(int n:b.rotation.origin)out<<' '<<n;out<<' '<<b.rotation.axis<<' '<<b.rotation.steps<<' '<<b.rotation.rescale<<'\n';}for(unsigned d=0;d<6;++d){auto& f=b.faces[d];if(f.texture.empty())continue;out<<"boxfaceq4 "<<name<<' '<<i<<' '<<d<<' '<<f.cull;for(int n:f.uv)out<<' '<<n;out<<' '<<f.texture<<' '<<unsigned(f.rotation)<<'\n';}}observation=observed;return true;
}
bool state_key(const std::string& raw,std::string& out){if(raw.empty()){out="-";return true;}if(raw.size()>192)return false;std::map<std::string,std::string> props;size_t p=0;while(p<raw.size()){auto comma=raw.find(',',p);auto pair=raw.substr(p,comma==raw.npos?raw.npos:comma-p);auto eq=pair.find('=');if(eq==pair.npos||!slot(pair.substr(0,eq))||!slot(pair.substr(eq+1))||!props.emplace(pair.substr(0,eq),pair.substr(eq+1)).second)return false;if(comma==raw.npos)break;p=comma+1;if(p==raw.size())return false;}out.clear();for(auto& row:props){if(!out.empty())out+=',';out+=row.first+'='+row.second;}return true;}
void builtin(std::ostream& out,const std::string& model,const std::array<const char*,6>& bindings){out<<"model "<<model<<" -\ngeometry "<<model<<" cube\n";for(unsigned i=0;i<6;++i)out<<"face "<<model<<' '<<dirs[i]<<' '<<bindings[i]<<'\n';}
}
bool NativeModAssetBundle::load(const std::string& path,bool authorized,ResourceProgress& progress,NativeModAssetReport& report){
    NativeModResourceArchive archive;if(!archive.open_local(path,authorized,progress))return false;return load(archive,progress,report);
}
bool NativeModAssetBundle::load(const NativeModResourceArchive& archive,ResourceProgress& progress,NativeModAssetReport& report){return load_impl(archive,nullptr,progress,report);}
bool NativeModAssetBundle::load_selected(const NativeModResourceArchive& archive,const std::set<std::string,std::less<>>& closure,ResourceProgress& progress,NativeModAssetReport& report){if(closure.empty()||closure.size()>8192)return false;return load_impl(archive,&closure,progress,report);}
bool NativeModAssetBundle::load_impl(const NativeModResourceArchive& archive,const std::set<std::string,std::less<>>* closure,ResourceProgress& progress,NativeModAssetReport& report){
    if(!archive.identity()||progress.cancel.load())return false;
    std::vector<std::string_view> selected;std::set<std::string> animated;NativeModAssetReport next;next.archive_entries=archive.archive_entries();uint64_t raw_total=0;
    for(const auto& row:archive.entries()){if(progress.cancel.load())return false;if(closure&&!closure->count(row.name))continue;std::string name=row.name,key;unsigned kind=asset(name,key);if(kind==4)return false;if(row.kind==NativeModMemberKind::geometry||row.kind==NativeModMemberKind::animation)kind=0;
        if(!kind&&name.size()>7&&name.compare(name.size()-7,7,".mcmeta")==0){auto base=name.substr(0,name.size()-7);std::string texture;if(asset(base,texture)==1)animated.insert(base);}
        if(kind){if(row.bytes>1024*1024||row.bytes>64u*1024*1024-raw_total||selected.size()>=8192)return false;raw_total+=row.bytes;selected.emplace_back(row.name);}}
    next.ignored_entries=next.archive_entries-unsigned(selected.size());
    NativeModAssetBundle candidate;std::ostringstream catalog;catalog<<"VLM2\n";std::vector<VariantRecord> records;std::set<std::string> models;
    // Keep an independent bounded condition/choice inventory for advanced
    // inert structures; the legacy single-model matcher remains unchanged.
    unsigned advanced_terms=0,advanced_choices=0;
    auto choices=[&](json_t* value,std::vector<Choice>& out){const bool array=json_is_array(value);const size_t count=array?json_array_size(value):1;if(!count||count>32||count>max_variants-advanced_choices)return false;unsigned total=0;std::vector<Choice> next;
        for(size_t i=0;i<count;++i){auto* v=array?json_array_get(value,i):value;Choice c;auto* lock=json_object_get(v,"uvlock");auto* weight=json_object_get(v,"weight");auto& t=c.model.transform;t.uvlock=json_is_true(lock);
            if(!fields(v,{"model","x","y","z","uvlock","weight"})||!quarter(json_object_get(v,"x"),t.x)||!quarter(json_object_get(v,"y"),t.y)||!quarter(json_object_get(v,"z"),t.z)||(lock&&!json_is_boolean(lock))||(weight&&(!json_is_integer(weight)||json_integer_value(weight)<1||json_integer_value(weight)>32767)))return false;
            c.model.model=id(string_of(json_object_get(v,"model")));if(c.model.model.empty())return false;c.weight=weight?unsigned(json_integer_value(weight)):1;if(c.weight>65535-total)return false;total+=c.weight;next.push_back(std::move(c));}
        advanced_choices+=unsigned(count);out.swap(next);return true;};
    auto merge=[](std::vector<Clause>& a,const std::vector<Clause>& b){if(a.empty()||b.empty()||a.size()*b.size()>64)return false;std::vector<Clause> combined;
        for(const auto& l:a)for(const auto& r:b){if(l.size()+r.size()>16)return false;Clause c=l;c.insert(c.end(),r.begin(),r.end());combined.push_back(std::move(c));}
        a.swap(combined);return true;};
    std::function<bool(json_t*,unsigned,std::vector<Clause>&)> when;
    when=[&](json_t* v,unsigned depth,std::vector<Clause>& out){if(depth>8||!json_is_object(v)||json_object_size(v)>16||((json_object_get(v,"OR")||json_object_get(v,"AND"))&&json_object_size(v)!=1))return false;std::vector<Clause> result(1);const char* k;json_t* node;
        json_object_foreach(v,k,node){std::vector<Clause> sub;
            if(!std::strcmp(k,"OR")||!std::strcmp(k,"AND")){const bool any=!std::strcmp(k,"OR");if(!json_is_array(node)||!json_array_size(node)||json_array_size(node)>16)return false;if(!any)sub.resize(1);
                for(size_t i=0;i<json_array_size(node);++i){std::vector<Clause> branch;if(!when(json_array_get(node,i),depth+1,branch))return false;if(any){if(sub.size()+branch.size()>64)return false;sub.insert(sub.end(),branch.begin(),branch.end());}else if(!merge(sub,branch))return false;}}
            else{Test test;test.key=k;if(!slot(test.key))return false;auto values=string_of(node);if(values.empty())return false;test.negated=values.front()=='!';if(test.negated)values.erase(0,1);size_t pos=0;while(pos<values.size()){auto sep=values.find('|',pos),end=sep==values.npos?values.size():sep;auto value=values.substr(pos,end-pos);if(!slot(value)||test.values.size()>=16||std::find(test.values.begin(),test.values.end(),value)!=test.values.end())return false;test.values.push_back(std::move(value));if(sep==values.npos)break;pos=sep+1;if(pos==values.size())return false;}if(test.values.empty())return false;sub.push_back({std::move(test)});}
            if(!merge(result,sub))return false;}
        out.swap(result);return true;};
    auto retain_rule=[&](BlockRules& rules,Rule rule){if(rules.rules.size()>=128||rule.any.empty()||rule.choices.empty())return false;size_t terms=0;for(const auto& c:rule.any)terms+=c.size()+1;if(terms>8192-advanced_terms)return false;advanced_terms+=unsigned(terms);rules.rules.push_back(std::move(rule));return true;};
    progress.bytes.store(0);progress.total.store(uint32_t(selected.size()));unsigned done=0,bindings=0;
    for(auto path:selected){if(progress.cancel.load())return false;progress.bytes.store(++done);std::string name;std::string member(path);unsigned kind=asset(member,name);
        if(kind==1){std::vector<uint8_t> data;ModTexturePixels image{};if(next.textures>=max_texture||!archive.read(path,pack_png_max_bytes,data,&progress.cancel)){++next.unsupported_textures;continue;}
            if(!decode_mod_png16(data.data(),data.size(),image)){if(!decode_pack_png16(data.data(),data.size(),image)){++next.unsupported_textures;continue;}++next.resampled_textures;}
            // Animated textures are not silently represented as static local mod rendering.
            if(animated.count(member)){++next.unsupported_textures;continue;}
            candidate.pixels_.emplace(member,image);catalog<<"texture "<<name<<' '<<member<<" 16 16\n";++next.textures;next.decoded_bytes+=image.size();
        }else if(kind==2){if(next.models>=max_model)return false;Json model;if(!object(archive,path,model,&progress.cancel)){++next.unsupported_models;continue;}
            std::string parent="-";if(auto* p=json_object_get(model.v,"parent")){parent=id(string_of(p));if(parent.empty()){++next.unsupported_models;continue;}}
            std::ostringstream body;bool okay=true;auto* textures=json_object_get(model.v,"textures");if(textures){if(!json_is_object(textures)||json_object_size(textures)>64)okay=false;else{const char* k;json_t* v;json_object_foreach(textures,k,v){auto ref=reference(v);if(!slot(k)||ref.empty()||++bindings>8192){okay=false;break;}body<<"bind "<<name<<' '<<k<<' '<<ref<<'\n';}}}
            if(!models.insert(name).second)return false;
            catalog<<"model "<<name<<' '<<parent<<'\n';++next.models;
            if(okay){std::ostringstream shape;GeometryObservation observation;if(geometry(model.v,name,shape,observation)){catalog<<body.str()<<shape.str();next.precise_models+=observation.precise;next.rotated_elements+=observation.rotations;next.conservative_unculled_faces+=observation.unculled;continue;}}
            catalog<<"geometry "<<name<<" unsupported\n";++next.unsupported_models;
        }else if(kind==3){Json block;if(!object(archive,path,block,&progress.cancel)){++next.unsupported_variants;continue;}
            auto* variants=json_object_get(block.v,"variants");auto* multipart=json_object_get(block.v,"multipart");
            // Explicit multipart or weighted variant structures are retained
            // only as a complete independently selectable definition.
            bool advanced=multipart!=nullptr;const char* vk;json_t* vv;if(json_is_object(variants)){json_object_foreach(variants,vk,vv)advanced|=json_is_array(vv);}
            if(advanced){BlockRules rules;rules.multipart=multipart!=nullptr;bool good=fields(block.v,{"variants","multipart"})&&!(multipart&&variants);unsigned weighted=0;
                if(multipart){good=good&&json_is_array(multipart)&&json_array_size(multipart)>0&&json_array_size(multipart)<=128;for(size_t i=0;good&&i<json_array_size(multipart);++i){Rule rule;auto* part=json_array_get(multipart,i);auto* cond=json_object_get(part,"when");good=fields(part,{"when","apply"})&&(cond?when(cond,0,rule.any):(rule.any.resize(1),true))&&choices(json_object_get(part,"apply"),rule.choices);if(good){weighted+=rule.choices.size()>1;good=retain_rule(rules,std::move(rule));}}}
                else{good=good&&json_is_object(variants)&&json_object_size(variants)>0&&json_object_size(variants)<=128&&(!json_object_get(variants,"")||json_object_size(variants)==1);std::set<std::string> seen;
                    if(good){json_object_foreach(variants,vk,vv){Rule rule;std::string canon;good=state_key(vk,canon)&&seen.insert(canon).second;if(!good)break;rule.any.resize(1);if(canon!="-"){size_t pos=0;while(pos<canon.size()){auto sep=canon.find(',',pos),eq=canon.find('=',pos),end=sep==canon.npos?canon.size():sep;rule.any[0].push_back({canon.substr(pos,eq-pos),{canon.substr(eq+1,end-eq-1)},false});if(sep==canon.npos)break;pos=sep+1;}}good=rule.any[0].size()<=16&&choices(vv,rule.choices);if(!good)break;weighted+=rule.choices.size()>1;if(!(good=retain_rule(rules,std::move(rule))))break;}}}
                if(good){next.weighted_groups+=weighted;next.multipart_blocks+=rules.multipart;}else{++next.advanced_unsupported;rules.rules.clear();}candidate.advanced_.emplace(name,std::move(rules));}
            if(!json_is_object(variants)||multipart||json_object_size(variants)>8192||json_object_size(variants)>max_variants-records.size()){++next.unsupported_variants;continue;}
            if(json_object_get(variants,"")&&json_object_size(variants)!=1){++next.unsupported_variants;continue;}
            std::set<std::string> keys;const char* k;json_t* v;json_object_foreach(variants,k,v){VariantRecord record;record.block=name;if(!state_key(k,record.state)||!keys.insert(record.state).second)return false;
                auto* lock=json_object_get(v,"uvlock");record.transform.uvlock=json_is_true(lock);bool supported=fields(v,{"model","x","y","z","uvlock","weight"})&&quarter(json_object_get(v,"x"),record.transform.x)&&quarter(json_object_get(v,"y"),record.transform.y)&&quarter(json_object_get(v,"z"),record.transform.z)&&(!lock||json_is_boolean(lock))&&(!json_object_get(v,"weight")||(json_is_integer(json_object_get(v,"weight"))&&json_integer_value(json_object_get(v,"weight"))==1));
                record.model=supported?id(string_of(json_object_get(v,"model"))):std::string{};if(record.model.empty()){record.model="-";++next.unsupported_variants;}else ++next.variants;if(record.model!="-"&&(record.transform.rotated()||record.transform.uvlock)){++next.cardinal_variants;catalog<<"matchrot "<<record.block<<' '<<record.state<<' '<<record.model<<' '<<unsigned(record.transform.x)<<' '<<unsigned(record.transform.y)<<' '<<unsigned(record.transform.z)<<' '<<record.transform.uvlock<<'\n';}else catalog<<"match "<<record.block<<' '<<record.state<<' '<<record.model<<'\n';records.push_back(std::move(record));}
        }
        if(catalog.tellp()<0||uint64_t(catalog.tellp())>max_catalog)return false;
    }
    // Independently expressed standard cube templates, no proprietary texture
    // bytes included. Missing parent assets remain unsupported.
    if(!models.count("minecraft:block/cube_all"))builtin(catalog,"minecraft:block/cube_all",{"#all","#all","#all","#all","#all","#all"});
    if(!models.count("minecraft:block/cube_column"))builtin(catalog,"minecraft:block/cube_column",{"#side","#side","#end","#end","#side","#side"});
    if(!models.count("minecraft:block/cube_bottom_top"))builtin(catalog,"minecraft:block/cube_bottom_top",{"#side","#side","#bottom","#top","#side","#side"});
    catalog<<"END\n";auto text=catalog.str();if(text.size()>max_catalog)return false;std::istringstream manifest(text);if(!candidate.catalog_.load(manifest))return false;
    for(auto& row:records){if(row.model=="-")continue;auto* model=candidate.catalog_.block_model_id(row.block,row.state=="-"?"":row.state);if(!model)continue;bool cube=true;for(unsigned i=0;i<6;++i)cube&=candidate.catalog_.resolve_cube_face(*model,int(i/2),i%2?1:-1)!=nullptr;std::vector<ResolvedModElement> elements;if(cube||candidate.catalog_.resolve_elements(*model,elements))++next.bindable_variants;}
    *this=std::move(candidate);report=next;return true;
}
bool NativeModAssetBundle::select_models(std::string_view block,std::string_view properties,int32_t x,int32_t y,int32_t z,std::vector<ModSelectedModel>& out)const{return select_impl(block,properties,x,y,z,true,out);}
bool NativeModAssetBundle::select_static_models(std::string_view block,std::string_view props,std::vector<ModSelectedModel>& out)const{return select_impl(block,props,0,0,0,false,out);}
bool NativeModAssetBundle::select_impl(std::string_view block,std::string_view properties,int32_t x,int32_t y,int32_t z,bool weighted,std::vector<ModSelectedModel>& out)const{
    std::string canonical;if(!valid_mod_id(block)||properties.size()>192||!state_key(std::string(properties),canonical)||(canonical!="-"&&canonical!=properties))return false;
    auto b=advanced_.find(block);std::vector<ModSelectedModel> chosen;
    if(b==advanced_.end()){ModVariantTransform t;auto* model=catalog_.block_model_id(block,properties,&t);if(!model)return false;chosen.push_back({*model,t});}
    else{if(b->second.rules.empty())return false;std::map<std::string,std::string,std::less<>> state;
        if(canonical!="-"){size_t pos=0;while(pos<canonical.size()){auto sep=canonical.find(',',pos),eq=canonical.find('=',pos),end=sep==canonical.npos?canonical.size():sep;state.emplace(canonical.substr(pos,eq-pos),canonical.substr(eq+1,end-eq-1));if(sep==canonical.npos)break;pos=sep+1;}}
        // Incomplete mapping must not masquerade as an unmatched multipart
        // condition, which would silently omit geometry.
        for(const auto& rule:b->second.rules)for(const auto& clause:rule.any)for(const auto& test:clause)if(!state.count(test.key))return false;
        auto matches=[&](const Rule& rule){for(const auto& c:rule.any){bool matched=true;for(const auto& test:c){auto at=state.find(test.key);if(at==state.end()){matched=false;break;}bool present=std::find(test.values.begin(),test.values.end(),at->second)!=test.values.end();if(present==test.negated){matched=false;break;}}if(matched)return true;}return false;};
        auto mix=[](uint64_t t){t=(t^(t>>30))*0xbf58476d1ce4e5b9ull;t=(t^(t>>27))*0x94d049bb133111ebull;return t^(t>>31);};uint64_t seed=mix(uint32_t(x))^mix(uint64_t(uint32_t(y))<<1)^mix(uint64_t(uint32_t(z))<<2);unsigned index=0;
        for(const auto& rule:b->second.rules){++index;if(!matches(rule))continue;if((!b->second.multipart&&!chosen.empty())||chosen.size()>=32||(!weighted&&rule.choices.size()!=1))return false;unsigned sum=0;for(const auto& c:rule.choices)sum+=c.weight;if(!sum)return false;unsigned pick=unsigned(mix(seed+(b->second.multipart?index:1)*0x9e3779b97f4a7c15ull)%sum);for(const auto& c:rule.choices){if(pick<c.weight){chosen.push_back(c.model);break;}pick-=c.weight;}}
    }
    if(chosen.empty())return false;
    for(const auto& c:chosen){std::vector<ResolvedModElement> elements;if(catalog_.resolve_elements(c.model,elements))continue;for(unsigned i=0;i<6;++i)if(!catalog_.resolve_cube_face(c.model,int(i/2),i%2?1:-1))return false;}
    out.swap(chosen);return true;
}
bool NativeModAssetBundle::raster(const ModTexture& texture,ModTexturePixels& out,void* context){if(!context)return false;auto& bundle=*static_cast<NativeModAssetBundle*>(context);auto i=bundle.pixels_.find(texture.path);if(i==bundle.pixels_.end()||texture.width!=16||texture.height!=16)return false;out=i->second;return true;}
}
