// The two submarines of Metal Slug 3, which this game does not have, and its sea mine as the arcade has it. The Mini-Sub 88 keeps about 130 ahead of the
// soldier, going up and down, and lets go of three torpedoes one after the other: each sinks for a second, in which it hurts nobody, goes a little up or
// down to the side where the soldier is, about 33 pixels and no more, and then ahead, faster and faster. They can be shot, with some work. After a volley or
// two it goes past the soldier and turns around. The U25U, the large one, goes slowly from side to side, opens the hatch behind its bow and throws balls, in
// one of two ways: spread in a row, all of them up or all of them down at once, to the side where the soldier is; or one by one over the soldier, each
// stopping there and then up or down. With 60% of its life left it does so much more often. There is a red one, the hard one, which throws four each time as
// in the player's clip, and the gray one, the common one, with a third of its life, which throws five in a row or three over the soldier, by the Namu wiki.
// And one of either can have what the arcade has drawn and never uses: every other time the door low on its side opens too and lets a mine out.
// Placed with the editor (tools/spawns.py), which says which one it is in the first two words of its record. See CLAUDE.md, "The submarines".
//
// They are types 0x56 and 0x57, of the small helicopter's, which no level has: their first states are this file's from their first step, and their torpedo and
// ball are actors in two more first states that nothing uses. All the ways and times were measured in the player's clip of the arcade, 60 pictures a second,
// two for each step here. All they keep is in the actors' data, so states bring it, but the pieces and the bubbles, which are only pictures. They are drawn
// behind the level's own layer, as in the arcade, so what the rock covers of them is not seen; they go around it all the same.
//
// The mine, type 0xCD, is the game's own, with "Arcade enemies": two shots of a pistol in place of ten, and it goes after who is near again and again, about 40
// pixels each time, where the game's makes five short moves and then blows up by itself.
//
// Without their sheets, build/minisub.bin, build/u25u.bin and build/u25ugray.bin from tools/subs.py, those types are what the ROM has. MSA_SUBS_LOG=1 prints what each one does.
#include "enemy_sheets.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <string>
#include <vector>

#include "gba_bus.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kCameraX = 0x0300443Au, kReturnsHere = 0xF0000001u, kNoActor = 0x020004E0u;
constexpr std::uint32_t kType = 4u, kState = 8u, kFlip = 0x27u, kFlash = 0x29u, kPriority = 0x2Fu, kDepth = 0x32u, kDepthNow = 0x34u, kTable = 0x38u, kFrames = 0x3Cu, kBody = 0xA4u, kLife = 0xA8u,
                        kBox = 0xACu, kHitKind = 0xB4u, kDeadByte = 0xBCu, kData = 0xCCu, kBodyX = 0x16u, kBodyY = 0x1Au;
constexpr std::uint32_t kLooksRight = 1u, kIsDead = 0x80u;
constexpr std::uint32_t kSmall = 0x0803A028u, kLarge = 0x0803A5E0u, kTorpedo = 0x0803C440u, kBall = 0x0804834Cu, kBeaten = 0x0805BB61u, kFreeActor = 0x080040A9u;
constexpr std::uint32_t kSmallType = 0x56u, kLargeType = 0x57u, kTorpedoType = 0x5Bu, kShotType = 0xBBu;  // A torpedo's is one that nothing else has, for its sound: 0x59, as it was, is the R-Shobu with missiles.
constexpr std::uint32_t kAnimates = 0x0801162Cu, kAnimation = 0x080115BCu, kAttacks = 0x0805E018u, kTakesHits = 0x0805E654u, kNew = 0x080041E0u, kPlaced = 0x0800750Cu, kRemove = 0x08004334u,
                        kLeavesGroup = 0x0802E620u, kSong = 0x08071FA8u, kShellEnds = 0x0804C308u, kExplosion = 0x0802C679u, kBigExplosion = 0x0802C6D1u;
// The green tank's tables: one frame that never changes, which is never seen, as an actor is only asked for its picture while it draws one.
constexpr std::uint32_t kAnyAnimations = 0x0865F33Cu, kAnyFrames = 0x08664AA4u, kPastTheBox = 2u;
// Their sounds, by the names of [events] in sounds.ini, and the game's songs with no arcade sounds.
constexpr std::uint32_t kTorpedoSound = 0x4Au, kBallSound = 0x4Bu, kWreckSound = 0x7Fu;
constexpr char kTorpedoLeaves[] = "torpedo leaves", kTorpedoHitsSound[] = "torpedo hits", kSmallBreaks[] = "minisub breaks", kBallLeaves[] = "u25u throws", kLargeSplits[] = "u25u splits", kLargeEnds[] = "u25u ends";
constexpr int kSmallSoundAt = 7;  // Steps after the hit, with its first explosions.

// In each one's data, from +0x30 on. Speeds are in 256ths of a pixel, with up more.
constexpr std::uint32_t kDoes = 0x30u, kStep = 0x32u, kSpeedX = 0x34u, kSpeedY = 0x36u, kPitch = 0x38u, kShaken = 0x3Au, kLifeWas = 0x3Cu, kMark = 0x3Eu, kWantX = 0x40u, kWantY = 0x42u, kWait = 0x44u,
                        kVolley = 0x46u, kVolleys = 0x48u, kClock = 0x4Au, kKind = 0x4Cu, kOrder = 0x4Eu, kHomeX = 0x50u, kHomeY = 0x52u, kRest = 0x54u, kHatch = 0x56u, kChurned = 0x58u, kLast = 0x5Au, kDoor = 0x5Cu, kTimes = 0x5Eu;
constexpr std::uint32_t kMarked = 0x50B5u;
constexpr std::uint32_t kModel = 0u, kHasMines = 2u, kHowMany = 4u;  // The words of a large one's record.

constexpr std::uint32_t kPriorityBehind = 2u;  // Behind the level's own layer, over the sea.
constexpr std::uint32_t kSubDepth = 0x8700u, kShotDepth = 0x8740u, kBubbleDepth = 0x8760u;

// ----- The small one.
enum SmallDoes : std::uint32_t { kHovers, kPasses, kTurns, kFallsApart };
constexpr int kSmallLife = 110;  // Eleven of the arcade's vulcan, or one missile.
constexpr int kStation = 130, kAwakeX = 210, kFarX = 330, kFarY = 270;
constexpr double kPassSpeed = 2.4, kClimbSpeed = 1.3;
constexpr int kPastBy = 100, kTurnFrames = 10, kStepsATurn = 3;
constexpr int kFirstWait = 34, kAfterTurn = 3, kBetweenVolleys = 90, kBeforePass = 80, kBreath = 8, kTorpedoes = 3, kTorpedoEvery = 11;
constexpr int kPitches = 3, kStepsAPitch = 5, kChurnEvery = 16;
constexpr int kTubeAhead = 24, kTubeDown = 11;
constexpr std::int8_t kRocks[] = {1, 1, 0, 0, -1, -1, 3, 3, 4, 4, 3, 3, -1, -1};  // Hit, by the frames of that row, and in between as it was.
constexpr std::int8_t kFalling[] = {0, 1, 1, 2, 2, 3, 3, 3, 4, 4, 5, 5, 5, 5, 5};
constexpr int kPieces = 7, kSmallGone = 24;
constexpr int kApartX = 72, kApartY = 36, kNearerBy = 90;

// A torpedo's first second, by the clip: how far ahead and down it is on each step, and which of its 11 pictures, from nose up to nose down, 5 level.
constexpr std::int8_t kSinksAhead[] = {0, 5, 9, 12, 15, 18, 20, 22, 24, 26, 27, 28, 29, 29, 30, 31, 32, 33, 34, 35, 36, 36, 37, 38, 38, 39, 40, 41, 42, 43};
constexpr std::int8_t kSinksDown[] = {0, 1, 1, 1, 1, 2, 3, 4, 4, 5, 6, 8, 9, 9, 10, 11, 11, 12, 12, 12, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13};
constexpr std::int8_t kSinksPicture[] = {4, 4, 4, 4, 3, 3, 3, 2, 2, 2, 1, 1, 1, 0, 0};
constexpr int kSinks = static_cast<int>(std::size(kSinksAhead)), kLevelPicture = 5, kLastPicture = 10;
enum TorpedoDoes : std::uint32_t { kSinking, kClimbing, kRunning };
constexpr double kTorpedoClimbs = 2.0, kTorpedoClimbGains = 0.18, kTorpedoRuns = 5.0, kTorpedoGains = 0.36;
constexpr int kSameHeight = 14, kMostClimb = 33, kTorpedoLasts = 260, kPuffBehind = 15;  // The climb was 28 to 36 in the seven of the clip that did, also with the soldier much higher, or nearer than that.
constexpr int kTorpedoLife = 30, kCanBeShotAt = 10;  // Three of a machine gun or the vulcan, which at its size and speed is not easy.

