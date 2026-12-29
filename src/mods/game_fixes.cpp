// Small fixes to things that come with the game, each where it was found. Off, the game as it is.
//
// The way out at the foot of the stairs of Mission 5 part 10, at x 284 y 13. Once touched, a way out (type 0x70, state 0x0805AF61) walks the player to its x and
// leaves when the feet are in a smaller box, data +4 to +0xA: x -4, y 0, width 8, height 100, from its place, with Y up. The stairs end at y 9, 4 rows under it,
// so the player never got in and it left by its timer, 60 steps after the touch, after going back and forth past x 284 (see the ways out in CLAUDE.md). Here
// that box starts 8 rows lower, in that part alone.
//
// The holes of the Dungeon. Six of its parts have a way out at the bottom of a shaft, at y 0 with a box 100 wide and 8 or 16 tall, and part 29 ends the
// mission when the player falls under the GBA's picture (level 81's own step, 0x08001C68). The shaft has a floor in the world's last row of tiles, which the
// GBA's picture never showed: the player landed there, walked to the way out and stood still while the next part loaded, or posed for the mission's end,
// all in plain view at the bottom of the canvas. So in those shafts that row has nothing, the way out goes down kDrop rows with a box that reaches far under
// it, and part 29 ends the mission once the player is that low. The player falls out of the view before any of it, as on the GBA.
//
// The final boss's balls. In the fight with the platforms it lets out a ball every 20 steps, 16 of them (0x0806E2D4 on, its data +0x12 the wait and +0xA the
// count), each one down at an angle of 45 degrees to either side, at 6 pixels a step, or 8 in Hard (0x0806EEF8), slowed by 0x4000 a step until it goes back
// up and away (state 0x0806EFED). Born at y 160 or so, one straight down gets to y 88, or 32 in Hard, and the rest less: the floor, at y 24, is out of their
// reach. On the GBA nobody stayed there, as the boss was off the picture and nothing off it can be hit. The taller view shows the boss from the floor, and its
// eye could be hit from there with nothing to fear. So, as the player asked: each ball goes down as far as the floor, sideways as fast as in Hard, and there
// are twice as many, one every 10 steps and 32 of them, so the attack lasts the same.
//
// The final boss, low. For its two attacks with no platforms it comes down to y 56 (0x0806E422, its data +0x1C, the place it wanders around) and goes back to
// y 152. It is a layer, 256 by 144, whose art is cut at its top by a straight line, 16 rows over that place: the GBA's picture ended before it. The taller
// view showed the cut, 20 to 30 rows under its top. So it comes down to y 88, where the cut is over the view, and to make up for the way, as the player
// asked, the rays that bounce, one every 16 steps of its blue eye (0x0806F87C), are half as many again: one more every 32.
//
// The beam of Mission 3's boss. Its cannon makes it of two pieces, 104 and 136 over itself (0x08069ABA, first state 0x08069CDC), each a sprite 16 tall drawn
// twice as tall, the most the GBA can, and hits with a box up to 160 over itself (the record at 0x083CB8E4). That ended at the top of the GBA's picture, and
// 32 rows under the view's. So a third piece goes over those, and the box is 40 taller, in the copy of the ROM in memory.
//
// A bat over a soldier who has died. One that goes for a soldier (0x080346BC, its data +0x28 at 1) flies to 31 over their feet, and once there it hits at each step
// and is thrown 4 pixels to any side (0x08034EF0), which is its attack. On the GBA the mission ended soon after a death. Here the soldier lies there for a while and
// comes back, or a countdown goes by, and the bat went on shaking over the body. So while its soldier is dead it goes around, over the body.
//
// The beam's end. As it goes out the cannon makes two more actors (0x08069C5C, and 0x08069A56 from its wait, first state 0x08069E01), at 0 and 32 over
// their parent, the second one mirrored sideways, each with frames 32 tall that sit 97 to 128 over its place: wisps from 105 to 168 over the train, with the
// cannon's own under them. The view's top is 56 rows over that. So two more go over them, as the player asked, by mirrors: the third is the second one
// upside down, starting where that one ends, and the fourth the second one again, over that.
//
// The Sarubia's engine. The tanks' engine is song 78, 4.8 seconds long, which each one starts as it sets off. The Girida-O and the Melty Honey stop it as they
// brake (0x0804B4C2, 0x08055C22), and nothing in the Sarubia's code does, so it went on for seconds with the tank standing. Here it stops as the Sarubia starts
// to brake, to turn or to die, unless another tank is on its way.

