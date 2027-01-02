#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $# != 3 ]]; then echo 'Usage: owner-local verified V17 directory, original fixture JAR, exact generated NFG'; exit 2; fi
base=$1; jar=$2; facts=$3
out=build/host/native-mod-render; mkdir -p "$out"
read -r -a JSON_CFLAGS <<< "${JANSSON_CFLAGS:-$(pkg-config --cflags jansson 2>/dev/null || true)}"
read -r -a JSON_LIBS <<< "${JANSSON_LIBS:-$(pkg-config --libs jansson 2>/dev/null || printf '%s' -ljansson)}"
read -r -a ZIP_CFLAGS <<< "${MINIZIP_CFLAGS:-$(pkg-config --cflags minizip 2>/dev/null || true)}"
read -r -a ZIP_LIBS <<< "${MINIZIP_LIBS:-$(pkg-config --libs minizip 2>/dev/null || printf '%s' -lminizip)}"
flags=(-std=c++17 -O1 -Wall -Wextra -Werror -Iinclude -ffunction-sections -fdata-sections "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}")
compile(){ local name=$1; shift; "${CXX:-g++}" "${flags[@]}" "$@" -Wl,--gc-sections "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$out/$name"; }
compile precise tests/native_mod_precise_geometry_test.cpp source/mods.cpp source/mod_material.cpp source/native_mod_terrain_materials.cpp source/full_vanilla_materials.cpp source/atlas.cpp source/world.cpp source/mesh.cpp source/textured_mesh.cpp source/compact_atlas.cpp source/fluid_surface.cpp source/section_lighting.cpp
"$out/precise" "$base"
compile capacity tests/native_mod_material_capacity_test.cpp source/mod_material.cpp source/mods.cpp source/atlas.cpp
"$out/capacity"
compile exact_bridge tests/native_mod_material_bridge_test.cpp source/native_mod_material_bridge.cpp source/native_mod_terrain_materials.cpp source/native_mod_visuals.cpp source/native_mod_assets.cpp source/native_mod_resource_archive.cpp source/resource_download.cpp source/native_item_projection.cpp source/mod_material.cpp source/mods.cpp source/mod_texture.cpp source/atlas.cpp source/native_gameplay_facts.cpp source/native_gameplay_fact_install.cpp source/full_vanilla_materials.cpp source/item_icons.cpp
"$out/exact_bridge" "$base" "$jar" "$facts"
compile actor_registry tests/native_entity_visuals_test.cpp source/native_entity_visuals.cpp source/native_entity_gameplay.cpp source/native_gameplay_facts.cpp source/native_gameplay_fact_install.cpp source/mod_skeletal_cache.cpp source/mods.cpp source/resource_download.cpp
"$out/actor_registry"
python3 tools/generate-native-actor-fixture.py "$out/signal_orb-data"
compile signal_orb tests/signal_orb_skeletal_test.cpp source/mod_skeletal_model.cpp source/mod_numeric_animation.cpp source/mod_skeletal_cache.cpp source/mod_texture.cpp source/atlas.cpp
"$out/signal_orb" "$out/signal_orb-data"
