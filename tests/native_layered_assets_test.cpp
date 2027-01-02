#include "native_layered_assets.hpp"
#include "full_vanilla_materials.hpp"
#include "item_icons.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
int main(int argc,char** argv){
    assert(argc==4);
    mc::LocalResourcePack low,high,bad;
    std::ifstream a(std::string(argv[3])+"/low.zip",std::ios::binary),b(std::string(argv[3])+"/high.zip",std::ios::binary),c(std::string(argv[3])+"/bad.zip",std::ios::binary);
    assert(low.load(a,"",true)&&high.load(b,"",true)&&bad.load(c,"",true));
    assert(low.verified_sha1().size()==40&&low.verified_sha256().size()==64);
    std::string low_high,high_low;assert(mc::native_layer_stack_id(779,{&low,&high},low_high)&&mc::native_layer_stack_id(779,{&high,&low},high_low)&&low_high!=high_low);
    mc::ResourceProgress p;mc::NativeLayeredAssets output;mc::NativeLayeredReport report;
    assert(mc::project_native_layered_assets(argv[1],argv[2],779,{&low,&high},p,output,report));
    assert(!report.lost_states&&!report.lost_icons&&report.kept_states>37000&&report.kept_icons>1600&&report.candidate_models==1&&report.candidate_textures==1&&report.font.glyphs>=2414&&report.gui.sprites==503&&report.trims.patterns==18&&report.art.paintings==51&&report.particles.represented==115&&report.maps.decorations==40&&report.item_styles.styles>=353&&report.sky.tiles==244);
    std::istringstream vft(std::string((const char*)output.vft.data(),output.vft.size()));
    mc::FullVanillaMaterials mat;assert(mat.load(vft,779)); // stone state 1
    auto* g=mat.geometry_cb(1,&mat);assert(g&&g->size()==1&&(*g)[0].to_q4[1]==128);
    auto tile=(*g)[0].faces[0].tile;mc::AtlasRect rect;assert(mat.atlas().find(tile,rect));
    const auto* px=mat.atlas().pixels().data()+(size_t(rect.y)*mat.atlas().side()+rect.x)*4;
    assert(px[0]==20&&px[1]==220&&px[2]==30&&px[3]==255);
    auto accepted=output.item_digest;std::array<uint8_t,32> base{};assert(mc::native_item_source_digest(779,base)&&base!=accepted);
    mc::ItemIcons icons;assert(icons.load(output.vii.data(),output.vii.size(),779,accepted));
    assert(!icons.load(output.vii.data(),output.vii.size(),779,base)); // layered identity distinct
    assert(!mc::project_native_layered_assets(argv[1],argv[2],779,{&low,&bad},p,output,report)&&report.lost_states>=1&&output.item_digest==accepted);
    mc::NativeLayeredInstall installed,again;
    assert(mc::generate_native_layered_pack(argv[1],argv[2],argv[3],779,{&low,&high},p,installed));
    assert(installed.stack_digest==low_high&&installed.item_digest==accepted&&installed.bytes>output.vft.size()&&mc::validate_native_layered_pack(argv[2],argv[3],779,installed.stack_digest,again));
    assert(mc::generate_native_layered_pack(argv[1],argv[2],argv[3],779,{&low,&high},p,again)&&again.bytes==installed.bytes);
    std::fstream corrupt(installed.visual_root+"/item-icons-native.vii",std::ios::binary|std::ios::in|std::ios::out);
    corrupt.seekp(64);corrupt.put('X');corrupt.close();
    assert(!mc::validate_native_layered_pack(argv[2],argv[3],779,installed.stack_digest,again));
    assert(mc::generate_native_layered_pack(argv[1],argv[2],argv[3],779,{&low,&high},p,again,true)&&again.quarantined.size()==1);
    assert(mc::validate_native_layered_pack(argv[2],argv[3],779,installed.stack_digest,again));
    printf("Derived bundle %llu bytes, validated resume and retained repair\n",(unsigned long long)again.bytes);
    printf("Layered model/texture priority verified, baseline retained; rejected bad model loss=%u, icon loss=%u\n",report.lost_states,report.lost_icons);
}
