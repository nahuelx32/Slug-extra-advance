// Two players: a second soldier on another control, who joins with Start, as in the arcade. It is a copy of the first player in an actor of the pool, with its own data, its own
// tiles, its own buttons and its own vehicle. The game's code goes by "the player" as an address in 79 places, and its vehicle in 30, read as literals from the ROM, so while the
// second one's actor or its vehicle runs those reads say its own, and the game's own code for a player does the rest. While an enemy, an item or a way out runs they say whichever
// is nearer. Its HUD is on the right, drawn from the same tiles. Who runs out of lives stays out while the other plays, with a countdown in its place of the HUD, and leaves a gun
// to come back on with its Start. See CLAUDE.md, "Two players".
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "gba_bus.h"
#include "gba_io.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"

extern "C" {
extern int g_host_two_players;
extern unsigned g_host_keyinput2;
extern int g_host_switch2;  // If its switch button is held (patches/0024-a-button-more.patch).
}

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u, kLevelManager = 0x02000100u, kManagerPlays = 0x08009319u;
constexpr std::uint32_t kActorSize = 0xD0u, kDataSize = 0x80u;
constexpr std::uint32_t kPrevious = 0xCu, kNext = 0x10u, kParent = 0x14u, kState = 8u, kDepth = 0x1Cu, kFlip = 0x27u, kPaletteCount = 0x2Eu, kTile = 0x44u, kAnimation = 0x78u, kBody = 0xA4u, kLife = 0xA8u, kDead = 0xBCu, kInherited = 0xC4u, kDataBytes = 0xC8u, kData = 0xCCu;
constexpr std::uint32_t kAnimationFrame = 4u;
constexpr std::uint32_t kBodyLocalX = 0u, kBodyLocalY = 4u, kBodyX = 0x14u, kBodyY = 0x18u, kBodyLastX = 0x1Cu, kBodyLastY = 0x20u;
constexpr std::uint32_t kDataCharacter = 0u, kDataIndex = 1u, kDataOver = 0xBu, kDataBlink = 0x18u, kDataBlinkOn = 0x4Au, kDataWeapons = 0x5Cu;
constexpr std::uint32_t kOnGround = 0x80u, kIsDead = 0x80u, kIsSafe = 0x40u, kBlinking = 0x04u, kDataStates = 0x4Bu, kNotPlaying = 0x10u;
constexpr std::uint32_t kBlinkSteps = 90u, kBlinkAfterStart = 45u;

constexpr std::uint32_t kCurrentActor = 0x02000630u, kFreeList = 0x02004890u, kFreeCount = 0x020002A0u;
constexpr std::uint32_t kPool = 0x02004AE0u, kPoolSize = 128u;
// The player's own weapons and effects run here, and they go on looking at the first one. Vehicles look at who rides them, or else whoever is nearer. Enemies: targets.cpp.
constexpr std::uint32_t kPlayerCodeFirst = 0x08012000u, kVehicleCodeFirst = 0x0801BC00u, kVehicleCodeEnd = 0x08024000u;
// The plane's missile, states 0x080206D5 and 0x08020829, which ends at 0x08020886. 0x080208E1 on is a carried vehicle.
constexpr std::uint32_t kMissileCodeFirst = 0x080206D0u, kMissileCodeEnd = 0x080208C0u;
// A vehicle's gun is a child of it, with its code among the player's (0x0801B6AC, then 0x0801B855).
constexpr std::uint32_t kVehicleGunCodeFirst = 0x0801B6ACu;
constexpr std::uint32_t kActorLoop = 0x080043BAu, kUpdateButtons = 0x0800315Cu, kActorReset = 0x080040C0u, kRemoveActor = 0x080042BCu, kAskPalette = 0x08003DBCu, kDamage = 0x0805DB08u;
constexpr std::uint32_t kPlayerAnew = 0x080125B8u, kSetForm = 0x08012B84u, kSetGun = 0x08012B60u, kSetGunPicture = 0x080136DCu, kLoadGun = 0x08012B2Cu, kStanding = 0x080142B0u;
// What the level manager does to the player when it takes the controls away, as at a way out and the mission's end, and when it gives them back.
constexpr std::uint32_t kControlsOff = 0x08012D4Cu, kControlsOn = 0x08012D84u;
constexpr std::uint32_t kCameraPoint = 0x08008624u, kCameraUpAndDown = 0x0800879Cu, kCameraLeastY = 0x0300222Cu, kCameraMostY = 0x03002230u;
constexpr std::uint32_t kCameraSideways = 0x080086B0u, kCameraLeastX = 0x0300222Au, kCameraMostX = 0x0300222Eu, kCameraMiddleX = 0x03002232u;
constexpr std::uint32_t kZones = 0x08008BC0u, kAfterZones = 0x08008BECu, kCameraZone = 0x03002274u, kZoneList = 0x03004434u, kZonesOfALock = 0x03002648u, kZoneSize = 0x10u, kZoneBox = 8u;
constexpr std::uint32_t kLevelFlags = 0x03002286u, kVehicleParts = 0x48u;
constexpr std::uint32_t kSoldierTables = 0x083CE0E4u, kFrameTable = 0x3Cu, kGroupTable = 0x38u, kOtherTable = 0x40u;
constexpr std::uint32_t kPlayerVehicle = 0x03004730u, kVehicleSize = 0x40u;
// Who touches an item: see item_looked.
constexpr std::uint32_t kItemLooks = 0x080593A4u, kAfterItemLooks = 0x08059474u, kFirstBox = 0x03004870u, kSecondBox = 0x03004878u, kWhatTouches = 0x080128A8u;
constexpr std::uint32_t kBodyWholeX = 0x16u, kBodyWholeY = 0x1Au, kNoBox = 0x8000u;
constexpr std::uint32_t kItemsAskForTheFirst = 0x08059538u;

constexpr std::uint32_t kPlayerButtons = 0x030019B0u, kWalkScript = 0x030019B8u, kActionMasks = 0x083CD040u, kAutoFire = 0x030019A8u;
constexpr std::uint32_t kButtonNew = 0u, kButtonHeld = 2u, kButtonMask = 4u;
constexpr std::uint32_t kRight = 0x10u, kLeft = 0x20u, kUp = 0x40u, kDown = 0x80u, kStart = 8u, kJump = 1u, kFireAction = 0x10u;

// The first player's frames take less than 0x30 from 0. From 0x1F0 to 0x25F the game keeps the frames of the grenades' explosions (0x08017A0C), which sprite_art.cpp draws from its sheets: no sprite in 83 recorded states used them. Up from 0x210 leaves room for the big bullets, below.
// With no view its frames go where the original game shows them over a grenade's explosion, in tiles the first one has no use for.
constexpr std::uint32_t kSecondTileInTheGba = 0x210u;
std::uint32_t second_tile() {
    return msa::past_the_hardware() ? msa::kSecondFramesTile : kSecondTileInTheGba;
}
constexpr std::uint32_t kWalterPalette = 0x000u, kTyraPalette = 0x003u;
constexpr int kBesideFirst = 20;

// In memory the game does not use, so that a saved state brings it too.
constexpr std::uint32_t kKept = 0x0203E000u;
constexpr std::uint32_t kKeptSecond = kKept, kKeptWanted = kKept + 4u, kKeptKeys = kKept + 8u, kKeptButtons = kKept + 0xCu, kKeptTestKeys = kKept + 0x14u, kTestSwitch = 0x400u;
constexpr std::uint32_t kKeptLives = kKept + 0x18u, kKeptHasWeapons = kKept + 0x1Cu, kKeptWeapons = kKept + 0x20u, kKeptOut = kKept + 0x28u, kKeptVehicle = kKept + 0x40u;
// It ran out of lives, so that its Start is a continue, the steps left of its countdown, the gun it left, and how it comes in next. arcade.cpp keeps the first one's from +0x90.
constexpr std::uint32_t kKeptWasIn = kKept + 0x80u, kKeptCount = kKept + 0x84u, kKeptGun = kKept + 0x88u, kKeptComes = kKept + 0x8Cu, kKeptLanding = kKept + 0xA0u;
// Who the view has left out (see apart_step), for how many steps with no getting closer, and how close it has been.
constexpr std::uint32_t kKeptLeftOut = kKept + 0xA4u, kKeptApartSteps = kKept + 0xA8u, kKeptApartBest = kKept + 0xACu;
// The height of the ground each one last stood on, the step that changed, which of those are known, and the camera's box for both.
constexpr std::uint32_t kKeptGroundY = kKept + 0xB0u, kKeptGroundChanged = kKept + 0xB8u, kKeptGroundKnown = kKept + 0xC0u, kKeptZone = kKept + 0xC4u;
// The one left out is on its way down just now.
constexpr std::uint32_t kKeptLeftFalling = kKept + 0xCCu;
// What it rides from one part to the next, the plane that is its own (see planes_step), both having flown in the air battle, and that the next time it comes in is at a part's start.
constexpr std::uint32_t kKeptCarries = kKept + 0xD0u, kKeptPlane = kKept + 0xDCu, kKeptBothFlew = kKept + 0xE0u, kKeptNoBlink = kKept + 0xE4u, kKeptStateAfterWayIn = kKept + 0xE8u, kKeptWalkEnded = kKept + 0xECu;
// The second one's bullets: what the game has at 0x030025A8, its records, whether it shares the first one's, as a plane's are too big, and of each actor of the pool whether it is its.
constexpr std::uint32_t kKeptBank = kKept + 0xF0u, kKeptBankRecords = kKept + 0x100u, kKeptBankShared = kKept + 0x130u, kKeptOwners = kKept + 0x140u;
// How far apart they can be for the view to have both: on the canvas, with what they need of it, and sideways as far as the walls let them. A little closer to count as together again.
constexpr int kFitRows = msa::kRowsInOneView, kFitColumns = 288, kFitAgain = 16;
constexpr int kStepsOfASecond = 30;
constexpr std::uint32_t kComesBesideFirst = 0u, kComesWhereItWas = 1u, kComesFirstTime = 2u, kComesByStart = 3u;
constexpr int kStepsOfCountdown = 510, kStepsOfANumber = 51;  // Ten numbers, of 1.7 seconds each. As arcade.cpp's.
constexpr std::uint32_t kDataCameraX = 8u, kDataCameraY = 9u;  // If a player counts for the camera that way (0x0800FA88), which 0x08012640 clears.
constexpr std::uint32_t kDoesNothing = 0x08013A11u;

constexpr std::uint32_t kReturnsHere = 0xF0000001u;  // As arcade.cpp: nowhere.

// ----- A soldier's way in: see second_way_in.
constexpr std::uint32_t kWayIn = 0x080137ECu, kWayInAfterFrames = 0x0801380Eu, kWayRecord = 0x08009AFCu, kWayPlaced = 0x08009C26u;
constexpr std::uint32_t kPlayerStarts = 0x08013799u, kPlayerWaits = 0x080137C9u;
constexpr std::uint32_t kWayX = 0u, kWayY = 4u, kWayKind = 8u, kWayWalk = 0xCu;
constexpr std::uint32_t kWayOfASceneFirst = 15u, kWayOfASceneLast = 16u, kWayLastWithVehicle = 2u;
constexpr std::uint32_t kOwnerBits = 0xB6u;  // 0x080137EC sets the bit of a soldier's index, its shots take it. The second one has always had the first one's.
constexpr int kBesideAtWayIn = 24, kFloorLooksDown = 120, kSameFloor = 16, kPlaneBelow = 48;

