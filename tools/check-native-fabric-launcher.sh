#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=${1:-build/host/native-fabric-launcher-check};mkdir -p "$OUT"
read -r -a JSON_CFLAGS <<< "${JANSSON_CFLAGS:-$(pkg-config --cflags jansson)}"
read -r -a JSON_LIBS <<< "${JANSSON_LIBS:-$(pkg-config --libs jansson)}"
read -r -a ZIP_CFLAGS <<< "${MINIZIP_CFLAGS:-$(pkg-config --cflags minizip)}"
read -r -a ZIP_LIBS <<< "${MINIZIP_LIBS:-$(pkg-config --libs minizip)}"
flags=(-std=c++17 -O1 -Wall -Wextra -Wpedantic -Werror -Iinclude -ffunction-sections -fdata-sections)
for t in native_fabric_profile native_compatibility_identity native_module_registry; do
  "${CXX:-g++}" "${flags[@]}" tests/${t}_test.cpp -o "$OUT/$t";"$OUT/$t"
done
"${CXX:-g++}" "${flags[@]}" "${JSON_CFLAGS[@]}" tests/native_fabric_catalog_test.cpp source/launcher_versions.cpp "${JSON_LIBS[@]}" -lcrypto -o "$OUT/loaders"
if [[ -n ${VOXELLINK_FABRIC_META_JSON:-} ]]; then "$OUT/loaders" "$VOXELLINK_FABRIC_META_JSON";else "$OUT/loaders";fi
"${CXX:-g++}" "${flags[@]}" "${JSON_CFLAGS[@]}" tests/native_fabric_api_catalog_test.cpp source/modrinth_store.cpp "${JSON_LIBS[@]}" -Wl,--gc-sections -o "$OUT/api"
if [[ -n ${VOXELLINK_FABRIC_API_JSON:-} ]]; then "$OUT/api" "$VOXELLINK_FABRIC_API_JSON";else "$OUT/api";fi
mkdir -p "$OUT/packages"
python3 - "$OUT/packages" <<'PY'
import json,pathlib,sys,zipfile
root=pathlib.Path(sys.argv[1])
for mod,version,requirements in [('fabric-api','0.2',{'minecraft':'1.21.1'}),('sample_mod','1.0',{'fabricloader':'>=0.15','fabric-api':'0.2'})]:
 with zipfile.ZipFile(root/(mod+'.jar'),'w') as z:
  z.writestr('fabric.mod.json',json.dumps({'schemaVersion':1,'id':mod,'version':version,'depends':requirements}))
PY
"${CXX:-g++}" "${flags[@]}" "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/native_fabric_audit_test.cpp source/native_fabric_audit.cpp source/native_mod_resource_archive.cpp source/resource_download.cpp source/mod_library.cpp source/resource_pack_format.cpp source/store_receipt.cpp source/modrinth_store.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -Wl,--gc-sections -lcrypto -lz -o "$OUT/audit"
"$OUT/audit" "$OUT/packages"
"${CXX:-g++}" "${flags[@]}" tests/server_model_owner_session_test.cpp -Wl,--gc-sections -o "$OUT/model_owner";"$OUT/model_owner"
"${CXX:-g++}" "${flags[@]}" tests/launcher_task_gate_test.cpp -o "$OUT/task_gate";"$OUT/task_gate"
F=$(mktemp -d "$OUT/facts.XXXXXX")
"${CXX:-g++}" "${flags[@]}" tests/native_fact_install_test.cpp source/native_fact_install.cpp source/native_gameplay_fact_install.cpp source/native_gameplay_facts.cpp source/resource_download.cpp source/mods.cpp -Wl,--gc-sections -lcrypto -o "$OUT/facts"
"$OUT/facts" "$F"
# Optional actual authorized original 1.0 reference; never fetch archives.
if [[ -n ${VOXELLINK_FABRIC_REFERENCE_ROOT:-} && -n ${VOXELLINK_FABRIC_REFERENCE_API:-} ]]; then
  BASE=$VOXELLINK_FABRIC_REFERENCE_ROOT;API=$VOXELLINK_FABRIC_REFERENCE_API
  SOURCE=333e9701686c6da651c8182adbabc455ea08b54476dcd7cd74640085d596d526
  RECEIPT=02262bca886a98b79e67bbdca2800f686963566ba8f65bece56b04b2f35e33a1
  [[ $(sha256sum "$BASE/runtime-facts.json"|cut -d' ' -f1) == "$SOURCE" ]]
  M=$(mktemp -d "$OUT/reference.XXXXXX");mkdir "$M/packages"
  ln "$API" "$M/packages/fabric-api.jar";ln "$BASE/voxel-fixture-1.0.0.jar" "$M/packages/voxel-fixture.jar"
  trap 'rm -f -- "$M/packages/fabric-api.jar" "$M/packages/voxel-fixture.jar"' EXIT
  "${CXX:-g++}" "${flags[@]}" -DVOXELLINK_PRIVATE_FABRIC_FIXTURE "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/native_fact_reference_test.cpp source/native_fact_install.cpp source/native_gameplay_fact_install.cpp source/native_gameplay_facts.cpp source/native_fabric_audit.cpp source/native_fabric_preparation.cpp source/native_fixture_module.cpp source/native_mod_resource_archive.cpp source/resource_download.cpp source/mod_library.cpp source/resource_pack_format.cpp source/store_receipt.cpp source/modrinth_store.cpp source/mods.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -Wl,--gc-sections -lcrypto -lz -o "$M/test"
  "$M/test" "$BASE/native-facts-v4.nfg.vnf" "$RECEIPT" "$BASE/native-facts-v4.nfg" "$M/packages" "$M/managed" "$SOURCE"
  if [[ -n ${VOXELLINK_OWNER_V17_ROOT:-} ]]; then
    VFT=8191561e6d9c925bd55e44f215be3d59c7ec49f9bd3d3b0dc0bd92444108587f
    [[ $(sha256sum "$VOXELLINK_OWNER_V17_ROOT/full-vanilla-native.vft"|cut -d' ' -f1) == "$VFT" ]]
    "${CXX:-g++}" "${flags[@]}" -DVOXELLINK_PRIVATE_FABRIC_FIXTURE "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/native_fabric_visual_preparation_test.cpp source/native_fabric_visual_preparation.cpp source/native_fabric_preparation.cpp source/native_fact_install.cpp source/native_gameplay_fact_install.cpp source/native_gameplay_facts.cpp source/native_fabric_audit.cpp source/native_fixture_module.cpp source/native_mod_resource_archive.cpp source/resource_download.cpp source/mod_library.cpp source/resource_pack_format.cpp source/store_receipt.cpp source/modrinth_store.cpp source/mods.cpp source/native_mod_material_bridge.cpp source/native_mod_visuals.cpp source/native_mod_assets.cpp source/native_item_projection.cpp source/native_mod_terrain_materials.cpp source/full_vanilla_materials.cpp source/mod_material.cpp source/mod_texture.cpp source/atlas.cpp source/item_icons.cpp source/texture_override.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -Wl,--gc-sections -lcrypto -lz -o "$M/visual"
    "$M/visual" "$M/packages" "$M/managed" "$VOXELLINK_OWNER_V17_ROOT" "$VFT"
  fi
fi
echo "PASS Fabric launcher identity, lifecycle, metadata and inert local audit"
