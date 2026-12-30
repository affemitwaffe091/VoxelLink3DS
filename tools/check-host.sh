#!/bin/sh
# Portable original code integration; outputs confined to build/host.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/host
CXX=${CXX:-g++}
CXXFLAGS='-std=c++17 -O1 -g -Wall -Wextra -Wpedantic -Werror -fsanitize=undefined -fno-sanitize-recover=all -Iinclude'
$CXX $CXXFLAGS tests/wire_test.cpp source/wire.cpp -o build/host/wire
build/host/wire
$CXX $CXXFLAGS tests/world_mesh_test.cpp source/world.cpp source/mesh.cpp -o build/host/world_mesh
build/host/world_mesh
$CXX $CXXFLAGS tests/local_integration_test.cpp source/world.cpp source/mesh.cpp source/gameplay.cpp -o build/host/local_integration
build/host/local_integration
$CXX $CXXFLAGS tests/app_endpoint_test.cpp source/app_endpoint.cpp -o build/host/endpoint
build/host/endpoint
$CXX $CXXFLAGS tests/test_gameplay.cpp source/gameplay.cpp -o build/host/gameplay
build/host/gameplay
$CXX $CXXFLAGS tests/mesh_jobs_test.cpp source/world.cpp source/mesh.cpp source/mesh_jobs.cpp -pthread -o build/host/mesh_jobs
build/host/mesh_jobs
$CXX $CXXFLAGS tests/mods_test.cpp source/mods.cpp -o build/host/mods
build/host/mods
$CXX $CXXFLAGS tests/mods_wire_test.cpp source/mods.cpp source/mods_wire.cpp source/wire.cpp -o build/host/mods_wire
build/host/mods_wire
PYTHONDONTWRITEBYTECODE=1 python3 tests/mods_import_test.py build/host/mods
$CXX $CXXFLAGS tests/mc_protocol_test.cpp source/mc_protocol.cpp source/wire.cpp -lz -pthread -o build/host/protocol
python3 tests/mc_fixture_779.py build/host/protocol
python3 tests/mc_fixture_779.py build/host/protocol --visual
$CXX $CXXFLAGS tests/controlled_client_test.cpp source/client_session.cpp source/app_endpoint.cpp source/mc_protocol.cpp source/wire.cpp source/world.cpp source/mesh.cpp source/gameplay.cpp source/gameplay_wire.cpp source/mods.cpp -lz -pthread -o build/host/controlled_client
python3 tests/mc_fixture_779.py build/host/controlled_client
python3 tests/mc_fixture_779.py build/host/controlled_client --visual
$CXX $CXXFLAGS tests/visibility_test.cpp source/world.cpp source/visibility.cpp -o build/host/visibility
build/host/visibility
python3 tools/generate_collision_table.py --blocks tests/fixtures/collision-neutral-blocks.json --shapes tests/fixtures/collision-neutral-shapes.json --protocol 779 --version neutral-fixture-not-vanilla --source-note 'Original synthetic fixture only; no Minecraft assets' --output build/host/collision-neutral.vlc
$CXX $CXXFLAGS tests/test_collision_registry.cpp source/gameplay.cpp source/collision_registry.cpp -o build/host/collision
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
$CXX $CXXFLAGS -DVOXELLINK_TRANSPORT_CRYPTO tests/mc_protocol_test.cpp source/mc_protocol.cpp source/mc_crypto779.cpp source/wire.cpp -lz -lcrypto -pthread -o build/host/protocol_crypto
python3 tests/mc_fixture_779.py build/host/protocol_crypto --encrypted
python3 tests/mc_fixture_779.py build/host/protocol_crypto --encrypted --visual
$CXX $CXXFLAGS tests/textured_mesh_test.cpp source/world.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp -o build/host/textured_mesh
build/host/textured_mesh