// ----- The large one.
enum LargeDoes : std::uint32_t { kFloats, kCracks, kSinksApart };
enum Attack : std::uint32_t { kSpread, kOverYou };
constexpr int kLargeLife = 900;  // 37 of the vulcan and three missiles, in the clip: five missiles.
constexpr int kGrayLife = 300;   // Three grenades, or two missiles.
constexpr int kHurtPart = 60;    // In percent: with less than that left it attacks more often.
constexpr int kPeriod = 119, kHurtPeriod = 74, kFirstClock = -45, kMostBalls = 5, kHatchSteps = 8, kClosesAfter = 11;
constexpr int kRedBalls = 4, kGraySpread = 5, kGrayOver = 3;
constexpr int kSpreadAt[kMostBalls] = {16, 24, 33, 41, 49}, kOverAt[kMostBalls] = {9, 18, 27, 36, 45};
constexpr int kBetweenColumns = 68, kColumnShakes = 3;  // Around the middle of the view.
constexpr int kBallX = -22, kBallUp = 4;
constexpr int kLargeRoom = 95, kFromHome = 240, kLargeOut = 98, kSmallOut = 46;
constexpr double kLargeSpeed = 3.0, kLargeGains = 0.06, kLargeRises = 0.35, kLargeRiseGains = 0.02;
constexpr std::int8_t kLargeRocks[] = {0, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6};
constexpr int kStrongHit = 30, kCrackSteps = 5, kStoneAt = 46, kLargeGone = 74;

// The door on its side, by eye, as nobody has seen it in use: it opens with the hatch of the deck already open, as its pictures have it, two steps for each.
constexpr int kDoorAt = 10, kDoorOpen = 7, kDoorSteps = kDoorOpen * 2, kMineOut = 20, kDoorCloses = 44, kMostMines = 2;
constexpr int kMineX = 12, kMineDown = 24, kMineDrops = 18;
constexpr double kMineSinks = 1.7;
constexpr std::uint32_t kMineMark = 0x60u, kMineBoat = 0x62u, kMineDrop = 0x64u, kOfABoat = 0x50B6u, kMineDepth = 0xE0EFu, kMinePriority = 1u;  // In the mine's data, which the game uses up to +0x2C.

// The balls. Spread: they slow down evenly to their column, going up a little, and all start up or down at once, so many steps after the first one was
// thrown. Over the soldier: up at once, a wait, sideways to the soldier, another, and off.
constexpr int kSpreadSlows = 50, kSpreadGoes = 53, kSpreadRise = 10, kSpreadRises = 30;
constexpr double kSpreadSpeed = 4.6, kSpreadGains = 0.5;
constexpr int kOverRises = 5, kOverWaits = 21, kOverSpeed = 4, kOverStops = 13;
constexpr int kBallLasts = 330, kBallGone = 200;

// Where the ROM has nothing, past what bradley.cpp writes: what each is hit in, up more, looking to the left, and what a torpedo and a ball hit. With more than
// one box the first is what holds them all, by which the game puts it in its grid, and only the ones after it are compared with a shot (0x0805DD46).
constexpr std::uint32_t kOurs = 0x087D8200u, kRomBase = 0x08000000u, kSmallBox = kOurs, kLargeBox = kOurs + 0x28u, kTorpedoHits = kOurs + 0x50u, kBallHits = kOurs + 0x68u, kTorpedoBox = kOurs + 0x80u;
constexpr std::int16_t kWritten[] = {2, 2, 0, 0, 0, 0, -34, -24, 68, 54, -34, -24, 68, 40, -15, 16, 24, 14, -32768, -32768,  // The first word is what it is made of: metal.
                                     2, 2, 0, 0, 0, 0, -78, -36, 150, 70, -78, -36, 150, 44, -22, 8, 54, 26, -32768, -32768,
                                     -10, -6, 20, 12, 9, 0x0109, 20, 0, -32768, -32768, -32768, -32768,  // Of the class and kind of a tank's shell.
                                     -6, -6, 12, 12, 9, 0x0109, 20, 0, -32768, -32768, -32768, -32768,
                                     4, 4, 0, 0, 0, 0, -14, -9, 28, 18, -32768, -32768};  // Made as a shell is.

// What of them keeps off the rock, from the middle, with up more. Less than their pictures: the rock may cover the ends of the tower and the keel, as it
// covers the large one's hull in the clip.
const std::vector<std::array<int, 2>> kSmallEdge = {{-32, -4}, {-24, 6}, {-8, 15}, {10, 10}, {32, 4}, {32, -10}, {12, -14}, {-12, -14}};
const std::vector<std::array<int, 2>> kLargeEdge = {{-70, 6}, {-50, -8}, {-20, -12}, {20, -12}, {50, -8}, {70, -2}, {48, 8}, {30, 20}, {0, 20}, {-40, 8}};

// ----- The mine.
constexpr std::uint32_t kMineWaits = 0x080627B4u, kMineWaiting = 0x080627D0u, kMineStops = 0x08062928u, kMineMoves = 0x080629E4u, kMapRead = 0x08000F64u, kMovingActor = 0x030045B8u, kMineType = 0xCDu;
constexpr std::uint32_t kMineSpeed = 0u, kMineLeft = 0x1Cu, kMinePause = 0x1Eu, kMineGoes = 0x20u, kMineTimes = 0x22u;
constexpr int kMineLife = 20, kMineFar = 170;
constexpr std::uint32_t kArcadeMineSpeed = 0x21900u, kArcadeMinePause = 18u, kArcadeMineGoes = 20u, kArcadeMineTimes = 9u;  // 2.1 pixels a step for 20 steps, and it takes some 20 to stop.
constexpr std::int32_t kMineIsStill = 0x100;  // In 65536ths of a pixel a step.
const std::vector<std::array<int, 2>> kMineEdge = {{-9, 0}, {-6, 7}, {0, 9}, {6, 7}, {9, 0}, {6, -7}, {0, -9}, {-6, -7}};

msa::Sheet g_small, g_large, g_gray, g_bubbles;  // The last one is the Slug Mariner's.
bool g_has_small = false, g_has_large = false, g_has_gray = false, g_has_bubbles = false, g_log = false;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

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

std::uint32_t data_of(std::uint32_t actor) { return msa::read32(actor + kData); }
int get(std::uint32_t actor, std::uint32_t what) { return s16(data_of(actor) + what); }
void set(std::uint32_t actor, std::uint32_t what, int value) { write16(data_of(actor) + what, static_cast<std::uint32_t>(value)); }
double speed(std::uint32_t actor, std::uint32_t what) { return get(actor, what) / 256.0; }
void set_speed(std::uint32_t actor, std::uint32_t what, double value) { set(actor, what, static_cast<int>(std::lround(value * 256.0))); }
int x_of(std::uint32_t actor) { return s16(msa::read32(actor + kBody) + kBodyX); }
int y_of(std::uint32_t actor) { return s16(msa::read32(actor + kBody) + kBodyY); }
double exact(std::uint32_t actor, std::uint32_t place) { return static_cast<std::int32_t>(msa::read32(msa::read32(actor + kBody) + place)) / 65536.0; }
bool to_the_right(std::uint32_t actor) { return (msa::read8(actor + kFlip) & kLooksRight) != 0u; }
int way_of(std::uint32_t actor) { return to_the_right(actor) ? 1 : -1; }
bool ours(std::uint32_t actor) { return msa::actor_number(actor) >= 0 && msa::read16(data_of(actor) + kMark) == kMarked; }
std::uint32_t type_of(std::uint32_t actor) { return msa::read16(actor + kType); }
int sign(double value) { return value < 0.0 ? -1 : 1; }
double nearer(double from, double to, double by) { return from + std::clamp(to - from, -by, by); }
std::uint32_t chance(std::uint32_t actor, std::uint32_t salt) {
    std::uint32_t number = (msa::sheet_chance(actor) + salt * 0x9E3779B9u) * 0x85EBCA6Bu;
    return (number ^ number >> 15) & 0x7FFFFFFFu;
}

