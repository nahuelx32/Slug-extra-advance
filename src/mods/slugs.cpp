// The slugs drawn from the player's sheets, which tools/slugs.py cuts into build/slugs.bin. Feature slug_art. See CLAUDE.md, "The slugs' pictures". Only
// pictures: nothing feeds the game.
//
// The SV-001 and the Black Hound, which is that one's double but for its table of frames, its colors and what it has on its back, a launcher in place of the
// gun. The first one's body, from build/slug_bodies.bin, which tools/slug_bodies.py makes: on flat ground the GBA has nearly all of the arcade's pictures, and
// on a slope it turns those by itself, with jagged edges and thin lines broken. Here each angle has pictures of its own, by the same angle, with the cannon out
// as it stands low, and the whole jump. Its gun, which the GBA has once and turns by itself, with two pictures of its flash: the arcade has it at each of its
// 32 angles, with four. What its bullets do where they end. The cannon's flash and smoke, whole and with all their pictures, and its shell, that
// leaves the cannon white and cools as it falls. And the dust that rises behind the tracks, which the GBA does not have, so that goes with the modes:
// msa::arcade_enemies, from shields.cpp. The black one's cannon, its shell and its dust are those too, as on the GBA. Its body and its launcher are from
// build/black_hound.bin and build/black_mortar.bin, which tools/black_hound.py makes.
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <unordered_map>
#include <utility>
#include <vector>

#include "enemy_sheets.h"

