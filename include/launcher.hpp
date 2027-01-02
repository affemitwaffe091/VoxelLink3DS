#pragma once
#include "launcher_server_status.hpp"
#include "bitmap_font_catalog.hpp"
#include "server_profile_editor.hpp"
#include "session_menu.hpp"
#include "touch_hud.hpp"
#include "extension_keyboard.hpp"
#include "recipe_guide_ui.hpp"
#include "recipe_book_ui.hpp"
#include "creative_catalog_ui.hpp"
#include "workstation_choice_ui.hpp"
#include "lectern_reader_ui.hpp"
#include "hand_book_reader_ui.hpp"
#include "map_preview_ui.hpp"
#include "book_editor_ui.hpp"
#include "chat_action_ui.hpp"
#include "transfer_prompt_ui.hpp"
#include "conduct_review_ui.hpp"
#include "server_notice_dialog_ui.hpp"
#include "sign_editor_ui.hpp"
#include "server_notices.hpp"
#include "instance_slots.hpp"
#include "instance_registry.hpp"
#include "launcher_versions.hpp"
#include "resource_download.hpp"
#include "obsolete_native_catalogs.hpp"
#include "launcher_updates.hpp"
#include "mod_library.hpp"
#include "native_mod_assets.hpp"
#include "fabric_profile_editor.hpp"
#include "native_fabric_catalog.hpp"
#include "native_fabric_audit.hpp"
#include "native_menu_presentation.hpp"
#include "native_module_action_panel.hpp"
#include "native_ui_bindings.hpp"
#include "modrinth_store.hpp"
#include "mod_texture.hpp"
#include "modpack_plan.hpp"
#include <set>

