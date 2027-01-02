#!/usr/bin/env bash
# Focused new subsystem checks. No external gameplay/authentication and no
# private assets needed unless explicitly supplied by the owner/developer.
set -euo pipefail
cd "$(dirname "$0")/.."
CXX=${CXX:-g++}
FLAGS=(-std=c++17 -O1 -g -Wall -Wextra -Wpedantic -Iinclude)
OUT=build/host/overhaul
mkdir -p "$OUT"
if [[ -z "${HOST_JSON_LIBS:-}" ]]; then
    HOST_JSON_CFLAGS=$(pkg-config --cflags jansson)
    HOST_JSON_LIBS=$(pkg-config --libs jansson)
fi
if [[ -z "${HOST_MINIZIP_LIBS:-}" ]]; then
    HOST_MINIZIP_CFLAGS=$(pkg-config --cflags minizip || true)
    HOST_MINIZIP_LIBS=$(pkg-config --libs minizip)
fi
# Explicitly caller-provided compiler flags are split as ordinary shell words.
read -r -a JSON_CFLAGS <<< "${HOST_JSON_CFLAGS:-}"
read -r -a JSON_LIBS <<< "$HOST_JSON_LIBS"
read -r -a ZIP_CFLAGS <<< "${HOST_MINIZIP_CFLAGS:-}"
read -r -a ZIP_LIBS <<< "$HOST_MINIZIP_LIBS"
TEMP=$(mktemp -d "$OUT/tmp.XXXXXX")
trap 'rm -rf -- "$TEMP"' EXIT
build_test(){ local name=$1;shift;"$CXX" "${FLAGS[@]}" "$@" -o "$OUT/$name";"$OUT/$name";}
build_test storage tests/launcher_storage_test.cpp
build_test fabric_profile tests/native_fabric_profile_test.cpp
"$CXX" "${FLAGS[@]}" tests/catalog_retention_test.cpp source/catalog_retention.cpp -o "$OUT/catalog_retention"
mkdir "$TEMP/catalog-retention"; "$OUT/catalog_retention" "$TEMP/catalog-retention"
"$CXX" "${FLAGS[@]}" tests/launcher_install_storage_test.cpp source/launcher_install_storage.cpp source/resource_download.cpp source/resource_pack_local.cpp -lcrypto -lz -o "$OUT/install_storage"
mkdir "$TEMP/install-storage"; "$OUT/install_storage" "$TEMP/install-storage"
build_test server_pack_merge tests/launcher_server_pack_job_test.cpp source/launcher_server_pack_job.cpp
build_test server_model_job tests/launcher_server_model_job_test.cpp
build_test task_gate tests/launcher_task_gate_test.cpp
build_test join_materials tests/launcher_join_materials_test.cpp source/launcher_join_materials.cpp
build_test client_preferences tests/launcher_client_preferences_test.cpp
build_test conduct_review tests/conduct_review_ui_test.cpp
build_test server_notice_dialog tests/server_notice_dialog_ui_test.cpp
build_test modal_input tests/modal_input_test.cpp
build_test native_module_ui tests/native_module_ui_test.cpp
build_test native_ui_bindings tests/native_ui_bindings_test.cpp
build_test native_extension_key_routing tests/native_extension_key_routing_test.cpp
build_test native_status_overlay tests/native_status_overlay_test.cpp
build_test native_module_preferences tests/native_module_preferences_test.cpp
build_test native_module_preference_panel tests/native_module_preference_panel_test.cpp
build_test native_module_action_panel tests/native_module_action_panel_test.cpp
build_test native_module_ui_bridge tests/native_module_ui_bridge_test.cpp
build_test native_menu_ui tests/native_menu_ui_test.cpp
build_test native_menu_presentation tests/native_menu_presentation_test.cpp
build_test native_menu_panel tests/native_menu_panel_test.cpp source/native_menu_gameplay.cpp
build_test fabric_profile_editor tests/fabric_profile_editor_test.cpp
build_test dns tests/dns_srv_test.cpp source/dns_srv.cpp source/app_endpoint.cpp
build_test catalog "${JSON_CFLAGS[@]}" tests/launcher_versions_test.cpp source/launcher_versions.cpp "${JSON_LIBS[@]}" -lcrypto
"$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" tests/instance_registry_test.cpp source/instance_registry.cpp source/instance_export_integrity.cpp source/instance_slots.cpp source/launcher_versions.cpp source/store_receipt.cpp source/modrinth_store.cpp source/resource_download.cpp source/resource_pack_local.cpp "${JSON_LIBS[@]}" -lz -lcrypto -o "$OUT/instances"
mkdir "$TEMP/instances"; "$OUT/instances" "$TEMP/instances"
"$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" tests/launcher_catalog_view_test.cpp source/launcher_catalog_view.cpp source/instance_registry.cpp source/instance_export_integrity.cpp source/instance_slots.cpp source/launcher_versions.cpp source/store_receipt.cpp source/modrinth_store.cpp source/resource_download.cpp source/resource_pack_local.cpp "${JSON_LIBS[@]}" -lz -lcrypto -o "$OUT/catalog_view"
mkdir "$TEMP/catalog-view"; if [[ -n "${VOXELLINK_VERIFIED_VERSION_METADATA:-}" ]]; then "$OUT/catalog_view" "$TEMP/catalog-view" "$VOXELLINK_VERIFIED_VERSION_METADATA"; else "$OUT/catalog_view" "$TEMP/catalog-view"; fi
"$CXX" "${FLAGS[@]}" tests/instance_export_integrity_test.cpp source/instance_export_integrity.cpp -lcrypto -o "$OUT/export_integrity"
mkdir "$TEMP/export-integrity"; "$OUT/export_integrity" "$TEMP/export-integrity"
"$CXX" "${FLAGS[@]}" -DVOXELLINK_AUTH_TRUST_OPENSSL tests/trust_bootstrap_test.cpp source/auth_trust.cpp -lcrypto -o "$OUT/trust"
mkdir "$TEMP/trust"; "$OUT/trust" third_party/trust/reviewed_ca.pem "$TEMP/trust"
"$CXX" "${FLAGS[@]}" tests/resource_resume_test.cpp source/auth_trust.cpp source/resource_pack_local.cpp -lcrypto -lcurl -lz -o "$OUT/resume"
mkdir "$TEMP/resume"; "$OUT/resume" "$TEMP/resume"
build_test update "${JSON_CFLAGS[@]}" tests/launcher_updates_test.cpp source/launcher_updates.cpp "${JSON_LIBS[@]}" -lcrypto
build_test account_selector tests/account_selection_test.cpp source/account_selection.cpp
build_test account_archive_init tests/account_archive_init_test.cpp
store_sources=(source/launcher_store_transaction.cpp source/launcher_store_job.cpp source/mod_library.cpp source/resource_pack_format.cpp source/store_receipt.cpp source/modrinth_store.cpp source/resource_download.cpp source/resource_pack_local.cpp)
 "$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/launcher_store_transaction_test.cpp "${store_sources[@]}" "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/store_transaction"
