// Enemy soldiers' deaths, and their blood, drawn from the player's sheets (art/sprites/muertes soldado, art/sprites/sangre.png), which
// tools/soldier_deaths.py cuts into build/soldier_deaths.bin. See CLAUDE.md, "Soldiers' deaths".
//
// A soldier in uniform (by its palette) that the game puts in one of its deaths is not drawn by the game any more: its picture is one of the
// sheet's, chosen by what killed it, the record of the hit that 0x0805DB08 last got for it. It goes on by itself, with its own fall, flight or
// run, after the game's actor is gone, and its colors are those of the soldier's palette as it died. Only a picture: nothing of it feeds the game.
//
// MSA_DEATH_LOG=1 prints each hit that does damage to an actor that is not a player, with its record, and each state the actor goes through after.
#include "mods.h"

#include "gba_ppu.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace {

constexpr std::uint32_t kDamage = 0x0805DB08u;  // (attacker, target, the attack's record, ?, damage on the stack at +4)
constexpr std::uint32_t kDrawFrame = 0x080026DCu, kAfterActorDrawn = 0x0801191Fu, kAfterActorDrawnFromSet = 0x080119E7u;
// The game's voice of a soldier's death is in its animation: the command 05 nn, at 0x08011A62 in 0x08011638 with the actor in r8, starts song nn
// (57, measured) by a call to 0x08071FA8 at 0x08011A66.
constexpr std::uint32_t kStartSong = 0x08071FA8u, kAfterAnimationSound = 0x08011A6Bu;
// The player's screams take its place, by what kills: any of four by bullets and blows, as in the arcade, and only its own by fire, and by the shotgun or a slug.
// By an explosion the fire one or another. msa::scream in game_sounds.cpp, with the files that sounds.ini says.
constexpr std::uint32_t kSortedToOamBuffer = 0x080028E4u, kBufferToOam = 0x08002B00u, kSpritesBeingBuilt = 0x03000C88u;
constexpr std::uint32_t kFade = 0x030020B0u, kSendPalettes = 0x08003B64u;
constexpr std::uint32_t kSpriteList = 0x03000D90u, kSpriteListSize = 12u, kSpriteListDepth = 8u, kSpriteCount = 0x03000C80u;
constexpr std::uint32_t kPlayer = 0x020048A0u, kSteps = 0x03002B00u, kFreeActor = 0x080040A9u, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
constexpr std::uint32_t kManagerState = 0x02000108u, kPartComesIn = 0x08009281u;  // The level manager's state, and the one a part fades in with.
constexpr std::uint32_t kType = 4u, kState = 8u, kSlotNow = 0x26u, kFlip = 0x27u, kPriority = 0x2Fu, kDepth = 0x34u, kBody = 0xA4u, kLife = 0xA8u,
                        kHitKind = 0xB4u, kHitSide = 0xB5u, kDead = 0xBCu;
constexpr std::uint32_t kBodySpeedX = 8u, kBodySpeedY = 0xCu, kBodyParent = 0x10u, kBodyX = 0x14u, kBodyY = 0x18u;
constexpr std::uint32_t kRecordClass = 8u, kRecordKind = 0xAu, kRecordFlags = 0xBu, kRecordDamage = 0xCu;
constexpr std::uint32_t kLeaves = 0x0805BB61u, kWaitsToGo = 0x0805BB89u, kAtAWindow = 0x2Cu, kSwims = 0x0Au, kDives = 0x08u;
// An actor of the player's code, as a shot, can keep the type of who had its place before, and it bled as it ended.
constexpr std::uint32_t kEnemyCode = 0x08024000u;
constexpr std::uint32_t kIsDead = 0x80u, kOnGround = 0x80u, kLooksRight = 1u;
constexpr std::uint32_t kGameColors = 0x03001CA8u, kSoldierInDeath = 0x0Cu;

// The game's deaths of soldiers, read from the ROM and seen in the test rooms: on the ground (22 steps), in the air, thrown by an explosion
// (with speed, up to 60 steps), and its last step before the actor goes.
constexpr std::uint32_t kDeathStates[] = {0x0802DE31u, 0x0802DEA9u, 0x0802DD49u, 0x0802DC91u, 0x0805BB61u};

// Soldiers in uniform, by the id of their palette (palettes.txt): green, yellow, blue and red with a rifle, green with a shield, orange.
constexpr std::uint16_t kUniforms[] = {0x006, 0x007, 0x008, 0x009, 0x00A, 0x015, 0x016, 0x017, 0x01B, 0x041, 0x00D, 0x014, 0x020, 0x042, 0x1AD, 0x1B2, 0x021};

// The classes of the hits' records (0x0805D948), measured on soldiers in the test rooms, and records read from the vehicles' code.
constexpr std::uint32_t kClassKnife = 2u, kClassRam = 4u, kClassBlast = 5u, kClassBullet = 6u, kClassFire = 7u, kClassExplosive = 9u, kClassShotgun = 10u,
                        kClassShotgunUp = 11u, kClassHeavy = 12u, kClassShell = 13u, kClassLaser = 15u;