#include <algorithm>
#include <cmath>
#include <iterator>

#include "gba_bus.h"
#include "mods.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kLevelManager = 0x02000100u, kActorData = 0xCCu, kLoadedMission = 6u, kLoadedPart = 7u;
constexpr std::uint32_t kStairsMission = 4u, kStairsPart = 10u;
// 0x0805AFA4, from the way out's state, tests its box for the first player and leaves if it is in.
constexpr std::uint32_t kWayOutTest = 0x0805AFA4u;
constexpr std::uint32_t kBoxPlace = 4u, kBoxSize = 8u;
constexpr std::uint32_t kGameBoxPlace = 0x0000FFFCu, kGameBoxSize = 0x00640008u;  // x -4, y 0; width 8, height 100.
constexpr std::uint32_t kLowerBoxPlace = 0xFFF8FFFCu, kLowerBoxSize = 0x006C0008u;  // x -4, y -8; width 8, height 108.

constexpr std::uint32_t kLevels = 0x0809CB04u, kLevelSize = 0x24u, kLevelRegions = 0xCu;
constexpr std::uint32_t kLayers = 0x03002BB0u, kLayerRegions = 0x10u, kLayerWorldHeight = 0x81Cu;
// A body's place is +0 and +4 from its parent's (the map, for these), and +0x14 and +0x18 in the world, made from it each step; +0x20 is the last y.
constexpr std::uint32_t kPlayer = 0x020048A0u, kActorBody = 0xA4u, kBodyLocalY = 4u, kBodyY = 0x18u, kBodyPreviousY = 0x20u;
// Under the world's bottom: the canvas shows at most 64 rows under the GBA's picture, and a soldier is about 40 tall over its feet.
constexpr int kDrop = 80;
constexpr int kHeldUnder = 600;  // Past where a way out is touched, and far over the pit's 2000.
constexpr std::uint32_t kManagerState = 8u, kFreeState = 0x080040A9u;

// The shafts, by level: from where to where the floor at their bottom goes, read from the ROM's maps (see "The holes of the Dungeon" in CLAUDE.md).
struct Shaft {
    std::uint32_t level;
    int left, right;
};
constexpr Shaft kShafts[] = {
    {55, 54, 154}, {57, 214, 314}, {59, 214, 314}, {68, 210, 310}, {84, 140, 240}, {93, 206, 306},  // Ways out, 50 to each side of them.
    {81, 56, 136},  // Part 29, the end of the Dungeon.
};
constexpr std::uint32_t kEndLevel = 81u;
// Level 81's step: 0x08001C78 runs with r4 at 2 each step, and in its state 1 (byte 0x03000A78) ends the mission when the camera is over the player.
constexpr std::uint32_t kEndStepTest = 0x08001C78u, kEndStepState = 0x03000A78u;
// The end of 0x08000EC4, which reads the map: r7 has the word, r12 the x and r5 the row from the top.
constexpr std::uint32_t kMapRead = 0x08000F64u;
// The Sarubia's states as it starts to brake, going ahead and back, to turn and to die, and the engine's song.
constexpr std::uint32_t kSarubiaEnds[] = {0x080575F0u, 0x08057774u, 0x080578B0u, 0x08057B10u};
constexpr std::uint32_t kSongStops = 0x08072074u, kEngine = 78u, kActorState = 8u;
// Those in which a tank drives: the Sarubia, the Girida-O and the Melty Honey.
constexpr std::uint32_t kDrives[] = {0x08057409u, 0x08057515u, 0x08057551u, 0x08057581u, 0x08057699u, 0x080576D5u, 0x08057705u,
                                     0x0804B591u, 0x0804B435u, 0x08055C8Du, 0x08055D0Du, 0x080559A5u, 0x08055A81u};
// The way out's state, each step, with the actor in r0.
constexpr std::uint32_t kWayOutStep = 0x0805AEACu;
constexpr std::uint32_t kWayBoxX = 4u, kWayBoxY = 6u, kWayBoxWidth = 8u, kWayBoxHeight = 0xAu;
constexpr int kFarUnder = 1000;
// Under the world nothing stops a soldier sideways, and one that jumps in drifts as it falls: measured in part 32, 30 pixels past the floor's end by the
// time it was 80 under it. So no pit, and the way out's box, reach this much further to each side than the floor at the bottom of the shaft.
constexpr int kDrift = 100;
// 0x08008C48(x): how low the player can go at x, from pairs at [0x03002270], or 0 with none. Lower is a pit, and its state, 0x08016BB9, waits there
// for the controls the way out has taken: in a shaft it is far under the way out.
constexpr std::uint32_t kPitHeight = 0x08008C48u;

