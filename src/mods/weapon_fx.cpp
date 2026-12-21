// The weapons' shots drawn from the player's sheet of the arcade's effects, which tools/weapon_fx.py cuts into build/weapon_fx.bin. Feature weapon_art.
// See CLAUDE.md, "The weapons' effects". Only pictures: nothing feeds the game.
//
// So far the heavy machine gun's bullet. The GBA has one frame of it, flying to the right, and turns it by itself to the angle of each bullet; the arcade
// has it drawn at each 64th of a turn. The slugs' gun fires the same one on the GBA, and in the arcade its own, the same shapes in blue.
//
// And the rocket launcher's rocket, whose frames on the GBA are the arcade's with the flame cut short, and which the GBA turns to go up or down. In the
// arcade it leaves a trail of smoke, which the GBA does not have, so that goes with the modes: msa::arcade_enemies, from shields.cpp.
//
// And the shotgun's blast, whose frames on the GBA are the arcade's with the palette of Metal Slug 5: here in the one of the first games.
//
// The laser, all of it an actor that draws its ball, each stretch of its beam and what it does to who it hits: the arcade's four colors, one a step,
// where the GBA has three, and that last one in them and with all its frames. The enemy chaser's missile, with its flame whole and its angles clean, and
// the rockets' trail. And the iron lizard, which sinks as it lands, lights its engine and leans with the ground, where the GBA has it flat with two frames.
#include <cmath>
#include <map>

#include "enemy_sheets.h"

