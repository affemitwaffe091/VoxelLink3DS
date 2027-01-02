#!/usr/bin/env bash
# Offline emulator acceptance only; never deploy to physical console.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=build/sound-proof;mkdir -p "$dir"
objs=(official_audio neutral_audio sound_effect_catalog resource_download resource_pack_local)
targets=();for name in "${objs[@]}";do targets+=("build/obj/$name.o");done
make -j1 "${targets[@]}"
arm="${DEVKITARM:-/opt/devkitpro/devkitARM}/bin/arm-none-eabi-";pp="${PORTLIBS:-/opt/devkitpro/portlibs/3ds}";ct="${CTRULIB:-/opt/devkitpro/libctru}"
arch=(-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft)
"${arm}g++" "${arch[@]}" -Iinclude -I"$ct/include" -I"$pp/include" -D__3DS__ -std=gnu++17 -O2 -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -c tests/sound_effect_azahar_main.cpp -o "$dir/main.o"
"${arm}g++" -specs=3dsx.specs "${arch[@]}" -Wl,--gc-sections "$dir/main.o" "${targets[@]}" -L"$ct/lib" -L"$pp/lib" -lvorbisidec -logg -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -lminizip -ljansson -lz -lctru -lm -o "$dir/sound-proof.elf"
sed -e 's/UniqueId: 0xA3E7D/UniqueId: 0xA3E80/' -e 's/ProductCode: CTR-P-VXLK/ProductCode: CTR-P-VXSP/' packaging/app.rsf > "$dir/proof.rsf"
"${DEVKITPRO:-/opt/devkitpro}/tools/bin/smdhtool" --create 'VoxelLink3DS Sound Proof' 'Offline local short effect acceptance' 'VoxelLink3DS contributors' packaging/icon.png "$dir/proof.smdh"
"${BANNERTOOL:-bannertool}" makebanner -i packaging/banner.png -a packaging/silent.wav -o "$dir/proof.bnr"
"${MAKEROM:-makerom}" -f ncch -elf "$dir/sound-proof.elf" -rsf "$dir/proof.rsf" -icon "$dir/proof.smdh" -banner "$dir/proof.bnr" -o "$dir/sound-proof.cxi"
sha256sum "$dir/sound-proof.cxi"