constexpr std::uint32_t kBallSpeedSet = 0x0806EFAAu;  // In the ball's first state, with its speed just written: r5 the ball.
constexpr std::uint32_t kBallWaits = 0x0806E2D4u;     // Each step of the attack that lets them out: r6 the boss's data.
constexpr std::uint32_t kBallMade = 0x0806E328u;      // Right after one is made.
constexpr std::uint32_t kBodySpeedX = 8u, kBodySpeedY = 0xCu;
constexpr std::uint32_t kBossWait = 0x12u, kBossBalls = 0xAu;
constexpr std::uint32_t kHard = 0x030047C0u, kHardValue = 8u;
constexpr double kBallGravity = 0.25;  // 0x4000, in pixels a step each step.
constexpr int kBallLowest = 36;        // Over the floor at y 24: where a soldier's box is, standing or crouching.
// A byte of this file's own, in memory that a saved state brings (zero in 201 recorded states from 0x0200E2B0 up): which ball of each pair this is.
constexpr std::uint32_t kKeptBallOdd = 0x0200E2F0u;

constexpr std::uint32_t kBossHomeSet = 0x0806E42Cu;  // Right after the low place is written: r6 the boss's data.
constexpr std::uint32_t kBossHomeY = 0x1Cu;
constexpr std::int32_t kBossLow = 56 << 16, kBossRaised = 88 << 16;
constexpr std::uint32_t kBounceTimed = 0x0806F87Cu;  // The blue eye's step, when it is not sweeping: r2 its timer, and a ray when its low 4 bits are 0.

constexpr std::uint32_t kBeamPiecesMade = 0x08069AF6u;  // After the second piece is placed: r5 the cannon's data, r7 the cannon.
constexpr std::uint32_t kNewActor = 0x080041E0u, kNoActor = 0x020004E0u, kPlaceFromParent = 0x08006E70u, kBeamPiece = 0x08069CDDu, kActorParent = 0x14u;
constexpr int kBeamThirdPiece = 0xA8;
// After the second piece of the beam's end is placed, in the two places that make them: r5 points to the cannon's data, r6 is that piece, r7 the cannon.
constexpr std::uint32_t kBeamEndMade = 0x08069C9Eu, kBeamEndMadeFromWait = 0x08069A98u, kBeamEndPiece = 0x08069E01u;
// An actor's flips are the low two bits of its +0x27, sideways and up and down, which its draw (0x08011800) adds to its animation's own.
constexpr std::uint32_t kActorFlipsWord = 0x24u, kFlipSideways = 0x01000000u, kFlipUpsideDown = 0x02000000u;
// A frame upside down goes as far under its actor's place as it went over it, so that one's place is 256 over the second piece's.
struct BeamEndPiece {
    int over_parent;
    std::uint32_t flips;
};
constexpr BeamEndPiece kBeamEndPieces[] = {{0x20 + 256, kFlipSideways | kFlipUpsideDown}, {0x60, kFlipSideways}};
constexpr std::uint32_t kBeamBoxHeight = 0x083CB8E4u + 6u, kRomBase = 0x08000000u;
constexpr std::uint16_t kBeamHeight = 94u, kBeamTaller = 134u;
// A call to the game's code that comes back here, as a guest BL would, with a return address that is nowhere in the game.
constexpr std::uint32_t kReturnsHere = 0xF0000001u;

bool g_on = false;
bool g_beam_box_set = false;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

void write16(std::uint32_t address, int value) {
    const std::uint32_t word = address & ~3u, shift = (address & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (static_cast<std::uint32_t>(value & 0xFFFF) << shift));
}

std::uint32_t regions_of(std::uint32_t level) { return msa::read32(msa::read32(kLevels + level * kLevelSize) + kLevelRegions); }

// The shaft of the level being played, or null.
const Shaft* shaft_here() {
    static std::uint32_t s_regions = 0u;
    static const Shaft* s_shaft = nullptr;
    const std::uint32_t regions = msa::read32(kLayers + kLayerRegions);
    if (regions == s_regions) return s_shaft;
    s_regions = regions;
    s_shaft = nullptr;
    for (const Shaft& shaft : kShafts) {
        if (regions_of(shaft.level) == regions) s_shaft = &shaft;
    }
    return s_shaft;
}