namespace mc {
enum class LaunchKey { none, up, down, left, right, a, b, x, y, edit, account, select, touch };
enum class LaunchAction { none, demo, account, connect, save_controls, save_profile, cancel_probe, remove_profile, switch_instance, rename_instance, download_resources, cancel_resources, save_mods, scan_packages, browse_store, resolve_store, download_store, cancel_store, plan_pack, download_pack, review_texture, save_texture, refresh_versions, cancel_versions, select_version, create_instance, duplicate_instance, delete_instance, switch_account, remove_account, probe_server, cancel_server_probe, exit_app, cleanup_retired_instances, check_app_update, stage_app_update, cancel_app_update, toggle_package, retire_package, restore_package, purge_package, check_package_update, clear_source_cache, repair_certificates, refresh_instance_exports, export_instance, import_instance, view_maintenance_log, clear_obsolete_catalogs, refresh_update_history, remove_version, review_pack_stack, save_pack_stack, download_sound_starter, download_sound_full, cancel_sound_library, inspect_native_mod_assets, cancel_native_mod_inspect, retry_connection, refresh_fabric_loaders, cancel_fabric_loaders, refresh_fabric_apis, cancel_fabric_apis, save_fabric_profile, resolve_fabric_api, audit_fabric_profile, cancel_fabric_audit, prepare_server_model_offline, cancel_server_model_offline, save_native_ui_bindings };
enum class LaunchPage { home, servers, editor, keyboard, settings, help, connecting, remove_server, instances, resources, mods, packages, store, store_confirm, pack_confirm, texture_confirm, store_search, instance_rename, bindings, touch_layout, versions, delete_instance_confirm, accounts, remove_account_confirm, cleanup_retired_confirm, downloads, updates, package_actions, package_remove_confirm, package_recovery, package_purge_confirm, store_filters, clear_source_confirm, repair_certificates_confirm, instance_tools, export_confirm, import_confirm, maintenance_log, version_search, extension_bindings, server_rename, resource_storage, obsolete_catalog_confirm, update_history, version_remove_confirm, local_pack_stack, sound_library, sound_full_confirm, native_mod_inspection, online_preferences, skin_parts, connection_error, server_details, fabric_profile, fabric_target, fabric_loader, fabric_api, fabric_modules, fabric_audit, server_model_prepare, native_module_bindings, extension_key_picker };

// Native rotated BGR8 (upper) and RGB565 (lower). Also used by the host preview.
void launcher_landscape(uint8_t* upper,std::string_view version="26.4.1");
using UiItemIcon=bool(*)(void*,uint32_t,int,int,uint16_t*);
using UiStackIcon=bool(*)(void*,const ItemStack&,int,int,uint16_t*);
using UiNativeItemName=std::string(*)(void*,uint32_t);
void draw_native_menu_screen(uint16_t*,const NativeMenuUi&,const NativeMenuPresentation&,const NativeMenuFocus&,const ControlLayout&,UiItemIcon=nullptr,void* context=nullptr,UiStackIcon=nullptr,UiNativeItemName=nullptr);
void draw_native_module_actions(uint16_t*,const NativeModuleActionPanel&,const NativeUiRegistry&,const ControlLayout&);
struct NativeStatusOverlay;class NativeModuleRegistry;
class NativeModulePreferencePanel;
void draw_native_module_preferences(uint16_t*,const NativeModulePreferencePanel&,const ControlLayout&);
struct MultiplayerPanelView;
void draw_multiplayer_panel(uint16_t*,const MultiplayerPanelView&,const ControlLayout&);
bool draw_native_status_overlay(uint16_t*,const NativeStatusOverlay&,const NativeModuleRegistry&,uint64_t connection,uint64_t world,const ControlLayout&);
// The optional font is the owner-loaded catalog, never bundled in the
// application. Fixed-cell menu identity stays independent of asset imports.
void set_ui_bitmap_font(const BitmapFontCatalog*);
class GuiSpriteCatalog;
void set_ui_gui_sprites(GuiSpriteCatalog*);
class MapArtCatalog;
void set_ui_map_art(const MapArtCatalog*);
void launcher_hud(uint16_t* lower, int slot, bool textured, const std::string& note,
                  const TouchHud& hud,const Gameplay* game=nullptr,const std::string& stats={},const std::string& mod_stats={},
                  UiItemIcon icon=nullptr,void* context=nullptr,const NoticeView& notices={},bool extension_keys_available=false,UiStackIcon stack_icon=nullptr);
struct ItemDetailsUi;
void draw_item_details(uint16_t*,const ItemDetailsUi&,const ControlLayout&,UiItemIcon=nullptr,void* context=nullptr,UiStackIcon=nullptr);
void draw_inventory_screen(uint16_t*,const InventoryView&,size_t focus,const std::string& title,
    const std::string& detail,UiItemIcon icon=nullptr,void* context=nullptr,bool split=false,bool quick=false,bool spread=false,UiStackIcon stack_icon=nullptr,const ControlLayout& layout={});

// These modal renderers share the same touch geometry as the input owners.
// No network state changes or credential handling occur during presentation.
void draw_touch_keyboard(uint16_t*,const TouchKeyboard&,const ControlLayout&,bool actions_available=false,
                         std::string_view heading={},std::string_view prompt={},std::string_view footer_notice={});
bool ui_can_render_scalar(char32_t);
void draw_sign_editor(uint16_t*,const SignEditorUi&,const ControlLayout&);
void draw_conduct_review(uint16_t*,const ConductReviewUi&,const ControlLayout&);
void draw_server_notice_dialog(uint16_t*,const ServerNoticeDialogUi&,const ControlLayout&);
void draw_transfer_prompt(uint16_t*,const TransferPromptUi&,const ControlLayout&);
void draw_chat_actions(uint16_t*,const ChatActionUi&,const ChatActionUi::Records&,const ControlLayout&);
void draw_extension_keyboard(uint16_t*,const ExtensionKeyboard&,const ControlLayout&);
enum class TextModal { chat_history, suggestions, server_info };
void draw_text_modal(uint16_t*,std::string_view,TextModal,const ControlLayout&,unsigned active_tab=0);
struct PlayerStatusUi;
using UiEffectIcon=bool(*)(void*,std::string_view,int,int,int,uint16_t*);
void draw_player_status_modal(uint16_t*,const PlayerStatusUi&,const ControlLayout&,UiEffectIcon=nullptr,void* context=nullptr);
struct DeathNoticeUi;
void draw_death_screen(uint16_t*,std::string_view,const ControlLayout&,const DeathNoticeUi* notice=nullptr);
void draw_session_menu(uint16_t*,const SessionMenu&);
std::string recipe_guide_name(const ItemStack&);
size_t creative_catalog_count();
void draw_creative_catalog(uint16_t*,const Gameplay&,const CreativeCatalogUi&,const ControlLayout&,UiItemIcon,void*);
void draw_book_editor(uint16_t*,const BookEditorUi&,const ControlLayout&);
void draw_map_preview(uint16_t*,const MapPreviewUi&,const MapImage779*,const ControlLayout&);
void draw_hand_book_reader(uint16_t*,const HandBookReaderUi&,const ControlLayout&);
void draw_lectern_reader(uint16_t*,const Gameplay&,const LecternReaderUi&,const ControlLayout&);
void draw_workstation_choice(uint16_t*,const Gameplay&,const WorkstationChoiceUi&,const ControlLayout&,UiItemIcon=nullptr,void* context=nullptr);
void draw_recipe_book(uint16_t*,const Gameplay&,const RecipeBookUi&,const ControlLayout&,UiItemIcon,void*);
void draw_recipe_guide(uint16_t*,const Gameplay&,const RecipeGuideUi&,const ControlLayout&,UiItemIcon,void*);
void draw_sleep_screen(uint16_t*,bool wake_pending,std::string_view note,const ControlLayout&);
void draw_loading_screen(uint16_t*,size_t columns,size_t expected,std::string_view note,const ControlLayout&);
struct Launcher {
    LaunchPage page=LaunchPage::home;
    int focus=0;
    size_t selected=0;
    unsigned active_instance=0;
    InstanceNames instance_names=default_instance_names();
    std::array<bool,instance_count> instance_present{{true,true,true,true}};
    std::array<uint64_t,instance_count> instance_bytes{};
    std::array<std::string,instance_count> instance_versions{{"26.4.1","26.4.1","26.4.1","26.4.1"}};
    size_t retired_count=0;uint64_t retired_bytes=0,source_cache_bytes=0;
    ObsoleteNativeCatalogs obsolete_catalogs;
    bool storage_available_known=false;uint64_t storage_available_bytes=0;
    std::vector<InstanceRegistry::ExportInfo> instance_exports;size_t export_selected=0;
    std::vector<std::string> maintenance_lines;size_t maintenance_offset=0;bool interrupted_previous_session=false;
    bool update_available=false,update_busy=false,update_staged=false;
    std::string update_tag;uint64_t update_bytes=0,update_total=0;
    std::vector<AppUpdateHistory> update_history;size_t update_history_selected=0;
    LaunchAction instance_draft_action=LaunchAction::rename_instance;
    std::vector<CatalogVersion> versions;
    std::set<std::string> installed_versions;
    std::string version_remove_id;
    bool removable_version(std::string_view id)const;
    size_t version_selected=0;
    bool version_busy=false,releases_only=true,playable_only=true;
    std::string version_query;
    uint32_t version_bytes=0;
    std::string version_name="26.4.1";
    std::vector<size_t> visible_versions()const;
    std::string instance_name_draft;
    ResourceState resource_state=ResourceState::idle;
    uint32_t resource_bytes=0,resource_total=resource_total_bytes;
    bool resource_generating=false;
    uint32_t resource_bound=0,resource_unknown=0,resource_icons=0;
    bool catalog_present=false,catalog_checking=false;
    unsigned official_audio_count=0;
    bool sound_library_busy=false;uint64_t sound_library_bytes=0,sound_library_total=0;
    unsigned sound_library_available=0,sound_library_cached=0;
    bool signed_in=false, failed=false, resumed=false,onboarding=false;
    std::array<bool,3> account_present{};
    std::array<std::string,3> account_labels{};
    unsigned active_account=0,account_selected=0;
    bool restoring=false;
    std::string notice,player_name;
    std::string connection_error_text,connection_error_endpoint;
    bool connection_retry_available=false;
    size_t connection_error_offset=0;
    void connection_error(std::string text,std::string endpoint,bool retry);
    std::vector<std::string> connection_error_lines()const;
    ServerProfiles servers;
    std::map<std::string,LauncherServerCheck> server_checks;
    size_t server_detail_offset=0;
    const LauncherServerCheck* current_server_check()const;
    std::vector<std::string> server_description_lines()const;
    bool server_probe_busy=false;
    std::string server_probe_id;
    void server_check(const std::string&,LauncherServerCheck);
    ServerProfileEditor editor;
    TouchKeyboard keyboard;
    LocalSettings controls{};
    FabricProfileEditor fabric_editor;
    std::vector<FabricLoaderVersion> fabric_loaders;
    std::vector<FabricApiVersion> fabric_apis;
    std::vector<FabricModuleOption> fabric_module_choices;
    bool fabric_loader_busy=false,fabric_api_busy=false,fabric_stable_only=true;
    std::string fabric_loader_target,fabric_api_target;
    NativeFabricAudit fabric_audit;
    bool server_model_review_available=false,server_model_review_busy=false;
    std::string server_model_review_endpoint;
    unsigned server_model_review_layers=0;uint32_t server_model_review_step=0,server_model_review_total=0;
    bool fabric_audit_busy=false,fabric_audit_ready=false,fabric_playable=false;
    uint32_t fabric_audit_step=0,fabric_audit_total=0;
    std::string fabric_readiness;
    size_t fabric_selected=0,fabric_audit_offset=0;
    std::vector<std::string> fabric_targets()const;
    std::vector<size_t> visible_fabric_loaders()const;
    std::vector<size_t> visible_fabric_apis()const;
    std::vector<FabricModuleOption> fabric_module_rows()const;
    bool refresh_fabric_editor_choices();
    void open_fabric_profile();
    bool fabric_api_installable()const;
    void apply_profile_store_filter();
    struct NativeBindingRow {std::string module,action,label;uint16_t usage=0;bool assignable=false;};
    std::vector<NativeUiModule> native_ui_modules; // exact current compiled descriptors supplied by runtime owner.
    NativeUiBindingEditor native_binding_draft;
    LaunchPage native_binding_return=LaunchPage::extension_bindings;
    size_t native_binding_selected=0;
    uint16_t native_binding_usage=4;
    LaunchPage key_picker_return=LaunchPage::extension_bindings;
    uint16_t key_picker_usage=4;bool key_picker_extra=false;
    void open_extension_key_picker(LaunchPage from,uint16_t usage);
    std::vector<NativeBindingRow> native_binding_rows()const;
    bool native_binding_changed()const;
    void open_native_bindings(LaunchPage from);
    bool assign_native_binding(const NativeBindingRow&);


