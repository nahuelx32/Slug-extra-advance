// Points and prisoners, as the arcade has them, for each player: points for each hit on an enemy, a figure under the HUD for each prisoner freed, lost on dying, and at the
// mission's end a count of them, by name, with their points and the bonus. The game's own goes on as it was: which prisoners it keeps as saved, for Base Camp, is not touched.
// See CLAUDE.md, "Score and prisoners", and ROADMAP.md, item 17. Needs view, as it draws on the canvas, and the sheet of letters for its numbers.
#include "mods.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "gba_bus.h"
#include "gba_io.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"

extern unsigned g_host_keyinput2;

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u, kState = 8u, kType = 4u, kData = 0xCCu, kDead = 0xBCu, kIsDead = 0x80u, kIsSafe = 0x40u, kLife = 0xA8u, kTougher = 0xB7u;
constexpr std::uint32_t kFirstRides = 0x03004730u;
constexpr std::uint32_t kLevelManager = 0x02000100u, kFreeState = 0x080040A9u, kManagerTimer = 4u;
constexpr std::uint32_t kEndLettersStep = 0x08009500u;  // The level manager's state 0x08009501: MISSION COMPLETE for 160 steps, then the fade out.
constexpr std::uint32_t kMissionCleared = 0x08009404u;  // Once, when the mission is won (bit 0 of 0x0300228D), on to MISSION COMPLETE.
// What a boss calls as it dies, 2 frames after the hit that kills it (measured in Mission 1): it takes the controls and walks the soldiers out of what they
// ride (0x080097E4, 0x08012780), and the mission is won. 0x08009A50 is the same for some levels' own steps. MISSION COMPLETE comes seconds later, on foot.
constexpr std::uint32_t kBossEnds = 0x08009884u, kLevelEnds = 0x08009A50u, kLevelLoads = 0x08009090u;
constexpr std::uint32_t kMakeHit = 0x0805D948u, kDamage = 0x0805DB08u, kNewMission = 0x080125B8u, kMakeActor = 0x080041E0u, kActorReset = 0x080040C0u;
constexpr std::uint32_t kFreeList = 0x02004890u;
// A hit's record: its class, 2 for a knife, but the player's own knife has records of classes 2, 3 and 6 by the attack and the card on (0x08017230, as
// soldier_deaths.cpp goes by), so those are the knife's by where they are: 0x0807F1B0 to 0x0807F2D0, 0x18 bytes each.
constexpr std::uint32_t kRecordClass = 8u, kKnife = 2u, kKnifeFirst = 0x0807F1B0u, kKnifeLast = 0x0807F2D0u;
constexpr std::uint32_t kPlayersRecords = 0x0807F000u, kPlayersRecordsEnd = 0x08082000u;
// What an item gives as it is taken, 0x080592CC(player, kind), from 0x080594A0 with the item in r4: of the table at 0x083E0B1C, the kinds 24 to 28 are
// the food, the only ones with life to give (+0xC), which under the arcade's rules is worth nothing: banana, turkey, canned food, bread and fish, by the cards they
// give, with the arcade's points for each, from the player's notes. And 29 to 32 the stones of the arcade, which do nothing in the game and were not found in its levels.
constexpr std::uint32_t kItemGiven = 0x080592CCu, kFoodFirst = 24u, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au;
constexpr std::uint32_t kPointsFood[] = {100u, 1000u, 1000u, 200u, 500u, 100u, 100u, 100u, 100u};
// A gold coin's points double for each one taken soon after another, up to the 6,400 of the arcade's last one: the game has that very row, 10 to 6400, at 0x083E1414, and uses it nowhere. How
// soon is this port's choice, as it has no time with it. Each player's row is kept as the step of the last one and how many.
constexpr std::uint32_t kCoins = 0x0200FBD8u, kFirstCoin = 10u, kMostCoin = 6400u, kMostDoubled = 10u, kCoinSoon = 60u;
constexpr const char kCoinSound[] = "coin";
constexpr int kBatUnder = 24;  // A number is thrown up from the feet of what gives it, and a bat has none.
// What an item did, right after its function came back: 0x080592F4, with what it said in r0, 0 for nothing, r4 its line of the table, r5 whose it is, and the item where the function kept
// the caller's r4. The game was to give the arcade's 1,000 there, for a weapon or bombs with no room for more and for what is for a vehicle to who has none, and its function for it
// is empty. Ammo with the pistol gives none, by the table at 0x083E1440, and says it did.
constexpr std::uint32_t kGaveNothing = 0x080592F4u, kItemTable = 0x083E0B1Cu, kItemLine = 16u, kLastUseful = 23u, kAmmo = 20u, kWeapon = 0x5Du, kPointsUseless = 1000u;
constexpr const char kFoodSound[] = "food";  // Each one cuts the one before. These are the names of [events] in sounds.ini.
// Canned food and bread left on the floor for 120 steps go bad (0x08059A09, then 0x08059A75): the can spills, kind 135, and the bread grows a mushroom, 136.
// They take 8 and 5 of life in the game, and its table has 10 for both where it has the arcade's points.
constexpr std::uint32_t kSpoiledFirst = 135u, kSpoiledLast = 136u, kPointsSpoiled = 10u;
constexpr std::uint32_t kThanks = 0x0804FBF4u, kThankedWho = 0x2Du;
constexpr std::uint32_t kRumiFirst = 0x60u, kRumiLast = 0x61u;
constexpr std::uint32_t kPrisonerCodeFirst = 0x0804F000u, kPrisonerCodeEnd = 0x08052100u, kPrisonerNumber = 0xEu, kNumbers = 100u;
// The two who are not counted with the prisoners, though each has their icon in the corner, and give a bonus of their own as the mission ends. Both are lost as those are, by dying. Rumi, once: a soldier touches her with something still on her back, 0x08051F5C(her,
// who), where the game counts them too, at 0x03004844, and shows it nowhere. And Hyakutaro, a prisoner whose gift is -1, as he goes with who freed him, 0x08050F94(him, soldier).
constexpr std::uint32_t kRumiMet = 0x08051F5Cu, kRumiIsLight = 0x17u, kRumiCarries = 0xCu, kHyakutaroJoins = 0x08050F94u, kPrisonerGift = 6u, kGiftJoins = 0xFFFFu;
// A soldier's step standing, with the soldier in r0. Once the mission is won (bit 0 of 0x0300228D) it goes to the salute if bit 0x20 of data + 0x4A asks for it.
constexpr std::uint32_t kStandsStep = 0x080142F4u, kMissionFlags = 0x0300228Du, kIsWon = 1u, kDataGestures = 0x4Au, kSalutes = 0x20u;
constexpr std::uint32_t kBossCodeFirst = 0x08064288u, kBossCodeEnd = 0x08070B00u;
constexpr std::uint32_t kFailedMenu = 0x020047C0u, kFailedMenuState = 0x080058E5u;
constexpr std::uint32_t kStepCounter = 0x03002B00u, kFade = 0x030020B0u;
constexpr std::uint32_t kTexts = 0x083CEC50u, kLanguage = 0x0200CCE0u, kEnglish = 1u, kFirstName = 301u;

// What it keeps, in memory that a saved state brings, all zero in 201 recorded states (0x0200E2B0 up).
constexpr std::uint32_t kKept = 0x0200F000u;
constexpr std::uint32_t kScore = kKept, kContinues = kKept + 8u, kCount = kKept + 0x10u, kGenerics = kKept + 0x18u, kWasDead = kKept + 0x1Cu;
constexpr std::uint32_t kList = kKept + 0x20u, kListLength = 64u;  // u16 each: a number of the game's 100, or 0x100 + one of the generic names.
constexpr std::uint32_t kCounted = kKept + 0x120u;                  // A byte for each actor: a prisoner freed and counted, or an enemy beaten and counted.
constexpr std::uint32_t kIsFreed = 1u, kIsBeaten = 2u;
constexpr std::uint32_t kNamed = kKept + 0x220u;                    // A bit for each of the 100 counted in this mission.
// The tally: phase, steps in it, counted so far of each, the prisoners' bonus of each, the vehicle's bonus of each, which bonuses are given (kGiven...), and
// for each one what it rode when the mission was won (kTallyRode), as a ride word: 0 for nothing, or the vehicle's icon << 8 and its life bar << 16. What
// each one rode as the boss ended (kBossRide), kept until the next level loads.
constexpr std::uint32_t kTally = kKept + 0x240u, kTallySize = 0x38u, kTallyGiven = kTally + 0x20u, kTallyRode = kTally + 0x24u, kBossRide = kTally + 0x2Cu;
constexpr std::uint32_t kGivenVehicle = 1u, kGivenPrisoners = 2u, kGivenSpecials = 4u;
// The run, for the final result (records in interface.cpp): the prisoners of each one in the missions won, and whether the last mission was won, which
// Base Camp asks: who goes back to it from a mission not won, by the pause or Mission Failed, starts again from 0.
constexpr std::uint32_t kRunPrisoners = kKept + 0x280u, kRunWon = kKept + 0x288u;
// The credits each one used in the run, which kContinues counts only up to 9, for the points.
constexpr std::uint32_t kRunCredits = kKept + 0x290u;
// Those met in the mission by each one, a byte for each of msa::Special, and who killed the boss, 1 or 2.
constexpr std::uint32_t kSpecials = kKept + 0x298u, kKiller = kKept + 0x2A0u, kMostSpecials = 99u;
// The scene's actor, whose state says which screen it is: Base Camp, and the ending from its first frame in the dark to Base Camp after it.
constexpr std::uint32_t kScene = 0x020047C8u, kSceneCamp = 0x08005159u, kSceneEndingFirst = 0x080059A9u, kSceneEndingLast = 0x08005A79u;
std::uint32_t g_scene_seen = 0u;
constexpr std::uint32_t kGeneric = 0x100u;

