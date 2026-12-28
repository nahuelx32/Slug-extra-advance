// The mission's time, as the arcade has it in the middle of the top: it counts from 60 down, and at 0 it says TIME OVER and whoever is playing dies. Feature
// mission_time, a rule of the game's modes ("Time limit" in GAME MODE).
//
// It starts anew whenever a soldier comes in, in each part and mission, and once a fight that holds the camera is over, so it is never short for who goes on. It
// stands still while nobody plays, in the pause, and from when a boss dies until the next mission, with its number in view.
//
// Measured in the player's clips of Metal Slug X, of 2026-12-23 and 2026-12-28: a number for 128 of the game's steps, the digits at 136,8 of 304 by 224, from
// yellow to a dark red and back in 32 steps once under 10, with a sound each time, and after the last of the 00, TIME OVER for 91 steps with the soldier's death and its coming back under it.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "gba_ppu.h"
#include "gba_bus.h"
#include "gba_io.h"
#include "mods.h"
#include "runtime_bus_bridge.h"

namespace {

// Kept in memory that a state brings: the steps left, with a bit that says it has started, who was in play and if the camera was held, as of the last step, and the steps of TIME OVER.
constexpr std::uint32_t kTime = 0x0200FBE0u, kStarted = 0x80000000u, kSeen = kTime + 4u, kHeld = 4u, kOver = kTime + 8u;
constexpr int kFirstNumber = 60, kStepsOfANumber = 128, kHurriesUnder = 10, kStepsOfAPulse = 32, kStepsOfTimeOver = 91;

constexpr std::uint32_t kEachStep = 0x0800315Cu, kStep = 0x03002B00u, kPlayer = 0x020048A0u, kDead = 0xBCu, kIsDead = 0x80u;
constexpr std::uint32_t kLevelManager = 0x02000100u, kState = 8u, kManagerPlays = 0x08009319u, kPartComesIn = 0x08009281u, kFreeActor = 0x080040A9u;
constexpr std::uint32_t kZoneList = 0x03004434u, kHeldList = 0x03002648u;  // The list of the camera's zones, which a script's lock changes for this one.
constexpr std::uint32_t kInvincible = 0x03002AF8u, kInvincibleBit = 0x80u;  // The game's own, which the test menu turns on.
constexpr std::uint32_t kHudCorner = 0x0200B3B6u, kHudCornerTile = 0x64u;

constexpr int kCanvasWidth = 320, kDigit = 16, kNumberX = 144, kNumberFromTop = 8, kHudTopOfTheClip = 7;
constexpr int kUnderTheGames = 20;  // The game's own panel, with the arcade's HUD off, goes as far as the middle, so the number is under it.
// TIME OVER, letter by letter, as the arcade spaces them, around the middle.
constexpr const char* kLetters = "TIMEOVER";
constexpr int kLetterX[] = {93, 108, 123, 140, 160, 177, 194, 211}, kLettersY = 104, kLettersLeft = kLetterX[0], kLettersWidth = kLetterX[7] + 16 - kLetterX[0];

bool g_on = false, g_loaded = false, g_shown = false, g_over_shown = false, g_faded = false, g_log = false;
int g_hud_down = 7, g_number_y = kNumberFromTop;
unsigned g_settings_seen = ~0u;
std::uint32_t g_last_step = ~0u;
std::uint16_t g_number[kDigit][kDigit * 2], g_sign[kDigit][kLettersWidth];
std::uint16_t g_levels[3][32];
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

int number_of(std::uint32_t left) {
    return static_cast<int>((left & ~kStarted) / kStepsOfANumber);
}

void start_anew(const char* why) {
    const std::uint32_t whole = kStarted | static_cast<std::uint32_t>((kFirstNumber + 1) * kStepsOfANumber - 1);
    if (g_log && msa::read32(kTime) != whole) std::fprintf(stderr, "[msa] time: 60 again at %d, %s\n", number_of(msa::read32(kTime)), why);
    msa::write32(kTime, whole);
}

// In the game and not dying: dropping from the sky counts.
bool in_play(int who) {
    if (who == 0) return !msa::first_is_out() && (msa::first_entering() || (msa::read8(kPlayer + kDead) & kIsDead) == 0u);
    const std::uint32_t second = msa::second_soldier();
    return second != 0u && (msa::second_entering() || (msa::read8(second + kDead) & kIsDead) == 0u);
}

// The steps since a pulse began, in the last ten numbers, or -1.
int pulse_at(std::uint32_t left) {
    if (number_of(left) >= kHurriesUnder) return -1;
    return (kStepsOfANumber - 1 - static_cast<int>(left & ~kStarted) % kStepsOfANumber) % kStepsOfAPulse;
}

void each_step(std::uint32_t) {
    const std::uint32_t step = msa::read16(kStep);
    if (!g_on || step == g_last_step) return;
    g_last_step = step;
    const std::uint32_t manager = msa::read32(kLevelManager + kState);
    if (manager == kPartComesIn) {
        msa::write32(kOver, 0u);
        msa::write32(kSeen, 0u);
        start_anew("a part begins");
        return;
    }
    if (manager != kManagerPlays || msa::room_now() != 0) return;
    if ((msa::read32(kTime) & kStarted) == 0u) start_anew("it had not started");

    std::uint32_t over = msa::read32(kOver);
    const std::uint32_t seen = (in_play(0) ? 1u : 0u) | (in_play(1) ? 2u : 0u) | (msa::read32(kZoneList) == kHeldList ? kHeld : 0u);
    const std::uint32_t before = msa::read32(kSeen);
    msa::write32(kSeen, seen);
    if (over != 0u) {
        // Whoever was playing as it ended falls, out of what it rides first, and comes back under the sign.
        for (int who = 0; who < 2; ++who) {
            const std::uint32_t dies = 0x100u << who;
            if ((over & dies) != 0u && msa::soldier_dies(who)) over &= ~dies;
        }
        ++over;
        if ((over & 0xFFu) > static_cast<std::uint32_t>(kStepsOfTimeOver)) {
            over = 0u;
            start_anew("after TIME OVER");
        }
        msa::write32(kOver, over);
        return;
    }
    if ((seen & 3u & ~before) != 0u) start_anew("a soldier comes in");
    if ((before & kHeld) != 0u && (seen & kHeld) == 0u) start_anew("a fight is over");
    if ((seen & 3u) == 0u || msa::game_waits()) return;

    const std::uint32_t left = msa::read32(kTime);
    if (pulse_at(left) == 0) msa::play_sound("time runs out", true);
    if ((left & ~kStarted) != 0u) {
        msa::write32(kTime, left - 1u);
        return;
    }
    if ((msa::read8(kInvincible) & kInvincibleBit) != 0u) {
        start_anew("invincible");
        return;
    }
    std::fprintf(stderr, "[msa] time: over\n");
    msa::write32(kOver, 1u | (in_play(0) ? 0x100u : 0u) | (in_play(1) ? 0x200u : 0u));
}

// Its digits, from their own colors to a dark red as the pulse goes: what is green goes away, and a little of the red.
void draw_number(int number, int pulse) {
    std::memset(g_number, 0, sizeof(g_number));
    const int half = kStepsOfAPulse / 2, red = pulse < 0 ? 0 : pulse <= half ? pulse : kStepsOfAPulse - pulse;
    const int digits[2] = {number / 10 % 10, number % 10};
    for (int i = 0; i < 2; ++i) {
        msa::ArtPicture picture{};
        if (!msa::art_picture("timenum", digits[i], &picture)) return;
        for (int y = 0; y < kDigit; ++y) {
            for (int x = 0; x < kDigit; ++x) {
                const int pixel = picture.pixels[y * kDigit + x];
                if ((pixel & 0x8000) == 0) continue;
                const int r = pixel & 31, g = pixel >> 5 & 31, b = pixel >> 10 & 31;
                g_number[y][i * kDigit + x] = static_cast<std::uint16_t>(0x8000 | (r - r * red / (half * 6)) | (g - g * red / half) << 5 | (b - b * red / half) << 10);
            }
        }
    }
}

void draw_sign() {
    for (int i = 0; i < 8; ++i) {
        msa::ArtPicture picture{};
        if (!msa::art_picture("big", kLetters[i] - 0x20, &picture)) return;
        for (int y = 0; y < kDigit; ++y) {
            for (int x = 0; x < kDigit; ++x) {
                const std::uint16_t pixel = picture.pixels[y * kDigit + x];
                if ((pixel & 0x8000u) != 0u) g_sign[y][kLetterX[i] - kLettersLeft + x] = pixel;
            }
        }
    }
}

void palettes_sent(std::uint32_t) {
    g_faded = false;
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
        const int added = static_cast<std::int16_t>(msa::read16(0x030020B0u + channel * 2u)) >> 8;
        g_faded = g_faded || added != 0;
        for (int level = 0; level < 32; ++level) g_levels[channel][level] = static_cast<std::uint16_t>(std::clamp(level + added, 0, 31) << (channel * 5u));
    }
}

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    if (index > 1) return g_next_painter ? g_next_painter(index - 2, y, span) : 0;
    const int row = y + gba::g_ws_native_view_top - (index == 0 ? g_number_y : kLettersY);
    if (!(index == 0 ? g_shown : g_over_shown) || row < 0 || row >= kDigit) return 1;
    span->pixels = index == 0 ? g_number[row] : g_sign[row];
    span->x = (index == 0 ? kNumberX : kLettersLeft) - gba::g_ws_native_view_left;
    span->width = index == 0 ? kDigit * 2 : kLettersWidth;
    span->key = 0;
    span->levels = g_faded ? g_levels : nullptr;
    return 1;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    g_shown = g_over_shown = false;
    if (g_settings_seen != msa::settings_version()) {
        g_settings_seen = msa::settings_version();
        const std::string words = msa::setting("hud.down");
        if (!words.empty()) g_hud_down = std::atoi(words.c_str());
    }
    g_number_y = g_hud_down - kHudTopOfTheClip + kNumberFromTop + (msa::feature_on("score") ? 0 : kUnderTheGames);
    // With the HUD, wherever that is.
    const std::uint32_t left = msa::read32(kTime);
    if (!g_loaded || (left & kStarted) == 0u || msa::read32(kLevelManager + kState) == kFreeActor || msa::room_now() != 0) return;
    if ((msa::read16(kHudCorner) & 0x3FFu) != kHudCornerTile || (gbarecomp::active_bus()->io().read16(0u) & 0x100u) == 0u) return;
    // The whole screen's continue comes in the place of TIME OVER, and the 00 stays until somebody comes in.
    const bool nobody = msa::continue_on_screen() || msa::pick_still();
    if (nobody && msa::read32(kOver) != 0u) msa::write32(kOver, 0u);
    const bool over = msa::read32(kOver) != 0u;
    draw_number(number_of(left), over || nobody || msa::game_waits() ? -1 : pulse_at(left));
    g_shown = true;
    g_over_shown = over;
}

void install() {
    msa::ArtPicture probe{};
    g_loaded = msa::art_picture("timenum", 9, &probe) && msa::art_picture("big", 0, &probe);
    g_log = std::getenv("MSA_TIME_LOG") != nullptr;
    if (!g_loaded) std::fprintf(stderr, "[msa] time: no digits, it is not there\n");
    if (!g_loaded) return;
    draw_sign();
    msa::before(kEachStep, each_step);
    msa::before(0x08003B64u, palettes_sent);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

void changed(bool on) {
    g_on = on;
    g_shown = g_over_shown = false;
}

}  // namespace

MSA_LIVE_FEATURE(mission_time, "mission_time", nullptr, install, frame, changed);
