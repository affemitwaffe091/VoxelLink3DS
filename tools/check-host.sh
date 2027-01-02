#!/bin/sh
# Portable original code integration; outputs confined to build/host.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/host
CXX=${CXX:-g++}
CXXFLAGS='-std=c++17 -O1 -g -Wall -Wextra -Wpedantic -Werror -fsanitize=undefined -fno-sanitize-recover=all -Iinclude'
$CXX $CXXFLAGS tests/wire_test.cpp source/wire.cpp -o build/host/wire
build/host/wire
$CXX $CXXFLAGS tests/world_mesh_test.cpp source/world.cpp source/mesh.cpp source/section_lighting.cpp -o build/host/world_mesh
build/host/world_mesh
$CXX $CXXFLAGS tests/local_integration_test.cpp source/world.cpp source/mesh.cpp source/gameplay.cpp source/lectern.cpp source/section_lighting.cpp -o build/host/local_integration
build/host/local_integration
$CXX $CXXFLAGS tests/app_endpoint_test.cpp source/app_endpoint.cpp -o build/host/endpoint
build/host/endpoint
$CXX $CXXFLAGS tests/test_gameplay.cpp source/gameplay.cpp source/lectern.cpp -o build/host/gameplay
build/host/gameplay
$CXX $CXXFLAGS tests/mesh_jobs_test.cpp source/world.cpp source/mesh.cpp source/mesh_jobs.cpp -pthread source/section_lighting.cpp -o build/host/mesh_jobs
build/host/mesh_jobs
$CXX $CXXFLAGS tests/mods_test.cpp source/mods.cpp -o build/host/mods
build/host/mods
$CXX $CXXFLAGS tests/mods_wire_test.cpp source/mods.cpp source/mods_wire.cpp source/wire.cpp -o build/host/mods_wire
build/host/mods_wire
PYTHONDONTWRITEBYTECODE=1 python3 tests/mods_import_test.py build/host/mods
$CXX $CXXFLAGS tests/mc_protocol_test.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/wire.cpp source/world.cpp -lz -pthread -o build/host/protocol -lcrypto
python3 tests/mc_fixture_779.py build/host/protocol
python3 tests/mc_fixture_779.py build/host/protocol --visual
$CXX $CXXFLAGS tests/controlled_client_test.cpp source/client_session.cpp source/block_entity_visuals.cpp source/sign_editor_779.cpp source/connection_dial.cpp source/dns_srv.cpp source/native_extension_session.cpp source/mods_wire.cpp source/sound_events.cpp source/section_lighting.cpp source/app_endpoint.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/wire.cpp source/world.cpp source/mesh.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/vanilla_registry_names.cpp source/map_data_779.cpp source/recipe_book_779.cpp source/mods.cpp -lz -pthread -o build/host/controlled_client -lcrypto source/fabric_client_767.cpp source/native_gameplay_facts.cpp source/native_gameplay_fact_install.cpp source/resource_download.cpp source/fabric_session_767.cpp source/fabric_channels_767.cpp source/fabric_registry_sync_767.cpp source/legacy_recipe_wire_767.cpp -lcurl
python3 tests/mc_fixture_779.py build/host/controlled_client
python3 tests/mc_fixture_779.py build/host/controlled_client --visual
$CXX $CXXFLAGS tests/visibility_test.cpp source/world.cpp source/visibility.cpp -o build/host/visibility
$CXX $CXXFLAGS tests/lod_workload_test.cpp -o build/host/lod_workload
build/host/lod_workload
build/host/visibility
python3 tools/generate_collision_table.py --blocks tests/fixtures/collision-neutral-blocks.json --shapes tests/fixtures/collision-neutral-shapes.json --protocol 779 --version neutral-fixture-not-vanilla --source-note 'Original synthetic fixture only; no Minecraft assets' --output build/host/collision-neutral.vlc
$CXX $CXXFLAGS tests/test_collision_registry.cpp source/gameplay.cpp source/lectern.cpp source/collision_registry.cpp -o build/host/collision
build/host/collision build/host/collision-neutral.vlc
DEVKITPRO=${DEVKITPRO:-/opt/devkitpro} DEVKITARM=${DEVKITARM:-/opt/devkitpro/devkitARM} sh tests/run_auth_tests.sh
$CXX $CXXFLAGS tests/atlas_test.cpp source/atlas.cpp -o build/host/atlas
build/host/atlas
$CXX $CXXFLAGS tests/mod_texture_test.cpp source/mod_texture.cpp -lz -o build/host/mod_texture
build/host/mod_texture
$CXX $CXXFLAGS tests/mod_texture_atlas_test.cpp source/mod_texture.cpp source/mods.cpp source/atlas.cpp source/mod_material.cpp -lz -o build/host/mod_texture_atlas
PYTHONDONTWRITEBYTECODE=1 python3 tests/mod_texture_atlas_fixture.py build/host/mod_texture_atlas
$CXX $CXXFLAGS -DVOXELLINK_TRANSPORT_CRYPTO tests/mc_crypto779_test.cpp source/mc_crypto779.cpp -lcrypto -o build/host/crypto
python3 tests/mc_crypto779_oracle.py build/host/crypto
$CXX $CXXFLAGS -DVOXELLINK_TRANSPORT_CRYPTO tests/mc_protocol_test.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/mc_crypto779.cpp source/wire.cpp source/world.cpp -lz -lcrypto -pthread -o build/host/protocol_crypto
python3 tests/mc_fixture_779.py build/host/protocol_crypto --encrypted
python3 tests/mc_fixture_779.py build/host/protocol_crypto --encrypted --visual
$CXX $CXXFLAGS -DVOXELLINK_TRANSPORT_CRYPTO tests/online_transport779_test.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/mc_crypto779.cpp source/wire.cpp source/world.cpp -lz -lcrypto -pthread -o build/host/online_transport
build/host/online_transport
python3 tests/mc_fixture_779.py build/host/online_transport --encrypted --neutral-online
$CXX $CXXFLAGS -DVOXELLINK_TRANSPORT_CRYPTO tests/online_client_session_test.cpp source/client_session.cpp source/block_entity_visuals.cpp source/sign_editor_779.cpp source/connection_dial.cpp source/dns_srv.cpp source/native_extension_session.cpp source/mods_wire.cpp source/sound_events.cpp source/section_lighting.cpp source/app_endpoint.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/mc_crypto779.cpp source/wire.cpp source/world.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/vanilla_registry_names.cpp source/map_data_779.cpp source/recipe_book_779.cpp source/mods.cpp -lz -lcrypto -pthread -o build/host/online_client_session source/fabric_client_767.cpp source/native_gameplay_facts.cpp source/native_gameplay_fact_install.cpp source/resource_download.cpp source/fabric_session_767.cpp source/fabric_channels_767.cpp source/fabric_registry_sync_767.cpp source/legacy_recipe_wire_767.cpp -lcurl
python3 tests/mc_fixture_779.py build/host/online_client_session --encrypted --neutral-online
python3 tests/mc_fixture_779.py build/host/online_client_session --encrypted --neutral-online --protocol-778
python3 tests/mc_fixture_779.py build/host/online_client_session --encrypted --neutral-online --neutral-native-extension
$CXX $CXXFLAGS tests/textured_mesh_test.cpp source/world.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp source/section_lighting.cpp -o build/host/textured_mesh
build/host/textured_mesh

