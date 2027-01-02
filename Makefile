# VoxelLink3DS independent build. Uses installed devkitARM/libctru tools.
DEVKITPRO ?= /opt/devkitpro
DEVKITARM ?= $(DEVKITPRO)/devkitARM
CTRULIB ?= $(DEVKITPRO)/libctru
PORTLIBS ?= $(DEVKITPRO)/portlibs/3ds
ARM := $(DEVKITARM)/bin/arm-none-eabi-
TOOLS := $(DEVKITPRO)/tools/bin
NAME := voxellink3ds
# Keep TMD monotonic despite local makerom dropping nonzero minor bits.
# Revision 80 begins major 5 / minor 0 / micro 0 (5120); next 5121..5135.
TITLE_VERSION := 5129
OUT := build/obj
OBJ := $(patsubst source/%.cpp,$(OUT)/%.o,$(wildcard source/*.cpp)) $(OUT)/vshader.o $(OUT)/atlas_shader.o $(OUT)/compact_shader.o $(OUT)/paired_color_shader.o $(OUT)/paired_position_shader.o $(OUT)/aligned_short_shader.o $(OUT)/aligned_precise_shader.o $(OUT)/reviewed_ca.o
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
WARN := -Wall -Wextra
CPPFLAGS := -Iinclude -I$(OUT) -I$(CTRULIB)/include -I$(PORTLIBS)/include -D__3DS__ -DVOXELLINK_MC_AUTH -DVOXELLINK_MS_CLIENT_ID=\"af2c223b-4dd8-447d-8808-d4eef57e6938\" -DVOXELLINK_AUTH_TRUST_MBEDTLS -DVOXELLINK_TRANSPORT_CRYPTO -DCURL_STATICLIB
CXXFLAGS := $(ARCH) $(WARN) -g -O2 -mword-relocations -ffunction-sections -fdata-sections -std=gnu++17 -fno-rtti -fno-exceptions
LIBS := -L$(CTRULIB)/lib -L$(PORTLIBS)/lib -lcitro3d -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -lvorbisidec -logg -lminizip -ljansson -llua5.1 -lz -lctru -lm
MAKEROM ?= makerom
BANNERTOOL ?= bannertool
.PHONY: all cia host-test clean
all: $(NAME).3dsx
$(OUT):
	mkdir -p $@
$(OUT)/vshader.shbin: source/vshader.v.pica | $(OUT)
	$(TOOLS)/picasso -o $@ $<
$(OUT)/vshader.S $(OUT)/vshader_shbin.h &: $(OUT)/vshader.shbin
	cd $(OUT) && $(TOOLS)/bin2s -a 4 -H vshader_shbin.h vshader.shbin > vshader.S
$(OUT)/vshader.o: $(OUT)/vshader.S
	$(ARM)gcc $(ARCH) -c $< -o $@
$(OUT)/atlas_shader.shbin: source/atlas_shader.v.pica | $(OUT)
	$(TOOLS)/picasso -o $@ $<
$(OUT)/atlas_shader.S $(OUT)/atlas_shader_shbin.h &: $(OUT)/atlas_shader.shbin
	cd $(OUT) && $(TOOLS)/bin2s -a 4 -H atlas_shader_shbin.h atlas_shader.shbin > atlas_shader.S
$(OUT)/atlas_shader.o: $(OUT)/atlas_shader.S
	$(ARM)gcc $(ARCH) -c $< -o $@
$(OUT)/compact_shader.shbin: source/compact_shader.v.pica | $(OUT)
	$(TOOLS)/picasso -o $@ $<
$(OUT)/compact_shader.S $(OUT)/compact_shader_shbin.h &: $(OUT)/compact_shader.shbin
	cd $(OUT) && $(TOOLS)/bin2s -a 4 -H compact_shader_shbin.h compact_shader.shbin > compact_shader.S
$(OUT)/compact_shader.o: $(OUT)/compact_shader.S
	$(ARM)gcc $(ARCH) -c $< -o $@
$(OUT)/paired_color_shader.shbin: source/paired_color_shader.v.pica | $(OUT)
	$(TOOLS)/picasso -o $@ $<
$(OUT)/paired_color_shader.S $(OUT)/paired_color_shader_shbin.h &: $(OUT)/paired_color_shader.shbin
	cd $(OUT) && $(TOOLS)/bin2s -a 4 -H paired_color_shader_shbin.h paired_color_shader.shbin > paired_color_shader.S
$(OUT)/paired_color_shader.o: $(OUT)/paired_color_shader.S
	$(ARM)gcc $(ARCH) -c $< -o $@
$(OUT)/paired_position_shader.shbin: source/paired_position_shader.v.pica | $(OUT)
	$(TOOLS)/picasso -o $@ $<
$(OUT)/paired_position_shader.S $(OUT)/paired_position_shader_shbin.h &: $(OUT)/paired_position_shader.shbin
	cd $(OUT) && $(TOOLS)/bin2s -a 4 -H paired_position_shader_shbin.h paired_position_shader.shbin > paired_position_shader.S
$(OUT)/paired_position_shader.o: $(OUT)/paired_position_shader.S
	$(ARM)gcc $(ARCH) -c $< -o $@
$(OUT)/aligned_short_shader.shbin: source/aligned_short_shader.v.pica | $(OUT)
	$(TOOLS)/picasso -o $@ $<
$(OUT)/aligned_short_shader.S $(OUT)/aligned_short_shader_shbin.h &: $(OUT)/aligned_short_shader.shbin
	cd $(OUT) && $(TOOLS)/bin2s -a 4 -H aligned_short_shader_shbin.h aligned_short_shader.shbin > aligned_short_shader.S
$(OUT)/aligned_short_shader.o: $(OUT)/aligned_short_shader.S
	$(ARM)gcc $(ARCH) -c $< -o $@
$(OUT)/aligned_precise_shader.shbin: source/aligned_precise_shader.v.pica | $(OUT)
	$(TOOLS)/picasso -o $@ $<
$(OUT)/aligned_precise_shader.S $(OUT)/aligned_precise_shader_shbin.h &: $(OUT)/aligned_precise_shader.shbin
	cd $(OUT) && $(TOOLS)/bin2s -a 4 -H aligned_precise_shader_shbin.h aligned_precise_shader.shbin > aligned_precise_shader.S
$(OUT)/aligned_precise_shader.o: $(OUT)/aligned_precise_shader.S
	$(ARM)gcc $(ARCH) -c $< -o $@
$(OUT)/reviewed_ca.S $(OUT)/reviewed_ca_pem.h &: third_party/trust/reviewed_ca.pem | $(OUT)
	cp $< $(OUT)/reviewed_ca.pem
	cd $(OUT) && $(TOOLS)/bin2s -a 4 -H reviewed_ca_pem.h reviewed_ca.pem > reviewed_ca.S
$(OUT)/reviewed_ca.o: $(OUT)/reviewed_ca.S
	$(ARM)gcc $(ARCH) -c $< -o $@
$(OUT)/auth_trust.o: $(OUT)/reviewed_ca_pem.h
$(OUT)/shared_atlas_pica.o: $(OUT)/compact_shader_shbin.h $(OUT)/atlas_shader_shbin.h $(OUT)/paired_color_shader_shbin.h $(OUT)/paired_position_shader_shbin.h $(OUT)/aligned_short_shader_shbin.h $(OUT)/aligned_precise_shader_shbin.h
$(OUT)/main.o: CXXFLAGS += -fstack-usage -Werror=stack-usage=12288
$(OUT)/main.o: $(OUT)/vshader_shbin.h
$(OUT)/pica_atlas.o: $(OUT)/atlas_shader_shbin.h
$(OUT)/dynamic_textured_batch.o: $(OUT)/atlas_shader_shbin.h
$(OUT)/%.o: source/%.cpp | $(OUT)
	$(ARM)g++ $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
$(NAME).elf: $(OBJ)
	$(ARM)g++ -specs=3dsx.specs -g $(ARCH) -Wl,-Map,build/$(NAME).map -Wl,--gc-sections -Wl,--wrap=time $(OBJ) $(LIBS) -o $@
$(NAME).smdh: packaging/icon.png Makefile
	$(TOOLS)/smdhtool --create "VoxelLink3DS" "Independent N3DS voxel client" "VoxelLink3DS contributors" $< $@
$(NAME).3dsx: $(NAME).elf $(NAME).smdh
	$(TOOLS)/3dsxtool $< $@ --smdh=$(NAME).smdh
build/$(NAME).bnr: packaging/banner.png packaging/silent.wav
	mkdir -p build
	$(BANNERTOOL) makebanner -i packaging/banner.png -a packaging/silent.wav -o $@
build/$(NAME).cxi: $(NAME).elf $(NAME).smdh build/$(NAME).bnr packaging/app.rsf tools/check-ordinary-abi.py
	python3 tools/check-ordinary-abi.py $(NAME).elf packaging/app.rsf
	$(MAKEROM) -f ncch -elf $(NAME).elf -rsf packaging/app.rsf -icon $(NAME).smdh -banner build/$(NAME).bnr -o $@
$(NAME).cia: build/$(NAME).cxi tools/verify-cia.py
	$(MAKEROM) -f cia -ver $(TITLE_VERSION) -content $<:0:0x2 -o $@
	python3 tools/verify-cia.py $@ $(TITLE_VERSION)
cia: $(NAME).cia $(NAME).3dsx
host-test:
	tools/check-host.sh
clean:
	rm -rf $(OUT) build/host build/$(NAME).map build/$(NAME).bnr build/$(NAME).cxi $(NAME).elf $(NAME).smdh $(NAME).3dsx $(NAME).cia
-include $(wildcard $(OUT)/*.d)

.PHONY: atlas-proof
# Link-only graphics proof. Not a distribution/installation target.
$(OUT)/atlas_pica_main.o: tests/atlas_pica_main.cpp | $(OUT)
	$(ARM)g++ $(CPPFLAGS) $(CXXFLAGS) -Itests -c $< -o $@
build/atlas-proof.elf: $(OUT)/atlas_pica_main.o $(OUT)/atlas.o $(OUT)/world.o $(OUT)/mesh.o $(OUT)/textured_mesh.o $(OUT)/pica_atlas.o $(OUT)/atlas_shader.o
	$(ARM)g++ -specs=3dsx.specs -g $(ARCH) $^ $(LIBS) -o $@
atlas-proof: build/atlas-proof.elf
