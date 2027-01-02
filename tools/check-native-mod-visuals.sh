#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $# != 4 ]];then echo 'usage: check-native-mod-visuals.sh <verified fixture jar> <bytes> <sha1> <sha512>' >&2;exit 2;fi
OUT=${OUT:-build/host/native-mod-visuals-check};mkdir -p "$OUT"
read -r -a JSON_CFLAGS <<< "${JANSSON_CFLAGS:-$(pkg-config --cflags jansson)}"
read -r -a JSON_LIBS <<< "${JANSSON_LIBS:-$(pkg-config --libs jansson)}"
read -r -a ZIP_CFLAGS <<< "${MINIZIP_CFLAGS:-$(pkg-config --cflags minizip)}"
read -r -a ZIP_LIBS <<< "${MINIZIP_LIBS:-$(pkg-config --libs minizip)}"
flags=(-std=c++17 -O1 -Wall -Wextra -Iinclude -ffunction-sections -fdata-sections -fsanitize=undefined -fno-sanitize-recover=all)
"${CXX:-g++}" "${flags[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/native_mod_visuals_test.cpp source/native_mod_visuals.cpp source/native_mod_assets.cpp source/native_mod_resource_archive.cpp source/resource_download.cpp source/native_item_projection.cpp source/mod_material.cpp source/mods.cpp source/mod_texture.cpp source/atlas.cpp -Wl,--gc-sections "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/test"
echo "Actual original verified fixture:"
"$OUT/test" "$@"

# Original fixture copied into a separate neutral resource-selection regression,
# never installed as an authenticated server profile.
subset="$OUT/neutral-unused-members.jar"
if [[ -e "$subset" ]];then echo 'Use a fresh OUT for the neutral fixture' >&2;exit 1;fi
read -r bytes sha1 sha512 < <(python3 tests/native_mod_visuals_subset_fixture.py "$1" "$subset")
echo "Neutral unrelated-member selection regression:"
"$OUT/test" "$subset" "$bytes" "$sha1" "$sha512"