// ----- The plane of Mission 5: see CLAUDE.md, "Two players".
constexpr std::uint32_t kFirstCarries = 0x03004490u, kCarriesSize = 12u, kKeepCarried = 0x08009628u, kKindOfAPlane = 2u;
constexpr std::uint32_t kLevelBridge = 51u, kLevelAirBattle = 48u;
constexpr std::uint32_t kAsksIfRides = 0x0801C630u, kBridgeAsks = 0x08001AD6u, kAirBattleAsks = 0x08001C0Au, kBridgeLeaves = 0x08001AF8u, kAirBattleLeaves = 0x08001C38u, kWayOutStep = 0x0805AEACu;
constexpr std::uint32_t kPlaneStarts = 0x0801F031u, kPlaneType = 6u, kNewActor = 0x080041E0u, kNoActor = 0x020004E0u, kObjectsParent = 0x020001D0u, kOnTheMap = 0x03004460u;
constexpr std::uint32_t kSetType = 0x0805BBC4u, kPlaceBody = 0x08009F20u, kType = 4u, kGroup = 0xC5u;
constexpr int kSecondPlaneX = 100, kSecondPlaneY = 99;
constexpr std::uint32_t kCarriedStates[] = {0x0801CEF1u, 0x0801EF95u, 0x080208E1u};
constexpr std::uint32_t kKeysNew = 0x03004448u, kKeysHeld = 0x0300444Cu, kKeyL = 0x200u;
// Measured in the parts with the plane: nothing uses tiles 0x190 to 0x1FF there. The plane, its gun and its jets take 0x120 to 0x18F, and a parachute 0x120.
constexpr std::uint32_t kPlaneTilesFirst = 0x120u, kPlaneTilesEnd = 0x190u, kSecondPlaneTiles = 0x70u;
constexpr std::uint32_t kDraws = 0x08011638u, kPlaneFree = 0x0801F13Du;
// ----- The graphics of the bullets. The game has one place for them, for the weapon or the vehicle of its one soldier: see CLAUDE.md, "Two players". The second one has a place of its own.
constexpr std::uint32_t kBulletsLoad = 0x080172F0u, kWeaponAsks = 0x080175F8u, kVehicleAsks = 0x080177D4u, kActorMade = 0x080041E0u, kLoadGunNow = 0x08012B2Cu;
constexpr std::uint32_t kBankVars = 0x030025A8u, kBankVarsEnd = 0x030025B8u, kBankLoader = 8u;
constexpr std::uint32_t kBankRecords[] = {0x03004680u, 0x030046E0u, 0x03004700u, 0x03004720u};
constexpr std::uint32_t kBankRecordSize = 12u;
// Nothing uses 0x75 to 0x9F, between the common bullets (0x0801755C) and the place of the first one's, 0xA0. The largest take more: the rocket 0x5B and the laser 0x80. Those go over the normal explosions' frames, which sprite_art.cpp draws from its sheets.
// The iron lizards on the ground (states 0x08019375 to 0x08019A48): 3 places in turn, the turn at 0x030025D0 and who has each at 0x030025D8, and each lizard ends when its place is
// another one's. Each place has its tiles at 0xC0 + place * 0x20. Made for one, they are 2 most of one soldier, and with two the third one of either took a place. The second one has its own.
constexpr std::uint32_t kLizardTurn = 0x030025D0u, kLizardPlaces = 0x030025D8u, kLizardCodeFirst = 0x08019374u, kLizardCodeEnd = 0x08019B0Cu, kLizardTilesFirst = 0xC0u, kLizardTilesEnd = 0x120u;
constexpr std::uint32_t kKeptLizardTurn = kKept + 0x240u, kKeptLizardPlaces = kKept + 0x244u;
constexpr std::uint32_t kFlameTilesFirst = 0xA0u, kFlameTilesEnd = 0x120u, kFlameCodeFirst = 0x0801B100u, kFlameCodeEnd = 0x0801B6ACu;
constexpr std::uint32_t kBankSmallTile = 0x75u, kBankBigTile = 0x190u, kWeaponRocket = 3u, kWeaponLaser = 6u, kWeaponBigRocket = 8u, kWeaponBigLaser = 11u;

bool g_on = false, g_second_runs = false, g_item_looks_at_second = false, g_way_placing = false, g_bank_second = false, g_bullets_just_loaded = false;
std::uint32_t g_second_now = 0u, g_way_walk_at = 0u, g_way_walk = 0u;
int g_way_x = 0, g_way_y = 0;