void moves(std::uint32_t actor, double x, double y) {
    const std::uint32_t body = msa::read32(actor + kBody);
    const auto add = [body](std::uint32_t place, double by) { msa::write32(body + place, msa::read32(body + place) + static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(by * 65536.0)))); };
    add(0u, x), add(0x14u, x), add(4u, y), add(0x18u, y);
}

// Where it was a step ago, which is where the game looks for it when something is tested against it (0x0805DDCE), and its own moves keep.
void remembers(std::uint32_t actor) {
    const std::uint32_t body = msa::read32(actor + kBody);
    msa::write32(body + 0x1Cu, msa::read32(body + 0x14u));
    msa::write32(body + 0x20u, msa::read32(body + 0x18u));
}

void goes_to(std::uint32_t actor, double x, double y) { moves(actor, x - exact(actor, 0x14u), y - exact(actor, 0x18u)); }

void sounds(const char* name, std::uint32_t song) {
    if (!msa::feature_on("arcade_sounds") || !msa::play_sound(name)) guest_call(kSong, song);
}

void does(std::uint32_t actor, std::uint32_t what) {
    set(actor, kDoes, static_cast<int>(what));
    set(actor, kStep, 0);
    if (g_log) std::fprintf(stderr, "[subs] step %u: %08X type %02X goes on to %u at %d,%d, life %d\n", msa::read16(kSteps), actor, type_of(actor), what, x_of(actor), y_of(actor), s16(actor + kLife));
}

constexpr int kSwimmerMiddle = 26;

// The soldier it goes for (targets.cpp), and the middle of them or of what they ride. 0 with none.
std::uint32_t target_of(std::uint32_t actor, int* x, int* y) {
    const std::uint32_t best = msa::target_of(actor);
    if (best == 0u) return 0u;
    const std::uint32_t rides = msa::soldier_vehicle(best == msa::second_soldier() ? 1 : 0);
    // The Slug Mariner's place is its middle, and a swimmer's their feet.
    *x = x_of(rides != 0u ? rides : best);
    *y = rides != 0u ? y_of(rides) : y_of(best) + kSwimmerMiddle;
    return best;
}

void view_middle(int* left, int* middle, int* right) {
    msa::view_sides(left, right);
    *middle = (*left + *right) / 2;
}

void begin(std::uint32_t actor, std::uint32_t depth) {
    for (std::uint32_t at = kDoes; at <= kTimes; at += 2u) set(actor, at, 0);
    write16(data_of(actor) + kMark, kMarked);
    msa::write32(actor + kTable, kAnyAnimations);
    msa::write32(actor + kFrames, kAnyFrames);
    guest_call(kAnimation, actor, msa::read32(kAnyAnimations + 4u) + kPastTheBox, 0x100u);
    write8(actor + kPriority, kPriorityBehind);
    write16(actor + kDepth, depth);
    write16(actor + kDepthNow, depth);
    msa::write32(actor + kBox, 0u);
}

void explosion(std::uint32_t from, std::uint32_t kind, int x, int up) {
    const std::uint32_t made = guest_call(kNew, from, kind, 0x30u);
    if (made != kNoActor) guest_call(kPlaced, from, made, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(up));
}

// Bubbles and pieces, at a place from it for one that looks to the left.
void effect(std::uint32_t from, msa::Sheet& sheet, const char* set, int x, int up, int steps_a_frame, std::uint32_t depth = kBubbleDepth) {
    const bool right = to_the_right(from);
    msa::sheet_effect(sheet, set, x_of(from) + (right ? -x : x), y_of(from) + up, static_cast<int>(kPriorityBehind), depth, steps_a_frame, true, right);
}

// The Slug Mariner's, whose sheet looks to the right.
void bubbles(std::uint32_t from, const char* set, int behind, int up, bool mirrored) {
    if (g_has_bubbles) msa::sheet_effect(g_bubbles, set, x_of(from) - way_of(from) * behind, y_of(from) + up, static_cast<int>(kPriorityBehind), kBubbleDepth, 2, true, mirrored);
}

// Along the rock, or through it if it came in where there is nothing else.
void moves_around(std::uint32_t actor, const std::vector<std::array<int, 2>>& edge, double vx, double vy) {
    const double x = exact(actor, 0x14u), y = exact(actor, 0x18u);
    double push_x = 0.0, push_y = 0.0;
    msa::moves_by_rock(edge, x, y, &push_x, &push_y);
    if (push_x != 0.0 || push_y != 0.0) return moves(actor, std::clamp(push_x, -1.5, 1.5), std::clamp(push_y, -1.5, 1.5));
    double to_x = vx, to_y = vy;
    msa::moves_by_rock(edge, x, y, &to_x, &to_y);
    if (to_x == vx && to_y == vy) return moves(actor, vx, vy);
    set_speed(actor, kSpeedX, to_x);
    set_speed(actor, kSpeedY, std::clamp(to_y, -kClimbSpeed, kClimbSpeed));
    moves(actor, to_x, std::clamp(to_y, -2.0, 2.0));
}

bool is_far(std::uint32_t actor) {
    int left = 0, middle = 0, right = 0, x = 0, y = 0;
    view_middle(&left, &middle, &right);
    return std::abs(x_of(actor) - middle) > kFarX || (target_of(actor, &x, &y) != 0u && std::abs(y_of(actor) - y) > kFarY);
}

// It comes in by a side of the view, whole: whoever made it put its middle right past it.
void starts_out(std::uint32_t actor, int out) {
    int left = 0, middle = 0, right = 0;
    view_middle(&left, &middle, &right);
    const int x = x_of(actor);
    if (x > right - 12 && x < right + out) moves(actor, right + out - x, 0.0);
    if (x < left + 12 && x > left - out) moves(actor, left - out - x, 0.0);
}

// Its hits, between its steps: with a box as it draws it would cast a shadow of the frame it plays. True if one has taken the last of its life.
bool takes_hits(std::uint32_t actor, std::uint32_t box, std::size_t rocks, int hard) {
    msa::write32(actor + kBox, box);
    guest_call(kTakesHits, actor);
    write8(actor + kHitKind, 0u);
    const int life = s16(actor + kLife), lost = get(actor, kLifeWas) - life;
    set(actor, kLifeWas, life);
    if (lost >= hard && get(actor, kShaken) == 0) set(actor, kShaken, static_cast<int>(rocks));
    return (msa::read8(actor + kDeadByte) & kIsDead) != 0u;
}

void is_beaten(std::uint32_t actor, std::uint32_t next) {
    msa::write32(actor + kBox, 0u);
    write8(actor + kFlash, 0xFFu);
    set(actor, kShaken, 0);
    guest_call(kLeavesGroup, actor);
    does(actor, next);
}

// ----- The small one.

// Away from the others of its kind, or two that come one after the other end up as one.
void keeps_apart(std::uint32_t sub, double* vx, double* vy) {
    for (int number = 0; number < msa::actors_made(); ++number) {
        const std::uint32_t other = msa::actor_at(number);
        if (other == sub || msa::read32(other + kState) != (kSmall | 1u) || !ours(other) || get(other, kDoes) == static_cast<int>(kFallsApart)) continue;
        const int off_x = x_of(sub) - x_of(other), off_y = y_of(sub) - y_of(other);
        if (std::abs(off_x) >= kApartX || std::abs(off_y) >= kApartY) continue;
        const int first = sub < other ? -1 : 1;
        *vx += (off_x != 0 ? sign(off_x) : first) * 0.7;
        *vy += (off_y != 0 ? sign(off_y) : first) * 0.9;
    }
}

