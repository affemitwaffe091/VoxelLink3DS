#include "prepared_visual_materials.hpp"
#include "texture_override.hpp"
#include <fstream>
#include <new>
namespace mc {
bool prepare_visual_materials(const std::string& root,unsigned generation,const std::atomic<bool>* cancel,std::unique_ptr<PreparedVisualMaterials>& out){
    const auto stopped=[&](){return cancel&&cancel->load();};
    if(root.empty()||root.size()>240||stopped()||(generation&&generation<6))return false;
    auto next=std::unique_ptr<PreparedVisualMaterials>(new(std::nothrow) PreparedVisualMaterials);if(!next)return false;
    next->root=root;next->generation=generation;
    std::ifstream in;
    bool native=false,m8=false;
    if(generation){next->path=root+"/full-vanilla-native.vft";in.open(next->path,std::ios::binary);native=true;}
    else{
        next->path=root+"/full-vanilla-m8.vft";in.open(next->path,std::ios::binary);m8=bool(in);
        if(!m8){next->path=root+"/full-vanilla-vft4.vft";in.clear();in.open(next->path,std::ios::binary);}
        if(!in){next->path=root+"/full-vanilla-native.vft";in.clear();in.open(next->path,std::ios::binary);native=true;}
    }
    if(!in||stopped())return false;
    if(!hash_vft_stream(in,next->sha256,cancel)){
        if(generation||stopped())return false;
        next->sha256.clear();in.clear();in.seekg(0);
    }
    if(stopped()||!next->materials.load(in,779)||stopped())return false;
    if(visual_sidecar_admitted(generation,10)){
        std::ifstream weighted(root+"/native-weighted-variants.vww",std::ios::binary);
        if(weighted){if(!next->materials.load_weighted_variants(weighted,779))return false;}else if(generation)return false;
    }
    if(stopped())return false;
    std::ifstream kinds(root+((m8||native)?"/m8-vanilla-779.vtk":"/full-vanilla-779.vtk"),std::ios::binary);
    if(kinds){if(!next->materials.load_biome_kinds(kinds,779)&&generation)return false;}else if(generation)return false;
    if(stopped())return false;
    std::ifstream flow(root+"/m8-flow-779.vff",std::ios::binary);
    if(flow){if(!next->materials.load_flow_sprites(flow,779)&&generation)return false;}else if(generation)return false;
    if(stopped())return false;
    std::ifstream animation(root+"/m8-fluid-779.vfa",std::ios::binary);
    if(animation){if(!next->fluid.load(animation,779,next->materials.atlas())&&generation)return false;}else if(generation)return false;
    if(stopped())return false;
    std::ifstream general(root+"/native-block-animations.vba",std::ios::binary);
    if(general){if(!next->blocks.load(general,779,next->materials.atlas())&&generation)return false;}else if(generation)return false;
    if(stopped())return false;
    if(native){
        std::ifstream mapping(root+"/native-pack-map.vnp",std::ios::binary);
        auto checked=std::unique_ptr<NativePackCatalog>(new(std::nothrow) NativePackCatalog);
        if(mapping&&checked&&load_native_pack_catalog(mapping,*checked)&&checked->base_sha256==next->sha256)next->pack_catalog=std::move(checked);
        else if(generation)return false;
    }
    if(stopped())return false;
    out=std::move(next);return true;
}
}