void write8(std::uint32_t addr, std::uint32_t value) {
    const std::uint32_t word = addr & ~3u, shift = (addr & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void write16(std::uint32_t addr, std::uint32_t value) {
    const std::uint32_t word = addr & ~3u, shift = (addr & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

// From a block's start, between the game's own calls, leaving the registers as they were. It gives what the call returned.
std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u, std::uint32_t r3 = 0u) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0;
    g_cpu.R[1] = r1;
    g_cpu.R[2] = r2;
    g_cpu.R[3] = r3;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    const std::uint32_t result = g_cpu.R[0];
    g_cpu = saved;
    return result;
}

// While the second one runs, "the player" is the second one, and its buttons and its vehicle are its own.
// Whom enemies choose to look at (read from the ROM). 0x080070FC, called from 60 places in enemies' code, asks 0x08006F94 which players there are, a bit
// each from 0x0300449C, and 0x08007120 takes the only one, or with both the nearer one sideways, each by 0x08004454(index). But 0x0800903C only ever sets
// the first one's bit, and 0x08004454 ignores its index and gives [0x02000004], the first one. So those enemies only looked at the first one. Both answer
// for two here: 0x08006F94 is replaced, and 0x08004454, which has no PUSH to replace, reads its literal at 0x0800445C, which nothing else reads, so for
// index 1 that literal gives where the second one's actor is kept. 8 other callers of 0x08006F94 and 13 of 0x08004454 go the same way: 0x080071C0 (35
// callers) first takes away those that 0x08007074 rules out, and goes to 0x08007120 too; 0x0800724C (14) takes one at random; 0x080072D8 (3) looks at each.
constexpr std::uint32_t kAsksWithinABox = 0x080071D4u, kAsksForEach = 0x080072F4u, kAsksAtRandom = 0x08007258u;
constexpr std::uint32_t kPlayersThere = 0x08006F94u, kPlayersMask = 0x0300449Cu, kPlayerOfIndexLiteral = 0x0800445Cu;

bool is_dead(std::uint32_t actor);

bool second_counts_for_enemies() {
    const std::uint32_t second = msa::read32(kKeptSecond);
    return second != 0u && msa::read32(kKeptLeftOut) != 2u && !is_dead(second);
}

bool players_there(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on || msa::read32(kKeptSecond) == 0u) return false;
    std::uint32_t mask = msa::read8(kPlayersMask) & 1u;
    if (msa::first_is_out() || msa::read32(kKeptLeftOut) == 1u) mask &= ~1u;
    if (second_counts_for_enemies()) mask |= 2u;
    // An enemy has one it goes for (targets.cpp), and to most of its code that one is the only player. What looks for who is within a box, and at each, gets both.
    const std::uint32_t from = cpu->R[14] & ~1u;
    if (from != kAsksWithinABox && from != kAsksForEach) {
        if (const int who = msa::enemy_goes_for(msa::read32(kCurrentActor), from == kAsksAtRandom)) mask = static_cast<std::uint32_t>(who);
    }
    write8(cpu->R[0], mask);
    cpu->R[0] = mask == 0u ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

// 0x08007120(self, &chosen, players): with both, it measures how far each is sideways, and writes the second one if nearer, but if the first one is the
// nearer it leaves without writing (0x080071AC), so the enemy went on with whatever was there: one player never got there. Here it always writes: the only
// one there, or for an enemy the one it goes for (targets.cpp), or the nearer one sideways (body +0x16), the first one if as near or with none, as the game's does.
constexpr std::uint32_t kChosenWithinABox = 0x08007240u;
constexpr std::uint32_t kChooseNearer = 0x08007120u, kTheFirstOne = 0x02000004u;
bool choose_nearer(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    const std::uint32_t self = cpu->R[0], players = cpu->R[2] & 0xFFu;
    const std::uint32_t first = msa::read32(kTheFirstOne), second = msa::read32(kKeptSecond);
    std::uint32_t chosen = first;
    if (players == 2u && second != 0u) {
        chosen = second;
    } else if (players == 3u && second != 0u) {
        const auto x = [](std::uint32_t actor) { return static_cast<int>(static_cast<std::int16_t>(msa::read16(msa::read32(actor + kBody) + kBodyWholeX))); };
        const int who = msa::enemy_goes_for(self);
        chosen = who != 0 ? (who == 2 ? second : first) : std::abs(x(second) - x(self)) < std::abs(x(first) - x(self)) ? second : first;
    } else if (second != 0u && players != 0u && (cpu->R[14] & ~1u) == kChosenWithinABox) {
        // The only one within the box it asked about, which may not be the one it went for: from now on it is.
        msa::enemy_goes_to(self, static_cast<int>(players));
    }
    if (second != 0u && players != 0u) msa::note_target(self, chosen == second ? 2 : 1);
    msa::write32(cpu->R[1], chosen);
    cpu->R[0] = players == 0u ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

// Literals of the first one's actor in the code of enemies, and in what says if an actor is the player.
constexpr std::uint32_t kEnemyCodeFirst = 0x08030EE0u, kEnemyCodeEnd = 0x08064280u, kFirstByNumber = 0x0803BE48u, kIsThePlayerLiteral = 0x08006F88u;

int literal_read(std::uint32_t address, std::uint32_t original, std::uint32_t* out) {
    if (address == kPlayerOfIndexLiteral && (g_cpu.R[0] & 0xFFu) == 1u && g_on && second_counts_for_enemies()) {
        *out = kKeptSecond;
        return 1;
    }
    if (g_way_placing && address == g_way_walk_at) {
        *out = g_way_walk;
        return 1;
    }
    if (g_bank_second) {
        if (msa::past_the_hardware() && original == kLizardTurn) {
            *out = kKeptLizardTurn;
            return 1;
        }
        if (msa::past_the_hardware() && original == kLizardPlaces) {
            *out = kKeptLizardPlaces;
            return 1;
        }
        if (original >= kBankVars && original < kBankVarsEnd) {
            *out = original - kBankVars + kKeptBank;
            return 1;
        }
        for (std::uint32_t i = 0u; i < 4u; ++i) {
            if (original == kBankRecords[i]) {
                *out = kKeptBankRecords + i * kBankRecordSize;
                return 1;
            }
        }
    }
    if (g_item_looks_at_second && original == kFirstBox) {
        *out = kSecondBox;
        return 1;
    }
    if (original == kPlayer && g_second_now != 0u && address >= kEnemyCodeFirst && address < kEnemyCodeEnd) {
        // An enemy's own code: the one it goes for. In 0x0803BDBC the game compares that one with the first one, to ask for it by its number.
        if (address == kFirstByNumber) return 0;
        const std::uint32_t actor = msa::read32(kCurrentActor);
        const int who = msa::enemy_goes_for(actor);
        msa::note_target(actor, who != 0 ? who : g_second_runs ? 2 : 1);
        if (who != 0) {
            *out = who == 2 ? g_second_now : kPlayer;
            return 1;
        }
    }
    // 0x08006F58(actor, flags) asks if an actor is the player and on the ground, by its address: either one is.
    if (address == kIsThePlayerLiteral && g_second_now != 0u) {
        *out = g_cpu.R[4] == g_second_now ? g_second_now : kPlayer;
        return 1;
    }
    if (!g_second_runs) return 0;
    if (original == kPlayer) {
        *out = g_second_now;
        return 1;
    }
    if (original == kPlayerButtons) {
        *out = kKeptButtons;
        return 1;
    }
    if (original == kPlayerVehicle) {
        *out = kKeptVehicle;
        return 1;
    }
    if (original == kFirstCarries) {
        *out = kKeptCarries;
        return 1;
    }
    return 0;
}

std::uint32_t current_level() {
    return msa::read16(msa::read32(msa::read32(kLevelManager + kData)) + 2u);
}

int body_x(std::uint32_t actor) {
    return static_cast<std::int32_t>(msa::read32(msa::read32(actor + kBody) + kBodyX)) >> 16;
}

int body_y(std::uint32_t actor) {
    return static_cast<std::int32_t>(msa::read32(msa::read32(actor + kBody) + kBodyY)) >> 16;
}

bool is_dead(std::uint32_t actor) {
    return (msa::read8(actor + kDead) & kIsDead) != 0u;
}

// With the second one in, who an actor of the pool sees as the player.
bool sees_second(std::uint32_t actor) {
    // What someone rides sees that one, and so do its parts: its gun is a child of it, with its code among the player's (0x0801B855), and it reads the buttons.
    const std::uint32_t low = actor & 0xFFFFu, parent = msa::read32(actor + kParent) & 0xFFFFu;
    const std::uint32_t second_rides = msa::read16(kKeptVehicle), first_rides = msa::read16(kPlayerVehicle);
    if (second_rides != 0u && (low == second_rides || parent == second_rides)) return true;
    if (first_rides != 0u && (low == first_rides || parent == first_rides)) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    // What the second one fired is its own: a shot that ends takes one off "the player's" shots in the air (0x08013140, data+0x5B), from 22 places,
    // and taken from the first one's, the second one's only went up, to its weapon's most (data+0x5C, 2 rockets), and it fired no more.
    const int number = msa::actor_number(actor);
    // The same for the plane's missile, in the vehicles' code (0x080206D5, which ends at 0x08020886), whoever rides what.
    const bool fired = (state >= kPlayerCodeFirst && state < kVehicleCodeFirst) || (state >= kMissileCodeFirst && state < kMissileCodeEnd);
    if (fired && number >= 0 && msa::read8(kKeptOwners + static_cast<std::uint32_t>(number)) != 0u) return true;
    if (state >= kMissileCodeFirst && state < kMissileCodeEnd && number >= 0) return false;
    if (state >= kPlayerCodeFirst && state < kVehicleCodeFirst) return false;
    // One that comes with someone from the last part, before it has seated it: 0x0801C628 wrote whose it is.
    for (const std::uint32_t carried : kCarriedStates) {
        if (state == carried) return msa::read8(msa::read32(actor + kData)) == 1u;
    }
    // One that nobody rides is for whoever is on foot, or the one who already rides would keep the other one from getting on.
    if (state >= kVehicleCodeFirst && state < kVehicleCodeEnd) {
        if (first_rides != 0u && second_rides == 0u) return true;
        if (second_rides != 0u && first_rides == 0u) return false;
    }
    if (is_dead(g_second_now)) return false;
    // Nobody looks at who the view has left out.
    const std::uint32_t left_out = msa::read32(kKeptLeftOut);
    if (left_out == 2u) return false;
    if (is_dead(kPlayer) || msa::first_is_out() || left_out == 1u) return true;
    const int x = body_x(actor);
    return std::abs(x - body_x(g_second_now)) < std::abs(x - body_x(kPlayer));
}

// A vehicle someone rides is that one's, and so is its gun, whoever was running when they were made: 1 the first one, 2 the second one, 0 nobody.
// So it fires with its rider's bullets, and what it fires is its rider's. Its shells and bullets go by who made them, as they may outlast the ride.
int rider_of(std::uint32_t actor) {
    const std::uint32_t state = msa::read32(actor + kState);
    if (state < kVehicleGunCodeFirst || state >= kVehicleCodeEnd) return 0;
    const std::uint32_t low = actor & 0xFFFFu, parent = msa::read32(actor + kParent) & 0xFFFFu;
    const bool gun = state < kVehicleCodeFirst;
    const std::uint32_t second_rides = msa::read16(kKeptVehicle), first_rides = msa::read16(kPlayerVehicle);
    if (second_rides != 0u && (low == second_rides || (gun && parent == second_rides))) return 2;
    if (first_rides != 0u && (low == first_rides || (gun && parent == first_rides))) return 1;
    return 0;
}

void actor_runs(std::uint32_t) {
    g_second_runs = false;
    g_bank_second = false;
    if (!g_on) return;
    g_second_now = msa::read32(kKeptSecond);
    const std::uint32_t actor = msa::read32(kCurrentActor);
    const bool in_pool = msa::actor_number(actor) >= 0;
    if (g_second_now != 0u) {
        if (actor == g_second_now) g_second_runs = true;
        else if (in_pool) g_second_runs = sees_second(actor);
    }
    // Whose bullets it goes by: the second one's itself, what it rides and its parts, and what any of those made.
    if (msa::read32(kKeptBankShared) != 0u) return;
    const int rider = in_pool ? rider_of(actor) : 0;
    if (actor == g_second_now && g_second_now != 0u) {
        g_bank_second = true;
    } else if (rider != 0) {
        g_bank_second = rider == 2;
        write8(kKeptOwners + static_cast<std::uint32_t>(msa::actor_number(actor)), g_bank_second ? 1u : 0u);
    } else if (in_pool) {
        const std::uint32_t state = msa::read32(actor + kState);
        g_bank_second = (g_second_runs && state >= kPlayerCodeFirst && state < kVehicleCodeEnd) || msa::read8(kKeptOwners + static_cast<std::uint32_t>(msa::actor_number(actor))) != 0u;
    }
}

// Each actor made says if it goes by the second one's bullets, as it was made by what does.
void actor_made(std::uint32_t) {
    const std::uint32_t actor = msa::read32(kFreeList);
    if (msa::actor_number(actor) >= 0) write8(kKeptOwners + static_cast<std::uint32_t>(msa::actor_number(actor)), g_bank_second ? 1u : 0u);
}

// A soldier's gun is seen to, which asks for the graphics of its bullets if they are not there (0x08017364).
void gun_loaded(std::uint32_t) {
    if (g_on) g_bank_second = g_second_runs && msa::read32(kKeptBankShared) == 0u;
}

// The second one's weapon: in its own place, which depends on how many tiles it has.
void weapon_asks(std::uint32_t) {
    if (!g_on) return;
    g_bank_second = g_second_runs;
    if (!g_second_runs) return;
    msa::write32(kKeptBankShared, 0u);
    if (msa::past_the_hardware()) g_cpu.R[0] = msa::kSecondBulletsTile;
    else g_cpu.R[0] = g_cpu.R[1] == kWeaponRocket || g_cpu.R[1] == kWeaponLaser || g_cpu.R[1] == kWeaponBigRocket || g_cpu.R[1] == kWeaponBigLaser ? kBankBigTile : kBankSmallTile;
}

// What the second one rides. A plane's take 0x82 tiles, which in the GBA's memory are nowhere to be had, so there it shares the first one's.
void vehicle_asks(std::uint32_t) {
    if (!g_on) return;
    g_bank_second = g_second_runs;
    if (!g_second_runs) return;
    if (msa::past_the_hardware()) {
        msa::write32(kKeptBankShared, 0u);
        g_cpu.R[0] = msa::kSecondBulletsTile;
        return;
    }
    if (g_cpu.R[1] == kKindOfAPlane) {
        msa::write32(kKeptBankShared, 1u);
        g_bank_second = false;
        return;
    }
    msa::write32(kKeptBankShared, 0u);
    g_cpu.R[0] = kBankSmallTile;
}

// The game loads them once a step if they were asked for, from the level manager's step. So the second one's too. The plane's go 2 tiles over the place of a plane's own frames (0x120), which a plane that nobody rides does not load again, as its frame does not change: actor_draws sees to that.
void bullets_load(std::uint32_t) {
    if (!g_on || g_bank_second) return;
    g_bullets_just_loaded = msa::read32(kBankVars + kBankLoader) != 0xFFFFFFFFu || msa::read32(kKeptBank + kBankLoader) != 0xFFFFFFFFu;
    g_bank_second = true;
    guest_call(kBulletsLoad, 0u);
    g_bank_second = false;
}

std::uint32_t moved(std::uint32_t value, std::uint32_t from_actor, std::uint32_t to_actor, std::uint32_t from_data, std::uint32_t to_data) {
    if (value >= from_actor && value < from_actor + kActorSize) return value - from_actor + to_actor;
    if (value >= from_data && value < from_data + kDataSize) return value - from_data + to_data;
    return value;
}

// Ahead of where the first one looks, where the view has it and there is floor, or else behind it. Behind it may be the way out it has just come in by, and touching that would send them both back.
int beside_first(int x, int y) {
    const int ahead = (msa::read8(kPlayer + kFlip) & 1u) != 0u ? -kBesideFirst : kBesideFirst;
    for (const int beside : {x + ahead, x - ahead}) {
        int top = 0;
        if (msa::soldier_can_be_at(beside, y) && msa::map_flags_at(beside, y - 1) != 0u && msa::floor_top(beside, y, &top)) return beside;
    }
    return x;
}

// A new actor of the pool, a child of the first player, as 0x080041E0 makes them, and with all of its as they are now. So it goes when the first one starts again, at each part, and it runs right
// after it, and so after the vehicles: a rider must see what its vehicle says in the same step (0x0801BC88). Then it has a soldier's life, its gun and what it carried, and is yet to be placed. 0 if there is no room.
std::uint32_t new_second() {
    const std::uint32_t actor = msa::read32(kFreeList), count = msa::read16(kFreeCount);
    if (actor == 0u || count < 8u) return 0u;
    msa::write32(kFreeList, msa::read32(actor + kNext));
    write16(kFreeCount, count - 1u);
    const std::uint32_t next = msa::read32(kPlayer + kNext);
    const std::uint32_t data = msa::read32(actor + kData), first_data = msa::read32(kPlayer + kData);
    const std::uint32_t depth = msa::read16(kPlayer + kDepth) + 1u;
    for (std::uint32_t at = 0u; at < kActorSize; at += 4u) {
        // Not where its data is, or how much of it there is (+0xCA): the first one's is larger, and on leaving (0x080040C0) that much would be cleared, over the next actor's.
        if (at == kData || at == kDataBytes) continue;
        msa::write32(actor + at, moved(msa::read32(kPlayer + at), kPlayer, actor, first_data, data));
    }
    for (std::uint32_t at = 0u; at < kDataSize; at += 4u) msa::write32(data + at, moved(msa::read32(first_data + at), kPlayer, actor, first_data, data));
    msa::write32(actor + kParent, kPlayer);
    write16(actor + kDepth, depth);
    msa::write32(actor + kPrevious, kPlayer);
    msa::write32(actor + kNext, next);
    msa::write32(next + kPrevious, actor);
    msa::write32(kPlayer + kNext, actor);
    write8(actor + kInherited, msa::read8(kPlayer + kInherited));

    write8(data + kDataIndex, 1u);
    // The soldier the first one is not: the two always differ, as the player asked, and Soldier Select with two keeps the one each chose so.
    const std::uint32_t soldier = msa::read8(msa::read32(kPlayer + kData) + kDataCharacter) != 0u ? 0u : 1u;
    write8(data + kDataCharacter, soldier);
    // As 0x08013778.
    const std::uint32_t tables = msa::read32(kSoldierTables + soldier * 4u);
    msa::write32(actor + kFrameTable, msa::read32(tables));
    msa::write32(actor + kGroupTable, msa::read32(tables + 4u));
    msa::write32(actor + kOtherTable, msa::read32(tables + 8u));
    write16(actor + kTile, second_tile());
    msa::write32(msa::read32(actor + kAnimation) + kAnimationFrame, 0u);
    // The first one's blink is the first one's.
    write16(data + kDataBlink, 0u);
    // A reference of its own on the palette, as the game counts them, or its leaving would free the first one's.
    write8(actor + kPaletteCount, 0u);
    guest_call(kAskPalette, actor, soldier == 0u ? kWalterPalette : kTyraPalette, 0u);
    write16(kKeptButtons + kButtonMask, 0xFFFFu);
    // Its own vehicle, none for now, with what else the first one's record has.
    for (std::uint32_t at = 0u; at < kVehicleSize; at += 4u) msa::write32(kKeptVehicle + at, msa::read32(kPlayerVehicle + at));
    write16(kKeptVehicle, 0u);
    msa::write32(kKeptSecond, actor);
    // No bullets loaded, as 0x080172C8 has it at a level's load. The tiles do not last from part to part.
    for (std::uint32_t at = 0u; at < kBankRecordSize * 4u; at += 4u) msa::write32(kKeptBankRecords + at, 0u);
    for (std::uint32_t at = 0u; at < 16u; at += 4u) msa::write32(kKeptBank + at, 0u);
    msa::write32(kKeptBank + kBankLoader, 0xFFFFFFFFu);
    msa::write32(kKeptBankShared, 0u);
    // A soldier of its own, as the game starts one and arcade.cpp brings one back: whatever the first one is doing, its life, a pistol and its grenades.
    g_second_now = actor;
    g_second_runs = true;
    guest_call(kPlayerAnew, actor);
    g_second_runs = false;
    // What it had in the last part, as the first one keeps it: nothing clears the data of its actor between parts.
    if (msa::read32(kKeptHasWeapons) != 0u) {
        msa::write32(data + kDataWeapons, msa::read32(kKeptWeapons));
        msa::write32(data + kDataWeapons + 4u, msa::read32(kKeptWeapons + 4u));
    }
    return actor;
}

// With the game already going, on foot beside the first one. With a place given, it drops from the sky there, as the first one comes back (arcade.cpp), whatever the first one is doing.
void join(bool placed, int place_x, int place_y, bool by_start) {
    const std::uint32_t actor = new_second();
    if (actor == 0u) return;
    const std::uint32_t data = msa::read32(actor + kData);
    // Beside the first one if there is floor there, or on the same spot.
    const std::uint32_t body = msa::read32(actor + kBody);
    const int feet = static_cast<std::int32_t>(msa::read32(body + kBodyY)) >> 16;
    if (!placed) {
        const int x = beside_first(body_x(kPlayer), feet);
        const std::uint32_t moves = static_cast<std::uint32_t>(x - body_x(kPlayer)) << 16;
        for (const std::uint32_t at : {kBodyLocalX, kBodyX, kBodyLastX}) msa::write32(body + at, msa::read32(body + at) + moves);
        // On a slope the first one's feet can be under the top of the next column, and a floor only stops what comes from above.
        int top = feet;
        if (moves != 0u && msa::floor_top(x, feet, &top) && top != feet) {
            const std::uint32_t rises = static_cast<std::uint32_t>(top - feet) << 16;
            for (const std::uint32_t at : {kBodyLocalY, kBodyY, kBodyLastY}) msa::write32(body + at, msa::read32(body + at) + rises);
        }
    }
    g_second_runs = true;
    g_bank_second = true;
    guest_call(kSetForm, actor, 1u);
    guest_call(kSetGun, actor);
    guest_call(kSetGunPicture, actor);
    guest_call(kLoadGun, actor);
    // The first one may have just come in, and the game goes by this to say that a soldier is not playing yet.
    write8(data + kDataStates, msa::read8(data + kDataStates) & ~kNotPlaying);
    // The camera goes by it, up and down and sideways, whatever the first one's say just now (0x0800FA88).
    write8(data + kDataCameraX, 0xFFu);
    write8(data + kDataCameraY, 0xFFu);
    const bool drops = placed && msa::second_drops(actor, place_x, place_y, by_start);
    if (!drops) guest_call(kStanding, actor);
    g_second_runs = false;
    g_bank_second = false;
    const bool at_part_start = !placed && msa::read32(kKeptNoBlink) != 0u;
    msa::write32(kKeptNoBlink, 0u);
    if (!drops) write8(actor + kDead, msa::read8(actor + kDead) & ~kIsDead);
    if (!drops && !at_part_start) {
        // The game's blink after a hit, as arcade.cpp's.
        write16(data + kDataBlink, placed && by_start ? kBlinkAfterStart : kBlinkSteps);
        write8(data + kDataBlinkOn, kBlinking);
        write8(actor + kDead, msa::read8(actor + kDead) | kIsSafe);
    }
    std::fprintf(stderr, "[msa] two players: the second one joins at %08X, data %08X, %s\n", actor, data, drops ? "from the sky" : "beside the first");
}

// The first floor under a point, or a height that no floor has.
int floor_under(int x, int y) {
    for (int down = 0; down < kFloorLooksDown; down += 8) {
        if (msa::map_flags_at(x, y - down) != 0u) return y - down;
    }
    return -1000;
}

// Where the second one goes from where the first one comes in, which the way in only has for one: ahead of it, as its way there is the first one's, where there is the same floor, or less far ahead, or else in its place. Never behind it, where the way out it came in by may lie: anyone in that box leaves, as soon as the walk ends. With a plane, under it, as they are too wide to be beside each other, and over it the view would not have it. Only the ways that walk or are in place bring what it rode (0x08013BF4).
void choose_way_place(std::uint32_t way) {
    g_way_x = 0;
    g_way_y = 0;
    g_way_walk_at = 0u;
    if (msa::read8(kKeptCarries) == kKindOfAPlane && msa::read32(way + kWayKind) <= kWayLastWithVehicle) {
        g_way_y = -kPlaneBelow;
        return;
    }
    const int x = static_cast<std::int32_t>(msa::read32(way + kWayX)), y = static_cast<std::int32_t>(msa::read32(way + kWayY));
    const int walks = static_cast<std::int32_t>(msa::read32(way + kWayWalk));
    const int ahead = walks < 0 ? kBesideAtWayIn : walks > 0 ? -kBesideAtWayIn : (msa::read8(kPlayer + kFlip) & 1u) != 0u ? -kBesideAtWayIn : kBesideAtWayIn;
    const int floor = floor_under(x, y);
    for (const int beside : {ahead, ahead * 2 / 3, ahead / 3}) {
        if (msa::map_flags_at(x + beside, y) == 0u && std::abs(floor_under(x + beside, y) - floor) <= kSameFloor) {
            g_way_x = beside;
            break;
        }
    }
    // The first one may start on the far side of a wall, as at a door in the Dungeon, which it walks through as those are only walls from one side (0x030044F8), or down a slope. Ahead of it the second one could start inside the wall, with no floor to stop it, or under the slope. So it starts further along, where its way is clear, and its walk is that much shorter: the way in reads this as any other word of the ROM.
    const int to = x + g_way_x, its_floor = floor_under(to, y), step = walks > 0 ? -8 : 8;
    int from = to + walks;
    while (from != to && (step > 0 ? from < to : from > to) && (msa::map_flags_at(from, y) != 0u || std::abs(floor_under(from, y) - its_floor) > kSameFloor)) from += step;
    if (step > 0 ? from > to : from < to) from = to;
    g_way_walk_at = way + kWayWalk;
    g_way_walk = static_cast<std::uint32_t>(from - to);
}

// Where 0x08009B48 is about to place a soldier that comes in, with x in r5 and y in r3.
void way_placed(std::uint32_t) {
    if (!g_way_placing) return;
    g_cpu.R[5] += static_cast<std::uint32_t>(g_way_x) << 16;
    g_cpu.R[3] += static_cast<std::uint32_t>(g_way_y) << 16;
}

// 0x080137EC clears a soldier's tile for its frames, the first one's being at 0, before its gun's are loaded.
void way_in_has_frames(std::uint32_t) {
    if (g_second_runs && g_cpu.R[7] == g_second_now) write16(g_second_now + kTile, second_tile());
}

// In the air battle everyone has a plane, as who is on foot there would never land. A soldier comes with the other one's if it has none.
void both_have_planes() {
    if (msa::read8(kKeptCarries) != kKindOfAPlane) msa::first_needs_a_plane();
    const std::uint32_t first = msa::read8(kFirstCarries), second = msa::read8(kKeptCarries);
    const auto copy = [](std::uint32_t from, std::uint32_t to) {
        for (std::uint32_t at = 0u; at < kCarriesSize; at += 4u) msa::write32(to + at, msa::read32(from + at));
    };
    // With the helicopter there, one has it and the other one the plane.
    if (first == kKindOfAPlane && second != kKindOfAPlane) {
        copy(kFirstCarries, kKeptCarries);
        msa::copter_is_for(1, !msa::copter_with(0));
    } else if (second == kKindOfAPlane && first != kKindOfAPlane && !msa::first_is_out()) {
        copy(kKeptCarries, kFirstCarries);
        msa::copter_is_for(0, !msa::copter_with(1));
    }
}

// At a part's start the second one comes in as the first one does, by the game's own code for that, with its walk, its vehicle from the last part or its parachute, and no blink: the first one's way in is about to run, and this runs it for the second one first. It only has one script to walk by, which the first one's sets anew.
void second_way_in(std::uint32_t) {
    if (!g_on || g_cpu.R[0] != kPlayer) return;
    msa::write32(kKeptPlane, 0u);
    msa::write32(kKeptBothFlew, 0u);
    msa::write32(kKeptGroundKnown, 0u);
    if (msa::read32(kKeptWanted) == 0u) return;
    if (current_level() == kLevelAirBattle) both_have_planes();
    if (msa::read32(kKeptSecond) != 0u) return;
    const std::uint32_t way = guest_call(kWayRecord, 0u);
    const std::uint32_t kind = msa::read32(way + kWayKind);
    // A scene with the first one alone (0x08013CCC): it comes in beside it after that.
    if (kind >= kWayOfASceneFirst && kind <= kWayOfASceneLast) {
        msa::write32(kKeptNoBlink, 1u);
        return;
    }
    const std::uint32_t actor = new_second();
    if (actor == 0u) return;
    choose_way_place(way);
    const std::uint32_t script = msa::read32(kWalkScript), owner = msa::read8(actor + kOwnerBits);
    g_way_placing = true;
    g_second_runs = true;
    g_bank_second = true;
    guest_call(kWayIn, actor);
    g_second_runs = false;
    g_bank_second = false;
    g_way_placing = false;
    msa::write32(kWalkScript, script);
    write8(actor + kOwnerBits, owner | 1u);
    write16(actor + kTile, second_tile());
    // The loop goes on to it next, right after the first one, and a vehicle just made has not run yet to say it is riding (0x0801BC88). The first one does not run again in this step, so it starts on the next one too.
    msa::write32(kKeptStateAfterWayIn, msa::read32(actor + kState));
    msa::write32(actor + kState, kDoesNothing);
    msa::write32(kKeptComes, kComesBesideFirst);
    msa::write32(kKeptWasIn, 0u);
    msa::write32(kKeptCount, 0u);
    msa::write32(kKeptGun, 0u);
    msa::write32(kKeptLanding, 0u);
    std::fprintf(stderr, "[msa] two players: the second one comes in by the way in at %08X, data %08X, kind %u, by %d,%d\n", actor, msa::read32(actor + kData), kind, g_way_x, g_way_y);
}

int setting_number(const char* key, int otherwise) {
    const std::string text = msa::setting(key);
    return text.empty() ? otherwise : std::atoi(text.c_str());
}

constexpr std::uint32_t kStep = 0x03002B00u;

// ----- When they are too far apart for one view. Each one's height goes by the ground it last stood on, or lower in a fall, so that a jump does not count, as for the canvas.
int ground_of(int who, std::uint32_t soldier, bool riding, std::uint32_t step) {
    const std::uint32_t place = kKeptGroundY + static_cast<std::uint32_t>(who) * 4u, bit = 1u << who, known = msa::read32(kKeptGroundKnown);
    const int y = body_y(soldier), ground = static_cast<int>(msa::read32(place));
    const bool is_known = (known & bit) != 0u;
    if (is_known && !riding && (msa::read8(soldier + kFlip) & kOnGround) == 0u && y >= ground) return ground;
    if (!is_known || y != ground) msa::write32(kKeptGroundChanged + static_cast<std::uint32_t>(who) * 4u, step);
    msa::write32(place, static_cast<std::uint32_t>(y));
    msa::write32(kKeptGroundKnown, known | bit);
    return y;
}

// The one left out comes down beside the other one, as if from the sky, with no life lost and with all it has. Not while it rides: it has to get out.
void comes_down(std::uint32_t left_out, std::uint32_t second) {
    msa::write32(kKeptLeftOut, 0u);
    std::fprintf(stderr, "[msa] two players: %s comes down\n", left_out == 1u ? "the first one" : "the second one");
    if (left_out == 1u) {
        msa::first_comes_down();
        return;
    }
    int x = body_x(kPlayer), y = body_y(kPlayer);
    msa::place_to_come_back(1, &x, &y);
    const std::uint32_t data = msa::read32(second + kData);
    g_second_now = second;
    g_second_runs = true;
    const bool drops = msa::second_drops(second, x, y, true, true);
    if (!drops) guest_call(kStanding, second);
    g_second_runs = false;
    if (!drops) {
        write16(data + kDataBlink, kBlinkAfterStart);
        write8(data + kDataBlinkOn, kBlinking);
    }
}

// Each step with the second one in. While they fit, the camera goes by both. When they do not, it stays with the higher one, the player's choice: who climbs keeps it, and who falls does not take it. The other one is left out, which is not a wall for anyone: that one can get back on its own, as long as it gets closer, or its Start or the time brings it up or down to the other one.
void apart_step(std::uint32_t second, std::uint32_t fresh, bool playing) {
    const bool first_plays = !msa::first_is_out() && !is_dead(kPlayer) && !msa::first_entering();
    const bool second_plays = !is_dead(second) && !msa::second_entering();
    if (!playing || !first_plays || !second_plays) {
        msa::write32(kKeptLeftOut, 0u);
        msa::write32(kKeptGroundKnown, 0u);
        return;
    }
    const std::uint32_t step = msa::read16(kStep);
    const bool first_rides = msa::read16(kPlayerVehicle) != 0u, second_rides = msa::read16(kKeptVehicle) != 0u;
    const int first_ground = ground_of(0, kPlayer, first_rides, step);
    const int second_ground = ground_of(1, second, second_rides, step);
    const bool first_in_air = !first_rides && (msa::read8(kPlayer + kFlip) & kOnGround) == 0u;
    const bool second_in_air = !second_rides && (msa::read8(second + kFlip) & kOnGround) == 0u;
    const int rows = std::abs(first_ground - second_ground), columns = std::abs(body_x(kPlayer) - body_x(second));
    const std::uint32_t left_out = msa::read32(kKeptLeftOut);
    if (left_out == 0u) {
        if (rows <= kFitRows && columns <= kFitColumns) return;
        const std::uint32_t who = first_ground >= second_ground ? 2u : 1u;
        msa::write32(kKeptLeftOut, who);
        msa::write32(kKeptLeftFalling, 0u);
        msa::write32(kKeptApartSteps, 0u);
        msa::write32(kKeptApartBest, static_cast<std::uint32_t>(rows + columns));
        std::fprintf(stderr, "[msa] two players: apart by %d rows and %d columns, %s left out\n", rows, columns, who == 1u ? "the first one" : "the second one");
        return;
    }
    if (rows <= kFitRows - kFitAgain && columns <= kFitColumns - kFitAgain) {
        msa::write32(kKeptLeftOut, 0u);
        std::fprintf(stderr, "[msa] two players: together again\n");
        return;
    }
    // Its Start, or the time, is no way out of a pit.
    const bool falling = (left_out == 1u ? first_in_air : second_in_air) && msa::read32(kKeptGroundChanged + (left_out - 1u) * 4u) == step;
    msa::write32(kKeptLeftFalling, falling ? 1u : 0u);
    // Going through a way out, nobody stays behind, and the game could not go on if that one fell in a pit on the way.
    const bool rides = msa::read16(left_out == 1u ? kPlayerVehicle : kKeptVehicle) != 0u;
    if (msa::read32(kWalkScript) != 0u) {
        if (!rides) comes_down(left_out, second);
        return;
    }
    const std::uint32_t distance = static_cast<std::uint32_t>(rows + columns);
    std::uint32_t steps = msa::read32(kKeptApartSteps) + 1u;
    if (distance < msa::read32(kKeptApartBest)) {
        msa::write32(kKeptApartBest, distance);
        steps = 0u;
    }
    msa::write32(kKeptApartSteps, steps);
    if (rides || falling) return;
    const int wait = setting_number("two_players.come_down", 8) * kStepsOfASecond;
    const bool asked = left_out == 2u && (fresh & kStart) != 0u;
    if (asked || (wait > 0 && steps >= static_cast<std::uint32_t>(wait))) comes_down(left_out, second);
}

// Its countdown ran out, or there was no continue: out of the game, as the player asked. It is not wanted anywhere, its score is lost, and only its Start
// brings it in again, anew, as the first time.
void second_expires() {
    msa::write32(kKeptWasIn, 0u);
    msa::write32(kKeptCount, 0u);
    msa::score_reset(1);
    std::fprintf(stderr, "[msa] two players: the second one let its countdown run out, out of the game\n");
}

// Out of lives: what it leaves stays where it fell, for the time of its countdown, while the first one plays.
void second_goes_out(std::uint32_t second) {
    int x = 0, y = 0;
    const bool can = msa::any_continue();
    const bool on_foot = (msa::read16(kLevelFlags) & kVehicleParts) == 0u;
    msa::write32(kKeptWanted, 0u);
    msa::write32(kKeptWasIn, 1u);
    msa::write32(kKeptCount, can ? static_cast<std::uint32_t>(kStepsOfCountdown) : 0u);
    msa::write32(kKeptGun, can && on_foot && msa::place_of_death(second, &x, &y) ? msa::drop_gun(x, y) : 0u);
    msa::write32(kKeptLanding, 0u);
    if (!can) second_expires();
}

// It is wanted: it comes in on the next step that can have it.
void second_comes(bool was_in) {
    msa::write32(kKeptWanted, 1u);
    msa::write32(kKeptHasWeapons, 0u);
    msa::write32(kKeptLives, static_cast<std::uint32_t>(setting_number("arcade.lives", 3) - 1));
    msa::write32(kKeptComes, !msa::feature_on("arcade_life") ? kComesBesideFirst : was_in ? kComesByStart : kComesFirstTime);
    if (!was_in) msa::write32(kKeptCount, 0u);
    std::fprintf(stderr, "[msa] two players: the second one's Start, %s\n", was_in ? "a continue" : "to join");
}

// Its Start, to join or, if it ran out, as a continue while there is one. With the arcade's rules its soldier is chosen first (soldier_pick.cpp).
void second_starts() {
    const bool was_in = msa::read32(kKeptWasIn) != 0u;
    if (was_in && !msa::take_continue(1)) return;
    if (!msa::pick_starts(1, was_in ? msa::kPickOnTheGun : msa::kPickNoGun)) second_comes(was_in);
}

// If it can come in now, and where. Its own continue lands it on the gun it left, if its countdown had not ended. If someone took it, it has none. If it went with the view, or it could leave
// none, a new one lands with it, as if it had stayed. The first time, beside the first one.
void come_in_if_it_can() {
    int x = 0, y = 0;
    const std::uint32_t comes = msa::read32(kKeptComes);
    bool placed = false;
    // The first one is about to come in, and it will with it.
    const std::uint32_t first_state = msa::read32(kPlayer + kState);
    if (first_state == kPlayerStarts || first_state == kPlayerWaits) return;
    if (comes == kComesByStart) {
        msa::gun_step(kKeptGun);
        const std::uint32_t left = msa::read32(kKeptGun);
        const bool on_the_gun = msa::gun_lying(left, &x, &y);
        placed = on_the_gun || msa::place_to_come_back(1, &x, &y);
        if (placed && !on_the_gun && left != msa::kGunTaken && msa::read32(kKeptCount) != 0u) {
            msa::write32(kKeptLanding, msa::drop_gun(x, y));
            msa::write32(kKeptCount, 0u);  // Only one, if it cannot come in yet.
        }
    } else if (comes == kComesWhereItWas) {
        placed = msa::place_to_come_back(1, &x, &y);
    } else if (comes == kComesFirstTime) {
        placed = msa::place_to_come_back(0, &x, &y);
        if (placed) {
            const int beside = beside_first(x, y);
            int top = y;
            if (beside != x && msa::floor_top(beside, y, &top)) y = top;
            x = beside;
        }
    }
    // With nowhere to stand, as it falls to the parachute's part, beside the first one if that one is on its parachute, and with one of its own.
    if (!placed && comes != kComesBesideFirst && msa::soldier_parachuting(kPlayer)) {
        x = body_x(kPlayer) + kBesideAtWayIn;
        y = body_y(kPlayer);
        placed = true;
        msa::second_by_parachute();
    }
    // At the start of a part it comes in beside the first one, when that one stands, or has gone out, as it goes as soon as it stands.
    const std::uint8_t first_flags = msa::read8(kPlayer + kDead);
    const bool first_stands = (msa::read8(kPlayer + kFlip) & kOnGround) != 0u && (first_flags & kIsDead) == 0u;
    const bool first_gone = msa::first_is_out() && msa::read32(kPlayer + kState) == kDoesNothing;
    if (!placed && !first_stands && !first_gone) return;
    join(placed, x, y, comes == kComesByStart);
    if (msa::read32(kKeptSecond) == 0u) return;
    msa::write32(kKeptComes, kComesBesideFirst);
    msa::write32(kKeptWasIn, 0u);
    msa::write32(kKeptCount, 0u);
}

// ----- What its HUD shows, asked each step as the first one's controller does, at 0x0801210C.
constexpr std::uint32_t kAskRiding = 0x08012948u, kAskLife = 0x08012900u, kAskAmmo = 0x080128D4u, kAskBombs = 0x080129A0u;
constexpr std::uint32_t kBombLabels = 0x0807EB9Cu;
int g_hud_ammo = -1, g_hud_bombs = 0, g_hud_bar = 0, g_hud_lives = 0;
std::uint32_t g_hud_label = 0u;
bool g_hud_riding = false;

void ask_hud(std::uint32_t second) {
    g_second_now = second;
    g_second_runs = true;
    g_hud_riding = guest_call(kAskRiding, 1u) != 0u;
    guest_call(kAskLife, 1u, kKeptOut, kKeptOut + 2u);
    const int life = static_cast<std::int16_t>(msa::read16(kKeptOut)), most = static_cast<std::int16_t>(msa::read16(kKeptOut + 2u));
    g_hud_ammo = static_cast<std::int16_t>(guest_call(kAskAmmo, 1u));
    guest_call(kAskBombs, 1u, kKeptOut + 4u, kKeptOut + 6u);
    g_second_runs = false;
    g_hud_bombs = msa::read16(kKeptOut + 6u);
    g_hud_label = msa::read8(kBombLabels + msa::read8(kKeptOut + 4u));
    g_hud_lives = static_cast<int>(msa::read32(kKeptLives));
    // As 0x08029678, and empty on foot with the arcade's rules, as arcade.cpp has it for the first one.
    g_hud_bar = most > 0 && life > 0 ? life * 40 / most : 0;
    if (!g_hud_riding && msa::feature_on("arcade_life")) g_hud_bar = msa::hit_to_spare(1) ? 40 : 0;
    if (g_hud_bar > 40) g_hud_bar = 40;
}

// What items look at, as 0x08059524 keeps it for the first one, right after this each step: the box of what it rides, or its own.
void keep_box(std::uint32_t second) {
    write16(kSecondBox, kNoBox);
    if (is_dead(second) || msa::second_entering()) return;
    g_second_now = second;
    g_second_runs = true;
    guest_call(kWhatTouches, 1u, kKeptOut + 8u, kKeptOut + 12u);
    g_second_runs = false;
    const std::uint32_t box = msa::read32(kKeptOut + 12u);
    const std::uint32_t body = msa::read32(msa::read32(kKeptOut + 8u) + kBody);
    write16(kSecondBox, msa::read16(box) + msa::read16(body + kBodyWholeX));
    write16(kSecondBox + 2u, msa::read16(box + 2u) + msa::read16(body + kBodyWholeY));
    write16(kSecondBox + 4u, msa::read16(box + 4u));
    write16(kSecondBox + 6u, msa::read16(box + 6u));
}

// Two planes on the bridge: the one of the level's script, which makes another when it is gone, and this one, in the same way. The same tiles for both would have each one's frames over the other's, so this one and the one that the second one brings to the air battle have others, in actor_draws.
void planes_step(std::uint32_t second, bool playing) {
    const std::uint32_t plane = msa::read32(kKeptPlane);
    if (plane != 0u) {
        const std::uint32_t state = msa::read32(plane + kState);
        if (state < kVehicleCodeFirst || state >= kVehicleCodeEnd) msa::write32(kKeptPlane, 0u);
    }
    if (second == 0u || !playing || msa::read32(kKeptPlane) != 0u || current_level() != kLevelBridge || msa::copter_waits()) return;  // copter.cpp's stands there.
    const std::uint32_t actor = guest_call(kNewActor, kObjectsParent, kPlaneStarts, 0u);
    if (actor == kNoActor) return;
    write16(actor + kType, kPlaneType);
    guest_call(kSetType, actor);
    write8(actor + kGroup, 0xFFu);
    write8(actor + kInherited, 0u);
    guest_call(kPlaceBody, msa::read32(actor + kBody), kOnTheMap, static_cast<std::uint32_t>(kSecondPlaneX) << 16, static_cast<std::uint32_t>(kSecondPlaneY) << 16);
    write16(msa::read32(actor + kData), 0u);
    msa::write32(kKeptPlane, actor);
    std::fprintf(stderr, "[msa] two players: a second plane, actor %08X\n", actor);
}

// In the air battle they go together: when one loses its plane, the other one jumps, with the game's own button for that (0x0801F6A4), so that both fall and the parachute's part comes. True if the second one has to.
bool air_battle_step(std::uint32_t second) {
    if (current_level() != kLevelAirBattle) {
        if (msa::read32(kKeptBothFlew) != 0u) msa::write32(kKeptBothFlew, 0u);
        return false;
    }
    const bool first_rides = msa::read16(kPlayerVehicle) != 0u, second_rides = second != 0u && msa::read16(kKeptVehicle) != 0u;
    if (first_rides && second_rides) {
        msa::write32(kKeptBothFlew, 1u);
        return false;
    }
    if (msa::read32(kKeptBothFlew) == 0u) return false;
    if (first_rides) {
        write16(kKeysNew, msa::read16(kKeysNew) | kKeyL);
        write16(kKeysHeld, msa::read16(kKeysHeld) | kKeyL);
    }
    return second_rides;
}

void buttons_update(std::uint32_t) {
    if (!g_on) {
        // Turned off from the options, or a saved state that had one.
        if (msa::read32(kKeptSecond) != 0u) guest_call(kRemoveActor, msa::read32(kKeptSecond));
        if (msa::read32(kKeptWanted) != 0u) msa::write32(kKeptWanted, 0u);
        return;
    }
    const std::uint32_t second = msa::read32(kKeptSecond);
    const bool playing = msa::read32(kLevelManager + kState) == kManagerPlays;
    const std::uint32_t after_way_in = msa::read32(kKeptStateAfterWayIn);
    if (after_way_in != 0u) {
        msa::write32(kKeptStateAfterWayIn, 0u);
        if (second != 0u) msa::write32(second + kState, after_way_in);
    }
    std::uint32_t held = (~g_host_keyinput2 & 0x3FFu) | msa::read32(kKeptTestKeys);
    // Left and right together is what brings the game down: see CLAUDE.md, the player's code.
    if ((held & (kRight | kLeft)) == (kRight | kLeft)) held &= ~(kRight | kLeft);
    if ((held & (kUp | kDown)) == (kUp | kDown)) held &= ~(kUp | kDown);
    std::uint32_t fresh = held & ~msa::read32(kKeptKeys);
    msa::write32(kKeptKeys, held);
    // Its switch button is apart, and for tools a bit more of the word that is its buttons.
    const bool switch_down = g_host_switch2 != 0 || (msa::read32(kKeptTestKeys) & kTestSwitch) != 0u;
    held &= 0x3FFu;
    fresh &= 0x3FFu;
    msa::second_weapon_buttons(&held, &fresh, switch_down);
    planes_step(second, playing);
    if (air_battle_step(second)) {
        held |= kKeyL;
        fresh |= kKeyL;
    }

    const std::uint32_t script = msa::read32(kWalkScript);
    if (second != 0u && script != 0u) {
        // Walking in or to a way out, as the first one, by the same script: both hands off. The first one's walk says when it ends, as it may be stopped short of its place, and with the second one there first it only waits, where it stopped: asked again, the script would walk it back to the exact place.
        std::uint32_t walks = 0u;
        if (msa::read32(kKeptWalkEnded) != script) {
            g_second_now = second;
            g_second_runs = true;
            walks = guest_call(script, second) & 0xFFFFu;
            g_second_runs = false;
            if (msa::read32(kWalkScript) != script) {
                walks = 0u;
                msa::write32(kKeptWalkEnded, script);
                if (!msa::first_is_out() && !is_dead(kPlayer)) msa::write32(kWalkScript, script);
            }
        }
        write16(kKeptButtons + kButtonMask, 0xFFFFu);
        write16(kKeptButtons + kButtonHeld, walks);
        write16(kKeptButtons + kButtonNew, walks);
    } else {
        msa::write32(kKeptWalkEnded, 0u);
        // As 0x080030C4 and 0x0800315C do for the first one.
        std::uint32_t actions_held = (held & 0xF0u) >> 4, actions_new = actions_held;
        for (std::uint32_t action = 4u; action < 8u; ++action) {
            const std::uint32_t mask = msa::read16(kActionMasks + (action - 4u) * 2u);
            if ((held & mask) != mask) continue;
            actions_held |= 1u << action;
            if ((fresh & mask) != 0u) actions_new |= 1u << action;
        }
        if (msa::read8(kAutoFire) != 0u && (actions_held & kFireAction) != 0u) actions_new |= kFireAction;
        const std::uint32_t mask = msa::read16(kKeptButtons + kButtonMask);
        write16(kKeptButtons + kButtonMask, 0xFFFFu);
        write16(kKeptButtons + kButtonHeld, actions_held & mask);
        write16(kKeptButtons + kButtonNew, actions_new & mask);
    }

    const std::uint32_t count = msa::pick_on(1) ? 0u : msa::read32(kKeptCount);
    if (count != 0u) msa::write32(kKeptCount, count - 1u);
    if (count == 1u && msa::read32(kKeptWasIn) != 0u && msa::read32(kKeptWanted) == 0u) second_expires();
    msa::gun_step(kKeptGun);
    msa::gun_step(kKeptLanding);

    if (second != 0u) {
        const std::uint32_t data = msa::read32(second + kData);
        if (playing && msa::read8(data + kDataOver) != 0u) {
            // Its death does not end the mission. With the arcade's rules it costs a life, and it comes back where it was. With none left it goes, until its Start, and with the first one out too, nobody is left. Off, it comes back as it always did.
            const int lives = static_cast<int>(msa::read32(kKeptLives));
            const bool arcade = msa::feature_on("arcade_life");
            if (arcade && lives <= 0) {
                second_goes_out(second);
            } else if (arcade) {
                msa::write32(kKeptLives, static_cast<std::uint32_t>(lives - 1));
                msa::write32(kKeptComes, kComesWhereItWas);
            }
            std::fprintf(stderr, "[msa] two players: the second one is out, %d left\n", lives);
            guest_call(kRemoveActor, second);
            msa::write32(kKeptHasWeapons, 0u);
            if (arcade && lives <= 0 && msa::first_is_out()) msa::nobody_left();
            return;
        }
        // What it carries and what it rides, for its next start. Each step while the level plays, as some ways of changing part clear the pool's data before it goes.
        if (playing && !is_dead(second)) {
            msa::write32(kKeptWeapons, msa::read32(data + kDataWeapons));
            msa::write32(kKeptWeapons + 4u, msa::read32(data + kDataWeapons + 4u));
            msa::write32(kKeptHasWeapons, 1u);
            g_second_now = second;
            g_second_runs = true;
            guest_call(kKeepCarried, 1u);
            g_second_runs = false;
        } else if (playing) {
            write8(kKeptCarries, 0u);
        }
        ask_hud(second);
        keep_box(second);
        apart_step(second, fresh, playing);
        return;
    }
    msa::write32(kKeptLeftOut, 0u);
    // While the game waits, as a boss dies, its Start only says so: PLEASE WAIT, and it comes in with the next part's way in, or when the game plays again.
    const bool waits = msa::game_waits();
    if (msa::pick_on(1)) msa::pick_buttons(1, fresh);
    else if ((playing || waits) && (fresh & kStart) != 0u && msa::read32(kKeptWanted) == 0u) second_starts();
    else if (playing && !waits && (fresh & kJump) != 0u && msa::read32(kKeptCount) != 0u) msa::write32(kKeptCount, msa::countdown_skips(msa::read32(kKeptCount)));
    // Not in a part made for a vehicle, as under water or in the air (0x080138A8).
    if (playing && !waits && msa::read32(kKeptWanted) != 0u && (msa::read16(kLevelFlags) & kVehicleParts) == 0u) come_in_if_it_can();
}

// A new start of the first one, at a new mission and not at a change of part (0x080125B8): the second one starts anew too, as what it carries and its lives go for that one.
void first_starts_anew(std::uint32_t) {
    if (g_cpu.R[0] == kPlayer) msa::second_starts_anew();
}

// On leaving, as at a change of part. The level's vehicles go with the level.
void actor_reset(std::uint32_t) {
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u || g_cpu.R[0] != second) return;
    write16(kKeptVehicle, 0u);
    msa::write32(kKeptSecond, 0u);
}

// One hit, as arcade.cpp's for the first one, which leaves this one alone.
void damage_coming(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u || g_cpu.R[1] != second || !msa::feature_on("arcade_life")) return;
    if ((msa::read32(g_cpu.R[13] + 4u) & 0xFFFFu) == 0u || (msa::read8(second + kDead) & (kIsDead | kIsSafe)) != 0u) return;
    write16(second + kLife, 1u);
}

// What the level manager does to "the player" when the controls go and come back goes for both.
void for_both(std::uint32_t pc) {
    if (!g_on || g_second_runs) return;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u) return;
    g_second_now = second;
    g_second_runs = true;
    guest_call(pc, 0u);
    g_second_runs = false;
}

