#pragma once
#include "mod_material.hpp"
#include "resource_download.hpp"
#include "native_mod_resource_archive.hpp"
#include <set>
namespace mc {
struct NativeModAssetReport {
    unsigned archive_entries=0,ignored_entries=0,textures=0,resampled_textures=0,unsupported_textures=0,models=0,unsupported_models=0,variants=0,unsupported_variants=0,bindable_variants=0,cardinal_variants=0,weighted_groups=0,multipart_blocks=0,advanced_unsupported=0,precise_models=0,rotated_elements=0,conservative_unculled_faces=0;
    uint64_t decoded_bytes=0;
};
// Explicitly authorized local archive -> inert, bounded native data catalog.
// This neither runs Java classes, installs mods, nor invents wire state IDs.
// Game rendering must use an independently negotiated factual state mapping.
class NativeModAssetBundle {
    struct Test {std::string key;std::vector<std::string> values;bool negated=false;};
    using Clause=std::vector<Test>;
    struct Choice {ModSelectedModel model;unsigned weight=1;};
    struct Rule {std::vector<Clause> any;std::vector<Choice> choices;};
    struct BlockRules {bool multipart=false;std::vector<Rule> rules;};
    std::map<std::string,BlockRules,std::less<>> advanced_;
    ModAssetCatalog catalog_;std::map<std::string,ModTexturePixels,std::less<>> pixels_;
    bool load_impl(const NativeModResourceArchive&,const std::set<std::string,std::less<>>*,ResourceProgress&,NativeModAssetReport&);
    bool select_impl(std::string_view,std::string_view,int32_t,int32_t,int32_t,bool,std::vector<ModSelectedModel>&)const;
public:
    bool load(const std::string& archive,bool explicitly_authorized,ResourceProgress&,NativeModAssetReport&);
    bool load(const NativeModResourceArchive&,ResourceProgress&,NativeModAssetReport&);
    // Explicit model/texture/blockstate dependency closure, no eager load of unrelated mod resources.
    bool load_selected(const NativeModResourceArchive&,const std::set<std::string,std::less<>>&,ResourceProgress&,NativeModAssetReport&);
    // Deterministic independent coordinate selection for inert native data.
    // Weighted distribution does not claim the original Java RNG algorithm.
    bool select_models(std::string_view block,std::string_view canonical_properties,int32_t x,int32_t y,int32_t z,std::vector<ModSelectedModel>& out)const;
    // A worker-local static projection may not choose one arbitrary weighted
    // branch and advertise all coordinate-dependent states as supported.
    bool select_static_models(std::string_view block,std::string_view canonical_properties,std::vector<ModSelectedModel>& out)const;
    const ModAssetCatalog& catalog()const{return catalog_;}
    static bool raster(const ModTexture&,ModTexturePixels&,void* bundle);
};
}