// The shotgun's nine records (read from the ROM): sideways, a box of 88 by 48 in class 10, and up and down, 48 by 96 or 136, in classes 11 and 10, at
// 200 of damage or 240 with a card. Shot up at soldiers on parachutes it hit with 0x0807F998, class 11, which went as a bullet (the player's bug
// mark of 2026-12-10).
constexpr std::uint32_t kShotgunFirst = 0x0807F938u, kShotgunLast = 0x0807F9F8u;
constexpr std::uint32_t kShellHits[] = {0x08080674u, 0x080806BCu, 0x080806A4u, 0x080806D4u};  // The tank's cannon, its shell going through.
constexpr std::uint32_t kShellBlast = 0x0808068Cu;                                                // Its explosion.
constexpr std::uint32_t kTankRams[] = {0x08080088u, 0x08080058u, 0x08080EFCu};                     // A tank's and the walker's body.
// The player's knife: 0x08017230 gives 0x0807F198, or 0x0807F1E0 with card 2, and the hits are the records after those, 0x18 each, all
// with the same box, of classes 2, 3 and 6 and damages 30, 36 and 60 (read from the ROM). The class alone does not say it: 0x0807F2D0 is 6.
constexpr std::uint32_t kKnifeFirst = 0x0807F1B0u, kKnifeLast = 0x0807F2D0u, kRecordSize = 0x18u;
// Each soldier has two blows up close, which their animations call (0A 06 and 0A 07) and which share some of those records, so it goes by which of the two
// functions ran. Tyra's second is with the butt of her gun, animations 0x28, 0x6B and 0x6D: no blood, and nobody bursts (the player's word of 2026-12-23).
constexpr std::uint32_t kFirstBlow = 0x0801660Cu, kSecondBlow = 0x08016660u, kActorData = 0xCCu;

enum Set { kShot0, kShot1, kShot2, kShot3, kShot4, kKnifeAny, kKnifeGround, kBlownAir, kBlownGround, kThrown, kBurnRun, kBurnEnd, kButtFront, kButtBack, kBloodShot, kBloodKnife1,
           kBloodKnife2, kBloodBig, kSetCount };
constexpr const char* kSetNames[kSetCount] = {"shot0", "shot1", "shot2", "shot3", "shot4", "knifeany", "knifegnd", "blownair", "blowngnd", "thrown", "burnrun",
                                              "burnend", "buttfrnt", "buttback", "bloodsht", "bloodkn1", "bloodkn2", "bloodbig"};

using Kind = msa::DeathKind;

// Motion in 16ths of a pixel a step, Y up as the game's world has it.
constexpr int kUnit = 16;
constexpr int kGravity = 9, kFallMost = -6 * kUnit;
constexpr int kThrownSide = 34, kThrownUp = 72;
constexpr int kBlownSide = 24, kBlownUp = 104;
constexpr int kLeapUp = 48;  // Out of a window.
constexpr int kBurnSpeed = 20, kBurnSteps = 32;
constexpr int kFeetCanClimb = 6, kFeetCanDrop = 10;
constexpr int kChest = 20, kMiddle = 18;  // Rows up from the feet.
// The bullets' blood sprays ahead of the soldier, from its chest, in the sheet's other way: sangre.png's first row goes to the right, the soldiers
// to the left. Measured in the player's picture of how it should be (12 pixels a pixel, 2026-12-10): with the soldier's first frame of a bullet's
// death at its place, the blood's first frame, mirrored, fits it in all its 168 pixels with its middle 26 ahead of the body and 19 over the feet.
constexpr int kShotBloodAhead = 26, kShotBloodUp = 19;
// The knife's jet, sangre.png's third row, comes out of the neck, up and ahead, also the other way than the sheet has it: in the player's picture of it
// (2026-12-16) its third frame, mirrored, is there in all its pixels. So its foot, 11 to a side of its middle and 13 under it, goes on the neck of the
// body that the knife's sheet cuts, 2 ahead of its place and 25 over its feet.
constexpr int kJetAhead = 13, kJetUp = 38;
constexpr int kHoldSteps = 20, kBlinkSteps = 12;
// Each frame of a sheet, of a death or of blood, shows for two steps, a frame and a frozen one, as the game's own animations (the player's word):
// one a step, they went by at twice the speed.
constexpr int kStepsAFrame = 2;
constexpr int kMostDeaths = 48;

struct Cel {
    int left = 0, top = 0, width = 0, height = 0;
    std::vector<std::uint16_t> pixels;  // 0 nothing, 0x8000 | RGB555 its color, 0x4000 | entry of the soldier's palette.
};
using Cels = std::vector<Cel>;
Cels g_sets[kSetCount][2];  // As the sheets are, facing left, and mirrored.

struct Death {
    std::uint32_t actor = 0u;  // While the game's actor is still in its death.
    Kind kind = Kind::Shot;
    int set = kShot0, frame = 0, steps = 0, phase_steps = 0, phase = 0;
    int x = 0, y = 0, vx = 0, vy = 0;  // In 16ths.
    bool mirrored = false, airborne = false;
    int blood = -1, blood_frame = 0, blood_x = 0, blood_y = 0;  // Whole pixels, in the world.
    bool blood_turned = false;  // The blood the other way than the soldier.
    bool screams = false;  // With one of the player's in place of the game's voice.
    int body = 0, falls_in = 0, thrown_in = 0;  // Still on his feet, stopping bullets (bodies.cpp), and the death that comes after that, or if one throws him.
    std::uint16_t colors[16] = {};
    int priority = 1;
    std::uint32_t depth = 0u;
    bool done = false;
};
std::vector<Death> g_deaths;

struct Hit {
    std::uint32_t record = 0u, klass = 0u, step = 0u;
    bool butt = false, from_behind = false;
};
Hit g_hits[256];

struct Shown {
    const Cel* cel;
    const std::uint16_t* colors;
    int left, top, key;
    bool mirrored;
};
constexpr int kMostShown = kMostDeaths * 2;
Shown g_built[kMostShown], g_shown[kMostShown];
int g_built_count = 0, g_shown_count = 0;

bool g_with_the_butt = false;  // The last blow up close.
bool g_on = false, g_loaded = false, g_log = false, g_faded = false;
std::uint32_t g_manager = 0u;
std::uint16_t g_levels[3][32];
std::uint32_t g_last_step = 0xFFFFFFFFu, g_frame = 0u;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