void way_out_tested(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t manager = msa::read32(kLevelManager + kActorData);
    if (msa::read8(manager + kLoadedMission) != kStairsMission || msa::read8(manager + kLoadedPart) != kStairsPart) return;
    const std::uint32_t data = msa::read32(g_cpu.R[0] + kActorData);
    if (msa::read32(data + kBoxPlace) != kGameBoxPlace || msa::read32(data + kBoxSize) != kGameBoxSize) return;
    msa::write32(data + kBoxPlace, kLowerBoxPlace);
    msa::write32(data + kBoxSize, kLowerBoxSize);
}

void map_word(std::uint32_t) {
    if (!g_on || g_cpu.R[7] == 0u) return;
    const Shaft* shaft = shaft_here();
    if (shaft == nullptr) return;
    const int x = static_cast<int>(g_cpu.R[12] & 0xFFFFu);
    const int y = msa::read16(kLayers + kLayerWorldHeight) - 1 - static_cast<int>(g_cpu.R[5] & 0xFFFFu);
    if (y >= 0 && y < 8 && x >= shaft->left && x < shaft->right) g_cpu.R[7] = 0u;
}

// A way out at the bottom of a shaft goes down, once, with its box from there to far under it.
void way_out_steps(std::uint32_t) {
    if (!g_on) return;
    const Shaft* shaft = shaft_here();
    if (shaft == nullptr || shaft->level == kEndLevel) return;
    const std::uint32_t actor = g_cpu.R[0], data = msa::read32(actor + kActorData), body = msa::read32(actor + kActorBody);
    if (s16(data + kWayBoxX) != -50 || s16(data + kWayBoxWidth) != 100 || s16(data + kWayBoxY) != 0 || s16(data + kWayBoxHeight) > 16) return;
    if (static_cast<std::int32_t>(msa::read32(body + kBodyY)) >> 16 != 0) return;
    msa::write32(body + kBodyLocalY, static_cast<std::uint32_t>(-kDrop) << 16);
    msa::write32(body + kBodyY, static_cast<std::uint32_t>(-kDrop) << 16);
    msa::write32(body + kBodyPreviousY, static_cast<std::uint32_t>(-kDrop) << 16);
    write16(data + kWayBoxX, -50 - kDrift);
    write16(data + kWayBoxWidth, 100 + 2 * kDrift);
    write16(data + kWayBoxY, -kFarUnder);
    write16(data + kWayBoxHeight, kFarUnder);
}

bool pit_height(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    const Shaft* shaft = shaft_here();
    const int x = static_cast<std::int16_t>(cpu->R[0] & 0xFFFFu);
    if (shaft == nullptr || x < shaft->left - kDrift || x >= shaft->right + kDrift) return false;
    cpu->R[0] = static_cast<std::uint32_t>(-2 * kFarUnder);
    msa::guest_return(cpu);
    return true;
}

// Part 29: not yet the mission's end while the player has not fallen that low.
void end_step(std::uint32_t) {
    if (!g_on || g_cpu.R[4] != 2u || msa::read8(kEndStepState) != 1u) return;
    if (regions_of(kEndLevel) != msa::read32(kLayers + kLayerRegions)) return;
    const int feet = static_cast<std::int32_t>(msa::read32(msa::read32(kPlayer + kActorBody) + kBodyY)) >> 16;
    if (feet > -kDrop) g_cpu.R[4] = 3u;
}

void ball_starts(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t body = msa::read32(g_cpu.R[5] + kActorBody);
    if (msa::read8(kHard) != kHardValue) {
        const std::int32_t sideways = static_cast<std::int32_t>(msa::read32(body + kBodySpeedX));
        msa::write32(body + kBodySpeedX, static_cast<std::uint32_t>(sideways * 4 / 3));
    }
    const int depth = (static_cast<std::int32_t>(msa::read32(body + kBodyLocalY)) >> 16) - kBallLowest;
    if (depth <= 0) return;
    const std::int32_t down = static_cast<std::int32_t>(std::sqrt(2.0 * kBallGravity * depth) * 65536.0);
    if (-down < static_cast<std::int32_t>(msa::read32(body + kBodySpeedY))) msa::write32(body + kBodySpeedY, static_cast<std::uint32_t>(-down));
}

// The wait counts by two.
void ball_waits(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t data = g_cpu.R[6];
    write16(data + kBossWait, static_cast<int>(msa::read16(data + kBossWait)) + 1);
}

