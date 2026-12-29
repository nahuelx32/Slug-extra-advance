// The arcade's difficulty: attacks of bosses and enemies changed as the player asked, each from a mark of the player's (F10 or L3, diagnostics/attacks).
// One switch, arcade_difficulty, and its numbers in arcade_difficulty.ini, which is read again when it changes, so that the player can tune them as the
// game runs. Off, or with a number at what the game has, each attack is the game's own.
//
// Mission 1's boss, the tank (type 0x76, code from 0x08064288). Read from the ROM: its data +1 has flags that its parts share, +2 its second half, +0xA
// where it goes, +0xC and +0xE the cannon's count and wait, +0x10 what it is doing (2: the gun is out).
//
// Its gun. 0x08065B48(boss, flags, count) makes a timer actor (0x08065B94) that, once the gun is out (flag 2), waits 60 steps and then asks for a bullet
// (flag 0x10) every 24, count times, and ends the attack (flag 8). The gun's own actor fires on that flag, at any step, and the boss asked for one bullet
// as it started. So it was 4 single bullets, or 2 from afar. Here the timer is held back, and bullets are asked for in bursts: two bursts of three, then
// two shells of the cannon at the soldier, then two bursts again. From afar, one burst.
//
// Its cannon. 0x08064BBC starts it with a count of 3, and its state 0x08064BDC fires one every time its wait runs out, by 0x08065D28(boss, count left),
// which takes the shell's speed sideways from a table of three: 6.25, 4 and 2 pixels a step, for a flight of 37 steps. Here the count is as many as
// the list of speeds in the file has, 6 as it comes, one right after the other, each with its own speed, so that they land all over the floor.
//
// Its jump, in its second half: 0x0806488C starts one. Here two soldiers of Mission 1 come in with each, one from each side of the view. Not with the
// jump it comes into the room with, from 0x08064698.
//
// Its life: 3600, or 5400 in Hard, written at 0x08064684 as it is made, and its second half starts under a third of it, 1200 or 1800, tested at
// 0x080644FC each step. Both are multiplied here, so the second half is still its last third.
//
// Mission 2's boss, the two tanks (type 0x77, code from 0x080666A0, one after the other with the same code: its data +0xD is not 0 for the second).
// Its cannon is an actor of its own, which turns to three aims and fires one shell at each (0x080674EC), a shell that goes up and lands 122 to the left
// of where it starts, under it, or 122 to the right, and sets the stretch of floor it lands on on fire. Here each aim fires its share of a list of places
// to land on, from the file: six for the first tank, with nothing under the cannon. The second tank fires as it crosses the room, three shells behind
// it and one more as it stops: here those four shots lay a row along the floor, a shell for each of its stretches, from the side the tank comes from,
// but for the last fifth of the room, where the tank stops. A shell is a child of the tank and went with it as it flew: here it flies on its own. A soldier that throws grenades stands on the first tank, with a floor that only it has, and with the second one soldiers come in
// from the sides of the view every so often.
//
// Mission 3's boss, the train (type 0x78, code from 0x08068800). Its parts are actors of their own, children of the main one: two turrets whose shots
// come up through the soldier's floor (code 0x08069FC4 to 0x0806A420, and their shots' to 0x0806A70C), two launchers of mines (from 0x0806A784), and
// the cannon of the beam, in its middle. A turret aims, waits 12 steps, 6 in the train's second half, and fires, 19 steps in all: here it waits less,
// so that it fires half as often again, and its shots run half as fast again, by a step more of their own every other step. A launcher fires three mines, each by
// the angle it has, which land within 90 of it: here two for each, six in all, which land spread over the floor that the view shows. And the train
// went from x 120 to 264, by numbers in its code. Its beam is 25 to each side of the cannon and the soldier's box 6 to each side of the soldier, whose
// walls are at 40 and 344 with the wider view, so 49 pixels by each wall were out of the beam's reach: here as few as the file says, 10 as it comes.
//
// Mission 4's boss, the plane (type 0x79, code from 0x0806B368). Its main actor is always in state 0x0806B734, a machine by its data +0x22, with +0x24
// a step of it and +0x26, +0x28 and +0x2A counts. Its two guns are a record of 4 bytes each at its data +0 and +4 (flags: 1 turn, 2 fire, 4 firing;
// the aim asked for and the aim now, 0 to 6), with two actors each, one that turns it and one that fires: a bullet is 0x0806CCC8, whose first state
// takes its speed by the aim: here a quarter faster in all of them. Its attacks are changed, each from a mark of the player's.
// - Both guns sweep (states 4 to 6): eleven volleys, one aim on from the last each time, 27 steps apart, which land 59 pixels from each other. Here
//   each gun fires twice more between two volleys, at the aims in between.
// - One gun at a time aims at the soldier (states 2 and 3), four times, and fires twice each time, 12 steps apart: here seven
//   times, 8 apart.
// - Its hatch lets soldiers out (states 7 and 8), eight times, each time one if under four are alive: here two more of both.
// - In its second half its guns close in from the two sides, five volleys at each of four aims, and end firing straight down, which leaves the 144
//   pixels between them free (states 9 to 11). Here they go on past the middle for two aims more, across each other, and fire twice as often.
// - Its missile (state 12, its bay's record at data +8) falls and breaks on the ground with nothing but its pieces: here with the largest explosion.
// - In its second half it leaves by the top and crosses the room from one side to the other at y 152 firing down (state 13): here higher, with only
//   its lower half in view, each gun firing by itself, so that one's bullets fall between the other's, up to near the far side of the screen.
//
// The final boss (type 0x7A, code from 0x0806E060), in the fight with the platforms: its main actor is always in state 0x0806E160, a machine by its
// data +0x10, with +0xD not 0 once it is hurt, under a third of its life.
// - Its minions (state 2): it lets one out every 61 steps while under two are alive, which gives two, or every 31 for twice as long once hurt. Here
//   three, one at a time, or up to four alive at once when hurt, and each with twice its life.
// - Its balls (state 6): sixteen, one at a time, down to either side and back up. Here, before the last one, rounds of five in a row to one side
//   and then to the other, four rounds, each ball further out than the last, so that a round fills that half of the room.
// - Its rays that bounce go a quarter faster once it is hurt.
//
// And the life of all the bosses: 1.7 times the game's for Missions 2, 3 and 4, as Mission 1's has, and 2.5 times for the final one, with the life
// that their second half starts under multiplied too.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "gba_bus.h"
#include "gba_ppu.h"
#include "mods.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kActorType = 4u, kActorState = 8u, kActorParent = 0x14u, kActorFlips = 0x27u, kActorAnimations = 0x38u, kActorBody = 0xA4u, kActorData = 0xCCu;
constexpr std::uint32_t kBodyX = 0x14u;
constexpr std::uint32_t kPlayer = 0x020048A0u, kFreeActor = 0x080040A9u, kCameraX = 0x0300443Au, kWorldWidth = 0x03002BB0u + 0x81Au;
constexpr std::uint32_t kStartAnimation = 0x080115BCu, kRandom = 0x08000708u;
// A call to the game's code that comes back here, as a guest BL would, with a return address that is nowhere in the game.
constexpr std::uint32_t kReturnsHere = 0xF0000001u;

// The tank's gun: its timer's making, with the count in r2, and its step, with the actor in r0. In the timer's data.
constexpr std::uint32_t kGunTimerMade = 0x08065B48u, kGunTimerStep = 0x08065B94u;
constexpr std::uint32_t kTimerFlags = 0u, kTimerCount = 4u, kTimerWait = 6u;
constexpr std::uint32_t kFlagGunOut = 0x02u, kFlagFire = 0x10u;
constexpr std::uint32_t kNearCount = 3u;  // The game's count when the tank is near, and 1 from afar.
// Its cannon: the start, its state's step, with the boss in r0, and in the boss's data.
constexpr std::uint32_t kCannonStarts = 0x08064BBCu, kCannonStep = 0x08064BDCu, kCannonCount = 0xCu, kCannonWait = 0xEu;
// 0x08065D28(boss, which): a shell. After it is placed, at 0x08065D84, r4 has its speed sideways, with its sign.
constexpr std::uint32_t kShellFired = 0x08065D28u, kShellSpeedSet = 0x08065D84u;
constexpr std::uint32_t kBossIdle = 0x080646DDu, kIdleAnimation = 4u, kFireAnimation = 0x10u;
constexpr int kShellStartX = 32, kShellSteps = 37, kFireSteps = 19;
constexpr std::uint32_t kJumpStarts = 0x0806488Cu, kJumpsIn = 0x0806469Cu;  // The second, where the jump it comes in with returns to.
// Where its life is written, in r0, and where the life its second half starts under is tested, in r1. A life is an s16.
constexpr std::uint32_t kLifeWritten = 0x08064684u, kSecondHalfTested = 0x080644FCu;
constexpr int kMostLife = 32000;
constexpr int kSoldierOut = 12, kSoldierY = 48, kFromTheEdge = 8;

// Mission 2's tanks. The main actor's state, each step, with it in r0, and in its data.
constexpr std::uint32_t kTanksStep = 0x080666A0u, kTanksSecond = 0xDu;
// Where the cannon has just made a shell, in r0, with the cannon in r4 and its data in r5: its first word is the place of what it shares with the main
// actor, whose third byte is its aim, 0, 2 or 4. The shell's first state, and in its data its aim, which chooses how it starts: 0 and 1 from the left
// and to the left, 2 and 3 from the middle and up, 4 and 5 to the right.
constexpr std::uint32_t kTankShellMade = 0x0806750Cu, kTankShell = 0x080675B1u, kShellAim = 4u, kAimNow = 2u;
// After that start, with the shell in r4: its speeds are in its body. It loses a 32nd of its speed sideways each step, and falls 0.315 a step each step
// from 133 over the floor (from its two flights: up at 5, 49 steps, and up at 8, 64).
constexpr std::uint32_t kTankShellStarts = 0x080676A2u;
constexpr double kShellFall = 0.315, kShellHeight = 133.2;
// The floor that burns: 14 stretches of 32, each an actor at its middle, from x 32. Shots of one row come less than 40 steps apart, and rows more than 100.
constexpr int kFloorFirst = 32, kFloorStretch = 32, kFloorStretches = 14, kRowGap = 40;
constexpr std::uint32_t kStep = 0x03002B00u, kPlaceBody = 0x08009F20u, kInTheAir = 0x03004460u, kBodyY = 0x18u;
// In a shell's data, past what the game uses: a mark, where it is to land, and how much faster it goes up, in 256ths. A shell of the second tank's
// volleys has another mark: all of a volley go up alike, to the same height, so they come down together, side by side.
constexpr std::uint32_t kShellMark = 8u, kShellLands = 0xAu, kShellUp = 0xCu, kShellMarked = 0xA5C3u, kShellOfVolley = 0xA5C4u;
// The soldier's floor in that room, and in the tank's data what it shares with its cannon: flags, of which 2 is set by the cannon as it fires and
// cleared when its picture ends, 11 steps later. At rest (state 4) the main actor then counts a wait of 3 to 10 steps, at random, written as the shell
// is fired, so a shot every 13 to 20 steps. Crossing the room (state 5, step 2) it asks for a shot on any step that flag is clear, so one every 12.
// The cannon at rest does not look at that flag, only at the one that asks, 4.
constexpr int kTanksFloor = 16, kCannonFires = 9, kCrossingShot = 12;
constexpr std::uint32_t kTankFlags = 0u, kTankFiring = 2u, kTankWait = 0x14u, kTankState = 0x10u, kTankPart = 0x12u;
constexpr std::uint32_t kTankFiresAtRest = 4u, kTankCrosses = 5u, kTankCrossing = 2u;
constexpr int kNearTheCannon = 60;
// The end of 0x08000EC4, which reads the map: r7 has the word, r12 the x and r5 the row from the top, for the actor at 0x030045B8.
constexpr std::uint32_t kMapRead = 0x08000F64u, kMovingActor = 0x030045B8u, kWorldHeight = 0x03002BB0u + 0x81Cu;
constexpr std::uint32_t kRemoveActor = 0x08004334u, kNewActor = 0x080041E0u, kNoActor = 0x020004E0u;
constexpr std::uint32_t kPool = 0x02004AE0u, kPoolSize = 128u, kActorSize = 0xD0u, kActorPriority = 0x2Fu, kActorDepth = 0x34u, kBodyLocalX = 0u;
constexpr std::uint32_t kBazookaType = 0x1Cu, kGrenadierType = 0x0Cu;
constexpr int kTankTop = 120, kFloorY = 24;
// A stretch of floor on fire, each step, with it in r0: its data +5 counts the steps left, from 80, and it burns until 32 are left, as it goes out.
constexpr std::uint32_t kFloorBurns = 0x08068510u, kFireLeft = 5u;
constexpr std::uint32_t kActorLife = 0xA8u;

// Mission 3's train. The main actor's state, each step, with it in r0. The code of its turrets and of their shots, and the actor that runs, for a call.
constexpr std::uint32_t kTrainStep = 0x08068BE0u, kShotCodeFirst = 0x0806A420u, kShotCodeEnd = 0x0806A70Cu, kActorRunning = 0x02000630u;
// A turret's wait before it fires, each step, with it in r0: its data +6 counts it down, from 12 or 6, and the rest of its round takes 7 steps.
constexpr std::uint32_t kTurretWaits = 0x0806A334u, kTurretWait = 6u;
constexpr int kTurretRest = 7;
constexpr std::uint32_t kTrainSecondHalf = 0x1Du;  // In the main actor's data: not 0 under a part of its life.
// A launcher has just made a mine, in r0, with the launcher in r6 and its data in r5: its first word is the place of its flags, and +5 its angle, 0 to 8.
// The mine is placed from the launcher by the table at 0x083E30A0 (0x08006DA8), and its first state takes its speeds by that angle, 4 to -4 sideways
// and 6 up, and ends at 0x0806AAF2, with the mine in r4. In flight (0x0806AB14), each step: its speed sideways loses a 32nd, its speed up loses a 32nd
// of the speed sideways, with its sign, and 0x5000, and both are added to its place. It goes up through the soldier's floor, at y 96, and lands on it
// coming down. One that lands out of x 56 to 328, by two words of the ROM, blows up there: the GBA's picture.
constexpr std::uint32_t kMineMade = 0x0806A8ECu, kMineState = 0x0806A9E1u, kMineStarts = 0x0806AAF2u, kMinePlaces = 0x083E30A0u, kPlaceFrom = 0x08006DA8u;
constexpr std::uint32_t kMineKind = 4u, kMineAngle = 5u, kMineMark = 0x10u, kMineLands = 0x12u, kMineMarked = 0x5AC3u;
constexpr int kMineLaunches = 3, kMinesApart = 90, kMineFall = 0x5000, kMineUp = 0x60000, kMineFloor = 96;
constexpr std::uint32_t kMinesFromWord = 0x0806AC24u, kMinesWideWord = 0x0806AC28u, kMinesFromGame = 0xFFC7FFFFu, kMinesWideGame = 0x010FFFFEu;
constexpr int kMinesLeft = 48, kMinesRight = 376;
// Where the train stops, in its code, at five places, one for each way it has of moving. Its left end, x 120: 0xF0 shifted 15 at two of them, and the
// word 0x0077FFFF at the other three. Its right end, x 264: the word 0x0107FFFF at those two, and 0x84 shifted 17 at those three.
constexpr std::uint32_t kTrainLeftNumbers[] = {0x08068D20u, 0x08069402u}, kTrainLeftWords[] = {0x08068E28u, 0x08068FB4u, 0x080692B4u};
constexpr std::uint32_t kTrainRightWords[] = {0x08068D6Cu, 0x08069420u}, kTrainRightNumbers[] = {0x08068E2Cu, 0x08068FB8u, 0x080692B8u};
constexpr std::uint32_t kRomBase = 0x08000000u, kTrainLeftEnd = 0x0077FFFFu, kTrainRightEnd = 0x0107FFFFu;
// The soldier's walls in that room with the wider view, and how far from the cannon the beam still hits a soldier: 25 of its box and 6 of the soldier's.
constexpr int kTrainWallLeft = 40, kTrainWallRight = 344, kBeamReach = 31;
// More of what this keeps, as the first place is full: the turrets' share of a step, the mines of this round and the step of the last one.
constexpr std::uint32_t kKeptMore = 0x0200F800u;
constexpr std::uint32_t kKeptTurretShare = kKeptMore, kKeptMines = kKeptMore + 4u, kKeptMineStep = kKeptMore + 8u;