void launches(std::uint32_t sub) {
    const std::uint32_t made = guest_call(kNew, sub, kTorpedo | 1u, 0x20u);
    sounds(kTorpedoLeaves, kTorpedoSound);
    effect(sub, g_small, "launch", -kTubeAhead, -kTubeDown, 1);
    if (made == kNoActor || msa::actor_number(made) < 0) return;
    guest_call(kPlaced, sub, made, static_cast<std::uint32_t>(-kTubeAhead), static_cast<std::uint32_t>(-kTubeDown));
    write16(made + kType, kTorpedoType);
    begin(made, kShotDepth);
    write16(made + kLife, kTorpedoLife);
    write8(made + kFlash, 0xFFu);
    set(made, kLifeWas, kTorpedoLife);
    set(made, kHomeX, x_of(made));
    set(made, kHomeY, y_of(made));
}

void small_alive(std::uint32_t sub) {
    const std::uint32_t doing = static_cast<std::uint32_t>(get(sub, kDoes));
    const int step = get(sub, kStep), way = way_of(sub);
    set(sub, kStep, std::min(step + 1, 30000));
    if (get(sub, kShaken) != 0) set(sub, kShaken, get(sub, kShaken) - 1);
    int px = x_of(sub) + way * kStation, py = y_of(sub);
    const bool someone = target_of(sub, &px, &py) != 0u;
    int left = 0, middle = 0, right = 0;
    view_middle(&left, &middle, &right);
    const int x = x_of(sub), ahead = (px - x) * way;
    const bool in_view = x > left - 10 && x < right + 10;
    double vx = speed(sub, kSpeedX), vy = speed(sub, kSpeedY), want_x = 0.0, gains = 0.12;
    // How high or low of the soldier it goes: another place every second and a half.
    if (step % 45 == 0) set(sub, kWantY, static_cast<int>(chance(sub, 1u) % 57u) - 28);
    const double want_y = std::clamp((py + get(sub, kWantY) - y_of(sub)) / 16.0, -kClimbSpeed, kClimbSpeed);
    switch (doing) {
        case kHovers: {
            if (ahead < -16 && step > 6) {
                does(sub, kTurns);
                break;
            }
            const double off = px - way * (kStation - get(sub, kWantX)) - x;
            want_x = std::clamp(off / 16.0, -kPassSpeed, kPassSpeed);
            const int wait = get(sub, kWait), volley = get(sub, kVolley);
            if (volley == 0) {
                if (wait > 0) {
                    set(sub, kWait, wait - 1);
                } else if (someone && in_view && ahead > 30) {
                    if (get(sub, kVolleys) >= 1 + static_cast<int>(chance(sub, 2u) % 2u)) {
                        set(sub, kVolleys, 0);
                        does(sub, kPasses);
                        break;
                    }
                    set(sub, kVolley, 1);
                    effect(sub, g_small, "breath", 0, 0, 1);
                }
                break;
            }
            const int since = volley - 1 - kBreath;
            if (since >= 0 && since % kTorpedoEvery == 0) launches(sub);
            set(sub, kVolley, volley + 1);
            if (since >= (kTorpedoes - 1) * kTorpedoEvery) {
                set(sub, kVolley, 0);
                set(sub, kVolleys, get(sub, kVolleys) + 1);
                set(sub, kWait, (chance(sub, 3u) % 2u == 0u ? kBeforePass : kBetweenVolleys) - (kTorpedoes - 1) * kTorpedoEvery - kBreath);
            }
            break;
        }
        case kPasses: {
            want_x = way * kPassSpeed;
            const bool stuck = step > 20 && std::fabs(vx) < 0.4, at_the_side = way < 0 ? x < left + 24 : x > right - 24;
            if (ahead < -kPastBy || (ahead < -20 && at_the_side) || stuck) does(sub, kTurns);
            break;
        }
        default:  // Turning, going on by its own weight.
            gains = 0.06;
            if (step + 1 < kTurnFrames * kStepsATurn) break;
            write8(sub + kFlip, msa::read8(sub + kFlip) ^ kLooksRight);
            set(sub, kWait, kAfterTurn);
            does(sub, kHovers);
            set(sub, kStep, 1);
            break;
    }
    double wants_y = want_y;
    keeps_apart(sub, &want_x, &wants_y);
    vx = nearer(vx, want_x, gains);
    vy = nearer(vy, wants_y, 0.06);
    set_speed(sub, kSpeedX, vx);
    set_speed(sub, kSpeedY, vy);
    // Its nose follows, a picture every few steps.
    if (msa::read16(kSteps) % kStepsAPitch == 0u) {
        const int to = std::fabs(vy) < 0.2 ? 0 : sign(vy) * kPitches, now = get(sub, kPitch);
        set(sub, kPitch, now + std::clamp(to - now, -1, 1));
    }
    moves_around(sub, kSmallEdge, vx, vy);
    // Held by the rock on its way out to its place, it settles for a nearer one, or it stays in a corner of it.
    const bool held = std::fabs(vx) > 0.05 && std::fabs(speed(sub, kSpeedX)) < std::fabs(vx) / 2.0;
    set(sub, kWantX, held ? std::min(get(sub, kWantX) + 4, kNearerBy) : std::max(get(sub, kWantX) - (step % 8 == 0 ? 1 : 0), 0));
    const int churned = get(sub, kChurned) + 1;
    set(sub, kChurned, churned % kChurnEvery);
    if (churned == kChurnEvery && doing != kTurns) bubbles(sub, "churn", 38, -10, !to_the_right(sub));
}

void small_breaks(std::uint32_t sub) {
    constexpr int kBlasts[][3] = {{4, -16, -34}, {7, -7, 8}, {8, 20, -22}};
    const int step = get(sub, kStep);
    set(sub, kStep, step + 1);
    for (const auto& blast : kBlasts)
        if (step == blast[0]) explosion(sub, kBigExplosion, blast[1], blast[2]);
    if (step == kSmallSoundAt) sounds(kSmallBreaks, kWreckSound);
    if (step == static_cast<int>(std::size(kFalling)))
        for (int piece = 0; piece < kPieces; ++piece) effect(sub, g_small, ("deb" + std::to_string(piece)).c_str(), 0, 0, 1, kSubDepth - 0x10u);
    if (step >= kSmallGone) msa::write32(sub + kState, kBeaten);
}

bool small_step(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t sub = cpu->R[0];
    if (!g_has_small || type_of(sub) != kSmallType) return false;
    if (!ours(sub)) {
        begin(sub, kSubDepth);
        write16(sub + kLife, kSmallLife);
        write8(sub + kFlash, 0u);
        set(sub, kLifeWas, kSmallLife);
        starts_out(sub, kSmallOut);
        int x = x_of(sub), y = 0;
        target_of(sub, &x, &y);
        write8(sub + kFlip, (msa::read8(sub + kFlip) & ~kLooksRight) | (x > x_of(sub) ? kLooksRight : 0u));
        set(sub, kWait, kFirstWait + static_cast<int>(chance(sub, 11u) % 24u));
        does(sub, kHovers);
    }
    msa::write32(sub + kBox, 0u);
    remembers(sub);
    if (get(sub, kDoes) == static_cast<int>(kFallsApart)) {
        small_breaks(sub);
        guest_call(kAnimates, sub);
    } else {
        small_alive(sub);
        guest_call(kAnimates, sub);
        if (is_far(sub)) {
            guest_call(kRemove, sub);
        } else if (takes_hits(sub, kSmallBox, std::size(kRocks), 1)) {
            is_beaten(sub, kFallsApart);
        }
    }
    msa::guest_return(cpu);
    return true;
}

// ----- Its torpedo.

