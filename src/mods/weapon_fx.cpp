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
//
// The crate that capsules come out of, with all the colors and pictures of the arcade's.
//
// The drop shot and the super grenade, the same shapes with the arcade's colors and flame, and the two bombs, the grenade and the fire bomb, which the GBA
// turns by itself, drawn at each angle. And a ring that opens where a capsule was taken, which the GBA does not have, with msa::arcade_enemies.
//
// And the big weapons' (big_weapons.cpp): the machine gun's bullet, the thick rocket, and the shotgun's and the laser's, by what each shot says it is of.
#include <cmath>
#include <map>

#include "enemy_sheets.h"

#include "gba_ppu.h"

namespace {

constexpr std::uint32_t kState = 8u, kAnimation = 0x78u, kData = 0xCCu, kRecordStart = 8u, kRecordAngle = 0x1Fu;
// What a bullet is of, in its data: a weapon's number, or from this on a vehicle's kind of shot (0x080177D4).
constexpr std::uint32_t kBulletOf = 0xEu, kOfVehicles = 0x13u, kOfTheWalker = 0x17u;
// A bullet's states, from its first to where it ends, and the animation that the heavy machine gun's plays: one frame, 0x086EF3AE. The pistol's is another.
constexpr std::uint32_t kBulletFirst = 0x08018540u, kBulletLast = 0x080189E8u, kHeavyBullet = 0x086BD074u, kPlaneBullet = 0x086BE0D4u;
constexpr int kPlaneBulletLeaves = 0x107;
// The rocket: from where it is made to where it blows up, which is the game's explosion. Its frames are 175 to 182 of its table, with a flame, and 196,
// alone.
constexpr std::uint32_t kRocketFirst = 0x08018B70u, kRocketFlies = 0x08018C7Du, kRocketBlows = 0x08018F0Cu;
constexpr int kRocketFlame = 175, kRocketFlames = 8, kRocketAlone = 196;
// The shotgun's code, from what makes its blast to the next weapon's, and the blast's frames.
constexpr std::uint32_t kShotgunFirst = 0x08019B0Cu, kShotgunEnd = 0x08019CD4u;
constexpr int kShotgunFrame = 208, kShotgunFrames = 26, kShotgunUp = 13;
constexpr std::uint32_t kFlip = 0x27u, kUpsideDown = 2u, kLooksLeft = 1u, kQuarter = 64u, kPriority = 0x2Fu, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au;
// The laser's code, and its frames in that table: 42 to 44 what it does to who it hits, and from 45 its ball, its beam and what fades of them.
constexpr std::uint32_t kLaserFirst = 0x0801A840u, kLaserEnd = 0x0801B0A8u, kShots = 0x086F4D54u;
constexpr std::uint32_t kLaserFades = 0x0801AAF5u, kLaserFadesUp = 0x0801ABBDu;
constexpr int kSplashFrame = 42, kLaserFrame = 45, kLaserFadeSteps = 12, kLaserFrames = 34, kLaserColors = 4, kSplashes = 6;
// The enemy chaser's missile, as it flies and the step it ends, before it blows up. Its frames are 275 and 276, by turns.
constexpr std::uint32_t kChaserFlies = 0x08019059u, kChaserBlows = 0x0801926Cu;
constexpr int kChaserFrame = 275, kChaserBehind = 16;
// The iron lizard: its code up to where it blows up, falling after it goes over whoever fired it, down, the step it lands and running. Frame 285 is it
// falling, and 291 to 294 thrown up.
constexpr std::uint32_t kLizardFirst = 0x08019374u, kLizardDown = 0x080195F1u, kLizardLands = 0x08019795u, kLizardRuns = 0x080197E5u, kLizardBlows = 0x080199A4u;
constexpr int kLizardFalls = 285, kLizardThrown = 291, kLizardThrows = 4;
// Its pictures: falling, thrown up, and for each lie of the ground, from steep up to steep down, sunk, up again, four as its engine lights and two running.
constexpr int kLizardGrounds = 5, kGrounds = 5, kLizardStarts = 6, kLizardLoop = 2, kLizardPictures = kLizardStarts + kLizardLoop;
// The drop shot, a ball that is flatter as it bounces, frames 281 to 284, and the super grenade, 277 and 278 ahead and 279 and 280 up, both up to where they
// blow up. And the bombs: the grenade, frame 315, and the fire bomb, 235 to 238, turned by the GBA, from as they stand and to the left, 256 a turn.
constexpr std::uint32_t kDropFirst = 0x08019CD4u, kDropBlows = 0x0801A31Cu, kSuperFirst = 0x0801A368u, kSuperEnd = 0x0801A7B4u;
constexpr int kDropFrame = 281, kDropFrames = 4, kSuperFrame = 277, kSuperFrames = 2;
constexpr std::uint32_t kGrenadeFirst = 0x08017B84u, kGrenadeBlows = 0x08017ED0u, kFireBombFirst = 0x08018018u, kFireBombEnd = 0x08018170u;
constexpr int kGrenadeFrame = 315, kGrenades = 32, kFireBombFrame = 235, kFireBombFrames = 4, kFireBombs = 16;
// An item as it is taken, its steps after that, 3 of them by a count, and its kind in its data: the capsules of weapons, bombs and ammo are the first ones,
// and food and the rest come after.
constexpr std::uint32_t kItemTaken = 0x0805A580u, kItemGoes = 0x0805A59Cu, kItemSteps = 0x2Eu, kItemKind = 0x14u, kRingDepth = 0x8839u;
constexpr int kLastCapsule = 23, kLastWeapon = 14, kRingPace = 1, kUnderItem = 3;  // An item's picture ends this many rows under its place.
// The crate that capsules come out of, whole and as it breaks: an object of this type, by its animation's place, which the file has pictures for.
constexpr std::uint32_t kType = 4u, kCrate = 0x69u;
constexpr int kProbe = 8, kProbeRows = 14;  // The ground is felt this far to each side of it, up to so many rows over and under.
// The trail: a puff every so many steps, a frame a step, this far behind the rocket's middle. By the player's clips of the arcade, the rocket's goes on with
// no gaps, a puff each step, and the enemy chaser's has them 16 to 20 apart at 10 a step, one every two.
constexpr std::uint32_t kSteps = 0x03002B00u, kTrailDepth = 0x1000u;
constexpr int kChaserTrailEvery = 2, kTrailPace = 1, kTrailBehind = 20;
constexpr std::uint32_t kAnyPalette = 0x032u;  // The bullets': the file has its own colors, so it is not asked.
constexpr int kTurn = 64;  // Pictures in a turn. The game counts 256, to the left from flying to the right.

constexpr std::uint32_t kPlayer = 0x020048A0u;

// The big weapons, by the number of each in what its shot keeps: a bullet's at kBulletOf, a rocket's at +0x28, a shotgun's blast's at +4, and 1 at +0x14 for the laser.
constexpr std::uint32_t kRocketOf = 0x28u, kBlastOf = 4u, kLaserIsBig = 0x14u;
constexpr std::uint32_t kBigShotgun = 7u, kBigRocket = 8u, kBigMachineGun = 10u;
constexpr int kBigTurn = 32;
// By the player's clip of 2026-12-22: a puff behind the big rocket every two steps, 16 apart, and the big shotgun's blast leaves the whole screen
// white on its first step, and its last pictures, from this one on, stay two steps each, past the GBA's actor. The big machine gun's flash at its mouth, white
// and then orange, is in the soldier's own frames on the GBA too.
// The one fired down goes behind who fires it, by the same clip, whose depth is 0x8834, where the GBA's shots go in front of everyone.
constexpr std::uint32_t kBlastStarts = 0x08019C38u, kDepth = 0x32u, kDepth2 = 0x34u, kBehindTheSoldier = 0x8833u;
constexpr std::uint32_t kEndDepth = 0xE001u, kBufferToOam = 0x08002B00u, kSpritesBeingBuilt = 0x03000C88u;
constexpr int kBigTrailEvery = 2, kBlastEnds = 8, kWhiteFrames = 3, kWidest = 640;

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false;

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 2u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

bool is_big(std::uint32_t actor, std::uint32_t where, std::uint32_t weapon) { return msa::read8(msa::read32(actor + kData) + where) == weapon; }

bool cel_of(const char* set, int index, bool flipped, msa::Picture* picture) {
    const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, set, static_cast<std::size_t>(index));
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

// Which of the rocket's nine pictures an actor shows, or -1 if it is not one of them.
int rocket_picture(std::uint32_t actor) {
    const int frame = msa::sheet_frame(actor);
    if (frame == kRocketAlone) return kRocketFlames;
    return frame >= kRocketFlame && frame < kRocketFlame + kRocketFlames ? frame - kRocketFlame : -1;
}

bool goes_up_or_down(std::uint32_t actor) { return msa::read8(msa::read32(actor + kAnimation) + kRecordAngle) == kQuarter; }

bool rocket_art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    const int shown = rocket_picture(actor);
    if (shown < 0) return false;
    const bool big = is_big(actor, kRocketOf, kBigRocket), down = (msa::read8(actor + kFlip) & kUpsideDown) != 0u;
    const char* const set = !goes_up_or_down(actor) ? (big ? "bigrkt" : "rocket") : down ? (big ? "bigrktdn" : "rocketdn") : (big ? "bigrktup" : "rocketup");
    const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, set, static_cast<std::size_t>(shown));
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

