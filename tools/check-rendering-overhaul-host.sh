#!/usr/bin/env bash
# Focused renderer acceptance, independent of emulator/account. Original
# owner-local actor catalog/JAR can be supplied explicitly, never fetched.
set -euo pipefail
cd "$(dirname "$0")/.."
CXX=${CXX:-g++}
FLAGS=(-std=c++17 -O2 -Wall -Wextra -Iinclude -ffunction-sections -fdata-sections -Wl,--gc-sections)
OUT=build/host/rendering-overhaul
mkdir -p "$OUT"
MESH=(source/compact_atlas.cpp source/mesh.cpp source/section_lighting.cpp source/world.cpp source/atlas.cpp source/biome_tints.cpp source/fluid_surface.cpp source/indexed_quads.cpp source/mods.cpp)
ACTOR=(source/actor_metadata.cpp source/actor_skins.cpp source/armor_trim_visuals.cpp source/world_actor_art.cpp source/atlas.cpp source/mods.cpp)
build_run(){ local name=$1;shift;"$CXX" "${FLAGS[@]}" "tests/$name.cpp" "$@" -o "$OUT/$name";"$OUT/$name"; }
for test in ambient_occlusion_test sky_light_mesh_test precise_geometry_test; do build_run "$test" "${MESH[@]}"; done
build_run world_fog_test source/world_atmosphere.cpp source/fluid_surface.cpp
build_run world_atmosphere_test source/world_atmosphere.cpp source/mods.cpp source/section_lighting.cpp source/world.cpp
build_run particle_visuals_test source/particle_visuals.cpp source/atlas.cpp
build_run particle_debris_test source/particle_debris_atlas.cpp source/particle_visuals.cpp source/atlas.cpp
build_run particle_sprite_visuals_test source/particle_visuals.cpp source/atlas.cpp
build_run config_visual_swap_test
build_run actor_scale_test
build_run actor_light_test source/section_lighting.cpp source/world.cpp
build_run scaled_camera_test source/touch_hud.cpp
build_run actor_motion_test source/actor_motion.cpp
build_run actor_tether_test source/actor_tether.cpp
build_run translucent_quad_order_test source/indexed_quads.cpp source/compact_atlas.cpp source/mesh.cpp source/atlas.cpp source/world.cpp source/section_lighting.cpp source/biome_tints.cpp source/fluid_surface.cpp source/mods.cpp
build_run map_visuals_test source/map_visuals.cpp
build_run spectator_camera_test source/spectator_camera.cpp
build_run skin_residency_test source/skin_residency.cpp
build_run entity_visual_effects_test source/entity_visual_effects.cpp source/vanilla_registry_names.cpp
build_run visual_glyphs_test source/visual_glyphs.cpp source/entity_nametag.cpp
build_run text_display_visuals_test source/text_display_visuals.cpp source/visual_glyphs.cpp source/block_actor_visuals.cpp
build_run font_visual_bridge_test source/font_visual_bridge.cpp source/bitmap_font_catalog.cpp source/visual_glyphs.cpp source/entity_nametag.cpp
build_run item_icon_context_test source/item_icon_context.cpp source/item_icons.cpp source/mod_texture.cpp -lz
if [[ -n "${VOXELLINK_OWNER_COMPLETE_ACTOR_VAE:-}" ]]; then
 "$CXX" "${FLAGS[@]}" tests/actor_complete_model_test.cpp source/actor_skins.cpp source/armor_trim_visuals.cpp source/world_actor_art.cpp source/atlas.cpp -o "$OUT/actor_complete_model_test"
 "$OUT/actor_complete_model_test" "$VOXELLINK_OWNER_COMPLETE_ACTOR_VAE"