bool torpedo_step(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t torpedo = cpu->R[0];
    if (!g_has_small || !ours(torpedo)) return false;
    msa::write32(torpedo + kBox, 0u);
    remembers(torpedo);
    const int step = get(torpedo, kStep), way = way_of(torpedo);
    set(torpedo, kStep, step + 1);
    const std::uint32_t doing = static_cast<std::uint32_t>(get(torpedo, kDoes));
    int picture = get(torpedo, kPitch), px = 0, py = 0;
    double vx = speed(torpedo, kSpeedX), vy = speed(torpedo, kSpeedY);
    if (step < kSinks) {
        goes_to(torpedo, get(torpedo, kHomeX) + way * kSinksAhead[step], get(torpedo, kHomeY) - kSinksDown[step]);
        picture = kSinksPicture[std::min(step, static_cast<int>(std::size(kSinksPicture)) - 1)];
    } else if (doing == kSinking) {
        // As it lights it looks at where the soldier is, once: so much up or down to that side, or ahead if they are at about its height or it is past them.
        const int off = target_of(torpedo, &px, &py) != 0u && (px - x_of(torpedo)) * way > 0 ? py - y_of(torpedo) : 0;
        set(torpedo, kWantY, y_of(torpedo) + sign(off) * kMostClimb);
        set(torpedo, kDoes, static_cast<int>(std::abs(off) <= kSameHeight ? kRunning : kClimbing));
        vx = 1.0, vy = 0.0;
        moves(torpedo, way * vx, 0.0);
    } else if (doing == kClimbing) {
        const double off = get(torpedo, kWantY) - exact(torpedo, 0x18u);
        vy = nearer(vy, sign(off) * kTorpedoClimbs, kTorpedoClimbGains);
        picture += std::clamp((off > 0.0 ? 0 : kLastPicture) - picture, -1, 1);
        if (std::fabs(off) <= std::fabs(vy) * 3.0 || step > kSinks + 110) set(torpedo, kDoes, static_cast<int>(kRunning));
        moves(torpedo, way * vx, vy);
    } else {
        vx = std::min(kTorpedoRuns, vx + kTorpedoGains);
        vy *= 0.72;
        if (step % 2 == 0) picture += std::clamp(kLevelPicture - picture, -1, 1);
        moves(torpedo, way * vx, vy);
    }
    set_speed(torpedo, kSpeedX, vx);
    set_speed(torpedo, kSpeedY, vy);
    set(torpedo, kPitch, picture);
    if (step >= 10 && step % (step < kSinks ? 8 : 4) == 0) bubbles(torpedo, "puff", kPuffBehind, 0, to_the_right(torpedo));
    guest_call(kAnimates, torpedo);
    // Sinking it hurts nobody: who is close to the sub is safe from it (the wiki's word, and in the clip they go off under the player).
    const bool hits = step >= kSinks && (guest_call(kAttacks, torpedo, kTorpedoHits) & 0xFFFFu) != 0u;
    if (hits || (step >= kCanBeShotAt && takes_hits(torpedo, kTorpedoBox, 0u, kTorpedoLife * 100)) || (step > 6 && msa::rock_at(x_of(torpedo) + way * 8, y_of(torpedo))) || step > kTorpedoLasts) guest_call(kShellEnds, torpedo);
    else if (is_far(torpedo)) guest_call(kRemove, torpedo);
    msa::guest_return(cpu);
    return true;
}

// ----- The large one.

bool is_gray(std::uint32_t boat) { return g_has_gray && get(boat, kModel) == 1; }
int whole_life(std::uint32_t boat) { return is_gray(boat) ? kGrayLife : kLargeLife; }
int hurt_life(std::uint32_t boat) { return whole_life(boat) * kHurtPart / 100; }
int balls_of(std::uint32_t boat) { return !is_gray(boat) ? kRedBalls : get(boat, kKind) == static_cast<int>(kSpread) ? kGraySpread : kGrayOver; }

void throws(std::uint32_t boat, int which) {
    const std::uint32_t attack = static_cast<std::uint32_t>(get(boat, kKind));
    const std::uint32_t made = guest_call(kNew, boat, kBall | 1u, 0x20u);
    sounds(kBallLeaves, kBallSound);
    if (made == kNoActor || msa::actor_number(made) < 0) return;
    guest_call(kPlaced, boat, made, static_cast<std::uint32_t>(kBallX), static_cast<std::uint32_t>(kBallUp));
    write16(made + kType, kShotType);
    begin(made, kShotDepth);
    set(made, kKind, static_cast<int>(attack));
    set(made, kHomeX, x_of(made));
    set(made, kHomeY, y_of(made));
    if (attack != kSpread) return;
    int left = 0, middle = 0, right = 0;
    view_middle(&left, &middle, &right);
    // All four go by where the first one left from, so that they go the same way.
    if (which == 0) set(boat, kLast, y_of(made));
    set(made, kLast, get(boat, kLast));
    const int column = (get(boat, kOrder) >> (which * 3) & 7) * 2 - (balls_of(boat) - 1);  // In halves of what there is between two.
    set(made, kWantX, middle + column * kBetweenColumns / 2 + static_cast<int>(chance(made, 4u) % (2u * kColumnShakes + 1u)) - kColumnShakes);
    set(made, kWait, kSpreadGoes - (kSpreadAt[which] - kSpreadAt[0]));
}

int mines_of(std::uint32_t boat) {
    int count = 0;
    for (int number = 0; number < msa::actors_made(); ++number) {
        const std::uint32_t mine = msa::actor_at(number);
        if (type_of(mine) == kMineType && msa::read32(mine + kState) != kFreeActor && msa::read16(data_of(mine) + kMineMark) == kOfABoat && get(mine, kMineBoat) == msa::actor_number(boat)) ++count;
    }
    return count;
}

// It drops out of the hull, behind it, and from there on it is a mine as the others.
void lets_a_mine_out(std::uint32_t boat) {
    const std::uint32_t mine = msa::spawn_enemy(kMineType, x_of(boat) - way_of(boat) * kMineX, y_of(boat) - kMineDown);
    if (mine == 0u || mine == kNoActor || msa::actor_number(mine) < 0) return;
    write16(data_of(mine) + kMineMark, kOfABoat);
    set(mine, kMineBoat, msa::actor_number(boat));
    set(mine, kMineDrop, kMineDrops);
    effect(boat, g_large, "out", 0, 0, 2);
    if (g_log) std::fprintf(stderr, "[subs] step %u: %08X lets a mine out, %08X\n", msa::read16(kSteps), boat, mine);
}

void door_goes_on(std::uint32_t boat) {
    const int step = get(boat, kDoor);
    if (step == 0) return;
    set(boat, kDoor, step + 1 >= kDoorCloses + kDoorSteps ? 0 : step + 1);
    if (step == kDoorSteps - 4) {
        effect(boat, g_large, "door", 0, 0, 2);
        effect(boat, g_large, "fardoor", 0, 0, 2);
    }
    if (step == kMineOut) lets_a_mine_out(boat);
}

// How far open it is, from 0 to 7.
int door_of(std::uint32_t boat) {
    const int step = get(boat, kDoor);
    return step < kDoorCloses ? std::min(step / 2, kDoorOpen) : std::max(0, kDoorOpen - (step - kDoorCloses) / 2);
}

void attacks(std::uint32_t boat) {
    const int clock = get(boat, kClock);
    set(boat, kClock, clock + 1);
    if (clock < 0) return;
    if (clock == 0) {
        set(boat, kKind, static_cast<int>(chance(boat, 5u) % 3u == 0u ? kOverYou : kSpread));
        int order[kMostBalls] = {0, 1, 2, 3, 4}, all = 0;
        for (int i = balls_of(boat) - 1; i > 0; --i) std::swap(order[i], order[chance(boat, 6u + static_cast<std::uint32_t>(i)) % static_cast<std::uint32_t>(i + 1)]);
        for (int i = 0; i < balls_of(boat); ++i) all |= order[i] << (i * 3);
        set(boat, kTimes, (get(boat, kTimes) + 1) % 1000);
        set(boat, kOrder, all);
        effect(boat, g_large, "puff", 0, 0, 1);
    }
    if (clock == kDoorAt && get(boat, kHasMines) == 1 && get(boat, kDoor) == 0 && get(boat, kTimes) % 2 == 1 && mines_of(boat) < kMostMines) set(boat, kDoor, 1);
    const int* const at = get(boat, kKind) == static_cast<int>(kSpread) ? kSpreadAt : kOverAt;
    const int balls = balls_of(boat);
    for (int i = 0; i < balls; ++i) {
        if (clock == at[i] - 1) effect(boat, g_large, "splash", 0, 0, 1);
        if (clock == at[i]) throws(boat, i);
    }
    // How far open the hatch is, from 0 to 8.
    const int closes = at[balls - 1] + kClosesAfter;
    set(boat, kHatch, clock < closes ? std::min(clock, kHatchSteps) : std::max(0, closes + kHatchSteps - clock));
    if (clock + 1 >= (s16(boat + kLife) < hurt_life(boat) ? kHurtPeriod : kPeriod)) set(boat, kClock, 0);
}

