#include "native_version_assets.hpp"
#include "native_resource_pack.hpp"
#include "full_vanilla_materials.hpp"
#include <cassert>
#include <fstream>
#include <cstdio>
int main(int argc,char** argv){
    assert(argc==4);mc::ResourceProgress p;mc::NativeVersionReport report;
    assert(mc::generate_native_version(argv[1],779,p,argv[2],report));assert(report.fact_tables==22&&report.actors.actors==190&&report.materials.bound>30000&&report.materials.weighted_runtime>0&&report.icons.flat>600&&report.icons.dynamic_items==3&&report.font.glyphs==2414&&report.gui.sprites==503&&report.trims.patterns==18&&report.trims.palettes==16&&report.art.paintings==51&&report.art.tiles==338&&report.particles.represented==115&&report.particles.tiles==309&&report.maps.decorations==40&&report.item_styles.styles==353&&report.sky.tiles==244);
    printf("Fresh native version assets: %u factual tables, %u visual states, %u icons, %llu bytes\n",report.fact_tables,report.materials.bound,report.icons.flat+report.icons.swatch,(unsigned long long)report.bytes);
    std::ifstream mapping_file(report.asset_root+"/native-pack-map.vnp");mc::NativePackCatalog mapping;
    assert(mc::load_native_pack_catalog(mapping_file,mapping)&&!mapping.tiles.empty());
    std::ifstream base(report.asset_root+"/full-vanilla-native.vft",std::ios::binary);
    mc::TextureOverridePatch patch;mc::NativePackReport pack;mc::ItemIconOverlay icons;
    assert(mc::build_native_pack_patch(argv[3],base,patch,pack,false,&icons,nullptr,&mapping)&&pack.replaced>0);
    mc::FullVanillaMaterials materials;base.clear();base.seekg(0);assert(materials.load(base,779));
    auto original=materials.atlas().pixels();assert(materials.apply_texture_override(patch));assert(materials.atlas().pixels()!=original);
    assert(materials.apply_texture_override(patch,true)&&materials.atlas().pixels()==original);
    auto invalid=mapping;invalid.base_sha256=std::string(64,'0');
    assert(!mc::build_native_pack_patch(argv[3],base,patch,pack,false,nullptr,nullptr,&invalid));
    printf("Generated pack catalog: %zu mapped static tiles, %zu icon mappings, %u changed tiles; exact restoration\n",mapping.tiles.size(),mapping.icons.size(),pack.replaced);
    mc::NativeVersionReport again;assert(mc::validate_native_version(argv[2],779,again)&&again.bytes==report.bytes);
    assert(mc::generate_native_version(argv[1],779,p,argv[2],again)&&again.bytes==report.bytes);
    // Receipt statistics cannot mislabel the actual sprite file length.
    auto receipt_path=report.asset_root+"/receipt.txt";std::ifstream original_receipt(receipt_path,std::ios::binary);std::string receipt((std::istreambuf_iterator<char>(original_receipt)),{});original_receipt.close();auto end_report=receipt.find('\n',receipt.find('\n')+1);assert(end_report!=std::string::npos);auto last_metric=receipt.rfind(' ',end_report);assert(last_metric!=std::string::npos);auto altered=receipt;altered.replace(last_metric+1,end_report-last_metric-1,std::to_string(report.sky.bytes+1));{std::ofstream o(receipt_path,std::ios::binary|std::ios::trunc);o<<altered;}assert(!mc::validate_native_version(argv[2],779,again));{std::ofstream o(receipt_path,std::ios::binary|std::ios::trunc);o<<receipt;}assert(mc::validate_native_version(argv[2],779,again));
    std::fstream f(report.asset_root+"/reviewed-local.vcs",std::ios::binary|std::ios::in|std::ios::out);
    f.seekp(45);f.put('X');f.close();assert(!mc::validate_native_version(argv[2],779,again));
    assert(!mc::generate_native_version(argv[1],779,p,argv[2],again)&&p.error.load()==mc::ResourceError::existing_invalid);
    assert(mc::generate_native_version(argv[1],779,p,argv[2],again,true)&&again.quarantined.size()==1);
    std::ifstream retained(again.quarantined[0]+"/reviewed-local.vcs",std::ios::binary);assert(retained);
    retained.seekg(45);assert(retained.get()=='X');
    assert(mc::validate_native_version(argv[2],779,again));
    puts("Installation resume, corruption refusal, explicit repair, retained rollback passed");
}
