#!/usr/bin/env bash
# Run only against an integrated source tree with the real LodestoneTarget
# gameplay component and a privately generated, verified matching icon root.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $# != 2 ]];then echo 'usage: check-lodestone-icons.sh <authorized-client.jar> <verified-native-asset-root>' >&2;exit 2;fi
python3 tests/lodestone_model_witness.py "$1"
OUT=build/host/lodestone-icons-integrated;mkdir -p "$OUT"
"${CXX:-g++}" -std=c++17 -O1 -Wall -Wextra -Iinclude -ffunction-sections -fdata-sections tests/lodestone_icon_test.cpp source/item_icons.cpp source/mod_texture.cpp source/gameplay.cpp source/recipe_book_779.cpp source/lectern.cpp -Wl,--gc-sections -lz -o "$OUT/test"
"$OUT/test" "$2"