constexpr std::uint32_t kPointsHit = 100u, kPointsKnife = 500u, kPointsPrisoner = 10000u, kGreatBonus = 100000u, kGreatCount = 10u, kMostContinuePoints = 9u;
constexpr std::uint32_t kPointsSpecial = 30000u;  // Each, by the wiki that the player goes by.
// For the boss killed from a vehicle, 10,000 for each part of its life bar, 400,000 when full, as in the player's video of the arcade (400,000) and their
// picture of it with two players (320,000 for one of them, that much less).
constexpr std::uint32_t kPointsForAPart = 10000u;
// The vehicle's life bar, as the HUD's controller keeps it for the first one (score's HUD, below), from 0 to 40. Cards on: two bits each from 0x0200CD70,
// the first one of each (0x08007BD8). A tank asks for 4 and 5 for its other looks (0x0801CB24), and 5 goes over 4.
constexpr std::uint32_t kHudOwner = 0x020002B0u, kHudBarAt = 0xCu, kCards = 0x0200CD70u;
constexpr std::uint32_t kPlaneCodeFirst = 0x0801F000u, kWalkerCodeFirst = 0x08020980u, kVehicleCodeEnd = 0x08024000u;
enum : std::uint32_t { kIconTank = 1u, kIconRedTank = 2u, kIconBlackTank = 3u, kIconWalker = 4u, kIconPlane = 5u };
constexpr int kMostIcons = 14;

// The tally's phases.
enum : std::uint32_t { kIdle = 0u, kDimming = 1u, kCounting = 2u, kBonus = 3u, kCheer = 4u, kDone = 5u };
// Its times, in steps of 30 a second, measured in the player's video of the arcade: a prisoner every 0.52 seconds, each with its sound. Half a second after
// the last one the "x10000" goes, and the vehicle's jingle plays. 2.4 seconds later its bonus comes, with GREAT! and its voice, and 3.1 seconds after that
// the prisoners' bonus, with GREAT! and its sound. It holds for 2 seconds more. Fire held counts faster.
// Rumi's and Hyakutaro's bonus goes between those two, as the vehicle's, with its jingle and its voice: 1.5 seconds after the vehicle's, which has said its own by then.
constexpr std::uint32_t kBonusToJingle = 45u;
constexpr std::uint32_t kDimSteps = 12u, kStepsEach = 16u, kStepsEachFast = 2u, kAfterCount = 15u, kJingleToBonus = 72u, kBonusToBonus = 93u, kHoldSteps = 60u;
// Then the window goes and the light comes back, and the soldiers cheer a second later until the fade out, as in the player's clip of 2026-12-23.
constexpr std::uint32_t kCheerAt = 30u, kCheerSteps = kCheerAt + 72u;
constexpr std::uint32_t kGreatBlink = 10u;
constexpr const char* kPrisonerSound = "prisoner counted";
constexpr const char* kVehicleSound = "vehicle counted";
constexpr const char* kVehicleBonusSound = "vehicle bonus";
constexpr const char* kPrisonersBonusSound = "prisoners bonus";

// Rookies of the US army, for those the game gives no name: the tied soldiers who give weapons.
constexpr const char* kRookies[] = {"PVT.SMITH",  "PVT.JOHNSON", "PVT.MILLER", "PVT.DAVIS",  "PVT.WILSON",  "PVT.MOORE",   "PVT.TAYLOR", "PVT.ANDERSON",
                                    "PVT.THOMAS", "PVT.JACKSON", "PVT.WHITE",  "PVT.HARRIS", "PVT.MARTIN",  "PVT.GARCIA",  "PVT.CLARK",  "PVT.LEWIS",
                                    "PVT.WALKER", "PVT.HALL",    "PVT.YOUNG",  "PVT.KING",   "PVT.WRIGHT",  "PVT.HILL",    "PVT.SCOTT",  "PVT.GREEN"};
constexpr std::uint32_t kRookieCount = sizeof(kRookies) / sizeof(kRookies[0]);

constexpr int kWidth = 320, kHeight = 224;
std::uint16_t g_overlay[kHeight][kWidth];
bool g_row_used[kHeight];
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;
constexpr std::uint32_t kPlaneFeels = 0x0804E121u, kBatFeels = 0x080349B1u;  // Boxes around the Eaca-B and the bats that follow a soldier, made of nothing, that only tell them of shots.
bool g_on = false, g_knife = false, g_log = false;  // MSA_SCORE_LOG=1 writes each hit's and each food's points, and what gave them.
std::uint32_t g_record = 0u;
int g_hud_left = 7, g_hud_down = 7, g_hud_panel_down = 4;
unsigned g_settings_seen = ~0u;

std::uint32_t at(std::uint32_t base, int who) { return base + static_cast<std::uint32_t>(who) * 4u; }

