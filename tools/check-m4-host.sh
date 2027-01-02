#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/host
export PYTHONDONTWRITEBYTECODE=1
CXX=${CXX:-g++}
CXXFLAGS='-std=c++17 -O2 -g -Wall -Wextra -Wpedantic -Werror -fsanitize=undefined -fno-sanitize-recover=all -Iinclude'
GEO='source/indexed_quads.cpp source/compact_atlas.cpp source/fluid_surface.cpp source/world.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp'
$CXX $CXXFLAGS tests/paired_color_test.cpp $GEO -o build/host/paired_color
build/host/paired_color
$CXX $CXXFLAGS tests/paired_position_test.cpp $GEO -o build/host/paired_position
build/host/paired_position
$CXX $CXXFLAGS tests/indexed_quads_test.cpp $GEO source/bench_worlds.cpp source/mesh_empty.cpp -o build/host/indexed_quads
build/host/indexed_quads
$CXX $CXXFLAGS tests/world_palette_m4.cpp source/world.cpp -o build/host/world_palette_m4
build/host/world_palette_m4
$CXX $CXXFLAGS tests/auth_readiness_test.cpp source/auth_readiness.cpp source/auth_trust.cpp source/auth_https.cpp source/auth_panel.cpp source/auth.cpp -o build/host/auth_readiness
build/host/auth_readiness
sh tests/run_gameplay_session.sh
$CXX $CXXFLAGS tests/visual_probe_test.cpp $GEO source/bench_worlds.cpp source/mesh_empty.cpp -o build/host/visual_probe
build/host/visual_probe
$CXX $CXXFLAGS tests/test_touch_keyboard.cpp source/gameplay.cpp source/gameplay_controls.cpp source/gameplay_ui.cpp -o build/host/touch_keyboard
build/host/touch_keyboard
$CXX $CXXFLAGS tests/protocol_updates_test.cpp source/wire.cpp source/mc_protocol.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp -lz -pthread -o build/host/protocol_updates -lcrypto
build/host/protocol_updates
$CXX $CXXFLAGS tests/qa_csv_buffer_test.cpp -o build/host/qa_csv_buffer
build/host/qa_csv_buffer