// The step each blast's end began, by its actor.
std::unordered_map<std::uint32_t, std::uint16_t> g_blasts;
bool g_white_next = false, g_white = false, g_white_wanted = false;  // The last is the feature white_flash.
int g_white_frames = 0;

void blast_starts(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0 || msa::fat_shot(actor) || !is_big(actor, kBlastOf, kBigShotgun) || (msa::read8(actor + kFlip) & kUpsideDown) == 0u) return;
    for (const std::uint32_t depth : {kDepth, kDepth2}) write16(actor + depth, kBehindTheSoldier);
}

void blast_ends(std::uint32_t actor, const char* set, bool flipped) {
    const std::uint16_t now = msa::read16(kSteps);
    const auto [found, added] = g_blasts.try_emplace(actor, now);
    if (!added && found->second == now) return;
    found->second = now;
    const std::uint32_t body = msa::read32(actor + kBody);
    msa::sheet_effect(g_sheet, set, static_cast<std::int16_t>(msa::read16(body + kBodyX)), static_cast<std::int16_t>(msa::read16(body + kBodyY)), msa::read8(actor + kPriority) & 3,
                      msa::read16(actor + kDepth2) == kBehindTheSoldier ? kBehindTheSoldier : kEndDepth, 1, true, flipped);
}