void write16(std::uint32_t where, std::uint32_t value) {
    const std::uint32_t word = where & ~3u, shift = (where & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

void write8(std::uint32_t where, std::uint32_t value) {
    const std::uint32_t word = where & ~3u, shift = (where & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void add_points(int who, std::uint32_t points) {
    msa::write32(at(kScore, who), std::min<std::uint32_t>(msa::read32(at(kScore, who)) + points, 99999999u));
}

std::uint32_t soldier(int who) { return who == 0 ? kPlayer : msa::second_soldier(); }

bool is_a_player(std::uint32_t actor) {
    if (actor == kPlayer || (msa::second_soldier() != 0u && actor == msa::second_soldier())) return true;
    const std::uint32_t low = actor & 0xFFFFu;
    return (msa::read16(kFirstRides) != 0u && low == msa::read16(kFirstRides)) || (msa::second_vehicle() != 0u && low == msa::second_vehicle());
}

void forget_prisoners(int who) {
    msa::write32(at(kCount, who), 0u);
    msa::write32(at(kSpecials, who), 0u);
}

// The whole run starts again: score, continues and prisoners.
void run_again() {
    for (int who = 0; who < 2; ++who) {
        msa::write32(at(kScore, who), 0u);
        msa::write32(at(kContinues, who), 0u);
        msa::write32(at(kRunPrisoners, who), 0u);
        msa::write32(at(kRunCredits, who), 0u);
    }
    msa::write32(kRunWon, 0u);
    msa::run_anew();
}

void new_mission() {
    for (int who = 0; who < 2; ++who) forget_prisoners(who);
    for (std::uint32_t at_byte = 0u; at_byte < 16u; at_byte += 4u) msa::write32(kNamed + at_byte, 0u);
    for (std::uint32_t at_byte = 0u; at_byte < kTallySize; at_byte += 4u) msa::write32(kTally + at_byte, 0u);
    msa::write32(kKiller, 0u);
}

// A prisoner freed: its name goes in the list of whoever freed it.
void freed(int who, std::uint32_t name) {
    if (name < kNumbers) {
        const std::uint32_t word = kNamed + name / 32u * 4u, bit = 1u << (name % 32u);
        if ((msa::read32(word) & bit) != 0u) return;
        msa::write32(word, msa::read32(word) | bit);
    }
    const std::uint32_t count = msa::read32(at(kCount, who));
    if (count < kListLength) write16(kList + static_cast<std::uint32_t>(who) * kListLength * 2u + count * 2u, name);
    msa::write32(at(kCount, who), count + 1u);
}

void hit_made(std::uint32_t) {
    const std::uint32_t record = g_record = g_cpu.R[2];
    g_knife = msa::read16(record + kRecordClass) == kKnife || (record >= kKnifeFirst && record <= kKnifeLast) || msa::kick_of_hyakutaro(record);
}

bool card_on(std::uint32_t card) { return msa::card_helps(card, false); }

// What a soldier rides, as a ride word: which vehicle and how much life it has, or 0 on foot, dead or out.
std::uint32_t ride_word(int who) {
    const std::uint32_t soldier_actor = soldier(who);
    if (soldier_actor == 0u || (who == 0 && msa::first_is_out()) || (msa::read8(soldier_actor + kDead) & kIsDead) != 0u) return 0u;
    const std::uint32_t low = who == 0 ? msa::read16(kFirstRides) : msa::second_vehicle();
    if (low == 0u) return 0u;
    const std::uint32_t state = msa::read32((0x02000000u | low) + kState);
    std::uint32_t icon = card_on(5u) ? kIconBlackTank : card_on(4u) ? kIconRedTank : kIconTank;
    if (state >= kWalkerCodeFirst && state < kVehicleCodeEnd) icon = kIconWalker;
    else if (state >= kPlaneCodeFirst && state < kWalkerCodeFirst) icon = kIconPlane;
    int bar = 0;
    if (who == 0) {
        bar = static_cast<std::int16_t>(msa::read16(msa::read32(kHudOwner + kData) + kHudBarAt));
    } else {
        msa::HudShown shown{};
        if (msa::second_hud(&shown)) bar = shown.bar;
    }
    return icon << 8 | static_cast<std::uint32_t>(std::clamp(bar, 0, 40)) << 16;
}

// 0x0805DB08(attacker, target, ?, ?, damage), the damage on the stack at +4.
void damage(std::uint32_t) {
    const bool knife = g_knife;
    const std::uint32_t record = g_record;
    g_knife = false;
    g_record = 0u;
    // The players' records are all in this stretch of the ROM. The rest are the enemies': what they do to each other and to their own things, as the second tank's fire to the
    // floor, is nobody's points.
    if (!g_on || (record != 0u && (record < kPlayersRecords || record >= kPlayersRecordsEnd) && !msa::of_big_weapon(record) && !msa::of_stone(record) && !msa::of_copter(record) && !msa::of_hyakutaro(record) && !msa::of_a_blast(record))) return;
    msa::adjust_hit();
    const std::uint32_t attacker = g_cpu.R[0], target = g_cpu.R[1];
    if (msa::actor_number(target) < 0 || is_a_player(target)) return;
    // What Hyakutaro hits is for the one who freed him.
    const int who = (msa::of_hyakutaro(record) ? msa::hyakutaro_is_seconds(attacker) : msa::is_seconds(attacker)) ? 1 : 0;
    const std::uint32_t state = msa::read32(target + kState);
    // A prisoner counts when it thanks someone (thanked), not when it is shot.
    const std::uint32_t type = msa::read16(target + kType);
    if (((type >= 0x5Cu && type <= 0x5Eu) || (type >= 0xBFu && type <= 0xC1u) || (type >= kRumiFirst && type <= kRumiLast)) && state >= kPrisonerCodeFirst && state < kPrisonerCodeEnd) return;
    if ((msa::read8(target + kDead) & (kIsDead | kIsSafe)) != 0u || msa::read16(g_cpu.R[13] + 4u) == 0u) return;
    // What stops on a shield or a native's guard is no hit: each one counted as a kill, with its coins (seen in the player's mark of 2026-12-16).
    if (msa::shield_stops(attacker, target) || msa::native_guards(target)) return;
    // Nor is one that takes all of it off, as the Bradley's missiles, which only stop what is fired at them.
    if (msa::read8(target + kTougher) >= 100u) return;
    // Nor is the box around the Eaca-B that only tells it that someone fires at it: whatever touched it gave points with the plane unharmed.
    if (state == kPlaneFeels || state == kBatFeels) return;
    // As 0x0805DB08 takes it from the life, less the part the target says at +0xB7, in percent.
    const int hurts = msa::read16(g_cpu.R[13] + 4u), life = static_cast<std::int16_t>(msa::read16(target + kLife));
    // One already beaten that still takes hits before it goes, as the blade of the gray tank for 13 steps, gives nothing more: each shot at it counted as a
    // kill, with its coins (the player's mark of 2026-12-17). Not by the life alone, which is 0 in a common soldier that nobody has hit.
    const std::uint32_t counted = kCounted + static_cast<std::uint32_t>(msa::actor_number(target));
    if (life <= 0 && (msa::read8(counted) & kIsBeaten) != 0u) return;
    const bool kills = life - (hurts - hurts * msa::read8(target + kTougher) / 100) <= 0;
    if (kills) write8(counted, msa::read8(counted) | kIsBeaten);
    if (kills && state >= kBossCodeFirst && state < kBossCodeEnd) msa::write32(kKiller, static_cast<std::uint32_t>(who) + 1u);  // The last one of these is the boss itself.
    if (kills) msa::row_leader_beaten(target, who);
    if (kills && knife && !msa::kick_of_hyakutaro(record)) msa::beaten_with_the_knife();
    // The soldiers alone, on foot, in the water or on a motorbike, and not bats, natives or machines.
    if (kills && ((type >= 0x08u && type <= 0x31u) || (type >= 0x36u && type <= 0x3Au) || (type >= 0x3Du && type <= 0x41u))) msa::soldier_beaten();
    const std::uint32_t points = msa::rush_hit(who, target, record, kills, knife ? kPointsKnife : kPointsHit);
    add_points(who, points);
    // The golden one is to be touched: killed it only counts in Metal Slug 6, by the player's wiki, so with that game's gauge.
    if (kills && msa::rush_on() && msa::is_golden_bat(target)) {
        const std::uint32_t body = msa::read32(target + kBody);
        add_points(who, msa::kGoldenPoints);
        msa::play_sound(kCoinSound, true);
        msa::show_number(msa::kGoldenPoints, false, static_cast<std::int16_t>(msa::read16(body + kBodyX)), static_cast<std::int16_t>(msa::read16(body + kBodyY)) - kBatUnder);
    }
    if (g_log) std::fprintf(stderr, "[score] step %u: %u for %d, record %08X class %u, type %02X state %08X, %d of %d\n", msa::read16(kStepCounter), points, who + 1, record, msa::read16(record + kRecordClass), msa::read16(target + kType), state, hurts, life);
}

// A prisoner, once freed, walks until it touches a soldier: 0x0805054C asks 0x08050C9C, keeps who it was at data+0x2D, and goes to this state, which
// salutes and says "thank you", and then gives that soldier its item (0x0804FE18), whatever it is. Each prisoner counts once, for that soldier.
void thanked(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t prisoner = g_cpu.R[0];
    const int number = msa::actor_number(prisoner);
    if (number < 0 || (msa::read8(kCounted + static_cast<std::uint32_t>(number)) & kIsFreed) != 0u) return;
    write8(kCounted + static_cast<std::uint32_t>(number), kIsFreed);
    const std::uint32_t data = msa::read32(prisoner + kData);
    const int who = msa::second_soldier() != 0u && msa::read8(data + kThankedWho) == 1u ? 1 : 0;
    // Each of the game's 100 has its number there, from 1. One of the player's own (spawns.cpp) has none.
    std::uint32_t name = msa::read16(data + kPrisonerNumber) - 1u;
    if (name >= kNumbers) {
        if (msa::read16(data + kPrisonerGift) == kGiftJoins) return;  // Hyakutaro, who has a bonus of his own.
        name = kGeneric + msa::read32(kGenerics) % kRookieCount;
        msa::write32(kGenerics, msa::read32(kGenerics) + 1u);
    }
    freed(who, name);
}

void meets(int who, msa::Special which) {
    const std::uint32_t at_byte = at(kSpecials, who) + static_cast<std::uint32_t>(which), met = msa::read8(at_byte);
    if (!g_on || met >= kMostSpecials) return;
    write8(at_byte, met + 1u);
    if (g_log) std::fprintf(stderr, "[score] step %u: %d meets %s\n", msa::read16(kStepCounter), who + 1, which == msa::Special::Rumi ? "Rumi" : which == msa::Special::Madoka ? "Madoka" : "Hyakutaro");
}

void rumi_met(std::uint32_t) {
    const std::uint32_t data = msa::read32(g_cpu.R[0] + kData);
    // Shot until nothing is left she only salutes, and there is no bonus.
    if (msa::read8(data + kRumiIsLight) == 0u && msa::read32(data + kRumiCarries) != 0u) meets((g_cpu.R[1] & 0xFFu) == 1u ? 1 : 0, msa::is_madoka(g_cpu.R[0]) ? msa::Special::Madoka : msa::Special::Rumi);
}

void hyakutaro_joins(std::uint32_t) {
    const std::uint32_t data = msa::read32(g_cpu.R[0] + kData);
    meets(msa::second_soldier() != 0u && msa::read8(data + kThankedWho) == 1u ? 1 : 0, msa::Special::Hyakutaro);
}

std::uint32_t specials_of(int who) { return msa::read8(at(kSpecials, who)) + msa::read8(at(kSpecials, who) + 1u) + msa::read8(at(kSpecials, who) + 2u); }

// Of two players only the one who killed the boss salutes, as long as that one is there to do it: the other one stays as they are. The game asks the same of any soldier.
void stands(std::uint32_t) {
    const std::uint32_t killer = msa::read32(kKiller), actor = g_cpu.R[0];
    if (!g_on || killer == 0u || killer > 2u || (msa::read8(kMissionFlags) & kIsWon) == 0u) return;
    const std::uint32_t winner = soldier(static_cast<int>(killer) - 1), gestures = msa::read32(actor + kData) + kDataGestures;
    if (actor == winner || winner == 0u || (msa::read8(winner + kDead) & kIsDead) != 0u || (killer == 1u && msa::first_is_out())) return;
    write8(gestures, msa::read8(gestures) & ~kSalutes);
}

// ----- Points over whoever takes something, as the arcade's. Everything here is measured in the player's video of Metal Slug X, in steps of two pictures of
// its 60 a second: each digit is thrown up in its turn, a step after the one before it, comes down and stays at the height of the head, all in a line,
// and then the number goes up by itself, quicker and quicker, until it goes. It is yellow and red by turns, and as it leaves it is seen less and less.
// Its middle is between the soldier and what it took, and from there it stays where it is in the world. Only a picture, kept here and not in a state.
constexpr int kThrow[] = {13, 18, 23, 28, 33, 38, 43, 48, 51, 54, 55, 55, 54, 51, 48, 43, 39, 36, 35};  // A digit's top, in rows over the item's feet.
constexpr int kThrowSteps = static_cast<int>(sizeof(kThrow) / sizeof(kThrow[0])), kRestUntil = 36;
constexpr const char kLeaving[] = "R-RYR-RY-YR-RY-YR-R-R--R--R---R";  // Each step of the way up: yellow, red or not there.
constexpr int kLeavingSteps = static_cast<int>(sizeof(kLeaving)) - 1, kGlyph = 8, kMostNumbers = 24, kMostDigits = 96, kTimes = 10;  // The times sign goes after the digits.
// In front of the world's sprites and behind the HUD's, as arcade.cpp's signs.
constexpr int kNumbersKey = 256;
constexpr std::uint32_t kSortedToOamBuffer = 0x080028E4u, kBufferToOam = 0x08002B00u, kSpritesBeingBuilt = 0x03000C88u, kSendPalettes = 0x08003B64u;
constexpr std::uint32_t kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;

struct Number {
    int x, y, age;  // Its middle and the item's feet, in the world, and its steps, -1 until the sprites of its first one.
    std::uint32_t points;
    bool times;  // Times that, as x16.
};
struct Digit {
    int left, top;
    const std::uint16_t* pixels;
};
Number g_numbers[kMostNumbers];
int g_number_count = 0;
Digit g_digits_built[kMostDigits], g_digits[kMostDigits];
int g_digits_built_count = 0, g_digit_count = 0;
std::uint32_t g_numbers_step = ~0u;
std::uint16_t g_thin[2][11][kGlyph * kGlyph];  // Yellow and red.
bool g_has_thin = false;
std::uint16_t g_fade_levels[3][32];
bool g_faded = false;

int s16(std::uint32_t where) { return static_cast<std::int16_t>(msa::read16(where)); }

void read_thin_digits() {
    constexpr std::uint16_t kWhite = 0xFFFFu, kBlack = 0x8000u, kInks[2] = {0x83FFu, 0x801Fu};
    msa::ArtPicture digit{};
    for (int i = 0; i < 10; ++i) {
        if (!msa::art_picture("thin", i, &digit) || digit.width != kGlyph || digit.height != kGlyph) return;
        for (int at_pixel = 0; at_pixel < kGlyph * kGlyph; ++at_pixel) {
            const std::uint16_t pixel = digit.pixels[at_pixel];
            for (int ink = 0; ink < 2; ++ink) g_thin[ink][i][at_pixel] = (pixel & 0x8000u) == 0u ? 0u : pixel == kWhite ? kInks[ink] : kBlack;
        }
    }
    // The times sign, as thin as they are, with their shadow under and to the right of it.
    for (int ink = 0; ink < 2; ++ink) {
        std::uint16_t* const sign = g_thin[ink][kTimes];
        std::fill(sign, sign + kGlyph * kGlyph, static_cast<std::uint16_t>(0u));
        for (int pass = 0; pass < 2; ++pass) {
            for (int i = 0; i < 7; ++i) {
                for (const int column : {i, 6 - i}) sign[(i + 1 - pass) * kGlyph + column + 1 - pass] = pass == 0 ? kBlack : kInks[ink];
            }
        }
    }
    g_has_thin = true;
}

void show_points(std::uint32_t points, int x, int y, bool times = false) {
    if (!g_has_thin) return;
    if (g_number_count == kMostNumbers) std::copy(g_numbers + 1, g_numbers + g_number_count--, g_numbers);
    g_numbers[g_number_count++] = {x, y, -1, points, times};
}

std::uint32_t points_of(std::uint32_t kind) {
    if (kind >= kSpoiledFirst && kind <= kSpoiledLast) return kPointsSpoiled;
    return kind >= kFoodFirst && kind - kFoodFirst < sizeof(kPointsFood) / sizeof(kPointsFood[0]) ? kPointsFood[kind - kFoodFirst] : 0u;
}

std::uint32_t coin_points(int who) {
    const std::uint32_t kept = msa::read32(at(kCoins, who)), now = msa::read16(kStepCounter), before = kept >> 16;
    const std::uint32_t row = before != 0u && ((now - kept) & 0xFFFFu) <= kCoinSoon ? before : 0u;
    msa::write32(at(kCoins, who), now | std::min(row + 1u, 0xFFu) << 16);
    return std::min(kFirstCoin << std::min(row, kMostDoubled), kMostCoin);
}

void give_for(std::uint32_t item, int who, std::uint32_t points, const char* sound) {
    const std::uint32_t item_body = msa::read32(item + kBody), body = msa::read32(soldier(who) + kBody);
    add_points(who, points);
    msa::play_sound(sound, true);
    show_points(points, (s16(item_body + kBodyX) + s16(body + kBodyX)) / 2, s16(item_body + kBodyY));
}

void gave_nothing(std::uint32_t) {
    const std::uint32_t kind = (g_cpu.R[4] - kItemTable) / kItemLine, item = msa::read32(g_cpu.R[13]);
    if (!g_on || kind == 0u || kind > kLastUseful || msa::actor_number(item) < 0) return;
    const int who = msa::second_is_the_player() ? 1 : 0;
    const bool pistol = msa::read8(msa::read32((who == 1 ? msa::second_soldier() : kPlayer) + kData) + kWeapon) == 0u;
    if (g_cpu.R[0] != 0u && !(kind == kAmmo && pistol)) return;
    give_for(item, who, kPointsUseless, kFoodSound);
    if (g_log) std::fprintf(stderr, "[score] step %u: %u for %d, item %u of no use\n", msa::read16(kStepCounter), kPointsUseless, who + 1, kind);
}

void item_given(std::uint32_t) {
    const std::uint32_t kind = g_cpu.R[1] & 0xFFFFu, item = g_cpu.R[4], food = msa::actor_number(item) < 0 ? 0u : msa::food_points(item);
    std::uint32_t points = food != 0u ? food : points_of(kind);
    if (!g_on || points == 0u || msa::actor_number(item) < 0) return;
    const int who = msa::second_is_the_player() ? 1 : 0;
    const bool coin = msa::is_gold_coin(item);
    if (coin) points = coin_points(who);
    give_for(item, who, points, coin ? kCoinSound : kFoodSound);
    if (g_log) std::fprintf(stderr, "[score] step %u: %u for %d, item %u\n", msa::read16(kStepCounter), points, who + 1, kind);
}

// With the step's sprites done, the numbers' digits for that step, which are shown as those are.
void numbers_step(std::uint32_t) {
    g_digits_built_count = 0;
    const std::uint32_t now = msa::read16(kStepCounter);
    // A rewind or a state loaded goes back in steps.
    if (g_numbers_step != ~0u && static_cast<std::int16_t>(static_cast<std::uint16_t>(now - g_numbers_step)) < 0) g_number_count = 0;
    if (now != g_numbers_step) {
        for (int i = 0; i < g_number_count; ++i) ++g_numbers[i].age;
        g_number_count = static_cast<int>(std::remove_if(g_numbers, g_numbers + g_number_count, [](const Number& number) { return number.age > kRestUntil + kLeavingSteps; }) - g_numbers);
    }
    g_numbers_step = now;
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    for (int i = 0; i < g_number_count; ++i) {
        const Number& number = g_numbers[i];
        const int leaving = number.age - kRestUntil;
        const char look = leaving > 0 ? kLeaving[leaving - 1] : (number.age & 1) == 0 ? 'Y' : 'R';
        if (number.age < 0 || look == '-') continue;
        // The way up, within a pixel of the video's at each of its 17 steps seen: 1 2 3 4 7 8 12 15 20 23 29 32 39 47 61 76 99.
        const int lift = leaving > 0 ? (7000 + 2900 * leaving + 930 * leaving * leaving) / 10000 : 0;
        char words[12];
        const int length = std::snprintf(words, sizeof(words), number.times ? "x%u" : "%u", number.points);
        for (int place = 0; place < length && place <= number.age && g_digits_built_count < kMostDigits; ++place) {
            const int rows = kThrow[std::min(number.age - place, kThrowSteps - 1)] + lift;
            g_digits_built[g_digits_built_count++] = {number.x - camera_x - length * kGlyph / 2 + place * kGlyph, 160 - (number.y - camera_y) - rows,
                                                      g_thin[look == 'R' ? 1 : 0][words[place] == 'x' ? kTimes : words[place] - '0']};
        }
    }
}

void numbers_shown(std::uint32_t) {
    if (msa::read32(kSpritesBeingBuilt) != 0u) return;
    std::copy(g_digits_built, g_digits_built + g_digits_built_count, g_digits);
    g_digit_count = g_digits_built_count;
}

// Fades, as scenery.cpp has them.
void palettes_sent(std::uint32_t) {
    g_faded = false;
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
        const int added = s16(kFade + channel * 2u) >> 8;
        g_faded = g_faded || added != 0;
        for (int level = 0; level < 32; ++level) g_fade_levels[channel][level] = static_cast<std::uint16_t>(std::clamp(level + added, 0, 31) << (channel * 5u));
    }
}

void actor_made(std::uint32_t) {
    const int number = msa::actor_number(msa::read32(kFreeList));
    if (number >= 0) write8(kCounted + static_cast<std::uint32_t>(number), 0u);
}

// Every actor goes through here as it leaves, whatever makes the next one in its place.
void actor_leaves(std::uint32_t) {
    const int number = msa::actor_number(g_cpu.R[0]);
    if (number >= 0 && msa::read8(kCounted + static_cast<std::uint32_t>(number)) != 0u) write8(kCounted + static_cast<std::uint32_t>(number), 0u);
}

// A boss dies and the mission ends: whoever is alive and riding gets the vehicle's bonus, whoever killed it, as the player asked. This is before the
// game walks everyone out of what they ride.
void boss_ends(std::uint32_t) {
    if (!g_on) return;
    for (int who = 0; who < 2; ++who) msa::write32(at(kBossRide, who), ride_word(who));
    std::fprintf(stderr, "[msa] score: boss down, riding %08X %08X\n", msa::read32(at(kBossRide, 0)), msa::read32(at(kBossRide, 1)));
}

void level_loads(std::uint32_t) {
    g_number_count = g_digits_built_count = g_digit_count = 0;
    for (int who = 0; who < 2; ++who) msa::write32(at(kBossRide, who), 0u);
    msa::write32(kKiller, 0u);
}

// MISSION COMPLETE: what they rode as the boss ended goes to the tally.
void mission_cleared(std::uint32_t) {
    if (!g_on || msa::read32(kTally) != kIdle) return;
    for (int who = 0; who < 2; ++who) {
        msa::write32(at(kTallyRode, who), msa::read32(at(kBossRide, who)));
        msa::write32(at(kRunPrisoners, who), msa::read32(at(kRunPrisoners, who)) + msa::read32(at(kCount, who)));
    }
    msa::write32(kRunWon, 1u);
}

void mission_starts(std::uint32_t) {
    if (msa::second_is_the_player()) return;
    new_mission();
    msa::write32(kRunWon, 0u);
}

bool held_fire(int who) {
    gba::GbaBus* bus = gbarecomp::active_bus();
    const unsigned keys = who == 0 ? (bus ? bus->io().host_keyinput() : 0x3FFu) : g_host_keyinput2;
    return (~keys & 2u) != 0u;
}

void dim(int level, std::uint32_t steps) {
    for (std::uint32_t channel = 0u; channel < 3u; ++channel) {
        const int now = static_cast<std::int16_t>(msa::read16(kFade + channel * 2u));
        const int target = level * 256;
        write16(kFade + 6u + channel * 2u, static_cast<std::uint32_t>(target));
        write16(kFade + 0xCu + channel * 2u, static_cast<std::uint32_t>((target - now) / static_cast<int>(steps)));
    }
    write16(kFade + 0x12u, steps);
}

bool second_in_tally() { return msa::second_soldier() != 0u || msa::second_plays() || msa::read32(at(kCount, 1)) != 0u || msa::read32(at(kScore, 1)) != 0u; }

// When each bonus comes, in steps from the end of the count, and which there are.
struct Bonuses {
    bool vehicle, specials, prisoners;
    std::uint32_t vehicle_at, specials_from, specials_at, prisoners_at, last;
};

Bonuses bonuses_now() {
    Bonuses now{};
    now.vehicle = msa::read32(kTally + 0x18u) != 0u || msa::read32(kTally + 0x1Cu) != 0u;
    now.specials = specials_of(0) != 0u || specials_of(1) != 0u;
    now.prisoners = msa::read32(kTally + 0x10u) != 0u || msa::read32(kTally + 0x14u) != 0u;
    now.vehicle_at = kAfterCount + kJingleToBonus;
    now.specials_from = now.vehicle ? now.vehicle_at + kBonusToJingle : kAfterCount;
    now.specials_at = now.specials_from + kJingleToBonus;
    now.prisoners_at = now.specials ? now.specials_at + kBonusToBonus : now.vehicle ? now.vehicle_at + kBonusToBonus : kAfterCount;
    now.last = now.prisoners ? now.prisoners_at : now.specials ? now.specials_at : now.vehicle ? now.vehicle_at : kAfterCount;
    return now;
}

// The level manager in MISSION COMPLETE: at its last step it waits here, its timer kept from running out, until the tally is over.
void end_letters(std::uint32_t) {
    if (!g_on || g_cpu.R[0] != kLevelManager) return;
    const std::uint32_t timer = msa::read32(kLevelManager + kData) + kManagerTimer;
    std::uint32_t phase = msa::read32(kTally), steps = msa::read32(kTally + 4u);
    if (phase == kIdle) {
        if (msa::read16(timer) != 1u) return;
        phase = kDimming;
        steps = 0u;
        dim(-14, kDimSteps);
    }
    if (phase == kDone) return;
    write16(timer, 2u);
    ++steps;
    const int players = second_in_tally() ? 2 : 1;
    if (phase == kDimming && steps >= kDimSteps) {
        phase = kCounting;
        steps = 0u;
    } else if (phase == kCounting) {
        const bool fast = held_fire(0) || held_fire(1);
        if (steps >= (fast ? kStepsEachFast : kStepsEach)) {
            steps = 0u;
            bool more = false, counted = false;
            for (int who = 0; who < players; ++who) {
                const std::uint32_t shown = msa::read32(kTally + 8u + static_cast<std::uint32_t>(who) * 4u), count = msa::read32(at(kCount, who));
                if (shown < count) {
                    msa::write32(kTally + 8u + static_cast<std::uint32_t>(who) * 4u, shown + 1u);
                    add_points(who, kPointsPrisoner);
                    more = more || shown + 1u < count;
                    counted = true;
                }
            }
            if (counted) msa::play_sound(kPrisonerSound, true);
            if (!more) {
                phase = kBonus;
                steps = 0u;
                // Ten or more by one alone, or with two, whoever freed more.
                const std::uint32_t first = msa::read32(at(kCount, 0)), second = players == 2 ? msa::read32(at(kCount, 1)) : 0u;
                for (int who = 0; who < players; ++who) {
                    const std::uint32_t mine = who == 0 ? first : second, other = who == 0 ? second : first;
                    const bool great = players == 1 ? mine >= kGreatCount : mine > other;
                    msa::write32(kTally + 0x10u + static_cast<std::uint32_t>(who) * 4u, great ? kGreatBonus : 0u);
                    msa::write32(kTally + 0x18u + static_cast<std::uint32_t>(who) * 4u, (msa::read32(at(kTallyRode, who)) >> 16) * kPointsForAPart);
                }
            }
        }
    } else if (phase == kBonus) {
        const Bonuses now = bonuses_now();
        std::uint32_t given = msa::read32(kTallyGiven);
        if ((now.vehicle && steps == kAfterCount) || (now.specials && steps == now.specials_from)) msa::play_sound(kVehicleSound);
        if (now.specials && steps >= now.specials_at && (given & kGivenSpecials) == 0u) {
            given |= kGivenSpecials;
            for (int who = 0; who < 2; ++who) add_points(who, specials_of(who) * kPointsSpecial);
            msa::play_sound(kVehicleBonusSound);
        }
        if (now.vehicle && steps >= now.vehicle_at && (given & kGivenVehicle) == 0u) {
            given |= kGivenVehicle;
            for (int who = 0; who < 2; ++who) add_points(who, msa::read32(kTally + 0x18u + static_cast<std::uint32_t>(who) * 4u));
            msa::play_sound(kVehicleBonusSound);
        }
        if (now.prisoners && steps >= now.prisoners_at && (given & kGivenPrisoners) == 0u) {
            given |= kGivenPrisoners;
            for (int who = 0; who < 2; ++who) add_points(who, msa::read32(kTally + 0x10u + static_cast<std::uint32_t>(who) * 4u));
            msa::play_sound(kPrisonersBonusSound);
        }
        msa::write32(kTallyGiven, given);
        if (steps >= now.last + kHoldSteps) {
            phase = kCheer;
            steps = 0u;
            dim(0, kDimSteps);
        }
    } else if (phase == kCheer && steps >= kCheerSteps) {
        phase = kDone;
        for (int who = 0; who < 2; ++who) forget_prisoners(who);
        write16(timer, 1u);  // It runs out on this step, as it would have.
    }
    msa::write32(kTally, phase);
    msa::write32(kTally + 4u, steps);
}

// Drawing, into a picture of the canvas.
void put(const msa::ArtPicture& picture, int x, int y, bool mirrored = false) {
    for (int row = 0; row < picture.height; ++row) {
        const int cy = y + row;
        if (cy < 0 || cy >= kHeight) continue;
        for (int column = 0; column < picture.width; ++column) {
            const int cx = x + column;
            const std::uint16_t pixel = picture.pixels[row * picture.width + (mirrored ? picture.width - 1 - column : column)];
            if (cx < 0 || cx >= kWidth || (pixel & 0x8000u) == 0u) continue;
            g_overlay[cy][cx] = pixel;
            g_row_used[cy] = true;
        }
    }
}

void fill(int x, int y, int width, int height, std::uint16_t color) {
    for (int cy = std::max(y, 0); cy < std::min(y + height, kHeight); ++cy) {
        for (int cx = std::max(x, 0); cx < std::min(x + width, kWidth); ++cx) g_overlay[cy][cx] = color;
        g_row_used[cy] = true;
    }
}

int text(const char* set, const std::string& words, int x, int y) {
    msa::ArtPicture picture{};
    for (const char letter : words) {
        if (!msa::art_picture(set, static_cast<unsigned char>(letter) - 0x20, &picture)) return x;
        put(picture, x, y);
        x += picture.width;
    }
    return x;
}

int number_width(const char* set, const std::string& digits) {
    msa::ArtPicture picture{};
    if (!msa::art_picture(set, 0, &picture)) return 0;
    return picture.width * static_cast<int>(digits.size());
}

void big_digits(const std::string& digits, int right, int y) { text("bigyel", digits, right - number_width("bigyel", digits), y); }

// "PSG.ULFIUS" as "PSG.Ulfius", as the arcade writes them: the dot is at the left of its cell.
std::string shown_name(std::uint32_t name) {
    std::string raw;
    if (name >= kGeneric) {
        raw = kRookies[(name - kGeneric) % kRookieCount];
    } else {
        const std::uint32_t table = msa::read32(kTexts + kEnglish * 4u);
        std::uint32_t at_char = msa::read32(table + (kFirstName + name) * 4u);
        if (msa::read8(at_char) == 2u) at_char += 2u;
        for (int i = 0; i < 20; ++i) {
            const std::uint32_t c = msa::read8(at_char + static_cast<std::uint32_t>(i));
            if (c < 0x20u || c >= 0x80u) break;
            raw += static_cast<char>(c);
        }
    }
    const std::size_t dot = raw.find('.');
    if (dot == std::string::npos) return raw;
    std::string out = raw.substr(0, dot + 1);
    for (std::size_t i = dot + 1; i < raw.size(); ++i) out += static_cast<char>(i == dot + 1 ? raw[i] : std::tolower(static_cast<unsigned char>(raw[i])));
    return out;
}

void border(int x, int y, int width, int height) {
    msa::ArtPicture piece{};
    if (!msa::art_picture("border", 0, &piece)) return;
    const int size = piece.width;
    // The last of each side ends at the corner, whatever the size.
    for (int at = x + size; at < x + width - size; at += size) {
        const int cx = std::min(at, x + width - 2 * size);
        if (msa::art_picture("border", 0, &piece)) put(piece, cx, y);
        if (msa::art_picture("border", 1, &piece)) put(piece, cx, y + height - size);
    }
    for (int at = y + size; at < y + height - size; at += size) {
        const int cy = std::min(at, y + height - 2 * size);
        if (msa::art_picture("border", 2, &piece)) put(piece, x, cy);
        if (msa::art_picture("border", 3, &piece)) put(piece, x + width - size, cy);
    }
    const int corners[4][2] = {{x, y}, {x + width - size, y}, {x, y + height - size}, {x + width - size, y + height - size}};
    for (int i = 0; i < 4; ++i)
        if (msa::art_picture("border", 4 + i, &piece)) put(piece, corners[i][0], corners[i][1]);
}

// The vehicle's icon: a flat color in place of its own while it comes in (0 for its own), and narrowed to width around its middle as it goes.
constexpr std::uint32_t kIconFlat = 2u;
constexpr int kIconNarrows = 15;
constexpr std::uint16_t kIconFlatColor = 0x8000u | 24u | 24u << 5 | 24u << 10;
void put_narrowed(const msa::ArtPicture& picture, int x, int y, int width, std::uint16_t flat) {
    if (width <= 0) return;
    const int left = x + (picture.width - width) / 2;
    for (int row = 0; row < picture.height; ++row) {
        const int cy = y + row;
        if (cy < 0 || cy >= kHeight) continue;
        for (int column = 0; column < width; ++column) {
            const int cx = left + column;
            const std::uint16_t pixel = picture.pixels[row * picture.width + column * picture.width / width];
            if (cx < 0 || cx >= kWidth || (pixel & 0x8000u) == 0u) continue;
            g_overlay[cy][cx] = flat != 0u ? flat : pixel;
            g_row_used[cy] = true;
        }
    }
}

// As the arcade's, with no back, over the dimmed game: the prisoner just counted in its corner, saluting fast and then still, the vehicle's icon under the
// total while its jingle plays, the count and its points, the total with its bonuses and GREAT! under it, blinking, once one is given, and the names. Its places from
// the player's video of Metal Slug X (sonidos/02.mp4), pixel by pixel: the first window is at 19,51 of 304 by 224 with one player too, 130 by 155, and the second one's is 135 further on,
// as in their picture with two. The border's cells have 3 empty columns and rows before it, and 2 after it.
constexpr int kBorderEmpty = 3, kWindowY = 51 - kBorderEmpty, kWindowWidth = 135, kWindowHeight = 160, kTitleY = 32, kFirstWindow = 27 - kBorderEmpty, kSecondWindow = kFirstWindow + 135;
// The steps before a count that the HUD's little prisoner takes to fly to the number.
constexpr std::uint32_t kFliesFrom = 7u, kFliesFor = 8u;
int g_icon_at[2][2] = {};  // Where the last one of each player's is.
void draw_window(int who, int left) {
    constexpr int kRows = 7, kRowHeight = 8;
    const int x = left + kBorderEmpty, y = kWindowY + kBorderEmpty, right = x + 125;  // Of the numbers.
    border(left, kWindowY, kWindowWidth, kWindowHeight);
    const std::uint32_t shown = msa::read32(kTally + 8u + static_cast<std::uint32_t>(who) * 4u), count = msa::read32(at(kCount, who));
    const std::uint32_t phase = msa::read32(kTally), steps = msa::read32(kTally + 4u), given = msa::read32(kTallyGiven);
    const std::uint32_t rode = msa::read32(at(kTallyRode, who));
    msa::ArtPicture picture{};
    // The vehicle's icon, from its jingle to its bonus, drawn first so that the total goes over it.
    const std::uint32_t bonus_at = kAfterCount + kJingleToBonus;
    if (phase == kBonus && rode != 0u && msa::read32(kTally + 0x18u + static_cast<std::uint32_t>(who) * 4u) != 0u && steps >= kAfterCount && steps < bonus_at &&
        msa::art_picture("vehicons", static_cast<int>((rode >> 8 & 0xFFu) - 1u), &picture)) {
        const int left = bonus_at - steps < kIconNarrows ? static_cast<int>(bonus_at - steps) : kIconNarrows;
        put_narrowed(picture, x + 7, y + 87 - picture.height, picture.width * left / kIconNarrows, steps < kAfterCount + kIconFlat ? kIconFlatColor : 0u);
    }
    // Rumi and Hyakutaro in the same way, one for each time they were met, as many as fit.
    if (const Bonuses now = bonuses_now(); phase == kBonus && now.specials && steps >= now.specials_from && steps < now.specials_at) {
        const int left = now.specials_at - steps < kIconNarrows ? static_cast<int>(now.specials_at - steps) : kIconNarrows;
        int icon_x = x + 7;
        for (const msa::Special which : {msa::Special::Rumi, msa::Special::Madoka, msa::Special::Hyakutaro}) {
            for (std::uint32_t met = msa::read8(at(kSpecials, who) + static_cast<std::uint32_t>(which)); met != 0u && msa::special_picture(which, &picture) && icon_x + picture.width <= right; --met) {
                put_narrowed(picture, icon_x, y + 87 - picture.height, picture.width * left / kIconNarrows, steps < now.specials_from + kIconFlat ? kIconFlatColor : 0u);
                icon_x += picture.width + 2;
            }
        }
    }
    if (count != 0u) {
        // Which one: the one counted last, or the first before any.
        const std::uint32_t index = shown == 0u ? 0u : std::min<std::uint32_t>(shown, kListLength) - 1u;
        const std::uint32_t name = msa::read16(kList + static_cast<std::uint32_t>(who) * kListLength * 2u + index * 2u);
        const char* set = name < kGeneric ? "prisold" : "prisnew";
        int frames = 0;
        while (msa::art_picture(set, frames, &picture)) ++frames;
        const int frame = phase == kCounting && shown != 0u ? std::min(static_cast<int>(steps), frames - 1) : frames - 1;
        if (frames != 0 && msa::art_picture(set, frame, &picture)) put(picture, x + 22 - picture.width / 2, y + 45 - picture.height, true);
    }
    text("bigyel", who == 0 ? "1P" : "2P", x + 53, y + 5);
    char digits[16];
    std::snprintf(digits, sizeof(digits), "%02u", shown);
    big_digits(digits, x + 77, y + 29);
    if (phase == kCounting || (phase == kBonus && steps < kAfterCount)) text("thinyel", "*10000", x + 78, y + 37);  // Its cross is there, as the sheet has it among the signs.
    if (phase == kCounting && shown < count && steps >= kFliesFrom && steps < kFliesFrom + kFliesFor && msa::art_picture("prison", 0, &picture)) {
        const int done = static_cast<int>(steps - kFliesFrom) + 1, whole = static_cast<int>(kFliesFor);
        put(picture, g_icon_at[who][0] + (x + 62 - g_icon_at[who][0]) * done / whole, g_icon_at[who][1] + (y + 32 - g_icon_at[who][1]) * done / whole);
    }
    std::uint32_t bonuses = 0u;
    if ((given & kGivenVehicle) != 0u) bonuses += msa::read32(kTally + 0x18u + static_cast<std::uint32_t>(who) * 4u);
    if ((given & kGivenSpecials) != 0u) bonuses += specials_of(who) * kPointsSpecial;
    if ((given & kGivenPrisoners) != 0u) bonuses += msa::read32(kTally + 0x10u + static_cast<std::uint32_t>(who) * 4u);
    std::snprintf(digits, sizeof(digits), "%u", shown * kPointsPrisoner + bonuses);
    big_digits(digits, right, y + 53);
    if (bonuses != 0u && msa::read32(kStepCounter) / kGreatBlink % 2u == 0u) text("bigyel", "GREAT!", right - number_width("bigyel", "GREAT!"), y + 69);
    fill(x + 7, y + 88, 116, 1, static_cast<std::uint16_t>(0x8000u | 26u | 21u << 5 | 31u << 10));
    fill(x + 7, y + 89, 116, 1, static_cast<std::uint16_t>(0x8000u | 13u | 9u << 5 | 22u << 10));
    const int first = std::max(0, static_cast<int>(shown) - kRows);
    for (int i = first; i < static_cast<int>(std::min<std::uint32_t>(shown, kListLength)); ++i) {
        const std::uint32_t name = msa::read16(kList + static_cast<std::uint32_t>(who) * kListLength * 2u + static_cast<std::uint32_t>(i) * 2u);
        text("thinlet", shown_name(name), x + 5, y + 93 + (i - first) * kRowHeight);
    }
}

// ----- The arcade's HUD, from the player's rip of it (hud.gif): for each player, the score over a bar, nUP=lives under it, and a box with the weapon's
// ammo and the bombs, the second one's the same from the right. The score's digits and the box are the arcade's, and the bar, the lives, the ammo and the bombs
// the game's own cells of its panel, as the player chose: they kept the HUD in balance. Measured from the player's picture of the arcade, at 304 wide, centered in the 320 of the canvas.
// The values are the game's own: the first one's as its HUD's controller keeps them, the second one's as two_players.cpp asks them.
constexpr std::uint32_t kController = 0x020002B0u, kHudAmmo = 8u, kHudBar = 0xCu, kHudBombs = 0x11u, kHudBombType = 0x12u, kHudRiding = 0x13u, kBombWords = 0x0807EB9Cu;
// The word over the bombs, as the pieces of the sheet go: arms, missile, cannon, bomb. FIRE and LASER have none there, and show BOMB, as the arcade does.
constexpr int kLabelArms = 0, kLabelMissile = 1, kLabelCannon = 2, kLabelBomb = 3;

bool art(const char* set, int index, msa::ArtPicture* picture) {
    return msa::art_picture(set, index, picture);
}

void hud_digits(const std::string& digits, int right, int y) {
    msa::ArtPicture glyph{};
    int x = right - static_cast<int>(digits.size()) * 8;
    for (const char c : digits) {
        if (art("hudnum", c - '0', &glyph)) put(glyph, x, y);
        x += 8;
    }
}

// Cells of a player's panel as the game draws them, the first skip rows left out.
constexpr int kBarFirstColumn = 4, kBarCells = 7, kLivesColumn = 5, kLivesCells = 5, kAmmoColumn = 11, kBombsColumn = 15;
std::uint16_t g_cells[8 * 8 * 8];

void cells(int who, int row, int column, int count, int x, int y, int skip) {
    if (!msa::hud_cells(who, row, column, count, g_cells)) return;
    msa::ArtPicture picture{g_cells + skip * count * 8, count * 8, 8 - skip};
    put(picture, x, y + skip);
}

void draw_hud(int who) {
    msa::ArtPicture piece{};
    if (!art("hudlab", 0, &piece) || !msa::game_hud_hidden()) return;
    msa::HudShown shown{};
    if (who == 0) {
        if (msa::first_is_out() || msa::pick_on(0)) return;
        const std::uint32_t data = msa::read32(kController + kData);
        shown.ammo = static_cast<std::int16_t>(msa::read16(data + kHudAmmo));
        shown.bar = static_cast<std::int16_t>(msa::read16(data + kHudBar));
        shown.bombs = static_cast<std::int8_t>(msa::read8(data + kHudBombs));
        shown.word = msa::read8(kBombWords + msa::read8(data + kHudBombType));
        shown.riding = msa::read8(data + kHudRiding) != 0u;
        shown.lives = msa::first_lives_left();
        if (!shown.riding && msa::feature_on("arcade_life")) shown.bar = 0;
    } else if (!msa::second_hud(&shown)) {
        return;
    }
    const int ox = g_hud_left + 1, oy = g_hud_down - 7;
    const bool left = who == 0;
    // The score, right aligned over the bar.
    char digits[16];
    std::snprintf(digits, sizeof(digits), "%u", msa::read32(at(kScore, who)));
    hud_digits(digits, left ? ox + 70 : kWidth - ox - 8, 7 + oy);
    // The bar, the game's own, as its panel has it: its start, 5 parts and its end.
    const int bar_x = left ? ox + 14 : kWidth - ox - 14 - kBarCells * 8, bar_y = 17 + oy;
    cells(who, 1, kBarFirstColumn, kBarCells, bar_x, bar_y, 0);
    // 1UP=n, in the game's letters as arcade.cpp writes them on the panel, without the panel's edge over them.
    // The panel ends at their last row, so their shadow under it is made here, as the ammo's has it: under each pixel and the one to its right.
    cells(who, 0, kLivesColumn, kLivesCells, bar_x + 3, 26 + oy, 1);
    const auto light = [](std::uint16_t color) { return (color & 31) + (color >> 5 & 31) + (color >> 10 & 31); };
    const std::uint16_t* last = g_cells + 7 * kLivesCells * 8;
    std::uint16_t shadow = 0u;  // The darkest of them.
    for (const std::uint16_t* pixel = g_cells + kLivesCells * 8; pixel != last + kLivesCells * 8; ++pixel)
        if ((*pixel & 0x8000u) != 0u && (shadow == 0u || light(*pixel) < light(shadow))) shadow = *pixel;
    for (int column = 0; column < kLivesCells * 8; ++column)
        if ((last[column] & 0x8000u) != 0u && last[column] != shadow) fill(bar_x + 3 + column, 26 + oy + 8, 2, 1, shadow);
    // The box: ARMS and the bombs' word over their numbers.
    const int box_x = left ? ox + 74 : kWidth - ox - 74 - 62, box_y = 9 + oy;
    if (art("hudlab", kLabelArms, &piece)) put(piece, box_x, box_y);
    const int word = shown.word == 1u ? kLabelCannon : shown.word == 2u && !(shown.riding && msa::copter_with(who)) ? kLabelMissile : kLabelBomb;
    if (art("hudlab", word, &piece)) put(piece, box_x + 31, box_y);
    if (art("hudbox", 0, &piece)) put(piece, box_x, box_y + 9);
    // The ammo, or the infinity, and the bombs, as the game's panel has them.
    cells(who, 1, kAmmoColumn, 3, box_x + (31 - 24) / 2, box_y + 9, 0);
    cells(who, 1, kBombsColumn, 2, box_x + 58 - 16, box_y + 9, 0);
}

// The arcade has its credits at the bottom of each player's side, under the prisoners. Here a credit is a continue, of the ones both players share.
constexpr int kCreditsHeight = 8, kCreditsGap = 1;

// The white letters in the colors of the score's digits, which are the same shapes: white down to blue by rows, with a dark blue shadow where those are
// black. Read from the digits themselves: a row's color is the first of it that is not the shadow, which is what their last row is all of.
struct ScoreColors {
    bool known = false;
    std::uint16_t rows[8] = {}, shadow = 0;
};

const ScoreColors& score_colors() {
    static ScoreColors colors;
    static bool looked = false;
    if (looked) return colors;
    looked = true;
    msa::ArtPicture digit{};
    if (!art("hudnum", 0, &digit) || digit.width != 8 || digit.height != 8) return colors;
    for (int x = 0; x < 8 && colors.shadow == 0u; ++x) colors.shadow = digit.pixels[7 * 8 + x];
    std::uint16_t last = 0u;
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            const std::uint16_t pixel = digit.pixels[y * 8 + x];
            if ((pixel & 0x8000u) != 0u && pixel != colors.shadow) {
                last = pixel;
                break;
            }
        }
        colors.rows[y] = last;
    }
    colors.known = colors.shadow != 0u && colors.rows[0] != 0u;
    return colors;
}

int text_as_score(const std::string& words, int x, int y) {
    const ScoreColors& colors = score_colors();
    if (!colors.known) return text("white", words, x, y);
    constexpr std::uint16_t kWhite = 0xFFFFu;
    msa::ArtPicture letter{};
    std::uint16_t pixels[8 * 8];
    for (const char c : words) {
        if (!msa::art_picture("white", static_cast<unsigned char>(c) - 0x20, &letter) || letter.width != 8 || letter.height != 8) return x;
        for (int i = 0; i < 64; ++i) {
            const std::uint16_t pixel = letter.pixels[i];
            pixels[i] = (pixel & 0x8000u) == 0u ? 0u : pixel == kWhite ? colors.rows[i / 8] : colors.shadow;
        }
        put(msa::ArtPicture{pixels, 8, 8}, x, y);
        x += 8;
    }
    return x;
}

void draw_credits(bool right_side) {
    const int credits = msa::credits_left();
    char words[24];
    if (credits < 0) std::snprintf(words, sizeof(words), "FREE PLAY");
    else std::snprintf(words, sizeof(words), "CREDITS %d", credits);
    const int width = number_width("white", words);
    text_as_score(words, right_side ? kWidth - g_hud_left - width : g_hud_left, kHeight - g_hud_down - kCreditsHeight);
}

// The sign before a count, 5 by 5 with a shadow, in the colors of five rows of the letters it goes with.
void put_times(const std::uint16_t* rows, std::uint16_t shadow, int x, int y) {
    std::uint16_t pixels[7 * 7] = {};
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < 5; ++i) {
            for (const int column : {i, 4 - i}) pixels[(i + 1 - pass) * 7 + column + 1 - pass] = pass == 0 ? shadow : rows[i + 2];
        }
    }
    put(msa::ArtPicture{pixels, 7, 7}, x, y);
}

