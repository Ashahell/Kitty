ENGINE_FLAGS := -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror
RELEASE_FLAGS := -O2
DEBUG_FLAGS := -O0 -g -DKITTY_DEBUG
INC_RT := -Isrc/include -Isrc/platform/rt
INC_RENDER := -Isrc/window  -Itools  -Isrc/ui  -Isrc/disk  -Isrc/include -Isrc/platform/rt -Isrc/render
INC_AUDIO := -Isrc/window  -Itools  -Isrc/ui  -Isrc/disk  -Isrc/include -Isrc/platform/rt -Isrc/audio
INC_GURU := -Isrc/window  -Itools  -Isrc/ui  -Isrc/disk  -Isrc/include -Isrc/platform/rt -Isrc/guru
INC_UI := -Isrc/disk  -Isrc/window  -Isrc/include -Isrc/platform/rt -Isrc/ui
INC_WINDOW := -Isrc/disk  -Isrc/include -Isrc/platform/rt -Isrc/ui -Isrc/window
INC_BENCH := -Isrc/window  -Itools  -Isrc/ui  -Isrc/disk  -Isrc/include -Isrc/platform/rt -Isrc/benchmark -Isrc/render
INC_SIM := -Isrc/window  -Itools  -Isrc/ui  -Isrc/disk  -Isrc/include -Isrc/platform/rt -Isrc/sim -Isrc/render
INC_SESSION := -Isrc/window  -Itools  -Isrc/ui  -Isrc/disk  $(INC_SIM) -Isrc/session
INC_DISK := -Isrc/window  -Isrc/include -Isrc/platform/rt -Isrc/disk -Isrc/sim -Isrc/render -Isrc/ui
INC_LINUX := -Isrc/window  -Itools  -Isrc/ui  -Isrc/disk  -Isrc/include -Isrc/platform/rt -Isrc/platform/linux
INC_APP := -Isrc/include -Isrc/platform/rt -Isrc/platform/linux -Isrc/app -Isrc/render -Isrc/audio -Isrc/guru -Isrc/benchmark -Isrc/disk -Isrc/ui -Isrc/window -Isrc/session -Itools -Isrc/roomview -Isrc/roomiso -Isrc/roomart
# M3w (D233): the roomview module — pure like the UI module: it reads the
# World and fills a UiFrame; no platform object, no Vulkan. Its include path
# carries the sim types (src/include) and the menu frame (src/ui).
INC_ROOMVIEW := -Isrc/include -Isrc/ui
# M4j (D271): the roomiso module — pure like roomview: it reads the World and
# fills the caller's vertex and index arrays. The same include paths.
INC_ROOMISO := -Isrc/include -Isrc/ui
# M4l (D275): the roomart module — pure like roomview: it reads the World and
# fills the caller's rect array; room_layout comes from roomview.
INC_ROOMART := -Isrc/include -Isrc/ui -Isrc/roomview
INC_TEST := -Isrc/window  -Itools  -Isrc/ui  -Isrc/disk  -Isrc/include -Isrc/platform/rt -Isrc/platform/linux -Isrc/render -Isrc/audio -Isrc/guru -Isrc/benchmark -Isrc/session
LIBS := -lvulkan -lSDL2 -lm

ENGINE_SRC := $(shell find src -name '*.cpp' -not -path 'src/platform/aros/*' | sort)
ENGINE_REL := $(patsubst src/%.cpp,%.cpp,$(ENGINE_SRC))
REL_OBJ := $(ENGINE_REL:.cpp=.o)
REL_OBJ_DEBUG := $(ENGINE_REL:.cpp=.o)
LINUX_OBJ := $(addprefix build/linux/obj/,$(REL_OBJ))
DEBUG_OBJ := $(addprefix build/linux-debug/obj/,$(REL_OBJ_DEBUG))

VK4A ?= $(HOME)/Work/projects/Vulkan4Aros
AROS_SYSROOT ?= $(AROS_SDK_INCLUDE:%/include=%)
AROS_CXX_FLAGS := $(AROS_TARGET_CFLAGS) --sysroot=$(AROS_SYSROOT) -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -fno-pic -fno-pie -fno-stack-protector -fno-strict-aliasing -mno-ms-bitfields -O2
AROS_CXX_DEBUG := -g -DKITTY_DEBUG
ARO_CC_FLAGS := $(AROS_TARGET_CFLAGS) --sysroot=$(AROS_SYSROOT) -std=c11 -Dasm=__asm__ -ffp-contract=off -Wall -Wextra -Werror -fno-pic -fno-pie -fno-stack-protector -fno-strict-aliasing -mno-ms-bitfields -O2
ARO_ALL_REL := $(filter-out platform/linux/%,$(ENGINE_REL)) platform/aros/fs.cpp platform/aros/plat.cpp
ARO_REL := $(ARO_ALL_REL:.cpp=.o)
ARO_OBJ := $(addprefix build/aros/obj/,$(ARO_REL)) build/aros/obj/platform/aros/aros_wsi.o
ARO_DEBUG_OBJ := $(addprefix build/aros-debug/obj/,$(ARO_REL)) build/aros-debug/obj/platform/aros/aros_wsi.o
# Every AROS header comes from the v1 SDK via --sysroot. (Until 2026-12-22 an
# -idirafter fallback to the core-pc-x86_64 include tree filled in
# devices/ahi.h; the v1 SDK has shipped it since 2026-12-13, and the core-pc
# tree, rebuilt core-only on 2026-12-10, no longer has it.)
INC_AROS := -Isrc/window  -Itools  -Isrc/ui  -Isrc/disk  -Isrc/include -Isrc/platform/rt -Isrc/platform/aros
# M3c (D117/D119): the AROS WSI TU takes nothing from the Vulkan4AROS tree —
# its old-lane helper header (aros_window_surface.h, at
# -I$(VK4A)/src/vulkan/loader) and the loader it rode are retired on their side
# (P4 slices 1-3); our src/platform/aros/aros_wsi.{c,h} is the whole boundary
# now. __INLINE_VULKAN_STACKCALL__ selects the SDK's inline stub for
# proto/vulkan.h (the GIPA bootstrap): the header's vector read at LVO 30 is a
# C construct, so it is compiled in the C TU. The alternative — the external
# clib prototype — needs libvulkan.a linked, whose autoinit opens
# vulkan.library at startup and defines VulkanBase itself, taking the engine's
# own open and the D37 loader-failure path with it.
INC_WSI_AROS := -Isrc/include -D__INLINE_VULKAN_STACKCALL__
INC_APP_AROS := -Isrc/include -Isrc/platform/rt -Isrc/platform/aros -Isrc/app -Isrc/render -Isrc/audio -Isrc/guru -Isrc/benchmark -Isrc/disk -Isrc/ui -Isrc/window -Isrc/session -Itools -Isrc/roomview -Isrc/roomiso -Isrc/roomart

TOOLS := build/tools/kitty-lint build/tools/kitty-shaders build/tools/kitty-cc build/tools/kitty-solve build/tools/kitty-hash build/tools/kitty-look build/tools/kitty-pal
# M3s (D212): the skin packer joins the tools (additive; the rule below links
# it with the assets loader and the placeholder).
TOOLS += build/tools/kitty-skin

# M3q: tools objects needed by the engine (seq parser, room parser)
TOOLS_ENGINE_OBJ := build/tools/obj/seq_parse.o build/tools/obj/room_parse.o build/tools/obj/solve.o build/tools/obj/goalfield.o build/tools/obj/hub_parse.o