int s16(std::uint32_t addr) {
    return static_cast<std::int16_t>(msa::read16(addr));
}

bool in(const std::uint32_t* list, std::size_t count, std::uint32_t value) {
    return std::find(list, list + count, value) != list + count;
}

bool dying(std::uint32_t actor) {
    return (msa::read8(actor + kDead) & kIsDead) != 0u && in(kDeathStates, std::size(kDeathStates), msa::read32(actor + kState));
}

// A soldier of any kind (with a rifle, a knife, a shield, a bazooka, a mortar) is type 0x0C in its death (measured in the test room of all
// kinds), and the enemy tanks, whose palette has the same colors, keep theirs.
bool in_uniform(std::uint32_t actor) {
    if (msa::read16(actor + kType) != kSoldierInDeath) return false;
    const std::uint32_t id = msa::palette_id(msa::read8(actor + kSlotNow));
    return msa::soldier_color(id) != 0u || std::find(std::begin(kUniforms), std::end(kUniforms), id) != std::end(kUniforms);
}

std::uint32_t mix(std::uint32_t value) {
    value ^= value >> 16;
    value *= 0x7FEB352Du;
    value ^= value >> 15;
    value *= 0x846CA68Bu;
    return value ^ (value >> 16);
}

// Floors, as arcade.cpp has them: the map has something under the feet.
bool floor_under(int x, int y) {
    return msa::map_solid(x, y - 1);
}

// A fall from y down by drop pixels: the first floor met, or none.
bool landing(int x, int y, int drop, int* at) {
    for (int row = y; row >= y - drop; --row) {
        if (floor_under(x, row)) {
            *at = row;
            return true;
        }
    }
    return false;
}

// A step along the floor, as far as the map lets: false at a wall or a ledge.
bool walk(Death& death, int way) {
    const int x = death.x / kUnit, y = death.y / kUnit, next = x + way;
    if (msa::map_solid(next, y + kFeetCanClimb)) return false;
    int floor = y + kFeetCanClimb;
    while (floor > y - kFeetCanDrop && !floor_under(next, floor)) --floor;
    if (floor <= y - kFeetCanDrop) return false;
    death.x += way * kUnit;
    death.y = floor * kUnit;
    return true;
}

// Through the air for a step; true on landing.
bool fly(Death& death) {
    const int y = death.y / kUnit;
    death.vy = std::max(death.vy - kGravity, kFallMost);
    const int next_x = (death.x + death.vx) / kUnit;
    if (death.vx != 0 && !msa::map_solid(next_x, y + kFeetCanClimb)) death.x += death.vx;
    const int next_y = (death.y + death.vy) / kUnit;
    int at = 0;
    if (death.vy < 0 && landing(death.x / kUnit, y, y - next_y, &at)) {
        death.y = at * kUnit;
        death.vx = death.vy = 0;
        return true;
    }
    death.y += death.vy;
    return false;
}

Kind kind_of(const Hit& hit, std::uint32_t state) {
    if (hit.butt) return Kind::Clubbed;
    if (hit.record == kShellBlast) return Kind::Vanish;
    // Hyakutaro's kick cuts to pieces, and what he throws does that or bursts them, by chance (the player's clip of 2026-12-28).
    if (msa::of_hyakutaro(hit.record)) return msa::kick_of_hyakutaro(hit.record) || (msa::read16(kSteps) >> 1 & 1u) != 0u ? Kind::Pierced : Kind::Knife;
    if (in(kShellHits, std::size(kShellHits), hit.record)) return Kind::Pierced;
    if (in(kTankRams, std::size(kTankRams), hit.record)) return Kind::Thrown;
    if (hit.record >= kKnifeFirst && hit.record <= kKnifeLast && (hit.record - kKnifeFirst) % kRecordSize == 0u) return Kind::Knife;
    if (hit.record >= kShotgunFirst && hit.record <= kShotgunLast && (hit.record - kShotgunFirst) % kRecordSize == 0u) return Kind::Blasted;
    switch (hit.klass) {
        case kClassKnife: return Kind::Knife;
        case kClassRam: return Kind::Thrown;
        case kClassShotgun: case kClassShotgunUp: return Kind::Blasted;
        case kClassBlast: case kClassExplosive: case kClassHeavy: case kClassShell: return Kind::Blown;
        case kClassBullet: case kClassLaser: return Kind::Shot;
        case kClassFire: return Kind::Burn;
        default: return state == 0x0802DD49u || state == 0x0802DC91u ? Kind::Blown : Kind::Shot;
    }
}

void start_blood(Death& death, int set, int up, int ahead = 0, bool turned = false) {
    death.blood = set;
    death.blood_frame = 0;
    death.blood_x = death.x / kUnit + (death.mirrored ? ahead : -ahead);
    death.blood_y = death.y / kUnit + up;
    death.blood_turned = turned;
}