// ----- What it stops. Its hull by the picture of it, from the first to the last pixel of each column, a little in: nobody goes through it, and it stops at who is
// in its way (the player's word of 2026-12-24). The bow is thicker than drawn, as whoever comes at it is an outline of points some 3 apart, which would let its tip in.
constexpr int kHullIn = 1, kHullLeast = 8;
struct Hull {
    int left = 0;
    std::vector<std::array<int, 2>> rows;  // Of each column, from its middle, up more: the lowest and the highest.
};
const Hull& hull_of_large() {
    static Hull s_hull;
    if (!s_hull.rows.empty()) return s_hull;
    const msa::SheetCel* const cel = msa::sheet_cel(g_large, "idle", 0);
    if (cel == nullptr) return s_hull;
    std::vector<std::array<int, 2>> whole;
    for (int column = 0; column < cel->width; ++column) {
        int low = 0, high = -1;
        for (int row = 0; row < cel->height; ++row) {
            if (cel->pixels[0][static_cast<std::size_t>(row) * static_cast<std::size_t>(cel->width) + static_cast<std::size_t>(column)] == 0u) continue;
            low = -(cel->top + row);
            if (high < low) high = low;
        }
        whole.push_back({low + kHullIn, high - kHullIn});
    }
    s_hull.left = cel->left + kHullIn;
    for (int column = kHullIn; column + kHullIn < cel->width; ++column) {
        std::array<int, 2> rows = whole[static_cast<std::size_t>(column)];
        for (int by = -kHullIn; by <= kHullIn; ++by) {
            const auto& next = whole[static_cast<std::size_t>(column + by)];
            rows = {std::max(rows[0], next[0]), std::min(rows[1], next[1])};
        }
        if (const int thin = kHullLeast - (rows[1] - rows[0]); thin > 0) rows = {rows[0] - thin / 2, rows[1] + thin - thin / 2};
        s_hull.rows.push_back(rows);
    }
    return s_hull;
}

bool in_hull(int from_x, int from_y, bool right, int x, int y) {
    const Hull& hull = hull_of_large();
    const int column = (right ? from_x - x : x - from_x) - hull.left;
    if (column < 0 || column >= static_cast<int>(hull.rows.size())) return false;
    const auto& rows = hull.rows[static_cast<std::size_t>(column)];
    return y - from_y >= rows[0] && y - from_y <= rows[1];
}

struct Solid {
    int x, y;
    bool right;
};
std::vector<Solid> g_solid;

// It stops at who is in its way. Whoever ends up in it anyway, as by getting out of what they ride, is moved out by their own step.
void stops_at_soldiers(std::uint32_t boat, double* vx, double* vy) {
    const double x = exact(boat, 0x14u), y = exact(boat, 0x18u);
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t soldier = msa::soldier_playing(who), rides = soldier != 0u ? msa::soldier_vehicle(who) : 0u;
        if (soldier == 0u) continue;
        const std::uint32_t one = rides != 0u ? rides : soldier;
        const int px = x_of(one), py = y_of(one), middle = rides != 0u ? py : py + kSwimmerMiddle;
        const std::vector<std::array<int, 2>>& edge = rides != 0u ? msa::mariner_edge(px, py) : msa::swimmer_edge();
        const auto touches = [&](double to_x, double to_y) {
            return std::any_of(edge.begin(), edge.end(), [&](const std::array<int, 2>& point) {
                return in_hull(static_cast<int>(std::floor(to_x)), static_cast<int>(std::floor(to_y)), to_the_right(boat), px + point[0], py + point[1]);
            });
        };
        if (*vx * (px - x) > 0.0 && touches(x + *vx, y)) *vx = 0.0;
        if (*vy * (middle - y) > 0.0 && touches(x + *vx, y + *vy)) *vy = 0.0;
    }
}

void large_alive(std::uint32_t boat) {
    const int step = get(boat, kStep);
    set(boat, kStep, std::min(step + 1, 30000));
    if (get(boat, kShaken) != 0) set(boat, kShaken, get(boat, kShaken) - 1);
    int left = 0, middle = 0, right = 0;
    view_middle(&left, &middle, &right);
    const int home = get(boat, kHomeX), x = x_of(boat);
    int least = std::max(left + kLargeRoom, home - kFromHome), most = std::min(right - kLargeRoom, home + kFromHome);
    if (least > most) least = most = std::clamp(home, std::min(least, most), std::max(least, most));
    const int rest = get(boat, kRest);
    double vx = speed(boat, kSpeedX), vy = speed(boat, kSpeedY);
    if (rest == 1 || step == 0) {
        set(boat, kWantX, least + static_cast<int>(chance(boat, 8u) % static_cast<std::uint32_t>(most - least + 1)));
        set(boat, kWantY, get(boat, kHomeY) + static_cast<int>(chance(boat, 9u) % 33u) - 16);
    }
    if (rest > 0) set(boat, kRest, rest - 1);
    // It goes with the view, as the soldier goes on.
    const double off = std::clamp(get(boat, kWantX), least, most) - x, off_y = get(boat, kWantY) - y_of(boat);
    vx = nearer(vx, std::fabs(off) < 1.5 ? 0.0 : sign(off) * std::min(kLargeSpeed, std::sqrt(2.0 * kLargeGains * std::fabs(off))), kLargeGains);
    vy = nearer(vy, std::fabs(off_y) < 1.0 ? 0.0 : sign(off_y) * std::min(kLargeRises, std::sqrt(2.0 * kLargeRiseGains * std::fabs(off_y))), kLargeRiseGains);
    if (rest == 0 && std::fabs(off) < 4.0) set(boat, kRest, 60 + static_cast<int>(chance(boat, 10u) % 50u));
    const bool was_going = std::fabs(vx) > 0.05;
    stops_at_soldiers(boat, &vx, &vy);
    set_speed(boat, kSpeedX, vx);
    set_speed(boat, kSpeedY, vy);
    moves_around(boat, kLargeEdge, vx, vy);
    // Against the rock or a soldier it goes somewhere else.
    if (rest == 0 && std::fabs(off) >= 4.0 && speed(boat, kSpeedX) == 0.0 && was_going) set(boat, kRest, 20);
    if (std::abs(x - middle) < kAwakeX) attacks(boat);
    door_goes_on(boat);
    const int churned = get(boat, kChurned) + 1;
    set(boat, kChurned, churned % kChurnEvery);
    if (churned == kChurnEvery && std::fabs(vx) > 0.8) bubbles(boat, "churn", 78, -20, !to_the_right(boat));
}

void large_breaks(std::uint32_t boat) {
    const int step = get(boat, kStep);
    set(boat, kStep, step + 1);
    if (get(boat, kDoes) == static_cast<int>(kCracks)) {
        if (step + 1 < kCrackSteps) return;
        for (const char* const half : {"stern", "bow", "bones"}) effect(boat, is_gray(boat) ? g_gray : g_large, half, 0, 0, 1, kSubDepth);
        return does(boat, kSinksApart);
    }
    // At the break, and then each half as it goes to pieces on the bottom.
    constexpr int kBlasts[][3] = {{0, -14, -40}, {3, -26, -26}, {7, -4, -24}, {kStoneAt - 4, 34, -72}, {kStoneAt - 2, -52, -84}, {kStoneAt + 2, 12, -80}, {kStoneAt + 5, 54, -80}};
    for (const auto& blast : kBlasts)
        if (step == blast[0]) explosion(boat, kBigExplosion, blast[1], blast[2]);
    if (step == kStoneAt - 4) sounds(kLargeEnds, kWreckSound);
    if (step >= kLargeGone) msa::write32(boat + kState, kBeaten);
}

