cmake_minimum_required(VERSION 3.20)
project(MetalSlugAdvanceRecomp C CXX RC)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GBARECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/gbarecomp")
# BIOS-derived sources stay with the rest of the private generated code.
set(GBARECOMP_GENERATED_BIOS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/recomp/generated_bios"
    CACHE PATH "Locally generated BIOS recompilation sources" FORCE)

add_subdirectory("${GBARECOMP_ROOT}" gbarecomp_build EXCLUDE_FROM_ALL)

file(GLOB GAME_GENERATED_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/recomp/generated/*.cpp")

# One file per game change; see src/mods/mods.h.
file(GLOB GAME_MOD_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mods/*.cpp")

add_executable(MetalSlugAdvanceRecomp
    src/main.cpp
    src/windows/app.rc
    src/third_party/stb_vorbis.c
    ${GAME_MOD_SOURCES}
    ${GAME_GENERATED_SOURCES}
)

# -O2 turns the generated code's tail transfers into real jumps (-foptimize-sibling-calls);
# at -O1 each one stays a call and grows the host stack.
set(GAME_RECOMPILED_SOURCES ${GAME_GENERATED_SOURCES})
list(FILTER GAME_RECOMPILED_SOURCES INCLUDE REGEX "/recompiled_[0-9]+\\.cpp$")
set_source_files_properties(${GAME_RECOMPILED_SOURCES} PROPERTIES
    COMPILE_OPTIONS "-O2;-g0")

# Somebody else's: it reads the music's add-on.
set_source_files_properties(src/third_party/stb_vorbis.c PROPERTIES
    COMPILE_OPTIONS "-w;-O2;-DSTB_VORBIS_NO_PUSHDATA_API;-DSTB_VORBIS_MAX_CHANNELS=2")

target_include_directories(MetalSlugAdvanceRecomp PRIVATE
    "${GBARECOMP_ROOT}/src/armv4t"
    "${GBARECOMP_ROOT}/src/gba"
    "${GBARECOMP_ROOT}/src/runtime"
    "${GBARECOMP_ROOT}/src/debug")

target_link_libraries(MetalSlugAdvanceRecomp PRIVATE
    "-Wl,--start-group"
    gbarecomp_runtime
    gbarecomp_debug
    gbarecomp_gba
    gbarecomp_armv4t
    "-Wl,--end-group")

target_compile_definitions(MetalSlugAdvanceRecomp PRIVATE
    GBARECOMP_DEFAULT_DEBUG_PORT=19870
    GBARECOMP_WINDOW_TITLE="MetalSlugAdvanceRecomp"
    GBARECOMP_DEFAULT_GAME_CONFIG="game.toml")

target_link_options(MetalSlugAdvanceRecomp PRIVATE -Wl,--stack,16777216)