// The colors of what the gauge says, by rows: yellow to orange, sampled in the player's video, where the sheet's letters have white.
constexpr std::uint16_t gauge_color(int r, int g, int b) { return static_cast<std::uint16_t>(0x8000 | b << 10 | g << 5 | r); }
constexpr std::uint16_t kGaugeRows[8] = {gauge_color(31, 29, 14), gauge_color(31, 29, 14), gauge_color(31, 29, 14), gauge_color(30, 25, 8),
                                         gauge_color(31, 20, 1),  gauge_color(31, 17, 0),  gauge_color(27, 12, 0),  gauge_color(27, 12, 0)};

// Where each thing is, from the corner's left and the last row of the prisoners' line, measured in the player's video: one prisoner, the sign and two digits, and over
// them, past the bars (rush_blaster.cpp), how much the gauge multiplies by, or MAX, which is white on every other step.
void draw_corner(int who, const msa::ArtPicture& icon, int count) {
    const int left = msa::corner_left(who, g_hud_left), line = kHeight - g_hud_down - 8;
    const ScoreColors& colors = score_colors();
    put(icon, left + 3, line);
    char words[8];
    std::snprintf(words, sizeof(words), "%02d", count);
    put_times(colors.rows, colors.shadow, left + 11, line + 1);
    msa::ArtPicture letter{};
    for (int i = 0; words[i] != 0; ++i)
        if (art("hudnum", words[i] - '0', &letter)) put(letter, left + 18 + i * 8, line);
    if (!msa::rush_on() || (msa::read32(kTally) >= kCounting && msa::read32(kTally) < kCheer)) return;  // The tally's window goes over it.
    bool full = false;
    const int by = msa::rush_times(who, &full);
    const int over = line - 8;
    const bool white = full && (msa::read16(kStepCounter) & 1u) != 0u;
    const auto put_letter = [&](int glyph, int x) {
        if (!art("hudorng", glyph, &letter) || letter.width != 8 || letter.height != 8) return;
        std::uint16_t pixels[64];
        for (int i = 0; i < 64; ++i) {
            const std::uint16_t pixel = letter.pixels[i];
            const bool ink = (pixel & 0x8000u) != 0u && (pixel & 31u) > 10u;
            pixels[i] = !ink ? pixel : white ? 0xFFFFu : kGaugeRows[i / 8];
        }
        put(msa::ArtPicture{pixels, 8, 8}, x, over);
    };
    if (full) {
        constexpr const char kMaxWord[] = "MAX";
        for (int i = 0; i < 3; ++i) put_letter(10 + kMaxWord[i] - 'A', left + 34 + i * 8);
        return;
    }
    put_times(kGaugeRows, 0x9084u, left + 43, over + 1);
    put_letter(by, left + 50);
}