bool large_step(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t boat = cpu->R[0];
    if (!g_has_large || type_of(boat) != kLargeType) return false;
    // The game's own of this type brings a row of Marksnells, and says how many: helicopters.cpp.
    if (!ours(boat) && msa::read16(data_of(boat) + kHowMany) != 0u) return false;
    if (!ours(boat)) {
        begin(boat, kSubDepth);
        write16(boat + kLife, static_cast<std::uint32_t>(whole_life(boat)));
        write8(boat + kFlash, 0u);
        set(boat, kLifeWas, whole_life(boat));
        set(boat, kHomeX, x_of(boat));
        set(boat, kHomeY, y_of(boat));
        starts_out(boat, kLargeOut);
        set(boat, kClock, kFirstClock);
        does(boat, kFloats);
    }
    msa::write32(boat + kBox, 0u);
    remembers(boat);
    if (get(boat, kDoes) != static_cast<int>(kFloats)) {
        large_breaks(boat);
        guest_call(kAnimates, boat);
    } else {
        large_alive(boat);
        guest_call(kAnimates, boat);
        if (is_far(boat)) {
            guest_call(kRemove, boat);
        } else if (takes_hits(boat, kLargeBox, std::size(kLargeRocks), kStrongHit)) {
            is_beaten(boat, kCracks);
            sounds(kLargeSplits, kWreckSound);
        }
    }
    msa::guest_return(cpu);
    return true;
}

// ----- Its balls.

bool ball_step(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t ball = cpu->R[0];
    if (!g_has_large || !ours(ball)) return false;
    remembers(ball);
    const int step = get(ball, kStep);
    set(ball, kStep, step + 1);
    int px = x_of(ball), py = y_of(ball) + 100;
    const bool someone = target_of(ball, &px, &py) != 0u;
    double vy = speed(ball, kSpeedY);
    if (get(ball, kKind) == static_cast<int>(kSpread)) {
        const double along = std::min(1.0, (step + 1.0) / kSpreadSlows), over = std::min(1.0, (step + 1.0) / kSpreadRises);
        const int x = get(ball, kHomeX), goes = get(ball, kWait);
        const double to_x = x + (get(ball, kWantX) - x) * (1.0 - (1.0 - along) * (1.0 - along));
        double to_y = exact(ball, 0x18u);
        if (step < goes) {
            to_y = get(ball, kHomeY) + kSpreadRise * (1.0 - (1.0 - over) * (1.0 - over));
        } else {
            if (step == goes) set(ball, kPitch, py >= get(ball, kLast) + kSpreadRise ? 1 : -1);
            vy = nearer(vy, get(ball, kPitch) * kSpreadSpeed, kSpreadGains);
            to_y += vy;
        }
        goes_to(ball, to_x, to_y);
    } else if (step < kOverRises) {
        moves(ball, 0.0, kOverSpeed);
    } else if (step >= kOverWaits && get(ball, kWait) == 0) {
        // Until it is over the soldier, or under.
        const int off = someone ? px - x_of(ball) : 0;
        moves(ball, std::clamp(off, -kOverSpeed, kOverSpeed), 0.0);
        if (std::abs(off) <= kOverSpeed) set(ball, kWait, 1);
    } else if (get(ball, kWait) > 0) {
        const int waited = get(ball, kWait);
        if (waited == kOverStops) set(ball, kPitch, py >= y_of(ball) ? 1 : -1);
        if (waited <= kOverStops) set(ball, kWait, waited + 1);
        else moves(ball, 0.0, get(ball, kPitch) * kOverSpeed);
    }
    set_speed(ball, kSpeedY, vy);
    msa::sheet_effect(g_large, msa::read16(kSteps) % 2u == 0u ? "tail0" : "tail1", x_of(ball), y_of(ball), static_cast<int>(kPriorityBehind), kShotDepth - 1u, 1, true);
    guest_call(kAnimates, ball);
    if ((guest_call(kAttacks, ball, kBallHits) & 0xFFFFu) != 0u) guest_call(kShellEnds, ball);
    else if (step > kBallLasts || is_far(ball) || (someone && std::abs(y_of(ball) - py) > kBallGone)) guest_call(kRemove, ball);
    msa::guest_return(cpu);
    return true;
}

// ----- The mine.

// Each time it starts to wait, so a state from before gets it too.
void mine_waits(std::uint32_t) {
    const std::uint32_t mine = g_cpu.R[0], data = data_of(mine);
    if (!msa::arcade_enemies() || type_of(mine) != kMineType) return;
    msa::write32(data + kMineSpeed, kArcadeMineSpeed);
    write16(data + kMinePause, kArcadeMinePause);
    write16(data + kMineGoes, kArcadeMineGoes);
    write16(data + kMineTimes, kArcadeMineTimes);
    if (s16(mine + kLife) > kMineLife) write16(mine + kLife, kMineLife);
}

bool is_mine(std::uint32_t actor) { return msa::actor_number(actor) >= 0 && type_of(actor) == kMineType && msa::arcade_enemies() && msa::is_under_water(); }

// The walls of the map there are for someone 48 wide, well inside of the rock drawn, and the mine blew up against them in open water. It goes by the rock
// drawn, as who swims does, and along it.
void map_word(std::uint32_t) {
    if (g_cpu.R[7] != 0u && is_mine(msa::read32(kMovingActor))) g_cpu.R[7] = 0u;
}

void mine_moves(std::uint32_t) {
    const std::uint32_t mine = g_cpu.R[0], body = msa::read32(mine + kBody);
    if (!is_mine(mine)) return;
    const auto speed_at = [body](std::uint32_t at) { return static_cast<std::int32_t>(msa::read32(body + at)) / 65536.0; };
    const double vx = speed_at(8u), vy = speed_at(0xCu);
    double to_x = vx, to_y = vy;
    msa::moves_by_rock(kMineEdge, exact(mine, 0x14u), exact(mine, 0x18u), &to_x, &to_y);
    if (to_x != vx) msa::write32(body + 8u, static_cast<std::uint32_t>(static_cast<std::int32_t>(to_x * 65536.0)));
    if (to_y != vy) msa::write32(body + 0xCu, static_cast<std::uint32_t>(static_cast<std::int32_t>(to_y * 65536.0)));
}

// The game takes a quarter off its speed each step until there is none, and what is left of one to the right or up, under 4 of 65536, has no quarter:
// that one never moved again.
void mine_stops(std::uint32_t) {
    const std::uint32_t mine = g_cpu.R[0], body = msa::read32(mine + kBody);
    if (!msa::arcade_enemies() || type_of(mine) != kMineType) return;
    for (const std::uint32_t at : {8u, 0xCu})
        if (std::abs(static_cast<std::int32_t>(msa::read32(body + at))) < kMineIsStill) msa::write32(body + at, 0u);
}

// One that a U25U lets out: down, behind the hull, and it looks at nobody until it is out.
void drops(std::uint32_t mine) {
    if (msa::read16(data_of(mine) + kMineMark) != kOfABoat || get(mine, kMineDrop) <= 0) return;
    const int left = get(mine, kMineDrop) - 1;
    set(mine, kMineDrop, left);
    double x = 0.0, y = -kMineSinks * std::min(1.0, (left + 1) / 6.0);
    msa::moves_by_rock(kMineEdge, exact(mine, 0x14u), exact(mine, 0x18u), &x, &y);
    moves(mine, x, y);
    write8(mine + kPriority, left > 0 ? kPriorityBehind : kMinePriority);
    write16(mine + kDepth, left > 0 ? kSubDepth - 1u : kMineDepth);
    write16(mine + kDepthNow, left > 0 ? kSubDepth - 1u : kMineDepth);
    write16(data_of(mine) + kMineLeft, std::max<std::uint32_t>(msa::read16(data_of(mine) + kMineLeft), 2u));
}

// With nobody near it stays, going up and down.
void mine_waiting(std::uint32_t) {
    const std::uint32_t mine = g_cpu.R[0];
    if (type_of(mine) != kMineType) return;
    drops(mine);
    if (!msa::arcade_enemies()) return;
    if (s16(mine + kLife) > kMineLife) write16(mine + kLife, kMineLife);  // The game gives it its life after its first wait has started.
    int x = 0, y = 0;
    if (target_of(mine, &x, &y) != 0u && std::hypot(x - x_of(mine), y - y_of(mine)) <= kMineFar) return;
    write16(data_of(mine) + kMineLeft, std::max<std::uint32_t>(msa::read16(data_of(mine) + kMineLeft), 2u));
}

// ----- Pictures.

