#include "prepared_visual_materials.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==3);const std::string source=argv[1],fixture=argv[2];
    const char* names[]={"full-vanilla-native.vft","native-weighted-variants.vww","m8-vanilla-779.vtk","m8-flow-779.vff","m8-fluid-779.vfa","native-block-animations.vba","native-pack-map.vnp"};
    assert(visual_sidecar_admitted(0,18)&&!visual_sidecar_admitted(17,18)&&visual_sidecar_admitted(17,17));
    for(auto* name:names)std::filesystem::copy_file(source+"/"+name,fixture+"/"+name);
    // Unreceipted aliases in an otherwise private test copy must never replace
    // the exact managed VFT. Legacy selection remains explicitly distinct.
    {std::ofstream f(fixture+"/full-vanilla-m8.vft");f<<"fake legacy";}
    {std::ofstream f(fixture+"/full-vanilla-vft4.vft");f<<"fake legacy 4";}
    std::unique_ptr<PreparedVisualMaterials> p;
    std::atomic<bool> cancel{true};assert(!prepare_visual_materials(fixture,17,&cancel,p)&&!p);
    cancel=false;assert(prepare_visual_materials(fixture,17,&cancel,p));
    assert(p&&p->generation==17&&p->path==fixture+"/full-vanilla-native.vft"&&p->sha256.size()==64&&p->pack_catalog&&p->pack_catalog->base_sha256==p->sha256);
    assert(p->materials.stats().bound==37825&&p->materials.weighted_states()>0&&p->fluid.count()==2&&p->blocks.count()>0);
    const auto* prior=p.get();assert(!prepare_visual_materials(fixture,0,&cancel,p)&&p.get()==prior);
    std::filesystem::remove(fixture+"/native-weighted-variants.vww");
    assert(!prepare_visual_materials(fixture,17,&cancel,p)&&p.get()==prior);
    cancel=true;assert(!prepare_visual_materials(fixture,17,&cancel,p)&&p.get()==prior);
    std::cout<<"Prepared exact V17 CPU terrain and animation/map identity; unreceipted aliases, missing required data and cancellation refused transactionally\n";
}