// The game's own helpers for two players, which only ever answer for one. 0x08006FB4(index, &actor) says if that player is there, for enemies and prisoners, which ask for both, in 29 places.
bool player_by_index(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    if ((cpu->R[0] & 0xFFu) == 0u) {
        // Out, the first one is not there, for them and for what items look at (0x08059524). Left out of the view it is not there for them, and it can still take what it walks on.
        const bool left_out = msa::read32(kKeptLeftOut) == 1u && (cpu->R[14] & ~1u) != kItemsAskForTheFirst;
        if (!msa::first_is_out() && !left_out) return false;
        msa::write32(cpu->R[1], kPlayer);
        cpu->R[0] = 0u;
        msa::guest_return(cpu);
        return true;
    }
    if ((cpu->R[0] & 0xFFu) != 1u) return false;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u || msa::read32(kKeptLeftOut) == 2u) return false;
    msa::write32(cpu->R[1], second);
    cpu->R[0] = 1u;
    msa::guest_return(cpu);
    return true;
}

// 0x08006FEC(actor, &index) says if an actor is a player, by that address, whoever asks.
bool is_a_player(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u) return false;
    const std::uint32_t actor = cpu->R[0];
    if (actor != second && actor != kPlayer) return false;
    write16(cpu->R[1], actor == second ? 1u : 0u);
    cpu->R[0] = 1u;
    msa::guest_return(cpu);
    return true;
}