// And the count by halves: every other ball is not counted.
void ball_made(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t data = g_cpu.R[6], odd = msa::read32(kKeptBallOdd) ^ 1u;
    msa::write32(kKeptBallOdd, odd);
    if (odd != 0u && msa::read16(data + kBossBalls) > 0u) write16(data + kBossBalls, static_cast<int>(msa::read16(data + kBossBalls)) - 1);
}

void boss_home_set(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t data = g_cpu.R[6];
    if (static_cast<std::int32_t>(msa::read32(data + kBossHomeY)) == kBossLow) msa::write32(data + kBossHomeY, static_cast<std::uint32_t>(kBossRaised));
}

void bounce_timed(std::uint32_t) {
    if (g_on && (g_cpu.R[2] & 0x1Fu) == 8u) g_cpu.R[2] = 0u;
}

std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1, std::uint32_t r2) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0;
    g_cpu.R[1] = r1;
    g_cpu.R[2] = r2;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    const std::uint32_t result = g_cpu.R[0];
    g_cpu = saved;
    return result;
}

void beam_pieces_made(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t shared = msa::read32(g_cpu.R[5]);
    const std::uint32_t piece = guest_call(kNewActor, msa::read32(g_cpu.R[7] + kActorParent), kBeamPiece, 0u);
    if (piece == 0u || piece == kNoActor) return;
    guest_call(kPlaceFromParent, piece, 0u, static_cast<std::uint32_t>(kBeamThirdPiece));
    msa::write32(msa::read32(piece + kActorData), shared);
}

void beam_end_made(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t shared = msa::read32(g_cpu.R[5]), parent = msa::read32(g_cpu.R[7] + kActorParent);
    for (const BeamEndPiece& more : kBeamEndPieces) {
        const std::uint32_t piece = guest_call(kNewActor, parent, kBeamEndPiece, 0u);
        if (piece == 0u || piece == kNoActor) return;
        msa::write32(piece + kActorFlipsWord, msa::read32(piece + kActorFlipsWord) | more.flips);
        guest_call(kPlaceFromParent, piece, 0u, static_cast<std::uint32_t>(more.over_parent));
        msa::write32(msa::read32(piece + kActorData), shared);
    }
}

// There is no machine yet when features install, so the box is set on a frame, and again when this is turned on or off.
void set_beam_box() {
    const gba::GbaBus* bus = gbarecomp::active_bus();
    if (bus == nullptr || kBeamBoxHeight - kRomBase + 2u > bus->rom_size()) return;
    std::uint8_t* rom = const_cast<std::uint8_t*>(bus->rom_ptr());
    const std::uint16_t height = g_on ? kBeamTaller : kBeamHeight;
    rom[kBeamBoxHeight - kRomBase] = static_cast<std::uint8_t>(height);
    rom[kBeamBoxHeight - kRomBase + 1u] = static_cast<std::uint8_t>(height >> 8);
    g_beam_box_set = true;
}

// An item made where nothing is under it, down to the world's bottom, but there is a floor over it, as inside of a pillar, which for the game's map is only walls and a top, would
// fall forever. It comes out over that floor. The game's own places have none of these: it is for those of the player's editor.
constexpr std::uint32_t kItemStarts = 0x0805878Cu, kBodyX = 0x14u;
constexpr int kFloorOver = 96, kTile = 8;
void item_starts(std::uint32_t) {
    const std::uint32_t body = msa::read32(g_cpu.R[0] + kActorBody);
    const int x = static_cast<std::int16_t>(msa::read16(body + kBodyX + 2u)), y = static_cast<std::int16_t>(msa::read16(body + kBodyY + 2u));
    int top = 0;
    if (!g_on || y < 0 || msa::moving_floor_under(x, y, &top)) return;
    for (int under = y; under >= 0; under -= kTile) {
        if (msa::map_holds(x, under)) return;
    }
    for (int over = y + kTile; over <= y + kFloorOver; over += kTile) {
        if (!msa::map_holds(x, over) || !msa::floor_top(x, over, &top)) continue;
        const std::uint32_t up = static_cast<std::uint32_t>(top + 1 - y) << 16u;
        for (const std::uint32_t at : {kBodyLocalY, kBodyY, kBodyPreviousY}) msa::write32(body + at, msa::read32(body + at) + up);
        return;
    }
}

void sarubia_stands(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t tank = g_cpu.R[0];
    for (int number = 0; number < msa::actors_made(); ++number) {
        const std::uint32_t actor = msa::actor_at(number);
        if (actor != tank && std::find(std::begin(kDrives), std::end(kDrives), msa::read32(actor + kActorState)) != std::end(kDrives)) return;
    }
    guest_call(kSongStops, kEngine, 0u, 0u);
}