// The plane. Its main state, with it in r0, and in its data: its two guns' records, its state, that state's step and three counts, and where it goes.
constexpr std::uint32_t kPlaneStep = 0x0806B734u, kPlaneTail = 0x0806C464u;
constexpr std::uint32_t kGunAsked = 1u, kGunAim = 2u, kPlaneState = 0x22u, kPlaneSub = 0x24u, kPlaneCount = 0x26u, kPlaneWait = 0x2Au, kPlaneToX = 0x50u, kPlaneToY = 0x54u;
constexpr std::uint32_t kStateAimedFires = 3u, kStateSweepWaits = 5u, kStateSweepFired = 6u, kStatePass = 13u, kPassCrossing = 1u;
// A gun's firing actor at rest and firing, and a bullet: its first state, the block that state ends with, where r6 has it, and the two tables by the
// aim, where it starts from the gun (s16 x and y) and its speed (two words), which is a fifth more in Hard.
constexpr std::uint32_t kGunAtRest = 0x0806CB2Du, kGunFires = 0x0806CBF9u, kPlaneBullet = 0x0806CCC9u, kPlaneBulletStarts = 0x0806CDF0u;
constexpr std::uint32_t kBulletPlaces = 0x083E30E8u, kBulletSpeeds = 0x083E310Cu, kRank = 0x030047C0u, kRankHard = 8u;
constexpr std::uint32_t kBulletMark = 0x10u, kBulletSpeedX = 0x14u, kBulletSpeedY = 0x18u;
// A sweep's volleys are 27 steps apart, and the wait that the boss counts starts 7 steps after one.
constexpr int kSweepSteps = 27, kSweepWaitFrom = 7;
// Where the aimed gun is about to fire, and where a hatch round is counted, for one hatch and for both: the boss's data is in r6 in all three.
constexpr std::uint32_t kAimedFires = 0x0806B9C2u, kHatchCounted = 0x0806BCEAu, kHatchesCounted = 0x0806BDDCu;
constexpr std::uint32_t kAimedShots = 2u, kHatchRounds = 8u, kHatchesRounds = 16u;
// A hatch asks how many soldiers are alive, and lets one out under four: where that count comes back, in r0.
constexpr std::uint32_t kHatchAsked = 0x0806D65Eu, kSoldiersAlive = 4u;
// Where it is about to count the steps to the aimed gun's next shot, 8 of them, and how many of those go by at once so many percent faster.
constexpr std::uint32_t kAimedWaits = 0x0806B9B0u;
constexpr int kAimedWait = 8, kAimedEvery = 12;
// The guns that close in: turning to the next aim, firing at it, and then the missile, whose first steps still have them firing. Where it is about to count an
// aim done, three of them, by the count at +0x28. A gun's second state as it fires, and the step of its five that the shot between two goes on.
constexpr std::uint32_t kStateClosingTurns = 10u, kStateClosing = 11u, kStateMissile = 12u, kClosingAimDone = 0x0806BF20u, kPlaneCount2 = 0x28u, kClosingAims = 3u;
constexpr std::uint32_t kGunFiring = 0x0806CC85u, kStraightDown = 3u, kGunTurns = 1u, kGunBusy = 4u, kBetweenShots = 3u;
// The missile as it is about to break on the ground, with it in r0, and the game's explosion of a grenade, which nothing else but a Japanese soldier makes.
constexpr std::uint32_t kMissileBreaks = 0x0806D3D0u, kGrenadeBlast = 0x0802C5EDu, kScaleX = 0x22u, kScaleY = 0x24u, kTwice = 0x200u;
// The pass: where it is about to count for a volley, with the boss in r7. The two guns are 72 to each side of the plane, which crosses at 8 pixels a step, so
// one is this many steps behind the other. And the state of a gun that has just fired.
constexpr std::uint32_t kPassCounts = 0x0806C3A4u, kGunFired = 0x0806CB09u;
constexpr int kPassHeight = 0x98, kGunsApart = 18;
constexpr std::uint32_t kPassRaised = 1u, kPassStep = 0x100u;
constexpr std::uint32_t kKeptSweepAim = kKeptMore + 0x10u, kKeptSweepDone = kKeptMore + 0x14u, kKeptAimedMore = kKeptMore + 0x18u, kKeptHatchMore = kKeptMore + 0x1Cu;
constexpr std::uint32_t kKeptPassOn = kKeptMore + 0x20u, kKeptClosingMore = kKeptMore + 0x2Cu, kKeptClosingSteps = kKeptMore + 0x30u;

// Where the other bosses' lives are written, with the life in r0, and where the life that a second half starts under is about to be compared.
// The tanks: the main actor as it is made, its cannon, and the main actor again for each tank, where r0 has the life's place, just written.
constexpr std::uint32_t kTanksLife = 0x080670DCu, kTankCannonLife = 0x080672F0u, kTankLifeAgain = 0x0806675Au;
constexpr std::uint32_t kTrainLife = 0x08068BBCu, kTrainHalfTested = 0x08068A38u;   // The second in r2.
constexpr std::uint32_t kPlaneLife = 0x0806B6F2u, kPlaneHalfTested = 0x0806C4C2u;   // The second in r1.
constexpr std::uint32_t kFinalLife = 0x0806E0E8u, kFinalEyeLife = 0x0806F5F8u, kFinalHurtTested = 0x0806E698u;  // The last in r1.

// The final boss. Its main state, with it in r0, and in its data: flags (1: its launcher is open), minions alive, hurt, its state and that state's
// step, the balls made and the wait for the next one, and the minions' own wait.
constexpr std::uint32_t kFinalStep = 0x0806E160u;
constexpr std::uint32_t kFinalFlags = 0u, kFinalBalls = 0xAu, kFinalHurt = 0xDu, kFinalState = 0x10u, kFinalWait = 0x12u, kFinalSub = 0x14u, kFinalMinions = 0x28u, kFinalMinionWait = 0x2Au;
constexpr std::uint32_t kStateMinions = 2u, kStateBalls = 6u, kBallsGoing = 1u, kBallsHeldAt = 15u;
// 0x08070068(boss) lets a minion out. Its first state, after its tiles, with it in r5: its life is 120, and its tiles are 20 of the boss's own, at
// one of two places by which of two it is, as are its shot's 16 (0x0807054A, with the shot in r5). More than two at once need tiles of their own.
constexpr std::uint32_t kMinionOut = 0x08070068u, kMinionStarts = 0x080700ECu, kMinionShotStarts = 0x0807054Au, kAskForBlocks = 0x0805B8F0u;
constexpr std::uint32_t kMinionTiles = 0x20u, kMinionShotTiles = 0x10u;
constexpr int kMinionLife = 120, kMinionsHurt = 2, kMinionsSteps = 120, kMinionsHurtEvery = 30;
// A ball: 0x080041E0(boss, 0x0806EEF9, 0x10), placed 12 over the boss by 0x0800750C. Its first state gives it a speed, which loses a 32nd sideways
// each step and 0x4000 down, so it goes down, turns and leaves by the top.
constexpr std::uint32_t kBallState = 0x0806EEF9u, kPlaceOver = 0x0800750Cu, kBodyLocalY = 4u;
constexpr double kBallFall = 0.25;
constexpr int kBallLowest = 36;
// A ray that bounces, each step, with it in r7: 4 pixels a step, or 6 once the boss is hurt in Hard, set again at each bounce.
constexpr std::uint32_t kRayMoves = 0x0806FF98u;
constexpr std::uint32_t kKeptMinionWait = kKeptMore + 0x24u, kKeptBallRounds = kKeptMore + 0x28u, kBallRoundsDone = 0xFFFFu;

// Allen, the sub-boss of Mission 5 part 15 (type 0x75, code from 0x08053D88). Read from the ROM: his data has +0 the soldier he goes for, +4 his fall
// in a jump, +0x12 flags (1 no gun, 2 no knife, 4 he still has another fight in him: 6 with the gun and 1 with the knife), +0x1C not 0 in the air,
// +0x22 the way he walks, 0 right and 0xFF left, +0x2A steps in which nothing hits him and he does not use the knife. His walk, 0x08054850, asks a row
// of questions and the last yes is his next state: fire, knife, grenade, turn, jump, hop. 0x08054378 is the end of each of his steps.
// His life comes from a table by the rank, 0x0802E090, as he is made and again as he loses the gun: r0 has it at these two.
constexpr std::uint32_t kAllenLife = 0x080545AEu, kAllenLifeAgain = 0x0805553Cu, kAllenStepEnds = 0x08054378u, kAllenLosesGun = 0x08055520u;
constexpr std::uint32_t kAllenType = 0x75u, kAllenFlags = 0x12u, kAllenInAir = 0x1Cu, kAllenWay = 0x22u, kAllenFall = 4u;
constexpr std::uint32_t kAllenNoGun = 1u, kAllenNoKnife = 2u, kAllenHasMore = 4u;
// His states, and where the end of a step returns to in three of them.
constexpr std::uint32_t kAllenDecides = 0x080547E5u, kAllenWalks = 0x08054851u, kAllenTurns = 0x080549ADu, kAllenJumps = 0x08054CBDu, kAllenHops = 0x08054D91u;
constexpr std::uint32_t kAllenOffEdge = 0x08054BBDu, kAllenKnife = 0x08054DE1u, kAllenKnifeOn = 0x08054E11u, kAllenLaughs = 0x08054751u;
constexpr std::uint32_t kAllenWalkEnds = 0x08054909u, kAllenKnifeEnds = 0x08054E65u;
// His laugh is his entrance's state, 0x08054750, which starts an animation and goes on in 0x08054798. With the gun that animation is the one he comes
// in with: eight frames of him drawn from 84 rows up down to his place, one landing, and then the laugh, from its sound on (05 6A, 90 bytes in).
// A laugh after a kill starts there, or he was seen in the air and coming down where he stood (the player's bug mark). An actor's animation is the
// record at its +0x78, with +0 where it is in its list of commands and +8 where that list starts (0x080115DC writes both, 0x08011638 reads on from +0).
constexpr std::uint32_t kAllenLaughGoesOn = 0x08054798u, kActorAnimation = 0x78u, kAnimationAt = 0u, kAnimationStart = 8u;
constexpr std::uint32_t kAllenDropLength = 90u, kAnimationSound = 0x05u, kAllenLaughSound = 0x6Au;
// 0x08054D34 is where every jump of his goes into the air, with its speeds set, and 0x08055498 the hit of his knife's animation, 0x0805E018 with this record.
constexpr std::uint32_t kAllenInTheAir = 0x08054D34u, kAllenKnifeHits = 0x08055498u, kAttackTested = 0x0805E018u, kAllenKnifeRecord = 0x080A1130u;
constexpr std::uint32_t kBodySpeedX = 8u, kBodySpeedY = 0xCu, kActorDead = 0xBCu, kDeadBit = 0x80u, kActorWasHit = 0xB4u, kLevelLoads = 0x08009090u;
constexpr std::uint32_t kItemCodeFirst = 0x08058700u, kItemCodeEnd = 0x0805A800u, kItemSteps = 2u, kItemIsTaken = 0x0805A59Du;
constexpr std::uint32_t kAllenGunMark = 0x74u, kIsAllenGun = 0xA5DAu;  // In that item's data, free there.
constexpr double kAllenGravity = 1.5625;                    // 0x19000, a step.
constexpr double kAllenJumpUp = 14.92, kAllenLeapFlat = 9.5;  // His own jump's start, 0xEEB33, and a lower one for a leap along a floor.
constexpr int kAllenStillRange = 12, kAllenLeapRest = 16, kAllenLaughWaits = 60;
// The hit with the gun in his hands: a frame of the sheet for each step of the knife's state, which lasts 14, and the step it hits on, once, as the game's:
// the swing is in its frames 6 to 8. Each swing of his knife costs him 25 of his own life, in the game too, with everything off.
constexpr int kAllenHitFrames = 12, kAllenHitAt = 7;
// Where the sheet goes from the point he is drawn at, his feet: looking right, as the sheet has him, and looking left.
constexpr int kAllenHitLeft = -41, kAllenHitLeftMirrored = -54, kAllenHitTop = -45;
constexpr int kAllenGunLeft = -32, kAllenGunTop = -15, kAllenGunAhead = 24;

// What this keeps, in memory that a saved state brings (all zero in the states from before): the gun's place in its list and its wait, which list, the
// cannon just started, the steps until the tank's own picture comes back after a shell fired from the gun's attack, and the soldiers that came to help.
constexpr std::uint32_t kKept = 0x0203FB80u;
constexpr std::uint32_t kKeptGunAt = kKept, kKeptGunWait = kKept + 4u, kKeptGunList = kKept + 8u, kKeptCannonNew = kKept + 0xCu, kKeptPicture = kKept + 0x10u;
constexpr std::uint32_t kKeptHelpers = kKept + 0x20u, kKeptHelperTypes = kKept + 0x40u, kHelperSlots = 8u;
constexpr std::uint32_t kListNear = 1u, kListFar = 2u;
// The tanks': the soldier with grenades and the steps until the next one, the steps to the next soldiers from the sides, which side, and who they are.
constexpr std::uint32_t kKeptGrenadier = kKept + 0x60u, kKeptGrenadierWait = kKept + 0x64u, kKeptSoldiersWait = kKept + 0x68u, kKeptSoldiersSide = kKept + 0x6Cu;
constexpr std::uint32_t kKeptSideSoldiers = kKept + 0x70u, kSideSoldierSlots = 2u;
// The second tank's row: which shot of it comes next, with the way it goes in the next byte, and the step of the last one.
constexpr std::uint32_t kKeptRow = kKept + 0x78u, kKeptRowStep = kKept + 0x7Cu;