void start(std::uint32_t actor) {
    if (static_cast<int>(g_deaths.size()) >= kMostDeaths) return;
    const int number = msa::actor_number(actor);
    Hit hit{};
    if (number >= 0 && number < 256 && static_cast<std::uint16_t>(msa::read16(kSteps) - g_hits[number].step) < 8u) hit = g_hits[number];
    const std::uint32_t body = msa::read32(actor + kBody), state = msa::read32(actor + kState);
    Death death;
    death.actor = actor;
    death.kind = kind_of(hit, state);
    death.x = s16(body + kBodyX + 2u) * kUnit;
    death.y = s16(body + kBodyY + 2u) * kUnit;
    death.mirrored = (msa::read8(actor + kFlip) & kLooksRight) != 0u;
    death.airborne = (msa::read8(actor + kFlip) & kOnGround) == 0u && !floor_under(death.x / kUnit, death.y / kUnit);
    death.priority = msa::read8(actor + kPriority) & 3;
    death.depth = msa::read16(actor + kDepth);
    const std::uint32_t colors = msa::palette_colors(msa::read8(actor + kSlotNow));
    for (std::uint32_t entry = 0u; entry < 16u; ++entry) death.colors[entry] = static_cast<std::uint16_t>(msa::read16(colors + entry * 2u) & 0x7FFFu);
    const std::uint32_t chance = mix(actor ^ msa::read16(kSteps) << 16);
    const int back = death.mirrored ? -1 : 1;  // Facing left, its back is to the right.
    switch (death.kind) {
        case Kind::Shot:
            death.set = kShot0 + static_cast<int>(chance % static_cast<std::uint32_t>(kKnifeAny));
            start_blood(death, kBloodShot, kShotBloodUp, kShotBloodAhead, true);
            // The first pictures of the first one are those of a body that shakes under the bullets.
            death.body = death.airborne ? 0 : msa::body_stands(actor);
            if (death.body != 0) {
                // Thrown the way the bullets go, onto his back or on his face.
                death.falls_in = death.set;
                death.thrown_in = hit.from_behind ? kButtBack : kButtFront;
                death.set = kShot0;
            }
            break;
        // The knife bursts him, with its first sheet. The second, which cuts him to pieces, is the arcade's for a very strong blow (the player, 2026-12-18): the
        // shell of the tank's cannon and the shotgun. It is only drawn for the ground, so in the air those burst him too.
        case Kind::Knife:
            // The rotor of the Slug Copter cuts to pieces too, with the jet that goes with that sheet (the player, 2026-12-24).
            if (msa::of_copter(hit.record) && !death.airborne) {
                death.set = kKnifeGround;
                start_blood(death, kBloodKnife2, kJetUp, kJetAhead, true);
                break;
            }
            death.set = kKnifeAny;
            start_blood(death, kBloodKnife1, kChest);
            break;
        case Kind::Clubbed:
            death.set = hit.from_behind ? kButtBack : kButtFront;
            if (g_sets[death.set][0].empty()) death.set = kShot0;
            break;
        case Kind::Pierced:
            death.set = death.airborne ? kKnifeAny : kKnifeGround;
            if (msa::of_hyakutaro(hit.record) && !death.airborne) start_blood(death, kBloodKnife2, kJetUp, kJetAhead, true);
            break;
        case Kind::Thrown:
            death.set = kThrown;
            death.vx = back * kThrownSide;
            death.vy = kThrownUp;
            death.airborne = true;
            break;
        case Kind::Blasted:
            // The shotgun, in the big blood, in place of flying off as a vehicle throws it (the player's wish of 2026-12-10).
            death.set = death.airborne ? kKnifeAny : kKnifeGround;
            start_blood(death, kBloodBig, kMiddle);
            break;
        case Kind::Blown:
            death.set = kBlownAir;
            death.vx = back * kBlownSide;
            death.vy = kBlownUp;
            death.airborne = true;
            break;
        case Kind::Burn:
            death.set = kBurnRun;
            break;
        case Kind::Vanish:
            death.set = -1;
            start_blood(death, kBloodBig, kMiddle);
            break;
    }
    // A death that comes back after a state or a rewind, with no hit seen, keeps the game's voice, which it had already.
    death.screams = hit.record != 0u && msa::scream(msa::of_copter(hit.record) ? msa::Scream::Heavy : msa::scream_of(death.kind));  // The rotor cuts, but it is a slug.
    if (g_log)
        std::fprintf(stderr, "[death] %u step %u start actor %08X type %02X pal %03X kind %d set %d record %08X class %u at %d,%d %s%s\n", g_frame,
                     msa::read16(kSteps), actor, msa::read16(actor + kType), msa::palette_id(msa::read8(actor + kSlotNow)), static_cast<int>(death.kind),
                     death.set, hit.record, hit.klass, death.x / kUnit, death.y / kUnit, death.mirrored ? "right" : "left", death.airborne ? " in the air" : "");
    g_deaths.push_back(death);
}

int frames_of(int set) {
    return set < 0 ? 0 : static_cast<int>(g_sets[set][0].size());
}

