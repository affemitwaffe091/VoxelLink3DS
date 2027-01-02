#include "launcher.hpp"
#include <algorithm>
#ifdef __3DS__
#include <3ds.h>
#endif

namespace mc {
std::vector<std::string> Launcher::fabric_targets()const{
    std::vector<std::string> out;
    auto add=[&](std::string value){if(out.size()<FabricProfileEditor::row_cap&&native_fabric_version_token(value,64)&&std::find(out.begin(),out.end(),value)==out.end())out.push_back(std::move(value));};
    // Deliberate preparation preference, not an installed/playable adapter.
    add("1.21.1");if(!fabric_editor.draft.target_game.empty())add(fabric_editor.draft.target_game);if(!controls.fabric.target_game.empty())add(controls.fabric.target_game);
    for(const auto& version:versions)if(version.kind==VersionKind::release&&(version.id.rfind("1.21",0)==0||version.id.rfind("26.",0)==0))add(version.id);
    return out;
}
std::vector<size_t> Launcher::visible_fabric_loaders()const{
    std::vector<size_t> out;if(fabric_loader_target!=fabric_editor.draft.target_game)return out;for(size_t i=0;i<fabric_loaders.size();++i)if(!fabric_stable_only||fabric_loaders[i].stable)out.push_back(i);return out;
}
std::vector<size_t> Launcher::visible_fabric_apis()const{
    std::vector<size_t> out;if(fabric_api_target!=fabric_editor.draft.target_game)return out;for(size_t i=0;i<fabric_apis.size();++i)if(!fabric_stable_only||fabric_apis[i].stable)out.push_back(i);return out;
}
std::vector<FabricModuleOption> Launcher::fabric_module_rows()const{
    std::vector<FabricModuleOption> out;
    const auto& d=fabric_editor.draft;
    for(const auto& module:fabric_module_choices)if(module.game==d.target_game&&module.loader==d.loader_version&&module.api==d.api_version)out.push_back(module);
    for(const auto& id:d.modules)if(std::none_of(out.begin(),out.end(),[&](const auto& module){return module.id==id;}))out.push_back({id,id,"Missing matching compiled module",d.target_game,d.loader_version,d.api_version,NativeUiSupport::unsupported,false});
    return out;
}
bool Launcher::refresh_fabric_editor_choices(){
    std::vector<FabricVersionOption> target_rows,loader_rows,api_rows;
    const auto& d=fabric_editor.draft;for(const auto& id:fabric_targets())target_rows.push_back({id,"","","Preparation target",true});
    if(fabric_loader_target==d.target_game)for(const auto& item:fabric_loaders)loader_rows.push_back({item.version,d.target_game,"",item.stable?"Stable metadata":"Preview metadata",true});
    if(fabric_api_target==d.target_game&&!d.loader_version.empty())for(const auto& item:fabric_apis)api_rows.push_back({item.file.title,d.target_game,d.loader_version,"Listed for target; audit dependencies",true});
    return fabric_editor.catalog(std::move(target_rows),std::move(loader_rows),std::move(api_rows),fabric_module_rows());
}
void Launcher::open_fabric_profile(){fabric_editor.open(controls.fabric);fabric_selected=fabric_audit_offset=0;fabric_stable_only=true;focus=0;page=LaunchPage::fabric_profile;notice.clear();}
bool Launcher::fabric_api_installable()const{
    const auto& p=controls.fabric;if(!p.complete_selection()||fabric_editor.changed()||fabric_api_target!=p.target_game||fabric_api_busy)return false;
    return std::any_of(fabric_apis.begin(),fabric_apis.end(),[&](const auto& api){return api.file.title==p.api_version;});
}
std::vector<Launcher::NativeBindingRow> Launcher::native_binding_rows()const{
    std::vector<NativeBindingRow> out;
    for(const auto& module:native_ui_modules){
        if(!module.valid()||(module.support!=NativeUiSupport::native_ready&&module.support!=NativeUiSupport::partial))continue;
        for(const auto& action:module.actions){
            if(!action.supported||action.kind==NativeUiActionKind::choice)continue;
            if(action.context==NativeUiContext::authenticated_world&&std::find(controls.fabric.modules.begin(),controls.fabric.modules.end(),module.id)==controls.fabric.modules.end())continue;
            uint16_t usage=0;for(const auto& saved:native_binding_draft.draft)if(saved.module==module.id&&saved.action==action.id)usage=saved.hid_usage;
            if(out.size()<192&&std::none_of(out.begin(),out.end(),[&](const auto& row){return row.module==module.id&&row.action==action.id;}))out.push_back({module.id,action.id,action.label,usage,true});
        }
    }
    for(const auto& saved:native_binding_draft.draft)if(std::none_of(out.begin(),out.end(),[&](const auto& row){return row.module==saved.module&&row.action==saved.action;}))out.push_back({saved.module,saved.action,saved.action,saved.hid_usage,false});
    return out;
}
bool Launcher::native_binding_changed()const{
    const auto& a=controls.native_ui_bindings;const auto& b=native_binding_draft.draft;
    if(a.size()!=b.size())return true;
    for(size_t i=0;i<a.size();++i)if(a[i].module!=b[i].module||a[i].action!=b[i].action||a[i].hid_usage!=b[i].hid_usage)return true;
    return false;
}
void Launcher::open_native_bindings(LaunchPage from){
    native_binding_return=from;native_binding_draft.draft=controls.native_ui_bindings;native_binding_selected=0;
    const auto rows=native_binding_rows();native_binding_usage=rows.empty()||!rows[0].usage?extension_keys[0].usage:rows[0].usage;page=LaunchPage::native_module_bindings;notice.clear();
}
bool Launcher::assign_native_binding(const NativeBindingRow& row){
    if(!row.assignable)return false;
    for(const auto& module:native_ui_modules)if(module.id==row.module)return native_binding_draft.assign(module,row.action,native_binding_usage);
    return false;
}
void Launcher::apply_profile_store_filter(){
    if(store_kind==StoreKind::resourcepack){store_filter.game=version_name;store_filter.loader.clear();}
    else if(controls.fabric.enabled&&native_fabric_version_token(controls.fabric.target_game,64)){store_filter.game=controls.fabric.target_game;store_filter.loader="fabric";store_loader_index=1;}
    else store_filter.game=version_name;
}

using K=LaunchKey;
using P=LaunchPage;
using A=LaunchAction;
namespace {bool inspectable_java(const LocalPackage& p){return p.valid&&p.enabled&&(p.kind==PackageKind::fabric||p.kind==PackageKind::quilt||p.kind==PackageKind::forge||p.kind==PackageKind::neoforge);} }
const ServerProfile* Launcher::current()const{
    return selected<servers.entries().size()?&servers.entries()[selected]:nullptr;
}
std::vector<size_t> Launcher::visible_versions()const{
    std::vector<size_t> visible;
    visible.reserve(versions.size());
    for(size_t i=0;i<versions.size();++i)
        if((!playable_only||versions[i].playable())&&(!releases_only||versions[i].kind==VersionKind::release)&&
           (version_query.empty()||versions[i].id.find(version_query)!=std::string::npos))visible.push_back(i);
    return visible;
}
std::vector<size_t> Launcher::pack_stack_sources()const{
    std::vector<size_t> result;
    for(size_t i=0;i<packages.size();++i){
        const auto& p=packages[i];
        if(p.kind!=PackageKind::resource||!p.valid||!p.enabled||!valid_resource_selection(p.filename)||p.filename.empty())continue;
        if(std::none_of(pack_stack_candidate.begin(),pack_stack_candidate.end(),[&](const auto& n){return same_pack_name(n,p.filename);}))result.push_back(i);
    }
    return result;
}
bool Launcher::pack_stack_candidate_valid()const{
    if(!valid_resource_stack(pack_stack_candidate))return false;
    return std::all_of(pack_stack_candidate.begin(),pack_stack_candidate.end(),[&](const auto& name){
        return std::any_of(packages.begin(),packages.end(),[&](const auto& p){return p.filename==name&&p.kind==PackageKind::resource&&p.enabled&&p.valid;});
    });
}
void Launcher::open_pack_stack(){
    pack_stack_candidate=pack_stack;pack_stack_selected=pack_stack_candidate.empty()?0:pack_stack_candidate.size()-1;
    pack_stack_source=0;pack_stack_review=pack_stack_review_ready=false;
    const auto sources=pack_stack_sources();
    auto found=std::find(sources.begin(),sources.end(),package_selected);
    if(found!=sources.end())pack_stack_source=size_t(found-sources.begin());
    page=P::local_pack_stack;notice.clear();
}
bool Launcher::removable_version(std::string_view id)const{
    if(id.empty()||!installed_versions.count(std::string(id)))return false;
    for(unsigned i=0;i<instance_count;++i)if(instance_present[i]&&instance_versions[i]==id)return false;
    return true;
}
void Launcher::server_check(const std::string& id,LauncherServerCheck result){
    // Tie a result to the actual profile address. No status request is
    // persisted or triggered by listing saved servers.
    auto* entry=servers.find(id);
    if(!entry||result.endpoint!=endpoint_text(entry->endpoint))return;
    if(server_checks.size()>=64&&server_checks.find(id)==server_checks.end())server_checks.erase(server_checks.begin());
    server_checks[id]=std::move(result);
}
const LauncherServerCheck* Launcher::current_server_check()const{
    const auto* server=current();if(!server)return nullptr;
    const auto it=server_checks.find(server->id);return it!=server_checks.end()&&it->second.endpoint==endpoint_text(server->endpoint)?&it->second:nullptr;
}
std::vector<std::string> Launcher::server_description_lines()const{
    const auto* check=current_server_check();if(!check||!check->ok||check->status.description.empty())return {};
    return book_page_lines(ui_safe_multiline(check->status.description,4096),48);
}
void Launcher::saved_profile(bool saved,const std::string& id){
    page=P::servers;server_checks.erase(id);
    for(size_t i=0;i<servers.entries().size();++i)
        if(servers.entries()[i].id==id)selected=i;
    notice=saved?"Server saved":"Temporary server - SD save failed";
}
void Launcher::connection_error(std::string text,std::string endpoint,bool retry){
    if(text.size()>8192){text=std::string(ui_prefix(text,2048));text+="\n[Message exceeds display limit]";}
    connection_error_text=std::move(text);connection_error_endpoint=ui_safe_line(endpoint,260);
    connection_retry_available=retry;connection_error_offset=0;page=P::connection_error;
}
std::vector<std::string> Launcher::connection_error_lines()const{
    std::string text=connection_error_endpoint;
    if(!text.empty())text+="\n\n";
    text+=connection_error_text.empty()?"Connection ended.":connection_error_text;
    return book_page_lines(text,47);
}
void Launcher::open_extension_key_picker(LaunchPage from,uint16_t usage){
    if(from!=P::extension_bindings&&from!=P::native_module_bindings)return;
    key_picker_return=from;key_picker_usage=usage;key_picker_extra=std::any_of(extension_extra_keys.begin(),extension_extra_keys.end(),[&](const auto& key){return key.usage==usage;});
    page=P::extension_key_picker;
}
LaunchAction Launcher::input(K k,int x,int y){
    if(k==K::none)return A::none;
    const bool tap=k==K::touch;
    if(tap&&(x<0||x>=320||y<0||y>=240))return A::none;
    auto hit=[&](int a,int b,int w,int h){return tap&&x>=a&&x<a+w&&y>=b&&y<b+h;};
    const bool back=k==K::b||hit(8,5,58,25);
    const int dy=(k==K::down)-(k==K::up);
    const int dx=(k==K::right)-(k==K::left);
    if(page==P::server_details){
        if(back||!current()){page=P::servers;return A::none;}
        if(k==K::select||hit(10,195,146,38)){
            if(server_probe_busy)return A::cancel_server_probe;
            if(current()->edition==ServerEdition::java&&current()->purpose==ServerPurpose::normal)return A::probe_server;
            return A::none;
        }
        if(k==K::a||hit(164,195,146,38)){if(current()->edition==ServerEdition::java)return A::connect;return A::none;}
        const auto count=server_description_lines().size();const int maximum=int(count>6?count-6:0);
        int delta=dy;if(dx)delta=dx*6;
        if(hit(10,166,146,25))delta=-6;else if(hit(164,166,146,25))delta=6;
        server_detail_offset=size_t(std::clamp(int(server_detail_offset)+delta,0,maximum));return A::none;
    }
    if(page==P::connection_error){
        if(back||hit(0,200,94,34)){page=P::servers;return A::none;}
        if((k==K::a||hit(200,200,120,34))&&connection_retry_available)return A::retry_connection;
        const auto count=connection_error_lines().size();const int maximum=int(count>18?count-18:0);
        int delta=dy;
        if(hit(96,200,50,34))delta=-18;else if(hit(148,200,50,34))delta=18;
        if(dx)delta=dx*18;
        connection_error_offset=size_t(std::clamp(int(connection_error_offset)+delta,0,maximum));return A::none;
    }
    if(page==P::skin_parts){
        if(back){page=P::online_preferences;focus=5;return A::none;}
        focus=std::clamp(focus+dy,0,6);
        if(hit(10,36,300,140))focus=(y-36)/20;
        if(k==K::x||hit(10,190,126,36))controls.online.skin_parts=0x7f;
        else if(k==K::y||hit(144,190,166,36))return A::save_controls;
        else if(k==K::a||dx||hit(10,36,300,140))controls.online.skin_parts^=uint8_t(1u<<focus);
        return A::none;
    }
    if(page==P::online_preferences){
        if(back){page=P::settings;focus=0;return A::none;}
        auto& prefs=controls.online;focus=std::clamp(focus+dy,0,7);
        int delta=dx;
        if(hit(10,36,300,144)){focus=(y-36)/18;delta=x<150?0:x<230?-1:1;if(focus==5)delta=1;}
        if(k==K::a)delta=1;
        if(k==K::x||hit(10,200,126,34))prefs=OnlinePreferences{};
        else if(k==K::y||hit(144,200,166,34))return A::save_controls;
        else if(delta)switch(focus){
        case 0:prefs.server_distance=uint8_t(std::clamp(int(prefs.server_distance)+delta,2,12));break;
        case 1:prefs.chat_visibility=uint8_t((int(prefs.chat_visibility)+delta+3)%3);break;
        case 2:prefs.chat_colors=!prefs.chat_colors;break;
        case 3:prefs.main_hand^=1;break;
        case 4:prefs.particles=uint8_t((int(prefs.particles)+delta+3)%3);break;
        case 5:page=P::skin_parts;focus=0;break;
        case 6:prefs.text_filtering=!prefs.text_filtering;break;
        case 7:prefs.allows_listing=!prefs.allows_listing;break;
        }
        return A::none;
    }
    if(page==P::extension_key_picker){
        if(back){page=key_picker_return;return A::none;}
        if(k==K::y||hit(232,5,80,25)){key_picker_extra=!key_picker_extra;key_picker_usage=key_picker_extra?extension_extra_keys.front().usage:extension_keys.front().usage;return A::none;}
        if(k==K::left||k==K::right||k==K::up||k==K::down){
            key_picker_usage=cycle_extension_usage(key_picker_usage,(dx?dx:dy));
            key_picker_extra=std::any_of(extension_extra_keys.begin(),extension_extra_keys.end(),[&](const auto& key){return key.usage==key_picker_usage;});return A::none;
        }
        uint16_t tapped=0;
        auto find_key=[&](const auto& keys){for(const auto& key:keys)if(hit(key.rect.x,key.rect.y,key.rect.w,key.rect.h))tapped=key.usage;};
        if(key_picker_extra)find_key(extension_extra_keys);else find_key(extension_keys);
        if(tapped)key_picker_usage=tapped;
        if(tapped||k==K::a||hit(170,207,140,28)){
            if(key_picker_return==P::native_module_bindings)native_binding_usage=key_picker_usage;
            else if(key_picker_return==P::extension_bindings&&extension_selected<controls.input.layout.extension_shortcuts.size())controls.input.layout.extension_shortcuts[extension_selected]=key_picker_usage;
            page=key_picker_return;
        }return A::none;
    }
    if(page==P::native_module_bindings){
        if(back){const bool changed=native_binding_changed();native_binding_draft.draft.clear();page=native_binding_return;notice=changed?"Unsaved key bindings discarded":"";return A::none;}
        const auto rows=native_binding_rows();
        if(!rows.empty()){
            const size_t previous=std::min(native_binding_selected,rows.size()-1);
            int selected=int(previous)+dy;
            if(hit(10,36,300,125))selected=int(previous/5)*5+(y-36)/25;
            native_binding_selected=size_t(std::clamp(selected,0,int(rows.size()-1)));
            const auto& row=rows[native_binding_selected];if(previous!=native_binding_selected)native_binding_usage=row.usage?row.usage:extension_keys[0].usage;
            const int delta=dx?dx:hit(10,161,92,20)?-1:hit(218,161,92,20)?1:0;
            if(delta)native_binding_usage=cycle_extension_usage(native_binding_usage,delta);
            if(hit(104,161,112,20)&&row.assignable){open_extension_key_picker(P::native_module_bindings,native_binding_usage);return A::none;}
            if(k==K::a||hit(10,194,96,34)){notice=assign_native_binding(row)?"Key binding draft updated":"Action unavailable or key already assigned";return A::none;}
            if(k==K::x||hit(112,194,96,34)){notice=native_binding_draft.remove(row.module,row.action)?"Binding removed from draft":"No binding to remove";return A::none;}
        }else native_binding_selected=0;
        if(k==K::y||hit(214,194,96,34))return native_binding_changed()&&valid_native_ui_bindings(native_binding_draft.draft)?A::save_native_ui_bindings:A::none;
        return A::none;
    }
    if(page==P::extension_bindings){
        if(k==K::select||hit(232,5,80,25)){open_native_bindings(P::extension_bindings);return A::none;}
        auto& keys=controls.input.layout.extension_shortcuts;
        if(back){page=P::bindings;return A::none;}
        if(dy)extension_selected=unsigned(std::clamp(int(extension_selected)+dy,0,int(keys.size())-1));
        if(hit(10,36,300,120))extension_selected=unsigned(std::min<size_t>(keys.size()-1,extension_selected/6*6+(y-36)/20));
        if(k==K::y||hit(10,192,146,35)){open_extension_key_picker(P::extension_bindings,keys[extension_selected]);return A::none;}
        if(k==K::x||hit(164,192,146,35))keys=default_extension_shortcuts;
        else if(k==K::a||dx){
            keys[extension_selected]=cycle_extension_usage(keys[extension_selected],dx);
        }
        return A::none;
    }
    if(page==P::bindings){
        auto& layout=controls.input.layout;
        if(back){page=P::settings;focus=0;return A::none;}
        if(k==K::account||hit(232,5,80,25)){page=P::extension_bindings;extension_selected=0;return A::none;}
        if(hit(10,36,300,120)){unsigned i=(binding_selected/6)*6+unsigned((y-36)/20);binding_selected=std::min<unsigned>(12,i);}
        if(dy)binding_selected=unsigned(std::clamp(int(binding_selected)+dy,0,12));
        if(dx||k==K::a||hit(10,160,146,25)){
            const unsigned key=unsigned((int(layout.bindings[binding_selected])+(dx<0?12:1))%13);
            layout.assign(binding_selected,key);
        }else if(k==K::x||hit(164,160,146,25)){layout.bindings=ControlLayout{}.bindings;controls.input.swap_jump_sneak=false;}
        else if(k==K::edit||hit(10,190,96,35)){page=P::touch_layout;touch_selected=0;touch_drag=false;}
        else if(k==K::y||hit(110,190,98,35))layout.sprint_toggle=!layout.sprint_toggle;
        else if(k==K::select||hit(212,190,98,35))layout.sneak_toggle=!layout.sneak_toggle;
        return A::none;
    }
    if(page==P::touch_layout){
        auto& layout=controls.input.layout;
        if(back||hit(10,204,98,30)){page=P::bindings;touch_drag=false;return A::none;}
        if(k==K::x||hit(112,204,96,30)){layout.touch=default_touch_layout;touch_drag=false;}
        else if(k==K::select||hit(212,204,98,30))touch_resize=!touch_resize;
        else if(k==K::y)touch_selected=(touch_selected+1)%layout.touch.size();
        else if(tap&&y>=32&&y<152){
            for(unsigned i=0;i<layout.touch.size();++i)if(layout.touch[i].contains(x,y-32)){
                touch_selected=i;touch_drag=true;drag_x=x;drag_y=y;drag_origin=layout.touch[i];break;
            }
        }else if(dx||dy){
            auto r=layout.touch[touch_selected];
            if(touch_resize){r.w+=2*dx;r.h+=2*dy;}else{r.x+=2*dx;r.y+=2*dy;}
            layout.edit(touch_selected,r);
        }
        return A::none;
    }
    if(page==P::connecting)return (k==K::b||hit(12,188,296,36))?A::cancel_probe:A::none;
    if(page==P::keyboard||page==P::store_search||page==P::instance_rename||page==P::version_search||page==P::server_rename){
        const bool version_search=page==P::version_search;
        const bool search=page==P::store_search||version_search;
        const bool rename=page==P::instance_rename;
        const bool server_rename=page==P::server_rename;
        if(!search&&!rename&&!server_rename&&hit(128,176,64,24)){
            // Dedicated port separator mirrors the existing symbol key.
            bool letters=!keyboard.symbols();
            if(letters)keyboard.touch(70,180);
            keyboard.touch(6*32+16,116);
            if(letters)keyboard.touch(70,180);
        }else if(hit(217,0,103,24))keyboard.cancel();
        else if(tap)keyboard.touch(x,y);
        else if(k==K::b)keyboard.cancel();
        else if(k==K::a)keyboard.accept();
        else if(k==K::x)keyboard.backspace();
        else if(k==K::left)keyboard.move_caret(-1);
        else if(k==K::right)keyboard.move_caret(1);
        else if(k==K::y)keyboard.touch(70,180);
        if(keyboard.state()!=KeyboardState::editing){
            if(server_rename){
                if(keyboard.state()==KeyboardState::accepted&&!editor.accept_name(keyboard)){
                    notice="Use 1-28 printable characters, no edge spaces";keyboard.open(KeyboardPurpose::instance_name,keyboard.text());return A::none;
                }
                keyboard.close();page=P::editor;notice.clear();return A::none;
            }
            if(rename){
                if(keyboard.state()==KeyboardState::accepted){
                    if(!valid_instance_name(keyboard.text())){
                        notice="Name must be 1-28 characters, no edge spaces";
                        keyboard.open(KeyboardPurpose::instance_name,keyboard.text());return A::none;
                    }
                    instance_name_draft=keyboard.text();
                    keyboard.close();page=P::instances;notice.clear();return instance_draft_action;
                }
                keyboard.close();page=P::instances;notice.clear();return A::none;
            }
            if(version_search){
                if(keyboard.state()==KeyboardState::accepted)version_query=keyboard.text();
                keyboard.close();page=P::versions;notice.clear();return A::none;
            }
            if(search){
                bool accepted=keyboard.state()==KeyboardState::accepted;
                if(accepted){store_query=keyboard.text();store_offset=0;store_projects.clear();store_selected=0;}
                keyboard.close();page=P::store;notice.clear();
                return accepted?A::browse_store:A::none;
            }
            if(keyboard.state()==KeyboardState::accepted&&!editor.accept_endpoint(keyboard)){
                notice="Invalid address - check host and port";
                keyboard.open(KeyboardPurpose::endpoint,keyboard.text());
            }else{
                keyboard.close();page=P::editor;notice.clear();
            }
        }else notice.clear();
        return A::none;
    }
    if(page==P::remove_server){
        if(back||hit(10,185,146,40)){page=P::editor;return A::none;}
        if(k==K::a||hit(164,185,146,40))return A::remove_profile;
        return A::none;
    }
    if(page==P::editor){
        if(back){editor.cancel();page=P::servers;notice.clear();}
        else if(k==K::a||hit(10,36,300,36)){
            if(editor.begin_endpoint(keyboard)){page=P::keyboard;notice.clear();}
        }else if(hit(232,76,78,30)){editor.clear_name();notice.clear();}
        else if(k==K::select||hit(10,76,218,30)){
            if(editor.begin_name(keyboard)){page=P::server_rename;notice.clear();}
        }else if(k==K::x||hit(10,111,300,28)){
            if(!editor.set_mapping_assumption(true))notice="Enter an address first";
        }else if((k==K::edit||hit(10,157,300,27))&&servers.find(editor.draft().id)){
            page=P::remove_server;
        }else if(k==K::y||hit(10,189,300,38)){
            if(editor.ready())return A::save_profile;
            notice="Enter an address first";
        }
        return A::none;
    }
    if(page==P::local_pack_stack){
        if(texture_projection_busy)return (back||hit(10,192,300,35))?A::cancel_store:A::none;
        if(back){page=P::packages;pack_stack_candidate.clear();pack_stack_review=pack_stack_review_ready=false;notice.clear();return A::none;}
        if(k==K::select||hit(232,5,80,25)){pack_stack_candidate.clear();pack_stack_selected=pack_stack_source=0;return A::none;}
        if(!pack_stack_candidate.empty()){
            int pos=int(pack_stack_selected)+dy;
            if(hit(10,36,300,92))pos=(y-36)/23;
            pack_stack_selected=size_t(std::clamp(pos,0,int(pack_stack_candidate.size())-1));
            const int direction=dx?dx:hit(234,36,36,92)?-1:hit(270,36,40,92)?1:0;
            if(direction){
                const int to=std::clamp(int(pack_stack_selected)+direction,0,int(pack_stack_candidate.size())-1);
                std::swap(pack_stack_candidate[pack_stack_selected],pack_stack_candidate[size_t(to)]);pack_stack_selected=size_t(to);
            }
        }
        auto sources=pack_stack_sources();
        if(!sources.empty()){
            int pos=int(pack_stack_source)+(k==K::edit||hit(264,132,46,26))-(k==K::account||hit(10,132,46,26));
            pack_stack_source=size_t(std::clamp(pos,0,int(sources.size())-1));
        }
        if(k==K::y||hit(10,161,146,22)){
            if(sources.empty()){notice="No other compatible enabled pack";return A::none;}
            if(pack_stack_candidate.size()>=resource_pack_stack_cap){notice="Maximum four local packs";return A::none;}
            pack_stack_candidate.push_back(packages[sources[pack_stack_source]].filename);pack_stack_selected=pack_stack_candidate.size()-1;pack_stack_source=0;notice.clear();return A::none;
        }
        if(k==K::x||hit(164,161,146,22)){
            if(!pack_stack_candidate.empty()){pack_stack_candidate.erase(pack_stack_candidate.begin()+pack_stack_selected);pack_stack_selected=pack_stack_candidate.empty()?0:std::min(pack_stack_selected,pack_stack_candidate.size()-1);pack_stack_source=0;}
            notice.clear();return A::none;
        }
        if(k==K::a||hit(10,192,300,35)){
            if(!pack_stack_candidate_valid()){notice="Remove missing or disabled packs first";return A::none;}
            pack_stack_review=true;pack_stack_review_ready=false;notice.clear();return A::review_pack_stack;
        }
        return A::none;
    }
    if(page==P::texture_confirm){
        if(texture_projection_busy)return (back||hit(10,192,300,35))?A::cancel_store:A::none;
        if(back){page=pack_stack_review?P::local_pack_stack:P::packages;pack_stack_review_ready=false;notice.clear();}
        else if(k==K::a||hit(10,192,300,35)){
            if(pack_stack_review)return pack_stack_review_ready?A::save_pack_stack:A::none;
            return A::save_texture;
        }
        return A::none;
    }
    if(page==P::pack_confirm){
        if(!store_busy&&(k==K::y||hit(10,110,300,28))){pack_include_optional=!pack_include_optional;return A::plan_pack;}
        if(store_busy){if(back||hit(10,192,300,35))return A::cancel_store;return A::none;}
        if(back){page=P::packages;notice.clear();}
        else if((k==K::a||hit(10,192,300,35))&&!pack_plan.files.empty())return A::download_pack;
        return A::none;
    }
    if(page==P::store_filters){
        constexpr const char* loaders[]={"","fabric","forge","neoforge","quilt"};
        if(back){page=P::store;return A::none;}
        if(controls.fabric.enabled&&store_kind!=StoreKind::resourcepack)store_loader_index=1;
        else{if(dy)store_loader_index=unsigned(std::clamp(int(store_loader_index)+dy,0,4));if(hit(10,48,300,120))store_loader_index=unsigned((y-48)/24);}
        if(k==K::a||hit(10,192,300,35)){
            store_filter.loader=store_kind==StoreKind::resourcepack?"":loaders[store_loader_index];apply_profile_store_filter();
            store_projects.clear();store_selected=store_offset=0;page=P::store;return A::browse_store;
        }
        return A::none;
    }
    if(page==P::native_mod_inspection){
        if(native_mod_inspect_busy)return (back||hit(10,192,300,35))?A::cancel_native_mod_inspect:A::none;
        if(back||k==K::a||hit(10,192,300,35)){page=native_mod_inspect_return;return A::none;}
        return A::none;
    }
    if(page==P::package_actions){
        if(store_busy)return (back||hit(10,208,300,30))?A::cancel_store:A::none;
        if(back){page=P::packages;return A::none;}
        if(package_selected>=packages.size()){page=P::packages;return A::none;}
        const auto& package=packages[package_selected];
        if(k==K::a||hit(10,86,300,28)){
            if(!package.enabled){notice="Enable the package first";return A::none;}
            if(package.valid&&package.kind==PackageKind::resource){pack_stack_review=pack_stack_review_ready=false;return A::review_texture;}
            if(package.valid&&package.kind==PackageKind::modrinth){pack_include_optional=false;return A::plan_pack;}
            if(inspectable_java(package)){
                native_mod_inspect_filename=package.filename;native_mod_inspect_ready=false;native_mod_inspect_report={};
                native_mod_inspect_return=P::package_actions;page=P::native_mod_inspection;notice.clear();return A::inspect_native_mod_assets;
            }
            notice="Java archives are not executable by the native client";return A::none;
        }
        if(k==K::y||hit(10,116,300,28)){package_enable_target=!package.enabled;return A::toggle_package;}
        if(k==K::edit||hit(10,146,300,28)){
            if(package.store_receipt_present&&!package.store_project.empty()&&!package.store_version.empty())return A::check_package_update;
            notice="No official download receipt; browse the project to reacquire";return A::none;
        }
        if(k==K::x||hit(10,176,300,28)){page=P::package_remove_confirm;return A::none;}
        if(package_recovery_available()&&hit(10,208,300,30)){page=P::package_recovery;return A::none;}
        return A::none;
    }
    if(page==P::package_remove_confirm){
        if(back||hit(10,185,146,40)){page=P::package_actions;return A::none;}
        if((k==K::a||hit(164,185,146,40))&&package_selected<packages.size()){page=P::packages;return A::retire_package;}
        return A::none;
    }
    if(page==P::package_recovery){
        if(back){page=P::packages;return A::none;}
        if(!package_recovery_available()){page=P::packages;return A::none;}
        if(dy||dx||hit(10,36,300,140)){
            int next=int(retired_package_selected)+dy+5*dx;
            if(tap)next=int(retired_package_selected/5)*5+(y-36)/28;
            retired_package_selected=size_t(std::clamp(next,0,int(retired_packages.size())-1));return A::none;
        }
        if(k==K::a||hit(10,185,146,40))return A::restore_package;
        if(k==K::x||hit(164,185,146,40)){page=P::package_purge_confirm;return A::none;}
        return A::none;
    }
    if(page==P::package_purge_confirm){
        if(back||hit(10,185,146,40)){page=P::package_recovery;return A::none;}
        if((k==K::a||hit(164,185,146,40))&&package_recovery_available())return A::purge_package;
        return A::none;
    }
    if(page==P::store||page==P::store_confirm){
        if(store_busy){
            if(back||hit(10,192,300,35))return A::cancel_store;
            return A::none;
        }
        if(page==P::store_confirm){
            if(back){page=store_update_mode?P::package_actions:P::store;notice.clear();}
            else if(k==K::a||hit(10,192,300,35)){
                if(store_kind==StoreKind::mod&&!store_dependency_checked){notice="Resolve required dependencies before downloading";return A::none;}
                return A::download_store;
            }
            return A::none;
        }
        if(back){page=P::packages;notice.clear();return A::none;}
        if(hit(232,5,80,25)){page=P::store_filters;return A::none;}
        if(k==K::edit||hit(212,34,98,25)){
            if(keyboard.open(KeyboardPurpose::rename,store_query)){page=P::store_search;notice.clear();}
            return A::none;
        }
        if(k==K::x||hit(10,192,146,35)){
            store_kind=StoreKind((unsigned(store_kind)+1)%store_kind_count);
            apply_profile_store_filter();
            store_offset=0;store_projects.clear();store_selected=0;return A::browse_store;
        }
        if(k==K::y||hit(75,158,170,22)){
            store_query.clear();store_offset=0;store_projects.clear();store_selected=0;return A::browse_store;
        }
        if((k==K::account||hit(10,158,62,22))&&store_offset>=12){
            store_offset-=12;store_projects.clear();store_selected=0;return A::browse_store;
        }
        if((k==K::select||hit(248,158,62,22))&&store_projects.size()==12&&store_offset<1200){
            store_offset+=12;store_projects.clear();store_selected=0;return A::browse_store;
        }
        if(!store_projects.empty()){
            int next=int(store_selected)+dy+dx*3;
            if(hit(10,63,300,93))next=int(store_selected/3)*3+(y-63)/31;
            store_selected=size_t(std::clamp(next,0,int(store_projects.size())-1));
            if(k==K::a||hit(164,192,146,35))return A::resolve_store;
        }
        return A::none;
    }
    if(page==P::packages){
        if(k==K::account||hit(232,5,80,25)){
            if(!packages.empty()&&package_selected<packages.size()){page=P::package_actions;return A::none;}
            if(package_recovery_available()){page=P::package_recovery;return A::none;}
            notice="Select a package";return A::none;
        }
        if(k==K::edit&&package_recovery_available()){page=P::package_recovery;return A::none;}
        if(back){page=P::mods;focus=0;notice.clear();return A::none;}
        if(k==K::y||hit(164,192,146,35)){
            page=P::store;apply_profile_store_filter();store_projects.clear();store_selected=0;store_offset=0;notice.clear();return A::browse_store;
        }
        if(k==K::x||hit(10,192,146,35))return A::scan_packages;
        if(k==K::select||hit(10,173,300,12)){open_pack_stack();return A::none;}
        if(!packages.empty()){
            int next=int(package_selected)+dy+dx*3;
            if(hit(10,36,300,93))next=int(package_selected/3)*3+(y-36)/31;
            package_selected=size_t(std::clamp(next,0,int(packages.size())-1));
            if((k==K::a||hit(10,157,300,16))&&packages[package_selected].valid){
                if(!packages[package_selected].enabled){notice="Enable the package first";return A::none;}
                if(packages[package_selected].kind==PackageKind::modrinth){pack_include_optional=false;return A::plan_pack;}
                if(packages[package_selected].kind==PackageKind::resource){pack_stack_review=pack_stack_review_ready=false;return A::review_texture;}
                if(inspectable_java(packages[package_selected])){
                    native_mod_inspect_filename=packages[package_selected].filename;native_mod_inspect_ready=false;native_mod_inspect_report={};
                    native_mod_inspect_return=P::packages;page=P::native_mod_inspection;notice.clear();return A::inspect_native_mod_assets;
                }
            }
        }
        return A::none;
    }
    if(page==P::fabric_profile){
        if(back){const bool changed=fabric_editor.changed();fabric_editor.close();page=P::mods;notice=changed?"Unsaved Fabric draft discarded":"";return A::none;}
        auto& d=fabric_editor.draft;focus=std::clamp(focus+dy,0,4);
        if(hit(10,34,300,143)){focus=std::clamp((y-34)/29,0,4);k=K::a;}
        if(k==K::select||(k==K::a&&focus==0)){fabric_editor.toggle_enabled();return A::none;}
        if((k==K::a&&focus==1)||k==K::edit){page=P::fabric_target;fabric_selected=0;return A::none;}
        if(k==K::a&&focus==2){if(d.target_game.empty())notice="Select a Fabric target first";else{page=P::fabric_loader;fabric_selected=0;}return A::none;}
        if(k==K::a&&focus==3){if(d.loader_version.empty())notice="Select a loader first";else{page=P::fabric_api;fabric_selected=0;}return A::none;}
        if(k==K::a&&focus==4){page=P::fabric_modules;fabric_selected=0;return A::none;}
        if(k==K::y||hit(10,194,146,34))return fabric_editor.can_save()?A::save_fabric_profile:A::none;
        if(k==K::x||hit(164,194,146,34)){page=P::fabric_audit;fabric_audit_offset=0;return A::none;}
        return A::none;
    }
    if(page==P::fabric_target||page==P::fabric_loader||page==P::fabric_api||page==P::fabric_modules){
        const bool target=page==P::fabric_target,loader=page==P::fabric_loader,api=page==P::fabric_api,modules_page=page==P::fabric_modules;
        const bool busy=(loader&&fabric_loader_busy)||(api&&fabric_api_busy);
        if(modules_page&&(k==K::select||hit(232,5,80,25))){open_native_bindings(P::fabric_modules);return A::none;}
        if(busy){if(back||hit(10,194,300,34))return loader?A::cancel_fabric_loaders:A::cancel_fabric_apis;return A::none;}
        if(back){page=P::fabric_profile;fabric_selected=0;return A::none;}
        if((loader||api)&&(k==K::x||hit(232,5,80,25))){fabric_stable_only=!fabric_stable_only;fabric_selected=0;return A::none;}
        if((loader||api)&&(k==K::y||hit(10,194,api?146:300,34)))return loader?A::refresh_fabric_loaders:A::refresh_fabric_apis;
        if(api&&(k==K::select||hit(164,194,146,34)))return fabric_api_installable()?A::resolve_fabric_api:A::none;
        const auto targets=fabric_targets();const auto loaders=visible_fabric_loaders();const auto apis=visible_fabric_apis();const auto module_rows=fabric_module_rows();
        const size_t count=target?targets.size():loader?loaders.size():api?apis.size():module_rows.size();
        if(count){
            int position=int(std::min(fabric_selected,count-1))+dy+5*dx;
            if(hit(10,36,300,125))position=int(fabric_selected/5)*5+(y-36)/25;
            fabric_selected=size_t(std::clamp(position,0,int(count)-1));
            if(k==K::a||hit(10,36,300,125)||(target||modules_page?hit(10,194,300,34):false)){
                bool accepted=false;
                if(modules_page&&fabric_editor.selected(module_rows[fabric_selected].id))accepted=fabric_editor.toggle_module(module_rows[fabric_selected].id);
                else if(refresh_fabric_editor_choices()){
                    if(target)accepted=fabric_editor.set_target(targets[fabric_selected]);
                    else if(loader)accepted=fabric_editor.set_loader(fabric_loaders[loaders[fabric_selected]].version);
                    else if(api)accepted=fabric_editor.set_api(fabric_apis[apis[fabric_selected]].file.title);
                    else accepted=fabric_editor.toggle_module(module_rows[fabric_selected].id);
                }
                notice=accepted?"Fabric draft updated; save to keep":"Selection unavailable or not compatible with this metadata";
                if(accepted&&!modules_page){page=P::fabric_profile;fabric_selected=0;}
            }
        }else fabric_selected=0;
        return A::none;
    }
    if(page==P::fabric_audit){
        if(fabric_audit_busy)return (back||hit(10,194,300,34))?A::cancel_fabric_audit:A::none;
        if(back){page=P::fabric_profile;return A::none;}
        const auto entries=fabric_audit.entries.size();const size_t maximum=entries>2?entries-2:0;
        if(dy||dx)fabric_audit_offset=size_t(std::clamp(int(fabric_audit_offset)+dy+2*dx,0,int(maximum)));
        if(hit(10,166,146,23)&&fabric_audit_offset)fabric_audit_offset--;
        if(hit(164,166,146,23)&&fabric_audit_offset<maximum)fabric_audit_offset++;
        if(k==K::a||hit(10,194,300,34))return controls.fabric.complete_selection()&&!fabric_editor.changed()?A::audit_fabric_profile:A::none;
        return A::none;
    }
    if(page==P::mods){
        if(back){page=P::home;focus=6;notice.clear();return A::none;}
        if(k==K::select||hit(232,5,80,25)){open_fabric_profile();return A::none;}
        if(k==K::x||hit(164,192,146,35)){page=P::packages;package_selected=0;notice.clear();return A::scan_packages;}
        if(dy)focus=std::clamp(focus+dy,0,int(native_mod_count)-1);
        if(hit(10,36,300,140)){focus=std::min(int(native_mod_count)-1,(y-36)/(140/int(native_mod_count)));mods.toggle(unsigned(focus));}
        else if(k==K::a)mods.toggle(unsigned(focus));
        else if(k==K::y||hit(10,192,146,35))return A::save_mods;
        return A::none;
    }
    if(page==P::update_history){
        if(back){page=P::updates;return A::none;}
        if(k==K::x||hit(232,5,80,25))return A::refresh_update_history;
        if(!update_history.empty()){
            int pos=int(update_history_selected)+dy+5*dx;
            if(hit(10,36,300,125))pos=int(update_history_selected/5)*5+(y-36)/25;
            update_history_selected=size_t(std::clamp(pos,0,int(update_history.size())-1));
        }
        return A::none;
    }
    if(page==P::updates){
        if(!update_busy&&(k==K::y||hit(232,5,80,25))){page=P::update_history;update_history_selected=0;return A::refresh_update_history;}
        if(update_busy)return (back||hit(10,185,300,42))?A::cancel_app_update:A::none;
        if(back){page=P::settings;return A::none;}
        if(k==K::x||hit(10,185,146,42))return A::check_app_update;
        if(k==K::a||hit(164,185,146,42)){
            if(update_available&&!update_staged)return A::stage_app_update;
            notice=update_staged?"Update package already staged":"Check for an available update first";
        }
        return A::none;
    }
    if(page==P::downloads){
        if(back){page=P::resources;return A::none;}
        if(hit(220,36,90,42)&&resource_state==ResourceState::working)return A::cancel_resources;
        if(hit(220,88,90,42)&&version_busy)return A::cancel_versions;
        if(hit(220,140,90,42)&&store_busy)return A::cancel_store;
        if(hit(220,192,90,32)&&sound_library_busy)return A::cancel_sound_library;
        return A::none;
    }
    if(page==P::cleanup_retired_confirm){
        if(back||hit(10,185,146,40)){page=P::instances;return A::none;}
        if((k==K::a||hit(164,185,146,40))&&retired_count){page=P::instances;return A::cleanup_retired_instances;}
        return A::none;
    }
    if(page==P::clear_source_confirm||page==P::repair_certificates_confirm){
        const bool cache=page==P::clear_source_confirm;
        if(back||hit(10,185,146,40)){page=cache?P::resource_storage:P::accounts;return A::none;}
        if(k==K::a||hit(164,185,146,40)){page=cache?P::resource_storage:P::accounts;return cache?A::clear_source_cache:A::repair_certificates;}
        return A::none;
    }
    if(page==P::maintenance_log){
        if(back){page=P::settings;return A::none;}
        if(k==K::x||hit(232,5,80,25)){maintenance_offset=0;return A::view_maintenance_log;}
        if(dy||dx||hit(10,190,300,35)){
            int delta=dy+6*dx;if(tap)delta=x<160?-6:6;
            maintenance_offset=size_t(std::clamp(int(maintenance_offset)+delta,0,int(maintenance_lines.size()?maintenance_lines.size()-1:0)));
        }
        return A::none;
    }
    if(page==P::obsolete_catalog_confirm){
        if(back||hit(10,185,146,40)){page=P::resource_storage;return A::none;}
        if((k==K::a||hit(164,185,146,40))&&obsolete_catalogs.count){page=P::resource_storage;return A::clear_obsolete_catalogs;}
        return A::none;
    }
    if(page==P::resource_storage){
        if(back){page=P::resources;return A::none;}
        if(k==K::x||hit(10,185,146,40)){if(source_cache_bytes){page=P::clear_source_confirm;}else notice="No cached source archives";return A::none;}
        if(k==K::y||hit(164,185,146,40)){if(obsolete_catalogs.count){page=P::obsolete_catalog_confirm;}else notice="No old generated catalogs";return A::none;}
        return A::none;
    }
    if(page==P::sound_full_confirm){
        if(back||hit(10,185,146,40)){page=P::sound_library;return A::none;}
        if(k==K::a||hit(164,185,146,40)){page=P::sound_library;return A::download_sound_full;}
        return A::none;
    }
    if(page==P::sound_library){
        if(sound_library_busy)return (back||hit(10,185,300,42))?A::cancel_sound_library:A::none;
        if(back){page=P::resources;return A::none;}
        if(k==K::x||hit(10,185,146,42))return A::download_sound_starter;
        if(k==K::a||hit(164,185,146,42)){page=P::sound_full_confirm;return A::none;}
        return A::none;
    }
    if(page==P::resources){
        if(catalog_checking){
            if(back){page=P::home;focus=onboarding?0:5;notice.clear();}
            else notice="Checking saved game resources";
            return A::none;
        }
        if(k==K::edit||hit(232,5,80,25)){page=P::downloads;return A::none;}
        if(resource_state==ResourceState::working){
            if(back||hit(10,185,300,42))return A::cancel_resources;
            return A::none;
        }
        if(k==K::select||hit(220,185,90,42)){page=P::sound_library;return A::none;}
        if(k==K::x){page=P::clear_source_confirm;return A::none;}
        if(server_model_review_available&&hit(164,115,146,20)){page=P::server_model_prepare;return A::none;}
        if(k==K::y||hit(10,115,server_model_review_available?146:300,20)){page=P::resource_storage;return A::none;}
        if(back){page=P::home;focus=onboarding?0:5;notice.clear();}
        else if(k==K::a||hit(10,185,202,42))return A::download_resources;
        return A::none;
    }
    if(page==P::server_model_prepare){
        if(server_model_review_busy)return (back||hit(10,185,300,42))?A::cancel_server_model_offline:A::none;
        if(back){page=P::resources;return A::none;}
        if(server_model_review_available&&(k==K::a||hit(10,185,300,42)))return A::prepare_server_model_offline;
        return A::none;
    }
    if(page==P::accounts){
        if(k==K::y||hit(232,5,80,25)){page=P::repair_certificates_confirm;return A::none;}
        if(back){page=P::home;if(onboarding)focus=0;return A::none;}
        if(dy)account_selected=unsigned(std::clamp(int(account_selected)+dy,0,2));
        if(hit(10,38,300,120))account_selected=unsigned((y-38)/40);
        if(k==K::a||hit(10,185,146,40)){
            return account_selected==active_account?A::account:A::switch_account;
        }
        if(k==K::x||hit(164,185,146,40)){
            if(account_selected==active_account){notice="Use Sign out in the active account panel";return A::none;}
            if(account_present[account_selected]){page=P::remove_account_confirm;return A::none;}
            notice="No stored account in this slot";
        }
        return A::none;
    }
    if(page==P::remove_account_confirm){
        if(back||hit(10,185,146,40)){page=P::accounts;return A::none;}
        if((k==K::a||hit(164,185,146,40))&&account_selected!=active_account&&account_present[account_selected]){
            page=P::accounts;return A::remove_account;
        }
        return A::none;
    }
    if(page==P::version_remove_confirm){
        if(back||hit(10,185,146,40)){page=P::versions;version_remove_id.clear();return A::none;}
        if(k==K::a||hit(164,185,146,40)){
            if(removable_version(version_remove_id)){page=P::versions;return A::remove_version;}
            page=P::versions;version_remove_id.clear();notice="Version in use or not installed";
        }
        return A::none;
    }
    if(page==P::versions){
        if(version_busy)return (back||hit(10,192,300,35))?A::cancel_versions:A::none;
        if(back){page=P::instances;return A::none;}
        if(k==K::x||hit(10,164,92,24))return A::refresh_versions;
        if(k==K::y||hit(106,164,104,24)){
            if(playable_only){playable_only=false;releases_only=true;}
            else if(releases_only)releases_only=false;
            else{playable_only=true;releases_only=true;}
            notice.clear();return A::none;
        }
        if(k==K::edit||hit(232,5,80,25)){
            if(keyboard.open(KeyboardPurpose::search,version_query))page=P::version_search;
            return A::none;
        }
        auto list=visible_versions();
        if(list.empty()){notice=versions.empty()?"Refresh the version catalog":"No versions match filter";return A::none;}
        auto found=std::find(list.begin(),list.end(),version_selected);
        size_t row=found==list.end()?0:size_t(found-list.begin());
        if(dy||dx)row=size_t(std::clamp(int(row)+dy+5*dx,0,int(list.size())-1));
        if(hit(10,36,300,125))row=std::min(list.size()-1,row/5*5+size_t((y-36)/25));
        version_selected=list[row];
        if(k==K::select){
            if(!removable_version(versions[version_selected].id)){notice="Version in use or not installed";return A::none;}
            version_remove_id=versions[version_selected].id;page=P::version_remove_confirm;return A::none;
        }
        if(k==K::a||hit(10,192,300,35)){
            if(!versions[version_selected].playable()){notice="Not supported by the native engine";return A::none;}
            return A::select_version;
        }
        notice.clear();return A::none;
    }
    if(page==P::delete_instance_confirm){
        if(back||hit(10,185,146,40)){page=P::instances;return A::none;}
        if((k==K::a||hit(164,185,146,40))&&focus!=int(active_instance)&&instance_present[unsigned(focus)]){
            page=P::instances;return A::delete_instance;
        }
        return A::none;
    }
    if(page==P::export_confirm||page==P::import_confirm){
        const bool exporting=page==P::export_confirm;
        if(back||hit(10,185,146,40)){page=P::instance_tools;return A::none;}
        if((k==K::a||hit(164,185,146,40))&&focus>=0&&focus<int(instance_count)){
            const bool valid=exporting?instance_present[unsigned(focus)]:!instance_present[unsigned(focus)]&&export_selected<instance_exports.size();
            if(valid){page=P::instance_tools;return exporting?A::export_instance:A::import_instance;}
        }
        return A::none;
    }
    if(page==P::instance_tools){
        if(back){page=P::instances;return A::none;}
        if(k==K::x||hit(10,181,146,20))return A::refresh_instance_exports;
        if(k==K::select||hit(164,181,146,20)){if(retired_count){page=P::cleanup_retired_confirm;}return A::none;}
        if(!instance_exports.empty()){
            int sel=int(export_selected)+dy+4*dx;
            if(hit(10,65,300,112))sel=int(export_selected/4*4)+(y-65)/28;
            export_selected=size_t(std::clamp(sel,0,int(instance_exports.size())-1));
        }
        if((k==K::a||hit(10,204,300,30))&&focus>=0&&focus<int(instance_count)){
            if(instance_present[unsigned(focus)])page=P::export_confirm;
            else if(export_selected<instance_exports.size())page=P::import_confirm;
            else notice="No local export selected";
        }
        return A::none;
    }
    if(page==P::instances){
        if(k==K::y||hit(232,5,80,25)){page=P::instance_tools;export_selected=0;notice.clear();return A::refresh_instance_exports;}
        if(retired_count&&k==K::account){page=P::cleanup_retired_confirm;return A::none;}
        if(back){page=P::home;focus=4;return A::none;}
        if(dy)focus=std::clamp(focus+dy,0,int(instance_count)-1);
        if(hit(10,36,300,136))focus=(y-36)/34;
        const auto selected=unsigned(focus);const bool exists=instance_present[selected];
        auto name_editor=[&](A action,const std::string& initial){
            if(keyboard.open(KeyboardPurpose::instance_name,initial)){
                instance_draft_action=action;page=P::instance_rename;notice.clear();
            }
        };
        if(k==K::edit||hit(10,172,146,18)){
            if(selected!=active_instance){notice="Select profile first";return A::none;}
            page=P::versions;version_selected=0;
            for(size_t i=0;i<versions.size();++i)if(versions[i].id==version_name){version_selected=i;break;}
            notice.clear();return A::none;
        }
        if(k==K::select||hit(164,172,146,18)){
            if(exists&&selected!=active_instance){page=P::delete_instance_confirm;return A::none;}
            notice=exists?"Cannot remove active profile":"No profile in this slot";return A::none;
        }
        if(k==K::x||hit(164,192,146,35)){
            if(exists)name_editor(A::rename_instance,instance_names[selected]);
            else name_editor(A::duplicate_instance,"Copy "+instance_names[active_instance].substr(0,23));
            return A::none;
        }
        if(k==K::a||hit(10,192,146,35)){
            if(exists)return A::switch_instance;
            name_editor(A::create_instance,instance_label(selected));
        }
        return A::none;
    }
    if(page==P::home){
        if(hit(244,214,72,26))return A::exit_app;
        if(k==K::account||hit(10,7,300,34)){page=P::accounts;account_selected=std::min<unsigned>(2,active_account);notice.clear();return A::none;}
        if(hit(10,166,146,38)||k==K::y){focus=2;k=K::a;}
        else if(hit(164,166,146,38)){focus=5;k=K::a;}
        else if(hit(210,119,100,39)&&x>=260){focus=6;k=K::a;}
        else if(k==K::select&&!resumed){focus=5;k=K::a;}
        else if(k==K::edit||hit(210,119,100,39)){focus=4;k=K::a;}
        else if(k==K::x){page=P::servers;focus=0;onboarding=false;return A::none;}
        else if(hit(10,119,194,39)){focus=1;k=K::a;}
        else if(hit(10,49,300,62)){focus=0;k=K::a;}
        else if(dy)focus=std::clamp(focus+dy,0,6);
        else if(dx&&focus>=2&&focus<=3)focus=dx<0?2:3;
        else if(dx&&focus==1&&dx>0)focus=4;
        else if(dx&&focus==4&&dx<0)focus=1;
        if(k==K::a){
            if(focus==1&&resumed){page=P::servers;focus=0;onboarding=false;return A::none;}
            if(focus==1||(focus==0&&resumed))return A::demo;
            if(focus==0&&controls.fabric.enabled&&!fabric_playable){open_fabric_profile();notice="Fabric preparation only; no native admission yet";return A::none;}
            if(focus==0&&!signed_in){
                page=P::accounts;account_selected=std::min<unsigned>(2,active_account);onboarding=true;
                notice=restoring?"Restoring your account":"Sign in to play multiplayer";return A::none;
            }
            if(focus==0&&catalog_checking){notice="Checking saved game resources";return A::none;}
            if(focus==0&&!catalog_present){
                page=P::resources;onboarding=true;notice="Set up game resources before playing";return A::none;
            }
            onboarding=false;page=focus==0?P::servers:focus==2?P::settings:focus==3?P::help:focus==4?P::instances:focus==5?P::resources:P::mods;
            focus=page==P::instances?int(active_instance):0;notice.clear();
        }
        if(resumed&&(k==K::b||k==K::select))return A::demo;
        return A::none;
    }
    if(back){
        focus=page==P::servers?1:page==P::settings?2:3;
        page=P::home;notice.clear();return A::none;
    }
    if(page==P::settings){
        if(hit(232,5,80,25)){page=P::updates;return A::none;}
        if(hit(176,5,52,25)){page=P::maintenance_log;maintenance_offset=0;return A::view_maintenance_log;}
        if(k==K::account||hit(224,190,86,36)){page=P::online_preferences;focus=0;return A::none;}
        if(k==K::edit||hit(10,190,102,36)){page=P::bindings;binding_selected=0;return A::none;}
        if(k==K::select||hit(10,180,300,9)){controls.input.layout.german=!controls.input.layout.german;return A::none;}
        focus=std::clamp(focus+dy,0,5);
        int delta=dx;
        if(hit(10,36,300,144)){
            focus=(y-36)/24;
            delta=(focus==3||focus==4)?1:x<155?0:x<232?-1:1;
        }
        if(k==K::a&&(focus==3||focus==4))delta=1;
        auto& p=controls.input;
        if(k==K::x){auto saved_mods=controls.mods;auto saved_online=controls.online;auto saved_fabric=controls.fabric;auto saved_bindings=controls.native_ui_bindings;auto packs=effective_resource_packs(controls);controls=LocalSettings{};controls.mods=saved_mods;controls.online=saved_online;controls.fabric=std::move(saved_fabric);controls.native_ui_bindings=std::move(saved_bindings);set_resource_packs(controls,std::move(packs));}
        else if(k==K::y||hit(120,190,100,36))return A::save_controls;
        else if(delta)switch(focus){
            case 0:p.deadzone=unsigned(std::clamp(int(p.deadzone)+delta,0,80));break;
            case 1:p.yaw_rate=std::clamp(p.yaw_rate+delta*5.f,15.f,360.f);break;
            case 2:p.pitch_rate=std::clamp(p.pitch_rate+delta*5.f,15.f,360.f);break;
            case 3:p.invert_y=!p.invert_y;break;
            case 4:p.swap_jump_sneak=!p.swap_jump_sneak;break;
            case 5:controls.volume=unsigned(std::clamp(int(controls.volume)+delta*5,0,100));break;
        }
    }else if(page==P::servers){
        const int n=int(servers.entries().size());
        if(k==K::account){page=P::accounts;account_selected=std::min<unsigned>(2,active_account);return A::none;}
        if((k==K::y||hit(184,150,61,28))&&current()){
            page=P::server_details;server_detail_offset=0;return A::none;
        }
        if(k==K::select||hit(75,150,106,28)){
            const auto* p=current();
            if(server_probe_busy)return A::cancel_server_probe;
            if(p&&p->edition==ServerEdition::java&&p->purpose==ServerPurpose::normal)return A::probe_server;
            notice="Select a saved Java server";return A::none;
        }
        if(k==K::x||hit(10,187,78,35)){
            if(editor.open_new(servers)){
                notice.clear();page=P::editor;
                if(editor.begin_endpoint(keyboard))page=P::keyboard;
            }else notice="Server list full";
        }else if(k==K::edit||hit(94,187,80,35)){
            if(current()&&editor.open_existing(*current())){page=P::editor;notice.clear();}
            else notice="Select a saved Java server to edit";
        }else if(k==K::a||hit(180,187,130,35)){
            if(!current())notice="Press X to add a server";
            else if(current()->edition!=ServerEdition::java)notice="Only Java servers are supported";
            else return A::connect;
        }else if(n){
            int next=int(selected)+dy+dx*3;
            if(hit(10,37,300,111)){
                next=(int(selected)/3)*3+(y-37)/37;
                if(next>=n)return A::none;
            }else if(hit(10,150,62,28))next-=3;
            else if(hit(248,150,62,28))next+=3;
            if(next!=int(selected)){selected=size_t(std::clamp(next,0,n-1));notice.clear();}
        }
    }
    return A::none;
}
#ifdef __3DS__
LaunchAction Launcher::scan(uint32_t down){
    if(page==P::touch_layout&&touch_drag){
        if(hidKeysHeld()&KEY_TOUCH){
            touchPosition pos{};hidTouchRead(&pos);auto r=drag_origin;
            if(touch_resize){r.w+=int(pos.px)-drag_x;r.h+=int(pos.py)-drag_y;}
            else{r.x+=int(pos.px)-drag_x;r.y+=int(pos.py)-drag_y;}
            controls.input.layout.edit(touch_selected,r);
        }else touch_drag=false;
    }
    if(down&KEY_B)return input(K::b);
    if(down&KEY_TOUCH){touchPosition pos{};hidTouchRead(&pos);return input(K::touch,pos.px,pos.py);}
    const struct {uint32_t mask;K key;} keys[]={{KEY_ZL,K::account},{KEY_UP,K::up},{KEY_DOWN,K::down},
        {KEY_LEFT,K::left},{KEY_RIGHT,K::right},{KEY_A,K::a},{KEY_X,K::x},{KEY_Y,K::y},
        {KEY_R,K::edit},{KEY_SELECT,K::select}};
    for(auto entry:keys)if(down&entry.mask)return input(entry.key);
    return A::none;
}
void Launcher::present(bool paint_top)const{
    u16 w=0,h=0;
    if(paint_top&&gfxGetScreenFormat(GFX_TOP)==GSP_BGR8_OES){
        auto* top=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,&w,&h);
        if(top&&w==240&&h==400){
            launcher_landscape(top,version_name);
            GSPGPU_FlushDataCache(top,400*240*3);
            gfxScreenSwapBuffers(GFX_TOP,false);
        }
    }
    if(gfxGetScreenFormat(GFX_BOTTOM)!=GSP_RGB565_OES)return;
    auto* fb=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,&w,&h);
    if(!fb||w!=240||h!=320)return;
    draw(reinterpret_cast<uint16_t*>(fb));
    GSPGPU_FlushDataCache(fb,320*240*2);
}
#endif
}
