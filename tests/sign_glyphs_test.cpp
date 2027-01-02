#include "sign_glyphs.hpp"
#include "full_vanilla_materials.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==3);
 SignGlyphCatalog font;std::ifstream glyphs(argv[1],std::ios::binary);assert(font.load(glyphs,779)&&font.ready());
 FullVanillaMaterials materials;std::ifstream vft(argv[2],std::ios::binary);assert(materials.load(vft,779));
 SignVisual sign;sign.front.present=sign.back.present=true;sign.front.messages={"A","Hello","text","four"};sign.back.messages={"Back","","",""};
 size_t count=0,supported=0,partial=0,verts=0,unsupported=0;
 for(BlockState state=0;state<materials.stats().states;state++){
  if(font.facing(state)<0)continue;
  ++count;const auto* geo=FullVanillaMaterials::geometry_cb(state,&materials);if(!geo){++unsupported;continue;}
  auto a=build_sign_glyph_mesh(font,state,sign,false,*geo,0,0,0),b=build_sign_glyph_mesh(font,state,sign,true,*geo,0,0,0);
  if(!a.supported||!b.supported){++unsupported;continue;}
  assert(!a.vertices.empty()&&!b.vertices.empty()&&a.vertices.size()%6==0&&a.vertices.size()<=4800);
  for(auto v:a.vertices)assert(v.x>=-1.1f&&v.x<=2.1f&&v.y>=-1.1f&&v.y<=2.1f&&v.z>=-1.1f&&v.z<=2.1f);
  auto capped=build_sign_glyph_mesh(font,state,sign,false,*geo,0,0,0,5);assert(!capped.supported&&capped.vertices.empty());
  ++supported;partial+=a.partial||b.partial;verts+=a.vertices.size()+b.vertices.size();
 }
 assert(count==1456&&supported>0&&supported+unsupported==count);
 printf("actual owner sign states %zu; board plane and front/back glyph supported %zu, held %zu, partial %zu, total vertices %zu\n",count,supported,unsupported,partial,verts);
}