// One step of a death: its picture's frame, and where it is.
void step(Death& death) {
    ++death.steps;
    ++death.phase_steps;
    // Frames move on every kStepsAFrame steps; falls, flights and the run go on each step.
    const bool turn = death.steps % kStepsAFrame == 0;
    if (death.blood >= 0 && turn && ++death.blood_frame >= frames_of(death.blood)) death.blood = -1;
    if (death.body != 0) {
        const int leans = msa::body_step(death.body);
        if (leans >= 0) {
            death.frame = leans;
            return;
        }
        death.body = death.steps = death.frame = 0;
        death.set = leans == msa::kBodyThrown && frames_of(death.thrown_in) > 0 ? death.thrown_in : death.falls_in;
        return;
    }
    const int last = frames_of(death.set) - 1;
    // Its last frame shown for its two steps, the death lies there, or with a sheet that ends in nothing, as the knife's that comes apart, it goes.
    const auto ended = [&death, turn] {
        if (death.phase != 0 || !turn) return;
        death.phase = 1, death.phase_steps = 0;
        if (death.set == kKnifeAny) death.set = -1;
    };
    switch (death.kind) {
        case Kind::Shot: case Kind::Knife: case Kind::Pierced: case Kind::Blasted: case Kind::Clubbed:
            if (death.airborne && fly(death)) death.airborne = false;
            if (death.frame < last) death.frame += turn ? 1 : 0;
            else ended();
            break;
        case Kind::Thrown:
            if (death.airborne) {
                if (fly(death)) death.airborne = false, death.frame = std::max(death.frame, std::min(5, last));
                else if (death.frame < std::min(4, last)) death.frame += turn ? 1 : 0;
            } else if (death.frame < last) {
                death.frame += turn ? 1 : 0;
            } else {
                ended();
            }
            break;
        case Kind::Blown:
            if (death.airborne) {
                if (turn) death.frame = (death.frame + 1) % std::max(1, frames_of(kBlownAir));
                if (fly(death)) death.airborne = false, death.set = kBlownGround, death.frame = 0;
            } else if (death.frame < last) {
                death.frame += turn ? 1 : 0;
            } else {
                ended();
            }
            break;
        case Kind::Burn:
            if (death.set == kBurnRun) {
                if (turn) death.frame = (death.frame + 1) % std::max(1, frames_of(kBurnRun));
                if (death.airborne) {
                    if (fly(death)) death.airborne = false;
                } else {
                    const int before = (death.phase_steps - 1) * kBurnSpeed / kUnit, now = death.phase_steps * kBurnSpeed / kUnit;
                    for (int moved = before; moved < now; ++moved) walk(death, death.mirrored ? 1 : -1);
                }
                if (death.phase_steps >= kBurnSteps && !death.airborne) death.set = kBurnEnd, death.frame = 0, death.phase_steps = 0;
            } else if (death.frame < last) {
                death.frame += turn ? 1 : 0;
            } else {
                ended();
            }
            break;
        case Kind::Vanish:
            if (death.blood < 0) death.done = true;
            break;
    }
    if (death.phase == 1 && (death.set < 0 || death.phase_steps > kHoldSteps + kBlinkSteps) && death.blood < 0) death.done = true;
}

// In front of the sprites whose depth is less than the soldier's, as arcade.cpp's soldiers.
int key_of(const Death& death) {
    const int count = msa::read8(kSpriteCount);
    int in_front = 0;
    for (int entry = 0; entry < count; ++entry) {
        if (msa::read16(kSpriteList + static_cast<std::uint32_t>(entry) * kSpriteListSize + kSpriteListDepth) > death.depth) ++in_front;
    }
    return death.priority * 256 + std::min(in_front, 127);
}

void add(const Cels& cels, int frame, const Death& death, int x, int y, int key) {
    if (frame < 0 || frame >= static_cast<int>(cels.size()) || g_built_count >= kMostShown) return;
    const Cel& cel = cels[static_cast<std::size_t>(frame)];
    g_built[g_built_count++] = {&cel, death.colors, x + cel.left, y + cel.top, key, death.mirrored};
}

// Soldiers with a death of their own, which the sheets do not draw, and the game gives no blood: those at a window (0x2C, which die in 0x08043C99), and
// those in the water, a swimmer and a diver (0x0A and 0x08). They get the common one, once (the player's bug marks of 2026-12-16). Not by the type
// alone: every one that dies ends in 0x0805BB61 and 0x0805BB89, which count 60 steps down in the type's own place, and passing by those three numbers
// each dead soldier bled again three times where he had been.
void bleeds_apart(int number, std::uint32_t actor) {
    static bool bled[256] = {};
    if (actor == 0u) return;
    const std::uint32_t type = msa::read16(actor + kType), state = msa::read32(actor + kState);
    const bool one = (type == kAtAWindow || type == kSwims || type == kDives) && (msa::read8(actor + kDead) & kIsDead) != 0u && state != kFreeActor && state != kLeaves && state != kWaitsToGo && state >= kEnemyCode;
    if (one && !bled[number]) {
        const Kind kind = msa::death_kind(actor);
        if (g_log) std::fprintf(stderr, "[death] %u step %u blood apart, actor %08X type %02X state %08X\n", g_frame, msa::read16(kSteps), actor, type, state);
        if (type == kSwims && msa::sheet_death_of(actor)) {
            // floaters.cpp's death has blood of its own.
        } else if (kind == Kind::Shot || kind == Kind::Knife || kind == Kind::Blasted) {
            msa::splash_blood(actor, kind, type == kAtAWindow ? 12 : 4, 7);  // Less of them shows, from the waist up.
        }
    }
    bled[number] = one;
}

