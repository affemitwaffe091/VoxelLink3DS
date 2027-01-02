#include "modrinth_store.hpp"
#include "native_fabric_catalog.hpp"
#include "native_fabric_profile.hpp"
#include <cstdlib>
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
#include "store_receipt.hpp"
#endif
#include <jansson.h>
#include <algorithm>
#include <cstring>
#include <map>
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
#include "auth_trust.hpp"
#include <curl/curl.h>
#endif
namespace mc {
namespace {
constexpr size_t metadata_cap=1024u*1024u;
const char* kind_token(StoreKind k){
    switch(k){case StoreKind::modpack:return "modpack";case StoreKind::resourcepack:return "resourcepack";case StoreKind::mod:return "mod";}return "";
}
const char* ext(StoreKind k){
    switch(k){case StoreKind::modpack:return ".mrpack";case StoreKind::resourcepack:return ".zip";case StoreKind::mod:return ".jar";}return "";
}
bool token(const std::string& s){
    return !s.empty()&&s.size()<=32&&std::all_of(s.begin(),s.end(),[](unsigned char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9');});
}
bool hex(const std::string& s,size_t len){
    return s.size()==len&&std::all_of(s.begin(),s.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});
}
std::string str(json_t* v,size_t cap){
    if(!json_is_string(v)||json_string_length(v)>cap)return {};
    return std::string(json_string_value(v),json_string_length(v));
}
std::string visible(json_t* v){
    auto s=str(v,160);for(char& c:s)if(static_cast<unsigned char>(c)<32||static_cast<unsigned char>(c)>126)c='?';return s;
}
struct Json {
    json_t* value=nullptr;
    ~Json(){if(value)json_decref(value);}
    bool load(const std::string& s){
        if(s.empty()||s.size()>metadata_cap)return false;
        unsigned depth=0;bool in=false,escape=false;
        for(char c:s){
            if(in){if(escape)escape=false;else if(c=='\\')escape=true;else if(c=='"')in=false;continue;}
            if(c=='"')in=true;
            else if(c=='['||c=='{'){if(++depth>24)return false;}
            else if(c==']'||c=='}'){if(!depth)return false;--depth;}
        }
        if(in||depth)return false;
        json_error_t e{};value=json_loadb(s.data(),s.size(),JSON_REJECT_DUPLICATES,&e);return value!=nullptr;
    }
};
bool ends(const std::string& s,const char* suffix){
    const size_t n=std::strlen(suffix);return n&&s.size()>n&&s.compare(s.size()-n,n,suffix)==0;
}
bool java_loader(const std::string& l){return l=="fabric"||l=="quilt"||l=="forge"||l=="neoforge";}
bool supports_loader(const StoreFile& file,const std::string& loader){
    if(loader.empty())return file.loader.empty()&&file.loaders.empty();
    if(!java_loader(loader))return false;
    return file.loaders.empty()?file.loader==loader:std::find(file.loaders.begin(),file.loaders.end(),loader)!=file.loaders.end();
}
bool loader_metadata(const StoreFile& file){
    if(file.loaders.size()>4)return false;
    std::vector<std::string> seen;
    for(auto& x:file.loaders){if(!java_loader(x)||std::find(seen.begin(),seen.end(),x)!=seen.end())return false;seen.push_back(x);}
    return file.loader.empty()?file.loaders.empty():supports_loader(file,file.loader);
}
std::string destination(const StoreFile& f,StoreKind k){return "modrinth-"+f.project+"-"+f.version+ext(k);}
}
bool valid_store_filter(const StoreFilter& f){
    auto safe=[](const std::string& x){return !x.empty()&&x.size()<=32&&std::all_of(x.begin(),x.end(),[](unsigned char c){
        return (c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='.'||c=='-'||c=='_';
    });};
    if(!safe(f.game))return false;
    return f.loader.empty()||java_loader(f.loader);
}
bool parse_fabric_api_catalog(const std::string& body,std::string_view game,std::vector<FabricApiVersion>& out){
    const StoreFilter filter{std::string(game),"fabric"};
    if(!valid_store_filter(filter))return false;
    Json d;if(!d.load(body)||!json_is_array(d.value)||json_array_size(d.value)>256)return false;
    std::vector<FabricApiVersion> next;const auto count=json_array_size(d.value);
    for(size_t i=0;i<count;++i){
        auto* v=json_array_get(d.value,i);
        if(str(json_object_get(v,"project_id"),32)!=fabric_api_project)return false;
        const auto version=str(json_object_get(v,"version_number"),80);
        if(!native_fabric_version_token(version))return false;
        char* encoded=json_dumps(v,JSON_COMPACT);if(!encoded)return false;
        std::string row="["+std::string(encoded)+"]";std::free(encoded);
        FabricApiVersion candidate;
        if(!parse_store_file(row,{fabric_api_project,"Fabric API","","","fabric-api"},StoreKind::mod,candidate.file,filter))return false;
        if(candidate.file.title!=version)return false;
        candidate.stable=str(json_object_get(v,"version_type"),32)=="release";
        for(const auto& prior:next)if(prior.file.version==candidate.file.version||prior.file.title==version)return false;
        next.push_back(std::move(candidate));
    }
    out=std::move(next);return true;
}
bool valid_store_file(const StoreFile& f,StoreKind kind){
    if(!*kind_token(kind)||!token(f.project)||!token(f.version)||!f.size||f.size>store_archive_cap(kind)||
       !hex(f.sha1,40)||!hex(f.sha512,128)||!ends(f.filename,ext(kind))||f.filename.size()>180)return false;
    const auto prefix="https://cdn.modrinth.com/data/"+f.project+"/versions/"+f.version+"/";
    if(f.url.size()<=prefix.size()||f.url.size()>1024||f.url.compare(0,prefix.size(),prefix)!=0)return false;
    const auto tail=f.url.substr(prefix.size());
    // Strict single CDN path component. Decode percent-escapes solely for
    // validation, never permit encoded separators, controls or dot traversal.
    std::string decoded;
    auto digit=[](char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;};
    for(size_t i=0;i<tail.size();++i){
        unsigned char c=tail[i];
        if(c=='%'){
            if(i+2>=tail.size())return false;
            int a=digit(tail[i+1]),b=digit(tail[i+2]);if(a<0||b<0)return false;
            c=static_cast<unsigned char>((a<<4)|b);i+=2;
        }else if(c<33||c>126)return false;
        if(c<32||c==127||c=='/'||c==92||c=='?'||c=='#'||c=='@'||c=='%')return false;
        decoded.push_back(char(c));
    }
    return !decoded.empty()&&decoded!="."&&decoded!="..";

}
bool parse_store_projects(const std::string& body,StoreKind kind,std::vector<StoreProject>& out){
    if(!*kind_token(kind))return false;
    Json d;if(!d.load(body)||!json_is_object(d.value))return false;
    auto* hits=json_object_get(d.value,"hits");
    if(!json_is_array(hits)||json_array_size(hits)>12)return false;
    std::vector<StoreProject> next;
    for(size_t i=0;i<json_array_size(hits);++i){
        auto* p=json_array_get(hits,i);
        auto id=str(json_object_get(p,"project_id"),32),title=visible(json_object_get(p,"title"));
        if(!token(id)||title.empty()||str(json_object_get(p,"project_type"),32)!=kind_token(kind))return false;
        if(std::any_of(next.begin(),next.end(),[&](const StoreProject& a){return a.id==id;}))return false;
        next.push_back({id,title,visible(json_object_get(p,"description")),visible(json_object_get(p,"author")),visible(json_object_get(p,"slug"))});
    }
    out.swap(next);return true;
}
bool parse_store_file(const std::string& body,const StoreProject& p,StoreKind kind,StoreFile& out,const StoreFilter& filter){
    if(!token(p.id)||!*kind_token(kind)||!valid_store_filter(filter))return false;
    Json d;if(!d.load(body)||!json_is_array(d.value)||json_array_size(d.value)>256)return false;
    // Prefer a stable release; fall back to newest compatible beta/alpha.
    for(unsigned pass=0;pass<2;++pass)for(size_t i=0;i<json_array_size(d.value);++i){
        auto* v=json_array_get(d.value,i);
        if(str(json_object_get(v,"project_id"),32)!=p.id)continue;
        if(pass==0&&str(json_object_get(v,"version_type"),32)!="release")continue;
        auto* games=json_object_get(v,"game_versions");bool matching=false;
        if(!json_is_array(games)||json_array_size(games)>256)continue;
        for(size_t j=0;j<json_array_size(games);++j)if(str(json_array_get(games,j),32)==filter.game)matching=true;
        if(!matching)continue;
        std::vector<std::string> version_loaders;auto* loaders=json_object_get(v,"loaders");
        if(loaders&&(!json_is_array(loaders)||json_array_size(loaders)>32))continue;
        for(size_t j=0;j<json_array_size(loaders);++j){auto l=str(json_array_get(loaders,j),32);if(java_loader(l)&&std::find(version_loaders.begin(),version_loaders.end(),l)==version_loaders.end())version_loaders.push_back(l);}
        if(kind==StoreKind::mod&&version_loaders.empty())continue; // actual Java loader must be known
        if(!filter.loader.empty()&&std::find(version_loaders.begin(),version_loaders.end(),filter.loader)==version_loaders.end())continue;
        const std::string selected=filter.loader.empty()?(version_loaders.empty()?std::string{}:version_loaders.front()):filter.loader;
        std::vector<StoreDependency> dependencies;
        auto* dep=json_object_get(v,"dependencies");
        bool valid_deps=true;
        if(dep){
            if(!json_is_array(dep)||json_array_size(dep)>128)continue;
            for(size_t j=0;j<json_array_size(dep);++j){
                auto* d=json_array_get(dep,j);StoreDependency a;
                a.project=str(json_object_get(d,"project_id"),32);a.version=str(json_object_get(d,"version_id"),32);a.file=str(json_object_get(d,"file_name"),180);
                auto kind=str(json_object_get(d,"dependency_type"),32);
                if(kind=="required")a.kind=StoreDependencyKind::required;
                else if(kind=="optional")a.kind=StoreDependencyKind::optional;
                else if(kind=="incompatible")a.kind=StoreDependencyKind::incompatible;
                else if(kind=="embedded")a.kind=StoreDependencyKind::embedded;
                else {valid_deps=false;break;}
                if((!a.project.empty()&&!token(a.project))||(!a.version.empty()&&!token(a.version))||
                   (a.project.empty()&&a.version.empty()&&a.file.empty())){valid_deps=false;break;}
                dependencies.push_back(std::move(a));
            }
        }
        if(!valid_deps)continue;
        auto* files=json_object_get(v,"files");if(!json_is_array(files)||json_array_size(files)>64)continue;
        for(unsigned primary=0;primary<2;++primary)for(size_t j=0;j<json_array_size(files);++j){
            auto* file=json_array_get(files,j);
            if(!primary&&!json_is_true(json_object_get(file,"primary")))continue;
            StoreFile f;f.project=p.id;f.title=visible(json_object_get(v,"version_number"));f.version=str(json_object_get(v,"id"),32);
            f.filename=visible(json_object_get(file,"filename"));f.url=str(json_object_get(file,"url"),1024);
            auto* hashes=json_object_get(file,"hashes");f.sha1=str(json_object_get(hashes,"sha1"),40);f.sha512=str(json_object_get(hashes,"sha512"),128);
            auto* bytes=json_object_get(file,"size");if(!json_is_integer(bytes)||json_integer_value(bytes)<=0||json_integer_value(bytes)>store_archive_cap(kind))continue;
            f.size=uint32_t(json_integer_value(bytes));
            if(valid_store_file(f,kind)){f.dependencies=dependencies;f.game=filter.game;f.loader=selected;f.loaders=version_loaders;out=std::move(f);return true;}
        }
    }
    return false;
}
namespace {
struct Planner {
    const StoreFilter& filter;StoreDependencyLookup lookup;void* context;
    StoreInstallPlan plan;
    std::vector<std::pair<std::string,std::string>> visiting;
    std::map<std::string,std::string>& pins;
    unsigned expanded=0;bool retry=false;
    StorePlanError visit(StoreFile file,StoreKind kind){
        if(!valid_store_file(file,kind)||file.game!=filter.game||!loader_metadata(file)||
           (kind==StoreKind::mod&&filter.loader.empty())||!supports_loader(file,filter.loader))return StorePlanError::invalid;
        file.loader=filter.loader;
        auto found=std::find_if(plan.required.begin(),plan.required.end(),[&](const StoreFile& f){return f.project==file.project;});
        if(found!=plan.required.end())return found->version==file.version?StorePlanError::none:StorePlanError::conflict;
        for(const auto& active:visiting)if(active.first==file.project)return StorePlanError::cycle;
        if(++expanded>64||visiting.size()>=16||file.dependencies.size()>128||plan.bytes+file.size>512ull*1024*1024)return StorePlanError::budget;
        visiting.emplace_back(file.project,file.version);
        for(const auto& d:file.dependencies)if(d.kind==StoreDependencyKind::required&&!d.project.empty()&&!d.version.empty()){
            auto [pin,inserted]=pins.emplace(d.project,d.version);
            if(!inserted&&pin->second!=d.version)return StorePlanError::conflict;
        }
        for(const auto& dep:file.dependencies){
            if(dep.kind==StoreDependencyKind::optional){if(plan.optional.size()>=512)return StorePlanError::budget;plan.optional.push_back(dep);continue;}
            if(dep.kind==StoreDependencyKind::embedded){if(plan.embedded.size()>=512)return StorePlanError::budget;plan.embedded.push_back(dep);continue;}
            if(dep.kind==StoreDependencyKind::incompatible){if(dep.project.empty()&&dep.version.empty())return StorePlanError::unresolved;if(plan.incompatible.size()>=512)return StorePlanError::budget;plan.incompatible.push_back(dep);continue;}
            if(dep.project.empty()&&dep.version.empty())return StorePlanError::unresolved;
            if((!dep.project.empty()&&!token(dep.project))||(!dep.version.empty()&&!token(dep.version)))return StorePlanError::invalid;
            // Reuse a previously selected compatible version for an unpinned
            // dependency instead of resolving the same project a second time.
            if(!dep.project.empty()){
                auto prior=std::find_if(plan.required.begin(),plan.required.end(),[&](const StoreFile& f){return f.project==dep.project;});
                if(prior!=plan.required.end()){auto pin=pins.find(dep.project);if(pin!=pins.end()&&prior->version!=pin->second){retry=true;return StorePlanError::conflict;}continue;}
                for(auto& active:visiting)if(active.first==dep.project)return StorePlanError::cycle;
            }
            StoreDependency selected=dep;if(!dep.project.empty()){auto pin=pins.find(dep.project);if(pin!=pins.end())selected.version=pin->second;}
            StoreFile child;
            if(!lookup||!lookup(context,selected,filter,child))return StorePlanError::unresolved;
            if((!selected.project.empty()&&selected.project!=child.project)||(!selected.version.empty()&&selected.version!=child.version))return StorePlanError::invalid;
            auto error=visit(child,StoreKind::mod);
            if(error!=StorePlanError::none)return error;
        }
        visiting.pop_back();
        if(plan.bytes+file.size>512ull*1024*1024)return StorePlanError::budget;
        plan.bytes+=file.size;plan.required.push_back(file);
        return StorePlanError::none;
    }
};
}
StorePlanError plan_store_dependencies(const StoreFile& root,const StoreFilter& filter,StoreDependencyLookup lookup,void* context,StoreInstallPlan& out){
    if(!valid_store_filter(filter))return StorePlanError::invalid;
    StoreKind kind;
    if(ends(root.filename,".jar"))kind=StoreKind::mod;
    else if(ends(root.filename,".zip"))kind=StoreKind::resourcepack;
    else if(ends(root.filename,".mrpack"))kind=StoreKind::modpack;
    else return StorePlanError::invalid;
    if(!loader_metadata(root)||root.game!=filter.game)return StorePlanError::invalid;
    std::vector<std::string> candidates;
    if(!filter.loader.empty())candidates.push_back(filter.loader);
    else if(!root.loader.empty()){
        candidates.push_back(root.loader);
        for(auto& l:root.loaders)if(l!=root.loader)candidates.push_back(l);
    }else candidates.push_back({});
    StorePlanError last_error=StorePlanError::unresolved;
    for(auto& loader:candidates){
        StoreFilter effective{filter.game,loader};std::map<std::string,std::string> pins;
        for(unsigned attempt=0;attempt<8;++attempt){
            Planner p{effective,lookup,context,{}, {},pins,0,false};
            auto error=p.visit(root,kind);
            if(error==StorePlanError::none){
                for(const auto& dep:p.plan.incompatible)for(const auto& file:p.plan.required)
                    if((dep.project.empty()||dep.project==file.project)&&(dep.version.empty()||dep.version==file.version))error=StorePlanError::conflict;
            }
            if(error==StorePlanError::none){out=std::move(p.plan);return StorePlanError::none;}
            last_error=error;if(!p.retry)break;
        }
    }
    return last_error;
}
namespace {
bool file_kind(const StoreFile& f,StoreKind& kind){
    if(ends(f.filename,".jar"))kind=StoreKind::mod;
    else if(ends(f.filename,".zip"))kind=StoreKind::resourcepack;
    else if(ends(f.filename,".mrpack"))kind=StoreKind::modpack;
    else return false;
    return valid_store_file(f,kind);
}
bool satisfies(const StoreDependency& dep,const StoreInstalledIdentity& f){
    return (!dep.project.empty()||!dep.version.empty())&&(dep.project.empty()||dep.project==f.project)&&(dep.version.empty()||dep.version==f.version);
}
}
std::string store_destination_name(const StoreFile& file,StoreKind kind){
    return valid_store_file(file,kind)?destination(file,kind):std::string{};
}
StoreUpdateStatus store_update_status(const StoreInstalledIdentity& old,const StoreFile& latest){
    StoreKind kind;
    if(!token(old.project)||!token(old.version)||old.project!=latest.project||!file_kind(latest,kind))return StoreUpdateStatus::invalid;
    return old.version==latest.version?StoreUpdateStatus::current:StoreUpdateStatus::available;
}
bool validate_store_plan(const StoreInstallPlan& p,const std::vector<StoreInstalledIdentity>& existing,bool allow_update){
    if(p.required.empty()||p.required.size()>64||p.optional.size()>512||p.incompatible.size()>512||p.embedded.size()>512||existing.size()>256)return false;
    uint64_t bytes=0;std::vector<StoreInstalledIdentity> accepted;
    const auto& root=p.required.back();
    std::vector<StoreInstalledIdentity> active;
    for(auto& old:existing){
        if(!token(old.project)||!token(old.version))return false;
        if(!old.enabled)continue; // installed cache, not active dependency
        const auto candidate=std::find_if(p.required.begin(),p.required.end(),[&](const StoreFile& f){return f.project==old.project;});
        // A confirmed update replaces active old versions. A simple install
        // must never silently select another version alongside an active one.
        if(candidate!=p.required.end()&&candidate->version!=old.version){if(!allow_update)return false;continue;}
        if(std::any_of(active.begin(),active.end(),[&](const StoreInstalledIdentity& f){return f.project==old.project&&f.version!=old.version;}))return false;
        active.push_back(old);
    }
    for(const auto& file:p.required){
        StoreKind kind;if(!file_kind(file,kind)||!valid_store_filter({file.game,file.loader})||!loader_metadata(file)||file.game!=root.game||file.loader!=root.loader||
            (kind==StoreKind::mod&&root.loader.empty())||file.dependencies.size()>128||bytes+file.size>512ull*1024*1024)return false;
        for(auto& prev:accepted)if(prev.project==file.project)return false;
        for(auto& dep:file.dependencies){
            if((!dep.project.empty()&&!token(dep.project))||(!dep.version.empty()&&!token(dep.version)))return false;
            if(dep.kind==StoreDependencyKind::required){
                bool found=false;for(auto& prev:accepted)found|=satisfies(dep,prev);
                if(!found)return false;
            }
            if(dep.kind==StoreDependencyKind::incompatible&&dep.project.empty()&&dep.version.empty())return false;
        }
        bytes+=file.size;accepted.push_back({file.project,file.version,true});
    }
    if(bytes!=p.bytes)return false;
    for(const auto& file:p.required)for(const auto& dep:file.dependencies)if(dep.kind==StoreDependencyKind::incompatible){
        for(const auto& a:accepted)if(satisfies(dep,a))return false;
        for(const auto& a:active)if(satisfies(dep,a))return false;
    }
    return true;
}
StorePlanError validate_store_reverse_dependencies(const StoreInstallPlan& plan,const std::vector<StoreInstalledManifest>& manifests,bool allow_update){
    if(manifests.size()>256)return StorePlanError::budget;
    std::vector<StoreInstalledIdentity> prior;for(auto& row:manifests)prior.push_back(row.identity);
    if(!validate_store_plan(plan,prior,allow_update))return StorePlanError::conflict;
    std::vector<StoreInstalledIdentity> before,after,newly_active;bool replacement=false;
    for(auto& row:prior)if(row.enabled){before.push_back(row);auto candidate=std::find_if(plan.required.begin(),plan.required.end(),[&](const StoreFile& f){return f.project==row.project;});
        if(candidate==plan.required.end())after.push_back(row);else if(candidate->version!=row.version)replacement=true;}
    for(auto& file:plan.required){StoreInstalledIdentity row{file.project,file.version,true};after.push_back(row);if(!std::any_of(before.begin(),before.end(),[&](const StoreInstalledIdentity& a){return a.project==row.project&&a.version==row.version;}))newly_active.push_back(row);}
    auto matches=[&](const StoreDependency& dep,const std::vector<StoreInstalledIdentity>& set){return std::any_of(set.begin(),set.end(),[&](const StoreInstalledIdentity& row){return satisfies(dep,row);});};
    for(auto& manifest:manifests){const auto& owner=manifest.identity;if(!owner.enabled)continue;
        if(std::any_of(plan.required.begin(),plan.required.end(),[&](const StoreFile& f){return f.project==owner.project;}))continue; // updated owner metadata in plan already checked
        if(!manifest.metadata_known){if(replacement)return StorePlanError::unresolved;continue;}
        if(manifest.dependencies.size()>128)return StorePlanError::budget;
        for(auto& dep:manifest.dependencies){
            if((!dep.project.empty()&&!token(dep.project))||(!dep.version.empty()&&!token(dep.version)))return StorePlanError::invalid;
            if(dep.kind==StoreDependencyKind::required){
                // A previously fulfilled pinned version must not disappear.
                // Unknown file-only reverse constraints cannot be assured on a replacement.
                if(dep.project.empty()&&dep.version.empty()){if(replacement)return StorePlanError::unresolved;continue;}
                bool previous=matches(dep,before),now=matches(dep,after);
                bool touched=!dep.project.empty()&&std::any_of(plan.required.begin(),plan.required.end(),[&](const StoreFile& f){return f.project==dep.project;});
                if(!now&&(previous||touched))return StorePlanError::conflict;
            }else if(dep.kind==StoreDependencyKind::incompatible){
                if(dep.project.empty()&&dep.version.empty()){if(replacement)return StorePlanError::unresolved;continue;}
                if(matches(dep,newly_active))return StorePlanError::conflict;
            }
        }
    }
    return StorePlanError::none;
}

#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
namespace {
struct Buffer {std::string text;ResourceProgress* p;};
size_t accept(char* data,size_t n,size_t count,void* context){
    auto& b=*static_cast<Buffer*>(context);
    if(!n||count>SIZE_MAX/n||b.p->cancel.load())return 0;
    const size_t bytes=n*count;if(bytes>metadata_cap-b.text.size())return 0;
    b.text.append(data,bytes);return bytes;
}
int progress(void* ctx,curl_off_t,curl_off_t,curl_off_t,curl_off_t){return static_cast<ResourceProgress*>(ctx)->cancel.load()?1:0;}
bool get(const std::string& url,const char* ca,ResourceProgress& p,std::string& body){
    if(!verify_reviewed_ca_bundle(ca)){p.error.store(ResourceError::trust);return false;}
    CURL* c=curl_easy_init();if(!c){p.error.store(ResourceError::network);return false;}
    Buffer b{{},&p};bool ok=true;
#define OPT(key,value) if(ok)ok=curl_easy_setopt(c,key,value)==CURLE_OK
    OPT(CURLOPT_URL,url.c_str());OPT(CURLOPT_PROTOCOLS_STR,"https");
    OPT(CURLOPT_PROXY,"");OPT(CURLOPT_FOLLOWLOCATION,0L);
    OPT(CURLOPT_SSL_VERIFYPEER,1L);OPT(CURLOPT_SSL_VERIFYHOST,2L);OPT(CURLOPT_SSLVERSION,CURL_SSLVERSION_TLSv1_2);
    OPT(CURLOPT_CAINFO,ca);OPT(CURLOPT_NOSIGNAL,1L);OPT(CURLOPT_CONNECTTIMEOUT_MS,15000L);OPT(CURLOPT_TIMEOUT_MS,30000L);
    OPT(CURLOPT_USERAGENT,"affemitwaffe091/VoxelLink3DS (github.com/affemitwaffe091/VoxelLink3DS)");
    OPT(CURLOPT_WRITEFUNCTION,accept);OPT(CURLOPT_WRITEDATA,&b);
    OPT(CURLOPT_NOPROGRESS,0L);OPT(CURLOPT_XFERINFOFUNCTION,progress);OPT(CURLOPT_XFERINFODATA,&p);
#undef OPT
    long code=0;ok=ok&&curl_easy_perform(c)==CURLE_OK&&curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&code)==CURLE_OK&&code==200;
    curl_easy_cleanup(c);if(!ok){p.error.store(ResourceError::network);return false;}
    body.swap(b.text);return true;
}
}
bool browse_store(StoreKind k,const char* ca,ResourceProgress& p,std::vector<StoreProject>& out,const std::string& query,unsigned offset,const StoreFilter& filter){
    if(!*kind_token(k)||query.size()>50||offset>1200||offset%12||!valid_store_filter(filter))return false;
    std::string url=std::string("https://api.modrinth.com/v2/search?limit=12&index=downloads&facets=%5B%5B%22versions%3A")+filter.game+"%22%5D%2C%5B%22project_type%3A"+kind_token(k)+"%22%5D";
    if(!filter.loader.empty())url+="%2C%5B%22categories%3A"+filter.loader+"%22%5D";
    url+="%5D";
    url+="&offset="+std::to_string(offset);
    if(!query.empty()){
        url+="&query=";
        constexpr char hex[]="0123456789ABCDEF";
        for(unsigned char c:query){
            if(c<32||c>126)return false;
            url+='%';url+=hex[c>>4];url+=hex[c&15];
        }
        const auto sort=url.find("index=downloads");url.replace(sort,15,"index=relevance");
    }
    std::string body;return get(url,ca,p,body)&&parse_store_projects(body,k,out);
}
bool resolve_store_file(const StoreProject& project,StoreKind k,const char* ca,ResourceProgress& p,StoreFile& out,const StoreFilter& filter){
    if(!token(project.id)||!valid_store_filter(filter))return false;
    std::string url="https://api.modrinth.com/v2/project/"+project.id+"/version?game_versions=%5B%22"+filter.game+"%22%5D&include_changelog=false";
    if(!filter.loader.empty())url+="&loaders=%5B%22"+filter.loader+"%22%5D";
    std::string body;return get(url,ca,p,body)&&parse_store_file(body,project,k,out,filter);
}
bool refresh_fabric_api_catalog(ResourceProgress& p,const char* ca,std::string_view game,std::vector<FabricApiVersion>& out){
    const StoreFilter filter{std::string(game),"fabric"};
    if(!valid_store_filter(filter)){p.error=ResourceError::integrity;return false;}
    const auto url=std::string("https://api.modrinth.com/v2/project/")+fabric_api_project+"/version?game_versions=%5B%22"+filter.game+"%22%5D&loaders=%5B%22fabric%22%5D&include_changelog=false";
    std::string body;
    if(!get(url,ca,p,body)||p.cancel.load())return false;
    if(!parse_fabric_api_catalog(body,game,out)){p.error=ResourceError::integrity;return false;}
    return true;
}
bool lookup_store_dependency(void* context,const StoreDependency& dep,const StoreFilter& filter,StoreFile& out){
    auto* ctx=static_cast<StoreLookupContext*>(context);
    if(!ctx||!ctx->ca||!ctx->progress||!valid_store_filter(filter)||ctx->progress->cancel.load())return false;
    if(!dep.version.empty()){
        if(!token(dep.version))return false;
        std::string body;
        if(!get("https://api.modrinth.com/v2/version/"+dep.version,ctx->ca,*ctx->progress,body))return false;
        Json parsed;if(!parsed.load(body)||!json_is_object(parsed.value))return false;
        auto project=str(json_object_get(parsed.value,"project_id"),32);
        if(!token(project)||(!dep.project.empty()&&dep.project!=project))return false;
        return parse_store_file("["+body+"]",{project,"","","",""},StoreKind::mod,out,filter)&&out.version==dep.version;
    }
    if(!token(dep.project))return false;
    return resolve_store_file({dep.project,"","","",""},StoreKind::mod,ctx->ca,*ctx->progress,out,filter);
}
void download_store_plan(const StoreInstallPlan& plan,const char* ca,const char* root,ResourceProgress& progress){
    if(!validate_store_plan(plan)){progress.error.store(ResourceError::integrity);progress.state.store(ResourceState::failed);return;}
    std::vector<std::string> names;names.reserve(plan.required.size());
    for(const auto& file:plan.required){StoreKind kind;if(!file_kind(file,kind)){progress.error.store(ResourceError::integrity);progress.state.store(ResourceState::failed);return;}names.push_back(destination(file,kind));}
    std::vector<ResourceArtifact> artifacts;artifacts.reserve(plan.required.size());
    for(size_t i=0;i<plan.required.size();++i){
        const auto& file=plan.required[i];artifacts.push_back({names[i].c_str(),file.url.c_str(),file.sha1.c_str(),file.size,file.sha512.c_str()});
    }
    // All files independently verified. Dependency bytes are retained locally
    // as immutable library data; never launch or load Java code from them.
    if(!download_verified_artifacts_stage(progress,ca,root,artifacts.data(),artifacts.size(),false))return;
    for(auto& file:plan.required){StoreKind kind;if(progress.cancel.load()||!file_kind(file,kind)||!record_store_receipt(root,file,kind)){progress.error.store(ResourceError::existing_invalid);progress.state.store(progress.cancel.load()?ResourceState::cancelled:ResourceState::failed);return;}}
    progress.state.store(ResourceState::complete);
}
void download_store_file(const StoreFile& f,StoreKind k,const char* ca,const char* root,ResourceProgress& p){
    if(!valid_store_file(f,k)){p.error.store(ResourceError::integrity);p.state.store(ResourceState::failed);return;}
    const auto name=destination(f,k);
    ResourceArtifact a{name.c_str(),f.url.c_str(),f.sha1.c_str(),f.size,f.sha512.c_str()};
    if(!download_verified_artifacts_stage(p,ca,root,&a,1,false))return;
    if(p.cancel.load()||!record_store_receipt(root,f,k)){p.error.store(ResourceError::existing_invalid);p.state.store(p.cancel.load()?ResourceState::cancelled:ResourceState::failed);return;}
    p.state.store(ResourceState::complete);
}
#endif
}