mkdir "$TEMP/store-transaction"; "$OUT/store_transaction" "$TEMP/store-transaction"
build_test active_store_identities "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/active_store_identities_test.cpp "${store_sources[@]}" "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto
build_test package_activation "${JSON_CFLAGS[@]}" tests/launcher_package_update_test.cpp source/launcher_package_update.cpp source/modrinth_store.cpp "${JSON_LIBS[@]}"
"$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/verified_active_store_test.cpp "${store_sources[@]}" "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/verified_active_store"
python3 tests/verified_active_store_fixture.py "$OUT/verified_active_store" "$TEMP/verified-store"
"$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" tests/instance_receipt_transfer_test.cpp source/instance_registry.cpp source/instance_export_integrity.cpp source/instance_slots.cpp source/launcher_versions.cpp source/store_receipt.cpp source/modrinth_store.cpp source/resource_download.cpp source/resource_pack_local.cpp "${JSON_LIBS[@]}" -lz -lcrypto -o "$OUT/instance_receipt_transfer"
python3 tests/verified_active_store_fixture.py "$OUT/instance_receipt_transfer" "$TEMP/instance-receipt"
# Local mod inspection is inert: no Java code or network.
"$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/launcher_mod_inspection_test.cpp source/launcher_mod_inspection.cpp source/native_mod_assets.cpp source/native_mod_resource_archive.cpp "${store_sources[@]}" source/mod_material.cpp source/mod_texture.cpp source/atlas.cpp source/mods.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/mod_inspection"
python3 tests/native_mod_assets_fixture.py "$TEMP/mod-inspection"
"$OUT/mod_inspection" "$TEMP/mod-inspection"
build_test modrinth_dependency_regression "${JSON_CFLAGS[@]}" tests/modrinth_dependency_regression_test.cpp source/modrinth_store.cpp source/resource_download.cpp source/resource_pack_local.cpp source/store_receipt.cpp "${JSON_LIBS[@]}" -lz -lcrypto
build_test version_mapping tests/version_mapping_test.cpp source/version_mapping.cpp
build_test version_terrain tests/version_terrain_test.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/wire.cpp source/world.cpp -lz -pthread -lcrypto
"$CXX" "${FLAGS[@]}" -DVOXELLINK_TRANSPORT_CRYPTO tests/legacy_crypto_test.cpp source/mc_crypto779.cpp source/wire.cpp -lcrypto -o "$OUT/legacy_crypto"
python3 tests/legacy_crypto_oracle.py "$OUT/legacy_crypto"
build_test native_extension tests/native_extension_session_test.cpp source/native_extension_session.cpp source/mods_wire.cpp source/mods.cpp source/wire.cpp
build_test pickup_gesture tests/pickup_gesture_test.cpp
build_test flight_gesture tests/flight_gesture_test.cpp
build_test chat_utf8 tests/test_gameplay_chat_utf8.cpp source/gameplay.cpp source/lectern.cpp
build_test workstation_quick tests/test_workstation_quick.cpp source/gameplay.cpp source/lectern.cpp
build_test creative_catalog tests/creative_catalog_ui_test.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_ui.cpp
build_test workstation_choice tests/workstation_choice_ui_test.cpp source/gameplay.cpp source/lectern.cpp
build_test recipe_book_ui tests/recipe_book_ui_test.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_ui.cpp
build_test ui_sprite_blit tests/ui_sprite_blit_test.cpp
build_test inventory_modal tests/inventory_modal_controller_test.cpp source/inventory_modal_controller.cpp source/launcher_draw.cpp source/bitmap_font_catalog.cpp source/gui_sprite_catalog.cpp source/mod_texture.cpp source/map_visuals.cpp source/map_art_catalog.cpp source/launcher.cpp source/session_menu.cpp source/local_settings.cpp source/server_profile_editor.cpp source/server_profiles.cpp source/app_endpoint.cpp source/gameplay_ui.cpp source/gameplay_controls.cpp source/gameplay.cpp source/lectern.cpp -lz
build_test particle_visuals tests/particle_visuals_test.cpp source/particle_visuals.cpp source/atlas.cpp

