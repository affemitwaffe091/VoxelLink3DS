#!/usr/bin/env bash
# Neutral data-only local fixtures; no Java code executed and no credentials.
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=${1:-build/host/native-mod-data-check}
mkdir -p "$OUT/obj" "$OUT/fixture"
python3 tests/native_mod_assets_fixture.py "$OUT/fixture"
CXX=${CXX:-g++}
# Explicit overrides support a cross-development host with provisioned headers.
read -r -a JSON_CFLAGS <<< "${JANSSON_CFLAGS:-$(pkg-config --cflags jansson)}"
read -r -a JSON_LIBS <<< "${JANSSON_LIBS:-$(pkg-config --libs jansson)}"
read -r -a ZIP_CFLAGS <<< "${MINIZIP_CFLAGS:-$(pkg-config --cflags minizip)}"
read -r -a ZIP_LIBS <<< "${MINIZIP_LIBS:-$(pkg-config --libs minizip)}"
FLAGS=(-std=c++17 -O2 -Wall -Wextra -Iinclude -fsanitize=undefined -fno-sanitize-recover=all)
objects=()
for source in native_mod_resource_archive resource_download native_mod_assets mod_material mods mod_texture atlas;do
  object="$OUT/obj/$source.o"
  "$CXX" "${FLAGS[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" -c "source/$source.cpp" -o "$object"
  objects+=("$object")
done
for test in native_mod_assets native_mod_rotation native_mod_advanced native_mod_precise;do
  "$CXX" "${FLAGS[@]}" "tests/${test}_test.cpp" "${objects[@]}" "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/$test"
  if [[ "$test" == native_mod_rotation ]];then "$OUT/$test" "$OUT/fixture/cardinal.jar";else "$OUT/$test" "$OUT/fixture";fi
done