void sorted_to_oam_buffer(std::uint32_t) {
    g_built_count = 0;
    if (!g_on || !g_loaded) {
        g_deaths.clear();
        return;
    }
    const std::uint32_t now = msa::read16(kSteps);
    const bool new_step = now != g_last_step;
    // A new part: what was dying in the last one is not here. The game asks for the load (0x08009090) as the picture starts to go dark, 16 steps before the
    // part changes, and a soldier still dying then got a second death that went on into the next part. So it goes by the level manager, as the new part comes in.
    const std::uint32_t manager = msa::read32(kManagerState);
    if (manager != g_manager && (manager == kPartComesIn || manager == kFreeActor)) {
        if (g_log) std::fprintf(stderr, "[death] %u step %u a new part, with %zu deaths\n", g_frame, now, g_deaths.size());
        g_deaths.clear();
    }
    g_manager = manager;
    // A rewind or a state loaded goes back in steps, to soldiers that are alive there.
    if (g_last_step != 0xFFFFFFFFu && static_cast<std::int16_t>(static_cast<std::uint16_t>(now - g_last_step)) < 0) g_deaths.clear();
    g_last_step = now;
    // The actors that are no longer in a death are not these deaths' any more, and new deaths start.
    for (Death& death : g_deaths) {
        if (death.actor != 0u && !dying(death.actor)) death.actor = 0u;
    }
    for (int number = 0; number < msa::actors_made(); ++number) {
        const std::uint32_t actor = msa::actor_at(number);
        if (actor == 0u || !dying(actor) || !in_uniform(actor)) continue;
        if (std::any_of(g_deaths.begin(), g_deaths.end(), [actor](const Death& death) { return death.actor == actor; })) continue;
        start(actor);
    }
    for (int number = 0; number < msa::actors_made() && number < 256; ++number) bleeds_apart(number, msa::actor_at(number));
    if (new_step) {
        for (Death& death : g_deaths) {
            if (!death.done) step(death);
        }
        // One that is over stays, with nothing drawn, while the game's actor goes on with its own: a stone lays a soldier down, and the game throws it
        // far for longer than that, and it died again where it was.
        g_deaths.erase(std::remove_if(g_deaths.begin(), g_deaths.end(), [](const Death& death) { return death.done && death.actor == 0u; }), g_deaths.end());
    }
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    for (const Death& death : g_deaths) {
        if (death.done) continue;
        const int key = key_of(death);
        const bool blink_off = death.phase == 1 && death.phase_steps > kHoldSteps && (death.phase_steps & 1) != 0;
        const int mirror = death.mirrored ? 1 : 0;
        // The blood first, as the first one in with a key stays in front: after the body, the body hid nearly all of it.
        if (death.blood >= 0)
            add(g_sets[death.blood][death.mirrored != death.blood_turned ? 1 : 0], death.blood_frame, death, death.blood_x - camera_x, 160 - (death.blood_y - camera_y), key);
        if (death.set >= 0 && !blink_off)
            add(g_sets[death.set][mirror], death.frame, death, death.x / kUnit - camera_x, 160 - (death.y / kUnit - camera_y), key);
    }
}

void buffer_to_oam(std::uint32_t) {
    if (msa::read32(kSpritesBeingBuilt) != 0u) return;
    std::copy(g_built, g_built + g_built_count, g_shown);
    g_shown_count = g_built_count;
}

void palettes_sent(std::uint32_t) {
    g_faded = false;
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
        const int added = static_cast<std::int16_t>(msa::read16(kFade + channel * 2u)) >> 8;
        g_faded = g_faded || added != 0;
        for (int level = 0; level < 32; ++level)
            g_levels[channel][level] = static_cast<std::uint16_t>(std::clamp(level + added, 0, 31) << (channel * 5u));
    }
}

// A row of a death's picture, with the soldier's colors put in, in a buffer of its own for this thread: the renderer draws it before asking for the next.
int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    if (index >= g_shown_count) return g_next_painter ? g_next_painter(index - g_shown_count, y, span) : 0;
    const Shown& shown = g_shown[index];
    int dx = 0, dy = 0;
    msa::between_shift(&dx, &dy);
    const int line = y - shown.top - dy;
    if (line < 0 || line >= shown.cel->height || shown.cel->width <= 0) return 1;
    thread_local std::vector<std::uint16_t> row;
    row.resize(static_cast<std::size_t>(shown.cel->width));
    const std::uint16_t* from = shown.cel->pixels.data() + static_cast<std::size_t>(line) * shown.cel->width;
    for (int x = 0; x < shown.cel->width; ++x) {
        const std::uint16_t code = from[x];
        row[static_cast<std::size_t>(x)] = (code & 0xC000u) == 0x4000u ? static_cast<std::uint16_t>(0x8000u | shown.colors[code & 15u]) : code;
    }
    span->pixels = row.data();
    span->x = shown.left + dx;
    span->width = shown.cel->width;
    span->key = shown.key;
    span->levels = g_faded ? g_levels : nullptr;
    return 1;
}

// The game's own frames of a soldier in its death are not drawn: the sheet's take their place.
bool drawing(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on || !g_loaded || (cpu->R[14] != kAfterActorDrawn && cpu->R[14] != kAfterActorDrawnFromSet)) return false;
    const std::uint32_t actor = cpu->R[8];
    if (msa::actor_number(actor) < 0 || !dying(actor) || !in_uniform(actor)) return false;
    cpu->R[0] = 0u;  // No tiles to load.
    msa::guest_return(cpu);
    return true;
}

// The death of an actor, started here if its animation asks for its voice before the step's sprites have started it.
const Death* death_of(std::uint32_t actor) {
    for (int turn = 0; turn < 2; ++turn) {
        for (const Death& death : g_deaths) {
            if (death.actor == actor) return &death;
        }
        if (turn == 0 && dying(actor) && in_uniform(actor)) start(actor);
    }
    return nullptr;
}

// A player's scream takes the place of the game's voice (the player's word): the animation's sounds of that soldier are left out.
bool song_asked(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on || !g_loaded || cpu->R[14] != kAfterAnimationSound) return false;
    const std::uint32_t actor = cpu->R[8];
    if (msa::actor_number(actor) < 0) return false;
    const Death* death = death_of(actor);
    if (death == nullptr || !death->screams) return false;
    if (g_log) std::fprintf(stderr, "[death] %u step %u voice %u of actor %08X left out\n", g_frame, msa::read16(kSteps), cpu->R[0] & 0xFFu, actor);
    msa::guest_return(cpu);
    return true;
}

