#pragma once
#include "native_module_preferences.hpp"
namespace mc {
// Draft-only launcher panel. Save is an explicit request; the owning instance
// must durably persist validated values before reporting success.
struct NativePreferenceRowView {std::string module,setting,label,description,value,display;bool editable=false,overridden=false,invalid=false;};
enum class NativePreferencePanelKey:uint8_t {none,up,down,previous,next,reset,save,cancel};
enum class NativePreferencePanelAction:uint8_t {none,save,cancel};
class NativeModulePreferencePanel {
    std::vector<NativeModulePreferenceSpec> specs_;
    std::vector<NativePreferenceValue> initial_;
    const NativeModulePreferenceSpec* spec(std::string_view module)const{for(const auto& row:specs_)if(row.module==module)return &row;return nullptr;}
public:
    static constexpr size_t page_size=5;
    NativeModulePreferenceEditor editor;
    size_t selected=0;bool visible=false;
    std::string notice;
    bool open(std::vector<NativeModulePreferenceSpec> specs,const std::vector<NativePreferenceValue>& saved){
        if(!validate_native_preference_changes(saved,saved,specs))return false;
        specs_=std::move(specs);initial_=saved;editor.draft=saved;visible=true;selected=0;notice.clear();return true;
    }
    void close(){visible=false;specs_.clear();initial_.clear();editor.draft.clear();selected=0;notice.clear();}
    std::vector<NativePreferenceRowView> rows()const{
        std::vector<NativePreferenceRowView> out;
        for(const auto& module:specs_)for(const auto& setting:module.settings){
            NativePreferenceRowView row{module.module,setting.id,setting.label,setting.description,setting.default_value,{},true,false,false};
            for(const auto& saved:editor.draft)if(saved.module==row.module&&saved.setting==row.setting){row.value=saved.value;row.overridden=true;break;}
            if(!setting.accepts(row.value)){row.invalid=true;row.editable=false;row.display="Incompatible saved value";}
            else if(setting.kind==NativePreferenceKind::toggle)row.display=row.value=="1"?"On":"Off";
            else if(setting.kind==NativePreferenceKind::choice){for(const auto& c:setting.choices)if(c.value==row.value)row.display=c.label;}
            else row.display=row.value;
            out.push_back(std::move(row));
        }
        for(const auto& saved:editor.draft){const auto* module=spec(saved.module);if(!module||!module->find(saved.setting))out.push_back({saved.module,saved.setting,saved.setting,"Compiled setting unavailable",saved.value,"Retained, not applied",false,true,true});}
        return out;
    }
    bool changed()const{return serialize_native_preferences(initial_)!=serialize_native_preferences(editor.draft);}
    void saved(){if(visible){initial_=editor.draft;notice="Preferences saved";}}
    NativePreferencePanelAction input(NativePreferencePanelKey key,bool explicit_input){
        if(!visible||!explicit_input)return NativePreferencePanelAction::none;
        if(key==NativePreferencePanelKey::cancel){close();return NativePreferencePanelAction::cancel;}
        if(key==NativePreferencePanelKey::save)return changed()&&validate_native_preference_changes(initial_,editor.draft,specs_)?NativePreferencePanelAction::save:NativePreferencePanelAction::none;
        const auto all=rows();if(all.empty()){selected=0;return NativePreferencePanelAction::none;}selected=std::min(selected,all.size()-1);
        if(key==NativePreferencePanelKey::up||key==NativePreferencePanelKey::down){selected=size_t(std::clamp(int(selected)+(key==NativePreferencePanelKey::up?-1:1),0,int(all.size()-1)));return NativePreferencePanelAction::none;}
        const auto& row=all[selected];
        if(key==NativePreferencePanelKey::reset){if(editor.reset(row.module,row.setting))notice="Saved override removed from draft";const auto count=rows().size();selected=count?std::min(selected,count-1):0;return NativePreferencePanelAction::none;}
        if((key!=NativePreferencePanelKey::previous&&key!=NativePreferencePanelKey::next)||!row.editable)return NativePreferencePanelAction::none;
        const auto* module=spec(row.module);const auto* setting=module?module->find(row.setting):nullptr;if(!setting)return NativePreferencePanelAction::none;
        std::string next;const int dir=key==NativePreferencePanelKey::previous?-1:1;
        if(setting->kind==NativePreferenceKind::toggle)next=row.value=="1"?"0":"1";
        else if(setting->kind==NativePreferenceKind::choice){size_t pos=0;for(size_t i=0;i<setting->choices.size();++i)if(setting->choices[i].value==row.value)pos=i;const auto n=setting->choices.size();next=setting->choices[(pos+(dir<0?n-1:1))%n].value;}
        else{int32_t old=0;const auto r=std::from_chars(row.value.data(),row.value.data()+row.value.size(),old);if(r.ec!=std::errc{})return NativePreferencePanelAction::none;const int64_t value=int64_t(old)+int64_t(dir)*setting->step;
            if(value<setting->minimum||value>setting->maximum)return NativePreferencePanelAction::none;
            next=std::to_string(value);}
        if(next!=row.value&&editor.set(*module,row.setting,next))notice="Preference draft updated";
        return NativePreferencePanelAction::none;
    }
    NativePreferencePanelAction touch(int x,int y,bool explicit_edge){
        if(!visible||!explicit_edge||x<0||x>=320||y<0||y>=240)return NativePreferencePanelAction::none;
        if(y>=208)return input(x<105?NativePreferencePanelKey::cancel:x<213?NativePreferencePanelKey::reset:NativePreferencePanelKey::save,true);
        const auto all=rows();if(all.empty())return NativePreferencePanelAction::none;selected=std::min(selected,all.size()-1);
        if(y>=183&&y<207){selected=size_t(std::clamp(int(selected)+(x<160?-5:5),0,int(all.size()-1)));return NativePreferencePanelAction::none;}
        if(y>=34&&y<179){const size_t row=selected/page_size*page_size+size_t((y-34)/29);if(row<all.size()){selected=row;if(x>=232)return input(x<272?NativePreferencePanelKey::previous:NativePreferencePanelKey::next,true);}}
        return NativePreferencePanelAction::none;
    }
};
}