$CXX $CXXFLAGS tests/test_gameplay_wire.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/vanilla_registry_names.cpp source/map_data_779.cpp source/recipe_book_779.cpp source/version_mapping.cpp source/wire.cpp -o build/host/gameplay_wire source/legacy_recipe_wire_767.cpp source/mods.cpp
$CXX $CXXFLAGS tests/survival_wire779_test.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/vanilla_registry_names.cpp source/map_data_779.cpp source/recipe_book_779.cpp source/version_mapping.cpp source/wire.cpp -o build/host/survival_wire779 source/legacy_recipe_wire_767.cpp source/mods.cpp
build/host/survival_wire779
build/host/gameplay_wire
$CXX $CXXFLAGS tests/stream_bench_test.cpp source/stream_bench.cpp source/world.cpp -o build/host/stream_bench
build/host/stream_bench
$CXX $CXXFLAGS tests/compact_atlas_test.cpp source/world.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp source/fluid_surface.cpp source/section_lighting.cpp -o build/host/compact_atlas
build/host/compact_atlas
$CXX $CXXFLAGS tests/test_gameplay_controls.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_controls.cpp -o build/host/gameplay_controls
build/host/gameplay_controls
$CXX $CXXFLAGS tests/test_gameplay_ui.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_controls.cpp source/gameplay_ui.cpp -o build/host/gameplay_ui
build/host/gameplay_ui
$CXX $CXXFLAGS tests/auth_panel_test.cpp source/auth.cpp source/auth_https.cpp source/auth_panel.cpp -o build/host/auth_panel
build/host/auth_panel
$CXX $CXXFLAGS tests/protocol_updates_test.cpp source/wire.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/world.cpp -lz -pthread -o build/host/protocol_updates -lcrypto
build/host/protocol_updates
$CXX $CXXFLAGS tests/stream_fixture_test.cpp source/wire.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/client_session.cpp source/block_entity_visuals.cpp source/sign_editor_779.cpp source/connection_dial.cpp source/dns_srv.cpp source/native_extension_session.cpp source/mods_wire.cpp source/sound_events.cpp source/section_lighting.cpp source/app_endpoint.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/vanilla_registry_names.cpp source/map_data_779.cpp source/recipe_book_779.cpp source/world.cpp source/mods.cpp -lz -pthread -o build/host/stream_fixture -lcrypto source/fabric_client_767.cpp source/native_gameplay_facts.cpp source/native_gameplay_fact_install.cpp source/resource_download.cpp source/fabric_session_767.cpp source/fabric_channels_767.cpp source/fabric_registry_sync_767.cpp source/legacy_recipe_wire_767.cpp -lcurl
python3 tests/mc_fixture_779.py build/host/stream_fixture --stream --long
$CXX $CXXFLAGS tests/auth_microsoft_test.cpp source/auth.cpp source/auth_https.cpp source/auth_panel.cpp source/auth_microsoft.cpp source/auth_trust.cpp -o build/host/auth_microsoft_disabled
build/host/auth_microsoft_disabled
$CXX $CXXFLAGS -DVOXELLINK_MS_LOCAL_FIXTURE tests/auth_microsoft_test.cpp source/auth.cpp source/auth_https.cpp source/auth_panel.cpp source/auth_microsoft.cpp source/auth_trust.cpp $(pkg-config --cflags --libs libcurl) -o build/host/auth_microsoft_fixture
PYTHONDONTWRITEBYTECODE=1 python3 tests/run_auth_microsoft_fixture.py build/host/auth_microsoft_fixture
$CXX $CXXFLAGS tests/frame_metrics_test.cpp -o build/host/frame_metrics
build/host/frame_metrics
$CXX $CXXFLAGS tests/socket_connect_test.cpp source/connection_dial.cpp source/dns_srv.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/wire.cpp source/world.cpp -lz -pthread -o build/host/socket_connect -lcrypto
$CXX $CXXFLAGS tests/socket_immediate_ack_test.cpp source/wire.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/world.cpp -lz -pthread -o build/host/socket_immediate_ack -lcrypto
build/host/socket_immediate_ack
build/host/socket_connect
$CXX $CXXFLAGS tests/atlas_tex3ds_fixture.cpp source/world.cpp source/mesh.cpp source/mesh_jobs.cpp source/atlas.cpp source/textured_mesh.cpp -pthread source/section_lighting.cpp -o build/host/atlas_tex3ds_fixture
python3 tests/atlas_tex3ds_reference.py build/host/atlas_tex3ds_fixture
$CXX $CXXFLAGS tests/frame_trace_test.cpp -o build/host/frame_trace
build/host/frame_trace
$CXX $CXXFLAGS tests/bench_worlds_test.cpp source/bench_worlds.cpp source/world.cpp -o build/host/bench_worlds
build/host/bench_worlds
$CXX $CXXFLAGS tests/test_touch_keyboard.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_controls.cpp source/gameplay_ui.cpp -o build/host/touch_keyboard
$CXX $CXXFLAGS tests/extension_keyboard_test.cpp -o build/host/extension_keyboard
$CXX $CXXFLAGS tests/ui_text_test.cpp -o build/host/ui_text
$CXX $CXXFLAGS tests/recipe_guide_ui_test.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_controls.cpp source/gameplay_ui.cpp -o build/host/recipe_guide_ui
$CXX $CXXFLAGS tests/pickup_gesture_test.cpp -o build/host/pickup_gesture
$CXX $CXXFLAGS tests/creative_catalog_ui_test.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_ui.cpp source/gameplay_controls.cpp -o build/host/creative_catalog_ui
build/host/creative_catalog_ui
$CXX $CXXFLAGS tests/flight_gesture_test.cpp -o build/host/flight_gesture
$CXX $CXXFLAGS tests/inventory_touch_modes_test.cpp -o build/host/inventory_touch_modes
build/host/inventory_touch_modes
build/host/flight_gesture
build/host/pickup_gesture
$CXX $CXXFLAGS tests/chat_action_ui_test.cpp -o build/host/chat_action_ui
build/host/chat_action_ui
build/host/recipe_guide_ui
build/host/ui_text
build/host/extension_keyboard
build/host/touch_keyboard
$CXX $CXXFLAGS tests/test_demo_entities.cpp source/demo_entities.cpp -o build/host/demo_entities
build/host/demo_entities
$CXX $CXXFLAGS tests/auth_worker_test.cpp source/auth.cpp source/auth_https.cpp source/auth_panel.cpp source/auth_worker.cpp -pthread -o build/host/auth_worker
$CXX $CXXFLAGS tests/auth_lifecycle_ui_test.cpp source/auth.cpp source/auth_https.cpp source/auth_panel.cpp source/auth_worker.cpp -pthread -o build/host/auth_lifecycle_ui
build/host/auth_lifecycle_ui
build/host/auth_worker
$CXX $CXXFLAGS tests/compact_queue_test.cpp source/compact_queue.cpp source/world.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp source/fluid_surface.cpp -pthread source/section_lighting.cpp -o build/host/compact_queue
build/host/compact_queue
$CXX $CXXFLAGS tests/atlas_geometry_test.cpp source/world.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp source/fluid_surface.cpp source/section_lighting.cpp -o build/host/atlas_geometry
build/host/atlas_geometry
$CXX $CXXFLAGS tests/mesh_empty_test.cpp source/world.cpp source/mesh.cpp source/mesh_empty.cpp source/section_lighting.cpp -o build/host/mesh_empty
build/host/mesh_empty
$CXX $CXXFLAGS tests/terrain_client_test.cpp source/wire.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/client_session.cpp source/block_entity_visuals.cpp source/sign_editor_779.cpp source/connection_dial.cpp source/dns_srv.cpp source/native_extension_session.cpp source/mods_wire.cpp source/sound_events.cpp source/section_lighting.cpp source/app_endpoint.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/vanilla_registry_names.cpp source/map_data_779.cpp source/recipe_book_779.cpp source/world.cpp source/mods.cpp -lz -pthread -o build/host/terrain_client -lcrypto source/fabric_client_767.cpp source/native_gameplay_facts.cpp source/native_gameplay_fact_install.cpp source/resource_download.cpp source/fabric_session_767.cpp source/fabric_channels_767.cpp source/fabric_registry_sync_767.cpp source/legacy_recipe_wire_767.cpp -lcurl
python3 tests/mc_terrain_fixture.py --host-client build/host/terrain_client --radius 4 --duration 10

