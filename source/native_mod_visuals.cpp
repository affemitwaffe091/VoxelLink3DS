#include "native_mod_visuals.hpp"
#include "native_item_projection.hpp"
#include <algorithm>
#include <set>
#include <jansson.h>
#include <functional>
namespace mc {
namespace {
bool stable(uint32_t id){return id>=0x10000000u&&id<0x80000000u;}
bool visible(const ModTexturePixels& p){for(size_t i=3;i<p.size();i+=4)if(p[i])return true;return false;}
std::string item_model(std::string_view item){auto sep=item.find(':');if(sep==item.npos)return {};return std::string(item.substr(0,sep))+":item/"+std::string(item.substr(sep+1));}
bool generated_model(const ModAssetCatalog& catalog,std::string_view name){std::set<std::string> seen;std::string id(name);for(unsigned n=0;n<32;++n){if(id=="minecraft:item/generated"||id=="minecraft:builtin/generated")return true;if(!seen.insert(id).second)return false;auto* m=catalog.find_model(id);if(!m||m->geometry!=ModGeometry::inherit||m->parent.empty())return false;id=m->parent;}return false;}
// Collect only independently requested logical block/item models and their
// local parent/texture references. Invalid/missing references fail closed;
// no Java class, arbitrary data file or unrelated texture is decoded.
struct Dependencies {
    const NativeModResourceArchive& archive;ResourceProgress& progress;std::set<std::string,std::less<>> selected,visiting,models;
    bool contains(std::string_view path)const {const auto& rows=archive.entries();auto it=std::lower_bound(rows.begin(),rows.end(),path,[](const auto& a,std::string_view b){return a.name<b;});return it!=rows.end()&&it->name==path;}
    std::string path(std::string id,const char* dir,const char* ext){if(id.find(':')==id.npos)id="minecraft:"+id;if(!valid_mod_id(id))return {};auto sep=id.find(':');return "assets/"+id.substr(0,sep)+"/"+dir+"/"+id.substr(sep+1)+ext;}
    struct Json {json_t* v=nullptr;~Json(){if(v)json_decref(v);}};
    bool object(const std::string& file,Json& j){std::vector<uint8_t> b;if(progress.cancel.load()||file.empty()||!archive.read(file,64*1024,b,&progress.cancel))return false;unsigned depth=0;bool str=false,escape=false;for(auto c:b){if(str){if(escape)escape=false;else if(c==92)escape=true;else if(c=='"')str=false;continue;}if(c=='"')str=true;else if(c=='{'||c=='['){if(++depth>24)return false;}else if(c=='}'||c==']'){if(!depth)return false;--depth;}}if(depth||str)return false;j.v=json_loadb(reinterpret_cast<const char*>(b.data()),b.size(),JSON_REJECT_DUPLICATES,nullptr);return json_is_object(j.v);}
    bool add(const std::string& file){if(!contains(file)||(selected.size()>=8192&&!selected.count(file)))return false;selected.insert(file);return true;}
    bool texture(json_t* v){if(!json_is_string(v)||json_string_length(v)>224)return false;std::string ref(json_string_value(v),json_string_length(v));if(ref.empty())return false;if(ref.front()=='#')return true;auto file=path(ref,"textures",".png");if(file.empty()||!add(file))return false;if(contains(file+".mcmeta")&&!add(file+".mcmeta"))return false;return true;}
    bool builtin(const std::string& id)const{return id=="minecraft:block/cube_all"||id=="minecraft:block/cube_column"||id=="minecraft:block/cube_bottom_top"||id=="minecraft:item/generated"||id=="minecraft:builtin/generated";}
    bool model(std::string id,unsigned depth=0){if(progress.cancel.load()||depth>32)return false;if(id.find(':')==id.npos)id="minecraft:"+id;if(!valid_mod_id(id)||visiting.count(id))return false;if(models.count(id))return true;auto file=path(id,"models",".json");if(!contains(file))return builtin(id);if(!add(file)||models.size()>=4096)return false;visiting.insert(id);Json j;if(!object(file,j))return false;
        if(auto* parent=json_object_get(j.v,"parent")){if(!json_is_string(parent)||json_string_length(parent)>224||!model(std::string(json_string_value(parent),json_string_length(parent)),depth+1))return false;}
        if(auto* t=json_object_get(j.v,"textures")){if(!json_is_object(t)||json_object_size(t)>64)return false;const char* k;json_t* v;json_object_foreach(t,k,v)if(!texture(v))return false;}
        if(auto* es=json_object_get(j.v,"elements")){if(!json_is_array(es)||json_array_size(es)>64)return false;for(size_t i=0;i<json_array_size(es);++i){auto* faces=json_object_get(json_array_get(es,i),"faces");if(!json_is_object(faces)||json_object_size(faces)>6)return false;const char* f;json_t* v;json_object_foreach(faces,f,v)if(!texture(json_object_get(v,"texture")))return false;}}
        visiting.erase(id);models.insert(std::move(id));return true;}
    bool choices(json_t* v){if(json_is_array(v)){if(!json_array_size(v)||json_array_size(v)>32)return false;for(size_t i=0;i<json_array_size(v);++i)if(!choices(json_array_get(v,i)))return false;return true;}if(!json_is_object(v))return false;auto* m=json_object_get(v,"model");return json_is_string(m)&&json_string_length(m)<=224&&model(std::string(json_string_value(m),json_string_length(m)));}
    bool block(const std::string& id){auto file=path(id,"blockstates",".json");if(file.empty())return false;if(selected.count(file))return true;if(!add(file))return false;Json j;if(!object(file,j))return false;auto* v=json_object_get(j.v,"variants"),*parts=json_object_get(j.v,"multipart");if(bool(v)==bool(parts))return false;if(v){if(!json_is_object(v)||!json_object_size(v)||json_object_size(v)>8192)return false;const char* k;json_t* node;json_object_foreach(v,k,node)if(!choices(node))return false;}else{if(!json_is_array(parts)||!json_array_size(parts)||json_array_size(parts)>128)return false;for(size_t i=0;i<json_array_size(parts);++i)if(!choices(json_object_get(json_array_get(parts,i),"apply")))return false;}return true;}
};
bool item_icon(NativeModAssetBundle& bundle,const std::string& model,ItemIconReplacement& out){
    const auto& catalog=bundle.catalog();if(generated_model(catalog,model)){ModTexturePixels pixels{};bool first=false;for(unsigned layer=0;layer<8;++layer){auto* tex=catalog.resolve_texture(model,"layer"+std::to_string(layer));if(!tex){if(!layer)return false;continue;}ModTexturePixels img;if(!NativeModAssetBundle::raster(*tex,img,&bundle))return false;first=true;composite_native_icon_layer(pixels,img);}if(!first||!visible(pixels))return false;out={pixels,ItemIconKind::flat};return true;}
    ModMaterialAtlas atlas;const std::vector<ModSelectedModel> selected{{model,{}}};if(!atlas.initialize()||!atlas.bind_models(1,catalog,selected,NativeModAssetBundle::raster,&bundle))return false;auto* g=atlas.geometry(1);ModTexturePixels pixels;if(!g||!raster_native_atlas_icon(atlas.atlas(),*g,pixels))return false;out={pixels,ItemIconKind::model_icon};return true;
}
}
bool prepare_native_mod_visuals(const NativeModResourceArchive& archive,const NativeModArchiveIdentity& expected,const std::vector<NativeModStateVisualRequest>& states,const std::vector<NativeModItemVisualRequest>& items,ResourceProgress& progress,NativeModVisuals& out){
    const auto* id=archive.identity();if(!id||id->bytes!=expected.bytes||id->sha1!=expected.sha1||id->sha512!=expected.sha512||progress.cancel.load()||states.size()>4096||items.size()>1024||(states.empty()&&items.empty()))return false;
    Dependencies closure{archive,progress,{},{},{}};for(const auto& state:states)if(!closure.block(state.block))return false;for(const auto& item:items)if(!closure.model(item_model(item.item)))return false;NativeModAssetBundle bundle;NativeModVisuals next;if(!bundle.load_selected(archive,closure.selected,progress,next.report.archive)||!next.terrain.initialize())return false;std::set<uint32_t> seen;progress.total.store(uint32_t(states.size()+items.size()));progress.bytes.store(0);unsigned done=0;
    for(const auto& state:states){if(progress.cancel.load()||!stable(state.local_state)||!seen.insert(state.local_state).second||!valid_mod_id(state.block))return false;std::vector<ModSelectedModel> selected;if(!bundle.select_static_models(state.block,state.canonical_properties,selected)||!next.terrain.bind_models(state.local_state,bundle.catalog(),selected,NativeModAssetBundle::raster,&bundle))return false;++next.report.state_models;progress.bytes.store(++done);}
    for(const auto& item:items){if(progress.cancel.load()||!stable(item.local_item)||!valid_mod_id(item.item)||next.icons.count(item.local_item))return false;ItemIconReplacement icon;if(!item_icon(bundle,item_model(item.item),icon))return false;next.icons.emplace(item.local_item,icon);++next.report.item_icons;if(icon.kind==ItemIconKind::flat)++next.report.flat_icons;else ++next.report.model_icons;progress.bytes.store(++done);}
    if(progress.cancel.load())return false;
    next.report.tiles=unsigned(next.terrain.atlas().count());next.report.geometry_elements=unsigned(next.terrain.element_count());
    next.report.retained_bytes_estimate=sizeof(NativeModVisuals)+next.terrain.retained_bytes_estimate()+next.icons.size()*(sizeof(ItemIconOverlay::value_type)+128);
    if(next.report.retained_bytes_estimate>native_mod_visual_retained_cap)return false;
    out=std::move(next);return true;
}
}