// Each item's step (0x08059400) has 0x080593A4(item, flags) say if the player touches it, which only looks at the first one's box, at 0x03004870, and then gives what it has to "the player".
// The second one's box goes where 0x0805905C, which nothing calls, has one for a second player. Whoever touches it is the player for the rest of this actor's step, or the nearer one might get it.
void item_looked(std::uint32_t) {
    if (!g_on || g_item_looks_at_second) return;
    // The gun that lands with a soldier coming back, where it left none to land on, is for that one. It comes beside the other one, who would take it first, while that one is still in the air, and lose what it carries. All the rest is for whoever touches it.
    const std::uint32_t item = g_cpu.R[4];
    if (item == msa::read32(kKeptLanding)) g_cpu.R[0] &= ~1u;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u) return;
    if ((g_cpu.R[0] & 1u) != 0u) {
        g_second_runs = false;
        return;
    }
    if (item == msa::first_landing_gun()) return;
    g_item_looks_at_second = true;
    const std::uint32_t flags = guest_call(kItemLooks, item, 0u);
    g_item_looks_at_second = false;
    if ((flags & 1u) == 0u) return;
    g_cpu.R[0] = flags;
    g_second_now = second;
    g_second_runs = true;
}

// Each actor as it draws, where its tile counts (0x0801167C). The picture of a soldier in a vehicle, getting in or riding, is an actor of its own, a child of the vehicle, which always loads its frames at tile 0, the first
// one's, as the game only had one (0x0801EE58, 0x0801ECC8, 0x080203D0, 0x08023EB4, 0x08023F74, 0x08023FFC). With the second one in a vehicle those went over the first one's, and the other way round. They go to its own tiles, as it does not draw while it rides. A parachute and two planes have their own conflict, in the same way.
void actor_draws(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t second = msa::read32(kKeptSecond), actor = g_cpu.R[0], parent = msa::read32(actor + kParent), tile = msa::read16(actor + kTile);
    if (second != 0u) {
        const std::uint32_t rides = msa::read16(kKeptVehicle);
        if (rides != 0u && tile == 0u && (parent & 0xFFFFu) == rides) write16(actor + kTile, second_tile());
        if (parent == second && tile == kPlaneTilesFirst) write16(actor + kTile, msa::past_the_hardware() ? msa::kSecondParachuteTile : tile + kSecondPlaneTiles);
    }
    // The flame shot has its tiles written in its code (0x0801B3A8, 0x0801B400), from where bullets go.
    const int number = msa::actor_number(actor);
    if (number >= 0 && msa::past_the_hardware() && msa::read8(kKeptOwners + static_cast<std::uint32_t>(number)) != 0u && tile >= kFlameTilesFirst && tile < kFlameTilesEnd) {
        const std::uint32_t state = msa::read32(actor + kState);
        if (state >= kFlameCodeFirst && state < kFlameCodeEnd) {
            write16(actor + kTile, msa::kSecondBulletsTile + tile - kFlameTilesFirst);
            msa::write32(g_cpu.R[1] + kAnimationFrame, 0u);
        }
    }
    if (number >= 0 && msa::past_the_hardware() && msa::read8(kKeptOwners + static_cast<std::uint32_t>(number)) != 0u && tile >= kLizardTilesFirst && tile < kLizardTilesEnd) {
        const std::uint32_t state = msa::read32(actor + kState);
        if (state >= kLizardCodeFirst && state < kLizardCodeEnd) {
            write16(actor + kTile, msa::kSecondLizardTile + tile - kLizardTilesFirst);
            msa::write32(g_cpu.R[1] + kAnimationFrame, 0u);
        }
    }
}