// The credits where nothing else is at the bottom: the right corner, or with two players between their boxes, in two lines, or in one under the windows of the count.
void draw_credits_apart(bool second) {
    if (!second) {
        draw_credits(true);
        return;
    }
    const int credits = msa::credits_left();
    if (const std::uint32_t tally = msa::read32(kTally); tally != kIdle && tally != kDone) {
        const std::string line = credits < 0 ? "FREE PLAY" : "CREDITS " + std::to_string(credits);
        text_as_score(line, (kWidth - number_width("white", line)) / 2, kHeight - g_hud_down - kCreditsHeight);
        return;
    }
    const std::string words = credits < 0 ? "FREE" : "CREDITS", count = credits < 0 ? "PLAY" : std::to_string(credits);
    const int bottom = kHeight - g_hud_down - kCreditsHeight;
    text_as_score(words, (kWidth - number_width("white", words)) / 2, bottom - kCreditsHeight - kCreditsGap);
    text_as_score(count, (kWidth - number_width("white", count)) / 2, bottom);
}

void read_hud_settings() {
    const auto hud_setting = [](const char* key, int* value) {
        const std::string words = msa::setting(key);
        if (!words.empty()) *value = std::clamp(std::atoi(words.c_str()), 0, 64);
    };
    hud_setting("hud.down", &g_hud_down);
    hud_setting("hud.panel_down", &g_hud_panel_down);
    hud_setting("hud.left", &g_hud_left);
    g_settings_seen = msa::settings_version();
}

