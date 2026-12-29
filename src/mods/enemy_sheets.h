// Enemies drawn from the player's sheets in place of the GBA's frames, for japanese.cpp and natives.cpp: the files that tools/japanese.py and
// tools/natives.py write, which of their pictures goes in place of what an actor draws, and the deaths, which go on by themselves.
#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "mods.h"

namespace msa {

struct SheetCel {
    int left = 0, top = 0, width = 0, height = 0;
    // As the sheet is, to the left, and mirrored: 0 nothing, 0x8000 | RGB555.
    std::vector<std::uint16_t> pixels[2];
};

struct SheetSlot {
    std::uint32_t length = 0u;  // Of the game's wait, in halves of a step.
    std::vector<std::uint32_t> cels;
};

struct Sheet {
    std::vector<SheetCel> cels;
    std::unordered_map<std::uint32_t, SheetSlot> slots;  // By the place in the ROM that an animation's record keeps while it waits.
    std::unordered_map<std::string, std::vector<std::uint32_t>> sets;
    std::uint32_t palette = 0u;  // For the pixels that are an entry of one, 0x4000 | entry in the file.
    bool colored = false;
};

// From next to the exe. False, with the sheet empty, if it is not there or lacks one of those sets.
bool load_sheet(const char* file, std::uint32_t palette, const std::vector<std::string>& sets, Sheet* sheet);
// A copy of it in the colors of a palette, made once and then kept. The first use of a sheet puts its colors in for good, so one with several is only
// drawn from its copies, never from itself. With made, what else changes in a new copy.
Sheet& sheet_worn(const Sheet& sheet, std::uint32_t palette, void (*made)(Sheet&) = nullptr);

// The copy for the frame that a soldier of the players' is drawing: in its palette, or lit in light blue as they take a weapon. From player_art.cpp.
Sheet& soldier_worn(const Sheet& sheet, std::uint32_t actor);

// A soldier's way back into play under water, by its step, facing right, or null if they are not. From scuba.cpp.
const SheetCel* scuba_drop(std::uint32_t actor, int step);

// What goes in place of what an actor is drawing, by its animation's record, or null if the sheet has nothing for it.
const SheetCel* sheet_cel(Sheet& sheet, std::uint32_t actor);
// The same by an animation's record, for an actor with more than one, as a soldier's legs and what is over them.
const SheetCel* sheet_cel_of(Sheet& sheet, std::uint32_t record);
const SheetCel* sheet_cel(Sheet& sheet, const char* set, std::size_t index);
// The number, in its table, of the frame that an actor's animation shows as it is drawn, or -1. While a frame is shown its record keeps where that frame's
// commands start, which may be a sound or the like before it, or the loop's end that leads to it: 01 is a frame, with its number after a byte, big end
// first. Only as it is drawn: between two steps the record is past the wait that is over.
int sheet_frame(std::uint32_t actor);
Picture sheet_picture(const SheetCel& cel, bool flipped);
// The same picture all in the flat red of the game's blink, on the steps that it blinks an actor that was hit, for a sheet drawn from itself.
const SheetCel* sheet_lit(Sheet& sheet, std::uint32_t actor, const SheetCel* cel);
// A number that changes by actor and step, for what is at random.
std::uint32_t sheet_chance(std::uint32_t actor);

// How one dies: a set played once, or one played around for a while, running or not, and then the other. With stays the last picture lies there and
// blinks, and without it goes.
struct SheetDeath {
    const char* set;
    const char* then = nullptr;
    bool runs = false, stays = true, thrown = false;
    Scream scream = Scream::None;  // In place of the game's voice.
    int lies = 0;       // Its first frame on the ground, if it falls: in the air it waits at the one before.
    bool floats = false;  // Stays where it was, as one that flies and comes apart.
    bool shadow = true;
    int from = 0;  // The frame it starts at, for one that the game has already thrown through the air.
    // Killed by a bullet on its feet, it shakes for a while and stops some more of them (bodies.cpp), with so many of the set's first frames, 0 for none that does. Then
    // it goes on with the rest of the set, or with another one from a frame of that.
    int shakes = 0;
    const char* after = nullptr;
    int after_from = 0;
};
// The actor's frames are left out from here on, also once the death is over and until the game's actor goes, and the death goes on where it was. Once for each actor.
void sheet_death(Sheet& sheet, std::uint32_t actor, const SheetDeath& death);
// A set played once where it is, in the world, over nothing of the game's: smoke. Each of its frames lasts so many steps. It goes
// behind what else is drawn from pictures at that depth, or over it. With an actor to follow it stays on that one's place while that one is there.
void sheet_effect(Sheet& sheet, const char* set, int x, int y, int priority, std::uint32_t depth, int steps_a_frame, bool over = false, bool flipped = false,
                  std::uint32_t follows = 0u);
// The same in place of one of the game's explosions, which has just been made and is not drawn: on the place of what blew up, by one of its actors.
void sheet_explosion(Sheet& sheet, const char* set, std::uint32_t explosion, std::uint32_t from, int steps_a_frame);
// All of them go, as with a feature turned off.
void clear_sheet_deaths();
// Where one that runs in it is asked to, once. The hooks and the painter of the deaths go in with the first.
void install_sheets();

// If every soldier playing lies dead, for those who laugh at it.
bool nobody_stands();

}  // namespace msa
