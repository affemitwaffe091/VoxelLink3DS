#include "native_version_assets.hpp"
#include "managed_asset_set.hpp"
#include "texture_override.hpp"
#include "native_resource_pack.hpp"
#include "native_sign_projection.hpp"
#include "native_banner_projection.hpp"
#include "bitmap_font_catalog.hpp"
#include "gui_sprite_catalog.hpp"
#include "armor_trim_visuals.hpp"
#include "world_actor_art.hpp"
#include "particle_sprite_catalog.hpp"
#include "map_art_catalog.hpp"
#include "item_style_catalog.hpp"
#include "sky_art_catalog.hpp"
#include <zlib.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <set>
#include <map>
#include <algorithm>
#include <streambuf>
#include <cstring>
namespace mc {
namespace {
struct FactTable {const char* name;uint32_t bytes;const char* sha256;const uint8_t* compressed;size_t length;};
#include "vanilla_facts_779.inc"
constexpr unsigned facts_count=sizeof(fact_tables)/sizeof(fact_tables[0]);
constexpr size_t max_output=16*1024*1024;
struct AssetMemoryBuf:std::streambuf{
 explicit AssetMemoryBuf(std::vector<uint8_t>& v){auto* p=reinterpret_cast<char*>(v.data());setg(p,p,p+v.size());}
 pos_type seekoff(off_type n,std::ios_base::seekdir dir,std::ios_base::openmode mode)override{if(!(mode&std::ios::in))return pos_type(off_type(-1));off_type size=egptr()-eback(),base=dir==std::ios::beg?0:dir==std::ios::cur?gptr()-eback():dir==std::ios::end?size:-1;if(base<0||n< -base||n>size-base)return pos_type(off_type(-1));setg(eback(),eback()+base+n,egptr());return pos_type(base+n);}
 pos_type seekpos(pos_type p,std::ios_base::openmode mode)override{return seekoff(off_type(p),std::ios::beg,mode);}
};
constexpr const char* generated_names[]={"full-vanilla-native.vft","item-icons-native.vii","native-dynamic-item-icons.vif","native-bitmap-font.vgf","native-gui-sprites.vgu","native-armor-trims.vtr","native-world-actor-art.vpa","native-particle-sprites.vpt","native-map-art.vma","native-item-styles.vit","native-sky-art.vsk","m8-actor-skins-779.vae","m8-fluid-779.vfa","m8-flow-779.vff","m8-vanilla-779.vtk","native-pack-map.vnp","native-block-animations.vba","native-weighted-variants.vww","m8-sign-779.vsg","m8-banner-world-779.vbp","m8-banner-world-779.vbd","native-material-coverage.tsv","native-item-coverage.tsv"};
constexpr unsigned generate_count=sizeof(generated_names)/sizeof(generated_names[0]);
bool generated_name(const std::string& name){
    for(auto* n:generated_names)if(name==n)return true;
    return false;
}
bool is_cancelled(const std::atomic<bool>* cancel){return cancel&&cancel->load(std::memory_order_relaxed);}
bool file_digest(const std::string& path,std::string& digest,uint64_t& bytes,const std::atomic<bool>* cancel=nullptr){
    if(is_cancelled(cancel))return false;
    struct stat s{};
#ifdef __3DS__
    if(stat(path.c_str(),&s)!=0)return false;
#else
    if(lstat(path.c_str(),&s)!=0)return false;
#endif
    if(!S_ISREG(s.st_mode)||s.st_size<=0||uint64_t(s.st_size)>max_output)return false;
    std::ifstream in(path,std::ios::binary);
    if(!in||!hash_vft_stream(in,digest,cancel))return false;
    bytes=uint64_t(s.st_size);return true;
}
bool absent(const std::string& path){
    struct stat s{};
#ifdef __3DS__
    return stat(path.c_str(),&s)!=0&&errno==ENOENT;
#else
    return lstat(path.c_str(),&s)!=0&&errno==ENOENT;
#endif
}
bool directory(const std::string& path){
    struct stat s{};
#ifdef __3DS__
    return stat(path.c_str(),&s)==0&&S_ISDIR(s.st_mode);
#else
    return lstat(path.c_str(),&s)==0&&S_ISDIR(s.st_mode);
#endif
}
bool write_new(const std::string& path,const uint8_t* data,size_t n){
    if(!n||n>max_output||!data)return false;
    int fd=open(path.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return false;
    FILE* file=fdopen(fd,"wb");if(!file){close(fd);unlink(path.c_str());return false;}
    bool ok=std::fwrite(data,1,n,file)==n&&std::fflush(file)==0;
    if(std::fclose(file)!=0)ok=false;
    if(!ok)unlink(path.c_str());
    return ok;
}
bool hex(const std::string& s){
    if(s.size()!=64)return false;
    for(char c:s)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
    return true;
}
bool parse_report(std::istream& r,NativeVersionReport& report,unsigned generation){
    std::string magic;unsigned protocol;
    if(!(r>>magic>>protocol)||magic!=("VNA"+std::to_string(generation))||protocol!=779)return false;
    auto& m=report.materials;auto& i=report.icons;auto& a=report.actors;
    if(!(r>>m.bound>>m.air>>m.unsupported>>m.weighted_representative>>m.multipart>>m.material_count>>m.tile_count>>
         i.flat>>i.swatch>>i.unsupported>>i.unique_images>>i.composed>>i.model_proxy>>i.idle_variant>>i.pack_mapped>>m.animated_first_frame_tiles>>m.animated_runtime_tiles>>m.sheet_resampled_states>>m.dynamic_approximate_states>>m.invisible_model_states>>a.actors>>a.armor>>a.tiles)||uint64_t(m.bound)+m.air+m.unsupported!=37840||
         uint64_t(i.flat)+i.swatch+i.unsupported!=1686||!m.bound||!i.flat||!m.material_count||m.material_count>65535||
         !m.tile_count||m.tile_count>3136||m.weighted_representative>m.bound||m.multipart>m.bound||
         i.unique_images>i.flat+i.swatch||uint64_t(i.pack_mapped)+i.composed+i.model_proxy!=uint64_t(i.flat)+i.swatch||i.idle_variant>i.composed+i.model_proxy||!a.actors||a.actors>(generation>=11?192u:64u)||a.armor>32||!a.tiles||a.tiles>3136||m.animated_first_frame_tiles>m.tile_count||m.animated_runtime_tiles>m.animated_first_frame_tiles||m.sheet_resampled_states>m.bound||m.dynamic_approximate_states>m.bound||m.invisible_model_states>m.bound)return false;
    if(generation>=10&&(!(r>>m.weighted_runtime)||m.weighted_runtime>m.weighted_representative))return false;
    if(generation>=11&&(!(r>>i.dynamic_items)||i.dynamic_items>64||i.dynamic_items>i.flat))return false;
    if(generation>=12&&(!(r>>report.font.glyphs>>report.font.bitmap_providers>>report.font.space_providers>>report.font.unsupported_providers>>report.font.unsupported_glyphs)||!report.font.glyphs||report.font.glyphs>4096||report.font.bitmap_providers>8192||report.font.space_providers>8192))return false;
    if(generation>=13&&(!(r>>report.gui.sprites>>report.gui.unsupported>>report.gui.png_bytes)||report.gui.sprites!=503||report.gui.unsupported!=1||!report.gui.png_bytes||report.gui.png_bytes>2*1024*1024))return false;
    if(generation>=14&&(a.actors!=190||a.armor!=30||a.tiles!=1430||!(r>>report.trims.patterns>>report.trims.palettes>>report.trims.bytes)||report.trims.patterns!=18||report.trims.palettes!=16||!report.trims.bytes||report.trims.bytes>128*1024))return false;
    if(generation>=15&&(!(r>>report.art.paintings>>report.art.tiles>>report.art.bytes)||report.art.paintings!=51||report.art.tiles!=338||!report.art.bytes||report.art.bytes>512*1024))return false;
    if(generation>=16&&(!(r>>report.particles.represented>>report.particles.unsupported>>report.particles.tiles>>report.particles.resampled>>report.particles.bytes)||report.particles.represented!=115||report.particles.unsupported!=13||report.particles.tiles!=309||report.particles.resampled>report.particles.tiles||!report.particles.bytes||report.particles.bytes>600*1024))return false;
    if(generation>=17&&(!(r>>report.maps.backgrounds>>report.maps.decorations>>report.maps.resampled>>report.maps.bytes>>report.item_styles.items>>report.item_styles.styles>>report.item_styles.tiles>>report.item_styles.trim_styles>>report.item_styles.dye_styles>>report.item_styles.potion_styles>>report.item_styles.unsupported>>report.item_styles.bytes)||report.maps.backgrounds!=2||report.maps.decorations!=40||report.maps.resampled>42||!report.maps.bytes||report.maps.bytes>128*1024||report.item_styles.items!=34||report.item_styles.styles!=353||!report.item_styles.tiles||report.item_styles.tiles>512||report.item_styles.trim_styles!=319||report.item_styles.dye_styles!=49||report.item_styles.potion_styles!=4||report.item_styles.unsupported||!report.item_styles.bytes||report.item_styles.bytes>600*1024||!(r>>report.sky.sheets>>report.sky.tiles>>report.sky.bytes)||report.sky.sheets!=14||report.sky.tiles!=244||report.sky.bytes!=512012))return false;
    return true;
}
}
std::string native_version_asset_root(const std::string& root,uint32_t protocol){
    if(protocol!=779||root.empty()||root.size()>180||root.back()=='/')return {};
    return root+"/native-assets-779-v17";
}
namespace {
bool validate_generation(const std::string& root,uint32_t protocol,unsigned generation,NativeVersionReport& report,std::array<uint8_t,32>& digest,const std::atomic<bool>* cancel=nullptr){
    if(is_cancelled(cancel))return false;
    auto path=native_version_asset_root(root,protocol);
    if(generation<6||generation>17)return false;
    if(!path.empty()&&generation!=17)path=root+"/native-assets-779-v"+std::to_string(generation);
    const unsigned expected_generated=generate_count-(generation<10?1:0)-(generation<11?1:0)-(generation<12?1:0)-(generation<13?1:0)-(generation<14?1:0)-(generation<15?1:0)-(generation<16?1:0)-(generation<17?3:0);
    const unsigned expected_facts=facts_count-(generation<9?1:0)-(generation<7?1:0);
    if(generation>=17){if(!native_item_source_digest(protocol,digest))return false;}
    else if(generation==16)digest={61,178,164,231,218,217,242,87,29,49,124,203,91,12,222,172,44,1,33,76,67,95,218,133,202,179,2,97,189,7,130,112};
    else if(generation==15)digest={91,96,149,157,156,48,188,137,172,142,32,201,14,124,209,24,16,220,91,216,149,167,200,238,10,78,80,7,72,23,221,225};
    else if(generation==14)digest={168,65,9,109,52,192,33,50,49,195,25,239,124,73,114,242,177,175,144,215,61,100,113,8,129,191,7,153,219,151,169,228};
    else if(generation==13)digest={212,3,69,249,113,4,118,79,235,145,160,48,215,5,227,24,142,178,64,155,9,249,210,125,236,45,14,183,78,23,89,207};
    else if(generation==12)digest={224,165,254,228,181,21,225,2,55,10,136,91,2,29,172,181,81,245,128,225,129,94,76,33,120,211,229,88,156,231,135,239};
    else if(generation==11)digest={196,195,192,214,246,193,173,145,67,170,206,179,209,36,233,79,189,19,75,198,45,54,244,171,200,179,115,30,118,185,183,198};
    else if(generation>=9)digest={81,140,56,129,173,237,150,163,122,247,141,84,64,165,174,46,74,136,252,23,105,191,90,177,118,205,71,137,98,103,241,54};
    else if(generation==8)digest={87,241,186,196,81,65,235,170,108,191,234,196,108,249,122,151,75,242,78,37,198,232,199,160,220,104,144,138,183,140,155,16};
    else digest={219,107,248,74,199,97,165,161,147,59,160,178,0,162,248,142,122,200,80,36,190,75,250,194,199,179,79,198,218,124,155,116};
    if(path.empty()||!directory(path))return false;
    std::string receipt_hash;uint64_t receipt_bytes=0;
    if(!file_digest(path+"/receipt.txt",receipt_hash,receipt_bytes,cancel)||receipt_bytes>8192||is_cancelled(cancel))return false;
    std::ifstream in(path+"/receipt.txt");
    NativeVersionReport next;
    if(!parse_report(in,next,generation))return false;
    std::set<std::string> seen;
    std::string name,hash,base_hash;uint64_t bytes=0,actual=0;
    while(in>>name){
        if(is_cancelled(cancel))return false;
        if(name=="END")break;
        if(!(in>>bytes>>hash)||!hex(hash)||!seen.insert(name).second||seen.size()>expected_facts+expected_generated)return false;
        const FactTable* fact=nullptr;for(const auto& f:fact_tables)if(name==f.name){fact=&f;break;}
        if(!fact&&(!generated_name(name)||((generation<10&&name=="native-weighted-variants.vww")||(generation<11&&name=="native-dynamic-item-icons.vif")||(generation<12&&name=="native-bitmap-font.vgf")||(generation<13&&name=="native-gui-sprites.vgu")||(generation<14&&name=="native-armor-trims.vtr")||(generation<15&&name=="native-world-actor-art.vpa")||(generation<16&&name=="native-particle-sprites.vpt")||(generation<17&&(name=="native-map-art.vma"||name=="native-item-styles.vit"||name=="native-sky-art.vsk")))))return false;
        if(fact&&((generation<7&&name=="collision-full.vcs")||(generation<9&&name=="tool-mining-dynamic.vmt")||fact->bytes!=bytes||hash!=fact->sha256))return false;
        std::string got;if(!file_digest(path+"/"+name,got,actual,cancel)||got!=hash||actual!=bytes)return false;
        if((name=="native-armor-trims.vtr"&&bytes!=next.trims.bytes)||(name=="native-world-actor-art.vpa"&&bytes!=next.art.bytes)||(name=="native-particle-sprites.vpt"&&bytes!=next.particles.bytes)||(name=="native-map-art.vma"&&bytes!=next.maps.bytes)||(name=="native-item-styles.vit"&&bytes!=next.item_styles.bytes)||(name=="native-sky-art.vsk"&&bytes!=next.sky.bytes)||next.bytes>UINT64_MAX-bytes)return false;
        next.bytes+=bytes;if(fact)++next.fact_tables;
        if(name=="full-vanilla-native.vft")base_hash=got;
    }
    if(name!="END"||in>>name||seen.size()!=expected_facts+expected_generated||next.fact_tables!=expected_facts||is_cancelled(cancel))return false;
    seen.insert("receipt.txt");if(!managed_asset_file_set(path,seen,false,cancel))return false;
    NativePackCatalog mapping;std::ifstream map(path+"/native-pack-map.vnp");
    if(!map||!load_native_pack_catalog(map,mapping)||mapping.base_sha256!=base_hash||mapping.tile_count!=next.materials.tile_count||
       mapping.icons.size()!=next.icons.pack_mapped)return false;
    // Verify the version-bound icon catalog header; a receipt cannot relabel a
    // prior catalog as current even when its byte hashes are internally consistent.
    if(is_cancelled(cancel))return false;
    std::ifstream icon(path+"/item-icons-native.vii",std::ios::binary);uint8_t header[48];
    if(!icon.read(reinterpret_cast<char*>(header),sizeof(header))||std::memcmp(header,"VII1",4)||header[4]||header[5]||header[6]!=(protocol>>8)||header[7]!=(protocol&255)||std::memcmp(header+16,digest.data(),digest.size()))return false;
    if(is_cancelled(cancel))return false;
    if(generation>=12){BitmapFontCatalog font;std::ifstream glyph(path+"/native-bitmap-font.vgf",std::ios::binary);if(!font.load(glyph,protocol)||font.size()!=next.font.glyphs||!font.lookup('?'))return false;}
    if(is_cancelled(cancel))return false;
    if(generation>=13){GuiSpriteCatalog gui;std::ifstream sprites(path+"/native-gui-sprites.vgu",std::ios::binary);if(!gui.load(sprites,protocol)||gui.size()!=next.gui.sprites||gui.compressed_bytes()!=next.gui.png_bytes||!gui.lookup("sprites/hud/hotbar"))return false;}
    if(is_cancelled(cancel))return false;
    if(generation>=14){ArmorTrimCatalog trim;std::ifstream tr(path+"/native-armor-trims.vtr",std::ios::binary);if(!trim.load(tr,protocol)||trim.patterns()!=next.trims.patterns||trim.palettes()!=next.trims.palettes)return false;}
    if(is_cancelled(cancel))return false;
    if(generation>=15){WorldActorArt art;std::ifstream a(path+"/native-world-actor-art.vpa",std::ios::binary);if(!art.load(a,protocol)||art.paintings()!=next.art.paintings||art.tiles().size()!=next.art.tiles)return false;}
    if(is_cancelled(cancel))return false;
    if(generation>=16){ParticleSpriteCatalog particles;std::ifstream p(path+"/native-particle-sprites.vpt",std::ios::binary);if(!particles.load(p,protocol)||particles.count()!=next.particles.represented||particles.tiles().size()!=next.particles.tiles)return false;}
    if(is_cancelled(cancel))return false;
    if(generation>=17){MapArtCatalog maps;ItemStyleCatalog styles;std::ifstream a(path+"/native-map-art.vma",std::ios::binary),b(path+"/native-item-styles.vit",std::ios::binary);if(!maps.load(a,protocol)||maps.count()!=next.maps.decorations||!styles.load(b,protocol)||styles.count()!=next.item_styles.styles||styles.tiles()!=next.item_styles.tiles)return false;}
    if(is_cancelled(cancel))return false;
    if(generation>=17){SkyArtCatalog sky;std::ifstream a(path+"/native-sky-art.vsk",std::ios::binary);if(!sky.load(a,protocol)||sky.tiles().size()!=next.sky.tiles)return false;}
    if(is_cancelled(cancel))return false;
    next.asset_root=path;next.vft_sha256=base_hash;next.generation=generation;report=std::move(next);return true;
}
}
bool validate_native_version_generation(const std::string& root,uint32_t protocol,unsigned generation,NativeVersionReport& report,std::array<uint8_t,32>& digest){return validate_native_version_generation(root,protocol,generation,report,digest,nullptr);}
bool validate_native_version_generation(const std::string& root,uint32_t protocol,unsigned generation,NativeVersionReport& report,std::array<uint8_t,32>& digest,const std::atomic<bool>* cancel){NativeVersionReport candidate;std::array<uint8_t,32> source{};if(!validate_generation(root,protocol,generation,candidate,source,cancel)||is_cancelled(cancel))return false;report=std::move(candidate);digest=source;return true;}
bool validate_native_version(const std::string& root,uint32_t protocol,NativeVersionReport& report){return validate_native_version(root,protocol,report,nullptr);}
bool validate_native_version(const std::string& root,uint32_t protocol,NativeVersionReport& report,const std::atomic<bool>* cancel){
    std::array<uint8_t,32> digest{};return validate_generation(root,protocol,17,report,digest,cancel);
}
bool validate_native_runtime_version(const std::string& root,uint32_t protocol,NativeVersionReport& out,std::array<uint8_t,32>& icon_digest,bool& latest){return validate_native_runtime_version(root,protocol,out,icon_digest,latest,nullptr);}
bool validate_native_runtime_version(const std::string& root,uint32_t protocol,NativeVersionReport& out,std::array<uint8_t,32>& icon_digest,bool& latest,const std::atomic<bool>* cancel){
    for(unsigned generation=17;generation>=6;--generation){
        if(is_cancelled(cancel))return false;
        NativeVersionReport report;std::array<uint8_t,32> digest{};
        if(validate_generation(root,protocol,generation,report,digest,cancel)&&!is_cancelled(cancel)){out=std::move(report);icon_digest=digest;latest=generation==17;return true;}
    }
    return false;
}
bool generate_native_version(const std::string& jar,uint32_t protocol,ResourceProgress& progress,const std::string& root,NativeVersionReport& report,bool repair){
    auto finish=[&](ResourceError e){progress.error.store(e);progress.state.store(progress.cancel.load()?ResourceState::cancelled:e==ResourceError::none?ResourceState::complete:ResourceState::failed);return e==ResourceError::none&&!progress.cancel.load();};
    progress.state.store(ResourceState::working);progress.error.store(ResourceError::none);progress.bytes.store(0);progress.total.store(0);
    auto dest=native_version_asset_root(root,protocol);
    if(dest.empty()||!directory(root)||progress.cancel.load())return finish(ResourceError::integrity);
    NativeVersionReport verified;
    if(validate_native_version(root,protocol,verified,&progress.cancel)){if(!verify_resource_file(jar,official_resources[2],&progress.cancel))return finish(ResourceError::integrity);report=std::move(verified);return finish(ResourceError::none);}
    if(progress.cancel.load())return finish(ResourceError::integrity);
    NativeAssetArchive archive;if(!archive.open_verified(jar,protocol,progress))return finish(ResourceError::integrity);
    std::vector<std::string> quarantined;
    auto quarantine=[&](const std::string& path){
        if(!directory(path))return false;
        // A repair is explicit user intent. Keep old generated data recoverable,
        // never recurse/delete or overwrite any similarly named backup.
        for(unsigned i=0;i<8;++i){
            auto save=path+".retained-"+std::to_string(i+1);
            if(absent(save)){
                if(rename(path.c_str(),save.c_str())!=0)return false;
                quarantined.push_back(save);return true;
            }
        }
        return false;
    };
    if(!absent(dest)&&(!repair||!quarantine(dest)))return finish(ResourceError::existing_invalid);
    const auto stage=dest+".part";
    if(!absent(stage)&&(!repair||!quarantine(stage)))return finish(ResourceError::existing_invalid);
    if(mkdir(stage.c_str(),0700)!=0)return finish(ResourceError::filesystem);
    std::vector<std::string> written;std::ostringstream entries;
    NativeVersionReport next;ResourceError err=ResourceError::none;NativeMaterialExtras extras;std::vector<NativeTileBinding> tiles;std::vector<NativeIconBinding> icons;std::vector<uint8_t> icon_coverage;
    auto publish=[&](const std::string& name,const std::vector<uint8_t>& data,const char* expected=nullptr){
        if(progress.cancel.load())return false;
        auto filename=stage+"/"+name;
        if(!write_new(filename,data.data(),data.size()))return false;
        written.push_back(filename);
        std::string hash;uint64_t bytes;
        if(!file_digest(filename,hash,bytes,&progress.cancel)||bytes!=data.size()||(expected&&hash!=expected))return false;
        next.bytes+=bytes;entries<<name<<' '<<bytes<<' '<<hash<<'\n';return true;
    };
    // Generation 17 adds map art, item component styles and sky/weather assets (plus missing prior extras if upgrading V12–V15) without altering prior world/item/gameplay
    // content. A validated V12–V16 root can be migrated byte-exactly without
    // repeating expensive world/item projection. Rebind only the two icon
    // source digests, preserve all original files and the fresh receipt order.
    NativeVersionReport prior;std::array<uint8_t,32> prior_digest{},current_digest{};
    const bool reuse=(validate_generation(root,protocol,16,prior,prior_digest,&progress.cancel)||validate_generation(root,protocol,15,prior,prior_digest,&progress.cancel)||validate_generation(root,protocol,14,prior,prior_digest,&progress.cancel)||validate_generation(root,protocol,13,prior,prior_digest,&progress.cancel)||validate_generation(root,protocol,12,prior,prior_digest,&progress.cancel))&&native_item_source_digest(protocol,current_digest);
    if(reuse){
        std::ifstream manifest(prior.asset_root+"/receipt.txt");NativeVersionReport check;std::map<std::string,std::pair<uint64_t,std::string>> files;std::vector<std::string> ordered;std::string name,sha;uint64_t size=0;
        if(!parse_report(manifest,check,prior.generation))err=ResourceError::integrity;
        while(err==ResourceError::none&&manifest>>name&&name!="END"){bool known=generated_name(name)&&name!="native-map-art.vma"&&name!="native-item-styles.vit"&&name!="native-sky-art.vsk"&&(prior.generation>=16||name!="native-particle-sprites.vpt")&&(prior.generation>=15||name!="native-world-actor-art.vpa")&&(prior.generation>=14||name!="native-armor-trims.vtr")&&(prior.generation>=13||name!="native-gui-sprites.vgu");for(const auto& fact:fact_tables)if(name==fact.name){known=true;break;}if(!known||ordered.size()>=facts_count+generate_count-(19-prior.generation)||!(manifest>>size>>sha)||!hex(sha)||!files.emplace(name,std::make_pair(size,sha)).second){err=ResourceError::integrity;break;}ordered.push_back(name);}
        if(name!="END"||ordered.size()!=facts_count+generate_count-(19-prior.generation))err=ResourceError::integrity;
        next.materials=prior.materials;next.icons=prior.icons;next.actors=prior.actors;next.font=prior.font;next.gui=prior.gui;next.trims=prior.trims;next.art=prior.art;next.particles=prior.particles;
        progress.bytes.store(0);progress.total.store(uint32_t(ordered.size()+19-prior.generation));unsigned n=0;bool gui=prior.generation>=13,trim=prior.generation>=14,art=prior.generation>=15,particles=prior.generation>=16,maps=false,styles=false,sky=false;
        auto publish_gui=[&](){std::vector<uint8_t> data;if(!project_native_gui_sprites(archive,protocol,progress,data,next.gui))return false;return publish("native-gui-sprites.vgu",data);};
        for(const auto& old_name:ordered){
            if(err!=ResourceError::none||progress.cancel.load()){err=ResourceError::integrity;break;}
            // Exactly the same location in the new receipt as full generation.
            if(old_name=="m8-banner-world-779.vbp"){if(!gui){if(!publish_gui()){err=ResourceError::integrity;break;}gui=true;++n;}if(!trim){std::vector<uint8_t> v;if(!project_native_armor_trims(archive,protocol,progress,v,next.trims)||!publish("native-armor-trims.vtr",v)){err=ResourceError::integrity;break;}trim=true;++n;}if(!art){std::vector<uint8_t> v;if(!project_native_world_actor_art(archive,protocol,progress,v,next.art)||!publish("native-world-actor-art.vpa",v)){err=ResourceError::integrity;break;}art=true;++n;}if(!particles){std::vector<uint8_t> v;if(!project_native_particle_sprites(archive,protocol,progress,v,next.particles)||!publish("native-particle-sprites.vpt",v)){err=ResourceError::integrity;break;}particles=true;++n;}std::vector<uint8_t> v;if(!project_native_map_art(archive,protocol,progress,v,next.maps)||!publish("native-map-art.vma",v)){err=ResourceError::integrity;break;}maps=true;++n;v.clear();if(!project_native_item_styles(archive,protocol,progress,v,next.item_styles)||!publish("native-item-styles.vit",v)){err=ResourceError::integrity;break;}styles=true;++n;v.clear();if(!project_native_sky_art(archive,protocol,progress,v,next.sky)||!publish("native-sky-art.vsk",v)){err=ResourceError::integrity;break;}sky=true;++n;}
            if(prior.generation<14&&old_name=="m8-actor-skins-779.vae"){std::vector<uint8_t> v;if(!project_native_actor_catalog(archive,protocol,progress,v,next.actors)||!publish(old_name,v)){err=ResourceError::integrity;break;}progress.bytes.store(++n);continue;}
            auto info=files.find(old_name);if(info==files.end()||!info->second.first||info->second.first>max_output){err=ResourceError::integrity;break;}std::vector<uint8_t> data(size_t(info->second.first));std::ifstream input(prior.asset_root+"/"+old_name,std::ios::binary);
            if(!input.read(reinterpret_cast<char*>(data.data()),data.size())||input.peek()!=std::char_traits<char>::eof()){err=ResourceError::integrity;break;}AssetMemoryBuf mem(data);std::istream src(&mem);std::string measured;if(!hash_vft_stream(src,measured)||measured!=info->second.second){err=ResourceError::integrity;break;}
            bool rebind=old_name=="item-icons-native.vii"||old_name=="native-dynamic-item-icons.vif";
            if(rebind){size_t off=old_name=="item-icons-native.vii"?16:8;const char* magic=off==16?"VII1":"VIF1";if(data.size()<off+32||std::memcmp(data.data(),magic,4)||std::memcmp(data.data()+off,prior_digest.data(),32)){err=ResourceError::integrity;break;}std::copy(current_digest.begin(),current_digest.end(),data.begin()+off);}
            if(!publish(old_name,data,rebind?nullptr:info->second.second.c_str())){err=ResourceError::filesystem;break;}
            for(const auto& fact:fact_tables)if(old_name==fact.name){++next.fact_tables;break;}
            progress.bytes.store(++n);
        }
        if(!gui||!trim||!art||!particles||!maps||!styles||!sky||next.fact_tables!=facts_count)err=ResourceError::integrity;
    }else{
    {
        std::vector<uint8_t> v;
        if(!project_native_vanilla_materials(archive,protocol,progress,v,next.materials,false,&extras))err=ResourceError::integrity;
        else if(!publish("full-vanilla-native.vft",v))err=ResourceError::filesystem;
    }
    if(err==ResourceError::none){
        if(!publish("m8-fluid-779.vfa",extras.fluid_animation)||!publish("m8-flow-779.vff",extras.flow_sprites)||!publish("m8-vanilla-779.vtk",extras.biome_kinds)||!publish("native-block-animations.vba",extras.block_animations)||!publish("native-weighted-variants.vww",extras.weighted_variants)||!publish("native-material-coverage.tsv",extras.coverage))err=ResourceError::filesystem;
        tiles=std::move(extras.static_tiles);extras={};
    }
    if(err==ResourceError::none){
        std::vector<uint8_t> v,dynamic;
        if(!project_native_item_icons(archive,protocol,progress,v,next.icons,false,&icons,&icon_coverage,&dynamic))err=ResourceError::integrity;
        else if(!publish("item-icons-native.vii",v)||!publish("native-item-coverage.tsv",icon_coverage)||!publish("native-dynamic-item-icons.vif",dynamic))err=ResourceError::filesystem;
    }
    if(err==ResourceError::none){
        std::string digest;uint64_t len=0;
        if(!file_digest(stage+"/full-vanilla-native.vft",digest,len))err=ResourceError::integrity;
        else{
            std::ostringstream stream;
            stream<<"VNP1 779 "<<digest<<' '<<next.materials.tile_count<<' '<<tiles.size()<<' '<<icons.size()<<'\n';
            for(const auto& row:tiles)stream<<"T "<<row.tile<<' '<<row.path<<'\n';
            for(const auto& row:icons)stream<<"I "<<row.item<<' '<<unsigned(row.kind)<<' '<<row.path<<'\n';
            stream<<"END\n";auto text=stream.str();
            NativePackCatalog mapping;std::istringstream check(text);
            if(!load_native_pack_catalog(check,mapping))err=ResourceError::integrity;
            else{
                std::vector<uint8_t> v(text.begin(),text.end());
                if(!publish("native-pack-map.vnp",v))err=ResourceError::filesystem;
            }
        }
    }
    if(err==ResourceError::none){
        std::vector<uint8_t> v;
        if(!project_native_actor_catalog(archive,protocol,progress,v,next.actors))err=ResourceError::integrity;
        else if(!publish("m8-actor-skins-779.vae",v))err=ResourceError::filesystem;
    }
    if(err==ResourceError::none){
        std::vector<uint8_t> v;
        if(!project_native_sign_catalog(archive,protocol,progress,v))err=ResourceError::integrity;
        else if(!publish("m8-sign-779.vsg",v))err=ResourceError::filesystem;
    }
    if(err==ResourceError::none){
        std::vector<uint8_t> v;
        if(!project_native_font_catalog(archive,protocol,progress,v,next.font))err=ResourceError::integrity;
        else if(!publish("native-bitmap-font.vgf",v))err=ResourceError::filesystem;
    }
    if(err==ResourceError::none){
        std::vector<uint8_t> v;
        if(!project_native_gui_sprites(archive,protocol,progress,v,next.gui))err=ResourceError::integrity;
        else if(!publish("native-gui-sprites.vgu",v))err=ResourceError::filesystem;
    }
    if(err==ResourceError::none){
        std::vector<uint8_t> v;
        if(!project_native_armor_trims(archive,protocol,progress,v,next.trims))err=ResourceError::integrity;
        else if(!publish("native-armor-trims.vtr",v))err=ResourceError::filesystem;
    }
    if(err==ResourceError::none){
        std::vector<uint8_t> v;
        if(!project_native_world_actor_art(archive,protocol,progress,v,next.art))err=ResourceError::integrity;
        else if(!publish("native-world-actor-art.vpa",v))err=ResourceError::filesystem;
    }
    if(err==ResourceError::none){
        std::vector<uint8_t> v;
        if(!project_native_particle_sprites(archive,protocol,progress,v,next.particles))err=ResourceError::integrity;
        else if(!publish("native-particle-sprites.vpt",v))err=ResourceError::filesystem;
    }
    if(err==ResourceError::none){
        std::vector<uint8_t> v;
        if(!project_native_map_art(archive,protocol,progress,v,next.maps)||!publish("native-map-art.vma",v))err=ResourceError::integrity;
    }
    if(err==ResourceError::none){
        std::vector<uint8_t> v;
        if(!project_native_item_styles(archive,protocol,progress,v,next.item_styles)||!publish("native-item-styles.vit",v))err=ResourceError::integrity;
    }
    if(err==ResourceError::none){
        std::vector<uint8_t> v;
        if(!project_native_sky_art(archive,protocol,progress,v,next.sky)||!publish("native-sky-art.vsk",v))err=ResourceError::integrity;
    }
    if(err==ResourceError::none){
        std::vector<uint8_t> v,d;
        if(!project_native_banner_catalog(archive,protocol,progress,v,d))err=ResourceError::integrity;
        else if(!publish("m8-banner-world-779.vbp",v)||!publish("m8-banner-world-779.vbd",d))err=ResourceError::filesystem;
    }
    if(err==ResourceError::none){
        progress.bytes.store(0);progress.total.store(facts_count);
        for(const auto& f:fact_tables){
            if(progress.cancel.load()){err=ResourceError::filesystem;break;}
            std::vector<uint8_t> data(f.bytes);uLongf n=f.bytes;
            if(uncompress(data.data(),&n,f.compressed,f.length)!=Z_OK||n!=f.bytes){err=ResourceError::integrity;break;}
            if(!publish(f.name,data,f.sha256)){err=ResourceError::filesystem;break;}
            progress.bytes.store(++next.fact_tables);
        }
    }
    } // full projection (no validated V12–V16 predecessor)
    if(err==ResourceError::none&&!progress.cancel.load()){
        auto& m=next.materials;auto& i=next.icons;auto& a=next.actors;std::ostringstream manifest;
        manifest<<"VNA17 779\n"<<m.bound<<' '<<m.air<<' '<<m.unsupported<<' '<<m.weighted_representative<<' '<<m.multipart<<' '<<m.material_count<<' '<<m.tile_count
            <<' '<<i.flat<<' '<<i.swatch<<' '<<i.unsupported<<' '<<i.unique_images<<' '<<i.composed<<' '<<i.model_proxy<<' '<<i.idle_variant<<' '<<i.pack_mapped<<' '<<m.animated_first_frame_tiles<<' '<<m.animated_runtime_tiles<<' '<<m.sheet_resampled_states<<' '<<m.dynamic_approximate_states<<' '<<m.invisible_model_states<<' '<<a.actors<<' '<<a.armor<<' '<<a.tiles<<' '<<m.weighted_runtime<<' '<<i.dynamic_items<<' '<<next.font.glyphs<<' '<<next.font.bitmap_providers<<' '<<next.font.space_providers<<' '<<next.font.unsupported_providers<<' '<<next.font.unsupported_glyphs<<' '<<next.gui.sprites<<' '<<next.gui.unsupported<<' '<<next.gui.png_bytes<<' '<<next.trims.patterns<<' '<<next.trims.palettes<<' '<<next.trims.bytes<<' '<<next.art.paintings<<' '<<next.art.tiles<<' '<<next.art.bytes<<' '<<next.particles.represented<<' '<<next.particles.unsupported<<' '<<next.particles.tiles<<' '<<next.particles.resampled<<' '<<next.particles.bytes<<' '<<next.maps.backgrounds<<' '<<next.maps.decorations<<' '<<next.maps.resampled<<' '<<next.maps.bytes<<' '<<next.item_styles.items<<' '<<next.item_styles.styles<<' '<<next.item_styles.tiles<<' '<<next.item_styles.trim_styles<<' '<<next.item_styles.dye_styles<<' '<<next.item_styles.potion_styles<<' '<<next.item_styles.unsupported<<' '<<next.item_styles.bytes<<' '<<next.sky.sheets<<' '<<next.sky.tiles<<' '<<next.sky.bytes<<'\n'<<entries.str()<<"END\n";
        auto s=manifest.str();auto path=stage+"/receipt.txt";
        if(!write_new(path,reinterpret_cast<const uint8_t*>(s.data()),s.size()))err=ResourceError::filesystem;
        else {
            written.push_back(path);
            if(!absent(dest)||rename(stage.c_str(),dest.c_str())!=0)err=ResourceError::filesystem;
            else{
                // Publication is complete and recoverable. A cancellation at this
                // exact boundary leaves a fully verified installation for retry.
                if(!validate_native_version(root,protocol,verified))return finish(ResourceError::integrity);
                verified.quarantined=std::move(quarantined);report=std::move(verified);return finish(ResourceError::none);
            }
        }
    }
    for(const auto& path:written)unlink(path.c_str());
    rmdir(stage.c_str());return finish(err==ResourceError::none?ResourceError::filesystem:err);
}
}
