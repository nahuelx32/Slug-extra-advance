// Who comes back by a continue, as the arcade has it: once Start has paid for it, the player's corner of the HUD has the soldiers' portraits, with a count from 9
// down, and who is chosen drops from the sky. Part of the arcade's rules (arcade.cpp), with their Soldier Select on. Without it, or without the player's
// hud.gif, the soldier comes back at once, as before.
//
// The two soldiers are always different ones (two_players.cpp), so one word says it all: who the first one is. With the other one playing there is only one left
// to be, and its portrait is gray. With both choosing, a side pressed by either changes both, which is how they swap. A count's end takes the one pointed at.
// The game goes on meanwhile if somebody plays, and stands still if nobody does, as under the whole screen's continue it comes after (arcade.cpp).
//
// Measured in the player's clip of Metal Slug X of 2026-12-28: each number for 64 pictures, from 9 to 1, and at 0 the soldier comes; the number at 16,8 of 304 by
// 224 and the portraits from 30 on, 26 apart, mirrored for the second one, whose count is at the right of its own.
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "gba_ppu.h"
#include "mods.h"

namespace {

// Kept in memory that a state brings. For each player: the pictures left, 0 when it is not choosing, and what its Start was for.
constexpr std::uint32_t kPick = 0x0203E260u, kPickSize = 8u, kHow = 4u, kFirstIs = 0x0203E270u, kStill = 0x0203E274u;
constexpr int kPicturesOfANumber = 64, kFirstNumber = 9, kPicturesAtZero = 2;
constexpr std::uint32_t kPlayer = 0x020048A0u, kActorData = 0xCCu;
constexpr std::uint32_t kLevelManager = 0x02000100u, kState = 8u, kManagerPlays = 0x08009319u, kPaused = 0x0300220Eu;
constexpr std::uint32_t kA = 1u, kB = 2u, kStart = 8u, kRight = 0x10u, kLeft = 0x20u;

constexpr int kCanvasWidth = 320, kSoldiers = 2, kPortraitStates = 3, kCanChoose = 0, kPointedAt = 1, kTaken = 2;
// Places of the clip, less where our HUD starts, which is 1 past the options' own number.
constexpr int kNumberX = 16, kNumberWidth = 8, kFaceX = 30, kFaceSize = 24, kFacesApart = 26, kFromTop = 8, kHudTopOfTheClip = 7;
constexpr int kWidth = kFaceX - kNumberX + kFacesApart * (kSoldiers - 1) + kFaceSize, kHeight = 24;
std::uint16_t g_picture[2][kHeight][kWidth];
bool g_showing[2] = {false, false};
bool g_loaded = false, g_faded = false, g_bright = false;
int g_hud_left = 7, g_hud_down = 7;
unsigned g_settings_seen = ~0u;
std::uint16_t g_levels[3][32];
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

std::uint32_t at(int who, std::uint32_t field = 0u) {
    return kPick + static_cast<std::uint32_t>(who) * kPickSize + field;
}

// The other one is in the game and is not choosing, so its soldier is taken for good.
bool other_plays(int who) {
    return who == 0 ? msa::second_in_game() : !msa::first_is_out() && !msa::pick_on(0) && !msa::pick_still();
}

int soldier_of(int who) {
    const int first = msa::read32(kFirstIs) != 0u ? 1 : 0;
    return who == 0 ? first : 1 - first;
}

int number_shown(int left) {
    return left > kPicturesAtZero ? (left - kPicturesAtZero - 1) / kPicturesOfANumber + 1 : 0;
}

void chosen(int who) {
    const std::uint32_t how = msa::read32(at(who, kHow));
    msa::write32(at(who), 0u);
    // With the other one playing it is who it was. Else the first one changes, also when it is out and the second one is who chose: the second one is always who the first one is not.
    if (!other_plays(who)) msa::first_becomes(msa::read32(kFirstIs));
    msa::play_sound("soldier chosen");
    std::fprintf(stderr, "[msa] pick: player %d comes as %s\n", who + 1, soldier_of(who) == 0 ? "Walter" : "Tyra");
    if (who == 0) msa::first_picked(static_cast<int>(how));
    else msa::second_picked(static_cast<int>(how));
}

void put(int who, const msa::ArtPicture& picture, int x) {
    for (int row = 0; row < picture.height && row < kHeight; ++row) {
        for (int column = 0; column < picture.width; ++column) {
            const std::uint16_t pixel = picture.pixels[row * picture.width + column];
            if ((pixel & 0x8000u) != 0u && x + column < kWidth) g_picture[who][row][x + column] = pixel;
        }
    }
}

// Walter and then Tyra, with the number on the outer side.
void draw(int who) {
    std::memset(g_picture[who], 0, sizeof(g_picture[who]));
    msa::ArtPicture picture{};
    const bool left = who == 0;
    if (msa::art_picture("picknum", number_shown(static_cast<int>(msa::read32(at(who)))), &picture)) put(who, picture, left ? 0 : kWidth - kNumberWidth);
    const bool other_has_one = other_plays(who) || msa::pick_on(1 - who);
    for (int soldier = 0; soldier < kSoldiers; ++soldier) {
        const int state = soldier == soldier_of(who) ? kPointedAt : other_has_one ? kTaken : kCanChoose;
        if (msa::art_picture("pickface", soldier * kPortraitStates + state, &picture)) put(who, picture, (left ? kFaceX - kNumberX : 0) + soldier * kFacesApart);
    }
}

void palettes_sent(std::uint32_t) {
    g_faded = false;
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
        const int added = static_cast<std::int16_t>(msa::read16(0x030020B0u + channel * 2u)) >> 8;
        g_faded = g_faded || added != 0;
        for (int level = 0; level < 32; ++level) {
            const int value = level + added;
            g_levels[channel][level] = static_cast<std::uint16_t>((value < 0 ? 0 : value > 31 ? 31 : value) << (channel * 5u));
        }
    }
}

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    if (index > 1) return g_next_painter ? g_next_painter(index - 2, y, span) : 0;
    const int row = y + gba::g_ws_native_view_top - (g_hud_down - kHudTopOfTheClip + kFromTop);
    if (!g_showing[index] || row < 0 || row >= kHeight) return 1;
    span->pixels = g_picture[index][row];
    const int left = g_hud_left + 1 + kNumberX;
    span->x = (index == 0 ? left : kCanvasWidth - left - kWidth) - gba::g_ws_native_view_left;
    span->width = kWidth;
    span->key = 0;
    span->levels = g_faded && !g_bright ? g_levels : nullptr;  // With the game standing still, and dimmed, they are what there is to look at.
    return 1;
}