$CXX $CXXFLAGS tests/bedrock_adapter_test.cpp source/bedrock_adapter.cpp source/world.cpp source/mesh.cpp source/section_lighting.cpp -o build/host/bedrock_adapter
build/host/bedrock_adapter
$CXX $CXXFLAGS tests/bedrock_actors_test.cpp source/bedrock_actors.cpp source/gameplay.cpp source/lectern.cpp -o build/host/bedrock_actors
build/host/bedrock_actors
$CXX $CXXFLAGS tests/bedrock_subchunk_test.cpp source/bedrock_subchunk.cpp source/bedrock_adapter.cpp source/world.cpp source/mesh.cpp source/section_lighting.cpp -o build/host/bedrock_subchunk
build/host/bedrock_subchunk
$CXX $CXXFLAGS tests/bedrock_packets_test.cpp source/bedrock_packets.cpp source/bedrock_adapter.cpp source/world.cpp -lz -o build/host/bedrock_packets
build/host/bedrock_packets
$CXX $CXXFLAGS tests/bedrock_transport_test.cpp source/bedrock_transport.cpp source/bedrock_packets.cpp source/bedrock_adapter.cpp source/world.cpp -lz -o build/host/bedrock_transport
build/host/bedrock_transport
$CXX $CXXFLAGS tests/server_profiles_test.cpp source/server_profiles.cpp source/app_endpoint.cpp -o build/host/server_profiles
build/host/server_profiles build/host/profiles-test.vlp
$CXX $CXXFLAGS tests/server_profile_editor_test.cpp source/server_profile_editor.cpp source/server_profiles.cpp source/app_endpoint.cpp source/gameplay_ui.cpp source/gameplay_controls.cpp source/gameplay.cpp source/lectern.cpp -o build/host/server_profile_editor
build/host/server_profile_editor
$CXX $CXXFLAGS tests/lod_mesh_test.cpp source/world.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp source/fluid_surface.cpp source/bench_worlds.cpp source/section_lighting.cpp -o build/host/lod_mesh
build/host/lod_mesh
$CXX $CXXFLAGS tests/test_craft_rules.cpp source/craft_rules.cpp source/gameplay.cpp source/lectern.cpp -o build/host/craft_rules
build/host/craft_rules
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_craft_rules_generator.py
$CXX $CXXFLAGS tests/section_lighting_test.cpp source/world.cpp source/section_lighting.cpp -o build/host/section_lighting
build/host/section_lighting
$CXX $CXXFLAGS tests/lod_policy_test.cpp source/lod_policy.cpp -o build/host/lod_policy
build/host/lod_policy
$CXX $CXXFLAGS tests/lit_mesh_test.cpp source/world.cpp source/mesh.cpp source/section_lighting.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp source/fluid_surface.cpp -o build/host/lit_mesh
build/host/lit_mesh
$CXX $CXXFLAGS tests/test_grid_craft_rules.cpp source/grid_craft_rules.cpp source/gameplay.cpp source/lectern.cpp -o build/host/grid_craft_rules
build/host/grid_craft_rules
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_grid_craft_generator.py