fi
if [[ -n "${VOXELLINK_OWNER_ACTOR_VAE:-}" ]]; then
 for test in actor_appearances_test actor_use_visual_test actor_gear2_test actor_family_models_test; do
  "$CXX" "${FLAGS[@]}" "tests/$test.cpp" "${ACTOR[@]}" -o "$OUT/$test"
  "$OUT/$test" "$VOXELLINK_OWNER_ACTOR_VAE"
 done
 "$CXX" "${FLAGS[@]}" tests/actor_presentation_test.cpp source/actor_presentation.cpp source/actor_trim_binding.cpp source/entity_visual_effects.cpp source/item_style_bridge.cpp source/item_style_catalog.cpp source/vanilla_registry_names.cpp source/map_visuals.cpp source/actor_motion.cpp source/actor_tether.cpp source/block_actor_visuals.cpp source/full_vanilla_materials.cpp source/compact_atlas.cpp source/mesh.cpp source/biome_tints.cpp source/fluid_surface.cpp source/indexed_quads.cpp "${ACTOR[@]}" source/item_icons.cpp source/mod_texture.cpp source/entity_model.cpp source/local_visual_types.cpp source/client_session.cpp source/block_entity_visuals.cpp source/sign_editor_779.cpp source/connection_dial.cpp source/dns_srv.cpp source/native_extension_session.cpp source/mods_wire.cpp source/sound_events.cpp source/section_lighting.cpp source/app_endpoint.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/wire.cpp source/world.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/map_data_779.cpp source/recipe_book_779.cpp -lz -lcrypto -pthread -o "$OUT/actor_presentation_test"
 "$OUT/actor_presentation_test" "$VOXELLINK_OWNER_ACTOR_VAE"
 "$CXX" "${FLAGS[@]}" tests/held_map_visuals_test.cpp source/map_visuals.cpp source/actor_skins.cpp source/armor_trim_visuals.cpp source/world_actor_art.cpp source/atlas.cpp -o "$OUT/held_map_visuals_test"
 "$OUT/held_map_visuals_test" "$VOXELLINK_OWNER_ACTOR_VAE"
 if [[ -n "${VOXELLINK_VERIFIED_CLIENT_JAR:-}" ]]; then
  read -r -a JSON_CFLAGS <<< "${HOST_JSON_CFLAGS:-$(pkg-config --cflags jansson)}"
  read -r -a JSON_LIBS <<< "${HOST_JSON_LIBS:-$(pkg-config --libs jansson)}"
  read -r -a ZIP_CFLAGS <<< "${HOST_MINIZIP_CFLAGS:-$(pkg-config --cflags minizip || true)}"
  read -r -a ZIP_LIBS <<< "${HOST_MINIZIP_LIBS:-$(pkg-config --libs minizip)}"
  "$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/native_actor_projection_test.cpp source/native_actor_projection.cpp source/native_item_projection.cpp source/resource_download.cpp source/resource_pack_local.cpp source/mod_texture.cpp source/actor_skins.cpp source/armor_trim_visuals.cpp source/atlas.cpp source/block_texture_animations.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/native_actor_projection_test"
  "$OUT/native_actor_projection_test" "$VOXELLINK_VERIFIED_CLIENT_JAR" "$VOXELLINK_OWNER_ACTOR_VAE"
  "$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/native_sky_art_test.cpp source/native_sky_art_projection.cpp source/sky_art_catalog.cpp source/native_item_projection.cpp source/resource_download.cpp source/resource_pack_local.cpp source/mod_texture.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/native_sky_art_test"
  "$OUT/native_sky_art_test" "$VOXELLINK_VERIFIED_CLIENT_JAR" "$OUT/owner-private-sky-art.vsk"
  "$CXX" "${FLAGS[@]}" tests/world_sky_art_test.cpp source/world_sky_art.cpp source/sky_art_catalog.cpp source/atlas.cpp -o "$OUT/world_sky_art_test"
  "$OUT/world_sky_art_test" "$OUT/owner-private-sky-art.vsk"
  "$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/native_crack_art_test.cpp source/native_crack_projection.cpp source/crack_art.cpp source/gameplay.cpp source/lectern.cpp source/atlas.cpp source/native_item_projection.cpp source/resource_download.cpp source/resource_pack_local.cpp source/mod_texture.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/native_crack_art_test"
  "$OUT/native_crack_art_test" "$VOXELLINK_VERIFIED_CLIENT_JAR" "$OUT/owner-private-crack-art.vcr"
  if [[ -n "${VOXELLINK_OWNER_WORLD_ACTOR_ART_VPA:-}" ]]; then
   "$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/native_world_actor_art_test.cpp source/native_world_actor_art.cpp source/world_actor_art.cpp source/native_item_projection.cpp source/resource_download.cpp source/resource_pack_local.cpp source/mod_texture.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/native_world_actor_art_test"
   "$OUT/native_world_actor_art_test" "$VOXELLINK_VERIFIED_CLIENT_JAR" "$VOXELLINK_OWNER_WORLD_ACTOR_ART_VPA"
   "$CXX" "${FLAGS[@]}" tests/world_actor_art_test.cpp source/world_actor_art.cpp source/actor_skins.cpp source/armor_trim_visuals.cpp source/atlas.cpp -o "$OUT/world_actor_art_test"
   "$OUT/world_actor_art_test" "$VOXELLINK_OWNER_WORLD_ACTOR_ART_VPA" "$VOXELLINK_OWNER_ACTOR_VAE"
  fi
  if [[ -n "${VOXELLINK_OWNER_TRIMS_VTR:-}" ]]; then
   "$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/native_armor_trim_projection_test.cpp source/native_armor_trim_projection.cpp source/armor_trim_visuals.cpp source/native_item_projection.cpp source/resource_download.cpp source/resource_pack_local.cpp source/mod_texture.cpp source/actor_skins.cpp source/atlas.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/native_armor_trim_projection_test"
   "$OUT/native_armor_trim_projection_test" "$VOXELLINK_VERIFIED_CLIENT_JAR" "$VOXELLINK_OWNER_TRIMS_VTR"
   "$CXX" "${FLAGS[@]}" tests/armor_trim_runtime_test.cpp source/armor_trim_visuals.cpp source/actor_skins.cpp source/atlas.cpp -o "$OUT/armor_trim_runtime_test"
   "$OUT/armor_trim_runtime_test" "$VOXELLINK_OWNER_TRIMS_VTR" "$VOXELLINK_OWNER_ACTOR_VAE"
   "$CXX" "${FLAGS[@]}" tests/actor_trim_binding_test.cpp source/actor_trim_binding.cpp source/actor_skins.cpp source/armor_trim_visuals.cpp source/world_actor_art.cpp source/atlas.cpp source/mods.cpp source/vanilla_registry_names.cpp -o "$OUT/actor_trim_binding_test"
   "$OUT/actor_trim_binding_test" "$VOXELLINK_OWNER_TRIMS_VTR" "$VOXELLINK_OWNER_ACTOR_VAE"
  fi
 fi
