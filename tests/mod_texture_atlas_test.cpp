#include "atlas.hpp"
#include "mod_texture.hpp"
#include "mods.hpp"
#include "mod_material.hpp"
#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>

using namespace mc;
static bool load_texture(const ModTexture& t,ModTexturePixels& p,void* context) {
    auto root=static_cast<const std::string*>(context);
    std::ifstream input(*root+t.path,std::ios::binary);
    return load_mod_png16(input,p);
}
int main(int argc,char** argv) {
    assert(argc==2);
    const std::string root=std::string(argv[1])+"/";
    ModAssetCatalog catalog;
    std::ifstream manifest(root+"catalog.vlm");
    assert(catalog.load(manifest));
    auto model=catalog.block_model_id("demo:fixture","lit=true");
    assert(model&&*model=="demo:block/child");
    const auto* t=catalog.resolve_texture(*model,"all");
    assert(t&&t->width==16&&t->height==16);
    std::ifstream png(root+t->path,std::ios::binary);
    ModTexturePixels rgba{};
    assert(load_mod_png16(png,rgba));
    for(unsigned y=0;y<16;++y)for(unsigned x=0;x<16;++x) {
        const auto* p=rgba.data()+(y*16+x)*4;
        assert(p[0]==x*13&&p[1]==y*11&&p[2]==(x^y)*7&&p[3]==255-x*2-y*3);
    }
    TextureAtlas atlas;
    assert(atlas.initialize());
    constexpr uint32_t material_id=192;
    assert(atlas.insert(material_id,rgba.data(),rgba.size()));
    assert(!atlas.insert(material_id,rgba.data(),rgba.size()));
    AtlasRect r;
    assert(atlas.find(material_id,r)&&r.size==16&&r.x>0&&r.y>0);
    for(int y=-1;y<=16;++y)for(int x=-1;x<=16;++x) {
        int src_x=std::clamp(x,0,15),src_y=std::clamp(y,0,15);
        const auto* s=rgba.data()+(src_y*16+src_x)*4;
        const auto* p=atlas.pixels().data()+((int(r.y)+y)*atlas.side()+int(r.x)+x)*4;
        assert(std::equal(s,s+4,p));
    }
    ModMaterialAtlas materials;
    assert(materials.initialize());
    std::vector<ResolvedModElement> elements;
    assert(catalog.resolve_elements("demo:block/slab",elements)&&elements.size()==1);
    assert(elements[0].to[1]==8&&elements[0].faces[0].cull&&elements[0].faces[0].uv[1]==8);
    assert(elements[0].faces[3].texture&&!elements[0].faces[3].cull&&!elements[0].faces[1].texture);
    assert(!catalog.resolve_cube_face("demo:block/slab",0,-1));
    assert(!catalog.resolve_elements("demo:block/rotated",elements)&&elements.size()==1);
    const auto fail_second=[](const ModTexture& t,ModTexturePixels& p,void* context){
        if(t.path.find("alternate")!=std::string::npos)return false;
        return load_texture(t,p,context);
    };
    assert(!materials.bind(9,catalog,"demo:fixture","lit=true",fail_second,const_cast<std::string*>(&root)));
    assert(materials.atlas().count()==1&&materials.bound_states()==0);
    assert(!materials.bind(9,catalog,"demo:fixture","lit=false",load_texture,const_cast<std::string*>(&root)));
    assert(materials.bind(9,catalog,"demo:fixture","lit=true",load_texture,const_cast<std::string*>(&root)));
    assert(materials.tile(9,0,-1)!=0&&materials.tile(9,1,1)!=materials.tile(9,0,-1));
    assert(materials.tile(9,2,1)==materials.tile(9,0,-1));
    assert(materials.atlas().count()==3);
    assert(materials.bind(10,catalog,"demo:fixture","lit=true",load_texture,const_cast<std::string*>(&root)));
    assert(materials.atlas().count()==3 && materials.tile(10,1,1)==materials.tile(9,1,1));
    assert(ModMaterialAtlas::resolve(42,0,-1,&materials)==0 && materials.bound_states()==2);
    assert(materials.alpha(materials.tile(9,0,-1))==ModAlpha::blended);
    assert(materials.alpha(materials.tile(9,1,1))==ModAlpha::cutout);
    assert(!materials.geometry(9));
    ModMaterialAtlas partial;
    assert(partial.initialize());
    assert(!partial.bind_elements(11,catalog,"demo:complex","color=blue,shape=base",fail_second,const_cast<std::string*>(&root)));
    assert(partial.atlas().count()==1&&partial.bound_states()==0&&!partial.geometry(11));
    assert(!partial.bind(11,catalog,"demo:complex","color=blue,shape=base",load_texture,const_cast<std::string*>(&root)));
    assert(partial.bind_elements(11,catalog,"demo:complex","color=blue,shape=base",load_texture,const_cast<std::string*>(&root)));
    auto* g=partial.geometry(11);
    assert(g&&g->size()==2&&(*g)[0].to[1]==4&&(*g)[1].from[1]==4);
    assert((*g)[0].faces[0].cull&&(*g)[0].faces[0].uv[1]==8);
    assert((*g)[0].faces[1].tile==0&&(*g)[0].faces[3].tile!=0&&!(*g)[0].faces[3].cull);
    assert((*g)[1].faces[3].cull&&(*g)[1].faces[3].uv[0]==4);
    assert(partial.alpha((*g)[1].faces[3].tile)==ModAlpha::cutout);
    assert(partial.alpha((*g)[1].faces[4].tile)==ModAlpha::blended);
    assert(partial.tile(11,0,-1)==0&&partial.atlas().count()==3);
    assert(!partial.bind_elements(11,catalog,"demo:complex","color=blue,shape=base",load_texture,const_cast<std::string*>(&root)));
    assert(partial.bind(12,catalog,"demo:fixture","lit=true",load_texture,const_cast<std::string*>(&root)));
    assert(partial.atlas().count()==3&&partial.bound_states()==2&&partial.geometry(11)==g);
    assert(partial.initialize()&&!partial.geometry(11)&&partial.bound_states()==0&&partial.atlas().count()==1);
    std::cout<<"generated local pack -> cube and partial complex models -> persistent alpha-classified atlas reuse PASS\n";
}