$CXX $CXXFLAGS tests/biome_tints_test.cpp source/biome_tints.cpp source/mods.cpp source/section_lighting.cpp source/world.cpp -o build/host/biome_tints
build/host/biome_tints
$CXX $CXXFLAGS tests/biome_mesh_test.cpp source/world.cpp source/mesh.cpp source/section_lighting.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp source/fluid_surface.cpp source/biome_tints.cpp source/mods.cpp -o build/host/biome_mesh
build/host/biome_mesh
PYTHONDONTWRITEBYTECODE=1 python3 tests/biome_import_test.py
$CXX $CXXFLAGS tests/full_vanilla_neutral_test.cpp source/full_vanilla_materials.cpp source/world.cpp source/mesh.cpp source/section_lighting.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp source/fluid_surface.cpp -o build/host/full_vanilla_neutral
build/host/full_vanilla_neutral
$CXX $CXXFLAGS tests/test_item_icons.cpp source/item_icons.cpp source/mod_texture.cpp -lz -o build/host/item_icons
build/host/item_icons
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_item_icon_generator.py
$CXX $CXXFLAGS tests/fluid_surface_test.cpp source/fluid_surface.cpp -o build/host/fluid_surface
build/host/fluid_surface

$CXX $CXXFLAGS tests/official_light_oracle_test.cpp source/wire.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/section_lighting.cpp source/world.cpp -lz -pthread -o build/host/official_light_oracle -lcrypto
build/host/official_light_oracle
$CXX $CXXFLAGS tests/fractional_uv_test.cpp source/world.cpp source/mesh.cpp source/section_lighting.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp source/fluid_surface.cpp -o build/host/fractional_uv
build/host/fractional_uv
$CXX $CXXFLAGS tests/precise_geometry_test.cpp source/world.cpp source/mesh.cpp source/section_lighting.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp source/fluid_surface.cpp source/indexed_quads.cpp -o build/host/precise_geometry
build/host/precise_geometry
$CXX $CXXFLAGS tests/vft4_geometry_test.cpp source/full_vanilla_materials.cpp source/world.cpp source/mesh.cpp source/section_lighting.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp source/fluid_surface.cpp source/indexed_quads.cpp -o build/host/vft4_geometry
build/host/vft4_geometry
$CXX $CXXFLAGS tests/test_vanilla_collision.cpp source/vanilla_collision.cpp -o build/host/vanilla_collision
build/host/vanilla_collision
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_vanilla_collision_generator.py
$CXX $CXXFLAGS tests/block_emission_test.cpp source/block_emission.cpp source/world.cpp source/section_lighting.cpp -o build/host/block_emission
build/host/block_emission