// The shotgun's blast: 13 frames to a side and 13 up, which upside down are the shot down.
bool shotgun_art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    const int frame = msa::sheet_frame(actor) - kShotgunFrame;
    if (frame < 0 || frame >= kShotgunFrames) return false;
    const bool down = frame >= kShotgunUp && (msa::read8(actor + kFlip) & kUpsideDown) != 0u;
    const bool big = is_big(actor, kBlastOf, kBigShotgun);
    const int age = frame % kShotgunUp;
    if (age == 0) g_white_next = true;  // The small one too, by two clips of the player's of 2026-12-21.
    if (big) {
        if (age == kBlastEnds) blast_ends(actor, frame < kShotgunUp ? "bshend" : down ? "bshenddn" : "bshendup", flipped);
        if (age >= kBlastEnds) return cel_of("blank", 0, false, picture);
    }
    const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, down ? (big ? "bigshotd" : "shotgdn") : (big ? "bigshot" : "shotgun"), static_cast<std::size_t>(down ? frame - kShotgunUp : frame));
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
    // Of a fat one's it is only the splash, and not the ring there is down.
    if (msa::fat_shot(actor) && (found->second >= kLaserFrame || (goes_up_or_down(actor) && (msa::read8(actor + kFlip) & kUpsideDown) != 0u))) return false;
    // As it goes out, 12 steps, its list of frames ends and starts again for one more: that one is left out.
    static std::unordered_map<std::uint32_t, std::uint16_t> fading;
    const std::uint32_t state = msa::read32(actor + kState);
    if (state != kLaserFades && state != kLaserFadesUp) {
        fading.erase(actor);
    } else if (static_cast<std::uint16_t>(msa::read16(kSteps) - fading.try_emplace(actor, msa::read16(kSteps)).first->second) >= kLaserFadeSteps) {
        if (!cel_of("blank", 0, false, picture)) return false;
        return picture->each = true;
    }
    const int step = msa::read16(kSteps), color = step % kLaserColors;
    const bool vertical = goes_up_or_down(actor), down = (msa::read8(actor + kFlip) & kUpsideDown) != 0u, big = is_big(actor, kLaserIsBig, 1u);
    const char* const splash = big ? (!vertical ? "bigspl" : down ? "bigspldn" : "bigsplup") : (!vertical ? "splash" : down ? "splashdn" : "splashup");
    const char* const laser = big ? (!vertical ? "biglas" : down ? "biglasdn" : "biglasup") : (!vertical ? "laser" : down ? "laserdn" : "laserup");
    const msa::SheetCel* const cel =
        found->second < kLaserFrame
            ? msa::sheet_cel(g_sheet, splash, static_cast<std::size_t>(color * kSplashes + step % kSplashes))
            : msa::sheet_cel(g_sheet, laser, static_cast<std::size_t>(color * kLaserFrames + found->second - kLaserFrame));
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    picture->each = true;
    return true;
}

