#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/host
export PYTHONDONTWRITEBYTECODE=1
CXX=${CXX:-g++}
CXXFLAGS='-std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -fsanitize=undefined -fno-sanitize-recover=all -Iinclude'
$CXX $CXXFLAGS tests/adaptive_workload_test.cpp -o build/host/adaptive_workload
build/host/adaptive_workload
$CXX $CXXFLAGS tests/qa_bundle_test.cpp -lz -o build/host/qa_bundle
build/host/qa_bundle build/host/m6-qa.bundle
python3 tools/unpack-qa-bundle.py build/host/m6-qa.bundle build/host/m6-qa
python3 tools/verify-trace-binary.py build/host/m6-qa-summary.csv build/host/m6-qa-trace.bin
$CXX $CXXFLAGS tests/mesh_work_priority_test.cpp source/mesh_work_priority.cpp source/visibility.cpp source/world.cpp -o build/host/mesh_work_priority
build/host/mesh_work_priority
$CXX $CXXFLAGS tests/mesh_admission_plan_test.cpp source/mesh_admission_plan.cpp source/mesh_work_priority.cpp source/visibility.cpp source/world.cpp -o build/host/mesh_admission_plan
build/host/mesh_admission_plan
$CXX $CXXFLAGS tests/mesh_dirty_batch_test.cpp source/mesh_dirty_batch.cpp source/world.cpp -o build/host/mesh_dirty_batch
build/host/mesh_dirty_batch
$CXX $CXXFLAGS tests/test_stack_limits.cpp source/stack_limits.cpp -o build/host/stack_limits
build/host/stack_limits
$CXX $CXXFLAGS tests/busy_game_ticks_test.cpp source/gameplay.cpp -o build/host/busy_game_ticks
build/host/busy_game_ticks
python3 - <<'PY'
from pathlib import Path
b=bytearray(Path('build/host/m6-qa.bundle').read_bytes());b[-1]^=1;Path('build/host/m6-qa-corrupt.bundle').write_bytes(b)
PY
if python3 tools/unpack-qa-bundle.py build/host/m6-qa-corrupt.bundle build/host/m6-qa-corrupt >/dev/null 2>&1;then echo 'bad QA CRC accepted';exit 1;fi
$CXX $CXXFLAGS tests/mesh_pass_bounds_test.cpp source/mesh_pass_bounds.cpp source/visibility.cpp source/world.cpp source/bench_worlds.cpp source/compact_atlas.cpp source/fluid_surface.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp -o build/host/mesh_pass_bounds
build/host/mesh_pass_bounds
