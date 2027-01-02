#pragma once
#include "native_fabric_profile.hpp"
#include "native_module_ui.hpp"
#include <algorithm>
namespace mc {
// UI model is a draft only. Catalog rows and readiness must be supplied by
// verified launcher/module backends; selecting a target never claims gameplay.
struct FabricVersionOption {std::string value,game,loader,detail;bool eligible=false;};
struct FabricModuleOption {std::string id,label,detail,game,loader,api;NativeUiSupport support=NativeUiSupport::unsupported;bool eligible=false;};
enum class FabricChoicePage : uint8_t {target,loader,api,modules};
struct FabricProfileEditor {
    static constexpr size_t row_cap=1024,module_cap=64;
    NativeFabricProfile saved{},draft{};
    std::vector<FabricVersionOption> targets,loaders,apis;
    std::vector<FabricModuleOption> modules;
    FabricChoicePage choice=FabricChoicePage::target;
    size_t focus=0,offset=0;
    bool active=false;
    void open(const NativeFabricProfile& profile){saved=draft=profile;choice=FabricChoicePage::target;focus=offset=0;active=true;}
    void close(){active=false;saved={};draft={};focus=offset=0;}
    bool changed()const{return active&&!(saved==draft);}
    bool can_save()const{return active&&draft.valid()&&changed();}
    bool toggle_enabled(){if(!active)return false;if(draft.enabled){draft.enabled=false;return true;}if(draft.target_game.empty())draft.target_game="1.21.1";draft.enabled=true;return draft.valid();}
    bool set_target(std::string_view value){
        if(!active||!native_fabric_version_token(value,64))return false;
        const auto row=std::find_if(targets.begin(),targets.end(),[&](const auto& option){return option.eligible&&option.value==value;});
        if(row==targets.end())return false;
        if(draft.target_game!=value){draft.target_game=value;draft.loader_version.clear();draft.api_version.clear();draft.modules.clear();}return true;
    }
    bool set_loader(std::string_view value){
        if(!active||!native_fabric_version_token(value))return false;
        const auto row=std::find_if(loaders.begin(),loaders.end(),[&](const auto& option){return option.eligible&&option.value==value&&option.game==draft.target_game;});
        if(row==loaders.end())return false;
        if(draft.loader_version!=value){draft.loader_version=value;draft.api_version.clear();draft.modules.clear();}return true;
    }
    bool set_api(std::string_view value){
        if(!active||!native_fabric_version_token(value))return false;
        const auto row=std::find_if(apis.begin(),apis.end(),[&](const auto& option){return option.eligible&&option.value==value&&option.game==draft.target_game&&option.loader==draft.loader_version;});
        if(row==apis.end())return false;
        if(draft.api_version!=value){draft.api_version=value;draft.modules.clear();}return true;
    }
    bool selected(std::string_view id)const{return std::find(draft.modules.begin(),draft.modules.end(),id)!=draft.modules.end();}
    bool toggle_module(std::string_view id){
        if(!active)return false;
        auto existing=std::find(draft.modules.begin(),draft.modules.end(),id);
        if(existing!=draft.modules.end()){draft.modules.erase(existing);return true;} // a missing module is always removable.
        if(!draft.complete_selection()||draft.modules.size()>=native_fabric_module_cap||!native_fabric_module_id(id))return false;
        const auto row=std::find_if(modules.begin(),modules.end(),[&](const auto& module){return module.id==id&&module.eligible&&module.game==draft.target_game&&module.loader==draft.loader_version&&module.api==draft.api_version&&(module.support==NativeUiSupport::native_ready||module.support==NativeUiSupport::partial);});
        if(row==modules.end())return false;
        draft.modules.emplace_back(id);return true;
    }
    bool catalog(std::vector<FabricVersionOption> targets_in,std::vector<FabricVersionOption> loaders_in,std::vector<FabricVersionOption> apis_in,std::vector<FabricModuleOption> modules_in){
        if(targets_in.size()>row_cap||loaders_in.size()>row_cap||apis_in.size()>row_cap||modules_in.size()>module_cap)return false;
        auto valid_version=[](const auto& entries){for(size_t i=0;i<entries.size();++i){const auto& row=entries[i];if(!native_fabric_version_token(row.value)||(!row.game.empty()&&!native_fabric_version_token(row.game,64))||(!row.loader.empty()&&!native_fabric_version_token(row.loader))||row.detail.size()>256)return false;for(size_t j=0;j<i;++j)if(row.value==entries[j].value&&row.game==entries[j].game&&row.loader==entries[j].loader)return false;}return true;};
        if(!valid_version(targets_in)||!valid_version(loaders_in)||!valid_version(apis_in))return false;
        for(size_t i=0;i<modules_in.size();++i){const auto& row=modules_in[i];if(!native_fabric_module_id(row.id)||row.label.empty()||row.label.size()>96||row.detail.size()>256||!native_fabric_version_token(row.game,64)||!native_fabric_version_token(row.loader)||!native_fabric_version_token(row.api))return false;for(size_t j=0;j<i;++j)if(row.id==modules_in[j].id)return false;}
        targets=std::move(targets_in);loaders=std::move(loaders_in);apis=std::move(apis_in);modules=std::move(modules_in);focus=offset=0;return true;
    }
};
}
