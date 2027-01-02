#!/usr/bin/env bash
# Neutral resource/metadata tests; owner archive tests are opt-in local files.
set -euo pipefail
cd "$(dirname "$0")/.."
out=${HOST_RESOURCE_TEST_DIR:-build/host/resource-extended}; mkdir -p "$out"
compiler=${CXX:-g++}
# Supply HOST_CPPFLAGS/HOST_LIBS where the platform uses nonstandard local
# development headers. Never install dependencies or download a client here.
read -r -a cflags <<< "${HOST_CPPFLAGS:-$(pkg-config --cflags jansson minizip openssl zlib 2>/dev/null || true)}"
read -r -a libs <<< "${HOST_LIBS:-$(pkg-config --libs jansson minizip openssl zlib 2>/dev/null || echo '-ljansson -lminizip -lcrypto -lz')}"
flags=(-std=c++17 -O2 -Wall -Wextra -Iinclude "${cflags[@]}")
build(){ local test=$1;shift;"$compiler" "${flags[@]}" "tests/${test}_test.cpp" "$@" "${libs[@]}" -o "$out/$test"; }
python3 tests/native_mod_assets_fixture.py "$out/mod-fixture"
python3 tests/native_extended_resource_fixture.py "$out/pack-fixture"
mod=(source/native_mod_assets.cpp source/native_mod_resource_archive.cpp source/resource_download.cpp source/mods.cpp source/mod_material.cpp source/mod_texture.cpp source/atlas.cpp)
for test in native_mod_assets native_mod_rotation;do build "$test" "${mod[@]}";done
"$out/native_mod_assets" "$out/mod-fixture"
"$out/native_mod_rotation" "$out/mod-fixture/cardinal.jar"
base=(source/pack_sound_definitions.cpp source/sound_effect_catalog.cpp source/resource_download.cpp source/resource_pack_local.cpp)
build pack_sound_definitions "${base[@]}"; "$out/pack_sound_definitions" "$out/pack-fixture/sound"
build pack_sound_layers source/pack_sound_layers.cpp source/texture_override.cpp "${base[@]}"; "$out/pack_sound_layers"
build resource_pack_format source/resource_pack_format.cpp; "$out/resource_pack_format"
build vanilla_registry_names source/vanilla_registry_names.cpp; "$out/vanilla_registry_names"
build mod_library source/mod_library.cpp source/store_receipt.cpp source/modrinth_store.cpp source/resource_pack_format.cpp source/resource_download.cpp source/resource_pack_local.cpp; python3 tests/mod_library_fixture.py "$out/mod_library"
if [[ $# -eq 0 ]];then exit 0;fi
if [[ $# -ne 2 || $1 != --owner-jar || ! -f $2 ]];then echo 'Optional: --owner-jar /local/authorized/client.jar' >&2;exit 2;fi
jar=$2
owner=(source/native_item_projection.cpp source/resource_download.cpp source/resource_pack_local.cpp source/mod_texture.cpp source/texture_override.cpp source/native_resource_pack.cpp source/item_icons.cpp source/full_vanilla_materials.cpp source/resource_catalog_override.cpp source/atlas.cpp source/world.cpp)
build native_font_projection source/native_font_projection.cpp source/bitmap_font_catalog.cpp "${owner[@]}"; "$out/native_font_projection" "$jar" "$out/pack-fixture/font/overlay.zip"
build native_gui_projection source/native_gui_projection.cpp source/gui_sprite_catalog.cpp "${owner[@]}"; "$out/native_gui_projection" "$jar" "$out/pack-fixture/gui/overlay.zip"
build native_particle_projection source/native_particle_projection.cpp source/particle_sprite_catalog.cpp "${owner[@]}"; "$out/native_particle_projection" "$jar" "$out/pack-fixture/particle/overlay.zip"

build native_map_projection source/native_map_projection.cpp source/map_art_catalog.cpp "${owner[@]}"; "$out/native_map_projection" "$jar" "$out/pack-fixture/map/overlay.zip"
build native_item_style_projection source/native_item_style_projection.cpp source/item_style_catalog.cpp source/vanilla_registry_names.cpp "${owner[@]}"; "$out/native_item_style_projection" "$jar" "$out/pack-fixture/item-style/overlay.zip"
