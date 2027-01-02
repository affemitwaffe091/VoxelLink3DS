#include "native_layered_assets.hpp"
#include "full_vanilla_materials.hpp"
#include "fluid_animation.hpp"
#include "block_texture_animations.hpp"
#include "item_icons.hpp"
#include "native_sign_projection.hpp"
#include "native_banner_projection.hpp"
#include "native_resource_pack.hpp"
#include "bitmap_font_catalog.hpp"
#include "gui_sprite_catalog.hpp"
#include "armor_trim_visuals.hpp"
#include "world_actor_art.hpp"
#include "particle_sprite_catalog.hpp"
#include "map_art_catalog.hpp"
#include "item_style_catalog.hpp"
#include "sky_art_catalog.hpp"
#include <fstream>
#include <set>
#include <cstring>
#include <streambuf>
namespace mc {
namespace {
constexpr unsigned states_count=37840,items_count=1686;
struct MemoryBuf:std::streambuf{
    explicit MemoryBuf(const std::vector<uint8_t>& b){
        auto* p=const_cast<char*>(reinterpret_cast<const char*>(b.data()));setg(p,p,p+b.size());
    }
};
uint16_t le16(const uint8_t* b){return uint16_t(b[0]|unsigned(b[1])<<8);}
uint32_t le32(const uint8_t* b){return uint32_t(le16(b))|(uint32_t(le16(b+2))<<16);}
uint32_t be32(const uint8_t* b){return uint32_t(b[0])<<24|uint32_t(b[1])<<16|uint32_t(b[2])<<8|b[3];}
bool base_states(const std::string& file,unsigned proto,std::array<uint8_t,states_count>& states){
    std::ifstream in(file,std::ios::binary);uint8_t h[20]{};
    if(!in.read(reinterpret_cast<char*>(h),20)||std::memcmp(h,"VFT4",4)||le32(h+4)!=proto||le32(h+8)!=states_count)return false;
    auto nm=le32(h+12);if(nm<2||nm>65535)return false;
    for(auto& state:states){uint8_t raw[2];if(!in.read(reinterpret_cast<char*>(raw),2)||le16(raw)>=nm)return false;state=le16(raw)>=2?2:uint8_t(le16(raw));}
    return states[0]==1;
}
bool base_icons(const std::string& file,unsigned proto,std::array<bool,items_count>& states){
    std::ifstream in(file,std::ios::binary);uint8_t h[48]{};
    std::array<uint8_t,32> digest{};
    if(!in.read(reinterpret_cast<char*>(h),48)||std::memcmp(h,"VII1",4)||be32(h+4)!=proto||
       !native_item_source_digest(proto,digest)||std::memcmp(h+16,digest.data(),digest.size()))return false;
    uint32_t count=be32(h+8),payload=be32(h+12);if(!count||count>items_count||!payload||payload>8*1024*1024)return false;
    uint32_t last=0;
    for(uint32_t i=0;i<count;++i){
        uint8_t row[16];if(!in.read(reinterpret_cast<char*>(row),16))return false;
        uint32_t id=be32(row),offset=be32(row+4),size=be32(row+8);
        if(id<=last||id>=items_count||!size||size>mod_png16_max_bytes||offset>payload||size>payload-offset||row[12]<1||row[12]>3||row[13]||row[14]||row[15])return false;
        states[id]=true;last=id;
    }
    return true;
}
void classify(const std::vector<const LocalResourcePack*>& layers,NativeLayeredReport& report){
    std::set<std::string> visual;
    for(auto* layer:layers){
        report.unknown_entries+=uint32_t(layer->ignored_entries());
        for(auto& path:layer->paths()){
            if(path=="pack.mcmeta")continue;
            if(path.find("/models/")!=path.npos||path.find("/blockstates/")!=path.npos||path.find("/items/")!=path.npos||path.find("/textures/")!=path.npos)visual.insert(std::move(path));
            else ++report.nonvisual_entries;
        }
    }
    for(auto& path:visual){
        if(path.find("/models/")!=path.npos)++report.candidate_models;
        else if(path.find("/blockstates/")!=path.npos)++report.candidate_blockstates;
        else if(path.find("/items/")!=path.npos)++report.candidate_items;
        else ++report.candidate_textures;
    }
}
}
bool project_native_layered_assets(const std::string& jar,const std::string& root,uint32_t protocol,const std::vector<const LocalResourcePack*>& layers,ResourceProgress& progress,NativeLayeredAssets& out,NativeLayeredReport& report,bool finalize){return project_native_layered_assets(jar,root,protocol,layers,progress,out,report,finalize,nullptr);}
bool project_native_layered_assets(const std::string& jar,const std::string& root,uint32_t protocol,const std::vector<const LocalResourcePack*>& layers,ResourceProgress& progress,NativeLayeredAssets& out,NativeLayeredReport& report,bool finalize,NativeLayerReadAudit* audit){
    auto finish=[&](ResourceError e){progress.error.store(e);if(finalize)progress.state.store(progress.cancel.load()?ResourceState::cancelled:e==ResourceError::none?ResourceState::complete:ResourceState::failed);return e==ResourceError::none&&!progress.cancel.load();};
    progress.state.store(ResourceState::working);progress.error.store(ResourceError::none);
    if(protocol!=779||layers.empty()||progress.cancel.load())return finish(ResourceError::integrity);
    NativeVersionReport base;NativeAssetArchive archive;
    if(!validate_native_version(root,protocol,base,&progress.cancel)||!archive.open_verified(jar,protocol,progress)||!archive.set_resource_layers(layers))return finish(ResourceError::integrity);
    NativeLayerReadAudit reads;if(audit)archive.set_read_audit(&reads);
    // Baseline dense state and icon record arrays, no second resident world atlas.
    auto states=std::unique_ptr<std::array<uint8_t,states_count>>(new(std::nothrow) std::array<uint8_t,states_count>{});
    std::array<bool,items_count> icons{};
    if(!states||!base_states(base.asset_root+"/full-vanilla-native.vft",protocol,*states)||!base_icons(base.asset_root+"/item-icons-native.vii",protocol,icons))return finish(ResourceError::integrity);
    NativeLayeredReport next;NativeLayeredAssets result;classify(layers,next);
    if(!archive.item_source_digest(protocol,result.item_digest)||
       !project_native_vanilla_materials(archive,protocol,progress,result.vft,next.materials,false,&result.extras)||
       !project_native_item_icons(archive,protocol,progress,result.vii,next.icons,false,&result.icon_bindings,&result.icon_coverage,&result.dynamic_item_icons))return finish(ResourceError::integrity);
    {
        auto mat=std::unique_ptr<FullVanillaMaterials>(new(std::nothrow) FullVanillaMaterials);
        MemoryBuf buffer(result.vft);std::istream vft(&buffer);
        if(!mat||!mat->load(vft,protocol))return finish(ResourceError::integrity);
        MemoryBuf f1(result.extras.fluid_animation),f2(result.extras.flow_sprites),f3(result.extras.biome_kinds),f4(result.extras.block_animations),f5(result.extras.weighted_variants);
        std::istream a(&f1),b(&f2),c(&f3),d(&f4),e(&f5);
        FluidAnimation fluids;BlockTextureAnimations animated;
        if(!fluids.load(a,protocol,mat->atlas())||!animated.load(d,protocol,mat->atlas())||!mat->load_flow_sprites(b,protocol)||!mat->load_biome_kinds(c,protocol)||!mat->load_weighted_variants(e,protocol)||mat->weighted_states()!=next.materials.weighted_runtime)return finish(ResourceError::integrity);
        for(unsigned i=0;i<states_count;++i){
            bool old=(*states)[i]!=0,known=mat->known(i);
            if(old&&(!known||((*states)[i]==1)!=mat->is_air(i)))++next.lost_states;
            else if(old)++next.kept_states;else if(known)++next.new_states;
        }
    }
    {
        auto cat=std::unique_ptr<ItemIcons>(new(std::nothrow) ItemIcons);
        if(!cat||!cat->load(result.vii.data(),result.vii.size(),protocol,result.item_digest)||!cat->load_dynamic(result.dynamic_item_icons.data(),result.dynamic_item_icons.size(),protocol,result.item_digest)||cat->dynamic_count()!=next.icons.dynamic_items)return finish(ResourceError::integrity);
        for(unsigned i=0;i<items_count;++i){
            bool old=icons[i],known=cat->contains(i);
            if(old&&!known)++next.lost_icons;
            else if(old)++next.kept_icons;
            else if(known)++next.new_icons;
        }
    }
    report=std::move(next);
    if(report.lost_states||report.lost_icons||progress.cancel.load())return finish(ResourceError::integrity);
    NativeActorProjectionReport actors;
    if(!project_native_actor_catalog(archive,protocol,progress,result.actors,actors)||
       !project_native_sign_catalog(archive,protocol,progress,result.signs)||
       !project_native_banner_catalog(archive,protocol,progress,result.banner_patterns,result.banner_dyes)||
       !project_native_font_catalog(archive,protocol,progress,result.bitmap_font,report.font)||
       !project_native_gui_sprites(archive,protocol,progress,result.gui_sprites,report.gui)||
       !project_native_armor_trims(archive,protocol,progress,result.armor_trims,report.trims)||
       !project_native_world_actor_art(archive,protocol,progress,result.world_actor_art,report.art)||
       !project_native_particle_sprites(archive,protocol,progress,result.particle_sprites,report.particles)||
       !project_native_map_art(archive,protocol,progress,result.map_art,report.maps)||
       !project_native_item_styles(archive,protocol,progress,result.item_styles,report.item_styles)||
       !project_native_sky_art(archive,protocol,progress,result.sky_art,report.sky))return finish(ResourceError::integrity);
    BitmapFontCatalog glyphs,baseline;std::ifstream baseline_font(base.asset_root+"/native-bitmap-font.vgf",std::ios::binary);MemoryBuf glyph_buf(result.bitmap_font);std::istream glyph_in(&glyph_buf);if(!baseline.load(baseline_font,protocol)||!glyphs.load(glyph_in,protocol)||glyphs.size()!=report.font.glyphs||!glyphs.covers(baseline))return finish(ResourceError::integrity);
    GuiSpriteCatalog gui;MemoryBuf sprite_buf(result.gui_sprites);std::istream sprite_in(&sprite_buf);if(!gui.load(sprite_in,protocol)||gui.size()!=report.gui.sprites||!gui.lookup("sprites/hud/hotbar"))return finish(ResourceError::integrity);
    ArmorTrimCatalog trim;MemoryBuf trim_buf(result.armor_trims);std::istream trim_in(&trim_buf);if(!trim.load(trim_in,protocol)||trim.patterns()!=report.trims.patterns||trim.palettes()!=report.trims.palettes)return finish(ResourceError::integrity);
    WorldActorArt art;MemoryBuf art_buf(result.world_actor_art);std::istream art_in(&art_buf);if(!art.load(art_in,protocol)||art.paintings()!=report.art.paintings||art.tiles().size()!=report.art.tiles)return finish(ResourceError::integrity);
    ParticleSpriteCatalog particles;MemoryBuf particle_buf(result.particle_sprites);std::istream particle_in(&particle_buf);if(!particles.load(particle_in,protocol)||particles.count()!=report.particles.represented||particles.tiles().size()!=report.particles.tiles)return finish(ResourceError::integrity);
    MapArtCatalog maps;ItemStyleCatalog styles,baseline_styles;MemoryBuf map_buf(result.map_art),style_buf(result.item_styles);std::istream map_in(&map_buf),style_in(&style_buf);std::ifstream prior_styles(base.asset_root+"/native-item-styles.vit",std::ios::binary);if(!maps.load(map_in,protocol)||maps.count()!=report.maps.decorations||!styles.load(style_in,protocol)||styles.count()!=report.item_styles.styles||styles.tiles()!=report.item_styles.tiles||!baseline_styles.load(prior_styles,protocol)||!styles.covers(baseline_styles))return finish(ResourceError::integrity);
    SkyArtCatalog sky;MemoryBuf sky_buf(result.sky_art);std::istream sky_in(&sky_buf);if(!sky.load(sky_in,protocol)||sky.tiles().size()!=report.sky.tiles)return finish(ResourceError::integrity);
    if(progress.cancel.load())return finish(ResourceError::integrity);
    if(audit)*audit=std::move(reads);
    out=std::move(result);return finish(ResourceError::none);
}
}
