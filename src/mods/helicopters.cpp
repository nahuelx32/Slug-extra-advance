// Two helicopters that are whole in the ROM, or nearly, and in no level: the Marksnells that come in a row behind a red leader, and the R-Shobu with missiles.
// Placed with the editor (tools/spawns.py) and in the test rooms. See CLAUDE.md, "The helicopters of no level".
//
// The row is type 0x57, which makes so many of them, each one following a path of its own that starts 15 steps after the one before. The game's code flies,
// hits and breaks them, and has the leader's death take the others with it, if none was lost before, as in the arcade. Here are the way they go around, the
// bullets, one after the other and straight down, and the points, each one 10,000 more than the one before.
//
// The R-Shobu is type 0x59, in two ways. By the game's own code it goes over the soldier as the others do and drops bombs, twice, and then goes to a side, takes
// its launcher out and fires, as Metal Slug 2's. With kOnlyMissiles in its record it is Metal Slug 3's, which keeps to a side, on a round of 156 steps that does
// not go by the soldier, with two missiles in each. The missile is the game's for both, which was left half done: it is drawn as a tank (missile_starts).
//
// And any R-Shobu leaves something as it is lost: the letter of 300 points, or what its record says, which the game's own code for it never gets to give.
//
// Both by the player's clips of the arcade of 2026-12-28, 60 pictures a second, two for each step here. All they keep is in the actors' data, so states bring
// it. MSA_HELI_LOG=1 prints what they do.
#include "enemy_sheets.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>

#include "gba_bus.h"
#include "gba_ppu.h"
#include "rshobu_round.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu, kReturnsHere = 0xF0000001u, kRomBase = 0x08000000u;
constexpr std::uint32_t kType = 4u, kState = 8u, kParent = 0x14u, kFlip = 0x27u, kTable = 0x38u, kFrames = 0x3Cu, kBoxes = 0x40u, kDepth = 0x32u, kBody = 0xA4u, kDeadByte = 0xBCu, kData = 0xCCu;
constexpr std::uint32_t kBodyX = 0x14u, kBodyY = 0x18u, kGoesX = 8u, kGoesY = 0xCu, kLooksRight = 1u, kIsDead = 0x80u;
constexpr std::uint32_t kAnimation = 0x080115BCu, kAskForPalette = 0x08003DBCu;

// ----- The row. Its maker, a path of each one, and the helicopter, a child of that.
constexpr std::uint32_t kRowType = 0x57u, kMakerFirst = 0x0803A5E0u, kMakerEnd = 0x0803A850u, kMakerWaits = 0x0803A744u, kChain = 0x0803A7F8u, kMakerEnds = 0x0803A844u;
constexpr std::uint32_t kNoChain = 0xFFu;
constexpr std::uint32_t kPathComes = 0x0803A904u, kPathGoes = 0x0803A9F4u, kPathStays = 0x0803AA24u;
constexpr std::uint32_t kFliesAgain = 0x0803AAB0u, kFollows = 0x0803AAC4u, kAims = 0x0803AB19u, kFires = 0x0803AB88u, kBlowsUp = 0x0803ADFCu, kFalls = 0x0803AE30u, kMakesShot = 0x0803C308u,
                        kFlyFirst = 0x0803AA3Cu;
// In the maker's data: how high, how many, the steps to wait, how many the chain has taken, who it is at, and this file's.
constexpr std::uint32_t kHeight = 0u, kHowMany = 4u, kMakerWait = 0x2Au, kTaken = 0x2Cu, kChainAt = 0x38u, kSide = 0x40u, kRowBase = 0x42u, kLeg = 0x44u, kBeatenBy = 0x46u, kGiven = 0x48u, kRowEases = 0x4Au, kRowStep = 0x4Cu, kPaced = 0x4Eu;
constexpr std::uint32_t kAhead = 0x10u, kPlaceInRow = 0x34u, kPathStep = 0x70u;  // In a path's: the path before it, 0 for the first, its number in the row, and its steps.
constexpr std::uint32_t kFollowed = 0x14u, kClock = 0x60u, kDressed = 0x62u, kBlown = 0x64u;  // In a helicopter's: the path it goes by now, and this file's.

constexpr std::uint32_t kPieceFliesOff = 0x0803B168u, kGoes = 0x08004334u, kNew = 0x080041E0u, kPutAt = 0x08006DA8u, kPuffStarts = 0x0802C629u, kMoves = 0x08009FA4u;
constexpr std::uint32_t kPieceStep = 0x30u, kFirstPuff = 14u, kSecondPuff = 23u;  // In a piece's data, where the ROM has a count that it never gets to use.