else
 echo "Owner-private actor catalogs not supplied: skipping private asset/metadata frame tests."
fi
if [[ -n "${VOXELLINK_OWNER_V17_ROOT:-}" ]]; then
 "$CXX" "${FLAGS[@]}" tests/map_art_bridge_test.cpp source/map_art_catalog.cpp source/map_visuals.cpp -o "$OUT/map_art_bridge_test"
 "$OUT/map_art_bridge_test" "$VOXELLINK_OWNER_V17_ROOT/native-map-art.vma"
 "$CXX" "${FLAGS[@]}" tests/item_style_bridge_test.cpp source/item_style_bridge.cpp source/item_style_catalog.cpp source/vanilla_registry_names.cpp source/mods.cpp -o "$OUT/item_style_bridge_test"
 "$OUT/item_style_bridge_test" "$VOXELLINK_OWNER_V17_ROOT/native-item-styles.vit"
fi
if [[ -n "${VOXELLINK_OWNER_VFT:-}" ]]; then
 if [[ -n "${VOXELLINK_OWNER_ACTOR_VAE:-}" ]]; then
  "$CXX" "${FLAGS[@]}" tests/block_actor_visuals_test.cpp source/block_actor_visuals.cpp source/actor_skins.cpp source/armor_trim_visuals.cpp source/world_actor_art.cpp source/full_vanilla_materials.cpp "${MESH[@]}" -o "$OUT/block_actor_visuals_test"
  "$OUT/block_actor_visuals_test" "$VOXELLINK_OWNER_VFT" "$VOXELLINK_OWNER_ACTOR_VAE"
 fi
 for test in chest_visuals_test shulker_visuals_test; do
  "$CXX" "${FLAGS[@]}" "tests/$test.cpp" "${MESH[@]}" source/full_vanilla_materials.cpp source/chest_visuals.cpp -o "$OUT/$test"
  "$OUT/$test" "$VOXELLINK_OWNER_VFT"
 done
fi
echo "Focused native renderer host acceptance passed."