// A vehicle that comes from the last part for the second one is the one with other tiles (actor_draws).
void vehicle_is_for(std::uint32_t) {
    if (g_on && g_cpu.R[1] == 1u && msa::read8(kKeptCarries) == kKindOfAPlane) msa::write32(kKeptPlane, g_cpu.R[0]);
}

// Who rides, for the bridge and the air battle: only these two ask for it (0x08001AD2 and 0x08001C06), and only for the first one. On the bridge the flight starts when everyone in the game has a plane, so whoever got on first hovers and waits. In the air battle it goes on while anyone flies, as the other one is about to jump (air_battle_step).
bool asks_if_rides(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    const std::uint32_t from = cpu->R[14] & ~1u;
    if (from != kBridgeAsks && from != kAirBattleAsks) return false;
    const std::uint32_t second = msa::read32(kKeptSecond);
    const bool second_in = second != 0u || msa::read32(kKeptWanted) != 0u;
    if (!second_in) return false;
    const bool first_in = !msa::first_is_out();
    const bool first_rides = first_in && msa::read16(kPlayerVehicle) != 0u, second_rides = second != 0u && msa::read16(kKeptVehicle) != 0u;
    const bool all = (first_rides || !first_in) && second_rides;
    cpu->R[0] = (from == kBridgeAsks ? all : first_rides || second_rides) ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

// On the bridge the way out's walk could only take someone on foot to the air battle, or one without the other: with two, the way on is by plane. Planes come back if they are lost.
bool way_out_step(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on || current_level() != kLevelBridge) return false;
    if (msa::read32(kKeptSecond) == 0u && msa::read32(kKeptWanted) == 0u) return false;
    msa::guest_return(cpu);
    return true;
}

// The bridge and the air battle end by where the first one is. With it out, they go by the second one: the first one has no picture or say in anything while it is out.
void leaves_by_where_it_is(std::uint32_t) {
    if (!g_on || !msa::first_is_out()) return;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u) return;
    const std::uint32_t from = msa::read32(second + kBody), to = msa::read32(kPlayer + kBody);
    msa::write32(to + kBodyX, msa::read32(from + kBodyX));
    msa::write32(to + kBodyY, msa::read32(from + kBodyY));
}

// The game's camera goes to the middle of the points it follows, which 0x08008624(x, y, flags) keeps as a box, from each soldier's moves or what it rides. Who the view has left out adds nothing.
void camera_point(std::uint32_t) {
    const std::uint32_t actor = msa::read32(kCurrentActor);
    if (msa::left_out_moves(actor)) g_cpu.R[2] = 0u;
    // Nor does either one lying dead, with the other one playing.
    if (!g_on) return;
    if (actor == kPlayer && is_dead(kPlayer) && msa::soldier_playing(1) != 0u) g_cpu.R[2] = 0u;
    if (actor != kPlayer && actor == msa::read32(kKeptSecond) && is_dead(actor) && msa::soldier_playing(0) != 0u) g_cpu.R[2] = 0u;
}

// While both count it goes by the middle of the two, up and down. Left as it is it wants the lowest point and the highest each in a band (0x0800879C), and with them over 80 rows apart it would not move at all.
void camera_up_and_down(std::uint32_t) {
    if (!g_on) return;
    std::uint32_t one = 0u, also = 0u;
    msa::followed_soldiers(&one, &also);
    if (also == 0u) return;
    const int least = static_cast<std::int16_t>(msa::read16(kCameraLeastY)), most = static_cast<std::int16_t>(msa::read16(kCameraMostY));
    if (least > most) return;  // Nobody added a point.
    const std::uint32_t middle = static_cast<std::uint32_t>((least + most) / 2);
    write16(kCameraLeastY, middle);
    write16(kCameraMostY, middle);
}

// In a fight the camera goes to its place, whoever is where. With one near each side the game holds it for both to be seen (0x080086B0), and the fight, which waits for it, did not
// start until they came closer (measured: 307 for 300).
void camera_sideways(std::uint32_t) {
    if (!g_on || msa::read32(kZoneList) != kZonesOfALock) return;
    std::uint32_t one = 0u, also = 0u;
    msa::followed_soldiers(&one, &also);
    if (also == 0u) return;
    const std::uint32_t middle = msa::read16(kCameraMiddleX);
    write16(kCameraLeastX, middle);
    write16(kCameraMostX, middle);
}

// The camera's zone goes by where "the player" is, and not while it is out of the game (0x08008BC0): by the one the view goes with, for this part of the level manager's step.
void zones_looked(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u || (!msa::first_is_out() && msa::read32(kKeptLeftOut) != 1u)) return;
    g_second_now = second;
    g_second_runs = true;
}

// The zone a place is in, as 0x08000E4C says: its box, or 0.
std::uint32_t zone_at(int x, int y) {
    const auto s16 = [](std::uint32_t addr) { return static_cast<int>(static_cast<std::int16_t>(msa::read16(addr))); };
    for (std::uint32_t zone = msa::read32(kZoneList); s16(zone + 4u) != -1 && s16(zone + 6u) != -1; zone += kZoneSize) {
        const int left = s16(zone), top = s16(zone + 2u);
        if (left <= x && x <= left + s16(zone + 4u) && y <= top && y >= top - s16(zone + 6u)) return zone + kZoneBox;
    }
    return 0u;
}

