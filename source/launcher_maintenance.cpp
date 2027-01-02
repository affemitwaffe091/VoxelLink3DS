#include "launcher_maintenance.hpp"
#include "launcher_install.hpp"
#include "launcher_store_transaction.hpp"
#include "auth_trust.hpp"
namespace mc {
void LauncherMaintenanceJob::run(){
    ok=false;exports.clear();updates.clear();removed={};
    switch(operation){
      case MaintenanceOperation::duplicate:
        ok=registry&&recover_store_transaction(registry->packages_path(source))&&registry->duplicate(source,dest,name);break;
      case MaintenanceOperation::retired_cleanup:
        ok=registry&&registry->purge_retired(true);break;
      case MaintenanceOperation::export_instance:
        ok=registry&&recover_store_transaction(registry->packages_path(source))&&registry->export_instance(source,"sdmc:/voxellink-exports",key);
        if(ok)exports=registry->list_exports("sdmc:/voxellink-exports");
        break;
      case MaintenanceOperation::import_instance:
        ok=registry&&registry->import_instance(dest,"sdmc:/voxellink-exports",key,name,true);
        if(ok)exports=registry->list_exports("sdmc:/voxellink-exports");
        break;
      case MaintenanceOperation::list_exports:
        if(registry){exports=registry->list_exports("sdmc:/voxellink-exports");ok=true;}
        break;
      case MaintenanceOperation::clear_source_cache:
        ok=cleanup_native_source_cache("sdmc:/voxellink-downloads","sdmc:/voxellink-versions/26.4.1",true);break;
      case MaintenanceOperation::obsolete_cleanup:{
        // Unknown registry could conceal a selected prior pack. Refuse rather
        // than delete any possibly referenced base while registry is invalid.
        if(!registry||!registry->ready())break;
        std::vector<std::string> parents;
        if(!registry->catalog_projection_parents(parents))break;
        ok=clear_obsolete_native_catalogs("sdmc:/voxellink-versions/26.4.1",true,removed,parents);break;
      }
      case MaintenanceOperation::update_history:
        updates=list_staged_app_updates("sdmc:/voxellink-updates");ok=true;break;
      case MaintenanceOperation::repair_certificates:
#ifdef __3DS__
        ok=repair_embedded_ca_bundle("sdmc:/voxellink-auth-ca.pem",true);
#endif
        break;
    }
    done=true;
}
const char* LauncherMaintenanceJob::success_text()const{
    switch(operation){
      case MaintenanceOperation::duplicate:return "Instance duplicated";
      case MaintenanceOperation::retired_cleanup:return "Retired instance storage removed";
      case MaintenanceOperation::export_instance:return "Local export saved to voxellink-exports";
      case MaintenanceOperation::import_instance:return "Local instance imported";
      case MaintenanceOperation::list_exports:return "Local exports refreshed";
      case MaintenanceOperation::clear_source_cache:return "Cached sources removed; native game data retained";
      case MaintenanceOperation::repair_certificates:return "Reviewed login certificates restored";
      case MaintenanceOperation::obsolete_cleanup:return "Verified obsolete generated catalogs removed";
      case MaintenanceOperation::update_history:return "Locally verified staged CIA history refreshed";
    }
    return "Complete";
}
const char* LauncherMaintenanceJob::failure_text()const{
    switch(operation){
      case MaintenanceOperation::duplicate:return "Duplicate failed; existing data retained";
      case MaintenanceOperation::retired_cleanup:return "Some retired files could not be removed";
      case MaintenanceOperation::export_instance:return "Export failed; original instance retained";
      case MaintenanceOperation::import_instance:return "Import failed; existing instances retained";
      case MaintenanceOperation::list_exports:return "Local export library unavailable";
      case MaintenanceOperation::clear_source_cache:return "Verified native data or cache cleanup unavailable";
      case MaintenanceOperation::repair_certificates:return "Certificate repair failed; previous file retained";
      case MaintenanceOperation::obsolete_cleanup:return "Some obsolete catalogs retained; current data unchanged";
      case MaintenanceOperation::update_history:return "Update history unavailable";
    }
    return "Operation failed";
}
}
