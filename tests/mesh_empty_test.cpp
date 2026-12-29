#include "mesh_empty.hpp"
#include "compact_atlas.hpp"
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
using namespace mc;
static BlockStyle style(BlockState state,void*){
 if(!state)return {0,0,0,0,false,false,false};
 if(state==5)return {.8f,.9f,.6f,1,true,false,false}; // leaf cutout
 if(state==6)return {.2f,.4f,.9f,.6f,true,false,false,true}; // water
 return placeholder_style(state);
}
static BlockState fixture(int x,int y,int z){
 int h=74+int(9*std::sin(x*.057)+7*std::cos(z*.071)+4*std::sin((x+z)*.12));
 if(y>h){
   if(y<h+5&&(x&15)>=6&&(x&15)<=10&&(z&15)>=6&&(z&15)<=10){
     if((x&15)==8&&(z&15)==8)return 4;
     if(y>=h+3)return 5;
   }
   if(y<=73)return 6;
   return 0;
 }
 if(y==h)return 1;
 if(y>h-4)return 2;
 if(y<55&&y>-50&&std::sin(x*.11)+std::cos(z*.09)+std::sin(y*.17)>1.82)return 0;
 auto hash=std::uint32_t(x)*73856093u ^ std::uint32_t(y)*19349663u ^ std::uint32_t(z)*83492791u;
 return (hash%71==0)?4:3;
}
int main(){
 using C=std::chrono::steady_clock;
 World w(12*1024*1024,7000);
 std::vector<BlockState> src(SECTION_VOLUME);
 for(int z=-8;z<=8;++z)for(int x=-8;x<=8;++x)for(int sy=-4;sy<20;++sy){
  for(int by=0;by<16;++by)for(int bz=0;bz<16;++bz)for(int bx=0;bx<16;++bx)
   src[section_index(bx,by,bz)]=fixture(x*16+bx,sy*16+by,z*16+bz);
  assert(w.put_section({x,sy,z},src.data()));
 }
 std::size_t count[3]{},faces[3]{},visible[3]{};
 std::vector<SectionPos> skipped;
 auto t0=C::now();
 for(const auto& item:w.sections())if(definitely_empty_section_mesh(w,item.first,style)){
   skipped.push_back(item.first);
   int shell=std::max(std::abs(item.first.x),std::abs(item.first.z));
   for(int r=4;r<=8;r+=2)if(shell<=r)++count[(r-4)/2];
 }
 auto t1=C::now();
 // Compare all skipped results against full reference mesher; then count
 // nonempty results across the same measured world.
 for(const auto& item:w.sections()){
   auto m=build_section_mesh(w,item.first,98304,style);
   assert(m.complete);
   if(definitely_empty_section_mesh(w,item.first,style))assert(m.vertices.empty());
   int shell=std::max(std::abs(item.first.x),std::abs(item.first.z));
   for(int r=4;r<=8;r+=2)if(shell<=r){faces[(r-4)/2]+=m.faces;if(!m.vertices.empty())++visible[(r-4)/2];}
 }
 auto t2=C::now();
 printf("world %zu sections, %zu charged bytes; preflight %.2fms host; reference %.2fms host\n",w.section_count(),w.bytes(),std::chrono::duration<double,std::milli>(t1-t0).count(),std::chrono::duration<double,std::milli>(t2-t1).count());
 for(int r=4;r<=8;r+=2)printf("radius %d: %zu/%d skipped, %zu nonempty, %zu faces\n",r,count[(r-4)/2],(2*r+1)*(2*r+1)*24,visible[(r-4)/2],faces[(r-4)/2]);
 // Boundary safety: a fully buried center becomes visible if a face neighbor
 // disappears or receives a hole. Unknown geometry disables buried skip.
 World buried;
 src.assign(SECTION_VOLUME,3);
 for(auto p:{SectionPos{0,0,0},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}})assert(buried.put_section(p,src.data()));
 assert(definitely_empty_section_mesh(buried,{0,0,0},style));
 assert(buried.set_block(16,3,3,0));assert(!definitely_empty_section_mesh(buried,{0,0,0},style));
 assert(!build_section_mesh(buried,{0,0,0},98304,style).vertices.empty());
 assert(buried.set_block(16,3,3,3));
 assert(definitely_empty_section_mesh(buried,{0,0,0},style));
 assert(buried.erase_section({1,0,0}));assert(!definitely_empty_section_mesh(buried,{0,0,0},style));
 puts("PASS no incorrect skips across generated forest/cave/water world and boundary edits");
}