// The big letters of MISSION COMPLETE are actors in state 0x08011EE1, each a child of one (in 0x08011D45, then 0x08011DF5) that is a child of the level manager. Their state gives
// them priority 1 and depths from 0 up at each step (actor+0x2F and +0x34, which 0x080118F4 and 0x0801190A put on the stack for 0x080026DC), so anything of
// the world went in front of them. Here they are drawn with priority 0 and the greatest depths, in the same order, as the call is made.
// And in the middle of the view: the game places them on its own picture, 240 by 160, with the middle of the two lines at 118, 72 of it (measured in
// pictures of three bosses), and that picture is wherever the camera leaves it in the view, to a side at a room's ends and near the bottom.
constexpr int kLettersMiddleX = 118, kLettersMiddleY = 72, kViewMiddleX = 160, kViewMiddleY = 112;
// A call to the game's code that comes back here, with a return address that is nowhere in the game.
constexpr std::uint32_t kReturnsHere = 0xF0000001u;
bool g_drawing_letter = false;
constexpr std::uint32_t kLetterState = 0x08011EE1u, kActorParent = 0x14u, kLettersDepth = 0xFF00u;
constexpr std::uint32_t kDrawFrame = 0x080026DCu, kAfterActorDrawn = 0x0801191Fu, kAfterActorDrawnFromSet = 0x080119E7u, kDrawPriority = 0x20u, kDrawDepth = 0x28u;
// A replacement that declines, as the others of 0x080026DC are, so that it runs: what it writes on the stack stays. The place is in the registers,
// which a hook that declines gets back as they were, so for the place the game's function is called from here with the new one, as the call it
// is, and the hook says it is done: in that call this declines, and the other replacements and the game's code go on.
bool letter_drawn(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on || g_drawing_letter || (cpu->R[14] != kAfterActorDrawn && cpu->R[14] != kAfterActorDrawnFromSet)) return false;
    const std::uint32_t actor = cpu->R[8];
    if (msa::actor_number(actor) < 0 || msa::read32(actor + kState) != kLetterState) return false;
    const std::uint32_t parent = msa::read32(actor + kActorParent);
    if (msa::read32(parent + kActorParent) != kLevelManager) return false;
    const std::uint32_t sp = cpu->R[13];
    msa::write32(sp + kDrawPriority, 0u);
    msa::write32(sp + kDrawDepth, kLettersDepth | (msa::read32(sp + kDrawDepth) & 0xFFu));
    if (!gba::g_ws_obj_attr_y_provider || msa::read32(kLevelManager + kState) == kFreeState) return false;
    const ArmCpuState saved = *cpu;
    cpu->R[1] += static_cast<std::uint32_t>(kViewMiddleX - kLettersMiddleX - gba::g_ws_native_view_left);
    cpu->R[2] += static_cast<std::uint32_t>(kViewMiddleY - kLettersMiddleY - gba::g_ws_native_view_top);
    cpu->R[14] = kReturnsHere;
    cpu->R[15] = kDrawFrame;
    g_drawing_letter = true;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(kDrawFrame);
    runtime_call_cancel_return(kReturnsHere);
    g_drawing_letter = false;
    const std::uint32_t tiles = cpu->R[0];
    *cpu = saved;
    cpu->R[0] = tiles;
    msa::guest_return(cpu);
    return true;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    std::memset(g_row_used, 0, sizeof(g_row_used));
    if (!g_on || !gba::g_ws_obj_attr_y_provider) return;
    if (g_settings_seen != msa::settings_version()) read_hud_settings();
    // A game over starts the score again, as a new credit would. With the arcade's rules the result comes first, and its end starts it again.
    if (msa::read32(kFailedMenu + kState) == kFailedMenuState && !msa::feature_on("arcade_life")) {
        run_again();
        new_mission();
    }
    // So does going back to Base Camp from a mission not won, as by the pause: what was made is lost, and the next mission starts from 0. After a mission
    // won, as with the game's own rules, it goes on. The ending is the run's end: from there Base Camp starts it again too.
    const std::uint32_t scene = msa::read32(kScene);
    if (scene >= kSceneEndingFirst && scene <= kSceneEndingLast) msa::write32(kRunWon, 0u);
    if (scene == kSceneCamp && g_scene_seen != kSceneCamp && msa::read32(kRunWon) == 0u) run_again();
    g_scene_seen = scene;
    const bool in_level = msa::read32(kLevelManager + kState) != kFreeState;
    msa::hide_game_hud(in_level);
    if (!in_level) {
        g_number_count = g_digit_count = 0;
        return;
    }
    // Dying loses the prisoners of this mission, not the game's own record of them.
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t actor = soldier(who);
        const bool dead = actor != 0u && (msa::read8(actor + kDead) & kIsDead) != 0u;
        const std::uint32_t bit = 1u << who, was = msa::read32(kWasDead);
        if (dead && (was & bit) == 0u && msa::read32(kTally) == kIdle) forget_prisoners(who);
        msa::write32(kWasDead, dead ? was | bit : was & ~bit);
    }
    for (int y = 0; y < kHeight; ++y) std::fill(g_overlay[y], g_overlay[y] + kWidth, static_cast<std::uint16_t>(0u));
    const bool second = msa::second_soldier() != 0u;
    // The arcade's HUD in place of the game's panel, and the prisoners in a row at the bottom.
    draw_hud(0);
    if (second) draw_hud(1);
    // With the arcade's rules, the credits under them, and at the other side too when a second one can play.
    const bool credits = msa::feature_on("arcade_life");
    const int over_credits = credits ? kCreditsHeight + kCreditsGap : 0;
    // As Metal Slug 6 and 7 have it, with two weapons or their gauge: one prisoner and how many, and the credits out of the way.
    const bool corner = msa::weapon_slots_on() || msa::rush_on();
    if (corner && credits) {
        draw_credits_apart(second);
    } else if (credits) {
        draw_credits(false);
        if (second || msa::feature_on("two_players")) draw_credits(true);
    }
    msa::ArtPicture icon{};
    const bool has_icon = msa::art_picture("prison", 0, &icon);
    for (int who = 0; who < (second ? 2 : 1); ++who) {
        if (!has_icon) continue;
        const std::uint32_t phase = msa::read32(kTally);
        const std::uint32_t tallied = phase == kIdle ? 0u : msa::read32(kTally + 8u + static_cast<std::uint32_t>(who) * 4u);
        const bool flies = phase == kCounting && tallied < msa::read32(at(kCount, who)) && msa::read32(kTally + 4u) >= kFliesFrom && msa::read32(kTally + 4u) < kStepsEach;
        // Rumi and Hyakutaro have one each too, as in the player's clip of Metal Slug X, until their bonus.
        const bool specials_wait = phase < kBonus || (phase == kBonus && msa::read32(kTally + 4u) < bonuses_now().specials_from);
        const std::uint32_t waiting = msa::read32(at(kCount, who)) - std::min(tallied, msa::read32(at(kCount, who))) + (specials_wait ? specials_of(who) : 0u);
        const int icons = -(flies ? 1 : 0) + std::min(corner ? 99 : kMostIcons, static_cast<int>(waiting));
        g_icon_at[who][0] = corner ? msa::corner_left(who, g_hud_left) + 3 : who == 0 ? g_hud_left + std::max(icons, 0) * icon.width : kWidth - g_hud_left - icon.width - std::max(icons, 0) * icon.width;
        g_icon_at[who][1] = kHeight - g_hud_down - icon.height - (corner ? 0 : over_credits);
        if (corner) {
            if (who != 0 || !msa::first_is_out()) draw_corner(who, icon, std::max(icons, 0));
            continue;
        }
        for (int i = 0; i < icons; ++i) {
            const int x = who == 0 ? g_hud_left + i * icon.width : kWidth - g_hud_left - icon.width - i * icon.width;
            put(icon, x, kHeight - g_hud_down - icon.height - over_credits);
        }
    }
    const std::uint32_t phase = msa::read32(kTally);
    if (phase >= kCounting && phase < kCheer) {
        text("tall", "RECAPTURED PRISONER", kWidth / 2 - 76, kTitleY);
        if (second_in_tally()) {
            draw_window(0, kFirstWindow);
            draw_window(1, kSecondWindow);
        } else {
            draw_window(0, kFirstWindow);
        }
    }
}

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    if (index > g_digit_count) return g_next_painter ? g_next_painter(index - 1 - g_digit_count, y, span) : 0;
    if (index > 0) {
        const Digit& digit = g_digits[index - 1];
        int dx = 0, dy = 0;
        msa::between_shift(&dx, &dy);
        const int line = y - digit.top - dy;
        if (line < 0 || line >= kGlyph) return 1;
        span->pixels = digit.pixels + line * kGlyph;
        span->x = digit.left + dx;
        span->width = kGlyph;
        span->key = kNumbersKey;
        span->levels = g_faded ? g_fade_levels : nullptr;
        return 1;
    }
    const int row = y + gba::g_ws_native_view_top;
    if (row < 0 || row >= kHeight || !g_row_used[row]) return 1;
    span->pixels = g_overlay[row];
    span->x = -gba::g_ws_native_view_left;
    span->width = kWidth;
    span->key = 0;
    span->levels = nullptr;
    return 1;
}

