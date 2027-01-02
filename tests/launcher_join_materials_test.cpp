#include "launcher_join_materials.hpp"
#include <cassert>
#include <cstdio>
namespace mc {
namespace {unsigned checks=0,projections=0,roots=0,visuals=0;bool enabled=true,projection_ok=true,managed=true,root_ok=true,cancel_during_read=false,cancel_during_layer=false,bad_digest=false;}
RuntimeAssetSelection select_runtime_assets(const std::string&,const std::string&,const std::atomic<bool>* cancel){++roots;assert(cancel);if(cancel_during_read){const_cast<std::atomic<bool>*>(cancel)->store(true);return {};}RuntimeAssetSelection s;if(root_ok)s.root="neutral";s.managed=managed;s.generation=managed?17:0;s.vft_sha256=managed?std::string(64,'a'):std::string{};return s;}
bool local_package_enabled(const std::string&,const std::string&,bool& out){++checks;out=enabled;return true;}
bool load_selected_local_projection(const std::vector<std::string>&,const std::string&,const std::string&,NativeLayeredInstall& out,const std::atomic<bool>* cancel){++projections;assert(cancel);if(cancel_during_layer){const_cast<std::atomic<bool>*>(cancel)->store(true);return false;}out.visual_root="neutral-layer";out.generation=17;out.vft_sha256=std::string(64,'a');return projection_ok;}
bool prepare_visual_materials(const std::string& root,unsigned generation,const std::atomic<bool>* cancel,std::unique_ptr<PreparedVisualMaterials>& out){++visuals;assert(cancel&&!cancel->load());out=std::make_unique<PreparedVisualMaterials>();out->root=root;out->generation=generation;out->sha256=std::string(64,bad_digest?'b':'a');return true;}
}
int main(){using namespace mc;
    {LauncherJoinMaterialPlan p;p.cancel=true;p.run();assert(p.done&&!p.ok&&!roots);}
    {LauncherJoinMaterialPlan p;p.verified_mapping=false;p.run();assert(p.ok&&p.matches(false,"","",{},{}));assert(!roots);}
    {LauncherJoinMaterialPlan p;p.verified_mapping=true;p.paths={"a.zip"};p.run();assert(!p.ok&&!roots);}
    {LauncherJoinMaterialPlan p;p.verified_mapping=true;root_ok=false;p.run();assert(!p.ok&&roots==1);root_ok=true;}
    {LauncherJoinMaterialPlan p;p.verified_mapping=true;p.paths={"a.zip"};p.names={"a.zip"};enabled=false;p.run();assert(!p.ok&&checks==1&&!projections);enabled=true;}
    {LauncherJoinMaterialPlan p;p.verified_mapping=true;p.paths={"a.zip","b.zip"};p.names=p.paths;managed=false;p.run();assert(!p.ok&&!projections);managed=true;}
    {LauncherJoinMaterialPlan p;p.verified_mapping=true;p.paths={"a.zip"};p.names=p.paths;projection_ok=false;p.run();assert(!p.ok&&projections==1);projection_ok=true;}
    {LauncherJoinMaterialPlan p;p.verified_mapping=true;p.package_root="instance";p.projection_parent="derived";p.paths={"a.zip","b.zip"};p.names=p.paths;p.run();assert(p.ok&&p.projected.visual_root=="neutral-layer"&&p.visual&&p.visual->root=="neutral-layer"&&p.visual->generation==17&&visuals==1);assert(p.matches(true,"instance","derived",p.paths,p.names));assert(!p.matches(true,"other","derived",p.paths,p.names));assert(!p.matches(true,"instance","derived",{"b.zip","a.zip"},p.names));p.cancel=true;assert(!p.matches(true,"instance","derived",p.paths,p.names));}
    {LauncherJoinMaterialPlan p;p.verified_mapping=true;cancel_during_read=true;const auto before=checks;p.run();assert(p.cancel&&p.done&&!p.ok&&checks==before&&p.error=="Preparation cancelled");cancel_during_read=false;}
    {LauncherJoinMaterialPlan p;p.verified_mapping=true;p.paths={"a.zip"};p.names=p.paths;cancel_during_layer=true;const auto before=visuals;p.run();assert(p.cancel&&p.done&&!p.ok&&visuals==before&&p.error=="Preparation cancelled");cancel_during_layer=false;}
    {LauncherJoinMaterialPlan p;p.verified_mapping=true;bad_digest=true;p.run();assert(p.done&&!p.ok&&!p.visual&&p.error=="Native terrain changed after receipt verification");bad_digest=false;}
    puts("PASS cancellable join resource preparation, exact instance/pack order and unsupported/missing/disabled refusal");
}