bool chaser_art(std::uint32_t actor, msa::Picture* picture) {
    const int shown = msa::sheet_frame(actor) - kChaserFrame;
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
        const int frame = msa::sheet_frame(actor);
        g_landings[actor] = {true, step};
        if (state == kLizardDown || (msa::read8(actor + kFlip) & kUpsideDown) != 0u) cel = frame == kLizardThrown ? msa::sheet_cel(g_sheet, "lizarddn", 0u) : nullptr;
        else if (frame == kLizardFalls) cel = msa::sheet_cel(g_sheet, "lizard", 0u);
        else if (frame >= kLizardThrown && frame < kLizardThrown + kLizardThrows) cel = msa::sheet_cel(g_sheet, "lizard", static_cast<std::size_t>(1 + frame - kLizardThrown));
    }
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

bool super_art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    const int shown = msa::sheet_frame(actor) - kSuperFrame;
    if (shown < 0 || shown >= 2 * kSuperFrames) return false;
    if (shown < kSuperFrames) return cel_of("super", shown, flipped, picture);
    return cel_of((msa::read8(actor + kFlip) & kUpsideDown) != 0u ? "superdn" : "superup", shown - kSuperFrames, flipped, picture);
}

// One of so many pictures of a turn to the right, from how it stands.
int turned_right(std::uint32_t actor, int pictures) { return ((256 - angle_of(actor)) * pictures + 128) / 256 % pictures; }

// The plane's bullets, small ovals, turn as they fly, 67.5 degrees a step to the left from lying, whichever way they go: the eight pictures are half a turn.
int bullet_turns(std::uint32_t actor) {
    static std::unordered_map<std::uint32_t, std::uint16_t> left;  // The step each one left on, which has the first frame of the GBA's.
    const std::uint16_t now = msa::read16(kSteps);
    const auto [found, added] = left.try_emplace(actor, now);
    if (added || msa::sheet_frame(actor) == kPlaneBulletLeaves) found->second = now;
    return static_cast<std::uint16_t>(now - found->second) * 3 % 8;
}

