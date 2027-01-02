#!/bin/bash
# Opt-in isolated Azahar render correctness proof, never a production payload.
set -eu
cd "$(dirname "$0")/.."
D=build/actor-render-proof
mkdir -p "$D"
DEVKITPRO=${DEVKITPRO:-/opt/devkitpro}
ARM="$DEVKITPRO/devkitARM/bin/arm-none-eabi-"
MAKEROM=${MAKEROM:-makerom}
ARCH='-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft'
# Only compile the actual proof's linked objects, not a second ordinary CIA.
# Full application qualification belongs to the integration build.
objs=(actor_skins armor_trim_visuals world_actor_art dynamic_textured_batch atlas textured_mesh item_icons mod_texture native_item_projection vshader atlas_shader shared_atlas_pica compact_atlas indexed_quads compact_shader paired_color_shader paired_position_shader aligned_short_shader aligned_precise_shader animated_atlas particle_visuals world)
targets=();for obj in "${objs[@]}"; do targets+=("build/obj/$obj.o");done
make -j2 "${targets[@]}" voxellink3ds.smdh build/voxellink3ds.bnr
"${ARM}g++" $ARCH -O2 -Wall -Wextra -fstack-usage -Werror=stack-usage=16384 -std=gnu++17 -D__3DS__ -Iinclude -Ibuild/obj -I"$DEVKITPRO/libctru/include" -I"$DEVKITPRO/portlibs/3ds/include" -c tests/actor_render_pica_main.cpp -o "$D/main.o"
"${ARM}g++" -specs=3dsx.specs $ARCH -Wl,--gc-sections "$D/main.o" build/obj/actor_skins.o build/obj/armor_trim_visuals.o build/obj/world_actor_art.o build/obj/dynamic_textured_batch.o build/obj/atlas.o build/obj/textured_mesh.o build/obj/item_icons.o build/obj/mod_texture.o build/obj/native_item_projection.o build/obj/vshader.o build/obj/atlas_shader.o build/obj/shared_atlas_pica.o build/obj/compact_atlas.o build/obj/indexed_quads.o build/obj/compact_shader.o build/obj/paired_color_shader.o build/obj/paired_position_shader.o build/obj/aligned_short_shader.o build/obj/aligned_precise_shader.o build/obj/animated_atlas.o build/obj/particle_visuals.o build/obj/world.o -L"$DEVKITPRO/libctru/lib" -L"$DEVKITPRO/portlibs/3ds/lib" -lcitro3d -lctru -lz -lminizip -ljansson -lm -o "$D/actor-render-proof.elf"
sed 's/Title: VoxelLink3DS/Title: VoxelLink Actor Proof/;s/CTR-P-VXLK/CTR-P-VXAP/;s/UniqueId: 0xA3E7D/UniqueId: 0xA3E7F/' packaging/app.rsf > "$D/app.rsf"
"$MAKEROM" -f ncch -elf "$D/actor-render-proof.elf" -rsf "$D/app.rsf" -icon voxellink3ds.smdh -banner build/voxellink3ds.bnr -o "$D/actor-render-proof.cxi"
"$MAKEROM" -f cia -ver 4107 -content "$D/actor-render-proof.cxi":0:0x2 -o "$D/actor-render-proof.cia"
sha256sum "$D/actor-render-proof.cxi" "$D/actor-render-proof.cia"
