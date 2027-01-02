#!/usr/bin/env bash
# Independent launcher lifecycle/receipt tests; no account or external network.
# Optional VOXELLINK_OWNER_V17_ROOT points to an existing verified private V17
# catalog, read only. VOXELLINK_VERIFIED_VERSION_METADATA is optional metadata.
set -euo pipefail
cd "$(dirname "$0")/.."
CXX=${CXX:-g++}
OUT=${VOXELLINK_LAUNCHER_TEST_OUT:-build/host/launcher-focused}
mkdir -p "$OUT"
TEMP=$(mktemp -d "$OUT/run.XXXXXX")
trap 'rm -rf -- "$TEMP"' EXIT
if [[ -z "${HOST_JSON_LIBS:-}" ]]; then HOST_JSON_CFLAGS=$(pkg-config --cflags jansson);HOST_JSON_LIBS=$(pkg-config --libs jansson);fi
read -r -a JSON_CFLAGS <<< "${HOST_JSON_CFLAGS:-}";read -r -a JSON_LIBS <<< "$HOST_JSON_LIBS"
FLAGS=(-std=c++17 -O1 -Wall -Wextra -Wpedantic -Iinclude -ffunction-sections -fdata-sections "${JSON_CFLAGS[@]}")
COMMON=()
for file in instance_registry instance_export_integrity instance_slots launcher_versions store_receipt modrinth_store resource_download resource_pack_local launcher_catalog_view; do
    "$CXX" "${FLAGS[@]}" -c "source/$file.cpp" -o "$OUT/$file.o";COMMON+=("$OUT/$file.o")
done
for test in instance_registry launcher_catalog_view; do
    "$CXX" "${FLAGS[@]}" "tests/${test}_test.cpp" "${COMMON[@]}" "${JSON_LIBS[@]}" -lz -lcrypto -Wl,--gc-sections -o "$OUT/$test";mkdir "$TEMP/$test"
done
"$OUT/instance_registry" "$TEMP/instance_registry"
if [[ -n "${VOXELLINK_VERIFIED_VERSION_METADATA:-}" ]];then "$OUT/launcher_catalog_view" "$TEMP/launcher_catalog_view" "$VOXELLINK_VERIFIED_VERSION_METADATA";else "$OUT/launcher_catalog_view" "$TEMP/launcher_catalog_view";fi
"$CXX" "${FLAGS[@]}" -Werror tests/catalog_retention_test.cpp source/catalog_retention.cpp -o "$OUT/retention";mkdir "$TEMP/retention";"$OUT/retention" "$TEMP/retention"
"$CXX" "${FLAGS[@]}" -Werror tests/launcher_join_materials_test.cpp source/launcher_join_materials.cpp -o "$OUT/join";"$OUT/join"
"$CXX" "${FLAGS[@]}" -Werror tests/launcher_recovery_test.cpp source/launcher_recovery.cpp -o "$OUT/recovery";mkdir "$TEMP/recovery";"$OUT/recovery" "$TEMP/recovery"
if [[ -n "${VOXELLINK_OWNER_V17_ROOT:-}" ]];then
    if [[ -z "${HOST_MINIZIP_LIBS:-}" ]];then HOST_MINIZIP_CFLAGS=$(pkg-config --cflags minizip);HOST_MINIZIP_LIBS=$(pkg-config --libs minizip);fi
    read -r -a ZIP_CFLAGS <<< "${HOST_MINIZIP_CFLAGS:-}";read -r -a ZIP_LIBS <<< "$HOST_MINIZIP_LIBS"
    "$CXX" "${FLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/prepared_visual_materials_test.cpp source/prepared_visual_materials.cpp source/full_vanilla_materials.cpp source/fluid_animation.cpp source/block_texture_animations.cpp source/atlas.cpp source/world.cpp source/native_resource_pack.cpp source/texture_override.cpp source/mod_texture.cpp "$OUT/resource_pack_local.o" "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -Wl,--gc-sections -o "$OUT/prepared_visual"
    mkdir "$TEMP/prepared";"$OUT/prepared_visual" "$VOXELLINK_OWNER_V17_ROOT" "$TEMP/prepared"
fi
echo 'Focused launcher acceptance passed.'