bool picture_of(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    if (msa::fat_shot(actor) && (state < kLaserFirst || state >= kLaserEnd)) return false;
    if (state >= kRocketFirst && state < kRocketBlows) return rocket_art(actor, flipped, picture);
    if (state >= kShotgunFirst && state < kShotgunEnd) return shotgun_art(actor, flipped, picture);
    if (state >= kLaserFirst && state < kLaserEnd) return laser_art(actor, flipped, picture);
    if (state >= kChaserFlies && state < kChaserBlows) return chaser_art(actor, picture);
    if (state >= kLizardFirst && state < kLizardBlows) return lizard_art(actor, state, flipped, picture);
    if (state >= kDropFirst && state < kDropBlows) {
        const int shown = msa::sheet_frame(actor) - kDropFrame;
        return shown >= 0 && shown < kDropFrames && cel_of("drop", shown, flipped, picture);
    }
    if (msa::read16(actor + kType) == kCrate) {
        const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, actor);
        if (cel == nullptr) return false;
        *picture = msa::sheet_picture(*cel, flipped);
        return true;
    }
    if (state >= kSuperFirst && state < kSuperEnd) return super_art(actor, flipped, picture);
    if (msa::is_stone(actor) || msa::is_water_bomb(actor)) return false;
    if (state >= kGrenadeFirst && state < kGrenadeBlows) return msa::sheet_frame(actor) == kGrenadeFrame && cel_of("stick", turned_right(actor, kGrenades), flipped, picture);
    if (state >= kFireBombFirst && state < kFireBombEnd) {
        const int shown = msa::sheet_frame(actor) - kFireBombFrame;
        return shown >= 0 && shown < kFireBombFrames && cel_of("firebomb", turned_right(actor, kFireBombs), flipped, picture);
    }
    if (state < kBulletFirst || state >= kBulletLast) return false;
    const std::uint32_t record = msa::read32(actor + kAnimation);
    const std::uint32_t starts = msa::read32(record + kRecordStart);
    if ((starts != kHeavyBullet && starts != kPlaneBullet) || msa::copter_shot(actor)) return false;
    if (starts == kPlaneBullet) return msa::mariner_hides_shot(actor) || cel_of("flyer", bullet_turns(actor), false, picture);
    const int angle = msa::read8(record + kRecordAngle);
    const std::uint32_t of = msa::read8(msa::read32(actor + kData) + kBulletOf);
    const bool slug = of >= kOfVehicles && of != kOfTheWalker;  // The walker's sheet has the machine gun's own, orange.
    if (of == kBigMachineGun) return cel_of("bighmg", ((angle + 4) >> 3) % kBigTurn, false, picture);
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
    if (!g_on || !g_loaded || !msa::arcade_enemies() || msa::actor_number(actor) < 0 || msa::fat_shot(actor)) return;
    const int shown = rocket_picture(actor);
    if (shown < 0 || shown == kRocketFlames) return;
    if (is_big(actor, kRocketOf, kBigRocket) && (msa::read16(kSteps) + static_cast<std::uint32_t>(msa::actor_number(actor))) % kBigTrailEvery != 0u) return;
    const std::uint32_t body = msa::read32(actor + kBody), flip = msa::read8(actor + kFlip);
    int x = static_cast<std::int16_t>(msa::read16(body + kBodyX)), y = static_cast<std::int16_t>(msa::read16(body + kBodyY));
    // The world's rows count up.
    if (goes_up_or_down(actor)) y += (flip & kUpsideDown) != 0u ? kTrailBehind : -kTrailBehind;
    else x += (flip & kLooksLeft) != 0u ? kTrailBehind : -kTrailBehind;
    msa::sheet_effect(g_sheet, "rktrail", x, y, msa::read8(actor + kPriority) & 3, kTrailDepth, kTrailPace);
}

