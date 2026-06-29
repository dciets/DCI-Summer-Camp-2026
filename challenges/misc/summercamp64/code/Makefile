# Source: github.com/meeq/flappybird-n64/blob/master/Makefile
# SUMMERCAMP-N64 - Makefile
#

#
# Variables
#

# ROM details
N64_ROM_NAME := SUMMERCAMP
N64_ROM_FILE := $(N64_ROM_NAME).z64

all: $(N64_ROM_FILE)
.PHONY: all

# Project directories
SOURCE_INPUT_DIR := src
SOURCE_DIR := $(SOURCE_INPUT_DIR)/out
RESOURCES_DIR := resources
BUILD_DIR := build
N64_MKDFS_ROOT := $(BUILD_DIR)/dfs

include $(N64_INST)/include/n64.mk

# ROM version derived from Git (can override via environment)
ROM_VERSION ?= $(shell ./version.sh)
CFLAGS += -DROM_VERSION='"$(ROM_VERSION)"'

ifeq ($(PUBLIC_ROM),1)
CFLAGS += -DPUBLIC_ROM
endif

ifeq ($(DEBUG_BUILD),1)
CFLAGS += -DDEBUG_BUILD
else
# Release-oriented overrides: don't inherit libdragon's debug defaults into shipped ROMs.
N64_C_AND_CXX_FLAGS := $(filter-out -g -ffile-prefix-map="$(CURDIR)"=$(N64_BACKTRACE_FILE_PREFIX),$(N64_C_AND_CXX_FLAGS))
N64_LDFLAGS := $(filter-out -g,$(N64_LDFLAGS))
N64_ASFLAGS := $(filter-out -g,$(N64_ASFLAGS))
N64_RSPASFLAGS := $(filter-out -g,$(N64_RSPASFLAGS))
N64_C_AND_CXX_FLAGS += -DNDEBUG
N64_LDFLAGS += -s
endif

N64_C_AND_CXX_FLAGS += -fvisibility=hidden -I$(SOURCE_INPUT_DIR)

# Set V=1 to enable verbose Make output
ifneq ($(V),1)
REDIRECT_STDOUT := >/dev/null
endif

