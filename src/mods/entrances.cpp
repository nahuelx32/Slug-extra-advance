// Who a level's script brings by itself, as each fight does, comes in from outside of the view.
//
// Those are placed just past the GBA's picture, most of them by a few pixels, to walk, fly or fall into it. The view shows 40 more pixels to each side and 64 more rows, so
// they were there from one step to the next. view.cpp starts those that walk further out, where the ground goes on, and those that fall higher. The rest cannot start anywhere
// else: a tank would be past the ledge that holds it, a plane out of reach, and a fight waits for all of them. So only their picture comes in here: on the first step one is
// drawn, if it was out of the GBA's picture and is in the view, it is drawn as far to that side as it takes to be out of it, and then nearer on each step until it is in its
// place. What it makes, as its rotor, its turret or its shield, goes with it, by its parents. Prisoners, who do not walk in, come from above, as the game has others do.
//
// The place on the screen is worked out at 0x0801185C, and at 0x080118A4 it is on the stack, x at +0x3C and y at +0x40, with the actor in r8 and the frame's number in r9. Who is
// on the way in is kept in memory that a state brings, 8 bytes each: its number and one, what is left to each axis, and the step.
#include "mods.h"

#include <algorithm>
#include <climits>
#include <cstdint>

#include "gba_bus.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kPlaces = 0x08009F20u, kSpawnerPlaces = 0x0802EEFDu, kPlaceKnown = 0x080118A4u;
constexpr std::uint32_t kPartWidths = 0x083CD000u, kPartHeights = 0x083CD018u, kType = 4u, kState = 8u, kFree = 0x080040A9u, kParent = 0x14u, kFrames = 0x3Cu, kForced = 0x51u;
constexpr std::uint32_t kStackX = 0x3Cu, kStackY = 0x40u, kStackFlipX = 0x50u, kStackFlipY = 0x54u;
constexpr int kNativeWidth = 240, kNativeHeight = 160, kWidth = 320, kHeight = 224;

constexpr std::uint32_t kKept = 0x0203EB30u, kKeptSize = 8u, kWho = 0u, kLeftX = 2u, kLeftY = 4u, kStep = 6u;
constexpr std::uint32_t kBodyOf = 0xA4u, kBodyRow = 0x1Au, kCameraRow = 0x0300443Eu;
constexpr std::uint32_t kData = 0xCCu, kBodyColumn = 0x16u, kBoatSoldier = 0x0802B3BCu, kBoatStepsFallen = 0x70u;
constexpr int kBoatSoldierX = -16, kBoatDeck = 40, kBoatFallSteps = 15, kBoatPace = 3;
constexpr int kMost = 16, kNotDrawnYet = 0x4000;  // In place of what is left, until its first frame.
constexpr int kFirstSteps = 3;    // Later than this, it is one who was behind a door or a window.
constexpr int kShownBefore = 24;  // Pixels of it that the GBA's picture had from the start, at most: with more, it was meant to be there, as those that come out of a hole.
constexpr int kSideSpeed = 4, kFallSpeed = 6, kMostSteps = 24;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }
void write16(std::uint32_t address, int value) { gbarecomp::active_bus()->write16(address, static_cast<std::uint16_t>(value)); }
int now() { return static_cast<int>(msa::read16(kSteps)); }
int steps_since(int step) { return static_cast<std::int16_t>(static_cast<std::uint16_t>(now() - step)); }
std::uint32_t kept(int which) { return kKept + static_cast<std::uint32_t>(which) * kKeptSize; }

// Whether anybody is on the way in, looked at once a step, as all that is drawn asks.
int g_looked = -1;
bool g_anyone = false;

bool anyone_on_the_way() {
    if (g_looked != now()) {
        g_looked = now(), g_anyone = false;
        for (int which = 0; which < kMost; ++which) g_anyone = g_anyone || msa::read16(kept(which) + kWho) != 0u;
    }
    return g_anyone;
}

bool is_prisoner(int type) { return (type >= 0x5C && type <= 0x61) || (type >= 0xBF && type <= 0xC4); }