void install() {
    msa::keep_here("score_numbers", g_numbers);
    msa::keep_here("score_number_count", g_number_count);
    msa::keep_here("score_numbers_step", g_numbers_step);
    g_log = std::getenv("MSA_SCORE_LOG") != nullptr;
    msa::ArtPicture probe{};
    g_on = msa::feature_on("view") && msa::art_picture("white", 0, &probe) && msa::art_picture("timer", 0, &probe);
    std::fprintf(stderr, "[msa] score: %s\n", g_on ? "on" : "off: it needs the view and the sheet of letters with its white font and the timer's digits");
    if (!g_on) return;
    read_thin_digits();
    msa::before(kMakeHit, hit_made);
    msa::before(kItemGiven, item_given);
    msa::before(kGaveNothing, gave_nothing);
    msa::before(kSortedToOamBuffer, numbers_step);
    msa::before(kBufferToOam, numbers_shown);
    msa::before(kSendPalettes, palettes_sent);
    msa::before(kDamage, damage);
    msa::before(kThanks, thanked);
    msa::before(kRumiMet, rumi_met);
    msa::before(kHyakutaroJoins, hyakutaro_joins);
    msa::before(kStandsStep, stands);
    msa::before(kMakeActor, actor_made);
    msa::before(kActorReset, actor_leaves);
    msa::before(kNewMission, mission_starts);
    msa::before(kEndLettersStep, end_letters);
    msa::before(kMissionCleared, mission_cleared);
    msa::before(kBossEnds, boss_ends);
    msa::before(kLevelEnds, boss_ends);
    msa::before(kLevelLoads, level_loads);
    msa::replace("score_letters", kDrawFrame, letter_drawn, true);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

}  // namespace