# M3q: tools objects needed by the engine on AROS
AROS_TOOLS_ENGINE_OBJ := build/aros/obj/tools/seq_parse.o build/aros/obj/tools/room_parse.o build/aros/obj/tools/solve.o build/aros/obj/tools/goalfield.o build/aros/obj/tools/hub_parse.o
TESTS := build/tests/t-modplay build/tests/t-vkresult build/tests/t-tier build/tests/t-selftest build/tests/t-pacing build/tests/t-guru build/tests/t-rtfmt build/tests/t-trap build/tests/t-sim build/tests/t-snapshot build/tests/t-input build/tests/t-level build/tests/t-flowfield build/tests/t-save build/tests/t-session build/tests/t-hub build/tests/t-seq build/tests/t-look build/tests/t-settings build/tests/t-menu
# M3w (D236): the roomview test joins the suite list the same way.
TESTS += build/tests/t-roomview
# M4j (D271): the roomiso test joins the suite list the same way.
TESTS += build/tests/t-roomiso
# M4l (D275): the roomart test joins the suite list the same way.
TESTS += build/tests/t-roomart
# M3r (D209): the splash test joins the suite list (additive; the test target's
# loop below carries it the same way).
TESTS += build/tests/t-splash
# M3s (D215): the assets test joins the suite list the same way.
TESTS += build/tests/t-assets
# M3t (D219): the off-palette test joins the suite list the same way.
TESTS += build/tests/t-palcheck
# M3y (D241): the fuzz test joins the suite list the same way.
TESTS += build/tests/t-fuzz
SHADERS := $(patsubst shaders/%.vert,build/spv/%.spv,$(patsubst shaders/%.frag,build/spv/%.spv,$(wildcard shaders/*.vert shaders/*.frag)))
# M3g (D150): the compiled look profiles (data/look/*.klook -> build/look/*.lookbin).
LOOK_BINS := build/look/l1.lookbin build/look/l2.lookbin build/look/l3.lookbin build/look/l4.lookbin build/look/town.lookbin \
             build/look/l4c1.lookbin build/look/l4c2.lookbin build/look/l4c3.lookbin
# M3h (D156): the compiled palettes (data/pal/*.kpal -> build/pal/*.palbin).
PAL_BINS := build/pal/m0.palbin
# M4l (D275): the flat rooms of chapters 1 and 2 read the era palettes at run
# time (build/pal/ch1.palbin, build/pal/ch2.palbin).
PAL_BINS += build/pal/ch1.palbin build/pal/ch2.palbin
# M4r (D291): and of the 3D artwork.
PAL_BINS += build/pal/ch3.palbin build/pal/ch4.palbin build/pal/ch5.palbin build/pal/town.palbin

TEST_ENGINE := build/tests/obj/vk_ctx.o build/tests/obj/tier.o build/tests/obj/selftest.o \
               build/tests/obj/modplay.o build/tests/obj/audio.o build/tests/obj/guru.o \
               build/tests/obj/plat.o build/tests/obj/rt_fmt.o build/tests/obj/sim.o \
               build/tests/obj/snapshot.o build/tests/obj/input.o
UBSAN_ENGINE := build/tests-ubsan/obj/modplay.o build/tests-ubsan/obj/audio.o \
                build/tests-ubsan/obj/guru.o build/tests-ubsan/obj/plat.o build/tests-ubsan/obj/rt_fmt.o

.PHONY: all linux linux-debug aros aros-debug aros-pkg aros-precheck shaders tools tests test gates test-ubsan m1-crosscheck replays palcheck aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f clean

all: linux tests tools

# M3g (D152): the engine loads a compiled profile, so `make linux` and
# `make linux-debug` build the four shipped ones too.
linux: shaders $(LOOK_BINS) $(PAL_BINS) build/linux/kitty

linux-debug: shaders $(LOOK_BINS) $(PAL_BINS) build/linux-debug/kitty

aros: build/aros/kitty

aros-debug: build/aros-debug/kitty

build/linux/kitty: $(LINUX_OBJ) $(TOOLS_ENGINE_OBJ) | build/linux
	g++ $(LINUX_OBJ) $(TOOLS_ENGINE_OBJ) -o $@ $(LIBS) -Wl,--as-needed

build/linux-debug/kitty: $(DEBUG_OBJ) $(TOOLS_ENGINE_OBJ) | build/linux-debug
	g++ $(DEBUG_OBJ) $(TOOLS_ENGINE_OBJ) -o $@ $(LIBS) -Wl,--as-needed

build/linux/obj/render/%.o: src/render/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_RENDER) -MMD -MP -c $< -o $@

build/linux/obj/audio/%.o: src/audio/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_AUDIO) -MMD -MP -c $< -o $@

build/linux/obj/guru/%.o: src/guru/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_GURU) -MMD -MP -c $< -o $@

# sim/snapshot/input/level compile with -fwrapv (§5.1.OV belt-and-braces).
build/linux/obj/sim/%.o: src/sim/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/linux/obj/snapshot/%.o: src/snapshot/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/linux/obj/input/%.o: src/input/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/linux/obj/level/%.o: src/level/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/linux/obj/save/%.o: src/save/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3d (D139): the hub module is part of the engine build (ENGINE_SRC finds
# every src/*.cpp), so the same deterministic-core flags apply.
build/linux/obj/hub/%.o: src/hub/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/linux/obj/session/%.o: src/session/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SESSION) -fwrapv -MMD -MP -c $< -o $@

# M3e (D144): the sequence player is part of the engine build (ENGINE_SRC
# finds every src/*.cpp), so the same deterministic-core flags apply.
build/linux/obj/seq/%.o: src/seq/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3f (D149): the look module is part of the engine build too, with the same
# deterministic-core flags (it has no file I/O and no libm, and it includes no
# sim or render header, so it cross-compiles unchanged).
build/linux/obj/look/%.o: src/look/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3s (D210/D211): the assets module (the .kskin loader and the built-in
# "Process 1" placeholder). Pure data: no platform object, no Vulkan — the
# same deterministic-core flags as look.
build/linux/obj/assets/%.o: src/assets/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3n (D183): the settings module. ENGINE_SRC finds both of its TUs, so the
# engine links settings.o (the pure parse) and settings_env.o (the one reader
# of the variables, through pl_env_get). Same deterministic-core flags as look.
build/linux/obj/settings/%.o: src/settings/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3p: the disk module (Boing! physics toy reuses sim/). Same deterministic-core flags.
build/linux/obj/disk/%.o: src/disk/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_DISK) -fwrapv -MMD -MP -c $< -o $@

# M3o (D187-D189): the UI module (font table/atlas builder, settings menu). Pure
# data and string/layout work, no platform object needed by the host tests.
build/linux/obj/ui/%.o: src/ui/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_UI) -fwrapv -MMD -MP -c $< -o $@

# M3w (D233): the roomview module — same deterministic-core flags as ui.
build/linux/obj/roomview/%.o: src/roomview/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_ROOMVIEW) -fwrapv -MMD -MP -c $< -o $@

# M4j (D271): the roomiso module — same deterministic-core flags as roomview.
build/linux/obj/roomiso/%.o: src/roomiso/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_ROOMISO) -fwrapv -MMD -MP -c $< -o $@

# M4l (D275): the roomart module — same deterministic-core flags as roomview.
build/linux/obj/roomart/%.o: src/roomart/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_ROOMART) -fwrapv -MMD -MP -c $< -o $@

# M4d: the Window module (pie menu, FORK/JOIN verbs). Pure layout work.
build/linux/obj/window/%.o: src/window/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_WINDOW) -fwrapv -MMD -MP -c $< -o $@

build/linux/obj/benchmark/%.o: src/benchmark/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_BENCH) -MMD -MP -c $< -o $@

build/linux/obj/app/%.o: src/app/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_APP) -MMD -MP -c $< -o $@

build/linux/obj/platform/linux/%.o: src/platform/linux/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_LINUX) -MMD -MP -c $< -o $@

build/linux/obj/platform/rt/%.o: src/platform/rt/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) -fno-stack-protector $(INC_RT) -MMD -MP -c $< -o $@

build/linux-debug/obj/render/%.o: src/render/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_RENDER) -MMD -MP -c $< -o $@

build/linux-debug/obj/audio/%.o: src/audio/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_AUDIO) -MMD -MP -c $< -o $@

build/linux-debug/obj/guru/%.o: src/guru/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_GURU) -MMD -MP -c $< -o $@

build/linux-debug/obj/sim/%.o: src/sim/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/linux-debug/obj/snapshot/%.o: src/snapshot/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/linux-debug/obj/input/%.o: src/input/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/linux-debug/obj/level/%.o: src/level/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/linux-debug/obj/save/%.o: src/save/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/linux-debug/obj/hub/%.o: src/hub/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/linux-debug/obj/session/%.o: src/session/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_SESSION) -fwrapv -MMD -MP -c $< -o $@

# M3e (D144): the sequence player, linux-debug variant.
build/linux-debug/obj/seq/%.o: src/seq/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3f (D149): the look module, linux-debug variant.
build/linux-debug/obj/look/%.o: src/look/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3s (D210/D211): the assets module, linux-debug variant.
build/linux-debug/obj/assets/%.o: src/assets/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3n (D183): the settings module, linux-debug variant.
build/linux-debug/obj/settings/%.o: src/settings/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3p: the disk module (Boing! physics toy reuses sim/). Same deterministic-core flags.
build/linux-debug/obj/disk/%.o: src/disk/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_DISK) -fwrapv -MMD -MP -c $< -o $@

# M3o (D187-D189): the UI module, linux-debug variant.
build/linux-debug/obj/ui/%.o: src/ui/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_UI) -fwrapv -MMD -MP -c $< -o $@

# M3w (D233): the roomview module, linux-debug variant.
build/linux-debug/obj/roomview/%.o: src/roomview/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_ROOMVIEW) -fwrapv -MMD -MP -c $< -o $@

# M4j (D271): the roomiso module, linux-debug variant.
build/linux-debug/obj/roomiso/%.o: src/roomiso/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_ROOMISO) -fwrapv -MMD -MP -c $< -o $@

# M4l (D275): the roomart module, linux-debug variant.
build/linux-debug/obj/roomart/%.o: src/roomart/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_ROOMART) -fwrapv -MMD -MP -c $< -o $@

# M4d: the Window module, linux-debug variant.
build/linux-debug/obj/window/%.o: src/window/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_WINDOW) -fwrapv -MMD -MP -c $< -o $@

build/linux-debug/obj/benchmark/%.o: src/benchmark/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_BENCH) -MMD -MP -c $< -o $@

build/linux-debug/obj/app/%.o: src/app/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_APP) -MMD -MP -c $< -o $@

build/linux-debug/obj/platform/linux/%.o: src/platform/linux/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) $(INC_LINUX) -MMD -MP -c $< -o $@

build/linux-debug/obj/platform/rt/%.o: src/platform/rt/%.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(DEBUG_FLAGS) -fno-stack-protector $(INC_RT) -MMD -MP -c $< -o $@

# --- AROS cross-build (D31): toolchain only from the environment ---
aros-precheck: | build/tools/kitty-lint
	@sdk=`realpath "$(AROS_SDK_INCLUDE)" 2>/dev/null`; \
	 if [ -n "$(AROS_TREE)" ]; then want=`realpath -m $(AROS_TREE)/bin/pc-x86_64/AROS/Developer/include`; \
	 else want=`realpath -m $(VK4A)/src/abi/v1/sdk/Developer/include`; fi; \
	 if [ -z "$(AROS_SDK_INCLUDE)" ] || [ "$(AROS_ABI_EXPECT_MAJOR)" != 1 ] || [ -z "$$sdk" ] || [ "$$sdk" != "$$want" ]; then \
	 printf 'stale SDK: %s\n' '$(AROS_SDK_INCLUDE)' 1>&2; exit 1; \
	 fi; \
	 if [ -n "$(AROS_TREE)" ]; then case `realpath "$(AROS_CXX)"` in `realpath $(AROS_TREE)`/*) ;; \
	 *) printf 'compiler outside AROS_TREE: %s\n' '$(AROS_CXX)' 1>&2; exit 1 ;; esac; fi
	@build/tools/kitty-lint src || exit 1
	@s=src/platform/aros; ok=1; \
	 if [ -d "$$s" ]; then for spec in \
	   'WaitTOF[[:space:]]*\(	WaitTOF' \
	   'Delay[[:space:]]*\(	Delay' \
	   'RemLibrary[[:space:]]*\(	RemLibrary' \
	   '\bAvail\b	Avail' \
	   'CloseLibrary[[:space:]]*\([^)]*vk_lib	CloseLibrary'; do \
	 pat=$${spec%%	*}; nm=$${spec##*	}; \
	 if grep -rqE "$$pat" "$$s"; then echo "banned API $$nm" 1>&2; ok=0; fi; \
	 done; fi; \
	 [ "$$ok" = 1 ] || exit 1

build/aros/obj/render/%.o: src/render/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_RENDER) -MMD -MP -c $< -o $@

build/aros/obj/audio/%.o: src/audio/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_AUDIO) -MMD -MP -c $< -o $@

build/aros/obj/guru/%.o: src/guru/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_GURU) -MMD -MP -c $< -o $@

build/aros/obj/sim/%.o: src/sim/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros/obj/snapshot/%.o: src/snapshot/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros/obj/input/%.o: src/input/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros/obj/level/%.o: src/level/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros/obj/save/%.o: src/save/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros/obj/hub/%.o: src/hub/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros/obj/session/%.o: src/session/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SESSION) -fwrapv -MMD -MP -c $< -o $@

# M3q: tools objects needed by the engine on AROS (seq parser, room parser)
build/aros/obj/tools/seq_parse.o: tools/seq_parse.cpp tools/seq_parse.h | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_TEST) -MMD -MP -c $< -o $@

build/aros/obj/tools/room_parse.o: tools/room_parse.cpp tools/room_parse.h | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_TEST) -MMD -MP -c $< -o $@

build/aros/obj/tools/solve.o: tools/solve.cpp tools/solve.h tools/goalfield.h | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_TEST) -MMD -MP -c $< -o $@

build/aros/obj/tools/goalfield.o: tools/goalfield.cpp tools/goalfield.h | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_TEST) -MMD -MP -c $< -o $@

build/aros/obj/tools/hub_parse.o: tools/hub_parse.cpp tools/hub_parse.h | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_TEST) -MMD -MP -c $< -o $@

# M3e (D144): the sequence player, AROS variant.
build/aros/obj/seq/%.o: src/seq/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3f (D149): the look module, AROS variant.
build/aros/obj/look/%.o: src/look/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3s (D210/D211): the assets module, AROS variant.
build/aros/obj/assets/%.o: src/assets/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3n (D183): the settings module, AROS variant. settings_env.cpp is the one
# TU that reads a variable: it calls pl_env_get, which on AROS is GetVar.
build/aros/obj/settings/%.o: src/settings/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3p: the disk module, AROS variant. Boing! reuses sim/ physics.
build/aros/obj/disk/%.o: src/disk/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_DISK) -fwrapv -MMD -MP -c $< -o $@

# M3o (D187-D189): the UI module (font table/atlas builder, settings menu). Pure
# data and string/layout work, no platform object needed by the host tests.
build/aros/obj/ui/%.o: src/ui/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_UI) -fwrapv -MMD -MP -c $< -o $@

# M3w (D233): the roomview module, AROS variant — pure, so it cross-compiles
# unchanged (the same flags the ui module rides).
build/aros/obj/roomview/%.o: src/roomview/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_ROOMVIEW) -fwrapv -MMD -MP -c $< -o $@

# M4j (D271): the roomiso module, AROS variant — pure, so it cross-compiles
# unchanged (the same flags the roomview module rides).
build/aros/obj/roomiso/%.o: src/roomiso/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_ROOMISO) -fwrapv -MMD -MP -c $< -o $@

# M4l (D275): the roomart module, AROS variant — pure, so it cross-compiles
# unchanged (the same flags the roomview module rides).
build/aros/obj/roomart/%.o: src/roomart/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_ROOMART) -fwrapv -MMD -MP -c $< -o $@

# M4d: the Window module, AROS variant.
build/aros/obj/window/%.o: src/window/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_WINDOW) -fwrapv -MMD -MP -c $< -o $@

build/aros/obj/benchmark/%.o: src/benchmark/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_BENCH) -MMD -MP -c $< -o $@

build/aros/obj/app/%.o: src/app/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_APP_AROS) -MMD -MP -c $< -o $@

build/aros/obj/platform/aros/%.o: src/platform/aros/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_AROS) -MMD -MP -c $< -o $@

build/aros/obj/platform/aros/aros_wsi.o: src/platform/aros/aros_wsi.c | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CC) $(ARO_CC_FLAGS) $(INC_WSI_AROS) -MMD -MP -c $< -o $@

build/aros/obj/platform/rt/%.o: src/platform/rt/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_RT) -MMD -MP -c $< -o $@

build/aros-debug/obj/render/%.o: src/render/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_RENDER) -MMD -MP -c $< -o $@

build/aros-debug/obj/audio/%.o: src/audio/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_AUDIO) -MMD -MP -c $< -o $@

build/aros-debug/obj/guru/%.o: src/guru/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_GURU) -MMD -MP -c $< -o $@

build/aros-debug/obj/sim/%.o: src/sim/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-debug/obj/snapshot/%.o: src/snapshot/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-debug/obj/input/%.o: src/input/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-debug/obj/level/%.o: src/level/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-debug/obj/save/%.o: src/save/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-debug/obj/hub/%.o: src/hub/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-debug/obj/session/%.o: src/session/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_SESSION) -fwrapv -MMD -MP -c $< -o $@

# M3e (D144): the sequence player, aros-debug variant.
build/aros-debug/obj/seq/%.o: src/seq/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3f (D149): the look module, aros-debug variant.
build/aros-debug/obj/look/%.o: src/look/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3s (D210/D211): the assets module, AROS variant.
build/aros-debug/obj/assets/%.o: src/assets/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

# M3p: the disk module, aros-debug variant. Boing! reuses sim/ physics.
build/aros-debug/obj/disk/%.o: src/disk/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_DISK) -fwrapv -MMD -MP -c $< -o $@

# M3o (D187-D189): the UI module, aros-debug variant.
build/aros-debug/obj/ui/%.o: src/ui/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_UI) -fwrapv -MMD -MP -c $< -o $@

# M3w (D233): the roomview module, AROS debug variant.
build/aros-debug/obj/roomview/%.o: src/roomview/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_ROOMVIEW) -fwrapv -MMD -MP -c $< -o $@

# M4j (D271): the roomiso module, AROS debug variant.
build/aros-debug/obj/roomiso/%.o: src/roomiso/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_ROOMISO) -fwrapv -MMD -MP -c $< -o $@

# M4l (D275): the roomart module, AROS debug variant.
build/aros-debug/obj/roomart/%.o: src/roomart/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_ROOMART) -fwrapv -MMD -MP -c $< -o $@

# M4d: the Window module, aros-debug variant.
build/aros-debug/obj/window/%.o: src/window/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_WINDOW) -fwrapv -MMD -MP -c $< -o $@

# M3n (D183): the settings module, aros-debug variant.
build/aros-debug/obj/settings/%.o: src/settings/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-debug/obj/benchmark/%.o: src/benchmark/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_BENCH) -MMD -MP -c $< -o $@

build/aros-debug/obj/app/%.o: src/app/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_APP_AROS) -MMD -MP -c $< -o $@

build/aros-debug/obj/platform/aros/%.o: src/platform/aros/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_AROS) -MMD -MP -c $< -o $@

build/aros-debug/obj/platform/aros/aros_wsi.o: src/platform/aros/aros_wsi.c | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CC) $(ARO_CC_FLAGS) -g $(INC_WSI_AROS) -MMD -MP -c $< -o $@

build/aros-debug/obj/platform/rt/%.o: src/platform/rt/%.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(AROS_CXX_DEBUG) $(INC_RT) -MMD -MP -c $< -o $@

build/aros/kitty: $(ARO_OBJ) $(AROS_TOOLS_ENGINE_OBJ) | aros-precheck build/aros
	@PATH="$(AROS_COLLECT_AROS_DIR):$$PATH" $(AROS_CXX) $(AROS_TARGET_CFLAGS) --sysroot=$(AROS_SYSROOT) $(ARO_OBJ) $(AROS_TOOLS_ENGINE_OBJ) -o $@
	$(aros-gate)

build/aros-debug/kitty: $(ARO_DEBUG_OBJ) $(AROS_TOOLS_ENGINE_OBJ) | aros-precheck build/aros-debug
	@PATH="$(AROS_COLLECT_AROS_DIR):$$PATH" $(AROS_CXX) $(AROS_TARGET_CFLAGS) --sysroot=$(AROS_SYSROOT) $(ARO_DEBUG_OBJ) $(AROS_TOOLS_ENGINE_OBJ) -o $@
	$(aros-gate)

aros-pkg: build/aros/kitty build/aros-debug/kitty $(SHADERS) | aros-precheck build/aros-pkg build/aros-pkg/spv
	@cp -f build/aros/kitty build/aros-pkg/kitty
	@cp -f build/aros-debug/kitty build/aros-pkg/kitty-debug
	@cp -f tests/fixtures/test.mod build/aros-pkg/test.mod
	@cp -f build/spv/*.spv build/aros-pkg/spv/
	@if [ -e tests/aros/m0b-run.aros ]; then cp -f tests/aros/*.aros build/aros-pkg/; else echo "aros-pkg: guest scripts are missing (W4 adds tests/aros/ in a later phase; package ships what it has)"; fi
	@( cd build/aros-pkg && find . -type f ! -name MANIFEST.sha256 -print0 | sort -z | xargs -0 sha256sum > MANIFEST.sha256 )

# r12 gate counts stale `mov %rax,%r12` sites in OUR objects ($^) only: the
# v1 SDK glue linked in (CallHook, ___showerror, DupFH) carries 3 it cannot fix.
aros-gate = @tt=`$(AROS_READELF) -h $@ | awk '/^  Type:/{print $$2}'`; \
	 oo=`$(AROS_READELF) -h $@ | awk -F: '/OS\/ABI/{gsub(/ /,"",$$2);print $$2}'`; \
	 aa=`$(AROS_READELF) -h $@ | grep 'ABI Version' | awk '{print $$NF}'`; \
	 uu=`$(AROS_READELF) -s -W $@ | awk '$$5=="GLOBAL" && $$7=="UND" && $$8!=""' | wc -l`; \
	 rr=`$(AROS_OBJDUMP) -d $(filter %.o,$^) | grep -cE 'movq?[[:space:]]+%rax,[[:space:]]*%r12'; :`; \
	 rs=`$(AROS_OBJDUMP) -d $@ | grep -cE 'movq?[[:space:]]+%rax,[[:space:]]*%r12'; :`; \
	 echo "aros-gates: type=$$tt osabi=$$oo abi=$$aa und=$$uu r12=$$rr (linked image $$rs; SDK glue exempt)"; \
	 if [ "$$rr" != 0 ]; then echo "GATE FAIL: $$rr stale-r12 call sites in our objects" 1>&2; exit 1; fi; \
	 if [ "$$tt" != REL ] || [ "$$oo" != AROS ] || [ "$$aa" != 1 ] || [ "$$uu" != 0 ]; then exit 1; fi

build/tests/obj/vk_ctx.o: src/render/vk_ctx.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_RENDER) -c $< -o $@

build/tests/obj/tier.o: src/render/tier.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_RENDER) -c $< -o $@

build/tests/obj/selftest.o: src/render/selftest.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_RENDER) -c $< -o $@

build/tests/obj/modplay.o: src/audio/modplay.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_AUDIO) -c $< -o $@

build/tests/obj/audio.o: src/audio/audio.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_AUDIO) -c $< -o $@

build/tests/obj/guru.o: src/guru/guru.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_GURU) -c $< -o $@

build/tests/obj/sim.o: src/sim/sim.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/obj/snapshot.o: src/snapshot/snapshot.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/obj/input.o: src/input/input.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/obj/level.o: src/level/level.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/obj/flowfield.o: src/sim/flowfield.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

# M3d (D139): the hub simulation object, compiled like the flowfield it reads.
build/tests/obj/hub.o: src/hub/hub.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

# M3e (D144): the cutscene player and its parser objects.
build/tests/obj/seq.o: src/seq/seq.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tools/obj/seq_parse.o: tools/seq_parse.cpp tools/seq_parse.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror -Itools $(INC_SIM) -c $< -o $@

# M3f (D149): the look module object and its parser object.
build/tests/obj/look.o: src/look/look.cpp src/include/look.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tools/obj/look_parse.o: tools/look_parse.cpp tools/look_parse.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror -Itools $(INC_SIM) -c $< -o $@

# M3d: the hub parser object.
build/tools/obj/hub_parse.o: tools/hub_parse.cpp tools/hub_parse.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror -Itools $(INC_SIM) -c $< -o $@

# M3n (D183/D186): the settings module object for the host tests. Only
# settings.cpp (the pure parse): settings_env.cpp needs the platform, and
# t-settings links with no platform object, which is the point of the split.
build/tests/obj/settings.o: src/settings/settings.cpp src/include/settings.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/t-settings.o: tests/t-settings.cpp src/include/settings.h src/include/look.h tools/look_parse.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Itools $(INC_TEST) -c $< -o $@

# M3n (D186): the settings test links settings.o, look.o and look_parse.o —
# no platform object (D183), and no HASH line: settings never reach the sim.
build/tests/t-settings: build/tests/t-settings.o build/tests/obj/settings.o build/tests/obj/look.o build/tools/obj/look_parse.o
	@mkdir -p build/tests
	g++ $^ -o $@

# M3o (D192): the menu test links font.o, menu.o and settings.o — no platform
# object, no Vulkan: the menu, font and settings modules are pure.
build/tests/obj/font.o: src/ui/font.cpp src/ui/font.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/obj/menu.o: src/ui/menu.cpp src/ui/menu.h src/ui/font.h src/include/settings.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/obj/story.o: src/ui/story.cpp src/ui/story.h src/ui/story_later.h src/ui/menu.h src/ui/font.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/obj/story_later.o: src/ui/story_later.cpp src/ui/story_later.h src/ui/story.h src/ui/type.h src/ui/menu.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/obj/type.o: src/ui/type.cpp src/ui/type.h src/ui/font.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/t-menu.o: tests/t-menu.cpp src/ui/menu.h src/ui/story.h src/ui/font.h src/include/settings.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Itools $(INC_TEST) -c $< -o $@

# D316: Boing! is pure; it links the menu's quads and text.
build/tests/obj/boing.o: src/disk/boing.cpp src/disk/boing.h src/ui/menu.h src/ui/font.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/t-boing.o: tests/t-boing.cpp src/disk/boing.h src/ui/menu.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Isrc/disk $(INC_TEST) -c $< -o $@

build/tests/t-boing: build/tests/t-boing.o build/tests/obj/boing.o build/tests/obj/font.o build/tests/obj/menu.o build/tests/obj/settings.o
	@mkdir -p build/tests
	g++ $^ -o $@
TESTS += build/tests/t-boing

# D347: the digging game, as Boing!.
build/tests/obj/dig.o: src/disk/dig.cpp src/disk/dig.h src/roomart/sprites.h src/ui/menu.h src/ui/font.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/t-dig.o: tests/t-dig.cpp src/disk/dig.h src/ui/menu.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Isrc/disk $(INC_TEST) -c $< -o $@

build/tests/t-dig: build/tests/t-dig.o build/tests/obj/dig.o build/tests/obj/font.o build/tests/obj/menu.o build/tests/obj/settings.o
	@mkdir -p build/tests
	g++ $^ -o $@
TESTS += build/tests/t-dig

# D353: The Screens, as the digging game.
build/tests/obj/screens.o: src/disk/screens.cpp src/disk/screens.h src/disk/screens_levels.h src/roomart/sprites.h src/ui/menu.h src/ui/font.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/obj/screens_hint.o: src/disk/screens_hint.cpp src/disk/screens.h src/disk/screens_levels.h src/roomart/sprites.h src/ui/menu.h src/ui/font.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/t-screens.o: tests/t-screens.cpp src/disk/screens.h src/ui/menu.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Isrc/disk $(INC_TEST) -c $< -o $@

build/tests/t-screens: build/tests/t-screens.o build/tests/obj/screens.o build/tests/obj/screens_hint.o build/tests/obj/font.o build/tests/obj/menu.o build/tests/obj/settings.o
	@mkdir -p build/tests
	g++ $^ -o $@
TESTS += build/tests/t-screens

# D356: The Lost Clicks, as the digging game.
build/tests/obj/clicks.o: src/disk/clicks.cpp src/disk/clicks.h src/roomart/sprites.h src/ui/menu.h src/ui/font.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/t-clicks.o: tests/t-clicks.cpp src/disk/clicks.h src/ui/menu.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Isrc/disk $(INC_TEST) -c $< -o $@

build/tests/t-clicks: build/tests/t-clicks.o build/tests/obj/clicks.o build/tests/obj/font.o build/tests/obj/menu.o build/tests/obj/settings.o
	@mkdir -p build/tests
	g++ $^ -o $@
TESTS += build/tests/t-clicks

# D367: The Beam, as the digging game.
build/tests/obj/beam.o: src/disk/beam.cpp src/disk/beam.h src/disk/beam_levels.h src/roomart/sprites.h src/ui/menu.h src/ui/font.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/t-beam.o: tests/t-beam.cpp src/disk/beam.h src/ui/menu.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Isrc/disk $(INC_TEST) -c $< -o $@

build/tests/t-beam: build/tests/t-beam.o build/tests/obj/beam.o build/tests/obj/font.o build/tests/obj/menu.o build/tests/obj/settings.o
	@mkdir -p build/tests
	g++ $^ -o $@
TESTS += build/tests/t-beam

# D369: Copper Run, as the digging game.
build/tests/obj/copper.o: src/disk/copper.cpp src/disk/copper.h src/roomart/sprites.h src/ui/menu.h src/ui/font.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/t-copper.o: tests/t-copper.cpp src/disk/copper.h src/ui/menu.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Isrc/disk $(INC_TEST) -c $< -o $@

build/tests/t-copper: build/tests/t-copper.o build/tests/obj/copper.o build/tests/obj/font.o build/tests/obj/menu.o build/tests/obj/settings.o
	@mkdir -p build/tests
	g++ $^ -o $@
TESTS += build/tests/t-copper

build/tests/t-menu: build/tests/t-menu.o build/tests/obj/font.o build/tests/obj/menu.o build/tests/obj/story.o build/tests/obj/story_later.o build/tests/obj/type.o build/tests/obj/settings.o
	@mkdir -p build/tests
	g++ $^ -o $@

# M3w (D236): the roomview test links the roomview module beside the session
# and level objects its replay and key cases drive — no platform object, no
# Vulkan: the roomview module is pure (the t-menu link line's shape).
build/tests/obj/roomview.o: src/roomview/roomview.cpp src/roomview/roomview.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_ROOMVIEW) -fwrapv -c $< -o $@

build/tests/t-roomview.o: tests/t-roomview.cpp src/roomview/roomview.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Itools $(INC_TEST) -Isrc/roomview -c $< -o $@

build/tests/t-roomview: build/tests/t-roomview.o build/tests/obj/roomview.o \
                        build/tests/obj/session.o build/tests/obj/sim.o \
                        build/tests/obj/snapshot.o build/tests/obj/input.o \
                        build/tests/obj/level.o build/tools/obj/room_parse.o
	@mkdir -p build/tests
	g++ $^ -o $@

# M4j (D271): the roomiso test links the roomiso module beside what
# t-roomview links — no platform object, no Vulkan: the roomiso module is
# pure (the t-roomview link line's shape).
build/tests/obj/roomiso.o: src/roomiso/roomiso.cpp src/roomiso/roomiso.h src/roomiso/town_fine.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_ROOMISO) -fwrapv -c $< -o $@

build/tests/t-roomiso.o: tests/t-roomiso.cpp src/roomiso/roomiso.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Itools $(INC_TEST) -Isrc/roomiso -c $< -o $@

build/tests/t-roomiso: build/tests/t-roomiso.o build/tests/obj/roomiso.o build/tests/obj/flowfield.o build/tests/obj/hub.o build/tools/obj/hub_parse.o \
                        build/tools/obj/solve.o build/tools/obj/goalfield.o \
                        build/tests/obj/session.o build/tests/obj/sim.o \
                        build/tests/obj/snapshot.o build/tests/obj/input.o \
                        build/tests/obj/level.o build/tools/obj/room_parse.o
	@mkdir -p build/tests
	g++ $^ -o $@

# M4l (D275): the roomart test links the roomart module beside what t-roomiso
# links, and roomview.o for room_layout — no platform object, no Vulkan: the
# roomart module is pure (the t-roomiso link line's shape).
build/tests/obj/roomart.o: src/roomart/roomart.cpp src/roomart/roomart.h src/roomart/sprites.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_ROOMART) -fwrapv -c $< -o $@

build/tests/t-roomart.o: tests/t-roomart.cpp src/roomart/roomart.h src/roomart/sprites.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Itools $(INC_TEST) -Isrc/roomart -Isrc/roomview -c $< -o $@

build/tests/t-roomart: build/tests/t-roomart.o build/tests/obj/roomart.o \
                        build/tests/obj/roomview.o \
                        build/tests/obj/session.o build/tests/obj/sim.o \
                        build/tests/obj/snapshot.o build/tests/obj/input.o \
                        build/tests/obj/level.o build/tools/obj/room_parse.o
	@mkdir -p build/tests
	g++ $^ -o $@

# M3y (D241): the fuzz test links the roomview module (the bound and the
# frame) beside the session objects it plays — the t-roomview link line's
# shape: no platform object, no Vulkan.
build/tests/t-fuzz.o: tests/t-fuzz.cpp src/roomview/roomview.h
	@mkdir -p build/tests
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Itools $(INC_TEST) -Isrc/roomview -c $< -o $@

build/tests/t-fuzz: build/tests/t-fuzz.o build/tests/obj/roomview.o \
                    build/tests/obj/session.o build/tests/obj/sim.o \
                    build/tests/obj/snapshot.o build/tests/obj/input.o \
                    build/tests/obj/level.o build/tools/obj/room_parse.o
	@mkdir -p build/tests
	g++ $^ -o $@

# M4e (D252): the test objects do not list the headers they include (the
# t-roomview rule's shape), so a header change would not rebuild them. This
# recipe-less rule adds the dependency: the compile rules above keep the
# commands, and make merges the prerequisites of both rules.
TEST_HDRS := $(wildcard src/*/*.h src/platform/*/*.h tools/*.h)
# What holds a Session has its size built in: rebuild it when a header changes.
build/tools/obj/kitty-hash.o build/tools/obj/solve.o build/tests/t-session.o build/tests/t-fuzz.o build/tests/t-roomview.o build/tests/t-roomiso.o: $(TEST_HDRS)
# The same for the parsers and the solver in the game itself: a stale solve.o kept the old size
# of RoomSource, and the game crashed at startup on the Dell (2026-12-24).
$(TOOLS_ENGINE_OBJ) $(AROS_TOOLS_ENGINE_OBJ): $(TEST_HDRS)
# The same for the test programs built for AROS: a stale object there passed the lint and
# failed on the Dell (2026-12-24).
build/aros-m2/obj/goalfield.o \
build/aros-m2/obj/input.o \
build/aros-m2/obj/kitty-hash.o \
build/aros-m2/obj/level.o \
build/aros-m2/obj/room_parse.o \
build/aros-m2/obj/session.o \
build/aros-m2/obj/sim.o \
build/aros-m2/obj/snapshot.o \
build/aros-m2/obj/solve.o \
build/aros-m2/obj/t-input.o \
build/aros-m2/obj/t-level.o \
build/aros-m2/obj/t-sim.o \
build/aros-m2/obj/t-snapshot.o \
build/aros-m3a/obj/flowfield.o \
build/aros-m3a/obj/fs.o \
build/aros-m3a/obj/goalfield.o \
build/aros-m3a/obj/input.o \
build/aros-m3a/obj/level.o \
build/aros-m3a/obj/room_parse.o \
build/aros-m3a/obj/save.o \
build/aros-m3a/obj/session.o \
build/aros-m3a/obj/sim.o \
build/aros-m3a/obj/snapshot.o \
build/aros-m3a/obj/solve.o \
build/aros-m3a/obj/t-flowfield.o \
build/aros-m3a/obj/t-save.o \
build/aros-m3d/obj/flowfield.o \
build/aros-m3d/obj/fs.o \
build/aros-m3d/obj/goalfield.o \
build/aros-m3d/obj/hub.o \
build/aros-m3d/obj/hub_parse.o \
build/aros-m3d/obj/input.o \
build/aros-m3d/obj/level.o \
build/aros-m3d/obj/room_parse.o \
build/aros-m3d/obj/session.o \
build/aros-m3d/obj/sim.o \
build/aros-m3d/obj/snapshot.o \
build/aros-m3d/obj/solve.o \
build/aros-m3d/obj/t-hub.o \
build/aros-m3e/obj/fs.o \
build/aros-m3e/obj/goalfield.o \
build/aros-m3e/obj/input.o \
build/aros-m3e/obj/level.o \
build/aros-m3e/obj/room_parse.o \
build/aros-m3e/obj/seq.o \
build/aros-m3e/obj/seq_parse.o \
build/aros-m3e/obj/session.o \
build/aros-m3e/obj/sim.o \
build/aros-m3e/obj/snapshot.o \
build/aros-m3e/obj/solve.o \
build/aros-m3e/obj/t-seq.o \
build/aros-m3f/obj/fs.o \
build/aros-m3f/obj/look.o \
build/aros-m3f/obj/look_parse.o \
build/aros-m3f/obj/pal_parse.o \
build/aros-m3f/obj/t-look.o \
build/aros-m4a/obj/input.o \
build/aros-m4a/obj/level.o \
build/aros-m4a/obj/room_parse.o \
build/aros-m4a/obj/session.o \
build/aros-m4a/obj/sim.o \
build/aros-m4a/obj/snapshot.o \
build/aros-m4a/obj/t-session.o: $(TEST_HDRS)
$(addsuffix .o,$(TESTS)) build/tests/obj/sim.o build/tests/obj/snapshot.o \
build/tests/obj/input.o build/tests/obj/level.o build/tests/obj/session.o \
build/tests/obj/flowfield.o build/tests/obj/hub.o build/tests/obj/roomview.o build/tests/obj/roomiso.o build/tests/obj/roomart.o: $(TEST_HDRS)

# M3r (D209): the splash test links splash.o — no platform object, no Vulkan:
# the .ksplash decoder is pure data.
build/tests/obj/splash.o: src/ui/splash.cpp src/include/splash.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/t-splash.o: tests/t-splash.cpp src/include/splash.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Itools $(INC_TEST) -c $< -o $@

build/tests/t-splash: build/tests/t-splash.o build/tests/obj/splash.o
	@mkdir -p build/tests
	g++ $^ -o $@

# M3t (D219): the off-palette test links the checker, the .ksplash decoder it
# calls, the look module (pal_encode for the record hash) and the .kpal parser
# — no platform object, no Vulkan: the checker is pure host code (t-look's
# link line's shape).
build/tests/t-palcheck: build/tests/t-palcheck.o build/tools/obj/pal_check.o \
                        build/tests/obj/splash.o build/tests/obj/look.o \
                        build/tools/obj/pal_parse.o
	@mkdir -p build/tests
	g++ $^ -o $@

# M3s (D215): the assets test links assets.o and placeholder.o — no platform
# object, no Vulkan: the .kskin loader and the placeholder are pure data.
build/tests/obj/assets.o: src/assets/assets.cpp src/include/assets.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/obj/placeholder.o: src/assets/placeholder.cpp src/include/assets.h
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/t-assets.o: tests/t-assets.cpp src/include/assets.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Itools $(INC_TEST) -c $< -o $@

build/tests/t-assets: build/tests/t-assets.o build/tests/obj/assets.o build/tests/obj/placeholder.o
	@mkdir -p build/tests
	g++ $^ -o $@

# M3h (D156): the .kpal grammar object and the kitty-pal tool, in
# kitty-look's shape (pl_write_file through the platform object, the parser,
# and the look module the record and its checks live in).
build/tools/obj/pal_parse.o: tools/pal_parse.cpp tools/pal_parse.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror -Itools $(INC_SIM) -c $< -o $@

# M3t (D217): the off-palette checker, a host object beside the .kpal grammar
# (additive; kitty-pal --check and t-palcheck link it, with splash.o for the
# .ksplash decoder pal_check_splash calls).
build/tools/obj/pal_check.o: tools/pal_check.cpp tools/pal_check.h src/include/look.h src/include/splash.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror -Itools $(INC_SIM) -c $< -o $@

build/tools/obj/kitty-pal.o: tools/kitty-pal.cpp tools/pal_parse.h src/include/look.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror -Itools $(INC_SIM) -c $< -o $@

build/tests/obj/save.o: src/save/save.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/tests/obj/fs.o: src/platform/linux/fs.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_LINUX) -c $< -o $@

build/tests/obj/bench.o: src/benchmark/bench.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_BENCH) -c $< -o $@

build/tests/obj/plat.o: src/platform/linux/plat.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_LINUX) -c $< -o $@

build/tests/obj/rt_fmt.o: src/platform/rt/rt_fmt.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) -fno-stack-protector $(INC_RT) -c $< -o $@

build/tests/t-%.o: tests/t-%.cpp
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Itools $(INC_TEST) -c $< -o $@

build/tests/t-vkresult: build/tests/t-vkresult.o build/tests/obj/vk_ctx.o
	g++ $^ -o $@ -lvulkan -Wl,--as-needed

build/tests/t-tier: build/tests/t-tier.o build/tests/obj/tier.o
	g++ $^ -o $@

build/tests/t-selftest: build/tests/t-selftest.o build/tests/obj/selftest.o
	g++ $^ -o $@

build/tests/t-pacing: build/tests/t-pacing.o
	g++ $^ -o $@

build/tests/t-guru: build/tests/t-guru.o build/tests/obj/guru.o build/tests/obj/plat.o build/tests/obj/rt_fmt.o
	g++ $^ -o $@ $(LIBS) -Wl,--as-needed

build/tests/t-rtfmt: build/tests/t-rtfmt.o build/tests/obj/rt_fmt.o
	g++ $^ -o $@

build/tests/t-sim: build/tests/t-sim.o build/tests/obj/sim.o
	g++ $^ -o $@

build/tests/t-snapshot: build/tests/t-snapshot.o build/tests/obj/snapshot.o build/tests/obj/sim.o
	g++ $^ -o $@

build/tests/t-input: build/tests/t-input.o build/tests/obj/input.o
	g++ $^ -o $@

build/tests/t-level: build/tests/t-level.o build/tools/obj/solve.o build/tools/obj/goalfield.o build/tools/obj/room_parse.o build/tests/obj/level.o build/tests/obj/sim.o build/tests/obj/session.o build/tests/obj/snapshot.o build/tests/obj/input.o
	@mkdir -p build/tests
	g++ $^ -o $@

build/tests/t-flowfield: build/tests/t-flowfield.o build/tests/obj/flowfield.o build/tools/obj/solve.o build/tools/obj/goalfield.o build/tools/obj/room_parse.o build/tests/obj/level.o build/tests/obj/sim.o build/tests/obj/session.o build/tests/obj/snapshot.o build/tests/obj/input.o
	@mkdir -p build/tests
	g++ $^ -o $@

build/tests/t-save: build/tests/t-save.o build/tests/obj/save.o build/tests/obj/fs.o
	@mkdir -p build/tests
	g++ $^ -o $@

# M4a (D121): the session owns the arena; t-session links it with the snapshot
# and level objects it drives.
build/tests/obj/session.o: src/session/session.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_SESSION) -fwrapv -c $< -o $@

build/tests/t-session.o: tests/t-session.cpp src/session/session.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Itools $(INC_SESSION) -c $< -o $@

build/tests/t-session: build/tests/t-session.o build/tests/obj/session.o \
                       build/tests/obj/sim.o build/tests/obj/snapshot.o \
                       build/tests/obj/input.o build/tests/obj/level.o \
                       build/tools/obj/room_parse.o
	@mkdir -p build/tests
	g++ $^ -o $@

# M3d (D139): the hub test. It links the flowfield and the room/hub parsers
# beside the level objects lv_world_from_room lives in (t-flowfield's set).
build/tests/t-hub: build/tests/t-hub.o build/tests/obj/hub.o build/tools/obj/hub_parse.o \
                   build/tests/obj/flowfield.o build/tools/obj/solve.o \
                   build/tools/obj/goalfield.o build/tools/obj/room_parse.o \
                   build/tests/obj/level.o build/tests/obj/sim.o \
                   build/tests/obj/session.o build/tests/obj/snapshot.o \
                   build/tests/obj/input.o build/tests/obj/fs.o

# M3e (D144): the cutscene test. It links the sequence player and its parser
# beside the level objects lv_world_from_room/lv_replay live in (t-hub's set,
# minus the hub's own flowfield reader).
build/tests/t-seq.o: tests/t-seq.cpp src/include/seq.h tools/seq_parse.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Itools $(INC_SIM) -c $< -o $@

build/tests/t-seq: build/tests/t-seq.o build/tests/obj/seq.o build/tools/obj/seq_parse.o \
                   build/tools/obj/solve.o build/tools/obj/goalfield.o \
                   build/tools/obj/room_parse.o build/tests/obj/level.o \
                   build/tests/obj/sim.o build/tests/obj/session.o \
                   build/tests/obj/snapshot.o build/tests/obj/input.o \
                   build/tests/obj/fs.o
	@mkdir -p build/tests
	g++ $^ -o $@

# M3f (D149): the look test. It links the look module, its parser and fs.o
# (for the Guru capture's pl_make_dir); nothing else, and nothing from the sim.
build/tests/t-look.o: tests/t-look.cpp src/include/look.h tools/look_parse.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -g -Wall -Wextra -Werror -Itools $(INC_TEST) -c $< -o $@

build/tests/t-look: build/tests/t-look.o build/tests/obj/look.o build/tools/obj/look_parse.o \
                    build/tools/obj/pal_parse.o build/tests/obj/fs.o
	@mkdir -p build/tests
	g++ $^ -o $@

build/tests/t-trap: build/tests/t-trap.o build/tests/obj/plat.o build/tests/obj/rt_fmt.o
	g++ $^ -o $@ $(LIBS) -Wl,--as-needed

build/tests/t-modplay: build/tests/t-modplay.o build/tests/obj/modplay.o build/tests/obj/audio.o \
                       build/tests/obj/guru.o build/tests/obj/plat.o \
                       build/tests/obj/rt_fmt.o
	g++ $^ -o $@ $(LIBS) -Wl,--as-needed

tests: $(TESTS)

test: $(TESTS)
	@f=0; \
	for t in t-modplay t-vkresult t-tier t-selftest t-pacing t-guru t-rtfmt t-sim t-snapshot t-input t-level t-flowfield t-save t-session t-hub t-seq t-look t-settings t-menu t-boing t-dig t-screens t-clicks t-beam t-copper t-splash t-assets t-palcheck t-roomview t-roomiso t-roomart t-fuzz; do \
	  if [ "$$t" = t-modplay ]; then build/tests/$$t tests/fixtures/test.mod > build/tests/$$t.log 2>&1; else build/tests/$$t > build/tests/$$t.log 2>&1; fi; \
	  rc=$$?; echo "$$t rc=$$rc"; [ $$rc = 0 ] || f=1; \
	done; exit $$f

# Every gate side by side, on the committed state (HEAD): the check before a push.
gates:
	tools/gates.sh

# M2 preparation: cross-compile M1's modules for AROS x86-64 on a host that
# has the toolchain (the lane's `make aros` is the full gate; this catches a
# portability regression in any host commit first). Env-only toolchain,
# nothing outside its own output dir. Not part of all/linux/tests/test.
m1-crosscheck:
	tests/aros/m1-crosscheck.sh

# M2 (D100): regenerate the replay corpus (per-room solver logs + Linux hashes
# with the D102 stamp). Deterministic: a second run is byte-identical.
replays: tools
	tests/m2/gen_replays.sh

# M2 (D101): the AROS M2 harness — kitty-hash and the four t-* binaries built
# for AROS with exactly the flags `make aros` uses for the M1 modules, each
# gated by aros-gate (REL/AROS/1, 0 UND GLOBAL, r12=0). Depends on
# aros-precheck: without the provisioned SDK it stops BLOCKED, never worked
# around. Not part of all/linux/tests/test.
AROS_M2_BINS := build/aros-m2/kitty-hash build/aros-m2/t-sim build/aros-m2/t-snapshot \
                build/aros-m2/t-input build/aros-m2/t-level

build/aros-m2/obj/sim.o: src/sim/sim.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m2/obj/snapshot.o: src/snapshot/snapshot.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m2/obj/input.o: src/input/input.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m2/obj/level.o: src/level/level.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m2/obj/room_parse.o: tools/room_parse.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m2/obj/solve.o: tools/solve.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SESSION) -fwrapv -c $< -o $@

build/aros-m2/obj/goalfield.o: tools/goalfield.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m2/obj/kitty-hash.o: tools/kitty-hash.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SESSION) -fwrapv -c $< -o $@

build/aros-m2/obj/session.o: src/session/session.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SESSION) -fwrapv -MMD -MP -c $< -o $@

build/aros-m2/obj/t-sim.o: tests/t-sim.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m2/obj/t-snapshot.o: tests/t-snapshot.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m2/obj/t-input.o: tests/t-input.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m2/obj/t-level.o: tests/t-level.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

AROS_M2_LINK = @PATH="$(AROS_COLLECT_AROS_DIR):$$PATH" $(AROS_CXX) $(AROS_TARGET_CFLAGS) \
	--sysroot=$(AROS_SYSROOT) $(1) -o $(2)

build/aros-m2/t-sim: build/aros-m2/obj/t-sim.o build/aros-m2/obj/sim.o | aros-precheck
	@mkdir -p $(dir $@)
	$(call AROS_M2_LINK,$^,$@)
	$(aros-gate)

build/aros-m2/t-snapshot: build/aros-m2/obj/t-snapshot.o build/aros-m2/obj/snapshot.o build/aros-m2/obj/sim.o | aros-precheck
	@mkdir -p $(dir $@)
	$(call AROS_M2_LINK,$^,$@)
	$(aros-gate)

build/aros-m2/t-input: build/aros-m2/obj/t-input.o build/aros-m2/obj/input.o | aros-precheck
	@mkdir -p $(dir $@)
	$(call AROS_M2_LINK,$^,$@)
	$(aros-gate)

build/aros-m2/t-level: build/aros-m2/obj/t-level.o build/aros-m2/obj/solve.o build/aros-m2/obj/goalfield.o build/aros-m2/obj/room_parse.o build/aros-m2/obj/level.o build/aros-m2/obj/sim.o build/aros-m2/obj/session.o build/aros-m2/obj/snapshot.o build/aros-m2/obj/input.o | aros-precheck
	@mkdir -p $(dir $@)
	$(call AROS_M2_LINK,$^,$@)
	$(aros-gate)

build/aros-m2/kitty-hash: build/aros-m2/obj/kitty-hash.o build/aros-m2/obj/level.o build/aros-m2/obj/sim.o build/aros-m2/obj/session.o build/aros-m2/obj/snapshot.o build/aros-m2/obj/input.o | aros-precheck
	@mkdir -p $(dir $@)
	$(call AROS_M2_LINK,$^,$@)
	$(aros-gate)

aros-m2: $(AROS_M2_BINS)
	@for b in $(AROS_M2_BINS); do echo "aros-m2: $$b"; done
	@echo "AROS-M2 PASS"

# M3a (D110): cross-build the two new tests for AROS with the aros-m2 flags.
# Compile and link only; no guest is started in M3a.
AROS_M3A_BINS := build/aros-m3a/t-flowfield build/aros-m3a/t-save

build/aros-m3a/obj/sim.o: src/sim/sim.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3a/obj/flowfield.o: src/sim/flowfield.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3a/obj/save.o: src/save/save.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3a/obj/fs.o: src/platform/aros/fs.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3a/obj/level.o: src/level/level.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3a/obj/goalfield.o: tools/goalfield.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m3a/obj/solve.o: tools/solve.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SESSION) -fwrapv -c $< -o $@

build/aros-m3a/obj/room_parse.o: tools/room_parse.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m3a/obj/t-flowfield.o: tests/t-flowfield.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m3a/obj/t-save.o: tests/t-save.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m3a/obj/session.o: src/session/session.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SESSION) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3a/obj/snapshot.o: src/snapshot/snapshot.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3a/obj/input.o: src/input/input.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3a/t-flowfield: build/aros-m3a/obj/t-flowfield.o build/aros-m3a/obj/flowfield.o \
                            build/aros-m3a/obj/solve.o build/aros-m3a/obj/goalfield.o \
                            build/aros-m3a/obj/room_parse.o build/aros-m3a/obj/level.o \
                            build/aros-m3a/obj/sim.o build/aros-m3a/obj/session.o \
                            build/aros-m3a/obj/snapshot.o build/aros-m3a/obj/input.o | aros-precheck
	@mkdir -p $(dir $@)
	$(call AROS_M2_LINK,$^,$@)
	$(aros-gate)

build/aros-m3a/t-save: build/aros-m3a/obj/t-save.o build/aros-m3a/obj/save.o build/aros-m3a/obj/fs.o | aros-precheck
	@mkdir -p $(dir $@)
	$(call AROS_M2_LINK,$^,$@)
	$(aros-gate)

aros-m3a: $(AROS_M3A_BINS)
	@for b in $(AROS_M3A_BINS); do echo "aros-m3a: $$b"; done
	@echo "AROS-M3A PASS"

# M4a (D121): cross-build the session test for AROS with the aros-m2 flags.
# Compile and link only; no guest is started in M4a (the AROS parity run of the
# same gates is M4b, boot-granted).
AROS_M4A_BINS := build/aros-m4a/t-session

build/aros-m4a/obj/sim.o: src/sim/sim.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m4a/obj/snapshot.o: src/snapshot/snapshot.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m4a/obj/input.o: src/input/input.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m4a/obj/level.o: src/level/level.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m4a/obj/session.o: src/session/session.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SESSION) -fwrapv -MMD -MP -c $< -o $@

build/aros-m4a/obj/room_parse.o: tools/room_parse.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m4a/obj/t-session.o: tests/t-session.cpp src/session/session.h | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SESSION) -fwrapv -c $< -o $@

build/aros-m4a/t-session: build/aros-m4a/obj/t-session.o build/aros-m4a/obj/session.o \
                          build/aros-m4a/obj/sim.o build/aros-m4a/obj/snapshot.o \
                          build/aros-m4a/obj/input.o build/aros-m4a/obj/level.o \
                          build/aros-m4a/obj/room_parse.o | aros-precheck
	@mkdir -p $(dir $@)
	$(call AROS_M2_LINK,$^,$@)
	$(aros-gate)

aros-m4a: $(AROS_M4A_BINS)
	@for b in $(AROS_M4A_BINS); do echo "aros-m4a: $$b"; done
	@echo "AROS-M4A PASS"

# M3d (D139): cross-build the hub test for AROS with the aros-m2 flags.
# Compile and link only; no guest is started in M3d (a guest run is a later
# round with its own grant).
AROS_M3D_BINS := build/aros-m3d/t-hub

build/aros-m3d/obj/sim.o: src/sim/sim.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3d/obj/snapshot.o: src/snapshot/snapshot.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3d/obj/input.o: src/input/input.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3d/obj/level.o: src/level/level.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3d/obj/session.o: src/session/session.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SESSION) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3d/obj/room_parse.o: tools/room_parse.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m3d/obj/solve.o: tools/solve.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SESSION) -fwrapv -c $< -o $@

build/aros-m3d/obj/goalfield.o: tools/goalfield.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m3d/obj/flowfield.o: src/sim/flowfield.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3d/obj/hub.o: src/hub/hub.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3d/obj/hub_parse.o: tools/hub_parse.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m3d/obj/fs.o: src/platform/aros/fs.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3d/obj/t-hub.o: tests/t-hub.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m3d/t-hub: build/aros-m3d/obj/t-hub.o build/aros-m3d/obj/hub.o \
                     build/aros-m3d/obj/hub_parse.o build/aros-m3d/obj/flowfield.o \
                     build/aros-m3d/obj/solve.o build/aros-m3d/obj/goalfield.o \
                     build/aros-m3d/obj/room_parse.o build/aros-m3d/obj/level.o \
                     build/aros-m3d/obj/sim.o build/aros-m3d/obj/session.o \
                     build/aros-m3d/obj/snapshot.o build/aros-m3d/obj/input.o \
                     build/aros-m3d/obj/fs.o | aros-precheck
	@mkdir -p $(dir $@)
	$(call AROS_M2_LINK,$^,$@)
	$(aros-gate)

aros-m3d: $(AROS_M3D_BINS)
	@for b in $(AROS_M3D_BINS); do echo "aros-m3d: $$b"; done
	@echo "AROS-M3D PASS"

# M3e (D144): cross-build the cutscene test for AROS with the aros-m2 flags.
# Compile and link only; no guest is started in M3e (a guest run is a later
# round with its own grant).
AROS_M3E_BINS := build/aros-m3e/t-seq

build/aros-m3e/obj/sim.o: src/sim/sim.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3e/obj/snapshot.o: src/snapshot/snapshot.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3e/obj/input.o: src/input/input.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3e/obj/level.o: src/level/level.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3e/obj/session.o: src/session/session.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SESSION) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3e/obj/seq.o: src/seq/seq.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3e/obj/room_parse.o: tools/room_parse.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m3e/obj/solve.o: tools/solve.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SESSION) -fwrapv -c $< -o $@

build/aros-m3e/obj/goalfield.o: tools/goalfield.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m3e/obj/seq_parse.o: tools/seq_parse.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m3e/obj/fs.o: src/platform/aros/fs.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3e/obj/t-seq.o: tests/t-seq.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m3e/t-seq: build/aros-m3e/obj/t-seq.o build/aros-m3e/obj/seq.o \
                     build/aros-m3e/obj/seq_parse.o build/aros-m3e/obj/solve.o \
                     build/aros-m3e/obj/goalfield.o build/aros-m3e/obj/room_parse.o \
                     build/aros-m3e/obj/level.o build/aros-m3e/obj/sim.o \
                     build/aros-m3e/obj/session.o build/aros-m3e/obj/snapshot.o \
                     build/aros-m3e/obj/input.o build/aros-m3e/obj/fs.o | aros-precheck
	@mkdir -p $(dir $@)
	$(call AROS_M2_LINK,$^,$@)
	$(aros-gate)

aros-m3e: $(AROS_M3E_BINS)
	@for b in $(AROS_M3E_BINS); do echo "aros-m3e: $$b"; done
	@echo "AROS-M3E PASS"

# M3f (D149): cross-build the look test for AROS with the aros-m2 flags.
# Compile and link only; no guest is started in M3f (a guest run is a later
# round with its own grant, like M3d and M3e before it).
AROS_M3F_BINS := build/aros-m3f/t-look

build/aros-m3f/obj/look.o: src/look/look.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3f/obj/look_parse.o: tools/look_parse.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

# M3h (D156): the .kpal grammar cross-compiles beside the .klook one, so the
# AROS t-look links both parsers exactly as the host one does.
build/aros-m3f/obj/pal_parse.o: tools/pal_parse.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_SIM) -fwrapv -c $< -o $@

build/aros-m3f/obj/t-look.o: tests/t-look.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) -Itools $(INC_TEST) -fwrapv -c $< -o $@

build/aros-m3f/obj/fs.o: src/platform/aros/fs.cpp | aros-precheck
	@mkdir -p $(dir $@)
	$(AROS_CXX) $(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv -MMD -MP -c $< -o $@

build/aros-m3f/t-look: build/aros-m3f/obj/t-look.o build/aros-m3f/obj/look.o \
                       build/aros-m3f/obj/look_parse.o build/aros-m3f/obj/pal_parse.o \
                       build/aros-m3f/obj/fs.o | aros-precheck
	@mkdir -p $(dir $@)
	$(call AROS_M2_LINK,$^,$@)
	$(aros-gate)

aros-m3f: $(AROS_M3F_BINS)
	@for b in $(AROS_M3F_BINS); do echo "aros-m3f: $$b"; done
	@echo "AROS-M3F PASS"

tools: $(TOOLS)

build/tools/kitty-lint: tools/kitty-lint.cpp
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror tools/kitty-lint.cpp -o $@

build/tools/kitty-shaders: tools/kitty-shaders.cpp
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror tools/kitty-shaders.cpp -o $@

build/tools/obj/room_parse.o: tools/room_parse.cpp tools/room_parse.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror $(INC_SIM) -c $< -o $@

# M3d (D139): the .hub parser object, in room_parse's shape.
build/tools/obj/kitty-cc.o: tools/kitty-cc.cpp tools/goalfield.h tools/room_parse.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror -Itools $(INC_SIM) -c $< -o $@

build/tools/obj/kitty-solve.o: tools/kitty-solve.cpp
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror -Itools $(INC_SIM) -c $< -o $@

build/tools/obj/kitty-hash.o: tools/kitty-hash.cpp
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror -Itools $(INC_SESSION) -c $< -o $@

build/tools/obj/solve.o: tools/solve.cpp tools/solve.h tools/goalfield.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror -Itools $(INC_SESSION) -c $< -o $@

build/tools/obj/goalfield.o: tools/goalfield.cpp tools/goalfield.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror -Itools $(INC_SIM) -c $< -o $@

build/tools/kitty-cc: build/tools/obj/kitty-cc.o build/tools/obj/goalfield.o build/tools/obj/room_parse.o build/tests/obj/level.o build/tests/obj/sim.o
	@mkdir -p $(dir $@)
	g++ $^ -o $@

build/tools/kitty-solve: build/tools/obj/kitty-solve.o build/tools/obj/solve.o build/tools/obj/goalfield.o build/tools/obj/room_parse.o build/tests/obj/level.o build/tests/obj/sim.o build/tests/obj/session.o build/tests/obj/snapshot.o build/tests/obj/input.o
	@mkdir -p $(dir $@)
	g++ $^ -o $@

build/tools/kitty-hash: build/tools/obj/kitty-hash.o build/tests/obj/level.o build/tests/obj/sim.o build/tests/obj/session.o build/tests/obj/snapshot.o build/tests/obj/input.o
	@mkdir -p $(dir $@)
	g++ $^ -o $@

# M3g (D150): kitty-look compiles data/look/*.klook to the .lookbin records the
# engine loads. It writes through pl_write_file, so it links the platform
# object that defines it (the same object build/tools/obj/plat.o's twin serves),
# and look_parse for the .klook grammar. Host tool only, like kitty-cc.
build/tools/obj/kitty-look.o: tools/kitty-look.cpp tools/look_parse.h src/include/look.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror -Itools $(INC_SIM) -c $< -o $@

build/tools/obj/plat.o: src/platform/linux/plat.cpp
	@mkdir -p $(dir $@)
	g++ $(ENGINE_FLAGS) $(RELEASE_FLAGS) $(INC_LINUX) -c $< -o $@

build/tools/kitty-look: build/tools/obj/kitty-look.o build/tools/obj/look_parse.o \
                        build/tests/obj/look.o build/tests/obj/rt_fmt.o build/tools/obj/plat.o
	@mkdir -p $(dir $@)
	g++ $^ -o $@ $(LIBS) -Wl,--as-needed

# M3h (D156): kitty-pal compiles data/pal/*.kpal to the .palbin records the
# engine loads, like kitty-look above. M3t (D218) adds the --check form, so it
# links the off-palette checker, the .ksplash decoder it calls, and the .klook
# parser it reads the profile with (additive; the compile form is unchanged).
build/tools/kitty-pal: build/tools/obj/kitty-pal.o build/tools/obj/pal_parse.o \
                       build/tools/obj/pal_check.o build/tools/obj/look_parse.o \
                       build/tests/obj/look.o build/tests/obj/splash.o \
                       build/tests/obj/rt_fmt.o build/tools/obj/plat.o
	@mkdir -p $(dir $@)
	g++ $^ -o $@ $(LIBS) -Wl,--as-needed

# M3s (D212): kitty-skin writes the built-in placeholder as a .kskin package
# and its --tall test variant. Host tool only: it links the assets loader and
# the placeholder objects (in kitty-look's shape), nothing else.
build/tools/obj/kitty-skin.o: tools/kitty-skin.cpp src/include/assets.h
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O2 -Wall -Wextra -Werror -Itools $(INC_SIM) -c $< -o $@

build/tools/kitty-skin: build/tools/obj/kitty-skin.o build/tests/obj/assets.o build/tests/obj/placeholder.o
	@mkdir -p $(dir $@)
	g++ $^ -o $@

# The compiled look profiles the engine loads (D151/D152): `make linux` depends
# on them, so a fresh tree renders with the profiles it ships.
build/look/%.lookbin: data/look/%.klook build/tools/kitty-look
	@mkdir -p $(dir $@)
	build/tools/kitty-look $< $@

# The compiled palettes the engine loads (D156/D157), in the look profiles'
# shape: `make linux` depends on the shipped one.
build/pal/%.palbin: data/pal/%.kpal build/tools/kitty-pal
	@mkdir -p $(dir $@)
	build/tools/kitty-pal $< $@

# M3t (D218): the palette gate. Builds kitty-pal and the three era palbins,
# then checks the committed splash art against each era palette and the three
# palettes against each other's System slots (art bible v2a §10, engine rev 5
# §4.13). Make stops at the first non-zero rc.
palcheck: build/tools/kitty-pal build/pal/ch1.palbin build/pal/ch2.palbin build/pal/ch3.palbin
	@build/tools/kitty-pal --check data/look/l1.klook data/pal/ch1.kpal data/splash/l1.ksplash
	@build/tools/kitty-pal --check data/look/l1.klook data/pal/ch1.kpal data/menu/l1.ksplash
	@build/tools/kitty-pal --check data/look/l2.klook data/pal/ch2.kpal data/splash/l2.ksplash
	@build/tools/kitty-pal --check data/look/l2.klook data/pal/ch2.kpal data/menu/l2.ksplash
	@build/tools/kitty-pal --check data/look/l3.klook data/pal/ch3.kpal data/splash/l3.ksplash
	@build/tools/kitty-pal --check data/look/l3.klook data/pal/ch3.kpal data/menu/l3.ksplash
	@build/tools/kitty-pal --system data/pal/ch1.kpal data/pal/ch2.kpal data/pal/ch3.kpal data/pal/ch4.kpal data/pal/ch5.kpal

shaders: build/tools/kitty-shaders
	@mkdir -p build/spv
	build/tools/kitty-shaders shaders build/spv

$(SHADERS): shaders
	@true

test-ubsan:
	@mkdir -p build/tests-ubsan/obj
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover $(INC_AUDIO) -c src/audio/modplay.cpp -o build/tests-ubsan/obj/modplay.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover $(INC_AUDIO) -c src/audio/audio.cpp -o build/tests-ubsan/obj/audio.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover $(INC_GURU) -c src/guru/guru.cpp -o build/tests-ubsan/obj/guru.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover $(INC_LINUX) -c src/platform/linux/plat.cpp -o build/tests-ubsan/obj/plat.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fno-stack-protector $(INC_RT) -c src/platform/rt/rt_fmt.cpp -o build/tests-ubsan/obj/rt_fmt.o
	# M1: the deterministic core gets the same UBSan job (§5.1.OV)
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/sim/sim.cpp -o build/tests-ubsan/obj/sim.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/snapshot/snapshot.cpp -o build/tests-ubsan/obj/snapshot.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/input/input.cpp -o build/tests-ubsan/obj/input.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/level/level.cpp -o build/tests-ubsan/obj/level.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/sim/flowfield.cpp -o build/tests-ubsan/obj/flowfield.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/save/save.cpp -o build/tests-ubsan/obj/save.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover $(INC_LINUX) -c src/platform/linux/fs.cpp -o build/tests-ubsan/obj/fs.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv -Itools $(INC_SIM) -c tools/goalfield.cpp -o build/tests-ubsan/obj/goalfield.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv -Itools $(INC_SESSION) -c tools/solve.cpp -o build/tests-ubsan/obj/solve.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SESSION) -c src/session/session.cpp -o build/tests-ubsan/obj/session.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv -Itools $(INC_SIM) -c tools/room_parse.cpp -o build/tests-ubsan/obj/room_parse.o
	# M3d (D139): the hub simulation and its parser get the same UBSan job
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/hub/hub.cpp -o build/tests-ubsan/obj/hub.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c tools/hub_parse.cpp -o build/tests-ubsan/obj/hub_parse.o
	# M3e (D144): the sequence player and its parser get the same UBSan job
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/seq/seq.cpp -o build/tests-ubsan/obj/seq.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv -Itools $(INC_SIM) -c tools/seq_parse.cpp -o build/tests-ubsan/obj/seq_parse.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover $(INC_TEST) -c tests/t-modplay.cpp -o build/tests-ubsan/t-modplay.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Itools $(INC_TEST) -c tests/t-sim.cpp -o build/tests-ubsan/t-sim.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Itools $(INC_TEST) -c tests/t-flowfield.cpp -o build/tests-ubsan/t-flowfield.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover $(INC_TEST) -c tests/t-save.cpp -o build/tests-ubsan/t-save.o
	g++ build/tests-ubsan/t-modplay.o $(UBSAN_ENGINE) -o build/tests-ubsan/t-modplay \
	    -fsanitize=undefined -fno-sanitize-recover $(LIBS) -Wl,--as-needed
	g++ build/tests-ubsan/t-sim.o build/tests-ubsan/obj/sim.o build/tests-ubsan/obj/snapshot.o \
	    build/tests-ubsan/obj/input.o build/tests-ubsan/obj/level.o -o build/tests-ubsan/t-sim \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	g++ build/tests-ubsan/t-flowfield.o build/tests-ubsan/obj/flowfield.o \
	    build/tests-ubsan/obj/solve.o build/tests-ubsan/obj/goalfield.o \
	    build/tests-ubsan/obj/room_parse.o build/tests-ubsan/obj/level.o \
	    build/tests-ubsan/obj/sim.o build/tests-ubsan/obj/session.o \
	    build/tests-ubsan/obj/snapshot.o build/tests-ubsan/obj/input.o -o build/tests-ubsan/t-flowfield \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	g++ build/tests-ubsan/t-save.o build/tests-ubsan/obj/save.o build/tests-ubsan/obj/fs.o \
	    -o build/tests-ubsan/t-save \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Itools $(INC_TEST) \
	    -c tests/t-hub.cpp -o build/tests-ubsan/t-hub.o
	g++ build/tests-ubsan/t-hub.o build/tests-ubsan/obj/hub.o build/tests-ubsan/obj/hub_parse.o \
	    build/tests-ubsan/obj/flowfield.o build/tests-ubsan/obj/solve.o build/tests-ubsan/obj/goalfield.o \
	    build/tests-ubsan/obj/room_parse.o build/tests-ubsan/obj/level.o build/tests-ubsan/obj/sim.o \
	    build/tests-ubsan/obj/session.o build/tests-ubsan/obj/snapshot.o build/tests-ubsan/obj/input.o \
	    build/tests-ubsan/obj/fs.o -o build/tests-ubsan/t-hub \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	# M3e (D144): the cutscene test, built and run under the same UBSan job
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Itools $(INC_TEST) \
	    -c tests/t-seq.cpp -o build/tests-ubsan/t-seq.o
	g++ build/tests-ubsan/t-seq.o build/tests-ubsan/obj/seq.o build/tests-ubsan/obj/seq_parse.o \
	    build/tests-ubsan/obj/solve.o build/tests-ubsan/obj/goalfield.o \
	    build/tests-ubsan/obj/room_parse.o build/tests-ubsan/obj/level.o \
	    build/tests-ubsan/obj/sim.o build/tests-ubsan/obj/session.o \
	    build/tests-ubsan/obj/snapshot.o build/tests-ubsan/obj/input.o \
	    build/tests-ubsan/obj/fs.o -o build/tests-ubsan/t-seq \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	# M3f (D149): the look module, its parser and its test get the same UBSan job
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/look/look.cpp \
	    -o build/tests-ubsan/obj/look.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -fwrapv -Itools $(INC_SIM) \
	    -c tools/look_parse.cpp -o build/tests-ubsan/obj/look_parse.o
	# M3h (D156): the .kpal grammar gets the same UBSan job the .klook one does.
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -fwrapv -Itools $(INC_SIM) \
	    -c tools/pal_parse.cpp -o build/tests-ubsan/obj/pal_parse.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Itools $(INC_TEST) \
	    -c tests/t-look.cpp -o build/tests-ubsan/t-look.o
	g++ build/tests-ubsan/t-look.o build/tests-ubsan/obj/look.o build/tests-ubsan/obj/look_parse.o \
	    build/tests-ubsan/obj/pal_parse.o build/tests-ubsan/obj/fs.o -o build/tests-ubsan/t-look \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	# M3n (D183/D186): the settings module and its test get the same UBSan job
	# the look one does — the parse is pure string work and the test drives it
	# through every accepted and refused value.
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/settings/settings.cpp \
	    -o build/tests-ubsan/obj/settings.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -fwrapv -Itools $(INC_TEST) \
	    -c tests/t-settings.cpp -o build/tests-ubsan/t-settings.o
	g++ build/tests-ubsan/t-settings.o build/tests-ubsan/obj/settings.o build/tests-ubsan/obj/look.o \
	    build/tests-ubsan/obj/look_parse.o -o build/tests-ubsan/t-settings \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	# M3o (D192): the menu test under UBSan — font, menu and settings are pure,
	# so they link with no platform object and no Vulkan.
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/ui/font.cpp \
	    -o build/tests-ubsan/obj/font.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/ui/menu.cpp \
	    -o build/tests-ubsan/obj/menu.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/ui/story.cpp \
	    -o build/tests-ubsan/obj/story.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/ui/story_later.cpp \
	    -o build/tests-ubsan/obj/story_later.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/ui/type.cpp \
	    -o build/tests-ubsan/obj/type.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Itools $(INC_TEST) \
	    -c tests/t-menu.cpp -o build/tests-ubsan/t-menu.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/disk/boing.cpp \
	    -o build/tests-ubsan/obj/boing.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Isrc/disk $(INC_TEST) \
	    tests/t-boing.cpp build/tests-ubsan/obj/boing.o build/tests-ubsan/obj/font.o build/tests-ubsan/obj/menu.o \
	    build/tests-ubsan/obj/settings.o -o build/tests-ubsan/t-boing
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/disk/dig.cpp \
	    -o build/tests-ubsan/obj/dig.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Isrc/disk $(INC_TEST) \
	    tests/t-dig.cpp build/tests-ubsan/obj/dig.o build/tests-ubsan/obj/font.o build/tests-ubsan/obj/menu.o \
	    build/tests-ubsan/obj/settings.o -o build/tests-ubsan/t-dig
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/disk/screens.cpp \
	    -o build/tests-ubsan/obj/screens.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/disk/screens_hint.cpp \
	    -o build/tests-ubsan/obj/screens_hint.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Isrc/disk $(INC_TEST) \
	    tests/t-screens.cpp build/tests-ubsan/obj/screens.o build/tests-ubsan/obj/screens_hint.o build/tests-ubsan/obj/font.o build/tests-ubsan/obj/menu.o \
	    build/tests-ubsan/obj/settings.o -o build/tests-ubsan/t-screens
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/disk/clicks.cpp \
	    -o build/tests-ubsan/obj/clicks.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Isrc/disk $(INC_TEST) \
	    tests/t-clicks.cpp build/tests-ubsan/obj/clicks.o build/tests-ubsan/obj/font.o build/tests-ubsan/obj/menu.o \
	    build/tests-ubsan/obj/settings.o -o build/tests-ubsan/t-clicks
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/disk/beam.cpp \
	    -o build/tests-ubsan/obj/beam.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Isrc/disk $(INC_TEST) \
	    tests/t-beam.cpp build/tests-ubsan/obj/beam.o build/tests-ubsan/obj/font.o build/tests-ubsan/obj/menu.o \
	    build/tests-ubsan/obj/settings.o -o build/tests-ubsan/t-beam
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/disk/copper.cpp \
	    -o build/tests-ubsan/obj/copper.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Isrc/disk $(INC_TEST) \
	    tests/t-copper.cpp build/tests-ubsan/obj/copper.o build/tests-ubsan/obj/font.o build/tests-ubsan/obj/menu.o \
	    build/tests-ubsan/obj/settings.o -o build/tests-ubsan/t-copper
	g++ build/tests-ubsan/t-menu.o build/tests-ubsan/obj/font.o build/tests-ubsan/obj/menu.o build/tests-ubsan/obj/story.o build/tests-ubsan/obj/story_later.o build/tests-ubsan/obj/type.o \
	    build/tests-ubsan/obj/settings.o -o build/tests-ubsan/t-menu \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	# M3r (D209): the splash decoder under UBSan — pure data, so it links with
	# no platform object and no Vulkan.
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/ui/splash.cpp \
	    -o build/tests-ubsan/obj/splash.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Itools $(INC_TEST) \
	    -c tests/t-splash.cpp -o build/tests-ubsan/t-splash.o
	g++ build/tests-ubsan/t-splash.o build/tests-ubsan/obj/splash.o -o build/tests-ubsan/t-splash \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	# M3s (D215): the assets loader and the placeholder under UBSan — pure
	# data, so they link with no platform object and no Vulkan, and the test
	# runs right here (the run lines below stay as they are).
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/assets/assets.cpp \
	    -o build/tests-ubsan/obj/assets.o
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_SIM) -c src/assets/placeholder.cpp \
	    -o build/tests-ubsan/obj/placeholder.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Itools $(INC_TEST) \
	    -c tests/t-assets.cpp -o build/tests-ubsan/t-assets.o
	g++ build/tests-ubsan/t-assets.o build/tests-ubsan/obj/assets.o build/tests-ubsan/obj/placeholder.o \
	    -o build/tests-ubsan/t-assets \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	# M3t (D219): the off-palette checker and its test under UBSan — pure host
	# code, so they link with no platform object and no Vulkan (the look, .kpal
	# and .ksplash objects the t-look and t-splash blocks above already built).
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -fwrapv -Itools $(INC_SIM) \
	    -c tools/pal_check.cpp -o build/tests-ubsan/obj/pal_check.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -Itools $(INC_TEST) \
	    -c tests/t-palcheck.cpp -o build/tests-ubsan/t-palcheck.o
	g++ build/tests-ubsan/t-palcheck.o build/tests-ubsan/obj/pal_check.o \
	    build/tests-ubsan/obj/splash.o build/tests-ubsan/obj/look.o \
	    build/tests-ubsan/obj/pal_parse.o -o build/tests-ubsan/t-palcheck \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	# M3w (D236): the roomview module and its test under UBSan — pure, so they
	# link with no platform object and no Vulkan (the session, level and parser
	# objects the t-flowfield block above already built).
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_ROOMVIEW) -c src/roomview/roomview.cpp \
	    -o build/tests-ubsan/obj/roomview.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -fwrapv -Itools $(INC_TEST) \
	    -Isrc/roomview -c tests/t-roomview.cpp -o build/tests-ubsan/t-roomview.o
	g++ build/tests-ubsan/t-roomview.o build/tests-ubsan/obj/roomview.o \
	    build/tests-ubsan/obj/session.o build/tests-ubsan/obj/sim.o \
	    build/tests-ubsan/obj/snapshot.o build/tests-ubsan/obj/input.o \
	    build/tests-ubsan/obj/level.o build/tests-ubsan/obj/room_parse.o \
	    -o build/tests-ubsan/t-roomview \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	# M4j (D271): the roomiso module and its test under UBSan — pure, so they
	# link with no platform object and no Vulkan (the session, level and parser
	# objects the roomview block above already built).
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_ROOMISO) -c src/roomiso/roomiso.cpp \
	    -o build/tests-ubsan/obj/roomiso.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -fwrapv -Itools $(INC_TEST) \
	    -Isrc/roomiso -c tests/t-roomiso.cpp -o build/tests-ubsan/t-roomiso.o
	g++ build/tests-ubsan/t-roomiso.o build/tests-ubsan/obj/roomiso.o build/tests-ubsan/obj/flowfield.o \
	    build/tests-ubsan/obj/hub.o build/tests-ubsan/obj/hub_parse.o \
	    build/tests-ubsan/obj/solve.o build/tests-ubsan/obj/goalfield.o \
	    build/tests-ubsan/obj/session.o build/tests-ubsan/obj/sim.o \
	    build/tests-ubsan/obj/snapshot.o build/tests-ubsan/obj/input.o \
	    build/tests-ubsan/obj/level.o build/tests-ubsan/obj/room_parse.o \
	    -o build/tests-ubsan/t-roomiso \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	# M4l (D275): the roomart module and its test under UBSan — pure, so they
	# link with no platform object and no Vulkan (the roomview, session, level
	# and parser objects the blocks above already built).
	g++ -std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror -O1 -g \
	    -fsanitize=undefined -fno-sanitize-recover -fwrapv $(INC_ROOMART) -c src/roomart/roomart.cpp \
	    -o build/tests-ubsan/obj/roomart.o
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -fwrapv -Itools $(INC_TEST) \
	    -Isrc/roomart -Isrc/roomview -c tests/t-roomart.cpp -o build/tests-ubsan/t-roomart.o
	g++ build/tests-ubsan/t-roomart.o build/tests-ubsan/obj/roomart.o \
	    build/tests-ubsan/obj/roomview.o \
	    build/tests-ubsan/obj/session.o build/tests-ubsan/obj/sim.o \
	    build/tests-ubsan/obj/snapshot.o build/tests-ubsan/obj/input.o \
	    build/tests-ubsan/obj/level.o build/tests-ubsan/obj/room_parse.o \
	    -o build/tests-ubsan/t-roomart \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	# M3y (D241): the fuzz test under UBSan — the session, roomview and parser
	# objects the blocks above already built (the t-roomview block's shape).
	g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover -fwrapv -Itools $(INC_TEST) \
	    -Isrc/roomview -c tests/t-fuzz.cpp -o build/tests-ubsan/t-fuzz.o
	g++ build/tests-ubsan/t-fuzz.o build/tests-ubsan/obj/roomview.o \
	    build/tests-ubsan/obj/session.o build/tests-ubsan/obj/sim.o \
	    build/tests-ubsan/obj/snapshot.o build/tests-ubsan/obj/input.o \
	    build/tests-ubsan/obj/level.o build/tests-ubsan/obj/room_parse.o \
	    -o build/tests-ubsan/t-fuzz \
	    -fsanitize=undefined -fno-sanitize-recover -Wl,--as-needed
	build/tests-ubsan/t-assets
	build/tests-ubsan/t-modplay tests/fixtures/test.mod
	build/tests-ubsan/t-sim
	build/tests-ubsan/t-flowfield
	build/tests-ubsan/t-save
	build/tests-ubsan/t-hub
	build/tests-ubsan/t-seq
	build/tests-ubsan/t-look
	build/tests-ubsan/t-settings
	build/tests-ubsan/t-menu
	build/tests-ubsan/t-boing
	build/tests-ubsan/t-dig
	build/tests-ubsan/t-screens
	build/tests-ubsan/t-clicks
	build/tests-ubsan/t-beam
	build/tests-ubsan/t-copper
	build/tests-ubsan/t-splash
	build/tests-ubsan/t-palcheck
	build/tests-ubsan/t-roomview
	build/tests-ubsan/t-roomiso
	build/tests-ubsan/t-roomart
	build/tests-ubsan/t-fuzz --plays 60

-include $(LINUX_OBJ:.o=.d) $(DEBUG_OBJ:.o=.d) $(ARO_OBJ:.o=.d) $(ARO_DEBUG_OBJ:.o=.d)

build/linux build/linux-debug build/tools build/tests build/tests-ubsan build/spv build/aros build/aros-debug build/aros-pkg build/aros-pkg/spv:
	@mkdir -p $@

clean:
	rm -rf build/linux build/linux-debug build/tools build/tests build/tests-ubsan build/spv build/aros build/aros-debug build/aros-pkg