namespace {

constexpr std::uint32_t kState = 8u, kAnimation = 0x78u, kData = 0xCCu, kRecordStart = 8u, kRecordAngle = 0x1Fu;
// What a bullet is of, in its data: a weapon's number, or from this on a vehicle's kind of shot (0x080177D4).
constexpr std::uint32_t kBulletOf = 0xEu, kOfVehicles = 0x13u;
// A bullet's states, from its first to where it ends, and the animation that the heavy machine gun's plays: one frame, 0x086EF3AE. The pistol's is another.
constexpr std::uint32_t kBulletFirst = 0x08018540u, kBulletLast = 0x080189E8u, kHeavyBullet = 0x086BD074u;
// The rocket: from where it is made to where it blows up, which is the game's explosion. Its frames are 175 to 182 of its table, with a flame, and 196,
// alone.
constexpr std::uint32_t kRocketFirst = 0x08018B70u, kRocketFlies = 0x08018C7Du, kRocketBlows = 0x08018F0Cu;
constexpr std::uint32_t kRomFirst = 0x08000000u, kRomEnd = 0x08800000u, kCommandFrame = 2u;
constexpr std::uint32_t kWaits = 0u, kShows = 1u, kLoopsFrom = 2u, kLoops = 3u, kEnds = 4u;
// How long a command of an animation is: a frame's 8, three that set a word of the game's 3, 4 and 6, and the rest 2.
constexpr std::uint32_t length_of(std::uint32_t command) { return command == 1u ? 8u : command == 0x0Bu ? 3u : command == 0x0Cu ? 4u : command == 0x0Du ? 6u : 2u; }
constexpr int kRocketFlame = 175, kRocketFlames = 8, kRocketAlone = 196;
// The shotgun's code, from what makes its blast to the next weapon's, and the blast's frames.
constexpr std::uint32_t kShotgunFirst = 0x08019B0Cu, kShotgunEnd = 0x08019CD4u;
constexpr int kShotgunFrame = 208, kShotgunFrames = 26, kShotgunUp = 13;
constexpr std::uint32_t kFlip = 0x27u, kUpsideDown = 2u, kLooksLeft = 1u, kQuarter = 64u, kPriority = 0x2Fu, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au;
// The laser's code, and its frames in that table: 42 to 44 what it does to who it hits, and from 45 its ball, its beam and what fades of them.
constexpr std::uint32_t kLaserFirst = 0x0801A840u, kLaserEnd = 0x0801B0A8u, kShots = 0x086F4D54u;
constexpr int kSplashFrame = 42, kLaserFrame = 45, kLaserFrames = 34, kLaserColors = 4, kSplashes = 6;
// The enemy chaser's missile, as it flies and the step it ends, before it blows up. Its frames are 275 and 276, by turns.
constexpr std::uint32_t kChaserFlies = 0x08019059u, kChaserBlows = 0x0801926Cu;
constexpr int kChaserFrame = 275, kChaserBehind = 16;
// The iron lizard: its code up to where it blows up, falling after it goes over whoever fired it, down, the step it lands and running. Frame 285 is it
// falling, and 291 to 294 thrown up.
constexpr std::uint32_t kLizardFirst = 0x08019374u, kLizardDown = 0x080195F1u, kLizardLands = 0x08019795u, kLizardRuns = 0x080197E5u, kLizardBlows = 0x080199A4u;
constexpr int kLizardFalls = 285, kLizardThrown = 291, kLizardThrows = 4;
// Its pictures: falling, thrown up, and for each lie of the ground, from steep up to steep down, sunk, up again, four as its engine lights and two running.
constexpr int kLizardGrounds = 5, kGrounds = 5, kLizardStarts = 6, kLizardLoop = 2, kLizardPictures = kLizardStarts + kLizardLoop;
constexpr int kProbe = 8, kProbeRows = 14;  // The ground is felt this far to each side of it, up to so many rows over and under.
// The trail: a puff every so many steps, a frame a step, this far behind the rocket's middle, as the Bradley's missiles', which were measured in a clip
// of the arcade and have this very smoke. There is no measure of the rocket's own.
constexpr std::uint32_t kSteps = 0x03002B00u, kTrailDepth = 0x1000u;
constexpr int kTrailEvery = 2, kTrailPace = 1, kTrailBehind = 20;
constexpr std::uint32_t kAnyPalette = 0x032u;  // The bullets': the file has its own colors, so it is not asked.
constexpr int kTurn = 64;  // Pictures in a turn. The game counts 256, to the left from flying to the right.

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false;

// The number of the frame that an actor's animation shows as it is drawn, or -1. While a frame is shown its record keeps where that frame's commands
// start, which may be a sound or the like before it, or the loop's end that leads to it: 01 is a frame, with its number after a byte, big end first.
int frame_shown(std::uint32_t actor) {
    const std::uint32_t record = msa::read32(actor + kAnimation), start = msa::read32(record + kRecordStart);
    std::uint32_t at = msa::read32(record);
    for (int tries = 0; tries < 8; ++tries) {
        if (at < kRomFirst || at >= kRomEnd) return -1;
        const std::uint32_t command = msa::read8(at);
        if (command == kShows) return static_cast<std::int16_t>(msa::read8(at + kCommandFrame) << 8 | msa::read8(at + kCommandFrame + 1u));
        if (command == kWaits || command == kEnds) return -1;
        if (command == kLoops) {
            // Back to after the last 02 before it, or to the start, which the game makes the loop's start once it has been around.
            std::uint32_t back = start;
            for (std::uint32_t walk = start; walk >= kRomFirst && walk < at;) {
                const std::uint32_t passed = msa::read8(walk);
                walk += length_of(passed);
                if (passed == kLoopsFrom) back = walk;
            }
            if (back == at) return -1;
            at = back;
        } else {
            at += length_of(command);
        }
    }
    return -1;
}

// Which of the rocket's nine pictures an actor shows, or -1 if it is not one of them.
int rocket_picture(std::uint32_t actor) {
    const int frame = frame_shown(actor);
    if (frame == kRocketAlone) return kRocketFlames;
    return frame >= kRocketFlame && frame < kRocketFlame + kRocketFlames ? frame - kRocketFlame : -1;
}

bool goes_up_or_down(std::uint32_t actor) { return msa::read8(msa::read32(actor + kAnimation) + kRecordAngle) == kQuarter; }

bool rocket_art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    const int shown = rocket_picture(actor);
    if (shown < 0) return false;
    const char* const set = !goes_up_or_down(actor) ? "rocket" : (msa::read8(actor + kFlip) & kUpsideDown) != 0u ? "rocketdn" : "rocketup";
    const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, set, static_cast<std::size_t>(shown));
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

// The shotgun's blast: 13 frames to a side and 13 up, which upside down are the shot down.
bool shotgun_art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    const int frame = frame_shown(actor) - kShotgunFrame;
    if (frame < 0 || frame >= kShotgunFrames) return false;
    const bool down = frame >= kShotgunUp && (msa::read8(actor + kFlip) & kUpsideDown) != 0u;
    const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, down ? "shotgdn" : "shotgun", static_cast<std::size_t>(down ? frame - kShotgunUp : frame));
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