$CXX $CXXFLAGS tests/test_entity_model.cpp source/entity_model.cpp source/demo_entities.cpp -o build/host/entity_model
build/host/entity_model
PYTHONDONTWRITEBYTECODE=1 python3 tests/model_rotation_projection_test.py
$CXX $CXXFLAGS tests/respawn_session_test.cpp source/client_session.cpp source/block_entity_visuals.cpp source/sign_editor_779.cpp source/connection_dial.cpp source/dns_srv.cpp source/native_extension_session.cpp source/mods_wire.cpp source/sound_events.cpp source/section_lighting.cpp source/app_endpoint.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/wire.cpp source/world.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/vanilla_registry_names.cpp source/map_data_779.cpp source/recipe_book_779.cpp source/mods.cpp -lz -pthread -o build/host/respawn_session -lcrypto source/fabric_client_767.cpp source/native_gameplay_facts.cpp source/native_gameplay_fact_install.cpp source/resource_download.cpp source/fabric_session_767.cpp source/fabric_channels_767.cpp source/fabric_registry_sync_767.cpp source/legacy_recipe_wire_767.cpp -lcurl
PYTHONDONTWRITEBYTECODE=1 python3 tests/respawn_session_fixture.py build/host/respawn_session
$CXX $CXXFLAGS tests/test_vanilla_mining.cpp source/vanilla_mining.cpp -o build/host/vanilla_mining
build/host/vanilla_mining
sh tests/run_gameplay_session.sh
$CXX $CXXFLAGS tests/block_entity_visuals_test.cpp source/block_entity_visuals.cpp -o build/host/block_entity_visuals
build/host/block_entity_visuals
$CXX $CXXFLAGS tests/local_visual_types_test.cpp source/local_visual_types.cpp source/mods.cpp -o build/host/local_visual_types
build/host/local_visual_types
$CXX $CXXFLAGS tests/fluid_mesh_test.cpp source/full_vanilla_materials.cpp source/world.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp source/fluid_surface.cpp source/section_lighting.cpp source/biome_tints.cpp source/mods.cpp -o build/host/fluid_mesh
build/host/fluid_mesh
$CXX $CXXFLAGS tests/resource_pack_local_test.cpp source/resource_pack_local.cpp -lcrypto -lz -o build/host/resource_pack_local
PYTHONDONTWRITEBYTECODE=1 python3 tests/resource_pack_local_fixture.py build/host/resource_pack_local
$CXX $CXXFLAGS tests/session_menu_test.cpp source/session_menu.cpp source/server_profiles.cpp source/app_endpoint.cpp source/gameplay_ui.cpp source/gameplay_controls.cpp source/gameplay.cpp source/lectern.cpp -o build/host/session_menu
build/host/session_menu
$CXX $CXXFLAGS tests/launcher_test.cpp source/launcher.cpp source/launcher_draw.cpp source/bitmap_font_catalog.cpp source/gui_sprite_catalog.cpp source/mod_texture.cpp source/map_visuals.cpp source/map_art_catalog.cpp source/session_menu.cpp source/local_settings.cpp source/server_profile_editor.cpp source/server_profiles.cpp source/app_endpoint.cpp source/gameplay_ui.cpp source/gameplay_controls.cpp source/gameplay.cpp source/lectern.cpp -lz -o build/host/launcher
build/host/launcher
$CXX $CXXFLAGS tests/instance_slots_test.cpp source/instance_slots.cpp -o build/host/instance_slots
instance_tmp=$(mktemp -d)
build/host/instance_slots "$instance_tmp/active"
rmdir "$instance_tmp"
$CXX $CXXFLAGS tests/sandbox_save_test.cpp source/sandbox_save.cpp source/world.cpp -lz -o build/host/sandbox_save
sandbox_tmp=$(mktemp -d)
build/host/sandbox_save "$sandbox_tmp/world"
rmdir "$sandbox_tmp"
$CXX $CXXFLAGS tests/resource_download_test.cpp source/resource_download.cpp -lcrypto -o build/host/resource_download
resource_tmp=$(mktemp -d)
build/host/resource_download "$resource_tmp/test"
rmdir "$resource_tmp"
$CXX $CXXFLAGS tests/touch_hud_test.cpp source/touch_hud.cpp -o build/host/touch_hud
build/host/touch_hud
$CXX $CXXFLAGS tests/banner_patterns_test.cpp source/banner_patterns.cpp source/block_entity_visuals.cpp -o build/host/banner_patterns
build/host/banner_patterns
$CXX $CXXFLAGS tests/banner_preview_test.cpp source/banner_preview.cpp source/item_icons.cpp source/mod_texture.cpp -lz -o build/host/banner_preview
build/host/banner_preview
$CXX $CXXFLAGS tests/neutral_audio_test.cpp source/neutral_audio.cpp -o build/host/neutral_audio
build/host/neutral_audio
$CXX $CXXFLAGS tests/local_effect_test.cpp source/neutral_audio.cpp -o build/host/local_effect
build/host/local_effect
PYTHONDONTWRITEBYTECODE=1 python3 tests/local_pack_overlay_test.py
$CXX $CXXFLAGS tests/end_dimension_session_test.cpp source/client_session.cpp source/block_entity_visuals.cpp source/sign_editor_779.cpp source/connection_dial.cpp source/dns_srv.cpp source/native_extension_session.cpp source/mods_wire.cpp source/sound_events.cpp source/section_lighting.cpp source/app_endpoint.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/wire.cpp source/world.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/vanilla_registry_names.cpp source/map_data_779.cpp source/recipe_book_779.cpp source/mods.cpp -lz -pthread -o build/host/end_dimension_session -lcrypto source/fabric_client_767.cpp source/native_gameplay_facts.cpp source/native_gameplay_fact_install.cpp source/resource_download.cpp source/fabric_session_767.cpp source/fabric_channels_767.cpp source/fabric_registry_sync_767.cpp source/legacy_recipe_wire_767.cpp -lcurl
PYTHONDONTWRITEBYTECODE=1 python3 tests/end_dimension_session_fixture.py build/host/end_dimension_session
$CXX $CXXFLAGS tests/local_texture_apply_test.cpp source/texture_override.cpp source/resource_catalog_override.cpp source/full_vanilla_materials.cpp source/world.cpp source/mesh.cpp source/section_lighting.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp source/fluid_surface.cpp -o build/host/local_texture_apply -lcrypto
PYTHONDONTWRITEBYTECODE=1 python3 tests/local_texture_apply_fixture.py build/host/local_texture_apply
$CXX $CXXFLAGS tests/local_settings_test.cpp source/local_settings.cpp source/session_menu.cpp source/server_profiles.cpp source/app_endpoint.cpp source/gameplay_ui.cpp source/gameplay_controls.cpp source/gameplay.cpp source/lectern.cpp -o build/host/local_settings
build/host/local_settings build/host/settings-test.vls
$CXX $CXXFLAGS tests/tool_mining779_test.cpp source/vanilla_mining.cpp source/gameplay_controls.cpp source/gameplay.cpp source/lectern.cpp -o build/host/tool_mining779
build/host/tool_mining779
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_table_craft_generator.py
$CXX $CXXFLAGS tests/sound_events_test.cpp source/sound_events.cpp source/wire.cpp -o build/host/sound_events
build/host/sound_events
$CXX $CXXFLAGS tests/sound_session_test.cpp source/client_session.cpp source/block_entity_visuals.cpp source/sign_editor_779.cpp source/connection_dial.cpp source/dns_srv.cpp source/native_extension_session.cpp source/mods_wire.cpp source/sound_events.cpp source/section_lighting.cpp source/app_endpoint.cpp source/mc_protocol.cpp source/version_mapping.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/wire.cpp source/world.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/vanilla_registry_names.cpp source/map_data_779.cpp source/recipe_book_779.cpp source/mods.cpp -lz -pthread -o build/host/sound_session -lcrypto source/fabric_client_767.cpp source/native_gameplay_facts.cpp source/native_gameplay_fact_install.cpp source/resource_download.cpp source/fabric_session_767.cpp source/fabric_channels_767.cpp source/fabric_registry_sync_767.cpp source/legacy_recipe_wire_767.cpp -lcurl
PYTHONDONTWRITEBYTECODE=1 python3 tests/sound_session_fixture.py build/host/sound_session
for suite in entity_path779_test equipment_component779_test; do
  $CXX $CXXFLAGS tests/$suite.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/vanilla_registry_names.cpp source/map_data_779.cpp source/recipe_book_779.cpp source/version_mapping.cpp source/wire.cpp source/legacy_recipe_wire_767.cpp source/mods.cpp -o build/host/$suite
  build/host/$suite