namespace {

constexpr std::uint32_t kState = 8u, kFlip = 0x27u, kPriority = 0x2Fu, kFrames = 0x3Cu, kAnimation = 0x78u, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au, kData = 0xCCu;
constexpr std::uint32_t kRecordAngle = 0x1Fu, kOnGround = 0x80u, kSteps = 0x03002B00u, kPalettes = 0x083CD108u, kBlackPalette = 0x127u, kWalkerPalette = 0x131u, kPlanePalette = 0x12Au;
constexpr int kAngles = 32;  // Pictures in a turn. The game counts 256, to the left from the right.
// The table of frames of the vehicles' gun: 0 the cannon's shell, 1 the gun, 2 and 3 with a flash, and from 4 on the gun as it flies off.
constexpr std::uint32_t kGunFrames = 0x08588368u;
constexpr std::uint32_t kGunState = 0x0801B855u;
constexpr std::uint32_t kShotStarts = 0x08585FECu, kRecordLeft = 0x18u;  // Where its animation is on a shot's first step, and what is left of its wait.
constexpr int kShellFrame = 0, kGunFrame = 1, kLostFrame = 4, kLostFrames = 11;
// The tank's own: from 0 the cannon's flash and smoke, and three of a flash in the air. Each an actor of its own.
constexpr std::uint32_t kTankFrames = 0x084B7508u, kBlackTankFrames = 0x08515F0Cu;
constexpr int kInTheAir = 16, kFirstBody = 0x13;
constexpr std::uint32_t kParent = 0x14u, kGround = 0x18u;  // In a tank's data, the angle of the ground under it: 65536 a turn, up to the right.
// The animation of a jump: from here on, a step each so many bytes. The GBA has two shapes, 0 and 1, and the arcade four, by step as the player's clip has them.
// Past those the last ones go around. Its frames go by turns between two rows, with the tracks at another point.
constexpr std::uint32_t kJumpSteps = 0x26u, kJumpStep = 0x12u;  // From its start.
constexpr int kJumpShapes[] = {0, 1, 1, 2, 2, 3, 3, 2, 2, 2, 1, 1, 1, 0};
struct Jump {
    std::uint32_t starts;
    int rows[2], more[2];  // The first frame of each row, and of its two shapes that the GBA lacks.
};
constexpr Jump kJump = {0x084585FDu, {0x88, 0xA2}, {196, 198}}, kBlackJump = {0x084B8A4Bu, {0xB2, 0xB8}, {200, 202}};
// The hatch, as one gets in and out: the GBA holds each of its frames for two steps, which are here the arcade's picture on each, by the player's clip.
constexpr int kLow = 0x56, kClosed = 0xBE, kFan = 0xBF, kOpen = 0xC0, kOpening = 200;
struct Hatch {
    std::uint32_t at;
    int first, second;
};
constexpr Hatch kHatches[] = {{0x08457194u, kOpening, kOpening}, {0x084571A2u, kFan, kClosed}, {0x084571B3u, kLow, kLow}, {0x084571C2u, kLow, kClosed}, {0x084571D0u, kFan, kOpening}, {0x084571DEu, kOpening, kOpen}};
// The launcher's frames: at rest, and three of a shot, on five steps as the gun's.
// The second of a frame's two steps is the one with some of its wait left.
constexpr int kLauncherFrame = 0x72;
// The walker, which draws its body and its arm, a frame each. It does not lie as the ground does. In the air the GBA has two of its legs' pictures and then a
// list of 16 that it means to choose from by the way it flies: its animation works the number out (0x08024580) and the walker's step (0x080241DC) writes the
// old one back over it, so it always takes the first. And it turns to that way an eighth of what is left each step, but the sum adds the old angle twice.
// With both put right those very sums give the arcade's pictures, frame by frame, in the player's clip of 2026-12-27.
constexpr std::uint32_t kWalkerFrames = 0x08585B84u, kBodyRises = 0xCu;
constexpr int kWalkerFrameCount = 269, kFirstOfTheAir = 0x50, kLastOfTheAir = 0x59, kAirFrames[] = {0, 1, 2, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9}, kStandsUp = 64;
constexpr std::uint32_t kLogs = 0x083CFD44u, kAngles128 = 0x083CFC44u;  // The game's tables for the angle of a move.
// The flame of its second jump, which the GBA has with no picture (arcade_tanks.cpp): three by turns, for as many steps as its data's count has left, behind its
// body, which is one of these frames in the air. By how the body leans: straight up, and then for frames 0x55 down to 0x51.
constexpr std::uint32_t kPushes = 0x47u;
constexpr int kMostPushes = 9, kFlames3 = 3, kFirstLeaning = 0x55, kLeans = 5, kFirstBodyInTheAir = 0x47, kLastBodyInTheAir = 0x62;
// The plane: its body up to 0x27, whose last five have no canopy, as it goes off by itself, then its missile and that one's flame, a frame each. Its gun is an
// actor as the tank's, of another kind in its data.
constexpr std::uint32_t kPlaneFrames = 0x08531DE8u, kGunKind = 4u, kPlaneGun = 1u;
constexpr std::uint32_t kRides = 0x03004730u, kSecondRides = 0x0203E040u;  // The record of what each player rides: the low half of its actor.
constexpr std::uint32_t kPlaneNoLife = 0x0801F8E4u, kPlaneGoesOff = 0x0801F718u, kNoLifeLeft = 0x20u, kNoLifeSteps = 0x60u;  // Its last states, and where the first one counts down.
constexpr int kPlaneBody = 0x28, kNoCanopy = 0x23, kMissile = 0x29, kFlame = 0x2A, kFlames = 2;
// The missile's tilts, a step each from when it is let go, 0 nose down to 5 nose up, and then level, and with each its flame, 0 for none: small ones as it
// lights and then the two of its flight by turns. It leaves a puff each step where they go by, and every other one where they stay, or they would be a lump. As in the player's clip of Metal Slug 3, in half its time, as the GBA's drops for as long.
constexpr int kTilts[] = {2, 1, 0, 0, 1, 2, 3, 4, 5, 5, 4, 4, 4, 4}, kLevel = 3, kWithFlames = 5, kFlamesAsItLights[] = {2, 1, 2, 1, 2, 4, 3, 4}, kTrailEvery = 2;
constexpr std::uint32_t kCanopyDepth = 0xE000u, kLevelManagerData = 0x020001CCu, kAirBattle = 48u;  // The level whose sky goes by.
// The player's parachute, with the bazooka soldier's frames: the code it is in, and its first frame and how many.
constexpr std::uint32_t kChuteFrames = 0x0862968Cu, kSoldierCode = 0x08012000u, kSoldierCodeEnds = 0x0801BC00u;
constexpr int kChute = 0x63, kChutes = 21;
constexpr int kLieHolds = 3;  // Of 256 of a turn, how far from a picture's angle the ground goes before another one takes its place: they are 4 apart.
// A bullet where it ends, from its first step there, and of what it is, in its data: from this on a vehicle's (0x080177D4). Who it hits is by its
// animation, and what of the map by how that is turned and its flips.
constexpr std::uint32_t kHitEnds = 0x080189E8u, kBulletOf = 0xEu, kOfVehicles = 0x13u, kRecordStart = 8u, kOnTheMap = 0x086BD2B8u, kOnAWall = 0x40u, kHitDepth = 0xE0EDu;
constexpr std::uint32_t kFromTheRight = 1u, kUnderACeiling = 2u;
constexpr std::uint32_t kOfTheBigGun = 10u;  // The big machine gun's do the same, by the clip of 2026-12-22.
// How hot the shell is on each step from the first one: measured in the player's clip.
constexpr int kHeats[] = {9, 9, 9, 9, 9, 8, 8, 7, 7, 6, 5, 5, 4, 3, 2, 1, 0}, kHeatCount = 10;
// The dust: this far behind the tank's place, on steps it drives at so much or more. In the clip a cloud comes after another by 4 to 17 steps, with no rule seen.
constexpr int kDustBehind = 28, kDustEvery = 4, kDrives = 1;
constexpr std::uint32_t kDustDepth = 0x8000u, kDustChance = 160u;  // Of 256, each so many steps.
constexpr std::uint16_t kGone = 2u;  // Steps with no news of an actor after which it is another one.

msa::Sheet g_sheet, g_effects, g_walker_smoke, g_plane_effects;  // As it is, which is only copied from, and a copy for what has colors of its own: the first use of a sheet puts its colors in.
bool g_on = true, g_loaded = false, g_log = false;  // MSA_SLUGS_LOG=1: each bullet's end.

// The cannon's flash and smoke on each lie of the ground, as tools/slug_bodies.py orders them.
constexpr const char* kCannons[] = {"cann0", "cann1", "cann2", "cann3", "cann4", "cann5", "cann6", "cann7", "cann8", "cann9", "cann10", "cann11", "cann12", "cann13", "cann14", "cann15", "cann16", "cann17", "cann18"};
constexpr int kFlat = 9;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

// What is known of an actor from the steps it was seen: it goes by the step counter, so that a state or a rewind starts it anew.
struct Seen {
    std::uint16_t first = 0u, last = 0u;
    int x = 0, shot = 0, lie = -1;
};
std::map<std::uint32_t, Seen> g_leaving, g_shells, g_hits, g_smokes, g_tanks, g_guns, g_missiles, g_planes;

// The actor's, and whether it is new in this step.
std::pair<Seen*, bool> seen(std::map<std::uint32_t, Seen>& all, std::uint32_t actor) {
    const std::uint16_t now = msa::read16(kSteps);
    const auto [found, added] = all.try_emplace(actor);
    const bool fresh = added || static_cast<std::uint16_t>(now - found->second.last) > kGone;
    if (fresh) found->second = {now, now};
    found->second.last = now;
    return {&found->second, fresh};
}

// The colors that the game draws an actor with, by its palette's slot on the drawer's stack: the tank's, the red one's, those of their blink, or the second
// tank's, which arcade_tanks.cpp makes. What is of no entry of a palette goes with its light.
// The plane's as it is lost or goes off by itself, in place of the GBA's flat red, measured entry by entry in the player's clip (2026-12-22, 20.33): red, but for one step of every three,
// when it is itself with a light on one of its colors, from the darkest to the lightest and over again. The first of each is the sheet's own dark one, and 0 is as it is.
constexpr std::uint32_t kDyedFirst = 0x2000u, kDyes = 5u;  // One past them is the plane as it is.
constexpr std::uint16_t rgb(int r, int g, int b) { return static_cast<std::uint16_t>(0x8000 | r | g << 5 | b << 10); }
constexpr std::uint16_t kPlaneDyes[kDyes][10] = {
    {rgb(9, 4, 0), rgb(31, 31, 30), rgb(30, 21, 14), rgb(25, 17, 9), rgb(18, 10, 4), rgb(12, 5, 0), rgb(6, 3, 0), rgb(30, 26, 12), rgb(26, 18, 4), rgb(21, 12, 0)},
    {rgb(25, 29, 31), 0u, 0u, 0u, 0u, 0u, rgb(21, 26, 28), 0u, 0u, 0u},
    {0u, 0u, 0u, 0u, 0u, rgb(21, 26, 26), 0u, 0u, 0u, 0u},
    {0u, 0u, 0u, 0u, rgb(20, 23, 21), 0u, 0u, 0u, 0u, 0u},
    {0u, 0u, 0u, rgb(31, 30, 26), 0u, 0u, 0u, 0u, 0u, 0u},
};
struct Look {
    std::uint32_t id;
    bool tinted;
    std::uint32_t key() const { return id | (tinted ? 0x10000u : 0u); }
    std::uint16_t dyed(std::uint32_t number) const { return id >= kDyedFirst && id < kDyedFirst + kDyes && number < 10u ? kPlaneDyes[id - kDyedFirst][number] : 0u; }
    std::uint16_t entry(std::uint32_t number) const {
        if (id < kDyedFirst) return of(id, number);
        const std::uint16_t color = number == 0u ? 0u : dyed(number);
        return color != 0u ? color : of(kPlanePalette, number);
    }
    std::uint16_t of(std::uint32_t id, std::uint32_t number) const { return shown(msa::read16(msa::read32(kPalettes + (id >> 9) * 4u) + (id & 0x1FFu) * 32u + number * 2u) & 0x7FFFu); }
    // A color of the sheet's own, and the entry that is in its place in any other palette of the tank's, as those of a blink, or 0.
    std::uint16_t own(std::uint32_t color, std::uint32_t stands_for = 0u) const {
        if (stands_for != 0u && id >= kDyedFirst) return dyed(0u) != 0u ? dyed(0u) : shown(color & 0x7FFFu);
        if (stands_for != 0u && id != kBlackPalette && id != kWalkerPalette && id != kPlanePalette) return entry(stands_for);
        const bool lit = id == 0x125u || id == 0x126u || id == 0x129u || id == 0x130u;
        return shown(lit ? ((color >> 1) & 0x3DEFu) + 0x318Cu : color & 0x7FFFu);
    }
    std::uint16_t shown(std::uint32_t color) const { return static_cast<std::uint16_t>(0x8000u | (tinted ? msa::second_tank_color(color) : color)); }
};

Look look_of(std::uint32_t actor) {
    const std::uint32_t slot = msa::read32(g_cpu.R[13] + 4u) & 0xFFu;
    return {msa::palette_id(slot), msa::tinted_palette(actor, slot) != slot};
}

// The sheet in those colors: the gun's.
msa::Sheet& worn(std::uint32_t actor) {
    static std::map<std::uint32_t, msa::Sheet> copies;
    const Look look = look_of(actor);
    const auto [found, is_new] = copies.try_emplace(look.key(), g_sheet);
    msa::Sheet& sheet = found->second;
    if (!is_new) return sheet;
    sheet.colored = true;
    for (msa::SheetCel& cel : sheet.cels) {
        for (auto& pixels : cel.pixels) {
            for (std::uint16_t& pixel : pixels) {
                if (pixel == 0u) continue;
                pixel = (pixel & 0xC000u) == 0x4000u ? look.entry(pixel & 15u) : look.own(pixel);
            }
        }
    }
    return sheet;
}

// The bodies: each frame of the GBA's table on each lie of the ground, with pixels that are entries of the tank's palette, or from kFirstOwn on colors of the
// sheet's own. They are given the colors of a palette one by one, as each is first shown.
constexpr std::uint8_t kFirstOwn = 16u;
struct Body {
    std::int16_t left, top;
    std::uint16_t width, height;
    std::uint32_t at;
};
struct OwnColor {
    std::uint16_t color, stands_for;
};
struct Bodies {
    std::vector<std::int16_t> lies;  // The columns' angles.
    std::vector<std::uint16_t> index;
    std::vector<OwnColor> own;
    std::vector<Body> cels;
    std::vector<std::uint8_t> pixels;
    std::unordered_map<std::uint32_t, std::vector<std::uint16_t>> dressed;
} g_bodies, g_black, g_launcher, g_walker, g_plane, g_plane_gun;

template <typename T>
void read_all(std::ifstream& file, std::vector<T>* list, std::size_t count) {
    list->resize(count);
    file.read(reinterpret_cast<char*>(list->data()), static_cast<std::streamsize>(count * sizeof(T)));
}

bool load_bodies(const char* name, std::uint32_t table, std::size_t columns, Bodies* bodies) {
    std::ifstream file(msa::next_to_exe(name), std::ios::binary);
    char magic[4] = {};
    std::uint32_t head[5] = {};
    file.read(magic, sizeof(magic));
    file.read(reinterpret_cast<char*>(head), sizeof(head));
    if (!file || std::string(magic, 4) != "MSBB" || head[0] != table || head[1] > 1024u || head[2] != columns || head[3] > 0xFFFFu || head[4] > 256u - kFirstOwn) return false;
    Bodies read;
    read_all(file, &read.lies, head[2]);
    read_all(file, &read.index, static_cast<std::size_t>(head[1]) * head[2]);
    read_all(file, &read.cels, head[3]);
    read_all(file, &read.own, head[4]);
    if (!file) return false;
    std::size_t size = 0u;
    for (const Body& cel : read.cels) size = std::max(size, static_cast<std::size_t>(cel.at) + static_cast<std::size_t>(cel.width) * cel.height);
    read_all(file, &read.pixels, size);
    if (!file) return false;
    *bodies = std::move(read);
    return true;
}

// One of them, in the colors that the game draws the actor with.
bool dressed(Bodies& bodies, int frame, int column, std::uint32_t actor, bool flipped, msa::Picture* picture, std::uint32_t dye = 0u) {
    if (frame < 0 || bodies.lies.empty()) return false;
    const std::size_t place = static_cast<std::size_t>(frame) * bodies.lies.size() + static_cast<std::size_t>(column);
    if (place >= bodies.index.size() || bodies.index[place] >= bodies.cels.size()) return false;
    const std::uint32_t number = bodies.index[place];
    const Body& cel = bodies.cels[number];
    const Look look = dye != 0u ? Look{dye, false} : look_of(actor);
    const auto [found, is_new] = bodies.dressed.try_emplace(number | look.id << 16 | (look.tinted ? 1u << 30 : 0u) | (flipped ? 1u << 31 : 0u));
    std::vector<std::uint16_t>& pixels = found->second;
    if (is_new) {
        pixels.resize(static_cast<std::size_t>(cel.width) * cel.height);
        for (std::size_t n = 0u; n < pixels.size(); ++n) {
            const std::size_t row = n / cel.width, across = n % cel.width;
            const std::uint8_t pixel = bodies.pixels[cel.at + row * cel.width + (flipped ? cel.width - 1u - across : across)];
            if (pixel == 0u) continue;
            if (pixel < kFirstOwn) {
                pixels[n] = look.entry(pixel);
            } else if (static_cast<std::size_t>(pixel - kFirstOwn) < bodies.own.size()) {
                const OwnColor& own = bodies.own[pixel - kFirstOwn];
                pixels[n] = look.own(own.color, own.stands_for);
            }
        }
    }
    *picture = {flipped ? -(cel.left + cel.width) : cel.left, cel.top, cel.width, cel.height, pixels.data()};
    return true;
}

bool is_tank(std::uint32_t frames) { return frames == kTankFrames || frames == kBlackTankFrames; }

// Which lie of the ground the pictures of a tank go by, the same for both, or -1 with no bodies. On a slope made of steps the angle wavers a little, so it holds.
int lie_of(std::uint32_t tank) {
    const std::vector<std::int16_t>& lies = g_bodies.lies.empty() ? g_black.lies : g_bodies.lies;
    if (lies.empty()) return -1;
    const int angle = static_cast<std::int16_t>(msa::read16(msa::read32(tank + kData) + kGround)) / 256;
    int& lie = seen(g_tanks, tank).first->lie;
    if (lie >= 0 && std::abs(lies[static_cast<std::size_t>(lie)] - angle) < kLieHolds) return lie;
    lie = 0;
    for (std::size_t n = 1u; n < lies.size(); ++n) {
        if (std::abs(lies[n] - angle) < std::abs(lies[static_cast<std::size_t>(lie)] - angle)) lie = static_cast<int>(n);
    }
    return lie;
}

int angle_of(std::uint32_t actor) { return ((msa::read8(msa::read32(actor + kAnimation) + kRecordAngle) + 4) >> 3) % kAngles; }

bool shows(msa::Sheet& sheet, const char* set, int index, bool flipped, msa::Picture* picture) {
    const msa::SheetCel* const cel = msa::sheet_cel(sheet, set, static_cast<std::size_t>(index));
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

// The colors of the game's plane on each step since it has no life left, which its data counts down, or goes off by itself: itself on the first, and then red but for every third.
std::uint32_t dye_of_plane(std::uint32_t plane) {
    if (!msa::arcade_enemies() || msa::actor_number(plane) < 0 || msa::read32(plane + kFrames) != kPlaneFrames || msa::is_mariner(plane) || msa::is_copter(plane)) return 0u;
    const std::uint32_t state = msa::read32(plane + kState) & ~1u;
    int age = 0;
    if (state == kPlaneNoLife) {
        age = static_cast<int>(kNoLifeSteps) - msa::read8(msa::read32(plane + kData) + kNoLifeLeft);
    } else if (state == kPlaneGoesOff) {
        const Seen* leaving = seen(g_leaving, plane).first;
        age = static_cast<std::uint16_t>(leaving->last - leaving->first);
    } else {
        return 0u;
    }
    if (age <= 0) return kDyedFirst + kDyes;
    return kDyedFirst + (age % 3 == 2 ? 1u + static_cast<std::uint32_t>(age / 3) % (kDyes - 1u) : 0u);
}

// The gun. A shot is five steps, the GBA's frames 1, 2, 2, 3 and 3, with its bullets on the second one and two after, and the arcade's a ball, a leaf as the
// first bullet comes out, nothing, a thin one and a streak.
bool gun_art(std::uint32_t actor, int frame, bool flipped, msa::Picture* picture) {
    if (frame >= kLostFrame) return frame < kLostFrame + kLostFrames && shows(worn(actor), "gunlost", frame - kLostFrame, flipped, picture);
    const std::uint32_t record = msa::read32(actor + kAnimation), at = msa::read32(record);
    const bool goes_on = s16(record + kRecordLeft) > 0;
    const char* const set = at == kShotStarts ? "gunball" : frame == kGunFrame ? "gun" : frame == kGunFrame + 1 ? (goes_on ? "gun" : "gunleaf") : goes_on ? "gunstrk" : "gunthin";
    return shows(worn(actor), set, angle_of(actor), false, picture);
}

// The plane's gun: a row at rest, the four of a shot, on the same five steps as the tank's, and the 11 as it flies off.
bool plane_gun_art(std::uint32_t actor, int frame, msa::Picture* picture) {
    if (frame >= kLostFrame) return frame < kLostFrame + kLostFrames && dressed(g_plane_gun, frame - kLostFrame + 5, 0, actor, false, picture);
    const std::uint32_t record = msa::read32(actor + kAnimation), at = msa::read32(record);
    const bool goes_on = s16(record + kRecordLeft) > 0;
    const int row = at == kShotStarts ? 1 : frame == kGunFrame ? 0 : frame == kGunFrame + 1 ? (goes_on ? 0 : 2) : goes_on ? 4 : 3;
    return dressed(g_plane_gun, row, angle_of(actor), actor, false, picture, dye_of_plane(msa::read32(actor + kParent)));
}

bool shell_art(std::uint32_t actor, msa::Picture* picture) {
    const Seen* const shell = seen(g_shells, actor).first;
    const int age = static_cast<std::uint16_t>(shell->last - shell->first);
    if (age == 0) return true;  // Not to be seen yet: in the clip it comes out of the flash's second picture.
    const int heat = kHeats[std::min<std::size_t>(static_cast<std::size_t>(age - 1), std::size(kHeats) - 1u)];
    return shows(g_effects, "shell", angle_of(actor) * kHeatCount + heat, false, picture);
}

// A tank's body, on the lie of its ground.
bool body_art(std::uint32_t actor, bool black, int frame, bool flipped, msa::Picture* picture) {
    const int lie = lie_of(actor);
    if (lie < 0) return false;
    const std::uint32_t record = msa::read32(actor + kAnimation), at = msa::read32(record);
    const Jump& jump = black ? kBlackJump : kJump;
    const std::uint32_t first = jump.starts + kJumpSteps;
    if (msa::read32(record + kRecordStart) == jump.starts && at >= first && (at - first) / kJumpStep < std::size(kJumpShapes)) {
        const int shape = kJumpShapes[(at - first) / kJumpStep];
        for (std::size_t row = 0u; row < std::size(jump.rows); ++row) {
            if (frame == jump.rows[row] || frame == jump.rows[row] + 1) {
                frame = shape < 2 ? jump.rows[row] + shape : jump.more[row] + shape - 2;
                break;
            }
        }
    }
    for (const Hatch& hatch : kHatches) {
        if (at == hatch.at) frame = msa::read16(record + kRecordLeft) == 0u ? hatch.first : hatch.second;
    }
    return dressed(black ? g_black : g_bodies, frame, lie, actor, flipped, picture);
}

// The black one's launcher, at each of 32 angles.
bool launcher_art(std::uint32_t actor, int frame, msa::Picture* picture) {
    const bool goes_on = s16(msa::read32(actor + kAnimation) + kRecordLeft) > 0;
    const int shot = frame - kLauncherFrame;
    return dressed(g_launcher, shot < 2 ? shot : shot * 2 - (goes_on ? 1 : 2), angle_of(actor), actor, false, picture);
}

// The cannon's smoke stays in the world, and goes on after the game's, which is shorter. On a slope it goes as the tank that fired lies.
bool smoke_art(std::uint32_t actor, int frame, bool flipped, msa::Picture* picture) {
    if (frame >= kInTheAir) return frame < kInTheAir + 3 && shows(g_effects, "cannair", (frame - kInTheAir + 1) % 3, flipped, picture);
    if (frame < 0) return false;
    if (seen(g_smokes, actor).second && frame == 0) {
        const std::uint32_t body = msa::read32(actor + kBody);
        const std::uint32_t tank = msa::read32(actor + kParent);
        const bool walker = msa::actor_number(tank) >= 0 && msa::read32(tank + kFrames) == kWalkerFrames && !g_walker_smoke.cels.empty();
        const int lie = msa::actor_number(tank) >= 0 && is_tank(msa::read32(tank + kFrames)) ? lie_of(tank) : -1;
        msa::sheet_effect(walker ? g_walker_smoke : g_effects, walker ? "gcann" : kCannons[lie < 0 ? kFlat : lie], s16(body + kBodyX), s16(body + kBodyY), msa::read8(actor + kPriority) & 3, msa::read32(g_cpu.R[13] + 0x28u) & 0xFFFFu, 1, true, flipped);
    }
    return true;
}

// The number in a table of the frame being drawn, whose address is in r0, or -1.
int number_drawn(std::uint32_t table, int count) {
    static std::map<std::uint32_t, std::unordered_map<std::uint32_t, int>> tables;
    std::unordered_map<std::uint32_t, int>& numbers = tables[table];
    if (numbers.empty()) {
        for (int n = 0; n < count; ++n) numbers.emplace(msa::read32(table + static_cast<std::uint32_t>(n) * 4u), n);
    }
    const auto found = numbers.find(g_cpu.R[0]);
    return found == numbers.end() ? -1 : found->second;
}

// Whose missile it is, as it does not say: of the planes being drawn the nearest, or 0.
std::uint32_t plane_near(int x, int y) {
    const std::uint16_t now = msa::read16(kSteps);
    std::uint32_t nearest = 0u;
    int least = 0;
    for (const auto& [plane, seen_at] : g_planes) {
        if (static_cast<std::uint16_t>(now - seen_at.last) > kGone) continue;
        const std::uint32_t body = msa::read32(plane + kBody);
        const int away = std::abs(s16(body + kBodyX) - x) + std::abs(s16(body + kBodyY) - y);
        if (nearest == 0u || away < least) nearest = plane, least = away;
    }
    return nearest;
}

// Lost, and with nobody in it any more, as the seat leaves it before its end: with no canopy, in the pictures and the order that the game has for one that goes off by itself.
constexpr int kSways[] = {0x23, 0x24, 0x25, 0x24, 0x23, 0x26, 0x27, 0x26};
bool left_by_the_seat(std::uint32_t plane) {
    if ((msa::read32(plane + kState) & ~1u) != kPlaneNoLife || !msa::seat_throws_out(plane)) return false;
    return msa::read16(kRides) != (plane & 0xFFFFu) && (msa::second_soldier() == 0u || msa::read16(kSecondRides) != (plane & 0xFFFFu));
}

// The plane's body, its missile or that one's flame. With no canopy left, it goes off by itself, and the missile leaves smoke: the ROM has both and shows neither.
bool plane_art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    int frame = number_drawn(kPlaneFrames, kFlame + kFlames);
    if (frame >= 0 && frame < kNoCanopy && left_by_the_seat(actor)) frame = kSways[msa::read16(kSteps) % std::size(kSways)];
    if (frame < 0 || frame == kPlaneBody) return false;
    const std::uint32_t body = msa::read32(actor + kBody), depth = msa::read32(g_cpu.R[13] + 0x28u) & 0xFFFFu;
    const int x = s16(body + kBodyX), y = s16(body + kBodyY), priority = msa::read8(actor + kPriority) & 3;
    if (frame < kPlaneBody) {
        const auto [plane, fresh] = seen(g_planes, actor);
        if (!fresh && frame >= kNoCanopy && plane->shot < kNoCanopy && msa::arcade_enemies()) {
            msa::sheet_effect(g_plane_effects, "canopy", x, y, priority, kCanopyDepth, 1, false, flipped);
            msa::sheet_effect(g_plane_effects, "cloud", x, y, priority, depth, 2, true, flipped, actor);
        }
        plane->shot = frame;
        if (!dressed(g_plane, frame, 0, actor, flipped, picture, dye_of_plane(actor))) return false;
        picture->in_order = true;
        return true;
    }
    if (g_plane_effects.cels.empty()) return false;
    if (frame != kMissile) return true;  // Its flame is in the missile's picture.
    const auto [missile, fresh] = seen(g_missiles, actor);
    const int age = static_cast<std::uint16_t>(missile->last - missile->first);
    if (fresh) missile->shot = -1;
    if (age != missile->shot && msa::arcade_enemies()) {
        if (const std::uint32_t plane = age == 0 ? plane_near(x, y) : 0u; plane != 0u) {
            const std::uint32_t from = msa::read32(plane + kBody);
            msa::sheet_effect(g_plane_effects, "launch", s16(from + kBodyX), s16(from + kBodyY), priority, depth, 1, false, flipped, plane);
        }
        const bool air = msa::read16(msa::read32(msa::read32(kLevelManagerData)) + 2u) == kAirBattle;
        if (air || age % kTrailEvery == 0) msa::sheet_effect(g_plane_effects, air ? "trailair" : "trail", x, y, priority, depth, 1, true, flipped);
    }
    missile->shot = age;
    const int tilt = age < static_cast<int>(std::size(kTilts)) ? kTilts[age] : kLevel;
    const int flame = age < static_cast<int>(std::size(kFlamesAsItLights)) ? kFlamesAsItLights[age] : 3 + (age & 1);
    if (!shows(g_plane_effects, "missile", tilt * kWithFlames + flame, flipped, picture)) return false;
    picture->in_order = true;
    picture->each = true;
    return true;
}

bool chute_art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    const std::uint32_t state = msa::read32(actor + kState);
    if (state < kSoldierCode || state >= kSoldierCodeEnds) return false;
    const int frame = msa::sheet_frame(actor);
    return frame >= kChute && frame < kChute + kChutes && shows(g_plane_effects, "chute", frame - kChute, flipped, picture);
}