$CXX $CXXFLAGS tests/test_gameplay_wire.cpp source/gameplay.cpp source/gameplay_wire.cpp source/wire.cpp -o build/host/gameplay_wire
build/host/gameplay_wire
$CXX $CXXFLAGS tests/stream_bench_test.cpp source/stream_bench.cpp source/world.cpp -o build/host/stream_bench
build/host/stream_bench
$CXX $CXXFLAGS tests/compact_atlas_test.cpp source/world.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp -o build/host/compact_atlas
build/host/compact_atlas
$CXX $CXXFLAGS tests/test_gameplay_controls.cpp source/gameplay.cpp source/gameplay_controls.cpp -o build/host/gameplay_controls
build/host/gameplay_controls
$CXX $CXXFLAGS tests/test_gameplay_ui.cpp source/gameplay.cpp source/gameplay_controls.cpp source/gameplay_ui.cpp -o build/host/gameplay_ui
build/host/gameplay_ui
$CXX $CXXFLAGS tests/auth_panel_test.cpp source/auth.cpp source/auth_https.cpp source/auth_panel.cpp -o build/host/auth_panel
build/host/auth_panel
$CXX $CXXFLAGS tests/protocol_updates_test.cpp source/wire.cpp source/mc_protocol.cpp -lz -pthread -o build/host/protocol_updates
build/host/protocol_updates
$CXX $CXXFLAGS tests/stream_fixture_test.cpp source/wire.cpp source/mc_protocol.cpp source/client_session.cpp source/app_endpoint.cpp source/gameplay.cpp source/gameplay_wire.cpp source/world.cpp source/mods.cpp -lz -pthread -o build/host/stream_fixture
python3 tests/mc_fixture_779.py build/host/stream_fixture --stream --long
$CXX $CXXFLAGS tests/auth_microsoft_test.cpp source/auth.cpp source/auth_https.cpp source/auth_panel.cpp source/auth_microsoft.cpp source/auth_trust.cpp -o build/host/auth_microsoft_disabled
build/host/auth_microsoft_disabled
$CXX $CXXFLAGS -DVOXELLINK_MS_LOCAL_FIXTURE tests/auth_microsoft_test.cpp source/auth.cpp source/auth_https.cpp source/auth_panel.cpp source/auth_microsoft.cpp source/auth_trust.cpp $(pkg-config --cflags --libs libcurl) -o build/host/auth_microsoft_fixture
PYTHONDONTWRITEBYTECODE=1 python3 tests/run_auth_microsoft_fixture.py build/host/auth_microsoft_fixture
$CXX $CXXFLAGS tests/frame_metrics_test.cpp -o build/host/frame_metrics
build/host/frame_metrics
$CXX $CXXFLAGS tests/socket_connect_test.cpp source/mc_protocol.cpp source/wire.cpp -lz -pthread -o build/host/socket_connect
build/host/socket_connect
$CXX $CXXFLAGS tests/atlas_tex3ds_fixture.cpp source/world.cpp source/mesh.cpp source/mesh_jobs.cpp source/atlas.cpp source/textured_mesh.cpp -pthread -o build/host/atlas_tex3ds_fixture
python3 tests/atlas_tex3ds_reference.py build/host/atlas_tex3ds_fixture
$CXX $CXXFLAGS tests/frame_trace_test.cpp -o build/host/frame_trace
build/host/frame_trace
$CXX $CXXFLAGS tests/bench_worlds_test.cpp source/bench_worlds.cpp source/world.cpp -o build/host/bench_worlds
build/host/bench_worlds
$CXX $CXXFLAGS tests/test_touch_keyboard.cpp source/gameplay.cpp source/gameplay_controls.cpp source/gameplay_ui.cpp -o build/host/touch_keyboard
build/host/touch_keyboard
$CXX $CXXFLAGS tests/test_demo_entities.cpp source/demo_entities.cpp -o build/host/demo_entities
build/host/demo_entities
$CXX $CXXFLAGS tests/auth_worker_test.cpp source/auth.cpp source/auth_https.cpp source/auth_panel.cpp source/auth_worker.cpp -pthread -o build/host/auth_worker
build/host/auth_worker
$CXX $CXXFLAGS tests/compact_queue_test.cpp source/compact_queue.cpp source/world.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp -pthread -o build/host/compact_queue
build/host/compact_queue
$CXX $CXXFLAGS tests/atlas_geometry_test.cpp source/world.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp source/compact_atlas.cpp -o build/host/atlas_geometry
build/host/atlas_geometry
$CXX $CXXFLAGS tests/mesh_empty_test.cpp source/world.cpp source/mesh.cpp source/mesh_empty.cpp -o build/host/mesh_empty
build/host/mesh_empty
$CXX $CXXFLAGS tests/terrain_client_test.cpp source/wire.cpp source/mc_protocol.cpp source/client_session.cpp source/app_endpoint.cpp source/gameplay.cpp source/gameplay_wire.cpp source/world.cpp source/mods.cpp -lz -pthread -o build/host/terrain_client
python3 tests/mc_terrain_fixture.py --host-client build/host/terrain_client --radius 4 --duration 10

$CXX $CXXFLAGS tests/bedrock_adapter_test.cpp source/bedrock_adapter.cpp source/world.cpp source/mesh.cpp -o build/host/bedrock_adapter
build/host/bedrock_adapter
$CXX $CXXFLAGS tests/bedrock_actors_test.cpp source/bedrock_actors.cpp source/gameplay.cpp -o build/host/bedrock_actors
build/host/bedrock_actors
