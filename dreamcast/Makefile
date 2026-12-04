# Chromium B.S.U. 0.9.16.1 — stage 2.3, original core + native adapters.
# Source KOS environ.sh first. No target installs into KOS or builds a demo.
.DEFAULT_GOAL := objects
DC_ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
ROOT := $(abspath $(DC_ROOT)/..)
BUILD := $(DC_ROOT)/build
GLDC := $(DC_ROOT)/vendor/GLdc
PREFIX := $(DC_ROOT)/prefix
SDL2_LIBRARY := $(PREFIX)/lib/dreamcast/libSDL2.a
SDL2_HEADERS := $(PREFIX)/include/SDL2/SDL_config.h
ifndef KOS_BASE
$(error Source KOS environ.sh or invoke dreamcast/build.sh)
endif
CXX := $(KOS_CCPLUS)
CPPFLAGS := -DHAVE_CONFIG_H -I$(DC_ROOT)/include -I$(ROOT)/src \
 -I$(DC_ROOT)/build/freetype/include -I$(DC_ROOT)/vendor/freetype/include -I$(DC_ROOT)/platform -I$(DC_ROOT)/vendor/lodepng -I$(PREFIX)/include -I$(GLDC)/include -I$(PREFIX)/include/SDL2
ifneq ($(DC_TITLE_DIAG),)
CPPFLAGS += -DCHROMIUM_DC_DIAG_SKIP_TITLE_BACK
endif
ifneq ($(DC_MENU_ELECTRIC_DIAG),)
CPPFLAGS += -DCHROMIUM_DC_DIAG_SKIP_MENU_ELECTRIC
endif
ifneq ($(DC_SIDEBAR_SOLID_DIAG),)
CPPFLAGS += -DCHROMIUM_DC_DIAG_SOLID_SIDEBARS
endif
ifneq ($(DC_SIDEBAR_TEXTURE_DIAG),)
CPPFLAGS += -DCHROMIUM_DC_DIAG_TEXTURE_SIDEBARS
endif
ifneq ($(DC_STATUS_PRISM_DIAG),)
CPPFLAGS += -DCHROMIUM_DC_DIAG_STATUS_PRISMS
endif
CXXFLAGS := $(KOS_CFLAGS) $(KOS_CPPFLAGS) -O2 -fno-strict-aliasing -std=gnu++11 -fexceptions -frtti
# Explicit original modules, including the complete gameplay and original main.
MODULES := Ammo Audio AudioOpenAL Config EnemyAircraft EnemyAircraft_Boss00 \
 EnemyAircraft_Boss01 EnemyAircraft_Gnat EnemyAircraft_Omni EnemyAircraft_RayGun \
 EnemyAircraft_Straight EnemyAircraft_Tank EnemyAmmo EnemyFleet Explosions Global \
 Ground GroundMetal GroundMetalSegment GroundSea GroundSeaSegment GroundSegment \
 HeroAircraft HeroAmmo HiScore Image MainGL MainSDL MainSDL_Event MainToolkit \
 MenuGL PowerUps ScreenItem ScreenItemAdd StatusDisplay Text TextFTGL \
 textGeometryBSU textGeometryChromium main
OBJECTS := $(addprefix $(BUILD)/obj/,$(addsuffix .o,$(MODULES)))
.PHONY: objects report dependencies elf check-layout platform sdk-snapshot freetype disc cdi cdrom-probe
PLATFORM := Video Textures TexturePixels Title SphereMap Font DreamcastAudio Startup Input Telemetry BootMarker Vmu ScoreCodec
PLATFORM_OBJECTS := $(addprefix $(BUILD)/platform/,$(addsuffix .o,$(PLATFORM))) $(BUILD)/platform/lodepng.o
objects: $(OBJECTS) $(PLATFORM_OBJECTS)
$(OBJECTS) $(PLATFORM_OBJECTS): | $(SDL2_LIBRARY) $(SDL2_HEADERS)
sdk-snapshot:
	python3 $(DC_ROOT)/tools/snapshot_sdl2.py
platform: $(PLATFORM_OBJECTS)
$(BUILD)/platform/%.o: $(DC_ROOT)/platform/%.cpp $(DC_ROOT)/include/chromium-bsu-config.h
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -MMD -MP -c $< -o $@
$(BUILD)/platform/lodepng.o: $(DC_ROOT)/vendor/lodepng/lodepng.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -DLODEPNG_NO_COMPILE_ENCODER -DLODEPNG_NO_COMPILE_ANCILLARY_CHUNKS -c $< -o $@
$(BUILD)/obj/%.o: $(ROOT)/src/%.cpp $(DC_ROOT)/include/chromium-bsu-config.h
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -MMD -MP -c $< -o $@
check-layout: $(BUILD)/checks/layout.o
$(BUILD)/checks/layout.o: $(DC_ROOT)/checks/layout.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@
report:
	python3 $(DC_ROOT)/tools/compile_report.py
