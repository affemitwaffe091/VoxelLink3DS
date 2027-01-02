#include "obsolete_native_catalogs.hpp"
#include "catalog_retention.hpp"
#include "native_version_assets.hpp"
#include "texture_override.hpp"
#include <fstream>
#include <sstream>
#include <vector>
#include <set>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
namespace mc { namespace {
bool inspect_file(const std::string& path,struct stat& s){
#ifdef __3DS__
    return stat(path.c_str(),&s)==0;
#else
    return lstat(path.c_str(),&s)==0;
#endif
}
bool directory(const std::string& path){struct stat s{};return inspect_file(path,s)&&S_ISDIR(s.st_mode);}
bool regular_size(const std::string& path,uint64_t& size){struct stat s{};if(!inspect_file(path,s)||!S_ISREG(s.st_mode)||s.st_size<=0||uint64_t(s.st_size)>16*1024*1024)return false;size=uint64_t(s.st_size);return true;}
bool hex64(const std::string& s){if(s.size()!=64)return false;for(char c:s)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;return true;}
std::set<std::string> expected(unsigned rev){
    std::set<std::string> names={"anvil-repair-local.vra","brew-furnace-rules-local.vfm","enchant-rules-local.vet","full-vanilla-native.vft","grid-craft-expanded-local.vcp","item-icons-native.vii","m8-fluid-slabs.vfl","mining-local.vmi","official-state-emission-779.vle","player-transfer-local.vit","potion-hashes-local.vph","reviewed-local.vcs","smithing-rules-local.vsm","stack-limits-local.vsl","table-craft-remainders-local.vct","tool-mining-local.vmt","vanilla-779-types.vrs","vanilla-779-v2.vbt","vanilla-779.vfl","vanilla-779.vse"};
    if(rev>=2)names.insert({"m8-actor-skins-779.vae","m8-flow-779.vff","m8-fluid-779.vfa","m8-vanilla-779.vtk","recipe-catalog-local.vrc"});
    if(rev>=3)names.insert("native-pack-map.vnp");
    if(rev>=4)names.insert({"m8-banner-world-779.vbd","m8-banner-world-779.vbp","m8-sign-779.vsg","native-block-animations.vba"});
    if(rev>=5)names.insert("native-material-coverage.tsv");
    if(rev>=6)names.insert("native-item-coverage.tsv");
    if(rev>=7)names.insert({"collision-full.vcs","tool-mining-full.vmt"});
    if(rev>=9)names.insert("tool-mining-dynamic.vmt");
    if(rev>=10)names.insert("native-weighted-variants.vww");
    if(rev>=11)names.insert("native-dynamic-item-icons.vif");
    if(rev>=12)names.insert("native-bitmap-font.vgf");
    if(rev>=13)names.insert("native-gui-sprites.vgu");
    if(rev>=14)names.insert("native-armor-trims.vtr");
    if(rev>=15)names.insert("native-world-actor-art.vpa");
    if(rev>=16)names.insert("native-particle-sprites.vpt");
    if(rev>=17)names.insert({"native-map-art.vma","native-item-styles.vit","native-sky-art.vsk"});
    return names;
}
struct Catalog{std::string path;std::vector<std::string> names;uint64_t bytes=0;};
bool validate_historical(const std::string& root,unsigned rev,bool hashes,Catalog& out){
    auto path=root+"/native-assets-779-v"+std::to_string(rev);
    if(!directory(path))return false;
    uint64_t receipt_size=0;
    if(!regular_size(path+"/receipt.txt",receipt_size)||receipt_size>8192)return false;
    std::ifstream in(path+"/receipt.txt");std::string header,summary;
    if(!std::getline(in,header)||header!="VNA"+std::to_string(rev)+" 779"||!std::getline(in,summary)||summary.empty()||summary.size()>512)return false;
    for(char c:summary)if((c<'0'||c>'9')&&c!=' ')return false;
    auto names=expected(rev);std::set<std::string> seen;
    Catalog next;next.path=path;next.bytes=receipt_size;
    std::string name,digest;uint64_t count,size;
    while(in>>name){
        if(name=="END")break;
        // VNA6 gained the exact all-state mining table before VNA7.
        if(rev==6&&name=="tool-mining-full.vmt")names.insert(name);
        if(!names.count(name)||!seen.insert(name).second||!(in>>count>>digest)||!hex64(digest)||!regular_size(path+"/"+name,size)||size!=count)return false;
        if(hashes){std::ifstream data(path+"/"+name,std::ios::binary);std::string actual;if(!data||!hash_vft_stream(data,actual)||actual!=digest)return false;}
        next.names.push_back(name);next.bytes+=size;
    }
    if(name!="END"||in>>name||seen!=names)return false;
    // Reject even additional unknown files or nested directories. No traversal.
    DIR* d=opendir(path.c_str());if(!d)return false;bool ok=true;unsigned found=0;
    while(auto* e=readdir(d)){std::string n=e->d_name;if(n=="."||n=="..")continue;
        if(++found>names.size()+1||(n!="receipt.txt"&&!names.count(n))){ok=false;break;}}
    closedir(d);if(!ok||found!=names.size()+1)return false;
    out=std::move(next);return true;
}
unsigned current_revision(const std::string& root){
    const auto current=native_version_asset_root(root,779),prefix=root+"/native-assets-779-v";
    if(current.compare(0,prefix.size(),prefix)||current.size()<=prefix.size()||current.size()>prefix.size()+2)return 0;
    unsigned n=0;for(size_t i=prefix.size();i<current.size();++i){char c=current[i];if(c<'0'||c>'9')return 0;n=n*10+unsigned(c-'0');}
    return n&&n<=32?n:0;
}
}}
namespace mc {
bool protected_catalog(const Catalog& candidate,const std::set<std::string>& receipts){
    if(receipts.empty())return false;
    std::ifstream in(candidate.path+"/receipt.txt",std::ios::binary);std::string hash;
    return !in||!hash_vft_stream(in,hash)||receipts.count(hash)!=0;
}
ObsoleteNativeCatalogs inspect_obsolete_native_catalogs(const std::string& root,const std::vector<std::string>& projection_parents,bool scope_known){
    ObsoleteNativeCatalogs result;const unsigned current=current_revision(root);if(current<=1)return result;
    // A catalogue candidate is reported by exact names/receipt lengths only;
    // full byte hashing is repeated in explicit cleanup.
    std::set<std::string> protected_receipts;
    const bool protection_known=scope_known&&collect_layer_base_receipts(projection_parents,protected_receipts);
    for(unsigned rev=1;rev<current&&rev<=17;++rev){Catalog candidate;if(validate_historical(root,rev,false,candidate)){
        if(!protection_known||protected_catalog(candidate,protected_receipts)){++result.protected_count;result.protected_bytes+=candidate.bytes;}
        else{++result.count;result.bytes+=candidate.bytes;}
    }}
    return result;
}
bool clear_obsolete_native_catalogs(const std::string& root,bool confirmed,ObsoleteNativeCatalogs& removed,const std::vector<std::string>& projection_parents){
    removed={};if(!confirmed)return false;
    NativeVersionReport report;if(!validate_native_version(root,779,report))return false;
    const unsigned current=current_revision(root);if(current<=1)return false;
    std::set<std::string> protected_receipts;
    if(!collect_layer_base_receipts(projection_parents,protected_receipts))return false;
    bool ok=true;
    for(unsigned rev=1;rev<current&&rev<=17;++rev){
        Catalog candidate;if(!validate_historical(root,rev,false,candidate))continue;
        if(protected_catalog(candidate,protected_receipts)){++removed.protected_count;removed.protected_bytes+=candidate.bytes;continue;}
        if(!validate_historical(root,rev,true,candidate)){ok=false;continue;}
        // Rename the validated exact path out of the active catalogue namespace
        // before removing known generated files. No wildcard or recursive delete.
        const auto retired=candidate.path+".purge";struct stat st{};
        if(inspect_file(retired,st)||rename(candidate.path.c_str(),retired.c_str())!=0){ok=false;continue;}
        bool clean=true;for(const auto& name:candidate.names)if(unlink((retired+"/"+name).c_str())!=0){clean=false;break;}
        if(clean)clean=unlink((retired+"/receipt.txt").c_str())==0&&rmdir(retired.c_str())==0;
        if(clean){++removed.count;removed.bytes+=candidate.bytes;}else ok=false;
    }
    return ok;
}
}