int free_place(int number) {
    int found = -1;
    for (int which = 0; which < kMost; ++which) {
        const int who = msa::read16(kept(which) + kWho), age = steps_since(msa::read16(kept(which) + kStep));
        if (who == number + 1) write16(kept(which) + kWho, 0);
        if (who == 0 || who == number + 1 || age < 0 || age > kFirstSteps) found = which;
    }
    return found;
}

void placed(std::uint32_t) {
    if (g_cpu.R[14] != kSpawnerPlaces || !msa::feature_on("view")) return;
    const std::uint32_t actor = g_cpu.R[5];
    const int number = msa::actor_number(actor);
    if (number < 0) return;
    const int free_one = free_place(number);
    if (free_one < 0 || msa::read8(actor + kForced) == 0u) return;
    write16(kept(free_one) + kWho, number + 1);
    write16(kept(free_one) + kLeftX, kNotDrawnYet), write16(kept(free_one) + kLeftY, 0);
    write16(kept(free_one) + kStep, now());
    g_anyone = true;
}

struct Box {
    int left = INT_MAX, right = INT_MIN, top = INT_MAX, bottom = INT_MIN;
};

// What a frame covers, on the GBA's picture.
bool box_of(std::uint32_t frame, int x, int y, bool flip_x, bool flip_y, Box* box) {
    const std::uint32_t count = frame >= 0x08000000u && frame < 0x0A000000u ? msa::read8(frame) : 0u;
    if (count == 0u || count > 0x1Fu) return false;
    for (std::uint32_t part = 0u; part < count; ++part) {
        const std::uint32_t at = frame + 2u + part * 6u, shape = msa::read8(at);
        if (shape >= 12u) return false;
        const int part_x = static_cast<std::int16_t>(msa::read8(at + 2u) << 8 | msa::read8(at + 3u)), part_y = static_cast<std::int16_t>(msa::read8(at + 4u) << 8 | msa::read8(at + 5u));
        const int width = msa::read16(kPartWidths + shape * 2u), height = msa::read16(kPartHeights + shape * 2u);
        const int left = x + (flip_x ? -part_x - width : part_x), top = y + (flip_y ? -part_y - height : part_y);
        box->left = std::min(box->left, left), box->right = std::max(box->right, left + width);
        box->top = std::min(box->top, top), box->bottom = std::max(box->bottom, top + height);
    }
    return true;
}

// How far to move its picture so that it starts out of the view, by the side of the GBA's picture it was past.
void way_in(int type, const Box& box, int* x, int* y) {
    const int left = -gba::g_ws_native_view_left, right = left + kWidth, top = -gba::g_ws_native_view_top, bottom = top + kHeight;
    if (box.right <= left || box.left >= right || box.bottom <= top || box.top >= bottom) return;  // Out of it already.
    int least = INT_MAX;
    const auto by = [&least, x, y](bool past, int to_x, int to_y) {
        const int way = std::max(std::abs(to_x), std::abs(to_y));
        if (!past || way >= least) return;
        least = way, *x = to_x, *y = to_y;
    };
    by(box.left >= kNativeWidth - kShownBefore, right - box.left, 0);
    by(box.right <= kShownBefore, left - box.right, 0);
    by(box.bottom <= kShownBefore, 0, top - box.bottom);
    by(box.top >= kNativeHeight - kShownBefore, 0, bottom - box.top);
    if (least != INT_MAX && *x != 0 && is_prisoner(type)) *x = 0, *y = top - box.bottom;
}

int nearer(int left, int speed) { return left > 0 ? std::max(left - speed, 0) : std::min(left + speed, 0); }

int speed_for(int way, int least) { return std::max(least, (std::abs(way) + kMostSteps - 1) / kMostSteps); }

// The soldiers of the first scene's boat that were not in it from the start are made at -16, 80, some 40 over its deck, and land on it to walk in from there. That is out of the GBA's
// picture and in the view, where they fell from the sky one after the other. The deck ends there, so nobody can walk on it from further out: while one falls only its picture is
// on the deck, coming in by the side at the pace it walks at, and gets to its place as it lands. The steps it has fallen for are in its data, free there.
void boat_soldier_steps(std::uint32_t) {
    const std::uint32_t at = msa::read32(g_cpu.R[0] + kData) + kBoatStepsFallen;
    if (msa::read16(at) <= kBoatFallSteps) write16(at, msa::read16(at) + 1);
}