    unsigned binding_selected=0,touch_selected=0,extension_selected=0;
    bool touch_drag=false,touch_resize=false;
    int drag_x=0,drag_y=0;
    HudRect drag_origin{};
    NativeMods mods{};
    std::vector<LocalPackage> packages;
    bool native_mod_inspect_busy=false,native_mod_inspect_ready=false;
    uint32_t native_mod_inspect_step=0,native_mod_inspect_total=0;
    NativeModAssetReport native_mod_inspect_report{};
    std::string native_mod_inspect_filename;
    LaunchPage native_mod_inspect_return=LaunchPage::packages;
    size_t package_selected=0;
    bool package_enable_target=true;
    std::vector<LocalRetiredPackage> retired_packages;
    size_t retired_package_selected=0;
    unsigned retired_package_instance=0;
    bool package_recovery_available()const{return retired_package_selected<retired_packages.size()&&retired_package_instance==active_instance;}
    const LocalRetiredPackage* retired_package()const{return package_recovery_available()?&retired_packages[retired_package_selected]:nullptr;}
    StoreKind store_kind=StoreKind::modpack;
    std::vector<StoreProject> store_projects;
    size_t store_selected=0;
    std::string store_query;unsigned store_offset=0;
    StoreFile store_file;
    StoreFilter store_filter{};
    unsigned store_loader_index=0;
    StoreInstallPlan store_install_plan{};
    bool store_dependency_checked=false,store_update_mode=false;
    std::string store_dependency_note;
    bool pack_include_optional=false;
    PackPlan pack_plan;
    std::string pack_filename,selected_texture,texture_candidate,texture_audio_status;
    // Lowest priority first; only reviewed candidates are committed by the
    // worker/backend. The higher-priority pack overrides lower definitions.
    std::vector<std::string> pack_stack,pack_stack_candidate;
    size_t pack_stack_selected=0,pack_stack_source=0;
    bool pack_stack_review=false,pack_stack_review_ready=false;
    std::vector<size_t> pack_stack_sources()const;
    bool pack_stack_candidate_valid()const;
    void open_pack_stack();
    unsigned texture_changed=0,texture_skipped=0,texture_models=0;
    bool texture_projection_busy=false,texture_full_model=false;
    bool store_busy=false;
    uint32_t store_bytes=0;
    const ServerProfile* current() const;
    LaunchAction input(LaunchKey key, int x=-1, int y=-1);
    void saved_profile(bool saved, const std::string& id);
    void draw(uint16_t* lower) const;
#ifdef __3DS__
    void present(bool paint_top) const;
    LaunchAction scan(uint32_t down);
#endif
};
}