// Allen's: who he is, the steps of his hit, the gun he left, flags (1 the gun was left, 2 a laugh is owed), the step that laugh is from, where the
// soldier stood and for how long, the steps left of going for it, a leap's speeds until he is in the air, the steps until the next one, and who was dead.
constexpr std::uint32_t kKeptAllen = kKeptMore + 0x40u, kKeptAllenHit = kKeptMore + 0x44u, kKeptAllenGun = kKeptMore + 0x48u, kKeptAllenFlags = kKeptMore + 0x4Cu;
constexpr std::uint32_t kKeptAllenLaugh = kKeptMore + 0x50u, kKeptAllenStood = kKeptMore + 0x54u, kKeptAllenStill = kKeptMore + 0x58u, kKeptAllenChase = kKeptMore + 0x5Cu;
constexpr std::uint32_t kKeptAllenLeapX = kKeptMore + 0x60u, kKeptAllenLeapY = kKeptMore + 0x64u, kKeptAllenLeapRest = kKeptMore + 0x68u, kKeptAllenDead = kKeptMore + 0x6Cu;
constexpr std::uint32_t kKeptAllenEnd = kKeptMore + 0x70u;
// The second tank's: whether its cannon was firing on its last step, and from the second byte up the steps its flag is still held on.
constexpr std::uint32_t kKeptTankFiring = kKeptMore + 0x70u;
constexpr std::uint32_t kAllenGunLeft1 = 1u, kAllenLaughOwed = 2u, kAllenLaughStarts = 4u;

bool g_on = false;
int g_shell_speed = 0;  // Of the shell being made, 16.16, or 0 for the game's.
bool g_own_shell = false;

// ----- The file.

struct Event {
    int wait;
    bool shell;
};

struct Boss1 {
    int burst_shots = 3, burst_gap = 6, bursts = 2, bursts_gap = 24, gun_shells = 2, shell_gap = 20, shells_pause = 30, aim = 1;
    std::vector<int> cannon_speeds;  // 16.16.
    int cannon_wait = 4;
    int soldiers = 2, soldiers_most = 4;
    std::vector<int> soldier_types;
    std::vector<Event> near, far;
};
Boss1 g_boss1;

struct Boss2 {
    std::vector<int> shots;  // Where the first tank's shells land, from the cannon.
    int row_volley = 3, row_shots = 4, row_high = 200, row_pause = 25, fire_steps = 40;
    int grenadier = 0, grenadier_back = 300, grenadier_x = 26;
    int soldiers_every = 300, soldiers_most = 2;
    std::vector<int> soldier_types;
};
Boss2 g_boss2;

struct Boss3 {
    int shots_faster = 50;  // In hundredths of a step more for each step.
    int mines_each = 2, mines_from = 30, mines_to = 290;
    int beam_margin = 10, train_left = 81, train_right = 302;  // The ends come from the margin: the right one even, as half of it is a number in the code.
};
Boss3 g_boss3;
bool g_train_set = false;

struct Boss4 {
    int bullets_faster = 25;  // Percent, for all that its guns fire.
    int sweep_between = 2;   // Shots between two volleys of the sweep.
    int aimed_shots = 7, aimed_faster = 50;  // Of the gun that aims, each time, and percent more often.
    int closing_further = 0, closing_double = 1;  // Aims past the middle, and whether it fires twice as often.
    int soldiers_more = 2;   // Alive at once, and times that the hatch lets one out.
    int pass_up = 72, pass_every = 4, pass_free = 10;  // Rows higher, steps between two shots of each gun, and percent of the view at the far side with no fire.
};
Boss4 g_boss4;

struct Boss5 {
    int minions = 3, minions_hurt_more = 2, minion_life = 200;  // The last in hundredths of the game's.
    int ball_rounds = 4, ball_round = 5, ball_gap = 4, ball_rest = 40, ball_reach = 140;
    int rays_hurt_faster = 25;  // Percent.
};
Boss5 g_boss5;
struct Allen {
    int life = 200;                                   // In hundredths of the game's.
    int hit_with_gun = 1, gun = 1, gun_steps = 900, laugh = 1, knife_costs_him = 0;
    int still_steps = 30, chase_steps = 240;          // 0 still steps: he never goes for a soldier that stands.
    int leap_from = 48, leap_to = 130, leap_up = 100; // A leap along a floor from so far to so far, and one up to so high.
};
Allen g_allen;
// The sheet's pictures, and their mirrors, read once.
std::vector<std::uint16_t> g_allen_hit[2][kAllenHitFrames], g_allen_gun_pixels[2];  // The gun, and in light blue, as it is taken.
int g_allen_hit_width = 0, g_allen_hit_height = 0, g_allen_gun_width = 0, g_allen_gun_height = 0;
bool g_allen_art_read = false;
int g_allen_art_test = -1;  // MSA_ALLEN_ART=n: that frame of the sheet in place of all he draws, to place it by a picture, or -2 for nothing of him.

// The bosses' lives, in points, for Normal and for Hard, each with the game's own: Missions 1 to 4 (each of Mission 2's tanks) and the final one. A
// number of each boss's own and not so many times the game's: the player found that the same factor is too much on a long life, and most in Hard.
struct Life {
    int normal, hard, game_normal, game_hard;
};
constexpr Life kLives[5] = {{5400, 7500, 3600, 5400}, {3000, 3600, 2080, 2496}, {5400, 6500, 3600, 4320}, {8000, 9500, 6000, 7200}, {8000, 11000, 4800, 7200}};
Life g_lives[5] = {kLives[0], kLives[1], kLives[2], kLives[3], kLives[4]};

std::map<std::string, std::string> g_values;
std::string g_file;
std::filesystem::file_time_type g_file_time{};
int g_frames = 0;

std::string trimmed(const std::string& text) {
    const std::size_t first = text.find_first_not_of(" \t\r");
    if (first == std::string::npos) return "";
    return text.substr(first, text.find_last_not_of(" \t\r") - first + 1u);
}

int number(const char* key, int otherwise, int low, int high) {
    const auto found = g_values.find(key);
    if (found == g_values.end() || found->second.empty()) return otherwise;
    return std::clamp(std::atoi(found->second.c_str()), low, high);
}

std::vector<std::string> words(const char* key) {
    std::vector<std::string> list;
    const auto found = g_values.find(key);
    if (found == g_values.end()) return list;
    std::istringstream in(found->second);
    std::string word;
    while (in >> word) list.push_back(word);
    return list;
}

// The gun's list: what it fires after the bullet the game asks for as the attack starts, each with the steps to wait before it.
std::vector<Event> gun_events(const Boss1& boss, bool near) {
    std::vector<Event> events;
    const auto bursts = [&](int count, int first_wait) {
        for (int burst = 0; burst < count; ++burst) {
            for (int shot = 0; shot < boss.burst_shots; ++shot) events.push_back({shot != 0 ? boss.burst_gap : burst != 0 ? boss.bursts_gap : first_wait, false});
        }
    };
    bursts(near ? boss.bursts : 1, 0);
    events.erase(events.begin());  // The game's own first bullet.
    if (!near) return events;
    for (int shell = 0; shell < boss.gun_shells; ++shell) events.push_back({shell == 0 ? boss.shells_pause : boss.shell_gap, true});
    bursts(boss.bursts, boss.gun_shells != 0 ? boss.shells_pause : boss.bursts_gap);
    return events;
}

void read_file() {
    g_values.clear();
    std::ifstream file(g_file);
    std::string line, section;
    while (std::getline(file, line)) {
        line = trimmed(line.substr(0, line.find('#')));
        if (line.empty()) continue;
        if (line.front() == '[' && line.back() == ']') {
            section = trimmed(line.substr(1u, line.size() - 2u));
            continue;
        }
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos) continue;
        g_values[section + "." + trimmed(line.substr(0, equals))] = trimmed(line.substr(equals + 1u));
    }
    Boss1 boss;
    boss.burst_shots = number("boss1.burst_shots", boss.burst_shots, 1, 8);
    boss.burst_gap = number("boss1.burst_gap", boss.burst_gap, 1, 120);
    boss.bursts = number("boss1.bursts", boss.bursts, 1, 6);
    boss.bursts_gap = number("boss1.bursts_gap", boss.bursts_gap, 1, 240);
    boss.gun_shells = number("boss1.gun_shells", boss.gun_shells, 0, 6);
    boss.shell_gap = number("boss1.shell_gap", boss.shell_gap, 1, 120);
    boss.shells_pause = number("boss1.shells_pause", boss.shells_pause, 1, 240);
    boss.aim = number("boss1.gun_shells_aim", boss.aim, 0, 1);
    boss.cannon_wait = number("boss1.cannon_wait", boss.cannon_wait, 1, 60);
    boss.soldiers = number("boss1.jump_soldiers", boss.soldiers, 0, 4);
    boss.soldiers_most = number("boss1.jump_soldiers_most", boss.soldiers_most, 0, static_cast<int>(kHelperSlots));
    for (const std::string& word : words("boss1.cannon_speeds")) {
        const double speed = std::clamp(std::atof(word.c_str()), 0.5, 12.0);
        if (boss.cannon_speeds.size() < 12u) boss.cannon_speeds.push_back(static_cast<int>(speed * 65536.0));
    }
    if (boss.cannon_speeds.empty()) {
        for (const double speed : {7.0, 5.9, 4.8, 3.7, 2.6, 1.5}) boss.cannon_speeds.push_back(static_cast<int>(speed * 65536.0));
    }
    for (const std::string& word : words("boss1.jump_soldier_types")) boss.soldier_types.push_back(static_cast<int>(std::strtol(word.c_str(), nullptr, 16)) & 0xFF);
    if (boss.soldier_types.empty()) boss.soldier_types = {0x0C};
    boss.near = gun_events(boss, true);
    boss.far = gun_events(boss, false);
    g_boss1 = boss;
    Boss2 tanks;
    for (const std::string& word : words("boss2.shots")) {
        if (tanks.shots.size() < 12u) tanks.shots.push_back(std::clamp(std::atoi(word.c_str()), -240, 240));
    }
    if (tanks.shots.empty()) tanks.shots = {-150, -100, -50, 50, 100, 150};
    tanks.row_volley = number("boss2.row_volley", tanks.row_volley, 1, 5);
    tanks.row_shots = number("boss2.row_shots", tanks.row_shots, 1, 14);
    tanks.row_high = number("boss2.row_high", tanks.row_high, 150, 260);
    tanks.row_pause = number("boss2.row_pause", tanks.row_pause, 0, 300);
    tanks.fire_steps = number("boss2.fire_steps", tanks.fire_steps, 33, 80);
    tanks.grenadier = number("boss2.grenadier", tanks.grenadier, 0, 1);
    tanks.grenadier_back = number("boss2.grenadier_back", tanks.grenadier_back, 1, 3000);
    tanks.grenadier_x = number("boss2.grenadier_x", tanks.grenadier_x, -60, 160);
    tanks.soldiers_every = number("boss2.soldiers_every", tanks.soldiers_every, 0, 3000);
    tanks.soldiers_most = number("boss2.soldiers_most", tanks.soldiers_most, 0, static_cast<int>(kSideSoldierSlots));
    for (const std::string& word : words("boss2.soldier_types")) tanks.soldier_types.push_back(static_cast<int>(std::strtol(word.c_str(), nullptr, 16)) & 0xFF);
    if (tanks.soldier_types.empty()) tanks.soldier_types = {0x11};
    g_boss2 = tanks;
    Boss3 train;
    train.shots_faster = number("boss3.shots_faster", train.shots_faster, 0, 300);
    train.mines_each = number("boss3.mines_each", train.mines_each, 1, 4);
    train.mines_from = number("boss3.mines_from", train.mines_from, 0, 320);
    train.mines_to = number("boss3.mines_to", train.mines_to, 0, 320);
    train.beam_margin = number("boss3.beam_margin", train.beam_margin, 0, 49);
    train.train_left = kTrainWallLeft + train.beam_margin + kBeamReach;
    train.train_right = (kTrainWallRight - train.beam_margin - kBeamReach) & ~1;
    g_boss3 = train;
    g_train_set = false;
    Boss4 plane;
    plane.bullets_faster = number("boss4.bullets_faster", plane.bullets_faster, 0, 200);
    plane.aimed_faster = number("boss4.aimed_faster", plane.aimed_faster, 0, 200);
    plane.closing_further = number("boss4.closing_further", plane.closing_further, 0, 3);
    plane.closing_double = number("boss4.closing_double", plane.closing_double, 0, 1);
    plane.sweep_between = number("boss4.sweep_between", plane.sweep_between, 0, 3);
    plane.aimed_shots = number("boss4.aimed_shots", plane.aimed_shots, 2, 10);
    plane.soldiers_more = number("boss4.soldiers_more", plane.soldiers_more, 0, 6);
    plane.pass_up = number("boss4.pass_up", plane.pass_up, 0, 120);
    plane.pass_every = number("boss4.pass_every", plane.pass_every, 0, 12);
    if (plane.pass_every == 1) plane.pass_every = 2;
    plane.pass_free = number("boss4.pass_free", plane.pass_free, 0, 60);
    g_boss4 = plane;
    Boss5 last;
    last.minions = number("boss5.minions", last.minions, 1, 6);
    last.minions_hurt_more = number("boss5.minions_hurt_more", last.minions_hurt_more, 0, 4);
    last.ball_rounds = number("boss5.ball_rounds", last.ball_rounds, 0, 12);
    last.ball_round = number("boss5.ball_round", last.ball_round, 1, 10);
    last.ball_gap = number("boss5.ball_gap", last.ball_gap, 1, 30);
    last.ball_rest = number("boss5.ball_rest", last.ball_rest, 0, 240);
    last.ball_reach = number("boss5.ball_reach", last.ball_reach, 16, 160);
    last.rays_hurt_faster = number("boss5.rays_hurt_faster", last.rays_hurt_faster, 0, 200);
    const auto times = [](const char* key, int otherwise) {
        const auto found = g_values.find(key);
        return found != g_values.end() && !found->second.empty() ? std::clamp(static_cast<int>(std::atof(found->second.c_str()) * 100.0 + 0.5), 10, 500) : otherwise;
    };
    last.minion_life = times("boss5.minion_life", last.minion_life);
    g_boss5 = last;
    Allen allen;
    allen.life = times("allen.life", allen.life);
    allen.hit_with_gun = number("allen.hit_with_gun", allen.hit_with_gun, 0, 1);
    allen.gun = number("allen.gun", allen.gun, 0, 1);
    allen.gun_steps = number("allen.gun_seconds", allen.gun_steps / 30, 2, 600) * 30;
    allen.laugh = number("allen.laugh", allen.laugh, 0, 1);
    allen.knife_costs_him = number("allen.knife_costs_him", allen.knife_costs_him, 0, 1);
    const auto steps = [](const char* key, int otherwise) {
        const auto found = g_values.find(key);
        return found != g_values.end() && !found->second.empty() ? std::clamp(static_cast<int>(std::atof(found->second.c_str()) * 30.0 + 0.5), 0, 1800) : otherwise;
    };
    allen.still_steps = steps("allen.still", allen.still_steps);
    allen.chase_steps = std::max(steps("allen.chase", allen.chase_steps), 30);
    allen.leap_from = number("allen.leap_from", allen.leap_from, 16, 200);
    allen.leap_to = number("allen.leap_to", allen.leap_to, 16, 200);
    allen.leap_up = number("allen.leap_up", allen.leap_up, 0, 120);
    g_allen = allen;
    for (int at = 0; at < 5; ++at) {
        const std::string section = "boss" + std::to_string(at + 1);
        g_lives[at].normal = number((section + ".life_normal").c_str(), kLives[at].normal, 100, kMostLife);
        g_lives[at].hard = number((section + ".life_hard").c_str(), kLives[at].hard, 100, kMostLife);
        if (g_values.count(section + ".life") != 0u) std::fprintf(stderr, "[msa] arcade difficulty: [%s] life is no longer read: life_normal and life_hard, in points\n", section.c_str());
    }
    std::fprintf(stderr, "[msa] arcade difficulty: %s, %zu values. Boss 1: %d bursts of %d, %d shells, then again; %zu cannon shots; %d soldiers a jump. Lives, Normal and Hard: %d %d, %d %d, %d %d, %d %d, %d %d\n",
                 g_file.c_str(), g_values.size(), boss.bursts, boss.burst_shots, boss.gun_shells, boss.cannon_speeds.size(), boss.soldiers, g_lives[0].normal, g_lives[0].hard, g_lives[1].normal,
                 g_lives[1].hard, g_lives[2].normal, g_lives[2].hard, g_lives[3].normal, g_lives[3].hard, g_lives[4].normal, g_lives[4].hard);
}

