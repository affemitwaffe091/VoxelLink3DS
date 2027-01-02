#include "launcher_local_pack.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
    assert(argc==4);const std::string source=argv[1],root=argv[2],parent=argv[3];
    mc::LocalResourcePack low;
    {std::ifstream in(parent+"/low.zip",std::ios::binary);assert(low.load(in,"",true));}
    mc::NativeLayeredInstall saved,selected;
    mc::ResourceProgress p;
    assert(mc::generate_native_layered_pack(source,root,parent,779,{&low},p,saved));
    assert(mc::load_selected_local_projection(parent+"/low.zip",root,parent,selected));
    assert(saved.visual_root==selected.visual_root&&saved.item_digest==selected.item_digest&&selected.report.kept_states>37000);
    // An archive changed outside the launcher cannot silently reuse the
    // previous selected pack. Neither wrong nor absent file modifies output.
    assert(!mc::load_selected_local_projection(parent+"/high.zip",root,parent,selected));
    assert(!mc::load_selected_local_projection(parent+"/missing.zip",root,parent,selected));
    assert(saved.visual_root==selected.visual_root);
    mc::LocalResourcePack high;{std::ifstream in(parent+"/high.zip",std::ios::binary);assert(high.load(in,"",true));}
    mc::NativeLayeredInstall stacked;
    assert(mc::generate_native_layered_pack(source,root,parent,779,{&low,&high},p,stacked));
    assert(mc::load_selected_local_projection(std::vector<std::string>{parent+"/low.zip",parent+"/high.zip"},root,parent,selected));
    assert(selected.visual_root==stacked.visual_root&&selected.stack_digest!=saved.stack_digest);
    assert(!mc::load_selected_local_projection(std::vector<std::string>{parent+"/high.zip",parent+"/low.zip"},root,parent,selected));
    assert(!mc::load_selected_local_projection(std::vector<std::string>{parent+"/low.zip",parent+"/low.zip"},root,parent,selected));
    assert(!mc::load_selected_local_projection(std::vector<std::string>(5,parent+"/low.zip"),root,parent,selected));

    std::cout<<"Selected local pack binds current bytes, exact base receipt and immutable projection; changed/missing archive refused\n";
}
