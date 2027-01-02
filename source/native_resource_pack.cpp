#include "native_resource_pack.hpp"
#include "mod_texture.hpp"
#include <minizip/unzip.h>
#include <algorithm>
#include <map>
#include <set>
#include <vector>
#include <cstring>
#include <sys/stat.h>
#include <sstream>
namespace mc {
namespace {
struct Mapping {uint32_t id;const char* path;};
constexpr Mapping mappings[]={
#include "vanilla_tile_map.inc"
};
struct IconMapping {uint32_t item;const char* path;uint8_t kind;};
constexpr IconMapping icon_mappings[]={
#include "vanilla_icon_map.inc"
};
static_assert(sizeof(mappings)/sizeof(mappings[0])<=native_texture_override_cap);
struct Zip {unzFile f=nullptr;~Zip(){if(f)unzClose(f);}};
struct Member {unz64_file_pos pos{};uint64_t size=0;};
bool suffix(const std::string& s,const char* e){size_t n=std::strlen(e);return s.size()>=n&&s.compare(s.size()-n,n,e)==0;}
bool safe_name(const std::string& s){
    if(s.empty()||s.size()>240||s[0]=='/'||s.find('\\')!=s.npos)return false;
    size_t off=0;
    while(off<s.size()){
        auto end=s.find('/',off);auto p=s.substr(off,end==s.npos?s.size()-off:end-off);
        if(p.empty()||p=="."||p==".."||!std::all_of(p.begin(),p.end(),[](unsigned char c){return c>=32&&c<=126&&c!=':';}))return false;
        if(end==s.npos)break;
        off=end+1;
    }return true;
}
bool file_ok(const std::string& path){
    struct stat s{};
#ifdef __3DS__
    int rc=stat(path.c_str(),&s);
#else
    int rc=lstat(path.c_str(),&s);
#endif
    return rc==0&&S_ISREG(s.st_mode)&&s.st_size>=22&&uint64_t(s.st_size)<=64u*1024u*1024u;
}
unsigned alpha(const ModTexturePixels& a){
    unsigned v=0;for(size_t i=3;i<a.size();i+=4){if(a[i]!=0&&a[i]!=255)return 2;if(!a[i])v=1;}return v;
}
bool decode(unzFile f,const Member& m,ModTexturePixels& out){
    if(!m.size||m.size>pack_png_max_bytes||unzGoToFilePos64(f,&m.pos)!=UNZ_OK||unzOpenCurrentFile(f)!=UNZ_OK)return false;
    std::vector<uint8_t> data(size_t(m.size));size_t off=0;bool ok=true;
    while(off<data.size()){
        int n=unzReadCurrentFile(f,data.data()+off,unsigned(std::min<size_t>(8192,data.size()-off)));
        if(n<=0||size_t(n)>data.size()-off){ok=false;break;}off+=size_t(n);
    }
    uint8_t extra=0;if(ok&&unzReadCurrentFile(f,&extra,1)!=0)ok=false;
    if(unzCloseCurrentFile(f)!=UNZ_OK)ok=false;
    return ok&&off==data.size()&&decode_pack_png16(data.data(),data.size(),out);
}
}
bool load_native_pack_catalog(std::istream& in,NativePackCatalog& out){
    std::string text;char buffer[1024];
    while(in.read(buffer,sizeof buffer)||in.gcount()){
        if(size_t(in.gcount())>256*1024-text.size())return false;
        text.append(buffer,size_t(in.gcount()));
    }
    if(!in.eof()||in.bad())return false;
    std::istringstream s(text);
    NativePackCatalog next;std::string magic;unsigned protocol,nt,ni;
    auto hash_ok=[](const std::string& hash){if(hash.size()!=64)return false;for(char c:hash)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;return true;};
    if(!(s>>magic>>protocol>>next.base_sha256>>next.tile_count>>nt>>ni)||magic!="VNP1"||protocol!=779||
       !hash_ok(next.base_sha256)||!next.tile_count||next.tile_count>3136||nt>=next.tile_count||ni>8192)return false;
    auto path_ok=[](const std::string& path){return path.rfind("assets/",0)==0&&path.find("/textures/")!=path.npos&&suffix(path,".png")&&safe_name(path);};
    for(unsigned i=0;i<nt;++i){
        NativePackTile a;char tag;
        if(!(s>>tag>>a.id>>a.path)||tag!='T'||!a.id||a.id>=next.tile_count||(i&&a.id<=next.tiles.back().id)||!path_ok(a.path))return false;
        next.tiles.push_back(std::move(a));
    }
    for(unsigned i=0;i<ni;++i){
        NativePackIcon a;char tag;unsigned k;
        if(!(s>>tag>>a.item>>k>>a.path)||tag!='I'||!a.item||a.item>0x7fffffffu||(i&&a.item<=next.icons.back().item)||(k!=1&&k!=2)||!path_ok(a.path))return false;
        a.kind=uint8_t(k);next.icons.push_back(std::move(a));
    }
    std::string extra;if(!(s>>magic)||magic!="END"||s>>extra)return false;
    out=std::move(next);return true;
}
bool build_native_pack_patch(const std::string& path,std::istream& base,TextureOverridePatch& out,NativePackReport& report,bool include_unchanged,ItemIconOverlay* icons,const std::set<std::string>* extra,const NativePackCatalog* generated){
    std::string hash;if(!hash_vft_stream(base,hash)||hash!=(generated?generated->base_sha256:native_pack_base_sha256)||!file_ok(path))return false;
    base.seekg(0,std::ios::end);auto end=base.tellg();
    const uint32_t tile_count=generated?generated->tile_count:2619;
    if(!tile_count||tile_count>3136)return false;
    if(generated){
        uint8_t header[20]{};base.clear();base.seekg(0);
        if(!base.read(reinterpret_cast<char*>(header),sizeof header)||std::memcmp(header,"VFT4",4))return false;
        uint32_t count=0;for(unsigned i=0;i<4;++i)count|=uint32_t(header[16+i])<<(8*i);
        if(count!=tile_count)return false;
    }
    std::vector<NativePackTile> local_tiles;
    std::vector<NativePackIcon> local_icons;
    if(!generated){
        for(const auto& m:mappings)local_tiles.push_back({m.id,m.path});
        if(icons)for(const auto& m:icon_mappings)local_icons.push_back({m.item,m.kind,m.path});
    }
    const auto& tile_map=generated?generated->tiles:local_tiles;
    const auto& icon_map=generated?generated->icons:local_icons;
    if(tile_map.size()>=tile_count||icon_map.size()>8192)return false;
    if(end<std::streamoff(tile_count)*1024)return false;
    const auto offset=end-std::streamoff(tile_count)*1024;
    Zip z;z.f=unzOpen64(path.c_str());if(!z.f)return false;
    unz_global_info64 g{};
    if(unzGetGlobalInfo64(z.f,&g)!=UNZ_OK||!g.number_entry||g.number_entry>16384||unzGoToFirstFile(z.f)!=UNZ_OK)return false;
    std::map<std::string,Member,std::less<>> entries;
    std::set<std::string,std::less<>> mapped;
    for(const auto& m:tile_map)mapped.emplace(m.path);
    if(icons)for(const auto& m:icon_map)mapped.emplace(m.path);
    NativePackReport next_report;
    bool metadata=false;
    for(size_t i=0;i<g.number_entry;++i){
        unz_file_info64 info{};char name[256]{};
        if(unzGetCurrentFileInfo64(z.f,&info,name,sizeof name,nullptr,0,nullptr,0)!=UNZ_OK||info.size_filename>=sizeof name||
            std::strlen(name)!=info.size_filename||!safe_name(name))return false;
        std::string n(name);
        if(n=="pack.mcmeta")metadata=true;
        const bool interesting=mapped.count(n)||(suffix(n,".png.mcmeta")&&mapped.count(n.substr(0,n.size()-7)));
        if(interesting){
            if(entries.count(n))return false;
            if((info.flag&1)||((info.external_fa>>16)&0170000)==0120000||(info.compression_method!=0&&info.compression_method!=8))return false;
            Member m;if(unzGetFilePos64(z.f,&m.pos)!=UNZ_OK)return false;m.size=info.uncompressed_size;
            entries.emplace(n,m);
        }else if(n.back()!='/'&&n!="pack.mcmeta"&&n!="pack.png"&&(!extra||!extra->count(n)))++next_report.other;
        if(i+1<g.number_entry&&unzGoToNextFile(z.f)!=UNZ_OK)return false;
    }
    if(!metadata)return false;
    TextureOverridePatch next;next.catalog_tiles=tile_count;next.tiles.reserve(std::min<size_t>(entries.size(),native_texture_override_cap));
    for(const auto& m:tile_map){
        auto it=entries.find(m.path);if(it==entries.end())continue;
        if(entries.count(std::string(m.path)+".mcmeta")){++next_report.unsupported;continue;}
        TextureTilePatch p;p.id=m.id;
        base.clear();base.seekg(offset+std::streamoff(m.id)*1024);
        if(!base.read(reinterpret_cast<char*>(p.before.data()),p.before.size()))return false;
        if(!decode(z.f,it->second,p.after)||alpha(p.before)!=alpha(p.after)){++next_report.unsupported;continue;}
        if(p.before==p.after){++next_report.unchanged;if(!include_unchanged)continue;}
        if(p.before!=p.after)++next_report.replaced;
        if(next.tiles.size()>=native_texture_override_cap)return false;
        next.tiles.push_back(std::move(p));
    }
    ItemIconOverlay next_icons;
    if(icons)for(const auto& m:icon_map){
        auto it=entries.find(m.path);if(it==entries.end())continue;
        ItemIconReplacement icon;icon.kind=ItemIconKind(m.kind);
        if(entries.count(std::string(m.path)+".mcmeta")||!decode(z.f,it->second,icon.pixels)){++next_report.unsupported;continue;}
        next_icons.emplace(m.item,std::move(icon));
    }
    if(next.tiles.empty()&&next_icons.empty()&&!include_unchanged)return false;
    if(icons)*icons=std::move(next_icons);
    out=std::move(next);report=next_report;return true;
}
}