// The player's file is in the folder above, and the scripts copy it next to the exe at each start: the one above is read if it is there, so that a change
// to it counts as the game runs. MSA_ARCADE_DIFFICULTY names another, for tests.
void find_file() {
    if (const char* named = std::getenv("MSA_ARCADE_DIFFICULTY")) {
        g_file = named;
        return;
    }
    std::error_code ec;
    const std::string above = msa::next_to_exe("../arcade_difficulty.ini");
    g_file = std::filesystem::exists(above, ec) ? above : msa::next_to_exe("arcade_difficulty.ini");
}

void read_if_changed() {
    std::error_code ec;
    const auto time = std::filesystem::last_write_time(g_file, ec);
    if (ec || time == g_file_time) return;
    g_file_time = time;
    read_file();
}

// ----- Calls to the game's code.

std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0 = 0u, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u, std::uint32_t r3 = 0u) {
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

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void write16(std::uint32_t address, std::uint32_t value) {
    write8(address, value);
    write8(address + 1u, value >> 8);
}

int body_x(std::uint32_t actor) {
    return static_cast<std::int32_t>(msa::read32(msa::read32(actor + kActorBody) + kBodyX)) >> 16;
}

// ----- The gun.

void gun_timer_made(std::uint32_t) {
    msa::write32(kKeptGunList, !g_on ? 0u : (g_cpu.R[2] & 0xFFu) == kNearCount ? kListNear : kListFar);
    msa::write32(kKeptGunAt, 0u);
    msa::write32(kKeptGunWait, 0u);
    msa::write32(kKeptPicture, 0u);
}

// A shell of the cannon as the gun fires: at where the soldier is, by a flight of 37 steps, with the tank's own picture of firing for as long as it lasts.
void shell_at_the_soldier(std::uint32_t boss) {
    const int from = body_x(boss) + ((msa::read8(boss + kActorFlips) & 1u) != 0u ? kShellStartX : -kShellStartX);
    const std::uint32_t soldier = msa::target_of(boss);
    const int away = std::abs(body_x(soldier != 0u ? soldier : kPlayer) - from);
    g_shell_speed = g_boss1.aim != 0 ? std::clamp(away * 65536 / kShellSteps, 0x18000, 0x78000) : 0x40000;
    g_own_shell = true;
    guest_call(kStartAnimation, boss, msa::read32(msa::read32(boss + kActorAnimations) + kFireAnimation), 0x100u);
    guest_call(kShellFired, boss, 1u);
    g_own_shell = false;
    g_shell_speed = 0;
    msa::write32(kKeptPicture, static_cast<std::uint32_t>(kFireSteps));
}

void gun_timer_step(std::uint32_t) {
    const std::uint32_t list = msa::read32(kKeptGunList);
    if (!g_on || list == 0u) return;
    const std::vector<Event>& events = list == kListNear ? g_boss1.near : g_boss1.far;
    const std::uint32_t timer = g_cpu.R[0], data = msa::read32(timer + kActorData), boss = msa::read32(timer + kActorParent);
    const std::uint32_t flags = msa::read32(data + kTimerFlags);
    std::uint32_t at = msa::read32(kKeptGunAt), wait = msa::read32(kKeptGunWait);
    // The tank's picture, back to what it was, when the shell's is over.
    const std::uint32_t picture = msa::read32(kKeptPicture);
    if (picture != 0u) {
        msa::write32(kKeptPicture, picture - 1u);
        if (picture == 1u && msa::read32(boss + kActorState) == kBossIdle) guest_call(kStartAnimation, boss, msa::read32(msa::read32(boss + kActorAnimations) + kIdleAnimation), 0x100u);
    }
    if (at >= events.size()) return;  // Its last one is the game's own, below.
    // The game's timer does not run meanwhile.
    write8(data + kTimerCount, 2u);
    write16(data + kTimerWait, 0x7FFFu);
    if ((msa::read8(flags) & kFlagGunOut) == 0u) return;
    if (wait == 0u) wait = static_cast<std::uint32_t>(events[at].wait);
    if (--wait != 0u) {
        msa::write32(kKeptGunWait, wait);
        return;
    }
    const Event& event = events[at];
    if (at + 1u == events.size() && !event.shell) {
        // The last bullet: the game's timer, with one to go and no wait left, asks for it and ends the attack, this same step.
        write8(data + kTimerCount, 1u);
        write16(data + kTimerWait, 1u);
    } else if (event.shell) {
        shell_at_the_soldier(boss);
    } else {
        write8(flags, msa::read8(flags) | kFlagFire);
    }
    msa::write32(kKeptGunAt, at + 1u);
    msa::write32(kKeptGunWait, 0u);
}

// ----- The cannon.

void cannon_starts(std::uint32_t) {
    msa::write32(kKeptCannonNew, g_on ? 1u : 0u);
}

void cannon_step(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t data = msa::read32(g_cpu.R[0] + kActorData);
    if (msa::read32(kKeptCannonNew) != 0u) {
        msa::write32(kKeptCannonNew, 0u);
        write16(data + kCannonCount, static_cast<std::uint32_t>(g_boss1.cannon_speeds.size()));
    }
    if (msa::read16(data + kCannonWait) > static_cast<std::uint32_t>(g_boss1.cannon_wait)) write16(data + kCannonWait, static_cast<std::uint32_t>(g_boss1.cannon_wait));
}

// The game asks for the shell of the count left, of a table of three. The count is longer here, and each has its speed: the first of the list first.
void shell_fired(std::uint32_t) {
    if (!g_on || g_own_shell) return;
    const std::size_t count = g_boss1.cannon_speeds.size(), left = g_cpu.R[1] & 0xFFu;
    g_shell_speed = left < count ? g_boss1.cannon_speeds[count - 1u - left] : 0;
    if (g_cpu.R[1] > 2u) g_cpu.R[1] = 2u;
}

void shell_speed_set(std::uint32_t) {
    if (g_shell_speed == 0) return;
    g_cpu.R[4] = static_cast<std::uint32_t>(static_cast<std::int32_t>(g_cpu.R[4]) < 0 ? -g_shell_speed : g_shell_speed);
    if (!g_own_shell) g_shell_speed = 0;
}

// ----- The jump.

// A number of a boss's life, as the game has it, in the file's points for that boss: its whole life becomes the file's for the difficulty, and what
// the game compares its life with, as where its second half starts, keeps its share of it.
int boss_life(int value, int boss) {
    const Life& life = g_lives[boss];
    const bool hard = msa::read8(kRank) == kRankHard;
    const long long ours = hard ? life.hard : life.normal, games = hard ? life.game_hard : life.game_normal;
    return static_cast<int>(std::min<long long>((value * ours + games / 2) / games, kMostLife));
}

void life_scaled(std::uint32_t reg, int boss) {
    if (g_on) g_cpu.R[reg] = static_cast<std::uint32_t>(boss_life(static_cast<int>(g_cpu.R[reg] & 0xFFFFu), boss));
}

void life_written(std::uint32_t) { life_scaled(0u, 0); }
void second_half_tested(std::uint32_t) { life_scaled(1u, 0); }

void jump_starts(std::uint32_t) {
    if (!g_on || g_boss1.soldiers == 0 || (g_cpu.R[14] & ~1u) == kJumpsIn) return;
    int there = 0;
    for (std::uint32_t slot = 0u; slot < kHelperSlots; ++slot) {
        const std::uint32_t actor = msa::read32(kKeptHelpers + slot * 4u);
        if (actor == 0u) continue;
        if (msa::read32(actor + kActorState) == kFreeActor || msa::read16(actor + kActorType) != msa::read32(kKeptHelperTypes + slot * 4u)) msa::write32(kKeptHelpers + slot * 4u, 0u);
        else ++there;
    }
    // One from each side of what the view shows, as far out as the room goes.
    const bool wide = msa::feature_on("view");
    const int left = static_cast<std::int16_t>(msa::read16(kCameraX)) - (wide ? gba::g_ws_native_view_left : 0), right = left + (wide ? 320 : 240);
    const int room = msa::read16(kWorldWidth);
    for (int soldier = 0; soldier < g_boss1.soldiers && there < g_boss1.soldiers_most; ++soldier) {
        const std::uint32_t type = static_cast<std::uint32_t>(g_boss1.soldier_types[guest_call(kRandom) % g_boss1.soldier_types.size()]);
        const int x = (soldier & 1) == 0 ? std::max(left - kSoldierOut, kFromTheEdge) : std::min(right + kSoldierOut, room - kFromTheEdge);
        const std::uint32_t actor = msa::spawn_enemy(type, x, kSoldierY);
        if (actor == 0u) break;
        for (std::uint32_t slot = 0u; slot < kHelperSlots; ++slot) {
            if (msa::read32(kKeptHelpers + slot * 4u) != 0u) continue;
            msa::write32(kKeptHelpers + slot * 4u, actor);
            msa::write32(kKeptHelperTypes + slot * 4u, type);
            break;
        }
        ++there;
    }
}

// ----- Mission 2's tanks.

// The sides of what the view shows, and a place just past one of them, as far out as the room goes.
int past_the_view(bool right_side) {
    const bool wide = msa::feature_on("view");
    const int left = static_cast<std::int16_t>(msa::read16(kCameraX)) - (wide ? gba::g_ws_native_view_left : 0), right = left + (wide ? 320 : 240);
    const int room = msa::read16(kWorldWidth);
    return right_side ? std::min(right + kSoldierOut, room - kFromTheEdge) : std::max(left - kSoldierOut, kFromTheEdge);
}

bool still_there(std::uint32_t actor, std::uint32_t type) {
    return actor != 0u && msa::read32(actor + kActorState) != kFreeActor && msa::read16(actor + kActorType) == type;
}

void mark_shell(std::uint32_t shell, int lands, int up) {
    const std::uint32_t data = msa::read32(shell + kActorData);
    write16(data + kShellMark, kShellMarked);
    write16(data + kShellLands, static_cast<std::uint32_t>(lands));
    write16(data + kShellUp, static_cast<std::uint32_t>(up));
}

// Each aim of the cannon fires its third of the list: the game's own shell goes to the first place, and one more is made for each of the others.
void tank_shell_made(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t shell = g_cpu.R[0], cannon = g_cpu.R[4], tanks = msa::read32(cannon + kActorParent);
    const bool second = msa::read8(msa::read32(tanks + kActorData) + kTanksSecond) != 0u;
    const std::size_t aim = std::min<std::size_t>(msa::read8(msa::read32(msa::read32(cannon + kActorData)) + kAimNow) / 2u, 2u);
    const int from = body_x(cannon);
    std::vector<int> lands;  // In the world.
    if (!second) {
        const std::vector<int>& places = g_boss2.shots;
        for (std::size_t at = aim * places.size() / 3u; at < (aim + 1u) * places.size() / 3u; ++at) lands.push_back(from + places[at]);
    } else {
        // A new row if the last shot was long ago. It goes the way the tank does: it fires to its left as it goes right, and at rest from the side it is on.
        // Each shot is a volley on the next stretches of the floor, side by side, and at the row's end the next volley comes back from the other side.
        const std::uint32_t step = msa::read16(kStep), kept = msa::read32(kKeptRow);
        std::uint32_t shot = kept & 0xFFu, leftwards = kept >> 8 & 1u;
        if (kept == 0u || ((step - msa::read32(kKeptRowStep)) & 0xFFFFu) > static_cast<std::uint32_t>(kRowGap)) {
            shot = 0u;
            leftwards = aim == 2u ? 1u : aim == 1u ? (body_x(tanks) > static_cast<int>(msa::read16(kWorldWidth)) / 2 ? 1u : 0u) : 0u;
        }
        const std::uint32_t volley = static_cast<std::uint32_t>(g_boss2.row_volley);
        if (shot >= static_cast<std::uint32_t>(g_boss2.row_shots) || shot * volley >= static_cast<std::uint32_t>(kFloorStretches)) {
            shot = 0u;
            leftwards ^= 1u;
        }
        for (std::uint32_t at = shot * volley; at < (shot + 1u) * volley && at < static_cast<std::uint32_t>(kFloorStretches); ++at) {
            const int stretch = leftwards != 0u ? kFloorStretches - 1 - static_cast<int>(at) : static_cast<int>(at);
            lands.push_back(kFloorFirst + stretch * kFloorStretch);
        }
        msa::write32(kKeptRow, (shot + 1u) | leftwards << 8 | 0x10000u);
        msa::write32(kKeptRowStep, step);
    }
    for (std::size_t at = 0u; at < lands.size(); ++at) {
        std::uint32_t one = shell;
        if (at != 0u) {
            one = guest_call(kNewActor, tanks, kTankShell, 0u);
            if (one == 0u || one == kNoActor) break;
        }
        if (second) {
            // All from the same place, as the cannon's own shell, which gets the cannon's aim after this, and to the same height.
            if (at != 0u) write8(msa::read32(one + kActorData) + kShellAim, msa::read8(msa::read32(msa::read32(cannon + kActorData)) + kAimNow));
            mark_shell(one, lands[at], 0);
            write16(msa::read32(one + kActorData) + kShellMark, kShellOfVolley);
            continue;
        }
        if (at != 0u) write8(msa::read32(one + kActorData) + kShellAim, lands[at] - from < -kNearTheCannon ? 0u : lands[at] - from > kNearTheCannon ? 4u : 2u);
        mark_shell(one, lands[at], static_cast<int>(at) * 0xC0);
    }
}

// A marked shell's speed sideways, for where it is to land: its flight is as long as its speed up makes it, and it loses a 32nd of its speed each step.
void tank_shell_starts(std::uint32_t) {
    const std::uint32_t shell = g_cpu.R[4], data = msa::read32(shell + kActorData), body = msa::read32(shell + kActorBody);
    const std::uint32_t mark = msa::read16(data + kShellMark);
    if (!g_on || (mark != kShellMarked && mark != kShellOfVolley)) return;
    write16(data + kShellMark, 0u);
    std::int32_t up = static_cast<std::int32_t>(msa::read32(body + 0xCu)) + static_cast<std::int16_t>(msa::read16(data + kShellUp)) * 0x100;
    if (mark == kShellOfVolley) {
        // As fast up as takes it to the file's height over the floor, whichever way the cannon aims.
        const int rise = kTanksFloor + g_boss2.row_high - (static_cast<std::int32_t>(msa::read32(body + kBodyY)) >> 16);
        up = static_cast<std::int32_t>(std::sqrt(2.0 * kShellFall * std::max(rise, 8)) * 65536.0);
    }
    const double speed = up / 65536.0, steps = (speed + std::sqrt(speed * speed + 2.0 * kShellFall * kShellHeight)) / kShellFall;
    const double reach = 31.0 * (1.0 - std::pow(31.0 / 32.0, steps));
    const int away = static_cast<std::int16_t>(msa::read16(data + kShellLands)) - (static_cast<std::int32_t>(msa::read32(body + kBodyX)) >> 16);
    // On its own from here, and not with the tank, which moves as it flies.
    guest_call(kPlaceBody, body, kInTheAir, msa::read32(body + kBodyX), msa::read32(body + kBodyY));
    msa::write32(body + 8u, static_cast<std::uint32_t>(static_cast<std::int32_t>(away * 65536.0 / reach)));
    msa::write32(body + 0xCu, static_cast<std::uint32_t>(up));
}

// The soldier with grenades stands on the first tank, where nothing of the map is: it alone has a floor there.
void grenadier_floor(std::uint32_t) {
    const std::uint32_t grenadier = msa::read32(kKeptGrenadier);
    if (!g_on || grenadier == 0u || msa::read32(kMovingActor) != grenadier) return;
    const int y = (static_cast<int>(msa::read16(kWorldHeight)) - 1 - static_cast<int>(g_cpu.R[5] & 0xFFFFu)) & ~7;
    if (y == kTankTop - 8) g_cpu.R[7] = msa::map_flags_at(static_cast<int>(g_cpu.R[12] & 0xFFFFu), 8);
}

// With the second tank the floor burns for less, or its row leaves nowhere to stand.
void floor_burns(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t stretch = g_cpu.R[0], data = msa::read32(stretch + kActorData), tanks = msa::read32(stretch + kActorParent);
    if (tanks < kPool || tanks >= kPool + kPoolSize * kActorSize || msa::read8(msa::read32(tanks + kActorData) + kTanksSecond) == 0u) return;
    if (msa::read8(data + kFireLeft) > static_cast<std::uint32_t>(g_boss2.fire_steps)) write8(data + kFireLeft, static_cast<std::uint32_t>(g_boss2.fire_steps));
}

void tanks_step(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t tanks = g_cpu.R[0];
    const bool second = msa::read8(msa::read32(tanks + kActorData) + kTanksSecond) != 0u;
    // The second tank's pause from a shot to the next is so much longer. At rest, as it fires, the wait it will count is made longer by that share of
    // the whole pause, which is the cannon's steps and that wait. Crossing, the cannon's flag is held on for that share of a shot's 12 steps after
    // the cannon clears it, so the next shot is asked for that much later.
    const std::uint32_t tank_data = msa::read32(tanks + kActorData), kept = msa::read32(kKeptTankFiring);
    const std::uint32_t flags = msa::read8(tank_data + kTankFlags), state = msa::read16(tank_data + kTankState), part = msa::read16(tank_data + kTankPart);
    const bool crossing = second && state == kTankCrosses && part == kTankCrossing;
    std::uint32_t was = kept & 1u, held = kept >> 8;
    if (held != 0u) {
        held = crossing ? held - 1u : 0u;
        if (held == 0u) write8(tank_data + kTankFlags, flags & ~kTankFiring);
        was = 0u;
    } else {
        const std::uint32_t firing = second && (flags & kTankFiring) != 0u ? 1u : 0u;
        const std::uint32_t more = static_cast<std::uint32_t>(g_boss2.row_pause);
        if (firing != 0u && was == 0u && state == kTankFiresAtRest) {
            const std::uint32_t wait = msa::read16(tank_data + kTankWait);
            if (wait != 0u && wait < 200u) write16(tank_data + kTankWait, wait + ((static_cast<std::uint32_t>(kCannonFires) + wait) * more + 50u) / 100u);
        }
        if (firing == 0u && was != 0u && crossing) {
            held = (static_cast<std::uint32_t>(kCrossingShot) * more + 50u) / 100u;
            if (held != 0u) write8(tank_data + kTankFlags, flags | kTankFiring);
        }
        was = firing;
    }
    msa::write32(kKeptTankFiring, was | held << 8);
    // On the first tank, a soldier with grenades beside the one with the bazooka, which goes with the tank and is drawn as that one is.
    std::uint32_t grenadier = msa::read32(kKeptGrenadier);
    if (!still_there(grenadier, kGrenadierType)) grenadier = 0u;
    // Not on the second tank, and it goes with the first one when that has no life left.
    const bool first_alive = !second && static_cast<std::int16_t>(msa::read16(tanks + kActorLife)) > 0;
    if (grenadier != 0u && (!first_alive || g_boss2.grenadier == 0)) {
        guest_call(kRemoveActor, grenadier);
        grenadier = 0u;
    }
    if (grenadier == 0u && first_alive && g_boss2.grenadier != 0) {
        const std::uint32_t wait = msa::read32(kKeptGrenadierWait);
        if (wait > 1u) {
            msa::write32(kKeptGrenadierWait, wait - 1u);
        } else {
            grenadier = msa::spawn_enemy(kGrenadierType, body_x(tanks) + g_boss2.grenadier_x, kTankTop + 1);
            msa::write32(kKeptGrenadierWait, static_cast<std::uint32_t>(g_boss2.grenadier_back));
        }
    }
    msa::write32(kKeptGrenadier, grenadier);
    if (grenadier != 0u) {
        const std::uint32_t body = msa::read32(grenadier + kActorBody);
        const std::uint32_t x = static_cast<std::uint32_t>(body_x(tanks) + g_boss2.grenadier_x) << 16;
        msa::write32(body + kBodyLocalX, x);
        msa::write32(body + kBodyX, x);
        for (std::uint32_t index = 0u; index < kPoolSize; ++index) {
            const std::uint32_t actor = kPool + index * kActorSize;
            if (msa::read32(actor + kActorState) == kFreeActor || msa::read32(actor + kActorParent) != tanks || msa::read16(actor + kActorType) != kBazookaType) continue;
            write8(grenadier + kActorPriority, msa::read8(actor + kActorPriority));
            write16(grenadier + kActorDepth, msa::read16(actor + kActorDepth));
            break;
        }
    }
    // With the second tank, soldiers from the sides of the view, one side and then the other.
    if (!second || g_boss2.soldiers_every == 0 || g_boss2.soldiers_most == 0) return;
    const std::uint32_t wait = msa::read32(kKeptSoldiersWait) + 1u;
    if (wait < static_cast<std::uint32_t>(g_boss2.soldiers_every)) {
        msa::write32(kKeptSoldiersWait, wait);
        return;
    }
    msa::write32(kKeptSoldiersWait, 0u);
    int there = 0;
    std::uint32_t free_slot = kSideSoldierSlots;
    for (std::uint32_t slot = 0u; slot < kSideSoldierSlots; ++slot) {
        const std::uint32_t word = msa::read32(kKeptSideSoldiers + slot * 4u), actor = word & 0x0FFFFFFFu, type = word >> 28 << 4 | (msa::read16(actor + kActorType) & 0xFu);
        if (word != 0u && still_there(actor, type)) ++there;
        else {
            msa::write32(kKeptSideSoldiers + slot * 4u, 0u);
            free_slot = std::min(free_slot, slot);
        }
    }
    if (there >= g_boss2.soldiers_most || free_slot == kSideSoldierSlots) return;
    const std::uint32_t side = msa::read32(kKeptSoldiersSide) ^ 1u;
    msa::write32(kKeptSoldiersSide, side);
    const std::uint32_t type = static_cast<std::uint32_t>(g_boss2.soldier_types[guest_call(kRandom) % g_boss2.soldier_types.size()]);
    const std::uint32_t actor = msa::spawn_enemy(type, past_the_view(side != 0u), kFloorY);
    if (actor != 0u) msa::write32(kKeptSideSoldiers + free_slot * 4u, actor | (type >> 4) << 28);
}

// ----- Mission 3's train.

// A turret's round is so many percent shorter, by its wait.
void turret_waits(std::uint32_t) {
    if (!g_on || g_boss3.shots_faster == 0) return;
    const std::uint32_t turret = g_cpu.R[0], data = msa::read32(turret + kActorData), wait = msa::read16(data + kTurretWait);
    if (wait == 0u || wait > 12u) return;  // About to fire, or already counted past 0.
    // The longest wait that a round so much shorter leaves: the game's is 12, or 6 in the train's second half. What is over it comes down to it.
    const int whole = msa::read8(msa::read32(msa::read32(turret + kActorParent) + kActorData) + kTrainSecondHalf) != 0u ? 6 : 12;
    const int most = std::max((whole + kTurretRest) * 100 / (100 + g_boss3.shots_faster) - kTurretRest, 1);
    if (wait > static_cast<std::uint32_t>(most)) write16(data + kTurretWait, static_cast<std::uint32_t>(most));
}

// Its turrets' shots, a step more of their own for so many hundredths of each step.
void train_step(std::uint32_t) {
    if (!g_on || g_boss3.shots_faster == 0) return;
    const std::uint32_t train = g_cpu.R[0];
    std::uint32_t share = msa::read32(kKeptTurretShare) + static_cast<std::uint32_t>(g_boss3.shots_faster);
    for (; share >= 100u; share -= 100u) {
        const std::uint32_t running = msa::read32(kActorRunning);
        for (std::uint32_t index = 0u; index < kPoolSize; ++index) {
            const std::uint32_t actor = kPool + index * kActorSize, state = msa::read32(actor + kActorState) & ~1u;
            if (state < kShotCodeFirst || state >= kShotCodeEnd || msa::read32(actor + kActorParent) != train) continue;
            msa::write32(kActorRunning, actor);
            guest_call(state, actor);
        }
        msa::write32(kActorRunning, running);
    }
    msa::write32(kKeptTurretShare, share);
}

void mark_mine(std::uint32_t mine, int lands) {
    const std::uint32_t data = msa::read32(mine + kActorData);
    write16(data + kMineMark, kMineMarked);
    write16(data + kMineLands, static_cast<std::uint32_t>(lands));
}

// A launch gives as many mines as the file says, each to its own place of the floor that the view shows: the launches of a round take those places in
// turn, so that a round's mines are spread from the first.
void mine_made(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t mine = g_cpu.R[0], data = g_cpu.R[5], launcher = g_cpu.R[6];
    const std::uint32_t step = msa::read16(kStep);
    std::uint32_t launch = msa::read32(kKeptMines);
    if (((step - msa::read32(kKeptMineStep)) & 0xFFFFu) > static_cast<std::uint32_t>(kMinesApart)) launch = 0u;
    msa::write32(kKeptMines, launch + 1u);
    msa::write32(kKeptMineStep, step);
    const int each = g_boss3.mines_each, places = each * kMineLaunches;
    const bool wide = msa::feature_on("view");
    const int left = static_cast<std::int16_t>(msa::read16(kCameraX)) - (wide ? gba::g_ws_native_view_left : 0);
    const std::uint32_t angle = std::min<std::uint32_t>(msa::read8(data + kMineAngle), 8u);
    for (int more = 0; more < each; ++more) {
        const int place = (more * kMineLaunches + static_cast<int>(launch % static_cast<std::uint32_t>(kMineLaunches))) % places;
        const int lands = left + g_boss3.mines_from + (g_boss3.mines_to - g_boss3.mines_from) * place / std::max(places - 1, 1);
        if (more == 0) {
            mark_mine(mine, lands);
            continue;
        }
        const std::uint32_t other = guest_call(kNewActor, msa::read32(launcher + kActorParent), kMineState, 0u);
        if (other == 0u || other == kNoActor) break;
        guest_call(kPlaceFrom, launcher, other, static_cast<std::uint32_t>(static_cast<std::int16_t>(msa::read16(kMinePlaces + angle * 4u))),
                   static_cast<std::uint32_t>(static_cast<std::int16_t>(msa::read16(kMinePlaces + angle * 4u + 2u))));
        const std::uint32_t other_data = msa::read32(other + kActorData);
        write8(other_data + kMineKind, msa::read8(msa::read32(data)) >> 2 & 1u);
        write8(other_data + kMineAngle, angle);
        mark_mine(other, lands);
    }
}

// The speed up that goes with a speed sideways: more of it the faster it goes right, as that takes from it in flight, and less to the left, as that adds.
std::int32_t mine_up(std::int32_t sideways) {
    return std::max(kMineUp + sideways * 3 / 10, 0x28000);
}

// How far sideways a mine lands, in 16.16, from its speed and its height: the game's own sums. False if it never gets over the floor.
bool mine_flight(std::int32_t sideways, std::int32_t height, std::int32_t* reach) {
    std::int32_t up = mine_up(sideways), x = 0, y = height;
    bool over = false;
    for (int step = 0; step < 400; ++step) {
        sideways -= sideways >> 5;
        up -= (sideways >> 5) + kMineFall;
        x += sideways;
        y += up;
        over = over || y > (kMineFloor << 16);
        if (up < 0 && y <= (kMineFloor << 16)) {
            *reach = x;
            return over;
        }
    }
    return false;
}

// A marked mine gets the speeds that land it on its place: the speed sideways is looked for between the two that the game's sums can take.
void mine_starts(std::uint32_t) {
    const std::uint32_t mine = g_cpu.R[4], data = msa::read32(mine + kActorData), body = msa::read32(mine + kActorBody);
    if (!g_on || msa::read16(data + kMineMark) != kMineMarked) return;
    write16(data + kMineMark, 0u);
    const std::int32_t height = static_cast<std::int32_t>(msa::read32(body + kBodyY));
    const std::int32_t away = (static_cast<std::int16_t>(msa::read16(data + kMineLands)) << 16) - static_cast<std::int32_t>(msa::read32(body + kBodyX));
    std::int32_t low = -0xE0000, high = 0xE0000, reach = 0;
    for (int round = 0; round < 24; ++round) {
        const std::int32_t middle = (low + high) / 2;
        if (!mine_flight(middle, height, &reach)) reach = middle < 0 ? -0x7FFFFFFF : 0x7FFFFFFF;
        if (reach < away) low = middle;
        else high = middle;
    }
    msa::write32(body + 8u, static_cast<std::uint32_t>(high));
    msa::write32(body + 0xCu, static_cast<std::uint32_t>(mine_up(high)));
}

// The train's ends. The left one is a number in its code, which view.cpp asks for here, and the right one a word of the ROM, written in its copy in
// memory, as game_fixes.cpp does. Only with the wider view, whose sides they are for.
bool train_goes_further() {
    return g_on && msa::feature_on("view");
}

void set_train() {
    const gba::GbaBus* bus = gbarecomp::active_bus();
    if (bus == nullptr || kMinesWideWord - kRomBase + 4u > bus->rom_size()) return;
    std::uint8_t* rom = const_cast<std::uint8_t*>(bus->rom_ptr());
    const auto word = [rom](std::uint32_t at, std::uint32_t value) {
        for (std::uint32_t byte = 0u; byte < 4u; ++byte) rom[at - kRomBase + byte] = static_cast<std::uint8_t>(value >> (byte * 8u));
    };
    for (const std::uint32_t at : kTrainLeftWords) word(at, train_goes_further() ? (static_cast<std::uint32_t>(g_boss3.train_left) << 16) - 1u : kTrainLeftEnd);
    for (const std::uint32_t at : kTrainRightWords) word(at, train_goes_further() ? (static_cast<std::uint32_t>(g_boss3.train_right) << 16) - 1u : kTrainRightEnd);
    // And where a mine can lie, which was the GBA's picture: the wider view's.
    word(kMinesFromWord, train_goes_further() ? 0u - (static_cast<std::uint32_t>(kMinesLeft) << 16) - 1u : kMinesFromGame);
    word(kMinesWideWord, train_goes_further() ? (static_cast<std::uint32_t>(kMinesRight - kMinesLeft) << 16) - 2u : kMinesWideGame);
    g_train_set = true;
}

// ----- Mission 4's plane.

std::int32_t between(std::int32_t from, std::int32_t to, int part, int parts) {
    return from + (to - from) * part / parts;
}

// A bullet from a gun at an aim between two, so many parts of the way from one to the other: placed and sped by the game's tables for both, and the
// gun shows its fire.
void fire_between(std::uint32_t gun, std::uint32_t from, std::uint32_t to, int part, int parts, bool shows = true) {
    const std::uint32_t bullet = guest_call(kNewActor, gun, kPlaneBullet, 0u);
    if (bullet == 0u || bullet == kNoActor) return;
    const auto place = [](std::uint32_t aim, std::uint32_t axis) { return static_cast<std::int32_t>(static_cast<std::int16_t>(msa::read16(kBulletPlaces + aim * 4u + axis * 2u))); };
    const auto speed = [](std::uint32_t aim, std::uint32_t axis) { return static_cast<std::int32_t>(msa::read32(kBulletSpeeds + aim * 8u + axis * 4u)); };
    guest_call(kPlaceFrom, gun, bullet, static_cast<std::uint32_t>(between(place(from, 0u), place(to, 0u), part, parts)),
               static_cast<std::uint32_t>(between(place(from, 1u), place(to, 1u), part, parts)));
    const std::uint32_t data = msa::read32(bullet + kActorData), body = msa::read32(bullet + kActorBody);
    msa::write32(data, msa::read32(msa::read32(gun + kActorData)));
    msa::write32(body + 8u, 0u);
    msa::write32(body + 0xCu, 0u);
    const int hard = msa::read8(kRank) == kRankHard ? 6 : 5;
    write16(data + kBulletMark, kMineMarked);
    msa::write32(data + kBulletSpeedX, static_cast<std::uint32_t>(between(speed(from, 0u), speed(to, 0u), part, parts) / 5 * hard));
    msa::write32(data + kBulletSpeedY, static_cast<std::uint32_t>(between(speed(from, 1u), speed(to, 1u), part, parts) / 5 * hard));
    if (shows) msa::write32(gun + kActorState, kGunFires);
}

// A marked bullet's first state gave it the speed of the gun's aim: it takes its own. And all of them go faster.
void plane_bullet_starts(std::uint32_t) {
    const std::uint32_t bullet = g_cpu.R[6], data = msa::read32(bullet + kActorData), body = msa::read32(bullet + kActorBody);
    if (msa::read16(data + kBulletMark) == kMineMarked) {
        write16(data + kBulletMark, 0u);
        msa::write32(body + 8u, msa::read32(data + kBulletSpeedX));
        msa::write32(body + 0xCu, msa::read32(data + kBulletSpeedY));
    }
    if (!g_on) return;
    for (const std::uint32_t at : {8u, 0xCu}) msa::write32(body + at, static_cast<std::uint32_t>(static_cast<std::int32_t>(msa::read32(body + at)) / 100 * (100 + g_boss4.bullets_faster)));
}

// The guns that close in, each step: a shot more of each, at its own aim, halfway through each of its volleys. And once they are done, past the middle, back to straight down,
// as they go on firing while the missile gets ready.
void closing_step(std::uint32_t plane, std::uint32_t data, std::uint32_t state) {
    if (state == kStateMissile && g_on) {
        for (const std::uint32_t gun : {data, data + 4u}) {
            if (msa::read8(gun + kGunAsked) == kStraightDown) continue;
            write8(gun + kGunAsked, kStraightDown);
            write8(gun, msa::read8(gun) | kGunTurns);
        }
    }
    const bool closing = state == kStateClosing || state == kStateClosingTurns, busy = closing && ((msa::read8(data) | msa::read8(data + 4u)) & kGunBusy) != 0u;
    const std::uint32_t last = msa::read32(kKeptClosingSteps), steps = busy ? last + 1u : 0u;
    if (steps != last) msa::write32(kKeptClosingSteps, steps);
    if (!g_on || g_boss4.closing_double == 0 || steps != kBetweenShots) return;
    for (std::uint32_t index = 0u; index < kPoolSize; ++index) {
        const std::uint32_t gun = kPool + index * kActorSize, gun_state = msa::read32(gun + kActorState);
        if ((gun_state != kGunFires && gun_state != kGunFiring) || msa::read32(gun + kActorParent) != plane) continue;
        const std::uint32_t aim = std::min<std::uint32_t>(msa::read8(msa::read32(msa::read32(gun + kActorData)) + kGunAim), 6u);
        fire_between(gun, aim, aim, 0, 1, false);
    }
}

// An aim done, of the three after the first: the count is held back for as many as are added past the middle.
void closing_aim_done(std::uint32_t) {
    const std::uint32_t data = g_cpu.R[6], count = msa::read16(data + kPlaneCount2);
    if (count == 0u) {
        msa::write32(kKeptClosingMore, 0u);
        return;
    }
    const std::uint32_t more = msa::read32(kKeptClosingMore);
    if (!g_on || count != kClosingAims || static_cast<int>(more) >= g_boss4.closing_further) return;
    msa::write32(kKeptClosingMore, more + 1u);
    write16(data + kPlaneCount2, count - 1u);
}

// The steps between two shots of the gun that aims: some of them go by at once.
void aimed_waits(std::uint32_t) {
    const std::uint32_t data = g_cpu.R[6];
    if (!g_on || msa::read16(data + kPlaneState) != kStateAimedFires || msa::read16(data + kPlaneWait) != 0u) return;
    write16(data + kPlaneWait, static_cast<std::uint32_t>(std::clamp(kAimedEvery - kAimedEvery * 100 / (100 + g_boss4.aimed_faster), 0, kAimedWait - 1)));
}

// The missile breaks on the ground.
void missile_breaks(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t missile = g_cpu.R[0], blast = guest_call(kNewActor, missile, kGrenadeBlast, 0x30u);
    if (blast == 0u || blast == kNoActor) return;
    guest_call(kPlaceFrom, missile, blast, 0u, 0u);
    write16(blast + kScaleX, kTwice);
    write16(blast + kScaleY, kTwice);
}

void pass_fires(std::uint32_t plane, std::uint32_t data);

// The sweep, each step: after a volley its aim is kept, and as the boss counts to the next one both guns fire in between, at the aims in between.
void plane_step(std::uint32_t) {
    const std::uint32_t plane = g_cpu.R[0], data = msa::read32(plane + kActorData), state = msa::read16(data + kPlaneState);
    closing_step(plane, data, state);
    if (g_on && g_boss4.pass_every != 0 && state == kStatePass && msa::read16(data + kPlaneSub) == kPassCrossing) pass_fires(plane, data);
    if (state == kStateSweepFired) {
        msa::write32(kKeptSweepAim, msa::read8(data + kGunAim) + 1u);
        msa::write32(kKeptSweepDone, 0u);
        return;
    }
    const std::uint32_t last = msa::read32(kKeptSweepAim);
    if (state != kStateSweepWaits) {
        if (last != 0u) msa::write32(kKeptSweepAim, 0u);
        return;
    }
    const int shots = g_boss4.sweep_between, done = static_cast<int>(msa::read32(kKeptSweepDone));
    if (!g_on || last == 0u || done >= shots || (msa::read8(data) & 1u) != 0u || (msa::read8(data + 4u) & 1u) != 0u) return;
    const int at = std::max(kSweepSteps * (done + 1) / (shots + 1) - kSweepWaitFrom, 1);
    if (static_cast<int>(msa::read16(data + kPlaneWait)) < at) return;
    msa::write32(kKeptSweepDone, static_cast<std::uint32_t>(done + 1));
    for (std::uint32_t index = 0u; index < kPoolSize; ++index) {
        const std::uint32_t gun = kPool + index * kActorSize;
        if (msa::read32(gun + kActorState) != kGunAtRest || msa::read32(gun + kActorParent) != plane) continue;
        const std::uint32_t asked = std::min<std::uint32_t>(msa::read8(msa::read32(msa::read32(gun + kActorData)) + kGunAsked), 6u);
        if (asked != last - 1u) fire_between(gun, std::min(last - 1u, 6u), asked, done + 1, shots + 1);
    }
}

// The gun that aims fires more times: its count is held back at its last shot for as many as are over the game's two.
void aimed_fires(std::uint32_t) {
    const std::uint32_t data = g_cpu.R[6], count = msa::read16(data + kPlaneCount);
    if (msa::read16(data + kPlaneState) != kStateAimedFires) return;
    if (count == 0u) {
        msa::write32(kKeptAimedMore, 0u);
        return;
    }
    const std::uint32_t more = msa::read32(kKeptAimedMore);
    if (!g_on || count != kAimedShots - 1u || static_cast<int>(more + kAimedShots) >= g_boss4.aimed_shots) return;
    msa::write32(kKeptAimedMore, more + 1u);
    write16(data + kPlaneCount, count - 1u);
}

// The hatch's rounds, the same way: so many more than the game's.
void hatch_counted(std::uint32_t pc) {
    const std::uint32_t data = g_cpu.R[6], count = msa::read16(data + kPlaneCount), rounds = pc == kHatchCounted ? kHatchRounds : kHatchesRounds;
    if (count == 0u) {
        msa::write32(kKeptHatchMore, 0u);
        return;
    }
    const std::uint32_t more = msa::read32(kKeptHatchMore);
    if (!g_on || count != rounds - 1u || static_cast<int>(more) >= g_boss4.soldiers_more) return;
    msa::write32(kKeptHatchMore, more + 1u);
    write16(data + kPlaneCount, count - 1u);
}

// And a hatch lets one out with more of them alive.
void hatch_asked(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t alive = g_cpu.R[0] & 0xFFu;
    if (alive >= kSoldiersAlive && alive < kSoldiersAlive + static_cast<std::uint32_t>(g_boss4.soldiers_more)) g_cpu.R[0] = kSoldiersAlive - 1u;
}

bool pass_changed() {
    return g_on && msa::feature_on("view");
}

// The pass goes higher: where it goes, which the state writes each step, and the plane itself on its first step, which starts out of view. The game
// brings it 32 rows down over the soldier, which would show all of it again: it stays at its height.
void plane_tail(std::uint32_t) {
    const std::uint32_t data = g_cpu.R[6], plane = g_cpu.R[7];
    const bool crossing = msa::read16(data + kPlaneState) == kStatePass && msa::read16(data + kPlaneSub) == kPassCrossing;
    if (!crossing) {
        if (msa::read32(kKeptPassOn) != 0u) msa::write32(kKeptPassOn, 0u);
        return;
    }
    if (!pass_changed() || g_boss4.pass_up == 0) return;
    msa::write32(data + kPlaneToY, static_cast<std::uint32_t>(kPassHeight + g_boss4.pass_up) << 16);
    if ((msa::read32(kKeptPassOn) & kPassRaised) != 0u) return;
    msa::write32(kKeptPassOn, msa::read32(kKeptPassOn) | kPassRaised);
    msa::write32(msa::read32(plane + kActorBody) + 4u, static_cast<std::uint32_t>(kPassHeight + g_boss4.pass_up) << 16);
}

// Its guns fire here and not by the game's count, which had both of them at once every 6 steps: 48 pixels from one column of bullets to the next, and as the
// guns are three of those apart, the second one's fell on the first one's, so whoever stood between two was safe for all of the pass (the player's bug mark
// of 2026-12-24). Each has its own steps, the second one's halfway between the first one's, and its own end, at the far side's share of the view.
void pass_fires(std::uint32_t plane, std::uint32_t data) {
    const std::uint32_t kept = msa::read32(kKeptPassOn);
    const int step = static_cast<int>(kept / kPassStep), every = g_boss4.pass_every;
    msa::write32(kKeptPassOn, kept + kPassStep);
    const bool wide = msa::feature_on("view");
    const int left = static_cast<std::int16_t>(msa::read16(kCameraX)) - (wide ? gba::g_ws_native_view_left : 0), width = wide ? 320 : 240, free_width = width * g_boss4.pass_free / 100;
    const int plane_x = static_cast<std::int32_t>(msa::read32(msa::read32(plane + kActorBody) + kBodyX)) >> 16;
    const bool right = (static_cast<std::int32_t>(msa::read32(data + kPlaneToX)) >> 16) > plane_x;
    for (std::uint32_t index = 0u; index < kPoolSize; ++index) {
        const std::uint32_t gun = kPool + index * kActorSize, gun_state = msa::read32(gun + kActorState);
        if ((gun_state != kGunAtRest && gun_state != kGunFires && gun_state != kGunFiring && gun_state != kGunFired) || msa::read32(gun + kActorParent) != plane) continue;
        const int x = static_cast<std::int32_t>(msa::read32(msa::read32(gun + kActorBody) + kBodyX)) >> 16;
        const bool ahead = (x > plane_x) == right;
        if ((ahead ? step : step + every * kGunsApart - kGunsApart - every / 2) % every != 0) continue;
        if (right ? x >= left && x < left + width - free_width : x <= left + width && x > left + free_width) fire_between(gun, kStraightDown, kStraightDown, 0, 1);
    }
}

void pass_counts(std::uint32_t) {
    const std::uint32_t data = g_cpu.R[6];
    if (g_on && g_boss4.pass_every != 0 && msa::read16(data + kPlaneState) == kStatePass) write16(data + kPlaneWait, 0u);
}

// ----- The other bosses' lives.

void life_times(std::uint32_t reg, int hundredths) {
    if (g_on) g_cpu.R[reg] = static_cast<std::uint32_t>(std::min(static_cast<int>(g_cpu.R[reg] & 0xFFFFu) * hundredths / 100, kMostLife));
}

void tanks_life(std::uint32_t) { life_scaled(0u, 1); }
void tank_life_again(std::uint32_t) {
    if (g_on) write16(g_cpu.R[0], static_cast<std::uint32_t>(boss_life(static_cast<int>(msa::read16(g_cpu.R[0])), 1)));
}
void train_life(std::uint32_t) { life_scaled(0u, 2); }
void train_half_tested(std::uint32_t) { life_scaled(2u, 2); }
void plane_life(std::uint32_t) { life_scaled(0u, 3); }
void plane_half_tested(std::uint32_t) { life_scaled(1u, 3); }
void final_life(std::uint32_t) { life_scaled(0u, 4); }
void final_hurt_tested(std::uint32_t) { life_scaled(1u, 4); }

// ----- The final boss.

// A ball of a round: the game's own, started here so that its speeds can be given: down as far as the soldier's floor, as game_fixes.cpp has all of
// them, and sideways as much as takes it so far out by the time it turns.
void round_ball(std::uint32_t boss, bool right, int reach) {
    const std::uint32_t ball = guest_call(kNewActor, boss, kBallState, 0x10u);
    if (ball == 0u || ball == kNoActor) return;
    guest_call(kPlaceOver, boss, ball, 0u, 12u);
    const std::uint32_t running = msa::read32(kActorRunning);
    msa::write32(kActorRunning, ball);
    guest_call(kBallState & ~1u, ball);
    msa::write32(kActorRunning, running);
    const std::uint32_t body = msa::read32(ball + kActorBody);
    const int depth = (static_cast<std::int32_t>(msa::read32(body + kBodyLocalY)) >> 16) - kBallLowest;
    if (depth <= 0) return;
    const double down = std::sqrt(2.0 * kBallFall * depth), steps = down / kBallFall;
    const double sideways = reach / (32.0 * (1.0 - std::pow(31.0 / 32.0, steps)));
    msa::write32(body + 8u, static_cast<std::uint32_t>(static_cast<std::int32_t>((right ? sideways : -sideways) * 65536.0)));
    msa::write32(body + 0xCu, static_cast<std::uint32_t>(static_cast<std::int32_t>(-down * 65536.0)));
}

// Each step of the boss. Its minions come by a wait of this file's, and its own never gets there. And before its last ball, the rounds.
void final_step(std::uint32_t) {
    const std::uint32_t boss = g_cpu.R[0], data = msa::read32(boss + kActorData), state = msa::read16(data + kFinalState);
    if (state != kStateMinions) {
        if (msa::read32(kKeptMinionWait) != 0u) msa::write32(kKeptMinionWait, 0u);
    } else if (g_on) {
        write16(data + kFinalMinionWait, 0u);
        if ((msa::read16(data + kFinalFlags) & 1u) != 0u) {
            const bool hurt = msa::read8(data + kFinalHurt) != 0u;
            const int most = hurt ? kMinionsHurt + g_boss5.minions_hurt_more : g_boss5.minions;
            const int every = hurt ? kMinionsHurtEvery : kMinionsSteps / std::max(g_boss5.minions, 1);
            // What is kept is the steps since the last one and 1, so that 0 is a state that has let none out yet.
            const std::uint32_t kept = msa::read32(kKeptMinionWait);
            if ((kept == 0u || static_cast<int>(kept) > every) && static_cast<int>(msa::read16(data + kFinalMinions)) < most) {
                guest_call(kMinionOut, boss);
                msa::write32(kKeptMinionWait, 1u);
            } else if (kept != 0u && kept < 0xFFFFu) {
                msa::write32(kKeptMinionWait, kept + 1u);
            }
        }
    }
    const bool balls = state == kStateBalls && msa::read16(data + kFinalSub) == kBallsGoing;
    const std::uint32_t round = msa::read32(kKeptBallRounds);
    if (!balls) {
        if (round != 0u) msa::write32(kKeptBallRounds, 0u);
        return;
    }
    if (!g_on || g_boss5.ball_rounds == 0 || round == kBallRoundsDone || msa::read16(data + kFinalBalls) < kBallsHeldAt) return;
    // The game's last ball waits. What is kept is the steps of the rounds so far and 1, and its top bit the side of the first one.
    write16(data + kFinalWait, 0u);
    std::uint32_t side = round >> 31;
    if (round == 0u) {
        const std::uint32_t goes_for = msa::target_of(boss), soldier = msa::read32((goes_for != 0u ? goes_for : kPlayer) + kActorBody), body = msa::read32(boss + kActorBody);
        side = static_cast<std::int32_t>(msa::read32(soldier + kBodyX)) > static_cast<std::int32_t>(msa::read32(body + kBodyX)) ? 1u : 0u;
    }
    const int step = static_cast<int>(round & 0xFFFFu) - (round == 0u ? 0 : 1);
    const int each = g_boss5.ball_round * g_boss5.ball_gap + g_boss5.ball_rest, which = step / each, at = step % each;
    if (which >= g_boss5.ball_rounds) {
        msa::write32(kKeptBallRounds, kBallRoundsDone);
        return;
    }
    if (at % g_boss5.ball_gap == 0 && at / g_boss5.ball_gap < g_boss5.ball_round) {
        const int ball = at / g_boss5.ball_gap;
        round_ball(boss, ((side ^ static_cast<std::uint32_t>(which)) & 1u) != 0u, g_boss5.ball_reach * (ball + 1) / g_boss5.ball_round);
    }
    msa::write32(kKeptBallRounds, static_cast<std::uint32_t>(step + 2) | side << 31);
}

// A minion has twice its life, and tiles of its own, as does its shot: the game has tiles for two of each.
void minion_starts(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t minion = g_cpu.R[5];
    write16(minion + kActorLife, static_cast<std::uint32_t>(std::min(kMinionLife * g_boss5.minion_life / 100, kMostLife)));
    guest_call(kAskForBlocks, minion, 0u, kMinionTiles);
}

void minion_shot_starts(std::uint32_t) {
    if (!g_on) return;
    guest_call(kAskForBlocks, g_cpu.R[5], 0u, kMinionShotTiles);
}

// A ray that bounces is so much faster once the boss is hurt: its speed is set at its start and at each bounce, so each step it is made what it
// should be, along the way it goes.
void ray_moves(std::uint32_t) {
    if (!g_on || g_boss5.rays_hurt_faster == 0) return;
    const std::uint32_t ray = g_cpu.R[7], boss = msa::read32(ray + kActorParent);
    if (boss < kPool || boss >= kPool + kPoolSize * kActorSize || msa::read8(msa::read32(boss + kActorData) + kFinalHurt) == 0u) return;
    const std::uint32_t body = msa::read32(ray + kActorBody);
    const double x = static_cast<std::int32_t>(msa::read32(body + 8u)), y = static_cast<std::int32_t>(msa::read32(body + 0xCu)), speed = std::hypot(x, y);
    const double wanted = (msa::read8(kRank) == kRankHard ? 6.0 : 4.0) * 65536.0 * (100 + g_boss5.rays_hurt_faster) / 100.0;
    if (speed < 1.0 || std::fabs(speed - wanted) < wanted / 50.0) return;
    msa::write32(body + 8u, static_cast<std::uint32_t>(static_cast<std::int32_t>(x * wanted / speed)));
    msa::write32(body + 0xCu, static_cast<std::uint32_t>(static_cast<std::int32_t>(y * wanted / speed)));
}

// ----- Allen.

int body_y(std::uint32_t actor) {
    return static_cast<std::int32_t>(msa::read32(msa::read32(actor + kActorBody) + kBodyY)) >> 16;
}

bool allen_is(std::uint32_t actor) {
    return actor >= kPool && actor < kPool + kPoolSize * kActorSize && msa::read16(actor + kActorType) == kAllenType;
}

void read_allen_art() {
    g_allen_art_read = true;
    if (const char* test = std::getenv("MSA_ALLEN_ART")) g_allen_art_test = std::atoi(test);
    msa::ArtPicture picture{};
    for (int frame = 0; frame < kAllenHitFrames; ++frame) {
        if (!msa::art_picture("allenhit", frame, &picture)) {
            g_allen_hit_width = 0;
            break;
        }
        g_allen_hit_width = picture.width;
        g_allen_hit_height = picture.height;
        g_allen_hit[0][frame].assign(picture.pixels, picture.pixels + picture.width * picture.height);
        g_allen_hit[1][frame].resize(g_allen_hit[0][frame].size());
        for (int y = 0; y < picture.height; ++y) {
            for (int x = 0; x < picture.width; ++x) g_allen_hit[1][frame][y * picture.width + x] = picture.pixels[y * picture.width + picture.width - 1 - x];
        }
    }
    for (int taken = 0; taken < 2 && msa::art_picture("allengun", taken, &picture); ++taken) {
        g_allen_gun_width = picture.width;
        g_allen_gun_height = picture.height;
        g_allen_gun_pixels[taken].assign(picture.pixels, picture.pixels + picture.width * picture.height);
    }
    std::fprintf(stderr, "[msa] arcade difficulty: Allen's sheets: the hit %s, the gun %s\n", g_allen_hit_width != 0 ? "yes" : "no", g_allen_gun_width != 0 ? "yes" : "no");
}

// With the sheet and what draws it, he can hit with the gun in his hands: without them it would be the knife's frames, with no gun.
bool allen_hits_with_gun() {
    if (!g_allen_art_read) read_allen_art();
    return g_on && g_allen.hit_with_gun != 0 && g_allen_hit_width != 0 && msa::feature_on("sprite_art") && msa::feature_on("view");
}

void allen_life(std::uint32_t) {
    for (std::uint32_t at = kKeptAllen; at < kKeptAllenEnd; at += 4u) msa::write32(at, 0u);
    msa::write32(kKeptAllen, g_cpu.R[5]);
    life_times(0u, g_allen.life);
}

void allen_life_again(std::uint32_t) {
    life_times(0u, g_allen.life);
}

void allen_level_loads(std::uint32_t) {
    for (std::uint32_t at = kKeptAllen; at < kKeptAllenEnd; at += 4u) msa::write32(at, 0u);
}

// He loses the gun: it stays where he stood, a heavy machine gun for whoever takes it.
void allen_loses_gun(std::uint32_t) {
    const std::uint32_t allen = g_cpu.R[0], flags = msa::read32(kKeptAllenFlags);
    if (!g_on || g_allen.gun == 0 || (flags & kAllenGunLeft1) != 0u) return;
    msa::write32(kKeptAllenFlags, flags | kAllenGunLeft1);
    const bool right = (msa::read8(allen + kActorFlips) & 1u) != 0u;
    const std::uint32_t gun = msa::drop_gun(body_x(allen) + (right ? kAllenGunAhead : -kAllenGunAhead), body_y(allen));
    if (gun == 0u) return;
    write16(msa::read32(gun + kActorData) + kItemSteps, static_cast<std::uint32_t>(g_allen.gun_steps));
    write16(msa::read32(gun + kActorData) + kAllenGunMark, kIsAllenGun);
    msa::write32(kKeptAllenGun, gun);
}

// His knife's hit finds him too: each swing takes 25 of his own life, in the game as it comes, with everything off (measured). Here it is made with
// what it leaves on him put back.
void allen_swings(std::uint32_t allen) {
    const std::uint32_t life = msa::read16(allen + kActorLife), dead = msa::read8(allen + kActorDead), was_hit = msa::read8(allen + kActorWasHit);
    guest_call(kAttackTested, allen, kAllenKnifeRecord);
    write16(allen + kActorLife, life);
    write8(allen + kActorDead, dead);
    write8(allen + kActorWasHit, was_hit);
}

// The game's hit of the knife's animation comes on its second step: with the gun in his hands the sheet swings later, and the hit goes with it.
bool allen_knife_hits(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t allen = cpu->R[0];
    if (!g_on || !allen_is(allen)) return false;
    const bool with_gun = (msa::read16(msa::read32(allen + kActorData) + kAllenFlags) & kAllenHasMore) != 0u && allen_hits_with_gun();
    if (!with_gun && g_allen.knife_costs_him != 0) return false;
    if (!with_gun) allen_swings(allen);
    cpu->R[0] = 0u;
    msa::guest_return(cpu);
    return true;
}

// A leap that lands on a place: the jump's own fall, with a start that gets over it, and the speed sideways that gets there as it comes down.
bool allen_leap(std::uint32_t allen, int x, int y, double start) {
    const int dx = x - body_x(allen), dy = y - body_y(allen);
    for (; start < 24.0; start += 0.5) {
        double height = 0.0, speed = start, top = 0.0;
        for (int step = 1; step <= 60; ++step) {
            speed -= kAllenGravity;
            height += speed;
            top = std::max(top, height);
            if (speed < 0.0 && height <= dy) {
                if (top < dy + 10 || std::abs(dx) > step * 10) break;
                msa::write32(kKeptAllenLeapX, static_cast<std::uint32_t>(static_cast<std::int32_t>(dx * 65536.0 / step)));
                msa::write32(kKeptAllenLeapY, static_cast<std::uint32_t>(static_cast<std::int32_t>(start * 65536.0)));
                msa::write32(kKeptAllenLeapRest, static_cast<std::uint32_t>(kAllenLeapRest + step));
                msa::write32(allen + kActorState, kAllenJumps);
                return true;
            }
        }
        if (dy <= 0) break;
    }
    return false;
}

// The speeds of that leap, in place of the jump's own, which goes to fixed places of the room.
void allen_in_the_air(std::uint32_t) {
    const std::uint32_t allen = g_cpu.R[0], sideways = msa::read32(kKeptAllenLeapX), up = msa::read32(kKeptAllenLeapY);
    if (up == 0u || allen != msa::read32(kKeptAllen)) return;
    msa::write32(kKeptAllenLeapX, 0u);
    msa::write32(kKeptAllenLeapY, 0u);
    if (!g_on) return;
    const std::uint32_t body = msa::read32(allen + kActorBody);
    msa::write32(body + kBodySpeedX, sideways);
    msa::write32(body + kBodySpeedY, up);
}

bool floor_at(int x, int y) {
    const std::uint32_t here = msa::map_flags_at(x, y - 4) & 0xFFu, over = msa::map_flags_at(x, y + 4);
    return msa::map_flags_at(x, y - 4) != 0u && (here == 0u || here == 4u) && over == 0u;
}

// A floor over him that brings him nearer the soldier, when that one is too high for one leap: the nearest in height, and then sideways.
bool allen_floor_towards(std::uint32_t allen, int x, int y, int* at_x, int* at_y) {
    const int from_x = body_x(allen), from_y = body_y(allen);
    int best = 1 << 30;
    for (int up = 40; up <= g_allen.leap_up; up += 8) {
        const int floor = (from_y + up) & ~7;
        for (int column = -128; column <= 128; column += 8) {
            const int place = ((from_x + column) & ~7) + 4;
            if (!floor_at(place, floor) || !floor_at(place - 8, floor) || !floor_at(place + 8, floor)) continue;
            const int cost = std::abs(floor - y) * 4 + std::abs(place - x);
            if (cost >= best) continue;
            best = cost;
            *at_x = place;
            *at_y = floor;
        }
    }
    return best != 1 << 30;
}

// With the knife, a soldier that stands in one place for a second is gone for: he walks its way, with no turning back from its fire, leaps at it along
// a floor, and up to it floor by floor, until he uses the knife or the time runs out. What he chose at the end of his walk's step is changed here.
void allen_goes_for(std::uint32_t allen, std::uint32_t data, bool walk_ends) {
    const std::uint32_t soldier = msa::read32(data);
    const bool there = soldier >= 0x02000000u && soldier < 0x02040000u && (msa::read8(soldier + kActorDead) & kDeadBit) == 0u;
    std::uint32_t chase = msa::read32(kKeptAllenChase), still = msa::read32(kKeptAllenStill);
    if (!there || g_allen.still_steps == 0 || msa::read16(data + kAllenFlags) != kAllenNoGun) {
        msa::write32(kKeptAllenChase, 0u);
        msa::write32(kKeptAllenStill, 0u);
        return;
    }
    const int x = body_x(soldier), y = body_y(soldier);
    const std::uint32_t stood = msa::read32(kKeptAllenStood);
    const int stood_x = static_cast<std::int16_t>(stood & 0xFFFFu), stood_y = static_cast<std::int16_t>(stood >> 16);
    if (std::abs(x - stood_x) > kAllenStillRange || std::abs(y - stood_y) > kAllenStillRange) {
        msa::write32(kKeptAllenStood, (static_cast<std::uint32_t>(x) & 0xFFFFu) | static_cast<std::uint32_t>(y) << 16);
        still = 0u;
    } else if (chase == 0u) {
        ++still;
    }
    const std::uint32_t next = msa::read32(allen + kActorState);
    if (next == kAllenKnife || next == kAllenKnifeOn) chase = still = 0u;
    if (chase == 0u && still >= static_cast<std::uint32_t>(g_allen.still_steps)) {
        chase = static_cast<std::uint32_t>(g_allen.chase_steps);
        still = 0u;
    } else if (chase != 0u) {
        --chase;
    }
    msa::write32(kKeptAllenChase, chase);
    msa::write32(kKeptAllenStill, still);
    const std::uint32_t rest = msa::read32(kKeptAllenLeapRest);
    if (rest != 0u) msa::write32(kKeptAllenLeapRest, rest - 1u);
    if (chase == 0u || !walk_ends) return;

    const int dx = x - body_x(allen), dy = y - body_y(allen);
    const bool can_leap = rest == 0u;
    if (next == kAllenOffEdge) {
        // Off the end of a floor: on to the soldier if it is not below, in place of the game's jump to a fixed place.
        if (dy >= -8 && dy <= g_allen.leap_up && allen_leap(allen, x, y, dy > 8 ? kAllenJumpUp : kAllenLeapFlat)) return;
        return;
    }
    if (next != kAllenWalks && next != kAllenTurns && next != kAllenJumps && next != kAllenHops) return;
    if (msa::read8(data + kAllenInAir) != 0u) return;
    const std::uint32_t way = msa::read8(data + kAllenWay), wanted = dx >= 0 ? 0u : 0xFFu;
    const std::uint32_t walks_on = std::abs(dx) >= 16 && way != wanted ? kAllenTurns : next == kAllenTurns && std::abs(dx) < 16 ? kAllenTurns : kAllenWalks;
    if (dy > 8) {
        int to_x = x, to_y = y;
        const bool reach = dy <= g_allen.leap_up || allen_floor_towards(allen, x, y, &to_x, &to_y);
        if (can_leap && reach && allen_leap(allen, to_x, to_y, kAllenJumpUp)) return;
    } else if (dy >= -8) {
        const int away = std::abs(dx);
        if (can_leap && away >= g_allen.leap_from && away <= g_allen.leap_to && allen_leap(allen, x - (dx > 0 ? 20 : -20), y, kAllenLeapFlat)) return;
    }
    msa::write32(allen + kActorState, walks_on);
}

// The end of each of his steps, with what comes next already chosen.
void allen_step_ends(std::uint32_t) {
    const std::uint32_t allen = g_cpu.R[0];
    if (!allen_is(allen)) return;
    const std::uint32_t data = msa::read32(allen + kActorData), back = g_cpu.R[14];
    msa::write32(kKeptAllen, allen);
    // The hit with the gun in his hands, for as long as he has it.
    const std::uint32_t flags = msa::read16(data + kAllenFlags);
    const bool with_gun = (flags & kAllenHasMore) != 0u, hits = with_gun && allen_hits_with_gun();
    if (with_gun && ((flags & kAllenNoKnife) != 0u) == hits) write16(data + kAllenFlags, flags ^ kAllenNoKnife);
    const std::uint32_t hit = back == kAllenKnifeEnds && hits ? msa::read32(kKeptAllenHit) + 1u : 0u;
    msa::write32(kKeptAllenHit, hit);
    if (hit == static_cast<std::uint32_t>(kAllenHitAt)) allen_swings(allen);
    if (!g_on) return;
    // A laugh as a soldier dies, as when he comes in, once he is on his feet.
    std::uint32_t kept = msa::read32(kKeptAllenFlags);
    const std::uint32_t second = msa::second_soldier();
    const std::uint32_t dead = ((msa::read8(kPlayer + kActorDead) & kDeadBit) != 0u ? 1u : 0u) | (second != 0u && (msa::read8(second + kActorDead) & kDeadBit) != 0u ? 2u : 0u);
    const std::uint32_t step = msa::read16(kStep);
    if ((dead & ~msa::read32(kKeptAllenDead)) != 0u && g_allen.laugh != 0) {
        kept |= kAllenLaughOwed;
        msa::write32(kKeptAllenLaugh, step);
    }
    msa::write32(kKeptAllenDead, dead);
    if ((kept & kAllenLaughOwed) != 0u) {
        const std::uint32_t next = msa::read32(allen + kActorState);
        if (static_cast<std::uint16_t>(step - msa::read32(kKeptAllenLaugh)) > kAllenLaughWaits) {
            kept &= ~kAllenLaughOwed;
        } else if ((next == kAllenWalks || next == kAllenDecides) && msa::read8(data + kAllenInAir) == 0u) {
            kept = (kept & ~kAllenLaughOwed) | kAllenLaughStarts;
            msa::write32(allen + kActorState, kAllenLaughs);
            msa::write32(kKeptAllenFlags, kept);
            return;
        }
    }
    msa::write32(kKeptAllenFlags, kept);
    allen_goes_for(allen, data, back == kAllenWalkEnds);
}

// A laugh of this file's has just started its animation: past the frames of his coming in from above, if it has them.
void allen_laugh_goes_on(std::uint32_t) {
    const std::uint32_t allen = g_cpu.R[0], kept = msa::read32(kKeptAllenFlags);
    if ((kept & kAllenLaughStarts) == 0u || allen != msa::read32(kKeptAllen)) return;
    msa::write32(kKeptAllenFlags, kept & ~kAllenLaughStarts);
    const std::uint32_t animation = msa::read32(allen + kActorAnimation), start = msa::read32(animation + kAnimationStart), laugh = start + kAllenDropLength;
    if (msa::read32(animation + kAnimationAt) != start || start < 0x08000000u) return;
    if (msa::read8(laugh) != kAnimationSound || msa::read8(laugh + 1u) != kAllenLaughSound) return;
    msa::write32(animation + kAnimationAt, laugh);
}

// His pictures from the sheets: the hit, in place of the knife's frames while he has the gun, and the gun he left, in place of the item's box.
bool swings_the_gun(std::uint32_t actor) {
    return msa::read32(actor + kActorState) == kAllenKnifeOn && (msa::read16(msa::read32(actor + kActorData) + kAllenFlags) & kAllenHasMore) != 0u &&
           allen_hits_with_gun();
}

bool allen_art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on) return false;
    // By its mark and not by the word that keeps it: that one says it is taken from the step it is, and the capsule's H came out for its last ones.
    if (const std::uint32_t state = msa::read32(actor + kActorState); state >= kItemCodeFirst && state < kItemCodeEnd) {
        if (g_allen_gun_width == 0 || msa::read16(msa::read32(actor + kActorData) + kAllenGunMark) != kIsAllenGun) return false;
        const std::vector<std::uint16_t>& blue = g_allen_gun_pixels[1];
        *picture = {kAllenGunLeft, kAllenGunTop, g_allen_gun_width, g_allen_gun_height, state == kItemIsTaken && !blue.empty() ? blue.data() : g_allen_gun_pixels[0].data()};
        return true;
    }
    if (actor != msa::read32(kKeptAllen) || !allen_is(actor)) return false;
    const std::uint32_t hit = msa::read32(kKeptAllenHit);
    int frame = g_allen_art_test;
    if (frame == -2) return true;  // Nothing of him, for a picture of what is behind.
    if (frame < 0) {
        // He draws before his step ends, in the knife's state from its first step: the count is of the steps before this one.
        if (!swings_the_gun(actor)) return false;
        frame = static_cast<int>(hit);
    } else if (!allen_hits_with_gun()) {
        return false;
    }
    frame = std::clamp(frame, 0, kAllenHitFrames - 1);
    *picture = {flipped ? kAllenHitLeft : kAllenHitLeftMirrored, kAllenHitTop, g_allen_hit_width, g_allen_hit_height, g_allen_hit[flipped ? 0 : 1][frame].data()};
    return true;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (++g_frames % 60 == 0) read_if_changed();
    if (!g_train_set) set_train();
    if (gbarecomp::active_bus() != nullptr) msa::gun_step(kKeptAllenGun);
}