"$CXX" "${FLAGS[@]}" tests/launcher_recovery_test.cpp source/launcher_recovery.cpp -o "$OUT/recovery"
mkdir "$TEMP/recovery"; "$OUT/recovery" "$TEMP/recovery"
build_test ui_text tests/ui_text_test.cpp
build_test extension_keyboard tests/extension_keyboard_test.cpp
build_test recipes tests/recipe_catalog_test.cpp source/gameplay.cpp source/lectern.cpp source/recipe_catalog.cpp
build_test actual_recipe_book tests/test_recipe_book_779.cpp source/recipe_book_779.cpp source/gameplay.cpp source/lectern.cpp source/wire.cpp
build_test transfer_prompt tests/transfer_prompt_ui_test.cpp source/app_endpoint.cpp
build_test lectern_domain tests/test_lectern.cpp source/gameplay.cpp source/lectern.cpp
build_test armor_trim tests/test_armor_trim.cpp source/gameplay.cpp source/lectern.cpp
build_test smithing_stacks tests/test_smithing_stacks.cpp source/gameplay.cpp source/lectern.cpp
build_test lectern_reader tests/lectern_reader_ui_test.cpp source/gameplay.cpp source/lectern.cpp
build_test sign_editor tests/sign_editor_ui_test.cpp source/gameplay_ui.cpp source/gameplay.cpp source/lectern.cpp
build_test hand_book_reader tests/hand_book_reader_ui_test.cpp
build_test map_preview tests/map_preview_ui_test.cpp source/map_visuals.cpp
build_test mount_inventory_layout tests/mount_inventory_layout_test.cpp
build_test mount_inventory_view tests/mount_inventory_view_test.cpp source/gameplay_ui.cpp source/gameplay.cpp source/lectern.cpp
build_test view_touch tests/view_touch_test.cpp
build_test death_notice tests/death_notice_ui_test.cpp
build_test player_status tests/player_status_ui_test.cpp
build_test multiplayer_panel tests/multiplayer_panel_test.cpp
build_test recipe_preference_ui tests/recipe_preference_ui_test.cpp
build_test server_links_ui tests/server_links_ui_test.cpp
build_test item_details_ui tests/item_details_ui_test.cpp source/gameplay.cpp source/lectern.cpp
build_test sleep_ui tests/sleep_ui_test.cpp
build_test text_caret tests/ui_text_caret_test.cpp
build_test writable_book_editor tests/book_editor_ui_test.cpp source/gameplay_ui.cpp source/gameplay.cpp source/lectern.cpp
build_test held_item_shortcut tests/held_item_shortcut_test.cpp source/gameplay.cpp source/lectern.cpp
build_test keyboard_rename tests/keyboard_rename_test.cpp source/gameplay_ui.cpp source/gameplay.cpp source/lectern.cpp
build_test stonecutter_stack tests/test_stonecutter_stack.cpp source/gameplay.cpp source/lectern.cpp
build_test signed_chat -DVOXELLINK_TRANSPORT_CRYPTO tests/signed_chat_verify779_test.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/map_data_779.cpp source/recipe_book_779.cpp source/wire.cpp source/version_mapping.cpp source/mc_crypto779.cpp -lcrypto
build_test nametag tests/entity_nametag_test.cpp source/entity_nametag.cpp source/visual_glyphs.cpp
build_test atmosphere tests/world_atmosphere_test.cpp source/world_atmosphere.cpp source/mods.cpp source/section_lighting.cpp source/world.cpp
if [[ -n "${VOXELLINK_VERIFIED_VERSION_METADATA:-}" ]]; then
    "$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" tests/version_installation_test.cpp source/launcher_versions.cpp "${JSON_LIBS[@]}" -lcrypto -o "$OUT/version_installation"
    mkdir "$TEMP/version-metadata"; "$OUT/version_installation" "$VOXELLINK_VERIFIED_VERSION_METADATA" "$TEMP/version-metadata"
