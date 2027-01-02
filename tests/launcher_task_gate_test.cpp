#include "launcher_task_gate.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){using A=LaunchAction;using T=LauncherTask;
    for(auto task:{T::resource,T::store,T::projection,T::version,T::update,T::sound,T::instance,T::inspection,T::fabric_loaders,T::fabric_apis,T::fabric_audit,T::server_model_prepare}){
        assert(allow_launcher_task_action(task,A::none)&&allow_launcher_task_action(task,A::exit_app));
        for(auto action:{A::connect,A::demo,A::account,A::switch_account,A::switch_instance,A::scan_packages,A::download_store,A::delete_instance,A::download_resources,A::select_version,A::save_fabric_profile,A::resolve_fabric_api,A::audit_fabric_profile,A::prepare_server_model_offline,A::save_native_ui_bindings})
            assert(!allow_launcher_task_action(task,action));
    }
    assert(allow_launcher_task_action(T::resource,A::cancel_resources)&&!allow_launcher_task_action(T::resource,A::cancel_store));
    assert(allow_launcher_task_action(T::projection,A::cancel_store)&&allow_launcher_task_action(T::store,A::cancel_store));
    assert(allow_launcher_task_action(T::sound,A::cancel_sound_library)&&allow_launcher_task_action(T::version,A::cancel_versions));
    assert(allow_launcher_task_action(T::inspection,A::cancel_native_mod_inspect));
    assert(allow_launcher_task_action(T::fabric_loaders,A::cancel_fabric_loaders)&&!allow_launcher_task_action(T::fabric_loaders,A::cancel_fabric_apis));
    assert(allow_launcher_task_action(T::fabric_apis,A::cancel_fabric_apis)&&!allow_launcher_task_action(T::fabric_apis,A::cancel_versions));
    assert(allow_launcher_task_action(T::fabric_audit,A::cancel_fabric_audit)&&!allow_launcher_task_action(T::fabric_audit,A::cancel_native_mod_inspect));
    assert(allow_launcher_task_action(T::server_model_prepare,A::cancel_server_model_offline)&&!allow_launcher_task_action(T::server_model_prepare,A::cancel_store));
    assert(allow_launcher_task_action(T::update,A::cancel_app_update)&&allow_launcher_task_action(T::idle,A::connect));
    puts("Exclusive storage worker gate and matching cancellation PASS");
}