// The count goes by pictures, as the game may be standing still, but not in the game's pause.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (g_settings_seen != msa::settings_version()) {
        g_settings_seen = msa::settings_version();
        const auto number = [](const char* key, int* value) {
            const std::string words = msa::setting(key);
            if (!words.empty()) *value = std::atoi(words.c_str());
        };
        number("hud.left", &g_hud_left);
        number("hud.down", &g_hud_down);
    }
    g_bright = msa::pick_still();
    for (int who = 0; who < 2; ++who) {
        g_showing[who] = false;
        const std::uint32_t left = msa::read32(at(who));
        if (left == 0u) continue;
        // With the mission won, or on the way out of the part, there is nothing left to come into: it comes with the next one, as it was pointed at.
        if (!msa::feature_on("arcade_life") || msa::game_waits()) {
            chosen(who);
            continue;
        }
        if (msa::read8(kPaused) == 0u) {
            if (left == 1u) {
                chosen(who);
                continue;
            }
            msa::write32(at(who), left - 1u);
        }
        draw(who);
        g_showing[who] = true;
    }
}

void install() {
    msa::ArtPicture probe{};
    g_loaded = msa::art_picture("pickface", kSoldiers * kPortraitStates - 1, &probe) && msa::art_picture("picknum", kFirstNumber, &probe);
    if (!g_loaded) {
        std::fprintf(stderr, "[msa] pick: no portraits, who continues comes back at once\n");
        return;
    }
    msa::before(0x08003B64u, palettes_sent);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

}  // namespace

bool msa::pick_on(int who) {
    return msa::read32(at(who)) != 0u;
}

bool msa::pick_starts(int who, int how) {
    if (!g_loaded || !msa::feature_on("soldier_pick") || !msa::feature_on("arcade_life") || msa::setting("arcade.soldier_select") == "0") return false;
    // As a boss dies or between parts it comes in with the next one, with no time to choose.
    if (msa::read32(kLevelManager + kState) != kManagerPlays || msa::game_waits()) return false;
    if (!msa::pick_on(1 - who)) msa::write32(kFirstIs, msa::read8(msa::read32(kPlayer + kActorData)) != 0u ? 1u : 0u);
    msa::write32(at(who), kFirstNumber * kPicturesOfANumber + kPicturesAtZero);
    msa::write32(at(who, kHow), static_cast<std::uint32_t>(how));
    std::fprintf(stderr, "[msa] pick: player %d chooses\n", who + 1);
    return true;
}

void msa::pick_buttons(int who, std::uint32_t fresh) {
    if (!msa::pick_on(who)) return;
    if ((fresh & (kA | kB | kStart)) != 0u) {
        chosen(who);
    } else if ((fresh & (kLeft | kRight)) != 0u && !other_plays(who)) {
        msa::write32(kFirstIs, msa::read32(kFirstIs) != 0u ? 0u : 1u);
        msa::play_sound("soldier pointed at", true);
    }
}

// The part ends: who was choosing comes in with the next one, as pointed at.
void msa::picks_end() {
    for (int who = 0; who < 2; ++who) {
        if (msa::pick_on(who)) chosen(who);
    }
}

void msa::picks_forget() {
    for (int who = 0; who < 2; ++who) msa::write32(at(who), 0u);
    msa::write32(kStill, 0u);
}

// With nobody playing the game stands still while they choose, up to the first one to come.
bool msa::pick_still() {
    return msa::read32(kStill) != 0u && (msa::pick_on(0) || msa::pick_on(1));
}

void msa::picks_hold(bool still) {
    msa::write32(kStill, still ? 1u : 0u);
}

MSA_FEATURE(soldier_pick, "soldier_pick", nullptr, install, frame);