// Out of the game, as its countdown ran out: its score starts again, as a new player's.
void msa::score_reset(int who) {
    if (!g_on) return;
    msa::write32(at(kScore, who), 0u);
    msa::write32(at(kContinues, who), 0u);
    msa::write32(at(kRunPrisoners, who), 0u);
    msa::write32(at(kRunCredits, who), 0u);
    msa::write32(at(kSpecials, who), 0u);
}

void msa::score_points(int who, std::uint32_t points) {
    if (g_on) add_points(who, points);
}

void msa::show_number(std::uint32_t number, bool times, int x, int y) {
    if (g_on) show_points(number, x, y, times);
}

std::uint32_t msa::ride_icon(int who) { return ride_word(who) >> 8 & 0xFFu; }

bool msa::soldiers_cheer() { return g_on && msa::read32(kTally) == kCheer && msa::read32(kTally + 4u) >= kCheerAt; }

bool msa::run_result(int who, RunResult* result) {
    if (!g_on || who < 0 || who > 1) return false;
    result->score = msa::read32(at(kScore, who));
    result->continues = msa::read32(at(kRunCredits, who));
    result->prisoners = msa::read32(at(kRunPrisoners, who));
    return true;
}

void msa::run_over() {
    if (g_on) run_again();
}

void msa::score_continue(int who) {
    if (!g_on) return;
    msa::write32(at(kRunCredits, who), msa::read32(at(kRunCredits, who)) + 1u);
    const std::uint32_t used = msa::read32(at(kContinues, who));
    if (used < kMostContinuePoints) {
        msa::write32(at(kContinues, who), used + 1u);
        add_points(who, 1u);
    }
}

MSA_FEATURE(score, "score", nullptr, install, frame);
