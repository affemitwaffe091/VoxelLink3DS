#!/bin/sh
# VoxelLink3DS native gameplay domain regression; no network, credentials,
# emulator or physical console access. Preserve tests/logs, reclaim reproducible
# debug executables by default to avoid redundant host storage.
set -eu
cd "$(dirname "$0")/.."
out=${OUT:-build/host/overhaul-domain-regression}
mkdir -p "$out"
cxx=${CXX:-g++}
flags='-std=c++17 -Wall -Wextra -Werror -O0 -g -fsanitize=undefined -fno-sanitize-recover=all -Iinclude'
# Intentional compiler flag field splitting.
"$cxx" $flags -c source/gameplay.cpp -o "$out/gameplay.o"
"$cxx" $flags -c source/gameplay_controls.cpp -o "$out/controls.o"
"$cxx" $flags -c source/recipe_book_779.cpp -o "$out/recipes.o"
"$cxx" $flags -c source/lectern.cpp -o "$out/lectern.o"
tests='test_gameplay test_gameplay_controls test_recipe_book_779 test_stonecutter_stack test_smithing_stacks test_armor_trim test_lectern test_gameplay_chat_utf8 test_workstation_quick test_book_hash test_glide_physics test_gameplay_glide test_server_directed_click test_chat_revision test_book_edit test_server_rotation test_cooldown_potion test_anvil_unicode test_menu_state_wrap test_lodestone test_observed_stack_equal test_hunger_sprint test_use_effects test_movement_attributes test_sleep_wake test_effect_motion test_mount_gameplay test_mount_gear'
: > "$out/executable-sha256.txt"
for test in $tests; do
  extra=; if [ "$test" = test_mount_gear ]; then extra=source/vanilla_mount_gear.cpp; fi
  "$cxx" $flags "tests/$test.cpp" "$out/gameplay.o" "$out/controls.o" "$out/recipes.o" "$out/lectern.o" $extra -o "$out/$test" >"$out/$test.compile.log" 2>&1 || { cat "$out/$test.compile.log" >&2; exit 1; }
  "$out/$test" >"$out/$test.log" 2>&1 || { cat "$out/$test.log" >&2; exit 1; }
  sha256sum "$out/$test" >> "$out/executable-sha256.txt"
  printf '%s: ' "$test"
  tail -1 "$out/$test.log"
done
if [ "${KEEP_BINARIES:-0}" != 1 ]; then
  for test in $tests; do rm -f -- "$out/$test"; done
  rm -f -- "$out/gameplay.o" "$out/controls.o" "$out/recipes.o" "$out/lectern.o"
fi