// The way of a move as the walker's legs go by it, of 128 for half a turn, as 0x0802C358 works it out: 64 straight up or down, less going ahead and up.
int way_of(int ahead, int up) {
    const auto scaled = [](int value) { return static_cast<int>(static_cast<std::int16_t>(value)) >> 1; };
    const int x = scaled(static_cast<std::int32_t>(static_cast<std::uint32_t>(ahead) << 7) >> 16), y = scaled(static_cast<std::int32_t>(static_cast<std::uint32_t>(up) << 4) >> 16);
    const std::uint32_t across = static_cast<std::uint32_t>(std::abs(x)) & 0xFFu, along = static_cast<std::uint32_t>(std::abs(y)) & 0xFFu;
    const auto log = [](std::uint32_t n) { return static_cast<int>(static_cast<std::int8_t>(msa::read8(kLogs + n))); };
    const std::uint32_t angle = along == 0u ? 0u : across == 0u ? 0x40u : msa::read8(kAngles128 + static_cast<std::uint32_t>(static_cast<std::int8_t>(log(along) - log(across)) + 0x80));
    return static_cast<int>((angle ^ ((x < 0) != (y < 0) ? 0xFFu : 0u)) & 0x7Fu);
}

// Which picture its legs have in the air.
int in_the_air(std::uint32_t walker, bool flipped) {
    static std::unordered_map<std::uint32_t, std::array<int, 2>> ways;  // The step it was asked last, and the way they had.
    const int now = msa::read16(kSteps);
    const auto [found, fresh] = ways.try_emplace(walker, std::array<int, 2>{now - 2, kStandsUp});
    auto& [step, way] = found->second;
    if (step != now) {
        if (((now - step) & 0xFFFF) != 1) way = kStandsUp;
        step = now;
        const std::uint32_t body = msa::read32(walker + kBody);
        const int ahead = static_cast<std::int32_t>(msa::read32(body + kBodyRises - 4u));
        way += (way_of(flipped ? -ahead : ahead, static_cast<std::int32_t>(msa::read32(body + kBodyRises))) - way) >> 3;
    }
    return kFirstOfTheAir + kAirFrames[way >> 3 & 15];
}