void damage(std::uint32_t) {
    const std::uint32_t attacker = g_cpu.R[0], target = g_cpu.R[1], record = g_cpu.R[2];
    if (target == kPlayer || msa::read16(g_cpu.R[13] + 4u) == 0u) return;
    const int number = msa::actor_number(target);
    if (number < 0) return;
    if (number < 256) {
        const bool butt = g_with_the_butt && (attacker == kPlayer || attacker == msa::second_soldier()) && record >= kKnifeFirst && record <= kKnifeLast;
        const int side = s16(msa::read32(attacker + kBody) + kBodyX + 2u) - s16(msa::read32(target + kBody) + kBodyX + 2u);
        const bool looks_right = (msa::read8(target + kFlip) & kLooksRight) != 0u;
        // A stone lays them down as a blow does, with no fire or blood.
        const bool blow = butt || msa::of_stone(record);
        // A bullet comes from behind if it goes the way they look.
        const auto speed = static_cast<std::int32_t>(msa::read32(msa::read32(attacker + kBody) + kBodySpeedX));
        const std::uint16_t klass = msa::read16(record + kRecordClass);
        const bool behind = blow ? (side >= 0) != looks_right : klass == kClassBullet && speed != 0 && (speed > 0) == looks_right;
        g_hits[number] = {record, klass, msa::read16(kSteps), blow, behind};
    }
    if (!g_log) return;
    const std::uint32_t attacker_state = msa::actor_number(attacker) >= 0 || attacker == kPlayer ? msa::read32(attacker + kState) : 0u;
    std::fprintf(stderr, "[death] %u step %u hit target %08X type %02X state %08X pal %03X life %d by %08X type %02X state %08X record %08X class %u kind %u flags %02X damage %u r3 %08X stack %u\n",
                 g_frame, msa::read16(kSteps), target, msa::read16(target + kType), msa::read32(target + kState), msa::palette_id(msa::read8(target + kSlotNow)),
                 static_cast<std::int16_t>(msa::read16(target + kLife)), attacker, msa::read16(attacker + kType), attacker_state, record,
                 msa::read16(record + kRecordClass), msa::read8(record + kRecordKind), msa::read8(record + kRecordFlags), msa::read16(record + kRecordDamage),
                 g_cpu.R[3], msa::read16(g_cpu.R[13] + 4u));
}

std::uint32_t read_u32(std::ifstream& file) {
    std::uint32_t value = 0;
    file.read(reinterpret_cast<char*>(&value), sizeof(value));
    return value;
}

Cels mirrored(const Cels& cels) {
    Cels out = cels;
    for (Cel& cel : out) {
        cel.left = -(cel.left + cel.width);
        for (int row = 0; row < cel.height; ++row) {
            const auto start = cel.pixels.begin() + static_cast<std::ptrdiff_t>(row) * cel.width;
            std::reverse(start, start + cel.width);
        }
    }
    return out;
}

// "MSAD", u32 sets. A set: 8 bytes of name, u32 cels. A cel: s16 left, s16 top, u16 width, u16 height, then u16 pixels (see Cel).
bool load() {
    std::ifstream file(msa::next_to_exe("soldier_deaths.bin"), std::ios::binary);
    char magic[4] = {};
    if (!file.read(magic, 4) || std::string(magic, 4) != "MSAD") return false;
    const std::uint32_t sets = read_u32(file);
    for (std::uint32_t set = 0u; set < sets && file; ++set) {
        char name[9] = {};
        file.read(name, 8);
        Cels cels(read_u32(file));
        for (Cel& cel : cels) {
            std::int16_t place[2];
            std::uint16_t size[2];
            file.read(reinterpret_cast<char*>(place), sizeof(place));
            file.read(reinterpret_cast<char*>(size), sizeof(size));
            cel.left = place[0];
            cel.top = place[1];
            cel.width = size[0];
            cel.height = size[1];
            cel.pixels.resize(static_cast<std::size_t>(cel.width) * cel.height);
            file.read(reinterpret_cast<char*>(cel.pixels.data()), static_cast<std::streamsize>(cel.pixels.size() * 2u));
        }
        for (int index = 0; index < kSetCount; ++index) {
            if (std::string(name) == kSetNames[index]) {
                g_sets[index][0] = cels;
                g_sets[index][1] = mirrored(cels);
            }
        }
    }
    for (int index = 0; index < kSetCount; ++index) {
        if (g_sets[index][0].empty() && index != kButtFront && index != kButtBack) {
            std::fprintf(stderr, "[msa] soldier_deaths: no set %s in soldier_deaths.bin, left off\n", kSetNames[index]);
            return false;
        }
    }
    return true;
}

void frame(const gbarecomp::ExtendedViewFrameInfo& info) {
    g_frame = static_cast<std::uint32_t>(info.frame_count);
    if (!g_log) return;
    static struct Watched {
        std::uint32_t actor = 0u, state = 0u, born = 0u;
    } watched[32];
    const std::uint32_t now = msa::read16(kSteps);
    for (int number = 0; number < 256 && number < msa::actors_made(); ++number) {
        if (static_cast<std::uint16_t>(now - g_hits[number].step) > 2u || g_hits[number].record == 0u) continue;
        const std::uint32_t actor = msa::actor_at(number);
        bool known = false;
        for (const auto& one : watched) known = known || one.actor == actor;
        for (auto& one : watched) {
            if (known || (one.actor != 0u && static_cast<std::uint16_t>(now - one.born) < 90u)) continue;
            one = {actor, 0u, now};
            break;
        }
    }
    for (auto& one : watched) {
        if (one.actor == 0u) continue;
        const std::uint32_t state = msa::read32(one.actor + kState);
        if (state == one.state) continue;
        one.state = state;
        const std::uint32_t body = msa::read32(one.actor + kBody);
        std::fprintf(stderr, "[death] %u step %u actor %08X now %08X dead %02X kind %u side %02X flip %02X life %d at %d,%d speed %d,%d on %08X\n", g_frame, now,
                     one.actor, state, msa::read8(one.actor + kDead), msa::read8(one.actor + kHitKind), msa::read8(one.actor + kHitSide),
                     msa::read8(one.actor + kFlip), static_cast<std::int16_t>(msa::read16(one.actor + kLife)), s16(body + kBodyX + 2u), s16(body + kBodyY + 2u),
                     static_cast<int>(msa::read32(body + kBodySpeedX)) >> 8, static_cast<int>(msa::read32(body + kBodySpeedY)) >> 8, msa::read32(body + kBodyParent));
        if (state == kFreeActor) one.actor = 0u;
    }
}