// Who has fallen down a shaft stays there, under the view. At the Dungeon's end the mission is won as the soldier falls, and the tally holds that end for
// seconds: at 2000 under the world the fall was a pit, which with the arcade's lives brought the soldier back, standing inside, as the points were counted.
void hold_under(std::uint32_t actor) {
    const std::uint32_t body = actor != 0u ? msa::read32(actor + kActorBody) : 0u;
    if (body == 0u || (static_cast<std::int32_t>(msa::read32(body + kBodyLocalY)) >> 16) >= -kHeldUnder) return;
    for (const std::uint32_t place : {kBodyLocalY, kBodyY, kBodyPreviousY}) msa::write32(body + place, static_cast<std::uint32_t>(-kHeldUnder) << 16);
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (!g_beam_box_set) set_beam_box();
    if (!g_on || msa::read32(kLevelManager + kManagerState) == kFreeState || shaft_here() == nullptr) return;
    hold_under(kPlayer);
    hold_under(msa::second_soldier());
}

// ----- Bats.

constexpr std::uint32_t kBatHits = 0x08034EF0u, kBatGoesFor = 0x14u, kActorDead = 0xBCu, kActorFlips = 0x27u, kSteps = 0x03002B00u;
constexpr std::uint8_t kIsDead = 0x80u;
constexpr double kRoundAcross = 30.0, kRoundUp = 10.0, kRoundOver = 30.0, kRoundSteps = 72.0, kComesRound = 8.0, kRoundFastest = 3.5;

bool bat_hits(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t bat = cpu->R[0], leads = msa::read32(bat + kActorParent);
    if (!g_on || msa::is_golden_bat(bat) || msa::actor_number(leads) < 0) return false;
    const std::uint32_t soldier = msa::read32(msa::read32(leads + kActorData) + kBatGoesFor);
    if (soldier == 0u || (msa::read8(soldier + kActorDead) & kIsDead) == 0u) return false;
    const std::uint32_t body = msa::read32(bat + kActorBody), aim = msa::read32(leads + kActorBody);
    // Each one at another point of the round.
    const double along = (msa::read16(kSteps) + msa::actor_number(bat) * 29) * 2.0 * 3.14159265358979 / kRoundSteps;
    const auto away = [body, aim](std::uint32_t axis, double more) { return (static_cast<std::int32_t>(msa::read32(aim + axis)) - static_cast<std::int32_t>(msa::read32(body + axis))) / 65536.0 + more; };
    const auto speed = [](double way) { return static_cast<std::int32_t>(std::clamp(way / kComesRound, -kRoundFastest, kRoundFastest) * 65536.0); };
    const std::int32_t x = speed(away(kBodyX, kRoundAcross * std::cos(along))), y = speed(away(kBodyY, kRoundOver + kRoundUp * std::sin(2.0 * along)));
    msa::write32(body + kBodySpeedX, static_cast<std::uint32_t>(x));
    msa::write32(body + kBodySpeedY, static_cast<std::uint32_t>(y));
    gbarecomp::active_bus()->write8(bat + kActorFlips, static_cast<std::uint8_t>((msa::read8(bat + kActorFlips) & 0xFEu) | (x >= 0 ? 1u : 0u)));
    msa::guest_return(cpu);
    return true;
}

void install() {
    msa::before(kBossHomeSet, boss_home_set);
    msa::before(kBounceTimed, bounce_timed);
    msa::before(kBeamPiecesMade, beam_pieces_made);
    msa::before(kBeamEndMade, beam_end_made);
    msa::before(kBeamEndMadeFromWait, beam_end_made);
    msa::before(kBallSpeedSet, ball_starts);
    msa::before(kBallWaits, ball_waits);
    msa::before(kBallMade, ball_made);
    msa::before(kWayOutTest, way_out_tested);
    msa::before(kMapRead, map_word);
    msa::before(kItemStarts, item_starts);
    msa::before(kWayOutStep, way_out_steps);
    msa::before(kEndStepTest, end_step);
    for (const std::uint32_t place : kSarubiaEnds) msa::before(place, sarubia_stands);
    msa::replace("game_fixes_pit", kPitHeight, pit_height);
    msa::replace("game_fixes_bat", kBatHits, bat_hits);
}

void changed(bool on) {
    g_on = on;
    set_beam_box();
}

}  // namespace

MSA_LIVE_FEATURE(game_fixes, "game_fixes", nullptr, install, frame, changed);
