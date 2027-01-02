#include "native_layered_assets.hpp"
#include "managed_asset_set.hpp"
#include "native_resource_pack.hpp"
#include "texture_override.hpp"
#include "bitmap_font_catalog.hpp"
#include "gui_sprite_catalog.hpp"
#include "armor_trim_visuals.hpp"
#include "world_actor_art.hpp"
#include "particle_sprite_catalog.hpp"
#include "map_art_catalog.hpp"
#include "item_style_catalog.hpp"
#include "sky_art_catalog.hpp"
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <set>
#include <algorithm>
#include <array>
#include <cstring>
namespace mc {
namespace {
constexpr const char* names[]={"full-vanilla-native.vft","item-icons-native.vii","native-dynamic-item-icons.vif","native-bitmap-font.vgf","native-gui-sprites.vgu","native-armor-trims.vtr","native-world-actor-art.vpa","native-particle-sprites.vpt","native-map-art.vma","native-item-styles.vit","native-sky-art.vsk","m8-actor-skins-779.vae","m8-fluid-779.vfa","m8-flow-779.vff","m8-vanilla-779.vtk","native-block-animations.vba","native-weighted-variants.vww","m8-sign-779.vsg","m8-banner-world-779.vbp","m8-banner-world-779.vbd","native-pack-map.vnp","native-material-coverage.tsv","native-item-coverage.tsv"};
constexpr unsigned count=sizeof(names)/sizeof(names[0]);
bool stat_file(const std::string& p,struct stat& s){
#ifdef __3DS__
    return stat(p.c_str(),&s)==0;
#else
    return lstat(p.c_str(),&s)==0;
#endif
}
bool directory(const std::string& p){struct stat s{};return stat_file(p,s)&&S_ISDIR(s.st_mode);}
bool absent(const std::string& p){struct stat s{};return !stat_file(p,s)&&errno==ENOENT;}
bool is_cancelled(const std::atomic<bool>* cancel){return cancel&&cancel->load(std::memory_order_relaxed);}
bool digest_file(const std::string& p,std::string& digest,uint64_t& bytes,const std::atomic<bool>* cancel=nullptr){
    if(is_cancelled(cancel))return false;
    struct stat s{};if(!stat_file(p,s)||!S_ISREG(s.st_mode)||s.st_size<=0||uint64_t(s.st_size)>16*1024*1024)return false;
    std::ifstream in(p,std::ios::binary);if(!in||!hash_vft_stream(in,digest,cancel))return false;bytes=uint64_t(s.st_size);return true;
}
bool write_new(const std::string& p,const uint8_t* b,size_t n){
    if(!n||n>16u*1024*1024)return false;
    int fd=open(p.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return false;
    FILE* f=fdopen(fd,"wb");if(!f){close(fd);unlink(p.c_str());return false;}
    bool ok=std::fwrite(b,1,n,f)==n&&std::fflush(f)==0;if(std::fclose(f)!=0)ok=false;
    if(!ok)unlink(p.c_str());
    return ok;
}
int digit(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
bool hash_ok(const std::string& s){if(s.size()!=64)return false;for(char c:s)if(digit(c)<0)return false;return true;}
std::string hex(const std::array<uint8_t,32>& d){const char* h="0123456789abcdef";std::string s;for(auto v:d){s+=h[v>>4];s+=h[v&15];}return s;}
std::string pack_root(const std::string& parent,const std::string& digest){
    if(parent.empty()||parent.size()>130||parent.back()=='/'||!directory(parent)||!hash_ok(digest))return {};
    return parent+"/pack-"+digest;
}
bool base_hash(const std::string& root,uint32_t protocol,std::string& out,const std::atomic<bool>* cancel=nullptr){
    NativeVersionReport report;uint64_t n=0;
    return validate_native_version(root,protocol,report,cancel)&&digest_file(report.asset_root+"/receipt.txt",out,n,cancel)&&n<8192;
}
void append_report(std::ostream& out,const NativeLayeredReport& r){
    const auto& m=r.materials;const auto& i=r.icons;
    out<<r.kept_states<<' '<<r.new_states<<' '<<r.lost_states<<' '<<r.kept_icons<<' '<<r.new_icons<<' '<<r.lost_icons<<' '
      <<r.candidate_models<<' '<<r.candidate_blockstates<<' '<<r.candidate_items<<' '<<r.candidate_textures<<' '<<r.nonvisual_entries<<' '<<r.unknown_entries<<' '
      <<m.bound<<' '<<m.air<<' '<<m.unsupported<<' '<<m.weighted_representative<<' '<<m.multipart<<' '<<m.material_count<<' '<<m.tile_count<<' '
      <<m.animated_first_frame_tiles<<' '<<m.animated_runtime_tiles<<' '<<m.sheet_resampled_states<<' '<<m.dynamic_approximate_states<<' '<<m.invisible_model_states<<' '
      <<i.flat<<' '<<i.swatch<<' '<<i.unsupported<<' '<<i.unique_images<<' '<<i.composed<<' '<<i.model_proxy<<' '<<i.idle_variant<<' '<<i.pack_mapped<<' '<<m.weighted_runtime<<' '<<i.dynamic_items<<' '<<r.font.glyphs<<' '<<r.font.bitmap_providers<<' '<<r.font.space_providers<<' '<<r.font.unsupported_providers<<' '<<r.font.unsupported_glyphs<<' '<<r.gui.sprites<<' '<<r.gui.unsupported<<' '<<r.gui.png_bytes<<' '<<r.trims.patterns<<' '<<r.trims.palettes<<' '<<r.trims.bytes<<' '<<r.art.paintings<<' '<<r.art.tiles<<' '<<r.art.bytes<<' '<<r.particles.represented<<' '<<r.particles.unsupported<<' '<<r.particles.tiles<<' '<<r.particles.resampled<<' '<<r.particles.bytes<<' '<<r.maps.backgrounds<<' '<<r.maps.decorations<<' '<<r.maps.resampled<<' '<<r.maps.bytes<<' '<<r.item_styles.items<<' '<<r.item_styles.styles<<' '<<r.item_styles.tiles<<' '<<r.item_styles.trim_styles<<' '<<r.item_styles.dye_styles<<' '<<r.item_styles.potion_styles<<' '<<r.item_styles.unsupported<<' '<<r.item_styles.bytes<<' '<<r.sky.sheets<<' '<<r.sky.tiles<<' '<<r.sky.bytes<<'\n';
}
bool read_report(std::istream& in,NativeLayeredReport& r,bool weighted,bool dynamic,bool font,bool gui,bool trim,bool art,bool particles,bool component){
    auto& m=r.materials;auto& i=r.icons;
    if(!(in>>r.kept_states>>r.new_states>>r.lost_states>>r.kept_icons>>r.new_icons>>r.lost_icons>>r.candidate_models>>r.candidate_blockstates>>r.candidate_items>>r.candidate_textures>>r.nonvisual_entries>>r.unknown_entries>>
       m.bound>>m.air>>m.unsupported>>m.weighted_representative>>m.multipart>>m.material_count>>m.tile_count>>m.animated_first_frame_tiles>>m.animated_runtime_tiles>>m.sheet_resampled_states>>m.dynamic_approximate_states>>m.invisible_model_states>>
       i.flat>>i.swatch>>i.unsupported>>i.unique_images>>i.composed>>i.model_proxy>>i.idle_variant>>i.pack_mapped))return false;
    if(weighted&&!(in>>m.weighted_runtime))return false;
    if(dynamic&&(!(in>>i.dynamic_items)||i.dynamic_items>64||i.dynamic_items>i.flat))return false;
    if(font&&(!(in>>r.font.glyphs>>r.font.bitmap_providers>>r.font.space_providers>>r.font.unsupported_providers>>r.font.unsupported_glyphs)||!r.font.glyphs||r.font.glyphs>4096||r.font.bitmap_providers>8192||r.font.space_providers>8192))return false;
    if(gui&&(!(in>>r.gui.sprites>>r.gui.unsupported>>r.gui.png_bytes)||r.gui.sprites!=503||r.gui.unsupported!=1||!r.gui.png_bytes||r.gui.png_bytes>2*1024*1024))return false;
    if(trim&&(!(in>>r.trims.patterns>>r.trims.palettes>>r.trims.bytes)||r.trims.patterns!=18||r.trims.palettes!=16||!r.trims.bytes||r.trims.bytes>128*1024))return false;
    if(art&&(!(in>>r.art.paintings>>r.art.tiles>>r.art.bytes)||r.art.paintings!=51||r.art.tiles!=338||!r.art.bytes||r.art.bytes>512*1024))return false;
    if(particles&&(!(in>>r.particles.represented>>r.particles.unsupported>>r.particles.tiles>>r.particles.resampled>>r.particles.bytes)||r.particles.represented!=115||r.particles.unsupported!=13||!r.particles.tiles||r.particles.tiles>512||r.particles.resampled>r.particles.tiles||!r.particles.bytes||r.particles.bytes>600*1024))return false;
    if(component&&(!(in>>r.maps.backgrounds>>r.maps.decorations>>r.maps.resampled>>r.maps.bytes>>r.item_styles.items>>r.item_styles.styles>>r.item_styles.tiles>>r.item_styles.trim_styles>>r.item_styles.dye_styles>>r.item_styles.potion_styles>>r.item_styles.unsupported>>r.item_styles.bytes)||r.maps.backgrounds!=2||r.maps.decorations!=40||r.maps.resampled>42||!r.maps.bytes||r.maps.bytes>128*1024||r.item_styles.items!=34||r.item_styles.styles<353||r.item_styles.styles>512||!r.item_styles.tiles||r.item_styles.tiles>512||r.item_styles.trim_styles>r.item_styles.styles||r.item_styles.dye_styles>r.item_styles.styles||r.item_styles.potion_styles>r.item_styles.styles||r.item_styles.unsupported||!r.item_styles.bytes||r.item_styles.bytes>600*1024||!(in>>r.sky.sheets>>r.sky.tiles>>r.sky.bytes)||r.sky.sheets!=14||r.sky.tiles!=244||r.sky.bytes!=512012))return false;
    return !r.lost_states&&!r.lost_icons&&uint64_t(m.bound)+m.air+m.unsupported==37840&&uint64_t(i.flat)+i.swatch+i.unsupported==1686&&
        uint64_t(r.kept_states)+r.new_states==uint64_t(m.bound)+m.air&&uint64_t(r.kept_icons)+r.new_icons==uint64_t(i.flat)+i.swatch&&
        m.weighted_runtime<=m.weighted_representative&&m.tile_count>0&&m.tile_count<=3136&&m.animated_runtime_tiles<=m.animated_first_frame_tiles&&m.sheet_resampled_states<=m.bound&&
        m.dynamic_approximate_states<=m.bound&&m.invisible_model_states<=m.bound&&uint64_t(i.pack_mapped)+i.composed+i.model_proxy==uint64_t(i.flat)+i.swatch;
}
}
bool native_layer_stack_id(uint32_t protocol,const std::vector<const LocalResourcePack*>& layers,std::string& out){
    std::array<uint8_t,32> source{};if(layers.empty()||!native_layer_source_digest(protocol,layers,source))return false;
    out=hex(source);return true;
}
namespace {
bool identical_file(const std::string& a,const std::string& b,const std::atomic<bool>* cancel){std::string ah,bh;uint64_t an=0,bn=0;return digest_file(a,ah,an,cancel)&&digest_file(b,bh,bn,cancel)&&an==bn&&ah==bh;}
bool identical_icon_payload(const std::string& a,const std::string& b,const std::atomic<bool>* cancel){if(is_cancelled(cancel))return false;std::ifstream x(a,std::ios::binary),y(b,std::ios::binary);uint8_t h[48],q[48];if(!x.read(reinterpret_cast<char*>(h),48)||!y.read(reinterpret_cast<char*>(q),48)||std::memcmp(h,q,16)||std::memcmp(h,"VII1",4))return false;char xb[8192],yb[8192];for(;;){if(is_cancelled(cancel))return false;x.read(xb,sizeof xb);y.read(yb,sizeof yb);auto n=x.gcount();if(y.gcount()!=n||std::memcmp(xb,yb,size_t(n)))return false;if(!n)return x.eof()&&y.eof()&&!x.bad()&&!y.bad();}}
bool compatible_base_visuals(const NativeVersionReport& selected,const NativeVersionReport& prior,const std::atomic<bool>* cancel){const auto& a=selected.materials;const auto& b=prior.materials;const auto& i=selected.icons;const auto& j=prior.icons;if(selected.generation<12||prior.generation<12||selected.fact_tables!=prior.fact_tables||a.bound!=b.bound||a.air!=b.air||a.unsupported!=b.unsupported||i.flat!=j.flat||i.swatch!=j.swatch||i.unsupported!=j.unsupported||a.tile_count!=b.tile_count||a.material_count!=b.material_count)return false;
 return identical_file(selected.asset_root+"/full-vanilla-native.vft",prior.asset_root+"/full-vanilla-native.vft",cancel)&&identical_file(selected.asset_root+"/native-material-coverage.tsv",prior.asset_root+"/native-material-coverage.tsv",cancel)&&identical_file(selected.asset_root+"/native-item-coverage.tsv",prior.asset_root+"/native-item-coverage.tsv",cancel)&&identical_icon_payload(selected.asset_root+"/item-icons-native.vii",prior.asset_root+"/item-icons-native.vii",cancel);}
bool check_layer(const std::string& parent,uint32_t protocol,const std::string& stack_digest,const std::string& actual_base,unsigned generation,NativeLayeredInstall& out,const std::atomic<bool>* cancel=nullptr){
    if(is_cancelled(cancel))return false;
    const bool weighted=generation>=10,dynamic=generation>=11,font=generation>=12,gui=generation>=13,trim=generation>=14,art=generation>=15,particles=generation>=16,component=generation>=17;
    if(protocol!=779)return false;
    auto path=pack_root(parent,stack_digest);if(path.empty()||!directory(path))return false;
    std::string h;uint64_t n;
    if(!digest_file(path+"/receipt.txt",h,n,cancel)||n>8192||is_cancelled(cancel))return false;
    std::ifstream in(path+"/receipt.txt");std::string magic,digest,base;unsigned proto;
    NativeLayeredInstall next;
    if(!(in>>magic>>proto>>base>>digest)||magic!=(component?"VLAYER10":particles?"VLAYER9":art?"VLAYER8":trim?"VLAYER7":gui?"VLAYER6":font?"VLAYER5":dynamic?"VLAYER4":weighted?"VLAYER3":"VLAYER2")||proto!=protocol||base!=actual_base||digest!=stack_digest||!read_report(in,next.report,weighted,dynamic,font,gui,trim,art,particles,component))return false;
    std::set<std::string> expected(std::begin(names),std::end(names)),seen;if(!weighted)expected.erase("native-weighted-variants.vww");if(!dynamic)expected.erase("native-dynamic-item-icons.vif");if(!font)expected.erase("native-bitmap-font.vgf");if(!gui)expected.erase("native-gui-sprites.vgu");if(!trim)expected.erase("native-armor-trims.vtr");if(!art)expected.erase("native-world-actor-art.vpa");if(!particles)expected.erase("native-particle-sprites.vpt");if(!component){expected.erase("native-map-art.vma");expected.erase("native-item-styles.vit");expected.erase("native-sky-art.vsk");}std::string name,sha,vft;
    while(in>>name){
        if(is_cancelled(cancel))return false;
        if(name=="END")break;
        uint64_t bytes,actual;
        if(!expected.count(name)||!seen.insert(name).second||!(in>>bytes>>sha)||!hash_ok(sha)||!digest_file(path+"/"+name,h,actual,cancel)||h!=sha||bytes!=actual)return false;
        if((name=="native-armor-trims.vtr"&&bytes!=next.report.trims.bytes)||(name=="native-world-actor-art.vpa"&&bytes!=next.report.art.bytes)||(name=="native-particle-sprites.vpt"&&bytes!=next.report.particles.bytes)||(name=="native-map-art.vma"&&bytes!=next.report.maps.bytes)||(name=="native-item-styles.vit"&&bytes!=next.report.item_styles.bytes)||(name=="native-sky-art.vsk"&&bytes!=next.report.sky.bytes))return false;
        next.bytes+=bytes;if(name=="full-vanilla-native.vft")vft=sha;
    }
    if(name!="END"||in>>name||seen.size()!=expected.size()||is_cancelled(cancel))return false;
    expected.insert("receipt.txt");if(!managed_asset_file_set(path,expected,true,cancel))return false;
    NativePackCatalog mapping;std::ifstream map(path+"/native-pack-map.vnp");
    if(!load_native_pack_catalog(map,mapping)||mapping.base_sha256!=vft||mapping.tile_count!=next.report.materials.tile_count||mapping.icons.size()!=next.report.icons.pack_mapped)return false;
    for(unsigned i=0;i<32;++i)next.item_digest[i]=uint8_t(digit(digest[2*i])*16+digit(digest[2*i+1]));
    std::ifstream icon(path+"/item-icons-native.vii",std::ios::binary);uint8_t header[48];
    if(!icon.read(reinterpret_cast<char*>(header),sizeof(header))||std::memcmp(header,"VII1",4)||std::memcmp(header+16,next.item_digest.data(),32))return false;
    if(is_cancelled(cancel))return false;
    if(font){BitmapFontCatalog catalog;std::ifstream glyph(path+"/native-bitmap-font.vgf",std::ios::binary);if(!catalog.load(glyph,protocol)||catalog.size()!=next.report.font.glyphs||!catalog.lookup('?'))return false;}
    if(is_cancelled(cancel))return false;
    if(gui){GuiSpriteCatalog catalog;std::ifstream sprite(path+"/native-gui-sprites.vgu",std::ios::binary);if(!catalog.load(sprite,protocol)||catalog.size()!=next.report.gui.sprites||catalog.compressed_bytes()!=next.report.gui.png_bytes||!catalog.lookup("sprites/hud/hotbar"))return false;}
    if(is_cancelled(cancel))return false;
    if(trim){ArmorTrimCatalog catalog;std::ifstream tr(path+"/native-armor-trims.vtr",std::ios::binary);if(!catalog.load(tr,protocol)||catalog.patterns()!=next.report.trims.patterns||catalog.palettes()!=next.report.trims.palettes)return false;}
    if(is_cancelled(cancel))return false;
    if(art){WorldActorArt catalog;std::ifstream a(path+"/native-world-actor-art.vpa",std::ios::binary);if(!catalog.load(a,protocol)||catalog.paintings()!=next.report.art.paintings||catalog.tiles().size()!=next.report.art.tiles)return false;}
    if(is_cancelled(cancel))return false;
    if(particles){ParticleSpriteCatalog catalog;std::ifstream p(path+"/native-particle-sprites.vpt",std::ios::binary);if(!catalog.load(p,protocol)||catalog.count()!=next.report.particles.represented||catalog.tiles().size()!=next.report.particles.tiles)return false;}
    if(is_cancelled(cancel))return false;
    if(component){MapArtCatalog maps;ItemStyleCatalog styles;std::ifstream a(path+"/native-map-art.vma",std::ios::binary),b(path+"/native-item-styles.vit",std::ios::binary);if(!maps.load(a,protocol)||maps.count()!=next.report.maps.decorations||!styles.load(b,protocol)||styles.count()!=next.report.item_styles.styles||styles.tiles()!=next.report.item_styles.tiles)return false;}
    if(is_cancelled(cancel))return false;
    if(component){SkyArtCatalog sky;std::ifstream a(path+"/native-sky-art.vsk",std::ios::binary);if(!sky.load(a,protocol)||sky.tiles().size()!=next.report.sky.tiles)return false;}
    if(is_cancelled(cancel))return false;
    next.generation=generation;next.vft_sha256=vft;next.visual_root=std::move(path);next.stack_digest=std::move(digest);next.base_receipt_sha256=std::move(base);out=std::move(next);return true;
}
}
bool validate_native_layered_pack(const std::string& root,const std::string& parent,uint32_t protocol,const std::string& stack,NativeLayeredInstall& out){return validate_native_layered_pack(root,parent,protocol,stack,out,nullptr);}
bool validate_native_layered_pack(const std::string& root,const std::string& parent,uint32_t protocol,const std::string& stack,NativeLayeredInstall& out,const std::atomic<bool>* cancel){
    std::string base;uint64_t bytes=0;NativeVersionReport current;NativeLayeredInstall next;if(!validate_native_version(root,protocol,current,cancel)||!digest_file(current.asset_root+"/receipt.txt",base,bytes,cancel)||bytes>8192||!check_layer(parent,protocol,stack,base,current.generation,next,cancel)||is_cancelled(cancel))return false;next.base_asset_root=current.asset_root;next.latest=true;next.matches_selected_base=true;out=std::move(next);return true;
}
bool validate_native_layered_runtime_pack(const std::string& root,const std::string& parent,uint32_t protocol,const std::vector<const LocalResourcePack*>& layers,NativeLayeredInstall& out){return validate_native_layered_runtime_pack(root,parent,protocol,layers,out,nullptr);}
bool validate_native_layered_runtime_pack(const std::string& root,const std::string& parent,uint32_t protocol,const std::vector<const LocalResourcePack*>& layers,NativeLayeredInstall& out,const std::atomic<bool>* cancel){
    if(layers.empty()||is_cancelled(cancel))return false;
    NativeVersionReport selected;std::array<uint8_t,32> selected_digest{};bool latest=false;
    if(!validate_native_runtime_version(root,protocol,selected,selected_digest,latest,cancel))return false;
    auto attempt=[&](const NativeVersionReport& base,const std::array<uint8_t,32>& digest,bool selected_base)->int{
        if(is_cancelled(cancel))return -1;
        std::array<uint8_t,32> stack{};if(!native_layer_source_digest_for_base(digest,layers,stack))return -1;std::string id=hex(stack);auto candidate=pack_root(parent,id);if(candidate.empty())return -1;if(absent(candidate))return 0;
        std::string hash;uint64_t bytes;if(!digest_file(base.asset_root+"/receipt.txt",hash,bytes,cancel)||bytes>8192)return -1;NativeLayeredInstall next;if(!check_layer(parent,protocol,id,hash,base.generation,next,cancel)||is_cancelled(cancel))return -1;
        next.base_asset_root=base.asset_root;next.latest=selected_base&&latest;next.matches_selected_base=selected_base;out=std::move(next);return 1;};
    int current=attempt(selected,selected_digest,true);if(current)return current>0;
    // Never mix earlier incomplete coverage. Existing invalid current layer
    // is an explicit repair, not permission to hide it behind an old cache.
    for(unsigned generation=selected.generation;generation>12;){if(is_cancelled(cancel))return false;--generation;NativeVersionReport prior;std::array<uint8_t,32> digest{};if(!validate_native_version_generation(root,protocol,generation,prior,digest,cancel)||!compatible_base_visuals(selected,prior,cancel))continue;int old=attempt(prior,digest,false);if(old)return old>0;}
    return false;
}

namespace {
bool same_payload(const std::string& path,const std::vector<uint8_t>& data,const std::atomic<bool>* cancel){std::ifstream in(path,std::ios::binary);if(!in)return false;std::array<uint8_t,8192> bytes{};size_t pos=0;while(pos<data.size()){if(is_cancelled(cancel))return false;size_t n=std::min(bytes.size(),data.size()-pos);if(!in.read(reinterpret_cast<char*>(bytes.data()),n)||std::memcmp(data.data()+pos,bytes.data(),n))return false;pos+=n;}return !is_cancelled(cancel)&&in.peek()==std::char_traits<char>::eof()&&!in.bad();}
bool same_projected_payloads(const NativeLayeredInstall& installed,const NativeLayeredAssets& a,const std::atomic<bool>* cancel){
    struct Payload{const char* name;const std::vector<uint8_t>* data;};const Payload files[]={
        {"full-vanilla-native.vft",&a.vft},{"item-icons-native.vii",&a.vii},{"native-dynamic-item-icons.vif",&a.dynamic_item_icons},{"native-bitmap-font.vgf",&a.bitmap_font},{"native-gui-sprites.vgu",&a.gui_sprites},{"native-armor-trims.vtr",&a.armor_trims},{"native-world-actor-art.vpa",&a.world_actor_art},{"native-particle-sprites.vpt",&a.particle_sprites},{"native-map-art.vma",&a.map_art},{"native-item-styles.vit",&a.item_styles},{"native-sky-art.vsk",&a.sky_art},{"m8-actor-skins-779.vae",&a.actors},{"m8-fluid-779.vfa",&a.extras.fluid_animation},{"m8-flow-779.vff",&a.extras.flow_sprites},{"m8-vanilla-779.vtk",&a.extras.biome_kinds},{"native-block-animations.vba",&a.extras.block_animations},{"native-weighted-variants.vww",&a.extras.weighted_variants},{"m8-sign-779.vsg",&a.signs},{"m8-banner-world-779.vbp",&a.banner_patterns},{"m8-banner-world-779.vbd",&a.banner_dyes},{"native-material-coverage.tsv",&a.extras.coverage},{"native-item-coverage.tsv",&a.icon_coverage}};
    if(a.item_digest!=installed.item_digest)return false;
    for(const auto& f:files)if(!same_payload(installed.visual_root+"/"+f.name,*f.data,cancel))return false;
    return true;
}
}
bool generate_native_layered_pack(const std::string& jar,const std::string& root,const std::string& parent,uint32_t protocol,const std::vector<const LocalResourcePack*>& layers,ResourceProgress& progress,NativeLayeredInstall& out,bool repair){return generate_native_layered_pack(jar,root,parent,protocol,layers,progress,out,repair,nullptr);}
bool generate_native_layered_pack(const std::string& jar,const std::string& root,const std::string& parent,uint32_t protocol,const std::vector<const LocalResourcePack*>& layers,ResourceProgress& progress,NativeLayeredInstall& out,bool repair,NativeLayerReadAudit* audit){
    auto finish=[&](ResourceError e){progress.error.store(e);progress.state.store(progress.cancel.load()?ResourceState::cancelled:e==ResourceError::none?ResourceState::complete:ResourceState::failed);return e==ResourceError::none&&!progress.cancel.load();};
    progress.state.store(ResourceState::working);progress.error.store(ResourceError::none);
    std::array<uint8_t,32> source{};std::string base;
    if(protocol!=779||layers.empty()||progress.cancel.load()||!native_layer_source_digest(protocol,layers,source)||!base_hash(root,protocol,base,&progress.cancel))return finish(ResourceError::integrity);
    auto digest=hex(source),dest=pack_root(parent,digest);if(dest.empty())return finish(ResourceError::filesystem);
    NativeLayeredInstall next;
    if(validate_native_layered_pack(root,parent,protocol,digest,next,&progress.cancel)){
        if(audit){NativeLayeredAssets replay;NativeLayeredReport coverage;NativeLayerReadAudit reads;if(!project_native_layered_assets(jar,root,protocol,layers,progress,replay,coverage,false,&reads)||!same_projected_payloads(next,replay,&progress.cancel))return finish(ResourceError::integrity);*audit=std::move(reads);}
        out=std::move(next);return finish(ResourceError::none);}

    if(progress.cancel.load())return finish(ResourceError::integrity);
    const auto stage=dest+".part";
    auto quarantine=[&](const std::string& path){
        if(!directory(path))return false;
        for(unsigned i=1;i<=8;++i){auto backup=path+".retained-"+std::to_string(i);if(absent(backup)){
            if(rename(path.c_str(),backup.c_str())!=0)return false;
            next.quarantined.push_back(backup);return true;
        }}return false;
    };
    if(!absent(dest)&&(!repair||!quarantine(dest)))return finish(ResourceError::existing_invalid);
    if(!absent(stage)&&(!repair||!quarantine(stage)))return finish(ResourceError::existing_invalid);
    NativeLayeredAssets assets;NativeLayerReadAudit reads;
    if(!project_native_layered_assets(jar,root,protocol,layers,progress,assets,next.report,false,audit?&reads:nullptr)){out.report=next.report;return finish(ResourceError::integrity);}
    if(assets.item_digest!=source||progress.cancel.load()||mkdir(stage.c_str(),0700)!=0)return finish(ResourceError::filesystem);
    std::vector<std::string> written;std::ostringstream entries;std::string vft_hash;
    auto write_asset=[&](const std::string& name,const std::vector<uint8_t>& b){
        if(progress.cancel.load())return false;
        auto path=stage+"/"+name;if(!write_new(path,b.data(),b.size()))return false;written.push_back(path);
        std::string sha;uint64_t n;if(!digest_file(path,sha,n,&progress.cancel)||n!=b.size())return false;
        if(name=="full-vanilla-native.vft")vft_hash=sha;
        entries<<name<<' '<<n<<' '<<sha<<'\n';return true;
    };
    bool ok=write_asset("full-vanilla-native.vft",assets.vft)&&write_asset("item-icons-native.vii",assets.vii)&&write_asset("native-dynamic-item-icons.vif",assets.dynamic_item_icons)&&write_asset("native-bitmap-font.vgf",assets.bitmap_font)&&write_asset("native-gui-sprites.vgu",assets.gui_sprites)&&write_asset("native-armor-trims.vtr",assets.armor_trims)&&write_asset("native-world-actor-art.vpa",assets.world_actor_art)&&write_asset("native-particle-sprites.vpt",assets.particle_sprites)&&write_asset("native-map-art.vma",assets.map_art)&&write_asset("native-item-styles.vit",assets.item_styles)&&write_asset("native-sky-art.vsk",assets.sky_art)&&
        write_asset("m8-actor-skins-779.vae",assets.actors)&&write_asset("m8-fluid-779.vfa",assets.extras.fluid_animation)&&
        write_asset("m8-flow-779.vff",assets.extras.flow_sprites)&&write_asset("m8-vanilla-779.vtk",assets.extras.biome_kinds)&&
        write_asset("native-block-animations.vba",assets.extras.block_animations)&&write_asset("native-weighted-variants.vww",assets.extras.weighted_variants)&&write_asset("m8-sign-779.vsg",assets.signs)&&
        write_asset("m8-banner-world-779.vbp",assets.banner_patterns)&&write_asset("m8-banner-world-779.vbd",assets.banner_dyes)&&
        write_asset("native-material-coverage.tsv",assets.extras.coverage)&&write_asset("native-item-coverage.tsv",assets.icon_coverage);
    if(ok){
        std::ostringstream map;map<<"VNP1 779 "<<vft_hash<<' '<<next.report.materials.tile_count<<' '<<assets.extras.static_tiles.size()<<' '<<assets.icon_bindings.size()<<'\n';
        for(auto& row:assets.extras.static_tiles)map<<"T "<<row.tile<<' '<<row.path<<'\n';
        for(auto& row:assets.icon_bindings)map<<"I "<<row.item<<' '<<unsigned(row.kind)<<' '<<row.path<<'\n';
        map<<"END\n";auto s=map.str();std::istringstream check(s);NativePackCatalog catalog;
        ok=load_native_pack_catalog(check,catalog)&&write_asset("native-pack-map.vnp",{s.begin(),s.end()});
    }
    if(ok){
        std::ostringstream receipt;receipt<<"VLAYER10 "<<protocol<<' '<<base<<' '<<digest<<'\n';append_report(receipt,next.report);
        receipt<<entries.str()<<"END\n";auto s=receipt.str();auto path=stage+"/receipt.txt";
        ok=write_new(path,reinterpret_cast<const uint8_t*>(s.data()),s.size());if(ok)written.push_back(path);
    }
    if(ok&&!progress.cancel.load()&&absent(dest)&&rename(stage.c_str(),dest.c_str())==0){
        NativeLayeredInstall checked;
        if(!validate_native_layered_pack(root,parent,protocol,digest,checked))return finish(ResourceError::integrity);
        checked.quarantined=std::move(next.quarantined);if(audit)*audit=std::move(reads);out=std::move(checked);return finish(ResourceError::none);
    }
    for(auto& path:written)unlink(path.c_str());
    rmdir(stage.c_str());return finish(ResourceError::filesystem);
}
}