void changed(bool on) {
    g_on = on;
    if (!on) g_deaths.clear();
}

void install() {
    msa::keep_here("soldier_deaths", g_deaths);
    msa::keep_here("soldier_hits", g_hits);
    msa::keep_here("soldier_deaths_step", g_last_step);
    msa::keep_here("soldier_deaths_manager", g_manager);
    g_log = std::getenv("MSA_DEATH_LOG") != nullptr;
    g_loaded = load();
    if (g_loaded) std::fprintf(stderr, "[msa] soldier_deaths: %d sets\n", kSetCount);
    msa::before(kDamage, damage);
    msa::before(kFirstBlow, [](std::uint32_t) { g_with_the_butt = false; });
    msa::before(kSecondBlow, [](std::uint32_t) { g_with_the_butt = msa::read8(msa::read32(g_cpu.R[0] + kActorData)) == 1u; });  // Tyra.
    if (!g_loaded) return;
    msa::replace("soldier_deaths_draw", kDrawFrame, drawing);
    msa::replace("soldier_deaths_voice", kStartSong, song_asked, true);  // Ahead of game_sounds.cpp's.
    msa::before(kSortedToOamBuffer, sorted_to_oam_buffer);
    msa::before(kBufferToOam, buffer_to_oam);
    msa::before(kSendPalettes, palettes_sent);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

}  // namespace

int msa::death_pictures(DeathPicture* pictures, int most) {
    int count = msa::sheet_death_pictures(pictures, most);
    if (!g_on || !g_loaded) return count;
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    for (const Death& death : g_deaths) {
        if (count == most) break;
        const bool blink_off = death.phase == 1 && death.phase_steps > kHoldSteps && (death.phase_steps & 1) != 0;
        if (death.done || death.set < 0 || blink_off) continue;
        const Cels& cels = g_sets[death.set][death.mirrored ? 1 : 0];
        if (death.frame < 0 || death.frame >= static_cast<int>(cels.size())) continue;
        const Cel& cel = cels[static_cast<std::size_t>(death.frame)];
        pictures[count++] = {cel.pixels.data(), death.x / kUnit - camera_x + cel.left, 160 - (death.y / kUnit - camera_y) + cel.top, cel.width, cel.height,
                             false, death.priority, death.depth};  // Its pixels are mirrored already.
    }
    return count;
}

bool msa::death_drawn_by_sheet(std::uint32_t actor) {
    return (g_on && g_loaded && msa::actor_number(actor) >= 0 && dying(actor) && in_uniform(actor)) || msa::sheet_death_of(actor);
}

bool msa::new_deaths() { return g_on; }

void msa::splash_blood(std::uint32_t actor, DeathKind kind, int nearer, int lower) {
    if (kind == DeathKind::Clubbed || !g_on || !g_loaded || static_cast<int>(g_deaths.size()) >= kMostDeaths) return;
    const std::uint32_t body = msa::read32(actor + kBody);
    Death death;
    death.kind = Kind::Vanish;  // Which is only its blood.
    death.set = -1;
    death.x = s16(body + kBodyX + 2u) * kUnit;
    death.y = s16(body + kBodyY + 2u) * kUnit;
    death.mirrored = (msa::read8(actor + kFlip) & kLooksRight) != 0u;
    death.priority = msa::read8(actor + kPriority) & 3;
    death.depth = msa::read16(actor + kDepth);
    if (kind == DeathKind::Knife) start_blood(death, kBloodKnife2, kJetUp - lower, kJetAhead - nearer, true);
    else start_blood(death, kBloodShot, kShotBloodUp - lower, kShotBloodAhead - nearer, true);
    g_deaths.push_back(death);
}

bool msa::leaps_in_flames(std::uint32_t actor, DeathKind kind) {
    if (!g_on || !g_loaded || static_cast<int>(g_deaths.size()) >= kMostDeaths || (kind != Kind::Blown && kind != Kind::Burn)) return false;
    start(actor);
    Death& death = g_deaths.back();
    death.actor = 0u;  // The game's is not in one of the deaths of this file.
    death.airborne = true;
    death.vy = kLeapUp;
    if (kind == Kind::Burn) death.vx = (death.mirrored ? 1 : -1) * kBurnSpeed;
    return true;
}

msa::DeathKind msa::death_kind(std::uint32_t actor) {
    const int number = msa::actor_number(actor);
    if (number < 0 || number >= 256 || g_hits[number].record == 0u || static_cast<std::uint16_t>(msa::read16(kSteps) - g_hits[number].step) >= 8u) return DeathKind::Shot;
    return kind_of(g_hits[number], 0u);
}

bool msa::killed_by_bullet(std::uint32_t actor) {
    const int number = msa::actor_number(actor);
    if (number < 0 || number >= 256 || static_cast<std::uint16_t>(msa::read16(kSteps) - g_hits[number].step) >= 8u) return false;
    return g_hits[number].klass == kClassBullet && kind_of(g_hits[number], 0u) == DeathKind::Shot;
}

MSA_LIVE_FEATURE(soldier_deaths, "soldier_deaths", nullptr, install, frame, changed);