// The step's sprites go on screen, and the white with them. It lasts its step and no more: with the game stopped on it, it goes.
void buffer_to_oam(std::uint32_t) {
    if (msa::read32(kSpritesBeingBuilt) != 0u) return;
    g_white = g_white_next && g_on && g_white_wanted;
    g_white_next = false;
    g_white_frames = 0;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (g_white && ++g_white_frames > kWhiteFrames) g_white = false;
}

int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    static const std::vector<std::uint16_t> white(static_cast<std::size_t>(kWidest), 0xFFFFu);
    if (!g_white) return g_next_painter ? g_next_painter(index, y, span) : 0;
    if (index > 0) return g_next_painter ? g_next_painter(index - 1, y, span) : 0;
    span->pixels = white.data();
    span->x = -kWidest / 4;
    span->width = kWidest;
    span->key = -1;  // In front of what is painted at 0 too, as the counts of the HUD.
    span->levels = nullptr;
    return 1;
}

// The same behind an enemy chaser, wherever it points: 256 a turn, to the left from flying to the right.
void chaser_flies(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!g_on || !g_loaded || !msa::arcade_enemies() || msa::actor_number(actor) < 0 || msa::fat_shot(actor)) return;
    if ((msa::read16(kSteps) + static_cast<std::uint32_t>(msa::actor_number(actor))) % kChaserTrailEvery != 0u) return;
    const std::uint32_t body = msa::read32(actor + kBody);
    const double angle = angle_of(actor) * 3.14159265358979 / 128.0;
    const int x = static_cast<std::int16_t>(msa::read16(body + kBodyX)) - static_cast<int>(std::lround(kChaserBehind * std::cos(angle)));
    const int y = static_cast<std::int16_t>(msa::read16(body + kBodyY)) - static_cast<int>(std::lround(kChaserBehind * std::sin(angle)));
    msa::sheet_effect(g_sheet, "rktrail", x, y, msa::read8(actor + kPriority) & 3, kTrailDepth, kTrailPace);
}

// Whoever takes a weapon goes light blue for a step, again two later, and then the gun alone, as in the player's clips. The steps are kept here, for each
// soldier: only pictures go by them. The colors are the palette's own by how light they are, in two of the palettes past the hardware's.
constexpr std::uint16_t kGunLit = 4u;
struct Flash {
    std::uint16_t step;
    bool on;
};
Flash g_flashes[msa::kLitPalettes] = {};

std::uint32_t light_blue(std::uint32_t color) {
    // How light a color is, and what it turns into, each channel of 5 bits: measured pixel by pixel in the clip, a picture against the one before.
    constexpr int kRamp[][4] = {{0, 3, 8, 11}, {4, 9, 14, 18}, {9, 16, 22, 25}, {17, 23, 28, 30}, {26, 26, 31, 31}, {31, 31, 31, 31}};
    const int light = static_cast<int>((color & 31u) + (color >> 5u & 31u) + (color >> 10u & 31u));
    std::uint32_t lit = 0u;
    for (std::size_t i = 1u; i < std::size(kRamp); ++i) {
        if (light > kRamp[i][0] * 3 && i + 1u < std::size(kRamp)) continue;
        const int from = kRamp[i - 1u][0] * 3, to = kRamp[i][0] * 3;
        for (int channel = 0; channel < 3; ++channel) {
            const int a = kRamp[i - 1u][channel + 1], b = kRamp[i][channel + 1];
            lit |= static_cast<std::uint32_t>(a + (b - a) * (light - from) / (to - from)) << channel * 5;
        }
        break;
    }
    return lit;
}

// 0x0805A580(item): it has just been taken. Whoever did is the player, for the game, in this step.
void item_taken(std::uint32_t) {
    const std::uint32_t item = g_cpu.R[0];
    if (!g_on || !msa::arcade_enemies() || msa::actor_number(item) < 0) return;
    const int kind = msa::read16(msa::read32(item + kData) + kItemKind);
    if (kind >= 1 && kind <= kLastWeapon) g_flashes[msa::second_is_the_player() ? 1 : 0] = {msa::read16(kSteps), true};
}

