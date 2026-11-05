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
// Two players under the arcade's rules: who runs out of lives stays out while the other plays, until their Start. See CLAUDE.md, "Two players". From arcade.cpp.
bool first_is_out();
// The steps left of its countdown, 0 when it has ended.
int first_countdown();
// The gun that lands with it where it left none to land on, which only it can take, or 0.
std::uint32_t first_landing_gun();
// If there is a continue left, and taking one. Both players take from the same ones.
bool any_continue();
bool take_continue();
// The second one's last death with the first one out: the whole screen's continue, or with none left the game's Mission Failed.
void nobody_left();
// Its Start while that continue is up.
bool second_takes_big_continue();
// Where a soldier's death leaves what it leaves, and where one can come back, by who is playing: 0 or 1. False if there is no floor to go by.
bool place_of_death(std::uint32_t soldier, int* x, int* y);
bool place_to_come_back(int who, int* x, int* y);
// If the view shows that place, inside the walls it gives the player.
bool soldier_can_be_at(int x, int y);
// The heavy machine gun that a soldier out of lives leaves, for the time of a countdown. It gives its actor, or 0.
std::uint32_t drop_gun(int x, int y);
// If it is there, in view, and where.
bool gun_lying(std::uint32_t item, int* x, int* y);
// A word that keeps a gun's actor, kept up to date each step: 0 once it has gone by itself, or with the view, and this if someone took it.
constexpr std::uint32_t kGunTaken = 1u;
void gun_step(std::uint32_t word);
// The second one's drop from the sky, in place. False if there is no sheet for it, and then it is in place and must stand. by_start: it blinks for less.
bool second_drops(std::uint32_t soldier, int x, int y, bool by_start);
bool second_entering();
// From two_players.cpp. Its actor, or 0.
std::uint32_t second_soldier();
std::uint32_t second_vehicle();
// If the game can go on with the second one when the first one runs out.
bool second_plays();
bool second_holds_start();
void second_starts_anew();
// Who the view goes by: the first one, or the second one with the first one out. 0 if nobody is there.
std::uint32_t followed_soldier();
// A letter of the tall font of the player's sheet, 8 by 16 with 0x8000 where it draws, or null with no sheet. From interface.cpp.
const std::uint16_t* tall_letter(char letter);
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
// Whether art/scenery has something for this layer.
bool layer_painted(std::uint32_t regions);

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