# Dependencies are built locally. SDL2 installs only into the project prefix.
dependencies: freetype $(SDL2_LIBRARY) $(SDL2_HEADERS)
	cmake -S $(GLDC) -B $(BUILD)/gldc -DCMAKE_TOOLCHAIN_FILE=$(GLDC)/toolchains/Dreamcast.cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo -DGLDC_FAST_MATH=OFF -DCMAKE_C_FLAGS=-fno-strict-aliasing -DBUILD_SAMPLES=OFF -DBUILD_TESTS=OFF -DCMAKE_INSTALL_PREFIX=$(PREFIX)
	cmake --build $(BUILD)/gldc --parallel 2
$(SDL2_LIBRARY) $(SDL2_HEADERS) &:
	cmake -S $(DC_ROOT)/vendor/SDL2 -B $(BUILD)/sdl2 -DCMAKE_TOOLCHAIN_FILE=$(KOS_CMAKE_TOOLCHAIN) -DCMAKE_BUILD_TYPE=Release -DSDL_OPENGL=OFF -DSDL_OPENGLES=OFF -DSDL_TESTS=OFF -DSDL_SHARED=OFF -DSDL_STATIC=ON -DCMAKE_INSTALL_PREFIX=$(PREFIX) -DCMAKE_INSTALL_LIBDIR=lib/dreamcast -DCMAKE_INSTALL_INCLUDEDIR=include
	cmake --build $(BUILD)/sdl2 --parallel 2
	DESTDIR=$(BUILD)/sdl2-install cmake --install $(BUILD)/sdl2
	mkdir -p $(PREFIX)/include $(dir $(SDL2_LIBRARY))
	cp -R $(BUILD)/sdl2-install$(PREFIX)/include/SDL2 $(PREFIX)/include/
	cp $(BUILD)/sdl2-install$(SDL2_LIBRARY) $(SDL2_LIBRARY)
ELF := $(BUILD)/chromium-bsu.elf
elf: $(ELF)
$(ELF): $(OBJECTS) $(PLATFORM_OBJECTS) $(BUILD)/gldc/libGL.a $(BUILD)/gldc/libGLU.a $(BUILD)/freetype/libfreetype.a $(SDL2_LIBRARY)
	$(CXX) $(KOS_LDFLAGS) $(CXXFLAGS) -o $@ $(OBJECTS) $(PLATFORM_OBJECTS) -Wl,--wrap=glBegin -Wl,--wrap=glBindTexture -Wl,--wrap=glBlendFunc -Wl,--wrap=glEnable -Wl,--wrap=glDisable -Wl,--wrap=glTexParameteri -Wl,--wrap=glTexImage2D -Wl,--undefined=__ZN13ScreenItemAdd10loadLevel4Ev -Wl,-Map,$(BUILD)/chromium-bsu.map -Wl,--start-group $(BUILD)/gldc/libGLU.a $(BUILD)/gldc/libGL.a $(BUILD)/freetype/libfreetype.a $(SDL2_LIBRARY) -lstdc++ $(KOS_LIBS) -Wl,--end-group
	$(KOS_SIZE) $@
freetype:
	cmake -S $(DC_ROOT)/vendor/freetype -B $(BUILD)/freetype -DCMAKE_TOOLCHAIN_FILE=$(KOS_CMAKE_TOOLCHAIN) -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF -DFT_DISABLE_ZLIB=ON -DFT_DISABLE_BZIP2=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON -DCMAKE_INSTALL_PREFIX=$(PREFIX)
	cmake --build $(BUILD)/freetype --parallel 2
-include $(OBJECTS:.o=.d) $(PLATFORM_OBJECTS:.o=.d)

disc: $(ELF)
	python3 $(DC_ROOT)/tools/build_disc.py

cdi: $(ELF)
	python3 $(DC_ROOT)/tools/build_disc.py --format cdi

CD_PROBE := $(BUILD)/diagnostics/cdrom-probe.elf
cdrom-probe: $(CD_PROBE)
$(BUILD)/diagnostics/cdrom_probe.o: $(DC_ROOT)/diagnostics/cdrom_probe.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@
$(CD_PROBE): $(BUILD)/diagnostics/cdrom_probe.o $(BUILD)/platform/BootMarker.o $(BUILD)/gldc/libGL.a
	$(CXX) $(KOS_LDFLAGS) $(CXXFLAGS) -o $@ $^ $(BUILD)/gldc/libGLU.a -lstdc++ $(KOS_LIBS)
