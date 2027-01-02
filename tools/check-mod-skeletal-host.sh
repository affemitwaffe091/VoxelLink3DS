#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
CXX=${CXX:-g++}
OUT=build/host/mod-skeletal
mkdir -p "$OUT"
read -r -a JSON_CFLAGS <<< "${JANSSON_CFLAGS:-$(pkg-config --cflags jansson 2>/dev/null || true)}"
read -r -a JSON_LIBS <<< "${JANSSON_LIBS:-$(pkg-config --libs jansson 2>/dev/null || printf '%s' -ljansson)}"
FLAGS=(-std=c++17 -O1 -Wall -Wextra -Werror -Iinclude "${JSON_CFLAGS[@]}")
COMMON=(source/mod_skeletal_model.cpp source/mod_numeric_animation.cpp source/atlas.cpp)
"$CXX" "${FLAGS[@]}" tests/mod_numeric_animation_test.cpp source/mod_numeric_animation.cpp -o "$OUT/numeric"
"$OUT/numeric"
"$CXX" "${FLAGS[@]}" tests/mod_skeletal_model_test.cpp "${COMMON[@]}" source/dynamic_textured_batch.cpp "${JSON_LIBS[@]}" -o "$OUT/model"
"$OUT/model"
"$CXX" "${FLAGS[@]}" tests/mod_skeletal_cache_test.cpp "${COMMON[@]}" source/mod_skeletal_cache.cpp source/mod_skeletal_worker.cpp source/mod_actor_presentation.cpp source/section_lighting.cpp source/world.cpp source/mod_texture.cpp "${JSON_LIBS[@]}" -lz -o "$OUT/cache"
"$OUT/cache"