done
$CXX $CXXFLAGS tests/mining_gate779_test.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_controls.cpp -o build/host/mining_gate779
build/host/mining_gate779
$CXX $CXXFLAGS tests/resource_pack_stack_test.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/wire.cpp -lcrypto -lz -o build/host/resource_pack_stack
PYTHONDONTWRITEBYTECODE=1 python3 tests/resource_pack_stack_fixture.py build/host/resource_pack_stack
$CXX $CXXFLAGS tests/pack_review_protocol_test.cpp source/pack_review_menu.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/app_endpoint.cpp source/mc_protocol.cpp source/version_mapping.cpp source/wire.cpp source/world.cpp source/section_lighting.cpp -lz -lcrypto -pthread -o build/host/pack_review_protocol
PYTHONDONTWRITEBYTECODE=1 python3 tests/resource_pack_stack_fixture.py build/host/pack_review_protocol
$CXX $CXXFLAGS tests/pack_review_session_test.cpp source/client_session.cpp source/block_entity_visuals.cpp source/sign_editor_779.cpp source/connection_dial.cpp source/dns_srv.cpp source/native_extension_session.cpp source/mods_wire.cpp source/sound_events.cpp source/pack_review_menu.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/section_lighting.cpp source/app_endpoint.cpp source/mc_protocol.cpp source/version_mapping.cpp source/wire.cpp source/world.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/vanilla_registry_names.cpp source/map_data_779.cpp source/recipe_book_779.cpp source/mods.cpp -lz -lcrypto -pthread -o build/host/pack_review_session source/fabric_client_767.cpp source/native_gameplay_facts.cpp source/native_gameplay_fact_install.cpp source/resource_download.cpp source/fabric_session_767.cpp source/fabric_channels_767.cpp source/fabric_registry_sync_767.cpp source/legacy_recipe_wire_767.cpp -lcurl
PYTHONDONTWRITEBYTECODE=1 python3 tests/pack_review_session_fixture.py build/host/pack_review_session

