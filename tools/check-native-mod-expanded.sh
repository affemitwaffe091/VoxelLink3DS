#!/usr/bin/env bash
# Reuse one host object build across exact mod geometry, actual fixture visuals,
# large archive metadata and optional original owner-local vanilla effect art.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $# != 5 ]];then echo 'usage: check-native-mod-expanded.sh <actual fixture1.0 dir> <actual fixture1.1 dir> <exact Fabric API jar> <owner-local client jar> <matching 779 registries.json>' >&2;exit 2;fi
O1=$1;O2=$2;API=$3;JAR=$4;REG=$5;OUT=${OUT:-build/host/native-mod-expanded-check};mkdir -p "$OUT/obj" "$OUT/neutral" "$OUT/effects"
read -r -a JSON_CFLAGS <<< "${JANSSON_CFLAGS:-$(pkg-config --cflags jansson)}"
read -r -a JSON_LIBS <<< "${JANSSON_LIBS:-$(pkg-config --libs jansson)}"
read -r -a ZIP_CFLAGS <<< "${MINIZIP_CFLAGS:-$(pkg-config --cflags minizip)}"
read -r -a ZIP_LIBS <<< "${MINIZIP_LIBS:-$(pkg-config --libs minizip)}"
flags=(-std=c++17 -O1 -Wall -Wextra -Iinclude -ffunction-sections -fdata-sections -fsanitize=undefined -fno-sanitize-recover=all)
objects=()
for source in native_mod_resource_archive resource_download modrinth_store native_mod_assets mod_material mods mod_texture atlas native_item_projection native_mod_visuals resource_pack_local effect_icon_catalog native_effect_icon_projection;do
 object="$OUT/obj/$source.o";"${CXX:-g++}" "${flags[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" -c "source/$source.cpp" -o "$object";objects+=("$object")
done
build(){ local name=$1;"${CXX:-g++}" "${flags[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" "tests/${name}_test.cpp" "${objects[@]}" -Wl,--gc-sections "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/$name";}
identity(){ python3 - "$1/identity.json" "$2" <<'PY'
import json,sys
x=next(x for x in json.load(open(sys.argv[1]))['artifacts'] if x['mod_id']==sys.argv[2]);print(x['size'],x['sha1'],x['sha512'])
PY
}
python3 tests/native_mod_assets_fixture.py "$OUT/neutral"
for test in native_mod_assets native_mod_rotation native_mod_advanced native_mod_precise;do build "$test";if [[ "$test" == native_mod_rotation ]];then "$OUT/$test" "$OUT/neutral/cardinal.jar";else "$OUT/$test" "$OUT/neutral";fi;done
read -r bytes sha1 sha512 < <(identity "$O1" voxel_fixture);build native_mod_visuals;echo 'Actual original fixture1.0:';"$OUT/native_mod_visuals" "$O1/voxel-fixture-1.0.0.jar" "$bytes" "$sha1" "$sha512"
read -r bytes sha1 sha512 < <(identity "$O2" voxel_fixture);build native_mod_visuals_next;echo 'Actual original fixture1.1:';"$OUT/native_mod_visuals_next" "$O2/voxel-fixture-1.1.0.jar" "$bytes" "$sha1" "$sha512"
read -r bytes sha1 sha512 < <(identity "$O1" fabric-api);build native_fabric_archive_metadata;"$OUT/native_fabric_archive_metadata" "$API" "$bytes" "$sha1" "$sha512"
python3 tests/native_mod_archive_fixture.py "$OUT/neutral";trap 'rm -f -- "$OUT/neutral/large.jar"' EXIT;build native_mod_archive;python3 -c 'import subprocess,resource,sys;subprocess.run([sys.argv[1]+"/native_mod_archive",sys.argv[1]+"/neutral"],check=True);print("child max RSS KiB",resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss)' "$OUT"
python3 tests/native_effect_icon_fixture.py "$JAR" "$REG" "$OUT/effects";build native_effect_icon;"$OUT/native_effect_icon" "$JAR" "$OUT/effects"