// The body with the flame of its second jump behind it.
void with_flame(std::uint32_t walker, int frame, bool flipped, msa::Picture* picture) {
    const int left = frame >= kFirstBodyInTheAir && frame <= kLastBodyInTheAir ? static_cast<int>(msa::read8(msa::read32(walker + kData) + kPushes)) : 0;
    if (left == 0 || left > kMostPushes) return;
    const int lean = frame <= kFirstLeaning && frame >= kFirstOfTheAir ? std::min(kFirstLeaning + 1 - frame, kLeans) : 0, which = lean * kFlames3 + (kMostPushes - left) % kFlames3;
    msa::Picture flame = {};
    if (!shows(g_walker_smoke, "flame", which, flipped, &flame)) return;
    static std::map<std::pair<const std::uint16_t*, int>, std::vector<std::uint16_t>> made;  // By the body's picture, which stays, and the flame's.
    const int x = std::min(picture->left, flame.left), y = std::min(picture->top, flame.top);
    const int width = std::max(picture->left + picture->width, flame.left + flame.width) - x, height = std::max(picture->top + picture->height, flame.top + flame.height) - y;
    const auto [found, is_new] = made.try_emplace({picture->pixels, which});
    if (is_new) {
        found->second.resize(static_cast<std::size_t>(width) * height);
        for (const msa::Picture* part : {&flame, picture}) {
            for (int n = 0; n < part->width * part->height; ++n) {
                if (part->pixels[n] == 0u) continue;
                found->second[static_cast<std::size_t>((part->top - y + n / part->width) * width + part->left - x + n % part->width)] = part->pixels[n];
            }
        }
    }
    *picture = {x, y, width, height, found->second.data()};
}