// With both in the view, the camera can go where the zone of either one lets it, in a box of its own: with only the first one's it could not reach the second one.
void zones_seen(std::uint32_t) {
    g_second_runs = false;
    // A lock of the camera has a single zone, as wide as the GBA's picture, and this one is 40 wider to each side: whoever stands there is in the fight too. With the zone from before
    // for one of them, the camera could stop short of the lock's place, which waits for it to start (measured with two players, 303 for 300, for good).
    if (msa::read32(kZoneList) == kZonesOfALock) return msa::write32(kCameraZone, kZonesOfALock + kZoneBox);
    if (!g_on) return;
    std::uint32_t one = 0u, also = 0u;
    msa::followed_soldiers(&one, &also);
    if (also == 0u) return;
    const auto s16 = [](std::uint32_t addr) { return static_cast<int>(static_cast<std::int16_t>(msa::read16(addr))); };
    const std::uint32_t kept = msa::read32(kCameraZone);
    std::uint32_t a = zone_at(body_x(one), body_y(one)), b = zone_at(body_x(also), body_y(also));
    if (a == 0u) a = kept;
    if (b == 0u) b = kept;
    if (a == 0u || b == 0u || a == b) {
        if (a != 0u || b != 0u) msa::write32(kCameraZone, a != 0u ? a : b);
        return;
    }
    const int left = std::min(s16(a), s16(b)), right = std::max(s16(a) + s16(a + 4u), s16(b) + s16(b + 4u));
    const int top = std::max(s16(a + 2u), s16(b + 2u)), bottom = std::min(s16(a + 2u) - s16(a + 6u), s16(b + 2u) - s16(b + 6u));
    write16(kKeptZone, static_cast<std::uint32_t>(left));
    write16(kKeptZone + 2u, static_cast<std::uint32_t>(top));
    write16(kKeptZone + 4u, static_cast<std::uint32_t>(right - left));
    write16(kKeptZone + 6u, static_cast<std::uint32_t>(top - bottom));
    msa::write32(kCameraZone, kKeptZone);
}

// ----- Its HUD, the first one's as it is, as far from the right edge as that one is from the left. See CLAUDE.md, "Two players".
constexpr int kCell = 8, kHudColumns = 18, kHudRows = 3, kHudWidth = kHudColumns * kCell, kHudHeight = kHudRows * kCell, kPanelColumn = 3;
constexpr int kCanvasWidth = 320;
constexpr int kEmptyLastColumn = 1;  // The panel's right border leaves its tile's last column empty: as far from the edge counts the pixels drawn, measured against the first one's at the left.
constexpr std::uint32_t kHudTiles = 0x0600C000u, kBackgroundPalettes = 0x03001EA8u, kTileBytes = 32u, kColors = 32u, kHudMap = 0x0200B3B0u;
constexpr std::uint32_t kPanelPalette = 14u, kBarPaletteOnFoot = 12u, kTextPalette = 15u;
constexpr std::uint32_t kPanelCorner = 0x0200B3B6u, kPanelCornerTile = 0x064u;
constexpr std::uint32_t kPictures[] = {0x0808B870u, 0x0808BA70u}, kPictureColors[] = {0x08085A70u, 0x08085A90u};
constexpr std::uint32_t kDigits = 0x30u, kHudDigits = 0x0808B070u, kInfinity = 0x49u, kBlank = 0x80u;
constexpr std::uint32_t kBarTiles = 0x083CF930u, kBarStart = 0x50u, kBarEnd = 0x5Au;
constexpr std::uint32_t kCornerTop = 0x64u, kBorderLeft = 0x62u, kCornerBottomLeft = 0x66u, kBorderRight = 0x63u, kCornerBottomRight = 0x67u, kBottom = 0x61u, kPanelEmpty = 0x60u;
constexpr std::uint32_t kArms = 0x6Cu, kLabelFont = 0x08085C70u + 0x5800u, kLifeWord = 0x68u, kLivesTiles = 0x3Au;
constexpr std::uint32_t kLetters = 0x08086070u;

std::uint16_t g_hud[kHudHeight][kHudWidth];
thread_local std::uint16_t g_hud_row[kHudWidth];  // Per thread, as the host draws a picture with a few, each with rows of its own.
bool g_hud_on = false, g_hud_second_in = false;
int g_hud_left = 7, g_hud_down = 7, g_hud_panel_down = 4;
unsigned g_hud_seen = ~0u;
std::uint16_t g_levels[3][32];
bool g_faded = false;
int g_frames = 0;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

void draw_words(int row, int column, const std::uint32_t words[8], std::uint32_t colors) {
    for (int y = 0; y < kCell; ++y) {
        for (int x = 0; x < kCell; ++x) {
            const std::uint32_t index = words[y] >> (x * 4) & 15u;
            g_hud[row * kCell + y][column * kCell + x] = index != 0u ? static_cast<std::uint16_t>(0x8000u | (msa::read16(colors + index * 2u) & 0x7FFFu)) : 0u;
        }
    }
}

void draw_from(int row, int column, std::uint32_t source, std::uint32_t colors) {
    std::uint32_t words[8];
    for (std::uint32_t y = 0u; y < 8u; ++y) words[y] = msa::read32(source + y * 4u);
    draw_words(row, column, words, colors);
}

std::uint32_t tile_at(std::uint32_t tile) {
    return kHudTiles + tile * kTileBytes;
}

std::uint32_t palette_at(std::uint32_t palette) {
    return kBackgroundPalettes + palette * kColors;
}

void panel_tile(int row, int column, std::uint32_t tile) {
    draw_from(row, column, tile_at(tile), palette_at(kPanelPalette));
}

// A number at the right of its cells, as 0x08028F34 writes them.
void number(int row, int first, int cells, int value) {
    for (int column = first + cells - 1; column >= first; --column) {
        const bool blank = value == 0 && column != first + cells - 1;
        panel_tile(row, column, blank ? kBlank : kDigits + static_cast<std::uint32_t>(value % 10));
        value /= 10;
    }
}

// As arcade.cpp's digits on the row of LIFE, with the panel's edge over them.
void digit_on_edge(int column, int digit) {
    std::uint32_t words[8];
    words[0] = msa::read32(tile_at(kLivesTiles));
    for (std::uint32_t y = 1u; y < 8u; ++y) words[y] = msa::read32(kHudDigits + static_cast<std::uint32_t>(digit) * kTileBytes + (y - 1u) * 4u);
    draw_words(0, column, words, palette_at(kPanelPalette));
}

void clear_hud() {
    for (auto& row : g_hud) {
        for (auto& pixel : row) pixel = 0u;
    }
}

// Cell by cell as 0x080297A8 writes the first one's, from the maps at 0x080856CD and 0x0808569D, with what is this one's in its own place.
void build_hud(std::uint32_t second) {
    clear_hud();
    const std::uint32_t data = msa::read32(second + kData);
    const std::uint32_t soldier = msa::read8(data + kDataCharacter) != 0u ? 1u : 0u;
    for (int row = 0; row < kHudRows; ++row) {
        for (int column = 0; column < kPanelColumn; ++column) draw_from(row, column, kPictures[soldier] + static_cast<std::uint32_t>(row * kPanelColumn + column) * kTileBytes, kPictureColors[soldier]);
    }
    // The first row: its lives or LIFE, ARMS and its bomb's word.
    panel_tile(0, 3, kCornerTop);
    panel_tile(0, 4, kPanelEmpty);
    if (msa::feature_on("arcade_life")) {
        digit_on_edge(5, 2);
        for (std::uint32_t i = 1u; i < 4u; ++i) panel_tile(0, 5 + static_cast<int>(i), kLivesTiles + i);
        digit_on_edge(9, g_hud_lives < 0 ? 0 : g_hud_lives > 9 ? 9 : g_hud_lives);
    } else {
        for (std::uint32_t i = 0u; i < 3u; ++i) panel_tile(0, 5 + static_cast<int>(i), kLifeWord + i);
        panel_tile(0, 8, kPanelEmpty);
        panel_tile(0, 9, kPanelEmpty);
    }
    panel_tile(0, 10, kPanelEmpty);
    for (std::uint32_t i = 0u; i < 3u; ++i) panel_tile(0, 11 + static_cast<int>(i), kArms + i);
    for (std::uint32_t i = 0u; i < 4u; ++i) draw_from(0, 14 + static_cast<int>(i), kLabelFont + g_hud_label * 0x80u + i * kTileBytes, palette_at(kPanelPalette));
    // The second: its bar, its ammo and its bombs.
    panel_tile(1, 3, kBorderLeft);
    panel_tile(1, 4, kBarStart);
    const std::uint32_t bar_colors = palette_at(g_hud_riding ? kPanelPalette : kBarPaletteOnFoot);
    int left = g_hud_bar;
    for (int column = 5; column <= 9; ++column) {
        const int part = left > 8 ? 8 : left;
        left -= part;
        draw_from(1, column, tile_at(msa::read32(kBarTiles + static_cast<std::uint32_t>(part) * 4u) & 0x3FFu), bar_colors);
    }
    panel_tile(1, 10, kBarEnd);
    if (g_hud_ammo < 0) {
        for (std::uint32_t i = 0u; i < 3u; ++i) panel_tile(1, 11 + static_cast<int>(i), kInfinity + i);
    } else {
        number(1, 11, 3, g_hud_ammo > 999 ? 999 : g_hud_ammo);
    }
    panel_tile(1, 14, kBlank);
    number(1, 15, 2, g_hud_bombs > 99 ? 99 : g_hud_bombs);
    panel_tile(1, 17, kBorderRight);
    // The third: the frame.
    panel_tile(2, 3, kCornerBottomLeft);
    for (int column = 4; column < 17; ++column) panel_tile(2, column, kBottom);
    panel_tile(2, 17, kCornerBottomRight);
}

// ----- Who is not in the game has its sign in its place, on the left for the first one and on the right for the second one, as the arcade has it: it stays out of the way.
constexpr int kSignLetters = 11, kLetterWidth = 8, kSignWidth = kSignLetters * kLetterWidth, kSignHeight = 16;
constexpr int kFirstSign = 0, kSecondSign = 1;
std::uint16_t g_sign[2][kSignHeight][kSignWidth];
bool g_sign_on[2] = {false, false};

// In the tall letters of the player's sheet, or in the HUD's own with no sheet. The second one's is against the right edge.
void write_sign(int who, const char* text) {
    g_sign_on[who] = true;
    const int length = static_cast<int>(std::strlen(text));
    const int left = who == kSecondSign ? (kSignLetters - length) * kLetterWidth : 0;
    for (int i = 0; i < length; ++i) {
        if (text[i] == ' ') continue;
        const std::uint16_t* tall = msa::tall_letter(text[i]);
        for (int y = 0; y < kSignHeight; ++y) {
            for (int x = 0; x < kLetterWidth; ++x) {
                std::uint16_t pixel = tall != nullptr ? tall[y * kLetterWidth + x] : static_cast<std::uint16_t>(0u);
                if (tall == nullptr && y >= 4 && y < 12) {
                    const std::uint32_t index = msa::read32(kLetters + static_cast<std::uint32_t>(text[i] - 0x20) * kTileBytes + static_cast<std::uint32_t>(y - 4) * 4u) >> (x * 4) & 15u;
                    if (index != 0u) pixel = static_cast<std::uint16_t>(0x8000u | (msa::read16(palette_at(kTextPalette) + index * 2u) & 0x7FFFu));
                }
                g_sign[who][y][left + i * kLetterWidth + x] = pixel;
            }
        }
    }
}

// Its Start taken while the game waits: it says so where PRESS START was, until it comes in.
void please_wait(int who) {
    for (auto& row : g_sign[who]) {
        for (auto& pixel : row) pixel = 0u;
    }
    g_sign_on[who] = false;
    if (!msa::continue_on_screen()) write_sign(who, "PLEASE WAIT");
}

