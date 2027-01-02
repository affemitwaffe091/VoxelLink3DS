#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace mc {
enum class PreviousSession { fresh,clean,interrupted,unavailable };
class LauncherRecovery {
public:
    explicit LauncherRecovery(std::string path):path_(std::move(path)){}
    PreviousSession begin(uint32_t revision);
    bool finish();
private:
    bool publish(bool clean);
    std::string path_;
    uint32_t revision_=0;uint64_t serial_=0;
    bool started_=false;
};
// No user-supplied strings, endpoints, profile names or tokens enter this log.
enum class MaintenanceEvent:uint8_t {
    startup,previous_interrupted,normal_exit,install_begin,install_ready,
    install_failed,version_refresh,version_failed,update_checked,update_staged,
    update_failed,instance_changed,instance_failed,account_selected,
    certificates_repaired,source_cache_cleared,obsolete_catalogs_cleared,update_history_checked,
    catalog_verified,catalog_unavailable,pack_projection_ready,pack_projection_failed,
    package_archives_verified,package_archives_failed,package_update_applied,package_update_not_applied,
    sound_library_ready,sound_library_failed,online_admitted,connection_failed,connection_cancelled,online_disconnected,catalog_legacy_candidate
};
bool append_maintenance_event(const std::string& path,MaintenanceEvent,uint32_t value=0);
std::vector<std::string> maintenance_log(const std::string& path,size_t limit=64);
}
