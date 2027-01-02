#include "native_module_preference_panel.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){NativeModulePreferenceSpec spec{"sample_native","Sample",{{"enabled","Display","Local only","1",NativePreferenceKind::toggle,0,1,1,{}},{"radius","Radius","Bounded","4",NativePreferenceKind::integer,2,12,2,{}},{"style","Style","Choice","plain",NativePreferenceKind::choice,0,1,1,{{"plain","Plain"},{"compact","Compact"}}}}};NativeModulePreferencePanel panel;
 using K=NativePreferencePanelKey;using A=NativePreferencePanelAction;
 const std::vector<NativePreferenceValue> saved{{spec.module,"radius","5"},{"previous_mod","old","1"}};assert(panel.open({spec},saved)&&panel.rows().size()==4&&panel.rows()[1].invalid&&!panel.rows()[3].editable);
 assert(panel.input(K::next,false)==A::none&&!panel.changed());assert(panel.touch(287,48,true)==A::none&&panel.rows()[0].display=="Off"&&panel.changed());
 panel.input(K::down,true);panel.input(K::next,true);assert(panel.rows()[1].value=="5");panel.input(K::reset,true);assert(panel.rows()[1].value=="4"&&panel.rows()[1].editable);panel.input(K::next,true);assert(panel.rows()[1].value=="6");
 panel.input(K::down,true);panel.input(K::next,true);assert(panel.rows()[2].display=="Compact");panel.input(K::down,true);panel.input(K::reset,true);assert(panel.rows().size()==3);
 assert(panel.input(K::save,true)==A::save&&panel.visible);panel.saved();assert(!panel.changed());
 panel.input(K::previous,true);assert(panel.changed());assert(panel.touch(40,224,true)==A::cancel&&!panel.visible&&panel.editor.draft.empty());
 puts("Native module preference draft panel exact edits, old-value repair, explicit save/reset and cancel PASS");}