// One of the walker's frames, its body or its arm, whose address is in r0.
bool walker_art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    int frame = number_drawn(kWalkerFrames, kWalkerFrameCount);
    if (frame < 0) return false;
    if (frame >= kFirstOfTheAir && frame <= kLastOfTheAir) frame = in_the_air(actor, flipped);
    if (!dressed(g_walker, frame, 0, actor, flipped, picture)) return false;
    with_flame(actor, frame, flipped, picture);
    picture->in_order = true;
    picture->each = true;
    return true;
}

// Dust behind the tracks as it drives on the ground, where it is as it is drawn.
void tank_drawn(std::uint32_t actor) {
    const auto [tank, fresh] = seen(g_tanks, actor);
    const std::uint32_t body = msa::read32(actor + kBody);
    const std::uint16_t step = tank->last;
    const int x = s16(body + kBodyX), moved = x - tank->x;
    if (!fresh && tank->shot == step) return;  // It draws more than one frame.
    tank->shot = step;
    tank->x = x;
    if (fresh || std::abs(moved) < kDrives || (msa::read8(actor + kFlip) & kOnGround) == 0u || !msa::arcade_enemies()) return;
    if ((step - tank->first) % kDustEvery != 0 || (msa::sheet_chance(actor) & 0xFFu) >= kDustChance) return;
    const bool left = moved < 0;
    msa::sheet_effect(g_effects, "dust", x + (left ? kDustBehind : -kDustBehind), s16(body + kBodyY), msa::read8(actor + kPriority) & 3, kDustDepth, 1, false, left);
}

