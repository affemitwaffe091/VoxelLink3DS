#include "fabric_profile_editor.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){FabricProfileEditor ui;ui.open({});assert(!ui.changed()&&ui.toggle_enabled()&&ui.draft.enabled&&ui.draft.target_game=="1.21.1"&&ui.can_save()&&!ui.draft.complete_selection());
 assert(ui.catalog({{"1.21.1","","","Target",true},{"26.4.1","","","Other",true}},{{"0.16.0","1.21.1","","Matching",true},{"0.17.0","26.4.1","","Other",true}},{{"0.112.0+1.21.1","1.21.1","0.16.0","Matching",true},{"0.1.0","1.21.1","0.17.0","Wrong loader",true}},{{"module_native","Native","Exact","1.21.1","0.16.0","0.112.0+1.21.1",NativeUiSupport::native_ready,true},{"module_partial","Partial","Only known actions","1.21.1","0.16.0","0.112.0+1.21.1",NativeUiSupport::partial,true},{"module_archive","Archive","Not executable","1.21.1","0.16.0","0.112.0+1.21.1",NativeUiSupport::archive_only,true}}));
 assert(!ui.set_loader("0.17.0")&&ui.set_loader("0.16.0")&&!ui.set_api("0.1.0")&&ui.set_api("0.112.0+1.21.1"));
 assert(ui.draft.complete_selection()&&ui.toggle_module("module_native")&&ui.toggle_module("module_partial")&&!ui.toggle_module("module_archive"));
 assert(!ui.set_target("unverified")&&ui.set_target("26.4.1")&&ui.draft.loader_version.empty()&&ui.draft.api_version.empty()&&ui.draft.modules.empty());
 assert(ui.toggle_enabled()&&!ui.draft.enabled&&ui.can_save());
 NativeFabricProfile saved; saved.enabled=true;saved.target_game="1.21.1";saved.loader_version="0.16.0";saved.api_version="0.112.0+1.21.1";saved.modules={"missing_module"};ui.open(saved);assert(ui.toggle_module("missing_module")&&ui.changed());
 assert(!ui.catalog({{"1.21.1","","","",true},{"1.21.1","","","",true}},{},{},{}));
 puts("Native Fabric draft exact cross-version choices, unsupported archive refusal, missing removal and reset PASS");}