$CXX $CXXFLAGS tests/controlled_chat_session_test.cpp source/client_session.cpp source/block_entity_visuals.cpp source/sign_editor_779.cpp source/connection_dial.cpp source/dns_srv.cpp source/native_extension_session.cpp source/mods_wire.cpp source/sound_events.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/section_lighting.cpp source/app_endpoint.cpp source/mc_protocol.cpp source/version_mapping.cpp source/wire.cpp source/world.cpp source/gameplay.cpp source/lectern.cpp source/gameplay_wire.cpp source/vanilla_registry_names.cpp source/map_data_779.cpp source/recipe_book_779.cpp source/mods.cpp -lz -lcrypto -pthread -o build/host/controlled_chat_session source/fabric_client_767.cpp source/native_gameplay_facts.cpp source/native_gameplay_fact_install.cpp source/resource_download.cpp source/fabric_session_767.cpp source/fabric_channels_767.cpp source/fabric_registry_sync_767.cpp source/legacy_recipe_wire_767.cpp -lcurl
PYTHONDONTWRITEBYTECODE=1 python3 tests/controlled_chat_session_fixture.py build/host/controlled_chat_session
$CXX $CXXFLAGS tests/auth_minecraft_test.cpp source/auth.cpp source/auth_minecraft.cpp source/auth_trust.cpp source/auth_panel.cpp source/auth_https.cpp -o build/host/auth_minecraft_disabled
build/host/auth_minecraft_disabled
$CXX $CXXFLAGS -DVOXELLINK_MC_LOCAL_FIXTURE -DVOXELLINK_AUTH_TRUST_OPENSSL tests/auth_minecraft_test.cpp source/auth.cpp source/auth_minecraft.cpp source/auth_trust.cpp source/auth_panel.cpp source/auth_https.cpp $(pkg-config --cflags --libs libcurl) -lcrypto -o build/host/auth_minecraft_fixture
PYTHONDONTWRITEBYTECODE=1 python3 tests/run_auth_minecraft_fixture.py build/host/auth_minecraft_fixture
$CXX $CXXFLAGS tests/auth_worker_join_test.cpp source/auth.cpp source/auth_panel.cpp source/auth_https.cpp source/auth_worker.cpp -pthread -o build/host/auth_worker_join
build/host/auth_worker_join
