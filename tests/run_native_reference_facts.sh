#!/bin/sh
# Actual authorized local Fabric reference witness. Host-only; no account or
# external multiplayer needed, and no proprietary runtime files are copied.
set -eu
cd "$(dirname "$0")/.."
[ "$#" = 2 ] || [ "$#" = 5 ] || { echo "usage: $0 /absolute/v1-facts.nfg /absolute/v1-runtime.json [/absolute/v1.1-facts.nfg /absolute/v1.1-runtime.json /absolute/v1.1-recipes.bin]" >&2; exit 2; }
facts=$1
report=$2
out=${OUT:-build/host/native-reference}
mkdir -p "$out"
python3 - "$report" "$out/reference-tags.txt" <<'PY'
import hashlib,json,sys
source,target=sys.argv[1:]
raw=open(source,"rb").read()
assert hashlib.sha256(raw).hexdigest()=="333e9701686c6da651c8182adbabc455ea08b54476dcd7cd74640085d596d526"
runtime=json.loads(raw)
h=hashlib.sha256(b'VL-FABRIC-BLOCKSTATES-1\0')
def vi(v):
    while v>127:
        h.update(bytes([(v&127)|128]));v>>=7
    h.update(bytes([v]))
def st(v):
    b=v.encode("ascii");vi(len(b));h.update(b)
blocks=sorted(runtime["blocks"],key=lambda x:x["name"]);vi(len(blocks))
for block in blocks:
    st(block["name"]);states=block["states"];vi(next(i for i,s in enumerate(states) if s["raw"]==block["default_raw"]));vi(len(states))
    props=[p["name"] for p in block["properties"]]
    for state in states:
        pairs=sorted(zip(props,state["values"]));vi(len(pairs))
        for key,value in pairs: st(key);st(value)
assert h.hexdigest()=="0abdf82a435f240266851080bd73bc58bd1deab4ab79e8a737e03ea3626ec2fe"
data=runtime["tags"]
with open(target,"w") as out:
    for registry, rows in sorted(data.items()):
        for tag, members in sorted(rows.items()):
            assert len(members)==len(set(members))
            print(registry,tag,len(members),*members,file=out)
PY
cxx=${CXX:-g++}
flags='-std=c++17 -Wall -Wextra -Werror -O0 -g -fsanitize=undefined -fno-sanitize-recover=all -Iinclude'
for f in native_gameplay_facts native_fact_digest native_gameplay_fact_install native_gameplay_binding native_static_content native_block_observation native_entity_gameplay legacy_recipe_wire_767 mods gameplay gameplay_controls world resource_download; do
    "$cxx" $flags -c "source/$f.cpp" -o "$out/$f.o"
done
objects=
for f in native_gameplay_facts native_fact_digest native_gameplay_fact_install native_gameplay_binding native_static_content native_block_observation native_entity_gameplay legacy_recipe_wire_767 mods gameplay gameplay_controls world resource_download; do objects="$objects $out/$f.o"; done
"$cxx" $flags -c source/native_fixture_module.cpp -o "$out/native_fixture_module.ordinary.o"
"$cxx" $flags -DVOXELLINK_PRIVATE_FABRIC_FIXTURE -c source/native_fixture_module.cpp -o "$out/native_fixture_module.private.o"
"$cxx" $flags tests/native_gameplay_facts_test.cpp $objects -lcrypto -o "$out/native_gameplay_facts_test"
"$cxx" $flags tests/test_legacy_recipe_wire_767.cpp $objects -lcrypto -o "$out/test_legacy_recipe_wire_767"
"$out/test_legacy_recipe_wire_767"
"$cxx" $flags tests/test_mount_gameplay.cpp $objects -lcrypto -o "$out/test_mount_gameplay"
"$out/test_mount_gameplay"
"$out/native_gameplay_facts_test"
"$cxx" $flags tests/native_reference_facts_test.cpp $objects "$out/native_fixture_module.ordinary.o" -lcrypto -o "$out/native_reference_facts_ordinary"
"$out/native_reference_facts_ordinary" "$facts" "$out/reference-tags.txt"
"$cxx" $flags -DVOXELLINK_PRIVATE_FABRIC_FIXTURE tests/native_reference_facts_test.cpp $objects "$out/native_fixture_module.private.o" -lcrypto -o "$out/native_reference_facts_private"
"$out/native_reference_facts_private" "$facts" "$out/reference-tags.txt"
if [ "$#" = 5 ]; then
    python3 tests/prepare_native_reference_next.py "$4" "$5" "$out/next-wire-registry-tags.txt"
    "$cxx" $flags -DVOXELLINK_PRIVATE_FABRIC_FIXTURE tests/native_reference_next_test.cpp $objects "$out/native_fixture_module.private.o" -lcrypto -o "$out/native_reference_next_test"
    "$out/native_reference_next_test" "$3" "$5" "$out/next-wire-registry-tags.txt"
fi
if [ "${KEEP_BINARIES:-0}" != 1 ]; then
    rm -f -- $objects "$out/native_fixture_module.ordinary.o" "$out/native_fixture_module.private.o" "$out/native_gameplay_facts_test" "$out/test_legacy_recipe_wire_767" "$out/test_mount_gameplay" "$out/native_reference_facts_ordinary" "$out/native_reference_facts_private" "$out/reference-tags.txt" "$out/next-wire-registry-tags.txt" "$out/native_reference_next_test"
fi
