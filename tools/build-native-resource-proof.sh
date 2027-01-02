#!/usr/bin/env bash
# Separate offline Azahar acceptance executable. Never install on physical hardware.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=build/resource-proof
mkdir -p "$dir"
objs=(native_version_assets native_layered_assets native_layered_install native_item_projection native_actor_projection native_sign_projection native_banner_projection native_font_projection bitmap_font_catalog native_gui_projection gui_sprite_catalog native_armor_trim_projection armor_trim_visuals native_world_actor_art world_actor_art native_particle_projection particle_sprite_catalog native_map_projection map_art_catalog native_item_style_projection item_style_catalog native_sky_art_projection sky_art_catalog resource_download resource_pack_local mod_texture texture_override native_resource_pack item_icons full_vanilla_materials atlas fluid_animation block_texture_animations actor_skins sign_glyphs banner_patterns vanilla_collision)
targets=(); for name in "${objs[@]}"; do targets+=("build/obj/$name.o"); done
make -j1 "${targets[@]}"
arm="${DEVKITARM:-/opt/devkitpro/devkitARM}/bin/arm-none-eabi-"
pp="${PORTLIBS:-/opt/devkitpro/portlibs/3ds}"
ct="${CTRULIB:-/opt/devkitpro/libctru}"
arch=(-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft)
"${arm}g++" "${arch[@]}" -Iinclude -I"$ct/include" -I"$pp/include" -D__3DS__ -std=gnu++17 -O2 -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -c tests/native_version_azahar_main.cpp -o "$dir/main.o"
"${arm}g++" -specs=3dsx.specs "${arch[@]}" -Wl,--gc-sections "$dir/main.o" "${targets[@]}" -L"$ct/lib" -L"$pp/lib" -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -lminizip -ljansson -lz -lctru -lm -o "$dir/resource-proof.elf"
sed -e 's/UniqueId: 0xA3E7D/UniqueId: 0xA3E7E/' -e 's/ProductCode: CTR-P-VXLK/ProductCode: CTR-P-VXRP/' packaging/app.rsf > "$dir/proof.rsf"
"${DEVKITPRO:-/opt/devkitpro}/tools/bin/smdhtool" --create 'VoxelLink3DS Resource Proof' 'Offline local asset projection' 'VoxelLink3DS contributors' packaging/icon.png "$dir/proof.smdh"
"${BANNERTOOL:-bannertool}" makebanner -i packaging/banner.png -a packaging/silent.wav -o "$dir/proof.bnr"
"${MAKEROM:-makerom}" -f ncch -elf "$dir/resource-proof.elf" -rsf "$dir/proof.rsf" -icon "$dir/proof.smdh" -banner "$dir/proof.bnr" -o "$dir/resource-proof.cxi"
sha256sum "$dir/resource-proof.cxi"
