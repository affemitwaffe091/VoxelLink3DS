#!/usr/bin/env bash
# Focused functional host acceptance suite; compile each shared TU once.
# Synthetic provider and loopback fixtures ONLY. No account/service requests,
# proprietary assets, emulator profile access, or public server traffic.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ -n "${VOXELLINK_COMPILE_LOCK:-}" ]];then
    exec 9>"$VOXELLINK_COMPILE_LOCK"
    flock -n 9 || { echo "Shared compile slot occupied";exit 17; }
fi
CXX="${CXX:-g++}"; AR="${AR:-ar}"
OUT=build/host/network-overhaul
mkdir -p "$OUT"
flags=(-std=c++17 -O1 -Wall -Wextra -Wpedantic -Werror -Iinclude -DVOXELLINK_TRANSPORT_CRYPTO -DVOXELLINK_ADAPTER_QA)
sources=(mc_protocol version_mapping resource_pack_stack resource_pack_local wire world mc_crypto779 client_session vanilla_registry_names server_dialog_779 sign_editor_779 map_data_779 block_entity_visuals connection_dial dns_srv native_extension_session mods_wire sound_events section_lighting app_endpoint gameplay gameplay_controls gameplay_wire recipe_book_779 lectern mods)
objects=()
for unit in "${sources[@]}";do
    "$CXX" "${flags[@]}" -c "source/$unit.cpp" -o "$OUT/$unit.o"
    objects+=("$OUT/$unit.o")
done
"$AR" rcs "$OUT/network.a" "${objects[@]}"
suites=(version_mapping_test version_terrain_test protocol_updates_test test_gameplay_wire online_client_session_test socket_connect_test test_recipe_book_779 test_lectern test_armor_trim test_smithing_stacks test_stonecutter_stack test_gameplay_chat_utf8 test_sign_editor_779 test_map_data_779 test_book_hash test_book_edit test_cooldown_potion test_anvil_unicode vanilla_registry_names_test test_workstation_quick test_server_directed_click test_observed_stack_equal test_lodestone test_hunger_sprint test_use_effects test_movement_attributes test_sleep_wake test_effect_motion test_server_links_779 test_server_dialog_779 test_server_rotation test_gameplay_glide test_glide_physics test_chat_revision signed_chat_verify779_test)
for suite in "${suites[@]}";do
    "$CXX" "${flags[@]}" "tests/$suite.cpp" "$OUT/network.a" -lz -lcrypto -pthread -o "$OUT/$suite"
    if [[ "$suite" != online_client_session_test ]];then "$OUT/$suite";fi
done
fixture=(python3 tests/mc_fixture_779.py "$OUT/online_client_session_test" --encrypted --neutral-online)
"${fixture[@]}" --protocol-774
"${fixture[@]}" --protocol-777 --legacy-client-inventory
"${fixture[@]}" --protocol-778 --neutral-preconnected
"${fixture[@]}" --neutral-cookie-transfer
"${fixture[@]}" --neutral-utf8-command
"${fixture[@]}" --neutral-native-extension
"${fixture[@]}" --neutral-sign-editor
"${fixture[@]}" --neutral-recipe-preferences
"${fixture[@]}" --neutral-rich-links
"${fixture[@]}" --neutral-notice-wake
"$CXX" -std=c++17 -Wall -Wextra -Wpedantic -Werror -Iinclude -DVOXELLINK_MC_AUTH -fsyntax-only source/auth_worker.cpp source/auth_minecraft.cpp
echo "Network overhaul targeted functional host suite PASS (neutral only)"