int angle_of(std::uint32_t actor) { return msa::read8(msa::read32(actor + kAnimation) + kRecordAngle); }

bool laser_art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    // By the frame's address, as its animations choose each one from several.
    static std::map<std::uint32_t, int> numbers;
    if (numbers.empty())
        for (int n = kSplashFrame; n < kLaserFrame + kLaserFrames; ++n) numbers[msa::read32(kShots + static_cast<std::uint32_t>(n) * 4u)] = n;
    const auto found = numbers.find(g_cpu.R[0]);
    if (found == numbers.end()) return false;
    const int step = msa::read16(kSteps), color = step % kLaserColors;
    const bool vertical = goes_up_or_down(actor), down = (msa::read8(actor + kFlip) & kUpsideDown) != 0u;
    const msa::SheetCel* const cel =
        found->second < kLaserFrame
            ? msa::sheet_cel(g_sheet, !vertical ? "splash" : down ? "splashdn" : "splashup", static_cast<std::size_t>(color * kSplashes + step % kSplashes))
            : msa::sheet_cel(g_sheet, !vertical ? "laser" : down ? "laserdn" : "laserup", static_cast<std::size_t>(color * kLaserFrames + found->second - kLaserFrame));
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    picture->each = true;
    return true;
}

bool chaser_art(std::uint32_t actor, msa::Picture* picture) {
    const int shown = frame_shown(actor) - kChaserFrame;
    if (shown < 0 || shown > 1) return false;
    const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, "chaser", static_cast<std::size_t>(shown * kTurn + ((angle_of(actor) + 2) >> 2) % kTurn));
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, false);
    return true;
}

// Whether each lizard was in the air the last time it was drawn, and the step it was first drawn on the ground: the game draws nothing of it on the one
// it lands on. Only pictures go by it: one that is not here, as after a state, is running already.
struct Landing {
    bool in_the_air;
    std::uint16_t step;
};
std::map<std::uint32_t, Landing> g_landings;

// The top of the ground by a height, or that height if there is none near.
int ground_by(int x, int y) {
    for (int row = y + kProbeRows; row >= y - kProbeRows; --row)
        if (msa::map_solid(x, row)) return row;
    return y;
}

// How the ground lies ahead of it: 0 steep up, 1 up, 2 flat, 3 down, 4 steep down.
int lie_of_ground(std::uint32_t actor, bool left) {
    const std::uint32_t body = msa::read32(actor + kBody);
    const int x = static_cast<std::int16_t>(msa::read16(body + kBodyX)), y = static_cast<std::int16_t>(msa::read16(body + kBodyY));
    const int ahead = left ? -kProbe : kProbe, after = ground_by(x + ahead, y) - y, before = y - ground_by(x - ahead, y);
    // A slope goes on to both sides of it: at an edge, or with a wall's top near, only one says so. The game's go up 4, 8 or 16 in those 16.
    if ((after > 0) != (before > 0) || (after < 0) != (before < 0)) return 2;
    const int rise = 2 * (std::abs(after) < std::abs(before) ? after : before);
    return rise >= 11 ? 0 : rise >= 3 ? 1 : rise <= -11 ? 4 : rise <= -3 ? 3 : 2;
}