const msa::SheetCel* small_cel(std::uint32_t sub) {
    const std::uint32_t doing = static_cast<std::uint32_t>(get(sub, kDoes));
    const int count = static_cast<std::int8_t>(msa::read8(sub + kFlash)), step = std::max(0, get(sub, kStep) - 1), shaken = get(sub, kShaken);
    const bool lit = count >= 0 && (count & 1) != 0;
    if (doing == kFallsApart) return step < static_cast<int>(std::size(kFalling)) ? msa::sheet_cel(g_small, "fall", static_cast<std::size_t>(kFalling[step])) : nullptr;
    if (doing == kTurns) return msa::sheet_cel(g_small, lit ? "turnl" : "turn", static_cast<std::size_t>(std::min(step / kStepsATurn, kTurnFrames - 1)));
    const int rocks = shaken > 0 ? kRocks[std::size(kRocks) - std::min<std::size_t>(static_cast<std::size_t>(shaken), std::size(kRocks))] : -1;
    if (rocks >= 0) return msa::sheet_cel(g_small, lit ? "hitl" : "hit", static_cast<std::size_t>(rocks));
    return msa::sheet_cel(g_small, lit ? "swiml" : "swim", static_cast<std::size_t>(std::clamp(get(sub, kPitch), -kPitches, kPitches) + kPitches));
}

const msa::SheetCel* large_cel(std::uint32_t boat) {
    const std::uint32_t doing = static_cast<std::uint32_t>(get(boat, kDoes));
    const int count = static_cast<std::int8_t>(msa::read8(boat + kFlash)), step = std::max(0, get(boat, kStep) - 1), shaken = get(boat, kShaken), hatch = get(boat, kHatch);
    const bool lit = count >= 0 && (count & 1) != 0, open = hatch > kHatchSteps / 2;
    msa::Sheet& sheet = is_gray(boat) ? g_gray : g_large;
    const int door = door_of(boat);
    const bool wide = door > kDoorOpen / 2;  // The one on its side, as it is rocked or cracks.
    if (doing == kSinksApart) return nullptr;
    if (doing == kCracks) return msa::sheet_cel(sheet, wide ? (open ? "crackst" : "cracks") : open ? "cracko" : "crack", static_cast<std::size_t>(std::min(step, 3)));
    if (shaken > 0) return msa::sheet_cel(sheet, wide ? (open ? (lit ? "hitstl" : "hitst") : (lit ? "hitsl" : "hits")) : open ? (lit ? "hitol" : "hito") : (lit ? "hitl" : "hit"), static_cast<std::size_t>(kLargeRocks[std::size(kLargeRocks) - std::min<std::size_t>(static_cast<std::size_t>(shaken), std::size(kLargeRocks))]));
    if (door == kDoorOpen && hatch > 0 && hatch < kHatchSteps) return msa::sheet_cel(sheet, lit ? "opensl" : "opens", static_cast<std::size_t>(hatch / 2));
    if (door > 0) return msa::sheet_cel(sheet, open ? (lit ? "sidetl" : "sidet") : (lit ? "sidel" : "side"), static_cast<std::size_t>(door));
    if (hatch > 0 && hatch < kHatchSteps) return msa::sheet_cel(sheet, lit ? "openl" : "open", static_cast<std::size_t>(hatch / 2));
    return msa::sheet_cel(sheet, hatch != 0 ? (lit ? "idleol" : "idleo") : (lit ? "idlel" : "idle"), msa::read16(kSteps) / 2u % 2u);
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!ours(actor)) return false;
    static const msa::SheetCel kNothing{};
    const std::uint32_t state = msa::read32(actor + kState) & ~1u;
    const msa::SheetCel* cel = nullptr;
    if (state == kSmall && g_has_small) cel = small_cel(actor);
    else if (state == kLarge && g_has_large) cel = large_cel(actor);
    else if (state == kTorpedo && g_has_small) cel = msa::sheet_cel(g_small, "torp", static_cast<std::size_t>(std::clamp(get(actor, kPitch), 0, kLastPicture)));
    else if (state == kBall && g_has_large) cel = msa::sheet_cel(g_large, "ball", msa::read16(kSteps) % 2u);
    else if (state != (kBeaten & ~1u) || (type_of(actor) != kSmallType && type_of(actor) != kLargeType)) return false;
    *picture = msa::sheet_picture(cel != nullptr ? *cel : kNothing, flipped);
    picture->in_order = true;
    return true;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    static bool written = false;
    if (written || (!g_has_small && !g_has_large)) return;
    written = true;
    const gba::GbaBus* const bus = gbarecomp::active_bus();
    if (bus == nullptr || kOurs - kRomBase + sizeof(kWritten) > bus->rom_size()) {
        g_has_small = g_has_large = false;
        return;
    }
    std::uint8_t* const rom = const_cast<std::uint8_t*>(bus->rom_ptr()) + (kOurs - kRomBase);
    for (std::size_t i = 0; i < std::size(kWritten); ++i) {
        rom[i * 2u] = static_cast<std::uint8_t>(static_cast<std::uint16_t>(kWritten[i]) & 0xFFu);
        rom[i * 2u + 1u] = static_cast<std::uint8_t>(static_cast<std::uint16_t>(kWritten[i]) >> 8);
    }
}


void install() {
    g_log = std::getenv("MSA_SUBS_LOG") != nullptr;
    msa::before(kMineWaits, mine_waits);
    msa::before(kMineWaiting, mine_waiting);
    msa::before(kMineStops, mine_stops);
    msa::before(kMineMoves, mine_moves);
    msa::before(kMapRead, map_word);
    g_has_small = msa::load_sheet("minisub.bin", 0u, {"swim", "swiml", "turn", "turnl", "hit", "hitl", "fall", "torp", "launch", "breath", "deb0", "deb1", "deb2", "deb3", "deb4", "deb5", "deb6"}, &g_small);
    std::vector<std::string> boat = {"idle", "idlel", "hit", "hitl", "open", "openl", "idleo", "idleol", "hito", "hitol", "crack", "cracko", "stern", "bow", "bones", "side", "sidel", "sidet", "sidetl", "hits", "hitsl",
                                           "hitst", "hitstl", "opens", "opensl", "cracks", "crackst"};
    g_has_gray = msa::load_sheet("u25ugray.bin", 0u, boat, &g_gray);
    boat.insert(boat.end(), {"ball", "tail0", "tail1", "puff", "splash", "door", "fardoor", "out"});
    g_has_large = msa::load_sheet("u25u.bin", 0u, boat, &g_large);
    if (!g_has_small && !g_has_large) return;
    g_has_bubbles = msa::load_sheet("mariner.bin", 0u, {"churn", "puff"}, &g_bubbles);
    msa::install_sheets();
    msa::actor_art(art);
    msa::replace("minisub", kSmall, small_step);
    msa::replace("minisub_torpedo", kTorpedo, torpedo_step);
    msa::replace("u25u", kLarge, large_step);
    msa::replace("u25u_ball", kBall, ball_step);
}

}  // namespace

bool msa::large_subs() {
    g_solid.clear();
    if (!g_has_large) return false;
    for (int number = 0; number < msa::actors_made(); ++number) {
        const std::uint32_t boat = msa::actor_at(number);
        if ((msa::read32(boat + kState) & ~1u) != kLarge || type_of(boat) != kLargeType || !ours(boat) || get(boat, kDoes) != static_cast<int>(kFloats)) continue;
        g_solid.push_back({x_of(boat), y_of(boat), to_the_right(boat)});
    }
    return !g_solid.empty();
}

bool msa::in_large_sub(int x, int y) {
    return std::any_of(g_solid.begin(), g_solid.end(), [x, y](const Solid& one) { return in_hull(one.x, one.y, one.right, x, y); });
}

bool msa::shot_of_a_sub(std::uint32_t actor) {
    if (actor_number(actor) < 0) return false;
    return (g_has_small && (read32(actor + kState) & ~1u) == kTorpedo && ours(actor)) || (type_of(actor) == kMineType && read16(data_of(actor) + kMineMark) == kOfABoat);
}

const char* msa::subs_blast(std::uint32_t explosion) {
    const std::uint32_t maker = read32(explosion + 0x14u);
    if (actor_number(maker) < 0) return nullptr;
    const std::uint32_t type = type_of(maker);
    if (type == kTorpedoType && g_has_small) return kTorpedoHitsSound;
    return (type == kSmallType || type == kLargeType) && ours(maker) ? "" : nullptr;
}

MSA_FEATURE(subs, "subs", nullptr, install, frame);