# Code artifacts
SOURCE_GEN_SCRIPT := ./generate_obfuscated_sources.py
SOURCE_GEN_STAMP := $(SOURCE_DIR)/.generated.stamp
INPUT_C_FILES := $(wildcard $(SOURCE_INPUT_DIR)/*.c)
INPUT_H_FILES := $(wildcard $(SOURCE_INPUT_DIR)/*.h)
C_FILES := $(patsubst $(SOURCE_INPUT_DIR)/%.c,$(SOURCE_DIR)/%.c,$(INPUT_C_FILES))
OBJS := $(patsubst $(SOURCE_DIR)/%.c,$(BUILD_DIR)/%.o,$(C_FILES))
DEPS := $(OBJS:.o=.d)

# Sound files
WAV_DIR := $(RESOURCES_DIR)/sfx
WAV64_DIR := $(N64_MKDFS_ROOT)/sfx
WAV_FILES := $(wildcard $(WAV_DIR)/*.wav)
WAV64_FILES := $(patsubst $(WAV_DIR)/%.wav,$(WAV64_DIR)/%.wav64,$(WAV_FILES))

# Image files
PNG_DIR := $(RESOURCES_DIR)/gfx
SPRITE_DIR := $(N64_MKDFS_ROOT)/gfx
PNG_FILES := $(wildcard $(PNG_DIR)/*.png)
SPRITE_FILES := $(patsubst $(PNG_DIR)/%.png,$(SPRITE_DIR)/%.sprite,$(PNG_FILES))
SPRITE_MANIFEST_TXT := $(PNG_DIR)/manifest.txt

# World files
WORLDS_DIR := $(RESOURCES_DIR)/worlds
WORLDS_ROM_DIR := $(N64_MKDFS_ROOT)/worlds
WORLD_JSON_FILES := $(wildcard $(WORLDS_DIR)/*.json)
WORLD_GEN_STAMP := $(BUILD_DIR)/worlds.stamp
COUNT_FILES_SCRIPT := ./count_resource_files.sh

# Auto-generated compile-time counts
PNG_FILE_COUNT := $(shell bash $(COUNT_FILES_SCRIPT) "$(PNG_DIR)" "*.png")
DIFFERENT_SPRITE_COUNT := $(if $(PNG_FILE_COUNT),$(PNG_FILE_COUNT),0)
CFLAGS += -DDIFFERENT_SPRITE_COUNT=$(DIFFERENT_SPRITE_COUNT)

# Font files
FONT_DIR := $(RESOURCES_DIR)/fonts
FONT64_DIR := $(N64_MKDFS_ROOT)/fonts
FONT64_FILES := $(FONT64_DIR)/at01-1x.font64 $(FONT64_DIR)/at01-0.6x.font64 $(FONT64_DIR)/at01-0.8x.font64 $(FONT64_DIR)/summercampn64-1x.font64

# Build artifacts
DFS_FILE := $(BUILD_DIR)/$(N64_ROM_NAME).dfs
LINKED_OBJS := $(BUILD_DIR)/$(N64_ROM_NAME).elf

#
# Compilation pipeline
#

# Final N64 ROM
$(N64_ROM_FILE): N64_ROM_TITLE := "SUMMERCAMP"
$(N64_ROM_FILE): N64_ROM_SAVETYPE = eeprom4k
$(N64_ROM_FILE): $(LINKED_OBJS) $(DFS_FILE)
	@echo "    [Z64] $@"
	@rm -f "$<.sym" "$<.stripped" "$<.stripped-cmpr"
	cp "$<" "$<.stripped"
	$(N64_STRIP) -s "$<.stripped"
	$(N64_ELFCOMPRESS) -o "$(dir $<)" -c $(N64_ROM_ELFCOMPRESS) "$<.stripped"
	@rm -f "$@"
	DFS_FILE="$(filter %.dfs, $^)"; \
	if [ -z "$$DFS_FILE" ]; then \
		$(N64_TOOL) $(N64_TOOLFLAGS) --toc --output "$@" --align 256 "$<.stripped" --align 8; \
	else \
		$(N64_TOOL) $(N64_TOOLFLAGS) --toc --output "$@" --align 256 "$<.stripped" --align 16 "$$DFS_FILE"; \
	fi
	if [ ! -z "$(strip $(N64_ED64ROMCONFIGFLAGS))" ]; then \
		$(N64_ED64ROMCONFIG) $(N64_ED64ROMCONFIGFLAGS) "$@"; \
	fi
	@rm -f "$<.sym" "$<.stripped" "$<.stripped-cmpr"

# Linked object code binary
$(LINKED_OBJS): $(OBJS)

$(SOURCE_GEN_STAMP): $(INPUT_C_FILES) $(INPUT_H_FILES) $(SOURCE_GEN_SCRIPT)
	@mkdir -p "$(SOURCE_DIR)"
	@echo "    [GEN] $(SOURCE_DIR)"
	python3 "$(SOURCE_GEN_SCRIPT)"
	@touch "$@"

$(C_FILES): $(SOURCE_GEN_STAMP)
$(OBJS): $(BUILD_DIR)/%.o: $(SOURCE_DIR)/%.c
	@mkdir -p "$(dir $@)"
	@echo "    [CC] $<"
	$(N64_CC) -c $(CFLAGS) $(N64_CFLAGS) -o "$@" "$<"

#
# Filesystem pipeline
#

# Graphics
$(SPRITE_DIR)/%.sprite: $(PNG_DIR)/%.png $(SPRITE_MANIFEST_TXT)
	@mkdir -p "$(dir $@)"
	@echo "    [GFX] $<"
	export MKSPRITE="$(N64_MKSPRITE)" PNG_DIR="$(PNG_DIR)" SPRITE_DIR="$(SPRITE_DIR)" && \
		bash convert_gfx.sh "$<" $(REDIRECT_STDOUT)

# Sound Effects
$(WAV64_DIR)/%.wav64: $(WAV_DIR)/%.wav
	@mkdir -p "$(dir $@)"
	@echo "    [SFX] $<"
	$(N64_AUDIOCONV) -o "$(WAV64_DIR)" "$<" $(REDIRECT_STDOUT)

# Fonts (1x for low-res, 10 for low-size)
FONT64_SIZE_1x := 16
FONT64_OUTLINE_1x := 1
FONT64_SIZE_0.6x := 10
FONT64_OUTLINE_0.6x := 0
FONT64_OUTLINE_1x := 1
FONT64_SIZE_0.8x := 12
FONT64_OUTLINE_0.8x := 1
FONT64_SIZE_SUMMERCAMPN64_1x := 11
FONT64_OUTLINE_SUMMERCAMPN64_1x := 1
# Disable parallel builds for font generation to prevent race conditions
.NOTPARALLEL: $(FONT64_FILES)

$(FONT64_DIR)/at01-%.font64: $(FONT_DIR)/at01.ttf
	@mkdir -p "$(dir $@)"
	@echo "    [FONT] $< ($*)"
	$(N64_MKFONT) --size $(FONT64_SIZE_$*) --outline $(FONT64_OUTLINE_$*) --range 20-7F -o "$(FONT64_DIR)" "$<" $(REDIRECT_STDOUT)
	@mv "$(FONT64_DIR)/at01.font64" "$@"

$(FONT64_DIR)/summercampn64-%.font64: $(FONT_DIR)/summercampn64.ttf
	@mkdir -p "$(dir $@)"
	@echo "    [FONT] $< ($*)"
	$(N64_MKFONT) --size $(FONT64_SIZE_SUMMERCAMPN64_$*) --outline $(FONT64_OUTLINE_SUMMERCAMPN64_$*) --range 20-7F -o "$(FONT64_DIR)" "$<" $(REDIRECT_STDOUT)
	@mv "$(FONT64_DIR)/summercampn64.font64" "$@"

# Filesystem
$(WORLD_GEN_STAMP): $(WORLD_JSON_FILES) create_worlds.sh generate_world_files.py
	@mkdir -p "$(WORLDS_ROM_DIR)"
	@echo "    [WRLD] $(WORLDS_DIR)"
	bash create_worlds.sh "$(WORLDS_DIR)" "$(WORLDS_ROM_DIR)"
	@touch "$@"

$(DFS_FILE): $(SPRITE_FILES) $(WAV64_FILES) $(FONT64_FILES) $(WORLD_GEN_STAMP)

clean:
	rm -Rf "$(BUILD_DIR)" *.z64 "$(SOURCE_DIR)"
.PHONY: clean

one-o: CC=$(N64_CC)
one-o: CFLAGS+=$(N64_CFLAGS)
one-o: $(BUILD_DIR)/input_control.o
.PHONY: one-o

# Include compiler-generated dependency files
-include $(DEPS)