bool bullet_is_ours(std::uint32_t actor) {
    const std::uint32_t of = msa::read8(msa::read32(actor + kData) + kBulletOf);
    return of >= kOfVehicles || of == kOfTheBigGun || msa::fat_shot(actor);
}

bool hit_is_ours(std::uint32_t actor) { return msa::read32(actor + kState) == (kHitEnds | 1u) && bullet_is_ours(actor); }

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    if (hit_is_ours(actor)) return g_hits.count(actor) != 0u;
    if (msa::is_mariner(actor) || msa::is_copter(actor)) return false;  // The submarine, mariner.cpp's, and the helicopter, copter.cpp's.
    const std::uint32_t frames = msa::read32(actor + kFrames);
    if (frames == kWalkerFrames) return walker_art(actor, flipped, picture);
    if (frames == kPlaneFrames) return plane_art(actor, flipped, picture);
    if (frames == kChuteFrames) return chute_art(actor, flipped, picture);
    if (frames != kGunFrames && !is_tank(frames)) return false;
    const int frame = msa::sheet_frame(actor);
    if (frames == kBlackTankFrames) {
        if (msa::read32(actor + kState) == kGunState) return frame >= kLauncherFrame && frame < kLauncherFrame + 4 && launcher_art(actor, frame, picture);
        tank_drawn(actor);
        return body_art(actor, true, frame, flipped, picture);
    }
    if (frames == kTankFrames) {
        if (frame >= 0 && frame < kFirstBody) return smoke_art(actor, frame, flipped, picture);
        tank_drawn(actor);
        return body_art(actor, false, frame, flipped, picture);
    }
    if (msa::read32(actor + kState) == kGunState && msa::read8(msa::read32(actor + kData) + kGunKind) == kPlaneGun && !g_plane_gun.lies.empty()) {
        return !msa::mariner_hides_gun(actor) && plane_gun_art(actor, frame, picture);
    }
    return frame == kShellFrame ? shell_art(actor, picture) : frame >= kGunFrame && gun_art(actor, frame, flipped, picture);
}