void boat_soldier_drawn(std::uint32_t actor) {
    const std::uint32_t stack = g_cpu.R[13], body = msa::read32(actor + kBodyOf);
    const int left = kBoatFallSteps + 1 - msa::read16(msa::read32(actor + kData) + kBoatStepsFallen), over = s16(body + kBodyRow) - kBoatDeck;
    if (left <= 0 || over <= 0 || s16(body + kBodyColumn) != kBoatSoldierX) return;  // One of those that came in the boat.
    msa::write32(stack + kStackX, (msa::read32(stack + kStackX) - static_cast<std::uint32_t>(left * kBoatPace)) & 0xFFFFu);
    msa::write32(stack + kStackY, (msa::read32(stack + kStackY) + static_cast<std::uint32_t>(over)) & 0xFFFFu);
}

void place_known(std::uint32_t) {
    if (msa::read32(g_cpu.R[8] + kState) == (kBoatSoldier | 1u)) boat_soldier_drawn(g_cpu.R[8]);
    if (!anyone_on_the_way()) return;
    std::uint32_t actor = g_cpu.R[8];
    for (int up = 0; up < 3; ++up) {
        const int number = msa::actor_number(actor);
        if (number < 0) return;
        for (int which = 0; which < kMost; ++which) {
            const std::uint32_t at = kept(which);
            if (msa::read16(at + kWho) != number + 1) continue;
            int x = s16(at + kLeftX), y = s16(at + kLeftY);
            const int since = steps_since(msa::read16(at + kStep));
            const std::uint32_t stack = g_cpu.R[13];
            if (x == kNotDrawnYet) {
                if (up != 0) return;
                x = 0;
                Box box;
                const std::uint32_t frame = msa::read32(msa::read32(actor + kFrames) + (g_cpu.R[9] & 0xFFFFu) * 4u);
                if (since >= 0 && since <= kFirstSteps && box_of(frame, s16(stack + kStackX), s16(stack + kStackY), (msa::read32(stack + kStackFlipX) & 0xFFu) != 0u, (msa::read32(stack + kStackFlipY) & 0xFFu) != 0u, &box))
                    way_in(msa::read16(actor + kType), box, &x, &y);
                write16(at + kLeftX, x), write16(at + kLeftY, y);
                write16(at + kStep, now());
            } else if (since != 0) {
                // A step more. Not one after the other: it stopped being drawn, or a state from another moment.
                x = since == 1 ? nearer(x, speed_for(x, kSideSpeed)) : 0, y = since == 1 ? nearer(y, speed_for(y, kFallSpeed)) : 0;
                write16(at + kLeftX, x), write16(at + kLeftY, y);
                write16(at + kStep, now());
            }
            if (x == 0 && y == 0) {
                write16(at + kWho, 0);
                return;
            }
            msa::write32(stack + kStackX, (msa::read32(stack + kStackX) + static_cast<std::uint32_t>(x)) & 0xFFFFu);
            msa::write32(stack + kStackY, (msa::read32(stack + kStackY) + static_cast<std::uint32_t>(y)) & 0xFFFFu);
            return;
        }
        actor = msa::read32(actor + kParent);
    }
}

void install() {
    msa::before(kPlaces, placed);
    msa::before(kPlaceKnown, place_known);
    msa::before(kBoatSoldier, boat_soldier_steps);
}

}  // namespace

void msa::comes_down_to_its_place(std::uint32_t actor) {
    const int number = msa::actor_number(actor), free_one = number >= 0 && msa::feature_on("view") ? free_place(number) : -1;
    if (free_one < 0) return;
    const int row = kNativeHeight - (s16(msa::read32(actor + kBodyOf) + kBodyRow) - s16(kCameraRow));
    write16(kept(free_one) + kWho, number + 1);
    write16(kept(free_one) + kLeftX, 0), write16(kept(free_one) + kLeftY, -(row + gba::g_ws_native_view_top + kShownBefore));
    write16(kept(free_one) + kStep, now());
    g_anyone = true;
}

MSA_FEATURE(entrances, "entrances", nullptr, install, nullptr);