fi
if [[ -n "${VOXELLINK_TEST_CIA:-}" ]]; then
    "$OUT/update" "$VOXELLINK_TEST_CIA" "$(sha256sum "$VOXELLINK_TEST_CIA"|cut -d' ' -f1)" "${VOXELLINK_TEST_REVISION:-89}"
fi
if [[ -n "${VOXELLINK_VERIFIED_CLIENT_JAR:-}" ]]; then
    # App-private derived content is written only into this dedicated test
    # directory, never committed, and the original owner archive is read-only.
    optional=()
    for f in source/native_sign_projection.cpp source/native_banner_projection.cpp source/native_font_projection.cpp source/bitmap_font_catalog.cpp source/native_gui_projection.cpp source/gui_sprite_catalog.cpp source/native_armor_trim_projection.cpp source/armor_trim_visuals.cpp source/native_world_actor_art.cpp source/world_actor_art.cpp source/native_particle_projection.cpp source/particle_sprite_catalog.cpp source/native_map_projection.cpp source/map_art_catalog.cpp source/native_item_style_projection.cpp source/item_style_catalog.cpp source/native_sky_art_projection.cpp source/sky_art_catalog.cpp; do [[ ! -f "$f" ]] || optional+=("$f"); done
    "$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/native_version_assets_test.cpp source/native_version_assets.cpp source/native_item_projection.cpp source/native_actor_projection.cpp "${optional[@]}" source/resource_download.cpp source/mod_texture.cpp source/texture_override.cpp source/native_resource_pack.cpp source/resource_pack_local.cpp source/item_icons.cpp source/full_vanilla_materials.cpp source/world.cpp source/resource_catalog_override.cpp source/atlas.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/native_version"
    mkdir "$TEMP/native-version"
    python3 tests/native_version_pack_fixture.py "$TEMP/native-version/test.zip"
    "$OUT/native_version" "$VOXELLINK_VERIFIED_CLIENT_JAR" "$TEMP/native-version" "$TEMP/native-version/test.zip"
    "$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/prepared_visual_materials_test.cpp source/prepared_visual_materials.cpp source/full_vanilla_materials.cpp source/fluid_animation.cpp source/block_texture_animations.cpp source/atlas.cpp source/world.cpp source/native_resource_pack.cpp source/resource_pack_local.cpp source/texture_override.cpp source/mod_texture.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/prepared_visual_materials"
    mkdir "$TEMP/prepared-visual"; "$OUT/prepared_visual_materials" "$TEMP/native-version/native-assets-779-v17" "$TEMP/prepared-visual"
    "$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/source_cache_cleanup_test.cpp source/launcher_install.cpp source/native_version_assets.cpp source/native_item_projection.cpp source/native_actor_projection.cpp "${optional[@]}" source/resource_download.cpp source/mod_texture.cpp source/texture_override.cpp source/native_resource_pack.cpp source/resource_pack_local.cpp source/item_icons.cpp source/full_vanilla_materials.cpp source/world.cpp source/resource_catalog_override.cpp source/atlas.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/source_cache_cleanup"
    mkdir "$TEMP/source-cache"; "$OUT/source_cache_cleanup" "$TEMP/source-cache" "$TEMP/native-version"
    "$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/launcher_local_pack_test.cpp source/launcher_local_pack.cpp source/native_layered_assets.cpp source/native_layered_install.cpp source/native_version_assets.cpp source/native_item_projection.cpp source/native_actor_projection.cpp "${optional[@]}" source/resource_download.cpp source/mod_texture.cpp source/texture_override.cpp source/native_resource_pack.cpp source/resource_pack_local.cpp source/item_icons.cpp source/full_vanilla_materials.cpp source/world.cpp source/resource_catalog_override.cpp source/atlas.cpp source/fluid_animation.cpp source/block_texture_animations.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/launcher_local_pack"
    mkdir "$TEMP/local-pack"; python3 tests/native_layered_assets_fixture.py "$TEMP/local-pack"
    "$OUT/launcher_local_pack" "$VOXELLINK_VERIFIED_CLIENT_JAR" "$TEMP/native-version" "$TEMP/local-pack"
fi
echo "Focused overhaul host acceptance passed."
