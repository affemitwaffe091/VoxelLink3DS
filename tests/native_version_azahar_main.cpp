#include <3ds.h>
#include "native_version_assets.hpp"
#include "native_layered_assets.hpp"
#include "block_texture_animations.hpp"
#include "sign_glyphs.hpp"
#include "banner_patterns.hpp"
#include "full_vanilla_materials.hpp"
#include "native_resource_pack.hpp"
#include "item_icons.hpp"
#include "actor_skins.hpp"
#include "bitmap_font_catalog.hpp"
#include "gui_sprite_catalog.hpp"
#include "armor_trim_visuals.hpp"
#include "world_actor_art.hpp"
#include "particle_sprite_catalog.hpp"
#include "map_art_catalog.hpp"
#include "item_style_catalog.hpp"
#include "sky_art_catalog.hpp"
#include "fluid_animation.hpp"
#include "vanilla_collision.hpp"
#include <cstdio>
#include <memory>
#include <fstream>
#include <sys/stat.h>
namespace {
constexpr const char* root="sdmc:/voxellink-resource-proof";
struct Job {
    mc::ResourceProgress progress;
    mc::NativeVersionReport report;
    bool ok=false,loaders=false,layered_ok=false;
    uint64_t layered_elapsed=0;
    uint64_t elapsed=0;
};
Job job;
uint64_t time_ms(){return osGetTime();}
std::vector<uint8_t> bytes(const std::string& path){
    std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return {};
    auto n=in.tellg();if(n<=0||n>8*1024*1024)return {};
    std::vector<uint8_t> b(static_cast<size_t>(n));in.seekg(0);if(!in.read(reinterpret_cast<char*>(b.data()),b.size()))return {};
    return b;
}
void run(void*){
    uint64_t start=time_ms();
    std::string base=root;
    job.ok=mc::generate_native_version(base+"/client-26.4.1.jar",779,job.progress,base,job.report);
    if(job.ok){
        std::string dir=job.report.asset_root+"/";
        auto material=std::unique_ptr<mc::FullVanillaMaterials>(new mc::FullVanillaMaterials);
        std::ifstream vft(dir+"full-vanilla-native.vft",std::ios::binary),vfa(dir+"m8-fluid-779.vfa",std::ios::binary),vff(dir+"m8-flow-779.vff",std::ios::binary),vtk(dir+"m8-vanilla-779.vtk",std::ios::binary);
        mc::FluidAnimation fluid;
        bool ok=vft&&material->load(vft,779)&&material->stats().bound==job.report.materials.bound&&vfa&&fluid.load(vfa,779,material->atlas())&&vff&&material->load_flow_sprites(vff,779)&&vtk&&material->load_biome_kinds(vtk,779);
        auto icons=std::unique_ptr<mc::ItemIcons>(new mc::ItemIcons);
        auto b=bytes(dir+"item-icons-native.vii");std::array<uint8_t,32> source{};
        ok=ok&&mc::native_item_source_digest(779,source)&&icons->load(b.data(),b.size(),779,source);
        auto dynamic=bytes(dir+"native-dynamic-item-icons.vif");ok=ok&&icons->load_dynamic(dynamic.data(),dynamic.size(),779,source)&&icons->dynamic_count()==job.report.icons.dynamic_items;
        mc::ModTexturePixels pix{};mc::ItemIconKind k{};ok=ok&&icons->lookup(1,pix,k);
        // Actual production collision table with exact source witness identity.
        mc::VanillaCollision collision;auto shape=bytes(dir+"reviewed-local.vcs");
        const char* sha="b5f8f0b0174f278d271917f2dac3fe8fccf247d02024999d34fc0e2712f79d95";
        auto nib=[](char c){return c<='9'?c-'0':c-'a'+10;};
        for(size_t i=0;i<32;++i)source[i]=uint8_t(nib(sha[2*i])*16+nib(sha[2*i+1]));
        ok=ok&&collision.load(shape.data(),shape.size(),779,source)&&collision.count()==4984;
        mc::NativePackCatalog mapping;std::ifstream map(dir+"native-pack-map.vnp");ok=ok&&map&&mc::load_native_pack_catalog(map,mapping)&&mapping.icons.size()==job.report.icons.pack_mapped;
        mc::BlockTextureAnimations block_animation;
        std::ifstream vba(dir+"native-block-animations.vba",std::ios::binary);
        // Initial atlas already contains flow sprites beyond the base tile range;
        // every block-animation tile still binds to its exact first frame.
        ok=ok&&vba&&block_animation.load(vba,779,material->atlas())&&block_animation.count()==job.report.materials.animated_runtime_tiles;
        std::ifstream vww(dir+"native-weighted-variants.vww",std::ios::binary);ok=ok&&vww&&material->load_weighted_variants(vww,779)&&material->weighted_states()==job.report.materials.weighted_runtime;
        auto actors=std::unique_ptr<mc::ActorSkinCatalog>(new mc::ActorSkinCatalog);
        std::ifstream vae(dir+"m8-actor-skins-779.vae",std::ios::binary);
        ok=ok&&vae&&actors->load(vae,779)&&actors->models()==job.report.actors.actors;
        mc::SignGlyphCatalog signs;mc::BannerPatternCatalog patterns;mc::BannerDyeTable dyes;
        std::ifstream vsg(dir+"m8-sign-779.vsg",std::ios::binary),vbp(dir+"m8-banner-world-779.vbp",std::ios::binary),vbd(dir+"m8-banner-world-779.vbd",std::ios::binary);
        ok=ok&&vsg&&signs.load(vsg,779)&&vbp&&patterns.load(vbp,779)&&vbd&&dyes.load(vbd,779)&&patterns.patterns()==43&&dyes.count()==320;
        mc::BitmapFontCatalog font;std::ifstream vgf(dir+"native-bitmap-font.vgf",std::ios::binary);ok=ok&&font.load(vgf,779)&&font.lookup(0xe4)&&font.lookup(0xdf)&&font.size()==job.report.font.glyphs;
        mc::GuiSpriteCatalog gui;std::ifstream vgu(dir+"native-gui-sprites.vgu",std::ios::binary);ok=ok&&gui.load(vgu,779)&&gui.lookup("sprites/hud/hotbar")&&gui.size()==job.report.gui.sprites;
        mc::ArmorTrimCatalog trim;std::ifstream vtr(dir+"native-armor-trims.vtr",std::ios::binary);ok=ok&&trim.load(vtr,779)&&trim.patterns()==18&&trim.palettes()==16;
        mc::WorldActorArt art;std::ifstream vpa(dir+"native-world-actor-art.vpa",std::ios::binary);ok=ok&&art.load(vpa,779)&&art.paintings()==51&&art.tiles().size()==338;
        mc::ParticleSpriteCatalog particles;std::ifstream vpt(dir+"native-particle-sprites.vpt",std::ios::binary);ok=ok&&particles.load(vpt,779)&&particles.count()==115&&particles.tiles().size()==309;
        mc::MapArtCatalog maps;mc::ItemStyleCatalog styles;std::ifstream vma(dir+"native-map-art.vma",std::ios::binary),vit(dir+"native-item-styles.vit",std::ios::binary);ok=ok&&maps.load(vma,779)&&maps.count()==40&&styles.load(vit,779)&&styles.count()==353;
        mc::SkyArtCatalog sky;std::ifstream vsk(dir+"native-sky-art.vsk",std::ios::binary);ok=ok&&sky.load(vsk,779)&&sky.tiles().size()==244;
        job.loaders=ok;
    }
    job.elapsed=time_ms()-start;
    if(job.loaders&&!job.progress.cancel.load()){
        uint64_t layer_start=time_ms();std::string parent=base+"/layer-proof";
        mc::LocalResourcePack low,high;std::ifstream a(parent+"/low.zip",std::ios::binary),b(parent+"/high.zip",std::ios::binary);
        mc::NativeLayeredInstall installed;
        if(low.load(a,"",true)&&high.load(b,"",true)&&mc::generate_native_layered_pack(base+"/client-26.4.1.jar",base,parent,779,{&low,&high},job.progress,installed)){
            auto mat=std::unique_ptr<mc::FullVanillaMaterials>(new mc::FullVanillaMaterials);
            std::ifstream vft(installed.visual_root+"/full-vanilla-native.vft",std::ios::binary);
            if(mat->load(vft,779)){
                auto* g=mat->geometry_cb(1,mat.get());mc::AtlasRect rect;
                if(g&&g->size()==1&&(*g)[0].to_q4[1]==128&&mat->atlas().find((*g)[0].faces[0].tile,rect)){
                    auto* px=mat->atlas().pixels().data()+(size_t(rect.y)*mat->atlas().side()+rect.x)*4;
                    job.layered_ok=px[0]==20&&px[1]==220&&px[2]==30&&px[3]==255&&installed.report.lost_states==0&&installed.report.lost_icons==0;
                }
            }
        }
        job.layered_elapsed=time_ms()-layer_start;
    }
    FILE* f=std::fopen("sdmc:/voxellink-resource-proof/result-v17.txt","w");
    if(f){
        std::fprintf(f,"NATIVE_RESOURCE_PROOF\nmem=%lu\ngenerated=%u\nproduction_loaders=%u\nelapsed_ms=%llu\nstate=%u\nerror=%u\nmaterial_bound=%u\nunknown=%u\nicons=%u\nfacts=%u\nactors=%u\nbytes=%llu\nlayered_pack=%u\nlayered_elapsed_ms=%llu\n",
            (unsigned long)osGetMemRegionSize(MEMREGION_APPLICATION),job.ok,job.loaders,(unsigned long long)job.elapsed,unsigned(job.progress.state.load()),unsigned(job.progress.error.load()),job.report.materials.bound,job.report.materials.unsupported,
            job.report.icons.flat+job.report.icons.swatch,job.report.fact_tables,job.report.actors.actors,(unsigned long long)job.report.bytes,job.layered_ok,(unsigned long long)job.layered_elapsed);
        std::fclose(f);
    }
}
}
int main(){
    gfxInitDefault();consoleInit(GFX_BOTTOM,nullptr);
    Thread worker=nullptr;bool done=false;uint64_t refresh=0;
    while(aptMainLoop()){
        hidScanInput();u32 key=hidKeysDown();
        if((key&(KEY_A|KEY_TOUCH))&&!worker&&!done)worker=threadCreate(run,nullptr,128*1024,0x33,0,false);
        if(worker&&threadJoin(worker,0)==0){threadFree(worker);worker=nullptr;done=true;}
        if(key&KEY_B)job.progress.cancel.store(true);
        if((key&KEY_START)&&!worker)break;
        uint64_t now=time_ms();
        if(now-refresh>=200){refresh=now;consoleClear();
            std::printf("VoxelLink3DS\nOffline resource proof\n\nApp memory %lu MiB\nLinear free %lu MiB\n\n",
             (unsigned long)osGetMemRegionSize(MEMREGION_APPLICATION)/(1024*1024),(unsigned long)linearSpaceFree()/(1024*1024));
            if(!worker&&!done)std::puts("Tap or A to generate\nVerified owner client JAR only.\nNo authentication or network.");
            if(worker)std::printf("Working: stage progress\n%lu / %lu\nB to cancel\n",(unsigned long)job.progress.bytes.load(),(unsigned long)job.progress.total.load());
            if(done)std::printf("%s / loader %s\n%u material states\n%u icons\n%u factual tables\n%u actors\n%llu ms\nPack %s (%llu ms)\nSTART exit\n",
                job.ok?"Generated":"Failed",job.loaders?"PASS":"FAIL",job.report.materials.bound,job.report.icons.flat+job.report.icons.swatch,job.report.fact_tables,job.report.actors.actors,(unsigned long long)job.elapsed,job.layered_ok?"PASS":"FAIL",(unsigned long long)job.layered_elapsed);
        }
        gfxFlushBuffers();gfxSwapBuffers();gspWaitForVBlank();
    }
    if(worker){job.progress.cancel.store(true);threadJoin(worker,UINT64_MAX);threadFree(worker);}
    gfxExit();return 0;
}
