#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/host
export PYTHONDONTWRITEBYTECODE=1
CXX=${CXX:-g++}
CXXFLAGS='-std=c++17 -O2 -g -Wall -Wextra -Wpedantic -Werror -fsanitize=undefined -fno-sanitize-recover=all -Iinclude'
GEO='source/indexed_quads.cpp source/compact_atlas.cpp source/fluid_surface.cpp source/world.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp'
$CXX $CXXFLAGS tests/aligned_short_test.cpp $GEO source/bench_worlds.cpp source/mesh_empty.cpp -o build/host/aligned_short
build/host/aligned_short
$CXX $CXXFLAGS tests/section_connectivity_test.cpp source/world.cpp source/section_connectivity.cpp -o build/host/section_connectivity
build/host/section_connectivity
$CXX $CXXFLAGS tests/section_connectivity_route.cpp source/world.cpp source/section_connectivity.cpp source/bench_worlds.cpp -o build/host/section_connectivity_route
for r in 4 6 8;do build/host/section_connectivity_route "$r";done
$CXX $CXXFLAGS tests/test_entity_model.cpp source/entity_model.cpp source/demo_entities.cpp source/gameplay.cpp -o build/host/entity_model
build/host/entity_model
$CXX $CXXFLAGS tests/trace_binary_test.cpp -lz -o build/host/trace_binary
build/host/trace_binary build/host/trace.bin
cat > build/host/trace-summary.csv <<'CSV'
run_ms,mode,core_tag,count,dropped,total_us,p50_us,p95_us,p99_us,max_us,worst1_low_fps,over33
42,test,3,4,0,100000,20000,40000,40000,40000,25.000,1
43,empty,3,0,0,0,0,0,0,0,0.000,0
CSV
python3 tools/verify-trace-binary.py build/host/trace-summary.csv build/host/trace.bin
$CXX $CXXFLAGS tests/vanilla_status_only.cpp source/mc_protocol.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/wire.cpp source/mc_crypto779.cpp -lz -lcrypto -o build/host/vanilla_status_only
python3 tests/run_vanilla_status_fixture.py build/host/vanilla_status_only
sh tests/run_gameplay_session.sh
