#include "fluid_surface.hpp"
#include <cassert>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iostream>
using namespace mc;
struct Grid{
    std::map<std::array<int,3>,FluidCell> values;
    static FluidCell get(int x,int y,int z,void* p){
        auto& self=*static_cast<Grid*>(p);
        auto it=self.values.find({x,y,z});
        return it==self.values.end()?FluidCell{FluidKind::open,0}:it->second;
    }
    void set(int x,int y,int z,FluidKind k,uint8_t l=0){values[{x,y,z}]={k,l};}
};
int main(int argc,char** argv){
    Grid grid;
    grid.set(0,0,0,FluidKind::water);
    auto sample=[&](int x,int y,int z){return sample_fluid_surface(Grid::get,&grid,x,y,z);};
    auto isolated=sample(0,0,0);
    assert(isolated.complete()&&isolated.visible_faces==63);
    for(float h:isolated.heights)assert(std::abs(h-80.f/117.f)<1e-6f);
    grid.set(1,0,0,FluidKind::water,5);
    auto a=sample(0,0,0),b=sample(1,0,0);
    assert(a.complete()&&b.complete()&&!(a.visible_faces&2)&&!(b.visible_faces&1));
    assert(a.heights[1]==b.heights[0]&&a.heights[2]==b.heights[3]);
    assert(a.heights[1]>b.heights[1]);
    grid.set(0,1,0,FluidKind::water,8);
    a=sample(0,0,0);assert(a.complete()&&!(a.visible_faces&8));
    for(auto h:a.heights)assert(h==1.f);
    grid.set(0,1,0,FluidKind::open);
    grid.set(-1,0,-1,FluidKind::unknown);
    a=sample(0,0,0);assert(!a.complete()&&a.known_corners==14);
    grid.set(-1,0,0,FluidKind::complex);
    a=sample(0,0,0);assert(!(a.known_faces&1)&&!(a.known_corners&9));
    grid.set(0,0,0,FluidKind::lava,8);grid.set(1,0,0,FluidKind::water);
    a=sample(0,0,0);assert(a.kind==FluidKind::lava&&!(a.known_faces&2)&&!a.complete());
    assert(!sample(INT32_MAX,0,0).complete());
    std::string raw="VFL1";
    raw.append({char(11),char(3),0,0,4,0,0,0,1,16,47,2});
    FluidStateTable table;std::istringstream input(raw);assert(table.load(input,779,true)&&table.entries()==4);
    assert(table.lookup(0).kind==FluidKind::open&&table.lookup(1).kind==FluidKind::water&&table.lookup(2).kind==FluidKind::lava&&table.lookup(2).level==15&&table.lookup(3).kind==FluidKind::complex);
    std::istringstream malformed(raw+"x");assert(!table.load(malformed,779,true)&&table.entries()==4);
    std::istringstream unverified(raw);assert(!table.load(unverified,779,false)&&table.lookup(1).kind==FluidKind::unknown);
    if(argc==2){
        std::ifstream private_table(argv[1],std::ios::binary);assert(table.load(private_table,779,true)&&table.entries()==37840);
        for(unsigned n=0;n<16;++n){assert(table.lookup(89+n).kind==FluidKind::water&&table.lookup(89+n).level==n);assert(table.lookup(105+n).kind==FluidKind::lava&&table.lookup(105+n).level==n);}
        std::cout<<"Private official 779 metadata: exact 32 fluid states PASS\n";
    }
    std::cout<<"Bounded level-aware fluid topology, shared corners, covered surface, unknown fallback PASS\n";
}