// Its steps from there on. The ring opens on the second one, over the capsule, which is light blue by then (tools/sprite_art.py).
void item_goes(std::uint32_t) {
    const std::uint32_t item = g_cpu.R[0];
    if (!g_on || !g_loaded || !msa::arcade_enemies() || msa::actor_number(item) < 0) return;
    const std::uint32_t data = msa::read32(item + kData);
    const int kind = msa::read16(data + kItemKind);
    if (kind < 1 || kind > kLastCapsule || msa::read16(data + kItemSteps) != 1u) return;
    const std::uint32_t body = msa::read32(item + kBody);
    msa::sheet_effect(g_sheet, "ring", static_cast<std::int16_t>(msa::read16(body + kBodyX)), static_cast<std::int16_t>(msa::read16(body + kBodyY)) - kUnderItem,
                      msa::read8(item + kPriority) & 3, kRingDepth, kRingPace, true);
}

void changed(bool on) { g_on = on; }

void install() {
    const std::vector<std::string> sets = {"hmg", "vulcan", "flyer", "rocket", "rocketup", "rocketdn", "rktrail", "shotgun", "shotgdn", "laser", "laserup", "laserdn", "splash",
                                                                "splashup", "splashdn", "chaser", "lizard", "lizarddn", "drop",
                                                                "super", "superup", "superdn", "stick", "firebomb", "ring", "bighmg", "bigrkt", "bigrktup", "bigrktdn", "bigshot", "bigshotd",
                                                                "biglas", "biglasup", "biglasdn", "bigspl", "bigsplup", "bigspldn", "bshend", "bshendup", "bshenddn", "blank"};
    g_loaded = msa::load_sheet("weapon_fx.bin", kAnyPalette, sets, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kRocketFlies & ~1u, rocket_flies);
    msa::before(kBlastStarts, blast_starts);
    msa::before(kChaserFlies & ~1u, chaser_flies);
    msa::before(kItemTaken, item_taken);
    msa::before(kItemGoes, item_goes);
    msa::before(kBufferToOam, buffer_to_oam);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

}  // namespace

msa::Lit msa::lit_soldier(std::uint32_t actor) {
    if (!g_on || actor == 0u || (actor != kPlayer && actor != msa::second_soldier())) return Lit::No;
    const std::uint32_t who = actor == kPlayer ? 0u : 1u;
    if (!g_flashes[who].on) return Lit::No;
    const std::uint16_t age = static_cast<std::uint16_t>(msa::read16(kSteps) - g_flashes[who].step);
    if (age > kGunLit) g_flashes[who].on = false;
    return age > kGunLit || age % 2u != 0u ? Lit::No : age == kGunLit ? Lit::Gun : Lit::All;
}

std::uint32_t msa::lit_color(std::uint32_t color) { return light_blue(color); }

std::uint32_t msa::lit_palette(std::uint32_t actor, std::uint32_t slot) {
    const Lit lit = lit_soldier(actor);
    if (lit == Lit::No) return slot;
    const std::uint32_t who = actor == kPlayer ? 0u : 1u;
    const std::uint32_t from = msa::palette_colors(slot), to = msa::palette_colors(kFirstLitPalette + who);
    for (std::uint32_t entry = 0u; entry < 16u; ++entry) {
        const std::uint32_t color = msa::read16(from + entry * 2u) & 0x7FFFu;
        // The gun is entries 2 and 3 of either soldier's.
        write16(to + entry * 2u, static_cast<std::uint32_t>(lit == Lit::All || entry == 2u || entry == 3u ? light_blue(color) : color));
    }
    return kFirstLitPalette + who;
}

void white_install() {}

void white_changed(bool on) {
    g_white_wanted = on;
    if (!on) g_white = false;
}

MSA_LIVE_FEATURE(weapon_art, "weapon_art", nullptr, install, frame, changed);
void msa::flash_white() { g_white_next = true; }

MSA_LIVE_FEATURE(white_flash, "white_flash", nullptr, white_install, nullptr, white_changed);
