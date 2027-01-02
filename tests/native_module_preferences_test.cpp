#include "native_module_preferences.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){NativeModulePreferenceSpec spec{"sample_native","Sample",{{"enabled","Display","Local only","1",NativePreferenceKind::toggle,0,1,1,{}},{"radius","Radius","Bounded","4",NativePreferenceKind::integer,2,12,2,{}},{"style","Style","Choice","plain",NativePreferenceKind::choice,0,1,1,{{"plain","Plain"},{"compact","Compact"}}}}};assert(spec.valid());
 NativeModulePreferenceEditor editor;assert(editor.set(spec,"enabled","0")&&editor.set(spec,"radius","8")&&editor.set(spec,"style","compact"));assert(!editor.set(spec,"radius","7")&&!editor.set(spec,"radius","+8")&&!editor.set(spec,"radius","08")&&!editor.set(spec,"style","/command")&&!editor.set(spec,"other","1"));
 assert(validate_native_preference_changes({},editor.draft,{spec})&&!validate_native_preference_changes({},editor.draft,{}));auto saved=editor.draft;assert(validate_native_preference_changes(saved,saved,{})&&validate_native_preference_changes(saved,{},{}));
 const auto bytes=serialize_native_preferences(saved);std::vector<NativePreferenceValue> parsed;assert(!bytes.empty()&&parse_native_preferences(bytes,parsed)&&serialize_native_preferences(parsed)==bytes);
 assert(!parse_native_preferences("VLNP1 1\nsample_native style /run\nEND\n",parsed)&&serialize_native_preferences(parsed)==bytes);assert(!parse_native_preferences("VLNP1 2\nsample_native style compact\nsample_native style plain\nEND\n",parsed));
 std::vector<NativePreferenceValue> active;assert(resolve_native_preferences(spec,saved,active)&&active[1].value=="8");assert(editor.reset(spec.module,"radius")&&resolve_native_preferences(spec,editor.draft,active)&&active[1].value=="4");
 auto changed=spec;changed.settings[1].maximum=6;assert(changed.valid()&&!resolve_native_preferences(changed,saved,active)&&active[1].value=="4");
 puts("Native per-instance module preference schema: exact typed bounds, compiled edits, durable roundtrip, obsolete refusal and reset PASS");}