void install() {
    find_file();
    read_if_changed();
    if (g_values.empty()) read_file();
    msa::before(kGunTimerMade, gun_timer_made);
    msa::before(kGunTimerStep, gun_timer_step);
    msa::before(kCannonStarts, cannon_starts);
    msa::before(kCannonStep, cannon_step);
    msa::before(kShellFired, shell_fired);
    msa::before(kShellSpeedSet, shell_speed_set);
    msa::before(kJumpStarts, jump_starts);
    msa::before(kLifeWritten, life_written);
    msa::before(kSecondHalfTested, second_half_tested);
    msa::before(kTankShellMade, tank_shell_made);
    msa::before(kTankShellStarts, tank_shell_starts);
    msa::before(kTanksStep, tanks_step);
    msa::before(kMapRead, grenadier_floor);
    msa::before(kFloorBurns, floor_burns);
    msa::before(kTrainStep, train_step);
    msa::before(kTurretWaits, turret_waits);
    msa::before(kMineMade, mine_made);
    msa::before(kMineStarts, mine_starts);
    msa::before(kPlaneStep, plane_step);
    msa::before(kPlaneBulletStarts, plane_bullet_starts);
    msa::before(kAimedFires, aimed_fires);
    msa::before(kAimedWaits, aimed_waits);
    msa::before(kClosingAimDone, closing_aim_done);
    msa::before(kMissileBreaks, missile_breaks);
    msa::before(kHatchCounted, hatch_counted);
    msa::before(kHatchesCounted, hatch_counted);
    msa::before(kHatchAsked, hatch_asked);
    msa::before(kPlaneTail, plane_tail);
    msa::before(kPassCounts, pass_counts);
    msa::before(kTanksLife, tanks_life);
    msa::before(kTankCannonLife, tanks_life);
    msa::before(kTankLifeAgain, tank_life_again);
    msa::before(kTrainLife, train_life);
    msa::before(kTrainHalfTested, train_half_tested);
    msa::before(kPlaneLife, plane_life);
    msa::before(kPlaneHalfTested, plane_half_tested);
    msa::before(kFinalLife, final_life);
    msa::before(kFinalEyeLife, final_life);
    msa::before(kFinalHurtTested, final_hurt_tested);
    msa::before(kFinalStep, final_step);
    msa::before(kMinionStarts, minion_starts);
    msa::before(kMinionShotStarts, minion_shot_starts);
    msa::before(kRayMoves, ray_moves);
    msa::before(kAllenLife, allen_life);
    msa::before(kAllenLifeAgain, allen_life_again);
    msa::before(kAllenStepEnds, allen_step_ends);
    msa::before(kAllenLosesGun, allen_loses_gun);
    msa::before(kAllenInTheAir, allen_in_the_air);
    msa::before(kAllenLaughGoesOn, allen_laugh_goes_on);
    msa::before(kLevelLoads, allen_level_loads);
    msa::replace("allen_knife_hits", kAllenKnifeHits, allen_knife_hits);
    msa::actor_art(allen_art);
}

void changed(bool on) {
    g_on = on;
    g_train_set = false;
}

}  // namespace

bool msa::allen_hits(std::uint32_t actor) {
    return g_on && actor == msa::read32(kKeptAllen) && allen_is(actor) && (g_allen_art_test != -1 || swings_the_gun(actor));
}

// A number of the game's code that this changes, for view.cpp, which has the hook: the train's left end where it is twice the place, and its right end
// where it is a half of it.
int msa::other_immediate(std::uint32_t pc, std::uint32_t, std::uint32_t* value) {
    if (!train_goes_further()) return 0;
    for (const std::uint32_t at : kTrainLeftNumbers) {
        if (pc == at) {
            *value = static_cast<std::uint32_t>(g_boss3.train_left) * 2u;
            return 1;
        }
    }
    for (const std::uint32_t at : kTrainRightNumbers) {
        if (pc == at) {
            *value = static_cast<std::uint32_t>(g_boss3.train_right) / 2u;
            return 1;
        }
    }
    return 0;
}

MSA_LIVE_FEATURE(arcade_difficulty, "arcade_difficulty", nullptr, install, frame, changed);