// The round: two legs, one 29 over the other, with a half circle at each end, at 4 pixels a step, and each one goes a fourth of the way there each step, which
// takes its ends in. In the clip the leader turned 33 from the sides of the picture, every 134 steps.
constexpr double kPace = 4.0, kTurn = 14.5, kPi = 3.14159265358979, kNearer = 4.0;
constexpr int kMargins = 82, kComesFrom = 44, kLeastLeg = 40;
constexpr std::uint32_t kInFront = 0x85F8u, kBehind = 0x85B8u;  // The game's own depth for all of them, and one under it for the leg above, as they go around away from us.
constexpr int kShotEvery = 13, kShotSpeed = 0x500, kSoon = 2;  // Straight down, at 5 pixels a step.
constexpr int kFirstOfChain = 10, kChainEvery = 9;
constexpr std::uint32_t kChainPoints = 10000u;
constexpr int kNumberUnder = 20;

// The leader's colors, for its frames of the GBA, as the arcade's are for the sheet's: a palette past those of soldier_colors.cpp, in the same group of the table.
constexpr std::uint32_t kRed = 0x3F9u, kGroups = 0x083CD108u, kOurGroup = 0x087E0000u, kPaletteSize = 32u;
constexpr std::uint16_t rgb(std::uint32_t color) { return static_cast<std::uint16_t>((color >> 19 & 31u) | (color >> 11 & 31u) << 5 | (color >> 3 & 31u) << 10); }
constexpr std::uint16_t kRedColors[] = {0u, rgb(0x583800u), rgb(0x786030u), rgb(0x988050u), rgb(0xA89870u), rgb(0x781000u), rgb(0x989078u), rgb(0xB0A890u), rgb(0xC8C0A8u), rgb(0xE8E8D0u), rgb(0x580000u),
                                        rgb(0x902800u), rgb(0xB04800u), rgb(0xC87800u), rgb(0xF0E8B8u), rgb(0x100800u)};

// ----- The R-Shobu.
constexpr std::uint32_t kPlainType = 0x4Du, kMissilesType = 0x59u, kGoesThere = 0x080357CCu, kEndOfStep = 0x08035C90u, kAnimates = 0x0803689Cu, kTurnsAround = 0x08006EFCu;
constexpr std::uint32_t kMissileStarts = 0x08035E5Cu, kMissileDrops = 0x08035F2Cu, kMissileGoes = 0x08036028u, kAnimations = 0x0868D708u, kItsFrames = 0x0869400Cu, kFlying = 4u, kTurning = 0x14u;
// In its data: how high it is, whom it fires at, its tilt, 0 nose down, and what its launcher is asked for, which that takes to 0xFF. From 0x40 on, this file's.
constexpr std::uint32_t kItsHeight = 4u, kGoesFor = 0x14u, kTilt = 0x2Bu, kAsked = 0x37u, kPhase = 0x40u, kSince = 0x42u, kBase = 0x44u, kMark = 0x46u, kCrosses = 0x48u, kTurns = 0x4Au, kEases = 0x4Cu, kHome = 0x4Eu;
constexpr std::uint32_t kMarked = 0xE11Cu, kOpen = 1u, kFire = 2u, kClose = 3u;
constexpr std::uint32_t kWay = 0x10u, kOnlyMissiles = 0xA5ECu;  // In its record: for the game's way, how low the soldier has to be for it to fire at them, 256 if 0.
constexpr int kRoundSteps = static_cast<int>(std::size(kRound)), kStartsAt = 2, kOpensAt = 3, kClosesAt = 101, kLooksBackAt = 104, kLevelTilt = 3, kLastTilt = 6;
constexpr int kFiresAt[] = {48, 69};
constexpr int kMiddleRow = 60;        // The row of the round that the height in its record is for.
constexpr int kComesAcross = 20, kComesUp = 30;  // Coming in, from out of the view and from below: steps until it is at its round.
constexpr double kComesX = 110.0, kComesY = 52.0, kFastest = 9.0;
constexpr int kBehindBy = 8, kTurnSteps = 8, kCrossSteps = kRoundSteps - kLooksBackAt;
// The game's way: going to its side, firing from there, and what it counts for that: the steps to the next missile and how many are left, 0xFF not asked yet.
constexpr std::uint32_t kGoesToSide = 0x08035A78u, kFiresThem = 0x0803700Cu, kLauncherFires = 0x080362F8u, kSteers = 0x08036C7Cu, kIsThere = 0x08036E3Cu, kWhereX = 0x20u, kWhereY = 0x22u, kWhichSide = 0x33u, kNextIn = 0x2Cu, kMissilesLeft = 0x2Du, kNotAsked = 0xFFu;
constexpr int kFromItsSide = 56, kMissiles = 2, kFirstIn = 4, kNextMissileIn = 21, kLeaves = 0x200;
constexpr double kKick = 5.0;         // Pixels a step.
constexpr int kMouthAhead = 6;        // The arcade's launcher is that much longer than the GBA's.
constexpr std::uint32_t kAge = 0x60u;  // In a missile's data.
constexpr std::uint32_t kRecord = 0x78u, kMissileAnimation = 0x0868D6EAu, kPastItsSound = 4u;
constexpr int kTrailFrom = 2, kTrailEvery = 3, kTrailBehind = 30;