// Each step of a bullet where it ended: on its first one, what it does there, which goes on by itself.
void hit_ends(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return;
    if (!bullet_is_ours(actor) || !seen(g_hits, actor).second) return;
    const std::uint32_t record = msa::read32(actor + kAnimation), body = msa::read32(actor + kBody), flip = msa::read8(actor + kFlip);
    const bool on_the_map = msa::read32(record + kRecordStart) == kOnTheMap, wall = msa::read8(record + kRecordAngle) == kOnAWall;
    const char* const set = !on_the_map ? "hitbody" : wall ? "hitwall" : (flip & kUnderACeiling) != 0u ? "hitceil" : "hitfloor";
    if (g_log) std::fprintf(stderr, "[msa] slugs: step %u, %s at %d,%d, flips %u\n", msa::read16(kSteps), set, s16(body + kBodyX), s16(body + kBodyY), flip & 3u);
    msa::sheet_effect(g_effects, set, s16(body + kBodyX), s16(body + kBodyY), msa::read8(actor + kPriority) & 3, kHitDepth, 1, true, wall && (flip & kFromTheRight) != 0u);
}

void changed(bool on) { g_on = on; }

void install() {
    g_log = std::getenv("MSA_SLUGS_LOG") != nullptr;
    std::vector<std::string> sets = {"gun", "gunball", "gunleaf", "gunthin", "gunstrk", "gunlost", "hitfloor", "hitceil", "hitwall", "hitbody", "cannair", "shell", "dust"};
    sets.insert(sets.end(), std::begin(kCannons), std::end(kCannons));
    g_loaded = msa::load_sheet("slugs.bin", 0x120u, sets, &g_sheet);
    if (!g_loaded) return;
    load_bodies("slug_bodies.bin", kTankFrames, std::size(kCannons), &g_bodies);
    load_bodies("black_hound.bin", kBlackTankFrames, std::size(kCannons), &g_black);
    load_bodies("black_mortar.bin", kBlackTankFrames, kAngles, &g_launcher);
    load_bodies("slug_gunner.bin", kWalkerFrames, 1u, &g_walker);
    msa::load_sheet("gunner_fx.bin", 0x120u, {"gcann", "flame"}, &g_walker_smoke);
    load_bodies("slug_flyer.bin", kPlaneFrames, 1u, &g_plane);
    load_bodies("flyer_gun.bin", kPlaneFrames, kAngles, &g_plane_gun);
    msa::load_sheet("flyer_fx.bin", 0x120u, {"missile", "launch", "trail", "trailair", "cloud", "canopy", "chute"}, &g_plane_effects);
    g_effects = g_sheet;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kHitEnds, hit_ends);
}

}  // namespace

MSA_LIVE_FEATURE(slug_art, "slug_art", nullptr, install, nullptr, changed);
