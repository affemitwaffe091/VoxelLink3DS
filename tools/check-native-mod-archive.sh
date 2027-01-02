#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=${1:-build/host/native-large-archive-check}
mkdir -p "$OUT"
python3 tests/native_mod_archive_fixture.py "$OUT"
trap 'rm -f -- "$OUT/large.jar"' EXIT
read -r -a JSON_CFLAGS <<< "${JANSSON_CFLAGS:-$(pkg-config --cflags jansson)}"
read -r -a JSON_LIBS <<< "${JANSSON_LIBS:-$(pkg-config --libs jansson)}"
read -r -a ZIP_CFLAGS <<< "${MINIZIP_CFLAGS:-$(pkg-config --cflags minizip)}"
read -r -a ZIP_LIBS <<< "${MINIZIP_LIBS:-$(pkg-config --libs minizip)}"
"${CXX:-g++}" -std=c++17 -O1 -Wall -Wextra -Iinclude -fsanitize=undefined -fno-sanitize-recover=all "${JSON_CFLAGS[@]}" "${ZIP_CFLAGS[@]}" tests/native_mod_archive_test.cpp source/native_mod_resource_archive.cpp source/resource_download.cpp source/modrinth_store.cpp "${JSON_LIBS[@]}" "${ZIP_LIBS[@]}" -lz -lcrypto -o "$OUT/test"
python3 -c 'import subprocess,resource,sys;subprocess.run([sys.argv[1]+"/test",sys.argv[1]],check=True);print("child max RSS KiB",resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss)' "$OUT"