// What one leaves, by the seventh word of its record. The game gives it (0x080368B8) if the helicopter is 431 rows over the camera as it falls (0x0803680E), which
// is never. As it blows up, or as it starts to fall where there is no floor, as in the air battle.
constexpr std::uint32_t kStartsToFall = 0x08035CF8u, kEnds = 0x08035DECu, kLeavesItem = 0x080368B8u, kFreeActors = 0x02004890u, kItemStarts = 0x0805878Cu;
constexpr std::uint32_t kGives = 0xCu, kGave = 0x50u, kHasGiven = 0xCA27u, kLetter = 33u | 2u << 8u;  // In its data. The letter is the second of the things for points: foods.cpp.
constexpr int kItemInView = 24, kDeepest = 320, kTile = 8;

// The height of either goes with the camera, but not in a jump, and never so high that it is cut: in the air battle the view has less over the GBA's picture.
constexpr int kLoose = 34, kThere = 3;
constexpr int kRoundUnder = 60, kRowUnder = 74, kHoversUnder = 48;  // Rows from the top of the view to what the height of each one is for.

bool g_log = false;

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
double exact(std::uint32_t actor, std::uint32_t place) { return static_cast<std::int32_t>(msa::read32(msa::read32(actor + kBody) + place)) / 65536.0; }
int x_of(std::uint32_t actor) { return static_cast<int>(std::floor(exact(actor, kBodyX))); }
int y_of(std::uint32_t actor) { return static_cast<int>(std::floor(exact(actor, kBodyY))); }
bool to_the_right(std::uint32_t actor) { return (msa::read8(actor + kFlip) & kLooksRight) != 0u; }
std::uint32_t fixed(double value) { return static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(value * 65536.0))); }

void puts_at(std::uint32_t actor, double x, double y) {
    const std::uint32_t body = msa::read32(actor + kBody), dx = fixed(x - exact(actor, kBodyX)), dy = fixed(y - exact(actor, kBodyY));
    for (const std::uint32_t at : {0u, kBodyX}) msa::write32(body + at, msa::read32(body + at) + dx);
    for (const std::uint32_t at : {4u, kBodyY}) msa::write32(body + at, msa::read32(body + at) + dy);
}

void view_middle(int* left, double* middle, int* right) {
    msa::view_sides(left, right);
    *middle = (*left + *right) / 2.0;
}

int view_top() { return s16(kCameraY) + 160 + gba::g_ws_native_view_top; }

// Where it was, a word of its data, goes after where the camera wants it, once that is further than a jump takes it, and until it is there.
int follows_camera(std::uint32_t kept, std::uint32_t eases, int height, int under) {
    const int most_up = view_top() - under, wants = std::min(s16(kCameraY) + height, most_up), is = s16(kept), off = wants - is;
    if (std::abs(off) > kLoose || is > most_up + kThere) write16(eases, 1u);
    else if (std::abs(off) <= kThere) write16(eases, 0u);
    const int most = std::max(2, std::abs(off) / 24), goes = msa::read16(eases) != 0u ? std::clamp(off, -most, most) : 0;
    write16(kept, static_cast<std::uint32_t>(is + goes));
    return is + goes;
}