bool lizard_art(std::uint32_t actor, std::uint32_t state, bool flipped, msa::Picture* picture) {
    const std::uint16_t step = msa::read16(kSteps);
    const msa::SheetCel* cel = nullptr;
    if (state == kLizardLands || state == kLizardRuns) {
        int shown = kLizardStarts + step % kLizardLoop;
        if (const auto landing = g_landings.find(actor); landing != g_landings.end()) {
            if (landing->second.in_the_air) landing->second = {false, step};
            const int age = static_cast<std::uint16_t>(step - landing->second.step);
            if (age < kLizardStarts) shown = age;
            else g_landings.erase(landing);
        }
        cel = msa::sheet_cel(g_sheet, "lizard", static_cast<std::size_t>(kLizardGrounds + lie_of_ground(actor, flipped) * kLizardPictures + shown));
    } else {
        const int frame = frame_shown(actor);
        g_landings[actor] = {true, step};
        if (state == kLizardDown || (msa::read8(actor + kFlip) & kUpsideDown) != 0u) cel = frame == kLizardThrown ? msa::sheet_cel(g_sheet, "lizarddn", 0u) : nullptr;
        else if (frame == kLizardFalls) cel = msa::sheet_cel(g_sheet, "lizard", 0u);
        else if (frame >= kLizardThrown && frame < kLizardThrown + kLizardThrows) cel = msa::sheet_cel(g_sheet, "lizard", static_cast<std::size_t>(1 + frame - kLizardThrown));
    }
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

bool picture_of(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    if (state >= kRocketFirst && state < kRocketBlows) return rocket_art(actor, flipped, picture);
    if (state >= kShotgunFirst && state < kShotgunEnd) return shotgun_art(actor, flipped, picture);
    if (state >= kLaserFirst && state < kLaserEnd) return laser_art(actor, flipped, picture);
    if (state >= kChaserFlies && state < kChaserBlows) return chaser_art(actor, picture);
    if (state >= kLizardFirst && state < kLizardBlows) return lizard_art(actor, state, flipped, picture);
    if (state < kBulletFirst || state >= kBulletLast) return false;
    const std::uint32_t record = msa::read32(actor + kAnimation);
    if (msa::read32(record + kRecordStart) != kHeavyBullet) return false;
    const int angle = msa::read8(record + kRecordAngle);
    const bool slug = msa::read8(msa::read32(actor + kData) + kBulletOf) >= kOfVehicles;
    const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, slug ? "vulcan" : "hmg", static_cast<std::size_t>(((angle + 2) >> 2) % kTurn));
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, false);
    return true;
}

// The flash at the muzzle has a shot's depth and comes after it, so the shot leaves from behind it.
bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!picture_of(actor, flipped, picture)) return false;
    picture->in_order = true;
    return true;
}

// A puff behind a rocket whose engine is lit, where it is before it moves.
void rocket_flies(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!g_on || !g_loaded || !msa::arcade_enemies() || msa::actor_number(actor) < 0) return;
    const int shown = rocket_picture(actor);
    if (shown < 0 || shown == kRocketFlames) return;
    if ((msa::read16(kSteps) + static_cast<std::uint32_t>(msa::actor_number(actor))) % kTrailEvery != 0u) return;
    const std::uint32_t body = msa::read32(actor + kBody), flip = msa::read8(actor + kFlip);
    int x = static_cast<std::int16_t>(msa::read16(body + kBodyX)), y = static_cast<std::int16_t>(msa::read16(body + kBodyY));
    // The world's rows count up.
    if (goes_up_or_down(actor)) y += (flip & kUpsideDown) != 0u ? kTrailBehind : -kTrailBehind;
    else x += (flip & kLooksLeft) != 0u ? kTrailBehind : -kTrailBehind;
    msa::sheet_effect(g_sheet, "rktrail", x, y, msa::read8(actor + kPriority) & 3, kTrailDepth, kTrailPace);
}

// The same behind an enemy chaser, wherever it points: 256 a turn, to the left from flying to the right.
void chaser_flies(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!g_on || !g_loaded || !msa::arcade_enemies() || msa::actor_number(actor) < 0) return;
    if ((msa::read16(kSteps) + static_cast<std::uint32_t>(msa::actor_number(actor))) % kTrailEvery != 0u) return;
    const std::uint32_t body = msa::read32(actor + kBody);
    const double angle = angle_of(actor) * 3.14159265358979 / 128.0;
    const int x = static_cast<std::int16_t>(msa::read16(body + kBodyX)) - static_cast<int>(std::lround(kChaserBehind * std::cos(angle)));
    const int y = static_cast<std::int16_t>(msa::read16(body + kBodyY)) - static_cast<int>(std::lround(kChaserBehind * std::sin(angle)));
    msa::sheet_effect(g_sheet, "rktrail", x, y, msa::read8(actor + kPriority) & 3, kTrailDepth, kTrailPace);
}

void changed(bool on) { g_on = on; }

void install() {
    g_loaded = msa::load_sheet("weapon_fx.bin", kAnyPalette, {"hmg", "vulcan", "rocket", "rocketup", "rocketdn", "rktrail", "shotgun", "shotgdn", "laser", "laserup", "laserdn", "splash",
                                                                "splashup", "splashdn", "chaser", "lizard", "lizarddn"}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kRocketFlies & ~1u, rocket_flies);
    msa::before(kChaserFlies & ~1u, chaser_flies);
}

}  // namespace

MSA_LIVE_FEATURE(weapon_art, "weapon_art", nullptr, install, nullptr, changed);
