#include "textured_mesh.hpp"
#include <cassert>
#include <cstdlib>
#include <fstream>
#include <string>
int main(int argc,char** argv){
    assert(argc==4);
    unsigned side=static_cast<unsigned>(std::strtoul(argv[1],nullptr,10));
    mc::TextureAtlas atlas;assert(atlas.initialize(side,16));
    // Give each tile independent asymmetric RGBA pixel data.
    for(unsigned id=0;id<atlas.capacity();++id){
        auto tex=mc::diagnostic_tile(id,16);
        tex[0]=11;tex[1]=22;tex[2]=33;tex[3]=44;
        assert(atlas.insert(id,tex.data(),tex.size()));
    }
    auto& cpu=atlas.pixels();std::vector<std::uint8_t> gpu(cpu.size());
    assert(mc::pack_pica_atlas_rgba8(atlas,gpu.data(),gpu.size()));
    std::ofstream raw(argv[2],std::ios::binary);
    raw.write(reinterpret_cast<const char*>(cpu.data()),cpu.size());
    std::ofstream packed(argv[3],std::ios::binary);
    packed.write(reinterpret_cast<const char*>(gpu.data()),gpu.size());
    assert(raw&&packed);
}
