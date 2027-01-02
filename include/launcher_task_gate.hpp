#pragma once
#include "launcher.hpp"
namespace mc {
// Only one expensive launcher worker can own shared storage/resources.
// View navigation (none) and explicit matching cancellation/Exit are allowed;
// no account switch, network gameplay admission or concurrent mutation.
enum class LauncherTask {idle,resource,store,projection,version,update,sound,instance,inspection,fabric_loaders,fabric_apis,fabric_audit,server_model_prepare};
inline bool allow_launcher_task_action(LauncherTask task,LaunchAction action){
    using A=LaunchAction;using T=LauncherTask;
    if(task==T::idle||action==A::none||action==A::exit_app||action==A::cancel_server_probe)return true;
    switch(task){
        case T::resource:return action==A::cancel_resources;
        case T::store:case T::projection:return action==A::cancel_store;
        case T::version:return action==A::cancel_versions;
        case T::fabric_loaders:return action==A::cancel_fabric_loaders;
        case T::fabric_apis:return action==A::cancel_fabric_apis;
        case T::fabric_audit:return action==A::cancel_fabric_audit;
        case T::server_model_prepare:return action==A::cancel_server_model_offline;
        case T::update:return action==A::cancel_app_update;
        case T::sound:return action==A::cancel_sound_library;
        case T::inspection:return action==A::cancel_native_mod_inspect;
        default:return false;
    }
}
}