// ----- The row.
bool is_maker(std::uint32_t actor) {
    if (msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    return state >= kMakerFirst && state < kMakerEnd;
}

std::uint32_t path_of(std::uint32_t helicopter) { return msa::read32(helicopter + kParent); }
std::uint32_t maker_of(std::uint32_t helicopter) { return msa::read32(path_of(helicopter) + kParent); }

// One of a row, whose maker is still there.
bool in_a_row(std::uint32_t actor) {
    if (msa::actor_number(actor) < 0 || msa::read16(actor + kType) != kRowType) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    return state >= kFlyFirst && state <= (kFalls | 1u) && msa::actor_number(path_of(actor)) >= 0 && is_maker(maker_of(actor));
}

// The red one. And who goes first now, the only one that fires: with one lost, those after it take the paths of the ones ahead.
bool leads(std::uint32_t helicopter) { return msa::read8(data_of(helicopter) + kPlaceInRow) == 0u; }

bool goes_first(std::uint32_t helicopter) {
    const std::uint32_t path = msa::read32(data_of(helicopter) + kFollowed);
    return msa::actor_number(path) >= 0 && msa::read32(data_of(path) + kAhead) == 0u;
}

// Who goes by it, or 0 before it is made and once nobody does.
std::uint32_t follower_of(std::uint32_t path) {
    for (int number = 0; number < msa::actors_made(); ++number) {
        const std::uint32_t actor = msa::actor_at(number);
        if (!in_a_row(actor) || (msa::read32(actor + kState) & ~1u) == kFalls) continue;
        const std::uint32_t followed = msa::read32(data_of(actor) + kFollowed);
        if (followed == path || (followed == 0u && path_of(actor) == path)) return actor;
    }
    return 0u;
}

// So many pixels along, from the right end of the lower leg: from the middle of the round, with up more.
void along(double gone, double leg, double* x, double* up) {
    const double turn = kPi * kTurn, whole = 2.0 * (leg + turn);
    double at = gone < 0.0 ? gone : std::fmod(gone, whole);
    if (at < leg) return *x = leg / 2.0 - at, *up = 0.0, void();
    at -= leg;
    if (at < turn) return *x = -leg / 2.0 - kTurn * std::sin(at / kTurn), *up = kTurn - kTurn * std::cos(at / kTurn), void();
    at -= turn;
    if (at < leg) return *x = at - leg / 2.0, *up = 2.0 * kTurn, void();
    at -= leg;
    *x = leg / 2.0 + kTurn * std::sin(at / kTurn);
    *up = kTurn + kTurn * std::cos(at / kTurn);
}

bool path_step(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t path = cpu->R[0];
    if (msa::actor_number(path) < 0 || !is_maker(msa::read32(path + kParent))) return false;
    const std::uint32_t maker = msa::read32(path + kParent), row = data_of(maker), data = data_of(path);
    int left = 0, right = 0;
    double middle = 0.0;
    view_middle(&left, &middle, &right);
    if (msa::read16(row + kSide) == 0u) {
        // By the side that its place is nearer to: 1 from the right, 2 from the left.
        write16(row + kSide, x_of(maker) >= middle ? 1u : 2u);
        write16(row + kRowBase, static_cast<std::uint32_t>(std::min(s16(kCameraY) + s16(row + kHeight), view_top() - kRowUnder)));
        write16(row + kLeg, static_cast<std::uint32_t>(std::max(right - left - kMargins, kLeastLeg)));
        write16(row + kRowEases, 0u);
        write16(row + kPaced, 0u);
        write16(row + kGiven, 0u);
        write16(row + kBeatenBy, 0u);
        if (g_log) std::fprintf(stderr, "[heli] step %u: a row of %d from the %s, base %d, the view's top %d\n", msa::read16(kSteps), s16(row + kHowMany), msa::read16(row + kSide) == 1u ? "right" : "left", s16(row + kRowBase), view_top());
    }
    if (msa::read32(path + kState) == (kPathComes | 1u)) {
        msa::write32(path + kState, kPathGoes | 1u);
        write16(data + kPathStep, 0u);
    }
    // Once for each step, by the first of them that goes.
    if (msa::read16(row + kRowStep) != msa::read16(kSteps)) {
        write16(row + kRowStep, msa::read16(kSteps));
        follows_camera(row + kRowBase, row + kRowEases, s16(row + kHeight), kRowUnder);
    }
    const double leg = s16(row + kLeg), comes = (right - left) / 2.0 + kComesFrom - leg / 2.0, step = msa::read16(data + kPathStep);
    double x = 0.0, up = 0.0;
    along(step * kPace - comes, leg, &x, &up);
    x = middle + (msa::read16(row + kSide) == 1u ? x : -x);
    up += s16(row + kRowBase);
    const std::uint32_t who = follower_of(path);
    if (who == 0u || step == 0.0) {
        puts_at(path, x, up);
        if (who != 0u) puts_at(who, x, up);
    } else {
        // The game takes each one an eighth of the way to its path in a step, so that is put as much further as makes it a fourth.
        const double is_x = exact(who, kBodyX), is_y = exact(who, kBodyY);
        puts_at(path, is_x + (x - is_x) * 8.0 / kNearer, is_y + (up - is_y) * 8.0 / kNearer);
    }
    // Those of the leg above go behind those of the other one, from half way of each turn.
    if (who != 0u) {
        const std::uint32_t depth = exact(who, kBodyY) - s16(row + kRowBase) > kTurn ? kBehind : kInFront;
        for (const std::uint32_t at : {kDepth, kDepth + 2u}) write16(who + at, depth);
    }
    // Around and around, and never back to the start.
    const std::uint32_t round = static_cast<std::uint32_t>(std::lround(2.0 * (leg + kPi * kTurn) / kPace));
    write16(data + kPathStep, step >= 30000.0 ? static_cast<std::uint32_t>(step) + 1u - 200u * round : static_cast<std::uint32_t>(step) + 1u);
    if (who == 0u) guest_call(kPathStays, path);  // It goes with its helicopter, but not if one from behind has taken it.
    msa::guest_return(cpu);
    return true;
}

bool in_view(std::uint32_t actor) {
    int left = 0, right = 0;
    double middle = 0.0;
    view_middle(&left, &middle, &right);
    return x_of(actor) > left + 4 && x_of(actor) < right - 4;
}

void maker_waits(std::uint32_t) {
    const std::uint32_t data = data_of(g_cpu.R[0]);
    if (s16(data + kMakerWait) > kSoon) write16(data + kMakerWait, kSoon);
}

// Whoever goes first begins as soon as it is in the view, with nobody under it.
void follows(std::uint32_t) {
    const std::uint32_t who = g_cpu.R[0];
    if (in_a_row(who) && goes_first(who) && in_view(who) && msa::read8(data_of(maker_of(who)) + kChainAt) == kNoChain) msa::write32(who + kState, kAims);
}

// One shot after the other for as long as it lives: the game counts down to each one, and how many are left.
void fires(std::uint32_t) {
    const std::uint32_t who = g_cpu.R[0], data = data_of(who);
    if (!in_a_row(who)) return;
    const std::uint32_t clock = msa::read16(data + kClock);
    const bool now = clock == 0u && in_view(who);
    write16(data + kMakerWait, now ? 0u : 8u);
    write16(data + kTaken, 8u);
    write16(data + kClock, now ? kShotEvery - 1u : clock != 0u ? clock - 1u : 0u);
}

void makes_shot(std::uint32_t) {
    if (in_a_row(g_cpu.R[0])) g_cpu.R[1] = kShotSpeed;
}

void chain_goes(std::uint32_t) {
    const std::uint32_t row = data_of(g_cpu.R[0]), taken = msa::read16(row + kTaken) + 1u;
    if (msa::read16(row + kPaced) == taken) return;  // Its wait for this one goes on.
    write16(row + kPaced, taken);
    write16(row + kMakerWait, taken == 1u ? kFirstOfChain : kChainEvery);
}

void blows_up(std::uint32_t) {
    const std::uint32_t who = g_cpu.R[0];
    if (msa::actor_number(who) < 0 || !is_maker(maker_of(who)) || msa::read16(data_of(who) + kBlown) != 0u) return;
    write16(data_of(who) + kBlown, 1u);
    const std::uint32_t row = data_of(maker_of(who)), given = msa::read16(row + kGiven) + 1u, by = msa::read16(row + kBeatenBy);
    write16(row + kGiven, given);
    msa::score_points(by == 2u ? 1 : 0, given * kChainPoints);
    msa::show_number(given * kChainPoints, false, x_of(who), y_of(who) - kNumberUnder);
    msa::play_sound("food", true);  // What anything taken for points sounds as, once for each number: the player's word.
    if (g_log) std::fprintf(stderr, "[heli] step %u: number %u of the row goes at %d,%d, %u points for player %u\n", msa::read16(kSteps), msa::read8(data_of(who) + kPlaceInRow), x_of(who), y_of(who), given * kChainPoints, by == 2u ? 2u : 1u);
}

// Four pieces that are not seen fly off one that blows up, each making small explosions. In the ROM the first of those ends in a loop with no way out (0x0803B1B0),
// where the game stops for good, so nobody ever saw what came next. In the arcade each piece makes two, 14 steps after and 9 later, and by where those come
// it leaves at the ROM's speed and loses a 32nd of it each step.
bool piece_flies(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t piece = cpu->R[0], data = data_of(piece), body = msa::read32(piece + kBody);
    const std::uint32_t step = msa::read16(data + kPieceStep) + 1u;
    write16(data + kPieceStep, step);
    for (const std::uint32_t goes : {kGoesX, kGoesY}) msa::write32(body + goes, msa::read32(body + goes) - static_cast<std::uint32_t>(static_cast<std::int32_t>(msa::read32(body + goes)) / 32));
    guest_call(kMoves, piece);
    if (step == kFirstPuff || step == kSecondPuff) guest_call(kPutAt, piece, guest_call(kNew, piece, kPuffStarts, 0x30u), 0u, 0u);
    if (step >= kSecondPuff) guest_call(kGoes, piece);  // The ROM's would go as soon as it left the GBA's picture (0x0803B1D0), which is where the row flies.
    msa::guest_return(cpu);
    return true;
}

// It has no life of its own, so spawns.cpp would have it come again.
void maker_ends(std::uint32_t) {
    const std::uint32_t maker = g_cpu.R[0];
    if (is_maker(maker)) write8(maker + kDeadByte, msa::read8(maker + kDeadByte) | kIsDead);
}

// The game takes the leader's palette off as it starts, for one that it then does not ask for.
void leader_dresses(std::uint32_t) {
    const std::uint32_t who = g_cpu.R[0];
    if (!in_a_row(who) || !leads(who) || msa::read16(data_of(who) + kDressed) != 0u) return;
    write16(data_of(who) + kDressed, 1u);
    if (msa::read32(kGroups + 4u) == kOurGroup) guest_call(kAskForPalette, who, kRed, 0u);
}

// ----- The R-Shobu.
void begins(std::uint32_t who) {
    const std::uint32_t data = data_of(who);
    int left = 0, right = 0;
    double middle = 0.0;
    view_middle(&left, &middle, &right);
    const bool looks_right = x_of(who) < middle;
    const std::uint32_t flip = msa::read8(who + kFlip);
    write8(who + kFlip, looks_right ? flip | kLooksRight : flip & ~kLooksRight);
    write16(data + kPhase, kStartsAt);
    write16(data + kSince, 0u);
    write16(data + kBase, static_cast<std::uint32_t>(std::min(s16(kCameraY) + s16(data + kItsHeight), view_top() - kRoundUnder)));
    write16(data + kCrosses, 0u);
    write16(data + kTurns, 0u);
    write16(data + kEases, 0u);
    write16(data + kHome, looks_right ? 1u : 0u);
    write16(data + kMark, kMarked);
    if (g_log) std::fprintf(stderr, "[heli] step %u: an R-Shobu with missiles from the %s, base %d, the view's top %d\n", msa::read16(kSteps), looks_right ? "left" : "right", s16(data + kBase), view_top());
}

bool goes_round(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t who = cpu->R[0];
    if (msa::actor_number(who) < 0 || msa::read16(who + kType) != kMissilesType) return false;
    const std::uint32_t data = data_of(who);
    if (msa::read16(data + kWay) != kOnlyMissiles) return false;
    const bool first = msa::read16(data + kMark) != kMarked;
    if (first) begins(who);
    const int phase = msa::read16(data + kPhase), since = msa::read16(data + kSince);
    const RoundPlace& now = kRound[phase];
    int left = 0, right = 0;
    double middle = 0.0;
    view_middle(&left, &middle, &right);
    const std::uint32_t target = msa::target_of(who);
    msa::write32(data + kGoesFor, target);

    // Behind the soldier's back at the end of a round, or with them past it, it goes over to the other side, where the next one starts.
    if (phase == kLooksBackAt && target != 0u && (x_of(target) - x_of(who)) * (to_the_right(who) ? 1 : -1) < -kBehindBy) write16(data + kCrosses, 1u);
    const int crossed = msa::read16(data + kCrosses);
    const bool at_left = msa::read16(data + kHome) != 0u;  // Its side of the view, which it looks away from.
    const auto side = [&](bool of_left) { return of_left ? static_cast<double>(left) + now.from_side : static_cast<double>(right) - now.from_side; };
    double x = side(at_left);
    int tilt = now.tilt;
    if (crossed != 0) {
        const double part = std::min(1.0, crossed / static_cast<double>(kCrossSteps));
        x += (side(!at_left) - x) * part * part * (3.0 - 2.0 * part);
        // Nose down as it goes ahead, and up as it goes back, once it has turned around.
        const double forward = (to_the_right(who) == at_left ? 1.0 : -1.0) * std::sin(part * kPi);
        tilt = std::clamp(kLevelTilt + static_cast<int>(std::lround(forward * 3.0)), 0, kLastTilt);
        write16(data + kCrosses, static_cast<std::uint32_t>(crossed + 1));
    }
    double y = follows_camera(data + kBase, data + kEases, s16(data + kItsHeight), kRoundUnder) + kMiddleRow - now.row;
    if (since < kComesUp) {
        const double across = std::max(0.0, 1.0 - since / static_cast<double>(kComesAcross));
        x -= (at_left ? 1.0 : -1.0) * kComesX * across * across;
        y -= kComesY * (1.0 - since / static_cast<double>(kComesUp));
    }
    if (first) puts_at(who, x, y);
    const std::uint32_t body = msa::read32(who + kBody);
    msa::write32(body + kGoesX, fixed(std::clamp(x - exact(who, kBodyX), -kFastest, kFastest)));
    msa::write32(body + kGoesY, fixed(std::clamp(y - exact(who, kBodyY), -kFastest, kFastest)));
    guest_call(kMoves, who);

    // A step of its tilt at a time, and level as it turns.
    const int is = kLastTilt - static_cast<int>(msa::read8(data + kTilt)), wants = msa::read16(data + kTurns) != 0u ? kLevelTilt : tilt;
    write8(data + kTilt, static_cast<std::uint32_t>(kLastTilt - (is + std::clamp(wants - is, -1, 1))));

    if (phase == kOpensAt) write8(data + kAsked, kOpen);
    if (phase == kClosesAt) write8(data + kAsked, kClose);
    if (std::find(std::begin(kFiresAt), std::end(kFiresAt), phase) != std::end(kFiresAt)) {
        write8(data + kAsked, kFire);
    }
    if (crossed == (kCrossSteps - kTurnSteps) / 2) {
        write16(data + kTurns, 1u);
        guest_call(kAnimation, who, msa::read32(msa::read32(who + kTable) + kTurning), 0x100u);
    }
    const bool ended = guest_call(kAnimates, who) != 0u;
    if (msa::read16(data + kTurns) != 0u && ended) {
        write16(data + kTurns, 0u);
        guest_call(kTurnsAround, who);
        guest_call(kAnimation, who, msa::read32(msa::read32(who + kTable) + kFlying), 0x100u);
    }
    const int next = (phase + 1) % kRoundSteps;
    write16(data + kPhase, static_cast<std::uint32_t>(next));
    if (next == 0 && crossed != 0) {
        write16(data + kCrosses, 0u);
        write16(data + kHome, at_left ? 0u : 1u);
    }
    write16(data + kSince, static_cast<std::uint32_t>(std::min(since + 1, 30000)));
    guest_call(kEndOfStep, who);
    msa::guest_return(cpu);
    return true;
}

// The game's sides are for its own picture, one 64 in and the other past its edge.
void goes_to_side(std::uint32_t) {
    const std::uint32_t who = g_cpu.R[0], data = data_of(who);
    int left = 0, right = 0;
    msa::view_sides(&left, &right);
    write16(data + kWhereX, static_cast<std::uint32_t>((msa::read8(data + kWhichSide) == 0u ? left + kFromItsSide : right - kFromItsSide) - s16(kCameraX)));
}

// Where it goes, up and down, is by the camera too, written again at each step.
void stays_in_view(std::uint32_t) {
    const std::uint32_t who = g_cpu.R[0], where = data_of(who) + kWhereY;
    if (msa::read16(who + kType) != kMissilesType) return;
    if (const int most = view_top() - kHoversUnder - s16(kCameraY); s16(where) > most && s16(where) < kLeaves) write16(where, static_cast<std::uint32_t>(most));
}

// Two each time, as close as the arcade's, and with its kick: the game's threw it so far out of the view that it was gone for good. It says yes once it is done.
bool fires_them(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t who = cpu->R[0], data = data_of(who);
    if (msa::actor_number(who) < 0 || msa::read16(who + kType) != kMissilesType) return false;
    if (msa::read8(data + kMissilesLeft) == kNotAsked) {
        write8(data + kMissilesLeft, kMissiles);
        write8(data + kNextIn, kFirstIn);
    }
    const std::uint32_t left = msa::read8(data + kMissilesLeft), wait = msa::read8(data + kNextIn);
    if (wait != 0u) {
        write8(data + kNextIn, wait - 1u);
    } else if (left != 0u) {
        write8(data + kAsked, kFire);
        write8(data + kMissilesLeft, left - 1u);
        write8(data + kNextIn, kNextMissileIn - 1);
        const std::uint32_t speed = msa::read32(who + kBody) + kGoesX;
        msa::write32(speed, msa::read32(speed) + fixed(to_the_right(who) ? -kKick : kKick));
    }
    cpu->R[0] = wait == 0u && left == 0u ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

bool floor_under(int x, int y) {
    int top = 0;
    if (msa::moving_floor_under(x, y, &top)) return true;
    for (int under = y; under >= 0 && under > y - kDeepest; under -= kTile) {
        if (msa::map_holds(x, under)) return true;
    }
    return false;
}

void leaves_something(std::uint32_t pc) {
    const std::uint32_t who = g_cpu.R[0], data = data_of(who);
    if (!msa::arcade_enemies() || msa::actor_number(who) < 0 || (msa::read8(who + kDeadByte) & kIsDead) == 0u || msa::read16(data + kGave) == kHasGiven) return;
    if (const std::uint32_t type = msa::read16(who + kType); type != kPlainType && type != kMissilesType) return;
    if (pc == kStartsToFall && floor_under(x_of(who), y_of(who))) return;
    write16(data + kGave, kHasGiven);
    if (msa::read16(data + kGives) == 0u) write16(data + kGives, kLetter);
    const std::uint32_t item = msa::read32(kFreeActors);
    if (g_log) std::fprintf(stderr, "[heli] step %u: an R-Shobu leaves %X at %d,%d\n", msa::read16(kSteps), msa::read16(data + kGives), x_of(who), y_of(who));
    guest_call(kLeavesItem, who);
    if (msa::actor_number(item) < 0 || (msa::read32(item + kState) & ~1u) != kItemStarts) return;
    // One that went down by a side of the view, or past it, leaves it where a soldier can see it.
    int left = 0, right = 0;
    msa::view_sides(&left, &right);
    const int x = x_of(item), y = y_of(item), seen = std::clamp(x, left + kItemInView, right - kItemInView);
    if (seen != x && !msa::map_solid(seen, y)) puts_at(item, seen, exact(item, kBodyY));
}

void launcher_fires(std::uint32_t) {
    const std::uint32_t launcher = g_cpu.R[0], who = msa::read32(launcher + kParent);
    if (msa::actor_number(launcher) < 0 || msa::actor_number(who) < 0) return;
    msa::rshobu_effect(who, "blast", x_of(who), y_of(who), to_the_right(who));
    if (g_log) std::fprintf(stderr, "[heli] step %u: a missile from %d,%d\n", msa::read16(kSteps), x_of(who), y_of(who));
}

// As it asks for its tiles from its parent (0x0805B9FC) the game gives an actor its parent's type and that one's animations and frames, and a missile's is no
// helicopter but 0x020001D0, of type 0, the tank: so it was drawn as one, with a box that its own hit found. This is right after that, with the missile in r4.
void missile_starts(std::uint32_t) {
    const std::uint32_t missile = g_cpu.R[4];
    msa::write32(missile + kTable, kAnimations);
    msa::write32(missile + kFrames, kItsFrames);
    msa::write32(missile + kBoxes, 0u);
    write16(missile + kType, kPlainType);
    msa::write32(data_of(missile) + kAge, 0u);
    puts_at(missile, exact(missile, kBodyX) + (to_the_right(missile) ? kMouthAhead : -kMouthAhead), exact(missile, kBodyY));
}

void missile_flies(std::uint32_t pc) {
    const std::uint32_t missile = g_cpu.R[0];
    if (msa::actor_number(missile) < 0) return;
    const std::uint32_t data = data_of(missile), age = msa::read16(data + kAge);
    const int way = to_the_right(missile) ? 1 : -1;
    write16(data + kAge, std::min(age + 1u, 30000u));
    if (pc != kMissileGoes) return;
    const std::uint32_t goes = msa::read16(data + kAge + 2u);
    write16(data + kAge + 2u, std::min(goes + 1u, 30000u));
    // The game starts its animation again as it goes straight, with its sound, which in the arcade is heard once: from past that.
    if (const std::uint32_t record = msa::read32(missile + kRecord); goes == 0u && msa::read32(record) == kMissileAnimation) msa::write32(record, kMissileAnimation + kPastItsSound);
    if (goes >= kTrailFrom && (goes - kTrailFrom) % kTrailEvery == 0u) msa::rshobu_effect(missile, "trail", x_of(missile) - way * kTrailBehind, y_of(missile), way > 0);
}

void install() {
    g_log = std::getenv("MSA_HELI_LOG") != nullptr;
    msa::replace("row_path_comes", kPathComes, path_step);
    msa::replace("row_path", kPathGoes, path_step);
    msa::replace("row_piece", kPieceFliesOff, piece_flies);
    msa::replace("rshobu_round", kGoesThere, goes_round);
    msa::replace("rshobu_fires", kFiresThem, fires_them);
    msa::before(kMakerWaits, maker_waits);
    msa::before(kFollows, follows);
    msa::before(kFires, fires);
    msa::before(kMakesShot, makes_shot);
    msa::before(kChain, chain_goes);
    msa::before(kBlowsUp, blows_up);
    msa::before(kMakerEnds, maker_ends);
    msa::before(kFliesAgain, leader_dresses);
    msa::before(kGoesToSide, goes_to_side);
    msa::before(kSteers, stays_in_view);
    msa::before(kIsThere, stays_in_view);
    msa::before(kLauncherFires, launcher_fires);
    msa::before(kStartsToFall, leaves_something);
    msa::before(kEnds, leaves_something);
    msa::before(kMissileStarts, missile_starts);
    msa::before(kMissileDrops, missile_flies);
    msa::before(kMissileGoes, missile_flies);
}

// On the third frame, once soldier_colors.cpp has put its group of palettes in the ROM's copy in memory.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    static int frames = 0;
    if (frames > 2 || ++frames != 3 || msa::read32(kGroups + 4u) != kOurGroup) return;
    std::uint8_t* const rom = const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr());
    std::memcpy(rom + (kOurGroup + (kRed & 0x1FFu) * kPaletteSize - kRomBase), kRedColors, sizeof(kRedColors));
}

}  // namespace

bool msa::leads_a_row(std::uint32_t actor) { return in_a_row(actor) && leads(actor); }

void msa::row_leader_beaten(std::uint32_t leader, int who) {
    if (leads_a_row(leader)) write16(data_of(maker_of(leader)) + kBeatenBy, static_cast<std::uint32_t>(who) + 1u);
}

MSA_FEATURE(helicopters, "helicopters", nullptr, install, frame);