// Its countdown, from 9 to 0, 1.7 seconds each, for as long as what it left stays there. Then PRESS START, or nothing to press it for.
void build_sign(int who, int count, bool ran_out) {
    g_sign_on[who] = false;
    for (auto& row : g_sign[who]) {
        for (auto& pixel : row) pixel = 0u;
    }
    if (msa::continue_on_screen()) return;  // The whole screen's says it all.
    if (ran_out && !msa::any_continue()) {
        write_sign(who, "GAME OVER");
    } else if (count > 0) {
        char text[kSignLetters + 2];
        std::snprintf(text, sizeof(text), "CONTINUE? %d", (count - 1) / kStepsOfANumber);
        write_sign(who, text);
    } else if (g_frames / 32 % 2 == 0) {
        write_sign(who, "PRESS START");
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
    if (!g_hud_on) return g_next_painter ? g_next_painter(index, y, span) : 0;
    if (index > 1) return g_next_painter ? g_next_painter(index - 2, y, span) : 0;
    const int row = y + gba::g_ws_native_view_top;
    // The signs. The second one's HUD takes its place when it is in, and the first one's is the game's, which the view leaves out while it is out.
    const int who = index == 1 ? kFirstSign : kSecondSign;
    // The arcade's HUD of score.cpp takes the place of this one.
    if (index == 0 && g_hud_second_in && msa::game_hud_hidden()) return 1;
    if (index == 1 || !g_hud_second_in) {
        const int from = row - g_hud_down;
        if (!g_sign_on[who] || from < 0 || from >= kSignHeight) return 1;
        span->pixels = g_sign[who][from];
        span->x = (who == kFirstSign ? g_hud_left : kCanvasWidth - g_hud_left - kSignWidth) - gba::g_ws_native_view_left;
        span->width = kSignWidth;
        span->key = 0;
        span->levels = g_faded ? g_levels : nullptr;
        return 1;
    }
    // The panel a little lower than the picture, as the first one's.
    for (int x = 0; x < kHudWidth; ++x) {
        const int from = row - g_hud_down - (x >= kPanelColumn * kCell ? g_hud_panel_down : 0);
        g_hud_row[x] = from >= 0 && from < kHudHeight ? g_hud[from][x] : static_cast<std::uint16_t>(0u);
    }
    span->pixels = g_hud_row;
    span->x = kCanvasWidth - g_hud_left - kHudWidth + kEmptyLastColumn - gba::g_ws_native_view_left;
    span->width = kHudWidth;
    span->key = 0;
    span->levels = g_faded ? g_levels : nullptr;
    return 1;
}

void install() {
    msa::before(kCameraPoint, camera_point);
    msa::before(kCameraUpAndDown, camera_up_and_down);
    msa::before(kCameraSideways, camera_sideways);
    msa::before(kZones, zones_looked);
    msa::before(kAfterZones, zones_seen);
    msa::before(kActorLoop, actor_runs);
    msa::before(kUpdateButtons, buttons_update);
    msa::before(kActorReset, actor_reset);
    msa::before(kDamage, damage_coming);
    msa::before(kControlsOff, for_both);
    msa::before(kControlsOn, for_both);
    msa::before(kAfterItemLooks, item_looked);
    msa::before(kPlayerAnew, first_starts_anew);
    msa::before(kWayIn, second_way_in);
    msa::before(kWayInAfterFrames, way_in_has_frames);
    msa::before(kWayPlaced, way_placed);
    msa::before(kDraws, actor_draws);
    msa::before(kActorMade, actor_made);
    msa::before(kLoadGunNow, gun_loaded);
    msa::before(kWeaponAsks, weapon_asks);
    msa::before(kVehicleAsks, vehicle_asks);
    msa::before(kBulletsLoad, bullets_load);
    msa::before(0x0801C628u, vehicle_is_for);
    msa::before(kBridgeLeaves, leaves_by_where_it_is);
    msa::before(kAirBattleLeaves, leaves_by_where_it_is);
    msa::replace("two_players_by_index", 0x08006FB4u, player_by_index);
    msa::replace("two_players_there", kPlayersThere, players_there);
    msa::replace("two_players_nearer", kChooseNearer, choose_nearer);
    msa::replace("two_players_is_one", 0x08006FECu, is_a_player);
    msa::replace("two_players_asks_if_rides", kAsksIfRides, asks_if_rides);
    msa::replace("two_players_way_out", kWayOutStep, way_out_step);
    msa::before(0x08003B64u, palettes_sent);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    ++g_frames;
    const std::uint32_t second = msa::read32(kKeptSecond);
    // Once in, its Start also pauses, from when the one that made it join is let go.
    // Left out of the view, its Start brings it down, and does not pause.
    if (second == 0u || msa::read32(kKeptLeftOut) == 2u) g_host_two_players = 1;
    else if ((~g_host_keyinput2 & kStart) == 0u) g_host_two_players = 2;
    if (second != 0u) write16(second + kTile, second_tile());
    // The logic stands still under the whole screen's continue, so its Start is looked at from here.
    // So it does while nobody plays until one of the two has chosen its soldier.
    if (msa::continue_on_screen() || msa::pick_still()) {
        const std::uint32_t held = (~g_host_keyinput2 & 0x3FFu) | msa::read32(kKeptTestKeys);
        const std::uint32_t fresh = held & ~msa::read32(kKeptKeys);
        msa::write32(kKeptKeys, held);
        if (msa::pick_on(1)) {
            msa::pick_buttons(1, fresh);
        } else if (msa::continue_on_screen()) {
            if ((fresh & kStart) != 0u && msa::read32(kKeptWanted) == 0u && msa::second_takes_big_continue()) {
                // Already paid for, and the same as any Start from here on.
                if (msa::pick_starts(1, msa::kPickOnTheGun)) msa::picks_hold(true);
                else second_comes(true);
            } else if ((fresh & kJump) != 0u && msa::read32(kKeptWasIn) != 0u) {
                msa::continue_skips();
            }
        } else if ((fresh & kStart) != 0u && msa::read32(kKeptWanted) == 0u) {
            second_starts();
        }
    }
    if (g_hud_seen != msa::settings_version()) {
        g_hud_seen = msa::settings_version();
        g_hud_left = setting_number("hud.left", 7);
        g_hud_down = setting_number("hud.down", 7);
        g_hud_panel_down = setting_number("hud.panel_down", 4);
    }
    g_hud_on = (msa::read16(kPanelCorner) & 0x3FFu) == kPanelCornerTile && (gbarecomp::active_bus()->io().read16(0u) & 0x100u) != 0u;
    if (!g_hud_on) return;
    g_hud_second_in = second != 0u;
    // Only while the level plays: not over the mission's end. And between lives, on its way back, there is nothing to press.
    const bool playing = msa::read32(kLevelManager + kState) == kManagerPlays;
    if (second != 0u) build_hud(second);
    else if (msa::pick_on(1)) g_sign_on[kSecondSign] = false;
    else if (msa::read32(kKeptWanted) != 0u && msa::game_waits()) please_wait(kSecondSign);
    else if (!playing || msa::read32(kKeptWanted) != 0u) g_sign_on[kSecondSign] = false;
    else build_sign(kSecondSign, static_cast<int>(msa::read32(kKeptCount)), msa::read32(kKeptWasIn) != 0u);
    if (msa::pick_on(0)) g_sign_on[kFirstSign] = false;
    else if (msa::first_is_out() && msa::first_waits()) please_wait(kFirstSign);
    else if (playing && msa::first_is_out()) build_sign(kFirstSign, msa::first_gone() ? 0 : msa::first_countdown(), !msa::first_gone());
    else g_sign_on[kFirstSign] = false;
}

void changed(bool on) {
    g_on = on;
    gba::g_rom_read32_override = on ? literal_read : nullptr;
    g_second_runs = false;
    if (!on) {
        g_host_two_players = 0;
        g_hud_on = false;
    }
}

}  // namespace

std::uint32_t msa::second_soldier() {
    return g_on ? msa::read32(kKeptSecond) : 0u;
}

std::uint32_t msa::second_vehicle() {
    return msa::read16(kKeptVehicle);
}

bool msa::hud_cells(int who, int row, int column, int count, std::uint16_t* pixels) {
    if (row < 0 || row >= kHudRows || column < 0 || column + count > kHudColumns) return false;
    if (who == 1) {
        if (!g_on || !g_hud_second_in) return false;
        for (int y = 0; y < kCell; ++y) {
            for (int x = 0; x < count * kCell; ++x) pixels[y * count * kCell + x] = g_hud[row * kCell + y][column * kCell + x];
        }
        return true;
    }
    // The first one's, from the map the game keeps for the HUD's layer (0x0200B3B0, 64 bytes a row), its tiles in video memory and its palettes.
    for (int cell = 0; cell < count; ++cell) {
        const std::uint32_t entry = msa::read16(kHudMap + static_cast<std::uint32_t>(row) * 64u + static_cast<std::uint32_t>(column + cell) * 2u);
        const std::uint32_t tile = tile_at(entry & 0x3FFu), colors = palette_at(entry >> 12);
        for (int y = 0; y < kCell; ++y) {
            const std::uint32_t words = msa::read32(tile + static_cast<std::uint32_t>(y) * 4u);
            for (int x = 0; x < kCell; ++x) {
                const std::uint32_t index = words >> (x * 4) & 15u;
                pixels[y * count * kCell + cell * kCell + x] = index != 0u ? static_cast<std::uint16_t>(0x8000u | (msa::read16(colors + index * 2u) & 0x7FFFu)) : 0u;
            }
        }
    }
    return true;
}

bool msa::second_hud(HudShown* shown) {
    if (!g_on || !g_hud_second_in || msa::read32(kKeptSecond) == 0u) return false;
    shown->ammo = g_hud_ammo;
    shown->bombs = g_hud_bombs;
    shown->bar = g_hud_bar;
    shown->word = g_hud_label;
    shown->riding = g_hud_riding;
    shown->lives = g_hud_lives;
    return true;
}

bool msa::is_seconds(std::uint32_t actor) {
    if (!g_on) return false;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second != 0u && actor == second) return true;
    const int number = msa::actor_number(actor);
    if (number < 0) return false;
    const int rider = rider_of(actor);
    if (rider != 0) return rider == 2;
    return msa::read8(kKeptOwners + static_cast<std::uint32_t>(number)) != 0u;
}

bool msa::second_is_the_player() {
    return g_on && g_second_runs;
}

void msa::as_the_second(std::uint32_t function, std::uint32_t r0, std::uint32_t r1, std::uint32_t r2) {
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (!g_on || second == 0u) return;
    g_second_now = second;
    g_second_runs = true;
    guest_call(function, r0, r1, r2);
    g_second_runs = false;
}

// It has chosen its soldier, which is the one that the first one is not.
void msa::second_picked(int how) {
    msa::first_goes_on_choosing();
    second_comes(how == kPickOnTheGun);
}

bool msa::second_in_game() {
    return g_on && (msa::read32(kKeptWanted) != 0u || msa::read32(kKeptSecond) != 0u);
}

void msa::second_joins() {
    if (g_on && !msa::second_in_game()) second_starts();
}

bool msa::second_plays() {
    if (!g_on || msa::read32(kKeptWanted) == 0u || (msa::read16(kLevelFlags) & kVehicleParts) != 0u) return false;
    const std::uint32_t second = msa::read32(kKeptSecond);
    return second == 0u || !is_dead(second) || static_cast<int>(msa::read32(kKeptLives)) > 0;
}

bool msa::second_dies_for_good() {
    const std::uint32_t second = msa::second_soldier();
    return second != 0u && is_dead(second) && !msa::second_plays() && (msa::read16(kLevelFlags) & kVehicleParts) == 0u;
}

bool msa::second_holds_start() {
    return g_on && msa::read32(kKeptSecond) != 0u && (((~g_host_keyinput2 & 0x3FFu) | msa::read32(kKeptTestKeys)) & kStart) != 0u;
}

// At a new mission: what it carries and its lives anew. One that ran out and took no continue is out of the game, and only its Start brings it in.
void msa::second_starts_anew() {
    if (!g_on) return;
    msa::write32(kKeptHasWeapons, 0u);
    write8(kKeptCarries, 0u);
    if (msa::read32(kKeptWasIn) != 0u && msa::read32(kKeptWanted) == 0u) second_expires();
    msa::write32(kKeptWasIn, 0u);
    msa::write32(kKeptCount, 0u);
    msa::write32(kKeptGun, 0u);
    msa::write32(kKeptLanding, 0u);
    msa::write32(kKeptComes, kComesBesideFirst);
    if (msa::read32(kKeptWanted) != 0u) msa::write32(kKeptLives, static_cast<std::uint32_t>(setting_number("arcade.lives", 3) - 1));
}

void msa::followed_soldiers(std::uint32_t* soldier, std::uint32_t* also) {
    *soldier = kPlayer;
    *also = 0u;
    if (!g_on) return;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u) {
        if (msa::first_is_out()) *soldier = 0u;
        return;
    }
    const std::uint32_t left_out = msa::read32(kKeptLeftOut);
    if (left_out == 2u) return;
    const bool second_counts = !is_dead(second) && !msa::second_entering();
    if (msa::first_is_out() || left_out == 1u || is_dead(kPlayer) || msa::first_entering()) {
        if (second_counts) *soldier = second;
        return;
    }
    if (second_counts) *also = second;
}

int msa::left_out_soldier() {
    return g_on ? static_cast<int>(msa::read32(kKeptLeftOut)) : 0;
}

bool msa::left_out_moves(std::uint32_t actor) {
    if (!g_on) return false;
    const std::uint32_t left_out = msa::read32(kKeptLeftOut);
    if (left_out == 0u) return false;
    const std::uint32_t soldier = left_out == 1u ? kPlayer : msa::read32(kKeptSecond);
    const std::uint32_t ridden = msa::read16(left_out == 1u ? kPlayerVehicle : kKeptVehicle);
    return actor == soldier || (ridden != 0u && (actor & 0xFFFFu) == ridden);
}

int msa::soldier_ground(int who) {
    const std::uint32_t soldier = who == 0 ? kPlayer : msa::read32(kKeptSecond);
    if ((msa::read32(kKeptGroundKnown) & (1u << who)) != 0u) return static_cast<int>(msa::read32(kKeptGroundY + static_cast<std::uint32_t>(who) * 4u));
    return soldier != 0u ? body_y(soldier) : 0;
}

bool msa::first_asks_to_come_down() {
    if (!g_on || msa::read32(kKeptLeftOut) != 1u || msa::read32(kKeptLeftFalling) != 0u || msa::read16(kPlayerVehicle) != 0u) return false;
    comes_down(1u, msa::read32(kKeptSecond));
    return true;
}

std::uint32_t msa::soldier_playing(int who) {
    if (who == 0) return msa::first_is_out() || is_dead(kPlayer) || msa::first_entering() ? 0u : kPlayer;
    const std::uint32_t second = msa::second_soldier();
    return second == 0u || is_dead(second) || msa::second_entering() ? 0u : second;
}

std::uint32_t msa::soldier_vehicle(int who) {
    const std::uint32_t ridden = msa::read16(who == 0 ? kPlayerVehicle : kKeptVehicle);
    return ridden != 0u ? 0x02000000u | ridden : 0u;
}

MSA_LIVE_FEATURE(two_players, "two_players", nullptr, install, frame, changed);
