// Game changes live here, one file per feature, on top of the untouched recompiled game.
// Adding or editing a feature only recompiles its file and relinks, in about a second.
//
// A feature registers itself with MSA_FEATURE and can use, from its install() function:
//   msa::before(pc, fn)       run fn when the game enters the code block at pc; fn can read and
//                             change the CPU state and memory, then the original code continues.
//   msa::replace(pc, fn)      run fn instead of the guest function at pc (any function listed in
//                             game.toml as [[mod_function_hook]], which is every known function).
//   msa::read8/16/32(addr)    read guest memory (EWRAM, IWRAM, VRAM, ROM) without side effects.
//   msa::write32(addr, value) write guest EWRAM, IWRAM or VRAM without side effects.
//   and the PPU's g_ws_* providers (gba_ppu.h) and g_rom_read32_override (gba_bus.h).
//
// settings.ini, next to the exe, turns features on and off with a line in [features]. Running with
// MSA_DISABLE=name1,name2 also turns them off to compare behavior, and MSA_SETTINGS=path reads another file.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "runtime.h"
#include "runtime_arm.h"

namespace msa {

struct Feature {
    const char* name;
    // Before the game starts: set RunOptions fields. May be null.
    void (*configure)(gbarecomp::RunOptions& opts);
    // After the runtime cleared its seams: install hooks and providers. May be null.
    void (*install)();
    // At the start of every emulated frame, while it is on. May be null.
    void (*frame)(const gbarecomp::ExtendedViewFrameInfo& info);
    // Not null if it can change as the game runs, from the options menu. It installs even if it starts off, and this
    // tells it how it is then, with no machine yet, and at each change.
    void (*changed)(bool on) = nullptr;
    bool off = false;      // From settings.ini or MSA_DISABLE when the game starts, and from then on by set_feature.
    bool removed = false;  // By MSA_DISABLE: it is not there at all.
};

int register_feature(const Feature& feature);

// Called once from main(), in this order. exe is its argv[0].
void load_settings(const char* exe);
void configure_features(gbarecomp::RunOptions& opts);
// The command line with what settings.ini says for the window, ended by a null.
std::vector<char*> arguments_with_settings(int argc, char** argv);
// Where a file next to the exe is.
std::string next_to_exe(const char* name);
// A line of settings.ini, as "section.key", or empty if it is not there.
std::string setting(const char* key);
// Changes a line of settings.ini, for what reads it from now on and in the file, keeping the rest of the file as it is. That is the file
// the game read, and the one in the folder above it if it is there, as the play scripts copy that one over it at each start.
void save_setting(const char* key, const std::string& value);
// Counts those changes, for what keeps a setting in a variable.
unsigned settings_version();
// The same for a line of keybinds.ini, which the host only reads when the game starts. A test, with MSA_SETTINGS, does not write the player's: MSA_KEYBINDS=path says which file it may.
void save_keybind(const char* section, const char* name, const std::string& value);
bool feature_on(const char* name);
bool feature_exists(const char* name);
// If it can change as the game runs.
bool feature_live(const char* name);
void set_feature(const char* name, bool on);
// The interface draws on all of the canvas, also on the screens that have black around the original picture. From view.cpp.
void set_canvas_open(bool open);
// If the continue's picture is up. From arcade.cpp.
bool continue_on_screen();
// What the game's map says about a point, with Y growing up: 0 if nothing is there. From view.cpp.
std::uint16_t map_flags_at(int x, int y);

// Where a row of the view falls in a background layer: its pixel of column x is at x + x_at_zero of row world_y, in the world's
// coordinates. If wrap_width is not 0, the layer repeats that many columns from wrap_left on. False if the view is not showing
// that layer. From view.cpp.
struct ViewLayerRow {
    std::uint32_t regions;
    int x_at_zero;
    int world_y;
    int wrap_left, wrap_width;
};
bool view_layer_row(int bg, int y, ViewLayerRow* row);
// How far down the art drawn by hand goes in a column of 16 pixels of a layer, in pixels, or 0 if it has none. From scenery.cpp.
int painted_bottom(std::uint32_t regions, int column);

using BeforeFn = void (*)(std::uint32_t pc);
// Returning false declines: the CPU changes are discarded and the next feature's replacement of the same function
// runs, in the order they were installed, or else the original code.
using ReplaceFn = bool (*)(std::uint32_t pc, ArmCpuState* cpu);

void before(std::uint32_t pc, BeforeFn fn);
// first: ahead of the replacements other features make of the same function, whenever they are installed.
void replace(const char* id, std::uint32_t pc, ReplaceFn fn, bool first = false);

// For a ReplaceFn: resume the caller, like the guest's own return, which also takes the call off the runtime's
// stack of calls. A caller that never returns, as the game's main step, would otherwise fill it, and the runtime aborts.
inline void guest_return(ArmCpuState* cpu) {
    cpu->R[15] = cpu->R[14] & ~1u;
    runtime_call_should_return(cpu->R[15]);
}

std::uint8_t read8(std::uint32_t addr);
std::uint16_t read16(std::uint32_t addr);
std::uint32_t read32(std::uint32_t addr);
void write32(std::uint32_t addr, std::uint32_t value);

}  // namespace msa

#define MSA_FEATURE(ident, name, configure_fn, install_fn, frame_fn) \
    static const int ident##_registered = msa::register_feature({name, configure_fn, install_fn, frame_fn})
#define MSA_LIVE_FEATURE(ident, name, configure_fn, install_fn, frame_fn, changed_fn) \
    static const int ident##_registered = msa::register_feature({name, configure_fn, install_fn, frame_fn, changed_fn})
