// Arcade rules, as the Neo Geo game has them. One hit kills, with the arcade's fall. The player drops from the sky in place, on a floor, blinking, while lives last, and after that
// a continue counts down over the stopped game. The game's own Mission Failed comes when the player lets it run out. A vehicle keeps its own life, as it has in the game,
// and signs show on a free one and on one with no life. The HUD says 1UP=n in place of LIFE. The pictures are in arcade_art.bin, next to the exe, which tools/sprite_art.py makes from art/sprites. See CLAUDE.md, "Arcade rules".
#include "enemy_sheets.h"
#include "mods.h"
#include "player_deaths.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "gba_ppu.h"

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u;
constexpr std::uint32_t kActorState = 0x08u, kActorFlip = 0x27u, kActorDepth = 0x32u, kActorDepth2 = 0x34u, kActorBody = 0xA4u, kActorLife = 0xA8u;
constexpr std::uint32_t kActorHit = 0xB4u, kActorPlayers = 0xB6u, kActorFlags = 0xBCu, kActorData = 0xCCu;
constexpr std::uint8_t kFlagDead = 0x80u, kFlagSafe = 0x40u, kOnGround = 0x80u;
constexpr std::uint32_t kBodyLocalX = 0x00u, kBodyLocalY = 0x04u, kBodySpeedX = 0x08u, kBodySpeedY = 0x0Cu, kBodyParent = 0x10u;
constexpr std::uint32_t kOnTheMap = 0x03004530u, kOnTheOtherMap = 0x030044B0u;  // A body's parent when it stands on them, as 0x0800A044 reads them.
constexpr std::uint32_t kBodyFixedX = 0x14u, kBodyFixedY = 0x18u, kBodyLastX = 0x1Cu, kBodyLastY = 0x20u, kBodyX = 0x16u, kBodyY = 0x1Au;
// The player's data.
constexpr std::uint32_t kDataIndex = 0x01u, kDataCameraX = 8u, kDataCameraY = 9u, kDataEnded = 0x0Bu, kDataTimer = 0x14u, kDataBlink = 0x18u, kDataBlinkOn = 0x4Au, kDataVisible = 0x4Bu, kDataBombType = 0x5Eu, kDataBombs = 0x5Fu;
constexpr std::uint8_t kBlinking = 0x04u;
constexpr int kBlinkSteps = 90;  // The game's own after a hit is 48.
constexpr int kBlinkAfterStart = 45;  // Coming back by Start, a second and a half, as the player saw in the arcade.
constexpr std::uint32_t kStanding = 0x080142B0u;  // (actor) To standing, with its animation.
constexpr std::uint32_t kOnAParachute = 0x08013D78u;  // (actor) A way in from above, with a parachute (0x08016E98).
constexpr std::uint32_t kParachuteStates[] = {0x08016F05u, 0x08016F7Du, 0x08016FADu};
constexpr std::uint32_t kDoesNothing = 0x08013A11u;  // A state, the game's own, that is only a return.
constexpr std::uint8_t kWaiting = 0x10u;  // In the data's byte kDataVisible, with that state: not in the game yet, as 0x08012640 leaves a player, which 0x08012694 takes as free to leave.
constexpr std::uint32_t kPlayerStarts = 0x08013799u, kPlayerWaits = 0x080137C9u;  // At each part, up to its way in (0x080137EC).
constexpr std::uint32_t kNormalBomb = 1u;
constexpr std::uint32_t kBombsAfterDying = 10u;

// The first one out of lives with the second one playing, in memory the game does not use, after two_players.cpp's, so that a saved state brings it too.
constexpr std::uint32_t kKeptFirstOut = 0x0203E090u, kKeptFirstCount = 0x0203E094u, kKeptFirstGun = 0x0203E098u, kKeptFirstLanding = 0x0203E09Cu;
constexpr int kStepsOfCountdown = 510;  // Ten numbers, of 51 steps each, as the whole screen's.
// The first one out took a continue while the game waits (msa::game_waits): it comes in at the next part's way in, or when the game plays again.
constexpr std::uint32_t kKeptFirstWaits = 0x0203E250u;
// The first one let its countdown run out while the second one plays: out of the game, its score lost, until its Start, which brings it in anew, free.
constexpr std::uint32_t kKeptFirstGone = 0x0203E254u;
// The game takes the controls (bit 0x10 of 0x0300228D clears, 0x080097E4) as a boss dies, on a way out and at a part's start, and the level manager
// stops playing at the mission's end. Read from the ROM, measured at Mission 1's boss.
constexpr std::uint32_t kLevelState = 0x0300228Du, kControlsOn = 0x10u, kFreeActor = 0x080040A9u;
// Arcade rules go from a mission to the next one's briefing, as the arcade does, and not to Base Camp. After the tally, 0x08009545 unlocks the next stage
// and calls 0x080044C4, which asks for scene 4, Base Camp (0x030020E7), from 0x08009588. When the level manager ends, the scene's actor (0x08005498) keeps
// 0x080050DD, Base Camp, at 0x030020EC, and goes to it through 0x08005A9D and 0x08005AC1. 0x08005231 is where a mission's briefing starts: it clears the
// scene and, as 0x030020E7 is not 1, shows the art of the mission at 0x030020E8 (0x0800526D) and starts it (0x0800535D), as Base Camp's mission list does
// by 0x080044DC. Read from the ROM, and followed in the test room by a log of those bytes.
constexpr std::uint32_t kAsksBaseCamp = 0x080044C4u, kAfterMissionEnds = 0x0800958Du, kSceneGoesOn = 0x08005AC0u, kNextScene = 0x030020ECu;
constexpr std::uint32_t kBaseCampScene = 0x080050DDu, kBriefing = 0x08005231u, kMissionAsked = 0x030020E8u, kMissionNow = 0x0300228Au, kLastMission = 4u;
constexpr std::uint32_t kPaused = 0x0300220Eu;
constexpr std::uint32_t kUpdateButtons = 0x0800315Cu;
constexpr std::uint32_t kAfterFirstBox = 0x080095F2u, kFirstBox = 0x03004870u, kNoBox = 0x8000u;  // What items touch, kept by 0x08059524 each step.
constexpr int kStepsAsAGhost = 120;
constexpr int kBesideTheOther = 20;

// The heavy machine gun that a soldier out of lives leaves: an item of kind 1, as a prisoner drops one (0x08050E94). It lies, blinks for its last 36 steps and goes by itself (0x080594AC), when the countdown does.
constexpr std::uint32_t kNewActor = 0x080041E0u, kItemsParent = 0x020001D0u, kItemStarts = 0x0805878Du, kItemLies = 0x0805A501u, kItemTaken = 0x0805A59Du, kNoActor = 0x020004E0u;
constexpr std::uint32_t kItemKind = 0x14u, kGunKind = 1u;
constexpr int kGunSteps = kStepsOfCountdown - 36;
constexpr int kGunDropsFrom = 12;
constexpr std::uint32_t kInTheAir = 0x03004460u, kBodyPlaced = 0x08009F4Cu;

constexpr std::uint32_t kDamage = 0x0805DB08u;          // (attacker, target, attack's record, ?, damage on the stack)
constexpr std::uint32_t kAttackClass = 0x08u, kClassKnife = 2u;  // In the record: the player's own knife and the soldiers' are of this class.
constexpr std::uint32_t kDyingOnGround = 0x08016D54u;   // State: a timer, and when it ends the mark that ends the mission.
constexpr std::uint32_t kDyingOutOfView = 0x08016E84u;  // State: the same mark, and takes the actor away.
constexpr std::uint32_t kDyingOnGroundState = 0x08016D55u, kDyingInAirState = 0x08016D89u;  // As the actor has them.
constexpr std::uint32_t kPlayerAnew = 0x080125B8u;      // Life, weapon and bombs as at the start of a mission.
constexpr std::uint32_t kPause = 0x08006418u;           // Once a frame in a level: returning 0 stops the logic and dims the picture.
constexpr std::uint32_t kBothCanLeave = 0x08009944u;
constexpr std::uint32_t kLoadLevel = 0x08009090u;
constexpr std::uint32_t kLifeBarValue = 0x08029678u;    // (value, most): how much of the life bar to fill.
constexpr std::uint32_t kAfterLifeBarValue = 0x08012161u;
constexpr std::uint32_t kLevelFlags = 0x03002286u;  // A word, as 0x08008C88 reads it.
constexpr std::uint32_t kSetForm = 0x08012B84u, kSetGun = 0x08012B60u, kSetGunPicture = 0x080136DCu, kLoadGun = 0x08012B2Cu;

constexpr std::uint32_t kButtonsPressed = 0x03004448u;  // New this frame.
constexpr int kButtonStart = 0x08, kButtonJump = 0x01;
constexpr std::uint32_t kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
constexpr std::uint32_t kStep = 0x03002B00u;
constexpr std::uint32_t kVehicle = 0x03004730u;  // The low half of the actor the player rides, or 0.
constexpr std::uint32_t kFirstRegions = 0x03002BC0u;
constexpr std::uint32_t kPitHeights = 0x03002270u;
constexpr std::uint32_t kManagerData = 0x020001CCu;
constexpr std::uint32_t kNextLevelWord = 0x03002288u, kNextEntryWord = 0x0300228Cu;  // See cheats.cpp.

// The signs of vehicles, by the state of the actor. A tank with no life gives 96 steps to get out (0x0801E470), and the other two kinds do the same.
// A vehicle nobody rides, and where its IN goes: ahead of its middle, the way it looks, and how high its point is, over the cabin.
// Measured from the frames in the ROM and from where the rider sits when ridden: the plane's 12 ahead and 15 up from its body,
// and the walker's hatch, by its dome, about 18 behind its middle, as the soldier comes up there on getting in.
struct FreeVehicle {
    std::uint32_t state;
    int ahead, height;
};
constexpr FreeVehicle kFreeVehicles[] = {{0x0801CF65u, 0, 44}, {0x0801F13Du, 12, 38}, {0x08020A6Du, -18, 62}};
constexpr std::uint32_t kNoLifeStates[] = {0x0801E4C9u, 0x0801F8E5u, 0x08022CD9u};
constexpr std::uint32_t kThrownOut = 0x08015281u;  // The player's state, after 0x0801C068.
constexpr std::uint32_t kTankBlows = 0x0801E7A8u;  // (actor) It throws out whoever is in it, unhurt.
constexpr std::uint32_t kPlaneBlows = 0x0801F9ACu;  // The same of the plane.
constexpr std::uint32_t kDying = 0x08016C05u;      // The player's state: what comes after the last of the life.
constexpr int kVehicleHeight = 44, kOverAHatch = 48, kCopterCabin = 14, kOverACopter = 52;
constexpr int kOutHigher = 8;  // The sign with no life is as tall, with its letters at the bottom.
constexpr int kPlayerHeight = 38;
// The level manager, while the mission's end plays, with its big letters (0x08009404 on). No signs then.
constexpr std::uint32_t kLevelManager = 0x02000100u, kManagerPlays = 0x08009319u;
constexpr std::uint32_t kPartLeaves[] = {0x0800915Du, 0x08009185u};  // On to another part, and its 16 steps of going dark, with this one's actors still running.
constexpr std::uint32_t kMissionOverStates[] = {0x08009461u, 0x08009499u, 0x08009501u, 0x08009545u};
constexpr int kStepsForASignFrame = 2;
constexpr int kStepsOfP1 = 75;

constexpr std::uint32_t kSortedToOamBuffer = 0x080028E4u, kBufferToOam = 0x08002B00u, kSpritesBeingBuilt = 0x03000C88u;
constexpr std::uint32_t kFade = 0x030020B0u, kSendPalettes = 0x08003B64u;  // See scenery.cpp.

// Measured in the player's video of the arcade: a number every 1.7 seconds, narrowing for about 0.45 of them and the next one widening for as many,
// and the sound of the continue, "continue bucle", starting with each one.
constexpr int kFramesForANumber = 102;
constexpr int kFramesOfTheTurn = 24;
// A jump goes to the next number at once, which comes whole and stays for 60 frames, or in a corner for 30 of the game's steps (the player's clip of 2026-12-28).
constexpr int kFramesIntoAfterAJump = kFramesForANumber - 60, kStepsOfACornersNumber = kStepsOfCountdown / 10, kStepsLeftAfterAJump = 30;
constexpr const char* kContinueSound = "continue";
constexpr int kNumberBelowMiddle = 9, kPressBelowMiddle = 46;  // The number's place is that of the player's picture of the arcade, where it fits pixel by pixel. That picture has the other text in another place.

// From these places the game draws an actor's frame, with the actor in r8. See sprite_art.cpp.
constexpr std::uint32_t kDrawFrame = 0x080026DCu, kAfterActorDrawn = 0x0801191Fu, kAfterActorDrawnFromSet = 0x080119E7u;
constexpr std::uint32_t kActorPriority = 0x2Fu;
constexpr std::uint32_t kSpriteList = 0x03000D90u, kSpriteListSize = 12u, kSpriteListDepth = 8u, kSpriteCount = 0x03000C80u;

// The soldiers' other deaths, from the full sheets (TYRA_DEATHS and WALTER_DEATHS in tools/sprite_art.py). The block DEATHS of Tyra's says what each is for (2026-12-23): the first for a
// knife on the ground, the second for any hit in the air and as another common one, fire for what explodes or burns,
// on her way and once she is on the floor, and the electric one for the bosses of Mission 3 and the end. How each goes is the arcade's, in player_deaths.h, and
// so is how long: coming back waits for it.
enum class Cause { Common, Knife, Fire, Shock };
constexpr std::uint32_t kSwordHits = 0x083CBD60u;  // Read from the ROM, by the code that uses each: 0x0863E61C + 0xC, the Japanese soldiers'.
// Mission 3's beam, and the final boss's rays, those that bounce and sweep (0x0806FC66, 0x0806FFAA) and the wide one (0x0806F2C6).
constexpr std::uint32_t kShockHits[] = {0x083CB8E4u, 0x083CB9C4u, 0x083CBA10u};
// The classes of what explodes or burns, but for those that are something running into her: the first tank's dash and landing, the motorbike, the bridge's plane,
// and dicokka.cpp's.
constexpr std::uint32_t kFireClasses[] = {5u, 7u, 9u, 12u, 13u};
constexpr std::uint32_t kRamHits[] = {0x083CB7E8u, 0x083CB854u, 0x080A05ACu, 0x080A05C4u, 0x080A0CD4u, 0x087D8070u};
// Of a flight that lasts longer than the arcade's, in the air: the fire's last steps go round, and the rest stay on their last picture.
constexpr int kFireRound = 16;
constexpr int kRowsOfAFall = 46;  // How tall what flies is, to keep it in the view.
constexpr int kSidesOfAFall = 24;  // How near the sides of the view it goes.
constexpr int kMostHeldSteps = 300;
// The fall of who has no full sheet, when shot on the ground: a frame of the sheet for this many steps, staying on the last one until the game's own time of it ends
// (48 steps, 0x08016D55), and how far back it goes on arriving at each, by eye. A knife and a death in the air have the game's own.
constexpr int kStepsForADeathFrame = 2;
constexpr int kDeathSlide[] = {0, 0, 1, 3, 4, 4, 4, 4, 4, 4, 4, 4, 3, 3, 2, 1, 0, 0, 0};
constexpr int kFeetCanClimb = 4, kFeetCanDrop = 6;
// The drop from the sky: a frame of the sheet each step, then stays on the last, crouched, until this many have passed.
constexpr int kStepsOfTheDrop = 14;

// The HUD. Its map is written to this buffer, 64 bytes a row, which goes to VRAM when the byte says so (0x08028DE4 and 0x08028D9C). Row 0 of its panel has the word LIFE in tiles 0x68 to 0x6A, from column 5.
constexpr std::uint32_t kHudMap = 0x0200B3B0u, kHudMapChanged = 0x0200C3B0u, kHudTiles = 0x0600C000u, kHudDigits = 0x0808B070u;
constexpr std::uint32_t kLifeColumn = 5u, kLifeTile = 0x68u, kPanelEmptyTile = 0x60u, kPanelPalette = 0xE000u;
constexpr std::uint32_t kFreeTile = 0x3Au;  // After the digits: nothing in the ROM loads tiles from here to 0x3F.
constexpr std::uint32_t kTileWords = 8u;
constexpr std::uint32_t kPanelEdge = 0x22222222u;  // The first row of the tiles of that row of the panel.
// In the shape of the player's picture of the arcade, and the colors of the HUD's digits. Their last row, the black under them, does not fit under the panel's edge, and the bar's edge takes its place.
constexpr const char* kLetterU[] = {"FF4..FF4", "FF4..FF4", "FF4..FF4", "BB4..BB4", "884..884", "994..994", "4AAAAA44"};
constexpr const char* kLetterP[] = {"FFFFFF4.", "FF444FF4", "FF4..FF4", "BBBBBB44", "8844444.", "994.....", "AA4....."};
constexpr const char* kLetterEquals[] = {"........", "FFFFF4..", "444444..", "........", "........", "999994..", "444444.."};

struct Cel {
    int left = 0, top = 0, width = 0, height = 0;
    std::vector<std::uint16_t> pixels;
};

using Cels = std::vector<Cel>;

struct Shown {
    const Cel* cel;
    int left, top, key;
    std::uint32_t actor = 0u;  // Whose it is, for the frames between two steps (msa::between_actor).
};

constexpr int kMostShown = 16;
constexpr int kKeyWorld = 256;  // In front of the world's sprites, behind the HUD's.

// The player's animations: by character, Walter and then Tyra, and looking right and then left.
struct PlayerArt {
    Cels shot[2], sky[2];
    // The other deaths, from the full sheets: all of them, or none. Walter's has no blaze, as his burning is one row, and no smoke.
    Cels knife[2], tumble[2], burn[2], blaze[2], charred[2], shock[2], smoke[2];
    bool more = false;
};

Cels g_in, g_out, g_p1, g_p2, g_digits, g_title, g_press;
PlayerArt g_art[2];
Cels g_jet[2];  // Of blood, out of the neck, for either soldier.
Cel g_turning;  // The number, as wide as it is now.
Shown g_built[kMostShown], g_shown[kMostShown], g_screen[4];
int g_built_count = 0, g_shown_count = 0, g_screen_count = 0;
std::uint16_t g_levels[3][32];
bool g_faded = false;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

int g_lives = 3, g_continues = 3;  // From settings.ini. Continues below 0: no limit.
int g_spare = 2, g_continues_left = 3;
// The continues are the arcade's credits, and last a whole game: from a file chosen, or from the game's own continue after Mission Failed, on through
// its missions. The scene's actor is in this state in File Select.
bool g_credits_anew = true;
constexpr std::uint32_t kSceneActorState = 0x020047C8u, kSceneFileSelect = 0x08004FD9u;
bool g_continue_on = false, g_revive_now = false, g_game_over = false, g_level_asked = false;
bool g_caught_inside[2] = {false, false};
int g_continue_frames = 0;
int g_sign_until[2] = {-1, -1};  // Each soldier's sign over its head, up to this step.
bool g_on = false;
// The fall of each soldier when shot on the ground, from the sheets. A knife, or a death in the air, has the game's own frames.
struct Fall {
    bool on = false, by_knife = false, in_air = false;
    Cause cause = Cause::Common;
    bool tumbles = false;  // The second of her common deaths.
    bool landed = false, over = false;
    int step = 0, look = 0, held = 0;
    std::size_t frame = 0u;
    int steps = 0, x = 0, y = 0;  // With no full sheet.
    int left_end = 0, right_end = 0;  // What the view had to each side as it started.
    int highest = 0, room = 0;  // How high it goes in the arcade, and what there is here up to the top of the view.
};
Fall g_falls[2];
// The drop from the sky of each soldier, and how long they blink after it.
bool g_entering[2] = {false, false}, g_short_blink[2] = {false, false}, g_keeps_what_it_has[2] = {false, false}, g_by_parachute[2] = {false, false};
int g_enter_steps[2] = {0, 0};
bool g_comes_on_gun = false;
int g_ghost_steps = 0;

// Where each soldier last stood on the map.
struct Floor {
    std::int32_t x = 0, y = 0;
    std::uint32_t regions = 0u, parent = kOnTheMap;
};
Floor g_floors[2];

// What a soldier stands on that is not the map: up to 8 bodies of 0x58 bytes, each with a small map of its own at +0x28 (0x0800F908 reads it), as the
// platforms of the final battle, which are all there is to stand on in most of it. Which one each soldier last stood on and how far along it, whether
// that was the last thing it stood on, and the one chosen for it to come back on, or 0 for the map.
constexpr std::uint32_t kGrounds = 0x030022B8u, kGroundSize = 0x58u, kGroundCount = 8u, kGroundMap = 0x28u;
struct Stood {
    std::uint32_t ground = 0u, regions = 0u;
    int along = 0;
    bool last = false;
};
Stood g_stood[2];
std::uint32_t g_ground_chosen[2];

int s16(std::uint32_t addr) {
    return static_cast<std::int16_t>(msa::read16(addr));
}

void write8(std::uint32_t addr, std::uint32_t value) {
    const std::uint32_t word = addr & ~3u;
    const std::uint32_t shift = (addr & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | ((value & 0xFFu) << shift));
}

void write16(std::uint32_t addr, std::uint32_t value) {
    write8(addr, value);
    write8(addr + 1u, value >> 8);
}

std::uint32_t player_data() {
    return msa::read32(kPlayer + kActorData);
}

const PlayerArt& art_of(std::uint32_t soldier) {
    return g_art[msa::read8(msa::read32(soldier + kActorData)) != 0u ? 1 : 0];
}

const PlayerArt& player_art() {
    return art_of(kPlayer);
}

int setting_number(const char* key, int otherwise) {
    const std::string value = msa::setting(key);
    return value.empty() ? otherwise : std::atoi(value.c_str());
}

// The lives count from each new mission, also when they change in the options menu. The credits only from a new game, or when their number is changed
// there, at the next mission.
void new_mission() {
    g_lives = std::max(setting_number("arcade.lives", 3), 1);
    const int continues = setting_number("arcade.continues", 3);
    g_spare = g_lives - 1;
    if (g_credits_anew || continues != g_continues) g_continues_left = continues;
    g_continues = continues;
    g_credits_anew = false;
    g_continue_on = g_revive_now = g_game_over = g_comes_on_gun = false;
    g_falls[0] = g_falls[1] = Fall{};
    g_entering[0] = g_entering[1] = g_short_blink[0] = g_short_blink[1] = g_keeps_what_it_has[0] = g_keeps_what_it_has[1] = false;
    g_screen_count = 0;
    g_sign_until[0] = g_sign_until[1] = -1;
    std::fprintf(stderr, "[msa] arcade: lives anew, credits %d\n", g_continues_left);
}

void first_expires() {
    msa::write32(kKeptFirstGone, 1u);
    msa::write32(kKeptFirstCount, 0u);
    msa::score_reset(0);
    std::fprintf(stderr, "[msa] arcade: the first one let its countdown run out, out of the game\n");
}

// What is in memory goes too. Not from install(), when there is no memory yet. One out that took no continue stays out of the game while the second one
// plays, as the player asked; alone, it plays.
void everyone_back() {
    msa::second_starts_anew();
    const bool stays_out = msa::read32(kKeptFirstOut) != 0u && msa::read32(kKeptFirstWaits) == 0u && msa::second_plays();
    if (stays_out) {
        if (msa::read32(kKeptFirstGone) == 0u) first_expires();
    } else {
        msa::write32(kKeptFirstOut, 0u);
        msa::write32(kKeptFirstGone, 0u);
    }
    msa::write32(kKeptFirstWaits, 0u);
    msa::write32(kKeptFirstCount, 0u);
    msa::write32(kKeptFirstGun, 0u);
    msa::write32(kKeptFirstLanding, 0u);
    msa::picks_forget();
}

// Any hit is the last: the game goes on as for the one that takes the last of the life.
void damage_coming(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t target = g_cpu.R[1];
    if (target != kPlayer && target != msa::second_soldier()) return;
    // Out, on its way through a part's way in, it has no picture, and nothing can hit it. The game clears this flag at its own step.
    if (target == kPlayer && msa::read32(kKeptFirstOut) != 0u) write8(kPlayer + kActorFlags, msa::read8(kPlayer + kActorFlags) | kFlagSafe);
    if ((msa::read32(g_cpu.R[13] + 4u) & 0xFFFFu) == 0u || (msa::read8(target + kActorFlags) & (kFlagDead | kFlagSafe)) != 0u) return;
    // One that does not die of this hit has the game's own for it, with its life bar's rules: 1 left after it, and its state of being hit.
    if (msa::takes_the_hit(target)) {
        write16(target + kActorLife, (msa::read32(g_cpu.R[13] + 4u) & 0xFFFFu) + 1u);
        return;
    }
    write16(target + kActorLife, 1u);
    const std::uint32_t attack_class = msa::read16(g_cpu.R[2] + kAttackClass);
    Fall& fall = g_falls[target == kPlayer ? 0 : 1];
    fall = Fall{};
    fall.by_knife = attack_class == kClassKnife;
    const auto among = [](const auto& list, std::uint32_t value) { return std::find(std::begin(list), std::end(list), value) != std::end(list); };
    if (fall.by_knife || g_cpu.R[2] == kSwordHits) fall.cause = Cause::Knife;
    else if (among(kShockHits, g_cpu.R[2])) fall.cause = Cause::Shock;
    else if (among(kFireClasses, attack_class) && !among(kRamHits, g_cpu.R[2])) fall.cause = Cause::Fire;
    std::fprintf(stderr, "[msa] arcade: %s hit by class %u, record %08X, cause %d\n", target == kPlayer ? "the first one" : "the second one", attack_class, g_cpu.R[2], static_cast<int>(fall.cause));
}

// 0x08008C48(x): how low the player can go at x, from pairs of an x and a y.
int pit_height(int x) {
    std::uint32_t pair = msa::read32(kPitHeights);
    if (pair == 0u) return 0;
    while (x > s16(pair)) pair += 4u;
    return s16(pair + 2u);
}

bool is_ground(std::uint32_t parent) {
    return parent >= kGrounds && parent < kGrounds + kGroundCount * kGroundSize && (parent - kGrounds) % kGroundSize == 0u;
}

// The top of a ground's own map, in the world: its columns from left to right and the height to stand at. The map: s16 x and y of its first tile, in
// tiles of 8 from the ground's place, s16 width and height, a word to add, and its tiles' bytes, the top row first. False if it is not there.
bool ground_top(std::uint32_t ground, int* left, int* right, int* top) {
    const std::uint32_t map = msa::read32(ground + kGroundMap);
    if (map < 0x08000000u || map >= 0x0A000000u) return false;
    const int x0 = static_cast<std::int16_t>(msa::read16(map)), y0 = static_cast<std::int16_t>(msa::read16(map + 2u));
    const int width = static_cast<std::int16_t>(msa::read16(map + 4u)), height = static_cast<std::int16_t>(msa::read16(map + 6u));
    const std::uint32_t tiles = msa::read32(map + 0xCu);
    if (width <= 0 || width > 64 || height <= 0 || height > 64 || tiles < 0x08000000u || tiles >= 0x0A000000u) return false;
    int first = -1, last = -1;
    for (int column = 0; column < width; ++column) {
        if (msa::read8(tiles + static_cast<std::uint32_t>(column)) == 0u) continue;
        if (first < 0) first = column;
        last = column;
    }
    if (first < 0) return false;
    const int x = static_cast<std::int16_t>(msa::read16(ground + kBodyX)), y = static_cast<std::int16_t>(msa::read16(ground + kBodyY));
    *left = x + (x0 + first) * 8;
    *right = x + (x0 + last) * 8 + 7;
    *top = y + (y0 + height) * 8;
    return true;
}

// Where a soldier last stood on the map, not on something that moves, riding or not. And which ground it last stood on, if it is on one.
void remember_floor(int who, std::uint32_t soldier, std::uint32_t ridden) {
    Floor& floor = g_floors[who];
    if (soldier == 0u || (msa::read8(soldier + kActorFlags) & kFlagDead) != 0u) return;
    const std::uint32_t actor = ridden != 0u ? 0x02000000u | ridden : soldier;
    if ((msa::read8(actor + kActorFlip) & kOnGround) == 0u) return;
    const std::uint32_t body = msa::read32(actor + kActorBody);
    if (body < 0x02000000u || body >= 0x02040000u) return;
    const std::uint32_t parent = msa::read32(body + kBodyParent);
    if (is_ground(parent) && ridden == 0u) {
        g_stood[who] = {parent, msa::read32(kFirstRegions), static_cast<std::int16_t>(msa::read16(body + kBodyX)) - static_cast<std::int16_t>(msa::read16(parent + kBodyX)), true};
        return;
    }
    if (parent != kOnTheMap && parent != kOnTheOtherMap) return;
    g_stood[who].last = false;
    const std::int32_t x = static_cast<std::int32_t>(msa::read32(body + kBodyFixedX));
    const std::int32_t y = static_cast<std::int32_t>(msa::read32(body + kBodyFixedY));
    if ((y >> 16) < pit_height(x >> 16)) return;
    floor.x = x;
    floor.y = y;
    floor.parent = parent;
    floor.regions = msa::read32(kFirstRegions);
}

// What the map has at a place, for a soldier: tiles whose high byte is 0x81 are not there for one, as a wall of Mission 5 that it walks through, and the
// floor that Mission 2's tanks stand on, 32 rows over the soldier's, which took the room for a soldier away from all of that room's floor.
std::uint16_t map_for_a_soldier(int x, int y) {
    const std::uint16_t word = msa::map_flags_at(x, y);
    return (word >> 8) == 0x81u ? static_cast<std::uint16_t>(0u) : word;
}

// Where the player can stand on column x, from the top of what the GBA's screen shows: free for the player's height, and over the pits' height.
bool floor_in_column(int x, int camera_y, int* floor_y) {
    int free_rows = 0;
    for (int y = camera_y + 168; y >= camera_y - 8; --y) {
        if (map_for_a_soldier(x, y) == 0u) {
            ++free_rows;
            continue;
        }
        if (free_rows >= kPlayerHeight && y + 1 > pit_height(x)) {
            *floor_y = y + 1;
            return true;
        }
        free_rows = 0;
    }
    return false;
}

// If the view shows that place. Where someone is to come back, also inside the walls of the player (view.cpp), which are 16 pixels from its sides, as a soldier can well be on the way to them.
bool in_view(int x, int y, int from_the_sides = 16) {
    const bool wide = msa::feature_on("view");
    const int left = s16(kCameraX) - gba::g_ws_native_view_left, top = s16(kCameraY) + 160 + gba::g_ws_native_view_top;
    return x >= left + from_the_sides && x <= left + (wide ? 320 : 240) - from_the_sides && y <= top && y >= top - (wide ? 224 : 168);
}

// The last floor, if the view still has it. If not, the nearest floor to the middle of the screen. In a part where the player has not stood on anything, as falling with a
// parachute, there is none to go by, and what is under the player may be nowhere the game means them to stand.
bool place_to_come_back(Floor& floor, int* x, int* y) {
    if (floor.regions != msa::read32(kFirstRegions)) return false;
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    const int floor_x = floor.x >> 16, floor_y = floor.y >> 16;
    if (in_view(floor_x, floor_y)) {
        *x = floor_x;
        *y = floor_y;
        return true;
    }
    floor.parent = kOnTheMap;
    for (int distance = 0; distance <= 104; distance += 8) {
        for (const int side : {-1, 1}) {
            const int column = camera_x + 120 + side * distance;
            if (floor_in_column(column, camera_y, y)) {
                *x = column;
                return true;
            }
        }
    }
    return false;
}

constexpr int kFeetInAFloor = 16, kFloorSearchDown = 200, kFloorSearchSideways = 112;

// A floor of the map under a place, or a little over it, as feet can be inside a floor's top: a row with nothing, over a row with something, room for a soldier
// above it, over the pits' height, and in view. Its top in *top.
bool floor_under(int x, int y, int* top) {
    for (int row = y + kFeetInAFloor; row >= y - kFloorSearchDown; --row) {
        if (map_for_a_soldier(x, row) != 0u || map_for_a_soldier(x, row - 1) == 0u) continue;
        int room = 0;
        while (room < kPlayerHeight && map_for_a_soldier(x, row + room) == 0u) ++room;
        if (room < kPlayerHeight || row < pit_height(x) || !in_view(x, row)) continue;
        *top = row;
        return true;
    }
    return false;
}

// Whatever the place chosen, the soldier only comes back on a floor: under it, or under the columns nearest to it, either side. False if the view has none.
bool on_a_floor(int* x, int* y) {
    for (int distance = 0; distance <= kFloorSearchSideways; distance += 4) {
        for (const int side : {1, -1}) {
            const int column = *x + side * distance;
            int top = 0;
            if (floor_under(column, *y, &top)) {
                *x = column;
                *y = top;
                return true;
            }
            if (distance == 0) break;
        }
    }
    return false;
}

bool place_for_unchecked(int who, int* x, int* y);
bool place_on_the_map(int who, int* x, int* y);

// A ground to come back on: the one it last stood on, as far along it as it was, if the view has that, or else the one nearest the middle of the view.
bool place_on_a_ground(int who, int* x, int* y) {
    constexpr int kFromItsEnds = 8;
    const std::uint32_t regions = msa::read32(kFirstRegions);
    int left = 0, right = 0, top = 0;
    const Stood& stood = g_stood[who];
    if (stood.ground != 0u && stood.regions == regions && ground_top(stood.ground, &left, &right, &top)) {
        const int at = std::clamp(static_cast<std::int16_t>(msa::read16(stood.ground + kBodyX)) + stood.along, left + kFromItsEnds, right - kFromItsEnds);
        if (in_view(at, top)) {
            *x = at;
            *y = top;
            g_ground_chosen[who] = stood.ground;
            return true;
        }
    }
    const int middle_x = s16(kCameraX) + 120, middle_y = s16(kCameraY) + 80;
    int best = 1 << 30;
    for (std::uint32_t index = 0u; index < kGroundCount; ++index) {
        const std::uint32_t ground = kGrounds + index * kGroundSize;
        if (!ground_top(ground, &left, &right, &top) || right - left < 2 * kFromItsEnds) continue;
        const int at = std::clamp(middle_x, left + kFromItsEnds, right - kFromItsEnds);
        const int cost = std::abs(at - middle_x) + std::abs(top - middle_y);
        if (cost >= best || !in_view(at, top)) continue;
        best = cost;
        *x = at;
        *y = top;
        g_ground_chosen[who] = ground;
    }
    return best != 1 << 30;
}

// Where a soldier comes back: on the ground it was last on, if that is what it stood on, or on the map, or on any ground the view has. The final battle
// has only its platforms in view for most of it, and a death there found no floor of the map and started the part again (the player's bug mark).
bool place_for(int who, int* x, int* y) {
    g_ground_chosen[who] = 0u;
    if (msa::is_under_water()) {
        // Nobody stands there: where it was, or beside the other one.
        for (const int one : {who, 1 - who}) {
            const std::uint32_t soldier = one == 0 ? kPlayer : msa::second_soldier();
            if (soldier == 0u) continue;
            const std::uint32_t body = msa::read32(soldier + kActorBody);
            int at_x = s16(body + kBodyX);
            const int at_y = s16(body + kBodyY);
            if (one != who) {
                constexpr int kBeside = 28;
                for (const int side : {kBeside, -kBeside}) {
                    if (!in_view(at_x + side, at_y) || msa::map_solid(at_x + side, at_y) || msa::map_solid(at_x + side / 2, at_y)) continue;
                    at_x += side;
                    break;
                }
            }
            if (!in_view(at_x, at_y) || msa::map_solid(at_x, at_y)) continue;
            *x = at_x;
            *y = at_y;
            g_floors[who].parent = kOnTheMap;
            return true;
        }
        return false;
    }
    if (g_stood[who].last && place_on_a_ground(who, x, y)) {
        std::fprintf(stderr, "[msa] arcade: back on the ground it stood on, %d,%d\n", *x, *y);
        return true;
    }
    if (place_on_the_map(who, x, y)) return true;
    if (!place_on_a_ground(who, x, y)) return false;
    std::fprintf(stderr, "[msa] arcade: no floor of the map, on a ground at %d,%d\n", *x, *y);
    return true;
}

// Always on a floor of the map. With none there, it is put on the map and nowhere else.
bool place_on_the_map(int who, int* x, int* y) {
    if (!place_for_unchecked(who, x, y)) return false;
    const int chosen_x = *x, chosen_y = *y;
    if (!on_a_floor(x, y)) {
        std::fprintf(stderr, "[msa] arcade: no floor under %d,%d to come back on\n", chosen_x, chosen_y);
        return false;
    }
    if (*x != chosen_x || *y != chosen_y) {
        g_floors[who].parent = kOnTheMap;
        std::fprintf(stderr, "[msa] arcade: %d,%d had no floor, back on %d,%d\n", chosen_x, chosen_y, *x, *y);
    }
    return true;
}

// Where it last stood, or else where the other one did, which is a place that can be reached, if the view has it. If not, as above.
bool place_for_unchecked(int who, int* x, int* y) {
    const std::uint32_t regions = msa::read32(kFirstRegions);
    for (const int one : {who, 1 - who}) {
        const Floor& floor = g_floors[one];
        if (floor.regions != regions || !in_view(floor.x >> 16, floor.y >> 16)) continue;
        // Not on its own one if that is too far from the other one, whom the view is going to, or it would be left out as soon as it lands.
        if (one == who && msa::soldier_playing(1 - who) != 0u && std::abs((floor.y >> 16) - msa::soldier_ground(1 - who)) > msa::kRowsInOneView) continue;
        *x = floor.x >> 16;
        *y = floor.y >> 16;
        g_floors[who].parent = floor.parent;
        // Not on top of the other one, and ahead of where it looks: behind it may be the way out it has just come in by, and touching that would send them both back.
        if (one != who) {
            const std::uint32_t other = who == 0 ? msa::second_soldier() : kPlayer;
            const int ahead = other != 0u && (msa::read8(other + kActorFlip) & 1u) != 0u ? -kBesideTheOther : kBesideTheOther;
            for (const int beside : {*x + ahead, *x - ahead}) {
                int top = 0;
                // The other one on a slope has its feet under the top of the next column, which would not stop it.
                if (!in_view(beside, *y) || msa::map_flags_at(beside, *y - 1) == 0u || !msa::floor_top(beside, *y, &top)) continue;
                *x = beside;
                *y = top;
                break;
            }
        }
        return true;
    }
    return place_to_come_back(g_floors[who], x, y);
}

// Where a soldier's death leaves what it leaves: where it lies, on a floor that the view has, or else as for coming back. So after a pit, on the last floor it stood on.
bool place_of_death(std::uint32_t soldier, int who, int* x, int* y) {
    const std::uint32_t body = msa::read32(soldier + kActorBody);
    const std::uint32_t parent = msa::read32(body + kBodyParent);
    if ((msa::read8(soldier + kActorFlip) & kOnGround) != 0u && (parent == kOnTheMap || parent == kOnTheOtherMap)) {
        const int body_x = s16(body + kBodyX), body_y = s16(body + kBodyY);
        if (body_y >= pit_height(body_x) && in_view(body_x, body_y, 0)) {
            *x = body_x;
            *y = body_y;
            return true;
        }
    }
    return place_for(who, x, y);
}

// On a ground its own place is from that ground's.
void put_soldier(std::uint32_t soldier, int x, int y, std::uint32_t parent) {
    const std::uint32_t body = msa::read32(soldier + kActorBody);
    const std::uint32_t fixed_x = static_cast<std::uint32_t>(x) << 16, fixed_y = static_cast<std::uint32_t>(y) << 16;
    const bool on_ground = is_ground(parent);
    msa::write32(body + kBodyParent, parent);
    msa::write32(body + kBodyLocalX, fixed_x - (on_ground ? msa::read32(parent + kBodyFixedX) : 0u));
    msa::write32(body + kBodyFixedX, fixed_x);
    msa::write32(body + kBodyLastX, fixed_x);
    msa::write32(body + kBodyLocalY, fixed_y - (on_ground ? msa::read32(parent + kBodyFixedY) : 0u));
    msa::write32(body + kBodyFixedY, fixed_y);
    msa::write32(body + kBodyLastY, fixed_y);
    msa::write32(body + kBodySpeedX, 0u);
    msa::write32(body + kBodySpeedY, 0u);
}

// A call to the game's code that comes back here, as a guest BL would, with a return address that is nowhere in the game.
constexpr std::uint32_t kReturnsHere = 0xF0000001u;

void guest_call(ArmCpuState* cpu, std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u) {
    cpu->R[0] = r0;
    cpu->R[1] = r1;
    cpu->R[14] = kReturnsHere;
    cpu->R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
}

// The same from the middle of anything, leaving the registers as they were. It gives what the call returned.
std::uint32_t call_keeping(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[2] = r2;
    guest_call(&g_cpu, target, r0, r1);
    const std::uint32_t result = g_cpu.R[0];
    g_cpu = saved;
    return result;
}

// In place of a state, as its caller expects: it takes the call off the stack of calls when it returns. A soldier's own state, so "the player" is that soldier for the game's code, the second one's too (two_players.cpp).
bool stand_up(ArmCpuState* cpu, std::uint32_t soldier) {
    const int who = soldier == kPlayer ? 0 : 1;
    const std::uint32_t back = cpu->R[14];
    const std::uint32_t data = msa::read32(soldier + kActorData);
    g_entering[who] = false;
    // The game's blink after a hit, for longer.
    write16(data + kDataBlink, g_short_blink[who] ? kBlinkAfterStart : kBlinkSteps);
    g_short_blink[who] = false;
    write8(data + kDataBlinkOn, kBlinking);
    // One that comes down to the other one has not died, and keeps what it has.
    if (!g_keeps_what_it_has[who]) {
        write8(data + kDataBombType, kNormalBomb);
        write8(data + kDataBombs, kBombsAfterDying);
        msa::fat_anew(who);
    }
    g_keeps_what_it_has[who] = false;
    g_sign_until[who] = msa::read16(kStep) + kStepsOfP1;
    // Who died out of the view stopped counting for the camera (0x08016E32) until the game's way in, which it does not go through here.
    if (msa::read8(data + kDataCameraX) == 0u && msa::read8(data + kDataCameraY) == 0u) {
        write8(data + kDataCameraX, 0xFFu);
        write8(data + kDataCameraY, 0xFFu);
    }
    guest_call(cpu, kSetForm, soldier, 1u);
    guest_call(cpu, kSetGun, soldier);
    guest_call(cpu, kSetGunPicture, soldier);
    guest_call(cpu, kLoadGun, soldier);
    // Coming back in the air beside one on its parachute, with one of its own, by the game's way in for that, which counts for the camera up and down only when it opens.
    const std::uint32_t goes_on = g_by_parachute[who] ? kOnAParachute : kStanding;
    if (g_by_parachute[who]) write8(data + kDataCameraY, 0u);
    g_by_parachute[who] = false;
    cpu->R[0] = soldier;
    cpu->R[14] = back;
    cpu->R[15] = goes_on;
    runtime_dispatch(goes_on);
    return true;
}

// What 0x080137EC does for the start of a level that is needed in the middle of one, less the way in, which would walk the soldier in from somewhere else.
void soldier_anew(std::uint32_t soldier, std::uint32_t data) {
    write8(soldier + kActorFlags, (msa::read8(soldier + kActorFlags) & ~kFlagDead) | kFlagSafe);
    write8(soldier + kActorFlip, msa::read8(soldier + kActorFlip) | 0x40u);
    write16(soldier + kActorDepth, 0x8834u);
    write16(soldier + kActorDepth2, 0x8834u);
    msa::write32(soldier + 0xACu, 0u);
    msa::write32(soldier + 0xC0u, 0u);
    write8(soldier + kActorHit, 0u);
    msa::write32(data + 0x10u, 0x08015875u);
    write8(data + 0x02u, 0u);
    write8(data + 0x03u, 0u);
    write16(data + 0x1Au, 0u);
    for (const std::uint32_t field : {0x40u, 0x41u, 0x47u, 0x48u, 0x49u, 0x4Bu, 0x4Cu, 0x4Eu, 0x4Fu}) write8(data + field, 0u);
    write8(data + 0x4Du, 1u);
    for (const std::uint32_t field : {0x50u, 0x52u, 0x54u}) write16(data + field, 0u);
}

bool gun_there(std::uint32_t item, int* x, int* y) {
    if (item <= msa::kGunTaken) return false;
    const std::uint32_t state = msa::read32(item + kActorState);
    if (state != kItemStarts && state != kItemLies) return false;
    if (msa::read16(msa::read32(item + kActorData) + (state == kItemLies ? kItemKind : 0u)) != kGunKind) return false;
    const std::uint32_t body = msa::read32(item + kActorBody);
    *x = s16(body + kBodyX);
    *y = s16(body + kBodyY);
    return true;
}

// As a prisoner leaves one, falling from a little over the floor: all the rest is the game's own item.
std::uint32_t drop_gun(int x, int y) {
    const std::uint32_t item = call_keeping(kNewActor, kItemsParent, kItemStarts, 0x10u);
    if (item == kNoActor) return 0u;
    const std::uint32_t data = msa::read32(item + kActorData);
    write16(data + 0u, kGunKind);
    write16(data + 2u, kGunSteps);
    write16(data + 4u, 0u);
    write16(data + 6u, 0u);
    write16(data + 8u, 0u);
    write16(data + 0xCu, 0xFFFFu);
    const std::uint32_t body = msa::read32(item + kActorBody);
    msa::write32(body + kBodyLocalX, (static_cast<std::uint32_t>(x) << 16) - msa::read32(kInTheAir + kBodyFixedX));
    msa::write32(body + kBodyLocalY, (static_cast<std::uint32_t>(y + kGunDropsFrom) << 16) - msa::read32(kInTheAir + kBodyFixedY));
    msa::write32(body + kBodySpeedX, 0u);
    msa::write32(body + kBodySpeedY, 0u);
    msa::write32(body + kBodyParent, kInTheAir);
    call_keeping(kBodyPlaced, body);
    std::fprintf(stderr, "[msa] arcade: a gun at %d,%d, actor %08X\n", x, y, item);
    return item;
}

bool first_out() {
    return msa::read32(kKeptFirstOut) != 0u;
}

// Not in the game, as the game has a player before it starts: its state is only a return, so it does not draw, move, or count for the camera or for hits.
void hide_first() {
    const std::uint32_t data = player_data();
    write8(data + kDataVisible, msa::read8(data + kDataVisible) | kWaiting);
    write8(kPlayer + kActorFlags, msa::read8(kPlayer + kActorFlags) | kFlagDead | kFlagSafe);
    msa::write32(kPlayer + kActorState, kDoesNothing);
}

// Out of lives with the second one playing: the game goes on, and what it left stays there for the time of its countdown.
void first_goes_out() {
    int x = 0, y = 0;
    const bool can = g_continues_left != 0;
    const bool on_foot = (msa::read16(kLevelFlags) & 0x48u) == 0u;
    const std::uint32_t gun = can && on_foot && place_of_death(kPlayer, 0, &x, &y) ? drop_gun(x, y) : 0u;
    hide_first();
    g_ghost_steps = 0;
    msa::write32(kKeptFirstOut, 1u);
    msa::write32(kKeptFirstCount, can ? static_cast<std::uint32_t>(kStepsOfCountdown) : 0u);
    msa::write32(kKeptFirstGun, gun);
    msa::write32(kKeptFirstLanding, 0u);
    std::fprintf(stderr, "[msa] arcade: the first one is out, continues %d\n", g_continues_left);
    if (!can) first_expires();
}

// Its Start: through where a death ends, in the state's own step, which death_over takes.
void first_comes_back(bool with_gun) {
    msa::write32(kKeptFirstOut, 0u);
    g_spare = g_lives - 1;
    g_comes_on_gun = with_gun;
    g_short_blink[0] = true;
    g_revive_now = true;
    msa::write32(kPlayer + kActorState, kDyingOnGroundState);
    msa::write32(player_data() + kDataTimer, 1u);
    std::fprintf(stderr, "[msa] arcade: the first one's Start, %s\n", with_gun ? "on the gun" : "no gun");
}

// Its Start, paid for: who it comes back as is chosen first, if it is to be.
void first_starts(bool with_gun) {
    if (!msa::pick_starts(0, with_gun ? msa::kPickOnTheGun : msa::kPickNoGun)) first_comes_back(with_gun);
}

// The player drops from the sky, in the state of the dying player on the ground, which this file replaces, or stands up at once if there is no sheet for it. By Start, while the countdown lasted, on
// the gun it left if it is still there. If someone took it, it has none. If it went with the view, or it could leave none, a new one lands with it, as if it had stayed.
bool revive(ArmCpuState* cpu) {
    int x = 0, y = 0;
    const std::uint32_t data = player_data();
    const std::uint32_t flags = msa::read16(kLevelFlags);
    g_falls[0] = Fall{};
    const bool on_foot = (flags & 0x48u) == 0u;
    msa::gun_step(kKeptFirstGun);
    const std::uint32_t left = msa::read32(kKeptFirstGun);
    const bool on_the_gun = on_foot && g_comes_on_gun && gun_there(left, &x, &y) && in_view(x, y, 0);
    g_ground_chosen[0] = 0u;
    bool placed = on_the_gun || (on_foot && place_for(0, &x, &y));
    if (on_the_gun) g_floors[0].parent = kOnTheMap;
    // With no floor in view and the second one playing, the part must not start again: where that one is.
    const std::uint32_t second = msa::second_soldier();
    if (!placed && on_foot && second != 0u) {
        const std::uint32_t body = msa::read32(second + kActorBody);
        x = s16(body + kBodyX);
        y = s16(body + kBodyY);
        g_floors[0].parent = kOnTheMap;
        g_by_parachute[0] = msa::soldier_parachuting(second);
        // That one may be in the air, as jumping over a pit: only on a floor under it, unless both fall with parachutes.
        placed = g_by_parachute[0] || on_a_floor(&x, &y);
        if (!placed) {
            x = s16(body + kBodyX);
            y = s16(body + kBodyY);
            placed = true;
            g_by_parachute[0] = true;
            std::fprintf(stderr, "[msa] arcade: no floor in view, from the sky over the second one\n");
        }
    }
    if (placed && g_comes_on_gun && !on_the_gun && left != msa::kGunTaken) msa::write32(kKeptFirstLanding, drop_gun(x, y));
    g_comes_on_gun = false;

    write16(kPlayer + kActorLife, msa::read16(data + 0x0Eu));
    write8(data + kDataEnded, 0u);
    if (!placed) {
        // Nowhere to stand, as under water or in a vehicle the part is made for: the part again, as its ways out do.
        const std::uint32_t manager = msa::read32(kManagerData);
        msa::write32(kNextLevelWord, (msa::read32(kNextLevelWord) & 0xFFFFu) | static_cast<std::uint32_t>(msa::read8(manager + 6u)) << 16 | static_cast<std::uint32_t>(msa::read8(manager + 7u)) << 24);
        msa::write32(kNextEntryWord, msa::read32(kNextEntryWord) & 0x00FFFFFFu);
        write8(kPlayer + kActorFlags, (msa::read8(kPlayer + kActorFlags) & ~kFlagDead) | kFlagSafe);
        msa::write32(kPlayer + kActorState, kDoesNothing);
        g_level_asked = true;
        std::fprintf(stderr, "[msa] arcade: nowhere to stand, the part again; %d left\n", g_spare);
        msa::guest_return(cpu);
        return true;
    }

    put_soldier(kPlayer, x, y, g_ground_chosen[0] != 0u ? g_ground_chosen[0] : g_floors[0].parent);
    write16(kPlayer + 0x44u, 0u);
    soldier_anew(kPlayer, data);
    write8(kPlayer + kActorPlayers, msa::read8(kPlayer + kActorPlayers) | (1u << msa::read8(data + kDataIndex)));
    std::fprintf(stderr, "[msa] arcade: back at %d,%d; %d left, continues %d\n", x, y, g_spare, g_continues_left);
    if (player_art().sky[0].empty()) return stand_up(cpu, kPlayer);
    g_entering[0] = true;
    g_enter_steps[0] = 0;
    msa::write32(kPlayer + kActorState, kDyingOnGroundState);
    msa::guest_return(cpu);
    return true;
}

void open_continue() {
    g_continue_on = true;
    g_continue_frames = 0;
    std::fprintf(stderr, "[msa] arcade: continue? %d left\n", g_continues_left);
}

// A death that ends as the part goes dark for another one, as after Go to in the test menu, or with the other player on its way out: nothing to come back to
// here, and no time for a continue, so it comes in with the next part, at the cost of a life if there is one. It used to drop from the sky in the old part,
// and since the new one took it in the middle of that, it went on being drawn with the drop's first pictures, stretched (the player's bug mark of 2026-12-23).
bool comes_with_the_next_part(ArmCpuState* cpu) {
    if (g_spare > 0) --g_spare;
    const std::uint32_t data = player_data();
    write16(kPlayer + kActorLife, msa::read16(data + 0x0Eu));
    write8(data + kDataEnded, 0u);
    g_falls[0] = Fall{};
    g_comes_on_gun = false;
    write8(kPlayer + kActorFlags, (msa::read8(kPlayer + kActorFlags) & ~kFlagDead) | kFlagSafe);
    msa::write32(kPlayer + kActorState, kDoesNothing);
    std::fprintf(stderr, "[msa] arcade: dead as the part ends, in with the next one; %d left\n", g_spare);
    msa::guest_return(cpu);
    return true;
}

// The moment the game would end the mission.
bool death_over(ArmCpuState* cpu) {
    if (g_game_over) return false;
    if (g_revive_now) {
        g_revive_now = false;
        return revive(cpu);
    }
    // Out, and it fell in a pit on its way into a new part, where nobody sees it.
    if (first_out()) {
        hide_first();
        msa::guest_return(cpu);
        return true;
    }
    const std::uint32_t manager = msa::read32(kLevelManager + kActorState);
    if ((manager == kPartLeaves[0] || manager == kPartLeaves[1]) && (g_spare > 0 || !msa::second_plays())) return comes_with_the_next_part(cpu);
    if (g_spare > 0) {
        --g_spare;
        return revive(cpu);
    }
    // With the second one choosing who to come as, it is in already, and there is nobody else to play until it comes. With both dying of their last life, the
    // whole screen's continue comes as the last one falls, so that either of them can take it, and both choose.
    if (msa::second_plays() || msa::pick_on(1) || msa::second_dies_for_good()) {
        first_goes_out();
        msa::picks_hold(msa::pick_on(1));
        msa::guest_return(cpu);
        return true;
    }
    if (g_continues_left != 0) {
        // Whatever became of the last one it left, one lands with it this time.
        msa::write32(kKeptFirstGun, 0u);
        open_continue();
        msa::guest_return(cpu);
        return true;
    }
    g_game_over = true;
    return false;
}

// Whether a soldier's death is still being shown past the game's time for it, which then waits on its last step.
bool still_dying(int who, std::uint32_t soldier) {
    Fall& fall = g_falls[who];
    if (!g_on || !fall.on || fall.over || msa::read32(msa::read32(soldier + kActorData) + kDataTimer) != 1u) return false;
    const std::uint32_t manager = msa::read32(kLevelManager + kActorState);
    return manager != kPartLeaves[0] && manager != kPartLeaves[1] && ++fall.held < kMostHeldSteps;
}

bool dying_on_ground(std::uint32_t, ArmCpuState* cpu) {
    if (cpu->R[0] != kPlayer) {
        if (!g_entering[1] && cpu->R[0] == msa::second_soldier() && still_dying(1, cpu->R[0])) {
            msa::guest_return(cpu);
            return true;
        }
        // The second one's drop from the sky. Its death is as the game has it: two_players.cpp looks at its end.
        if (!g_entering[1] || cpu->R[0] != msa::second_soldier()) return false;
        if (++g_enter_steps[1] >= kStepsOfTheDrop) return stand_up(cpu, cpu->R[0]);
        msa::guest_return(cpu);
        return true;
    }
    if (g_entering[0]) {
        if (++g_enter_steps[0] >= kStepsOfTheDrop) return stand_up(cpu, kPlayer);
        msa::guest_return(cpu);
        return true;
    }
    if (g_revive_now) return death_over(cpu);
    if (still_dying(0, kPlayer)) {
        msa::guest_return(cpu);
        return true;
    }
    if (!g_on || msa::read32(msa::read32(cpu->R[0] + kActorData) + kDataTimer) != 1u) return false;
    return death_over(cpu);
}

bool dying_out_of_view(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    if (cpu->R[0] != kPlayer) {
        // The second one's mark, and not its actor taken away, which would leave nobody to tell that this cost it a life: two_players.cpp looks at the mark, and takes it away.
        if (cpu->R[0] != msa::second_soldier()) return false;
        write8(msa::read32(cpu->R[0] + kActorData) + kDataEnded, 0xFFu);
        msa::guest_return(cpu);
        return true;
    }
    return death_over(cpu);
}

void show_lives();

// While the continue counts down, the logic stops, as in the game's pause, with the picture dimmed.
bool pause_step(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    show_lives();  // This is once a frame and only in a level: other screens can have other tiles where the HUD's are.
    std::uint32_t pressed = msa::read16(kButtonsPressed);
    // A Start that the second one is holding is its own, which pauses (g_host_two_players).
    const bool start = (pressed & kButtonStart) != 0 && !msa::second_holds_start();
    if (!g_continue_on) {
        // Out, the first one's Start is its continue and not the pause, while it has one. It is not taken from the game's own pause, as it is what closes it, or at the mission's end.
        // Left out of the view, it brings it down to the other one, and the same goes.
        const bool waits = msa::game_waits(), unpaused = msa::read8(kPaused) == 0u;
        if (msa::pick_on(0)) {
            if (unpaused) {
                msa::pick_buttons(0, start ? pressed : pressed & ~static_cast<std::uint32_t>(kButtonStart));
                if (start) write16(kButtonsPressed, pressed & ~static_cast<std::uint32_t>(kButtonStart));
            }
        } else if (unpaused && first_out() && !waits && (pressed & kButtonJump) != 0u && msa::read32(kKeptFirstCount) != 0u) {
            msa::write32(kKeptFirstCount, msa::countdown_skips(msa::read32(kKeptFirstCount)));
        } else if (start && unpaused && (msa::read32(kLevelManager + kActorState) == kManagerPlays || (waits && first_out()))) {
            bool taken = false;
            const bool gone = msa::read32(kKeptFirstGone) != 0u;
            if (first_out() && waits) {
                // As a boss dies or between parts: PLEASE WAIT, and it comes in with the next part, or when the game plays again. Out of the game, it comes anew, free.
                if (msa::read32(kKeptFirstWaits) == 0u && (gone || msa::take_continue())) {
                    msa::write32(kKeptFirstWaits, 1u);
                    msa::write32(kKeptFirstGone, 0u);
                }
                taken = true;
            } else if (first_out() && gone) {
                msa::write32(kKeptFirstGone, 0u);
                first_starts(false);
                taken = true;
            } else if (first_out()) {
                taken = msa::take_continue();
                if (taken) first_starts(msa::read32(kKeptFirstCount) != 0u || msa::pick_still());
            } else if (!waits) {
                taken = msa::first_asks_to_come_down();
            }
            if (taken) write16(kButtonsPressed, pressed & ~static_cast<std::uint32_t>(kButtonStart));
        }
        if (!msa::pick_still()) return false;
        // Nobody plays until someone has chosen: it all stands still, as under the continue's numbers.
        cpu->R[0] = 0u;
        msa::guest_return(cpu);
        return true;
    }
    if (start) {
        msa::take_continue();
        msa::stop_sound(kContinueSound);
        g_continue_on = false;
        g_screen_count = 0;
        if (msa::pick_starts(0, msa::kPickOnTheGun)) {
            msa::picks_hold(true);
        } else if (first_out()) {
            first_comes_back(true);
        } else {
            g_spare = g_lives - 1;
            g_revive_now = true;
            g_comes_on_gun = true;
            g_short_blink[0] = true;
        }
    } else if ((pressed & kButtonJump) != 0u && g_continue_frames < 10 * kFramesForANumber) {
        msa::continue_skips();
    } else if (g_continue_frames >= 10 * kFramesForANumber) {
        g_continue_on = false;
        g_game_over = true;
        g_screen_count = 0;
        // Out, its state is not the one that ends the mission.
        if (first_out()) write8(player_data() + kDataEnded, 0xFFu);
        std::fprintf(stderr, "[msa] arcade: no continue\n");
        return false;
    }
    // Also on the frame of the button: the game's pause would take it as its own.
    cpu->R[0] = 0u;
    msa::guest_return(cpu);
    return true;
}

bool both_can_leave(std::uint32_t, ArmCpuState* cpu) {
    if (!g_level_asked) return false;
    cpu->R[0] = 1u;
    msa::guest_return(cpu);
    return true;
}

void level_loading(std::uint32_t) {
    msa::picks_end();
    g_level_asked = g_entering[0] = g_entering[1] = g_caught_inside[0] = g_caught_inside[1] = g_by_parachute[0] = g_by_parachute[1] = false;
    g_ghost_steps = 0;
    if (!g_game_over) return;
    // After Mission Failed, the game's own continue: a new game, with its credits.
    g_credits_anew = true;
    new_mission();
    everyone_back();
}

// Each step while the first one is out. A new part has started it again, by the game's own way in, and it goes out as soon as it stands, so that the second one comes in beside it. It is not drawn meanwhile.
void first_out_step(std::uint32_t) {
    msa::gun_step(kKeptFirstGun);
    msa::gun_step(kKeptFirstLanding);
    if (!first_out()) {
        // A new part took it before its death was over: the life that cost, and its life bar, which the game does not give back.
        const std::uint32_t starts = msa::read32(kPlayer + kActorState);
        if (g_on && (starts == kPlayerStarts || starts == kPlayerWaits) && msa::read16(kPlayer + kActorLife) == 0u) {
            write16(kPlayer + kActorLife, msa::read16(player_data() + 0x0Eu));
            g_falls[0] = Fall{};
            if (g_spare > 0) --g_spare;
            std::fprintf(stderr, "[msa] arcade: the next part took it as it died; %d left\n", g_spare);
        }
        return;
    }
    if (msa::read32(kKeptFirstWaits) != 0u) {
        const std::uint32_t now = msa::read32(kPlayer + kActorState);
        // A part's way in: it comes in with it, as at any start.
        if (now == kPlayerStarts || now == kPlayerWaits) {
            msa::write32(kKeptFirstWaits, 0u);
            msa::write32(kKeptFirstOut, 0u);
            g_spare = g_lives - 1;
            std::fprintf(stderr, "[msa] arcade: the first one comes in with the part\n");
            return;
        }
        if (!msa::game_waits() && msa::read32(kLevelManager + kActorState) == kManagerPlays) {
            msa::write32(kKeptFirstWaits, 0u);
            first_comes_back(false);
            return;
        }
    }
    // Its countdown stands still while it chooses, as it says whether its gun is there for it.
    const std::uint32_t count = msa::pick_on(0) ? 0u : msa::read32(kKeptFirstCount);
    if (count > 0u) msa::write32(kKeptFirstCount, count - 1u);
    if (count == 1u && msa::read32(kKeptFirstWaits) == 0u) first_expires();
    // With nobody to go on with, as when these are turned off in the options.
    if (!g_on || !msa::feature_on("two_players")) {
        first_comes_back(false);
        return;
    }
    const std::uint32_t state = msa::read32(kPlayer + kActorState);
    if (state == kDoesNothing) return;
    // Only the first one can play a part made for a vehicle (0x080138A8), so there it comes back.
    if ((msa::read16(kLevelFlags) & 0x48u) != 0u) {
        msa::write32(kKeptFirstOut, 0u);
        g_spare = g_lives - 1;
        return;
    }
    if (state == kPlayerStarts || state == kPlayerWaits) return;
    write8(kPlayer + kActorFlags, msa::read8(kPlayer + kActorFlags) | kFlagSafe);
    if ((msa::read8(kPlayer + kActorFlip) & kOnGround) != 0u || ++g_ghost_steps > kStepsAsAGhost) hide_first();
}

// What items touch: nothing, while it is out or still in the air on its way back, when its box is not there yet. So it takes the gun on standing.
void first_box_kept(std::uint32_t) {
    if (first_out() || g_entering[0]) write16(kFirstBox, kNoBox);
}

// On foot the bar is empty, as the arcade's. Riding, it has the vehicle's life, and the game draws it orange.
void life_bar_value(std::uint32_t) {
    if (!g_on || g_cpu.R[14] != kAfterLifeBarValue || msa::read16(kVehicle) != 0u) return;
    g_cpu.R[0] = msa::hit_to_spare(0) ? 50u : 0u;  // Full while a hit does not kill.
    g_cpu.R[1] = 50u;
}

std::uint32_t letter_row(const char* row) {
    std::uint32_t word = 0u;
    for (std::uint32_t x = 0u; x < 8u; ++x) {
        const char c = row[x];
        const std::uint32_t value = c >= 'A' ? static_cast<std::uint32_t>(c - 'A') + 10u : c >= '0' && c <= '9' ? static_cast<std::uint32_t>(c - '0') : 0u;
        word |= value << (x * 4u);
    }
    return word;
}

void write_letter(std::uint32_t tile, const char* const* rows) {
    const std::uint32_t at = kHudTiles + tile * kTileWords * 4u;
    msa::write32(at, kPanelEdge);
    for (std::uint32_t row = 0u; row + 1u < kTileWords; ++row) msa::write32(at + (row + 1u) * 4u, letter_row(rows[row]));
}

void write_digit(std::uint32_t tile, int digit) {
    const std::uint32_t at = kHudTiles + tile * kTileWords * 4u;
    msa::write32(at, kPanelEdge);
    for (std::uint32_t row = 0u; row + 1u < kTileWords; ++row)
        msa::write32(at + (row + 1u) * 4u, msa::read32(kHudDigits + static_cast<std::uint32_t>(digit) * kTileWords * 4u + row * 4u));
}

// 1UP=n in place of the word LIFE, as the arcade counts them: those left after this one. All by the HUD's own layer, so it goes and fades with the panel.
void show_lives() {
    const std::uint32_t first = kHudMap + kLifeColumn * 2u;
    const std::uint32_t there = msa::read16(first);
    if (there != (kPanelPalette | kLifeTile) && there != (kPanelPalette | kFreeTile)) return;
    write_digit(kFreeTile, 1);
    write_letter(kFreeTile + 1u, kLetterU);
    write_letter(kFreeTile + 2u, kLetterP);
    write_letter(kFreeTile + 3u, kLetterEquals);
    write_digit(kFreeTile + 4u, std::clamp(g_spare, 0, 9));
    if (there == (kPanelPalette | kFreeTile)) return;
    for (std::uint32_t column = 0u; column < 5u; ++column) write16(first + column * 2u, kPanelPalette | (kFreeTile + column));
    write8(kHudMapChanged, 0xFFu);
}

template <typename List>
bool in_list(const List& list, std::uint32_t value) {
    return std::find(std::begin(list), std::end(list), value) != std::end(list);
}

void add_sign(const Cels& set, int step, int x, int bottom, std::uint32_t actor) {
    if (set.empty() || g_built_count >= kMostShown) return;
    const Cel& cel = set[static_cast<std::size_t>(step / kStepsForASignFrame) % set.size()];
    g_built[g_built_count++] = {&cel, x + cel.left, bottom + cel.top, kKeyWorld, actor};
}

// Only for what is shot at a soldier on the ground. One who dies in the air lands in the same state, with the game's own frames.
bool soldier_falling(int who, std::uint32_t soldier) {
    if (!g_on || (msa::read8(soldier + kActorFlags) & kFlagDead) == 0u) return false;
    if (msa::swims(soldier)) return false;  // Nor one under water, by scuba.cpp.
    if (msa::drawn_fat(soldier)) return false;  // A fat one has a single death, which fat.cpp shows.
    const std::uint32_t state = msa::read32(soldier + kActorState);
    if (state == kDyingInAirState) g_falls[who].in_air = true;
    if (art_of(soldier).more) return state == kDyingOnGroundState || state == kDyingInAirState;
    return state == kDyingOnGroundState && !g_falls[who].by_knife && !g_falls[who].in_air && !art_of(soldier).shot[0].empty();
}

// Whether a soldier is dropping from the sky. Only in the state for it: a change of part, or a state loaded, takes it out of that in the middle.
bool entering(int who, std::uint32_t soldier) {
    if (g_entering[who] && msa::read32(soldier + kActorState) != kDyingOnGroundState) g_entering[who] = false;
    return g_entering[who];
}

// The game's own frames of a soldier give way to the sheet's, and a first one that is out, on its way in to a new part, is not seen.
bool drawing(std::uint32_t, ArmCpuState* cpu) {
    if (cpu->R[14] != kAfterActorDrawn && cpu->R[14] != kAfterActorDrawnFromSet) return false;
    if (cpu->R[8] == kPlayer) {
        if (!entering(0, kPlayer) && !soldier_falling(0, kPlayer) && !first_out()) return false;
    } else if (cpu->R[8] != msa::second_soldier() || (!entering(1, cpu->R[8]) && !soldier_falling(1, cpu->R[8]))) {
        return false;
    }
    cpu->R[0] = 0u;  // No tiles of a frame to load.
    msa::guest_return(cpu);
    return true;
}

// A pixel along the floor from what the body has as its place, if the map lets the soldier go there.
bool step_along(int way, int x, int y, int* along, int* floor_of_it) {
    const int next = x + *along + way, from = y + *floor_of_it;
    if (msa::map_flags_at(next, from + kFeetCanClimb) != 0u) return false;
    int floor = from + kFeetCanClimb;
    while (floor > from - kFeetCanDrop && msa::map_flags_at(next, floor - 1) == 0u) --floor;
    if (floor <= from - kFeetCanDrop) return false;
    *along += way;
    *floor_of_it = floor - y;
    return true;
}

void slide_back(Fall& fall, int pixels, int x, int y) {
    for (int i = 0; i < pixels && step_along(fall.look != 0 ? 1 : -1, x, y, &fall.x, &fall.y); ++i) {
    }
}

// In front of the sprites whose depth is less than the soldier's, as sprite_art.cpp.
void add_soldier_cel(std::uint32_t soldier, const Cel& cel, int x, int y) {
    if (g_built_count >= kMostShown) return;
    const std::uint32_t depth = msa::read16(soldier + kActorDepth2);
    const int count = msa::read8(kSpriteCount);
    int in_front = 0;
    for (int entry = 0; entry < count; ++entry) {
        if (msa::read16(kSpriteList + static_cast<std::uint32_t>(entry) * kSpriteListSize + kSpriteListDepth) > depth) ++in_front;
    }
    g_built[g_built_count++] = {&cel, x + cel.left, y + cel.top, (msa::read8(soldier + kActorPriority) & 3) * 256 + std::min(in_front, 127), soldier};
}

void add_plain_fall(Fall& fall, std::uint32_t soldier, int x, int y, int camera_x, int camera_y) {
    const Cels& cels = art_of(soldier).shot[fall.look];
    if (++fall.steps >= kStepsForADeathFrame && fall.frame + 1u < cels.size()) {
        fall.steps = 0;
        ++fall.frame;
        if (fall.frame < std::size(kDeathSlide)) slide_back(fall, kDeathSlide[fall.frame], x, y);
    }
    add_soldier_cel(soldier, cels[fall.frame], x + fall.x - camera_x, 160 - (y + fall.y - camera_y));
}

struct Way {
    const msa::deaths::Step* steps;
    int count, lands;
};

Way way_of(const Fall& fall, const PlayerArt& art) {
    using namespace msa::deaths;
    const auto way = [](const auto& steps, int lands) { return Way{steps, static_cast<int>(std::size(steps)), lands}; };
    if (&art == &g_art[0]) {
        if (fall.cause == Cause::Fire) return way(kWalterFireWay, kWalterFireLands);
        if (fall.cause == Cause::Shock) return way(kWalterShockWay, kWalterShockLands);
        if (fall.in_air || fall.tumbles || art.shot[0].empty()) return way(kWalterTumbleWay, kWalterTumbleLands);
        if (fall.cause == Cause::Common) return way(kWalterShotWay, kWalterShotLands);
        return way(kWalterKnifeWay, kWalterKnifeLands);
    }
    if (fall.cause == Cause::Fire) return way(kFireWay, kFireLands);
    if (fall.cause == Cause::Shock) return way(kShockWay, kShockLands);
    if (fall.in_air) return way(kTumbleWay, kTumbleLands);
    if (fall.cause == Cause::Knife) return way(kKnifeWay, kKnifeLands);
    if (fall.tumbles || art.shot[0].empty()) return way(kTumbleWay, kTumbleLands);
    return way(kShotWay, kShotLands);
}

const Cels& cels_of(const PlayerArt& art, msa::deaths::Set set, int look) {
    using msa::deaths::Set;
    switch (set) {
    case Set::Tumble: return art.tumble[look];
    case Set::Knife: return art.knife[look];
    case Set::Burn: return art.burn[look];
    case Set::Blaze: return art.blaze[look];
    case Set::Charred: return art.charred[look];
    case Set::Shock: return art.shock[look];
    default: return art.shot[look];
    }
}

// A step of a soldier's death. On the ground the flight is of the picture alone, and the soldier stays where they stood. In the air it is the game that
// moves them, and the way goes on from where it lands once they do.
void add_fall(Fall& fall, std::uint32_t soldier, int camera_x, int camera_y) {
    const std::uint32_t body = msa::read32(soldier + kActorBody);
    if (body < 0x02000000u || body >= 0x02040000u) return;
    const int x = s16(body + kBodyX), y = s16(body + kBodyY);
    const PlayerArt& art = art_of(soldier);
    if (!fall.on) {
        fall.tumbles = &art != &g_art[0] && ((msa::read16(kStep) * 0x9E37u >> 8) & 1u) != 0u;
        // For tests: 0 and 1 the two common ones, 2 the knife, 3 fire, 4 electric.
        if (const char* asked = std::getenv("MSA_DEATH")) {
            const int number = std::atoi(asked);
            fall.tumbles = number == 1;
            fall.cause = number < 2 ? Cause::Common : static_cast<Cause>(std::min(number - 1, 3));
        }
    }
    const Way way = way_of(fall, art);
    if (!fall.on) {
        fall.on = true;
        fall.look = msa::read8(soldier + kActorFlip) & 1u;
        for (int i = 0; i < way.count; ++i) fall.highest = std::max(fall.highest, static_cast<int>(way.steps[i].up));
        fall.left_end = camera_x - gba::g_ws_native_view_left + kSidesOfAFall;
        fall.right_end = camera_x - gba::g_ws_native_view_left + (msa::feature_on("view") ? 320 : 240) - kSidesOfAFall;
        fall.room = std::max(camera_y + 160 + gba::g_ws_native_view_top - y - kRowsOfAFall, 0);
    }
    if (!art.more) {
        fall.over = true;  // The game's time for it.
        add_plain_fall(fall, soldier, x, y, camera_x, camera_y);
        return;
    }
    const bool air = msa::read32(soldier + kActorState) == kDyingInAirState;
    if (fall.in_air) {
        if (!air && !fall.landed) {
            fall.landed = true;
            fall.step = way.lands;
        } else if (air && fall.step >= way.lands) {
            fall.step = fall.cause == Cause::Fire ? way.lands - kFireRound : way.lands - 1;
        }
    }
    const int step = fall.step++;
    int along = 0, floor = 0;
    const auto shows = [&](const Cels& cels, int frame, int up) {
        if (cels.empty()) return;
        const Cel& cel = cels[static_cast<std::size_t>(std::clamp(frame, 0, static_cast<int>(cels.size()) - 1))];
        add_soldier_cel(soldier, cel, x + along - camera_x, 160 - (y + floor + up - camera_y));
    };
    const int lying = step - way.count;
    fall.over = lying >= msa::deaths::kLiesFor;
    if (fall.over || (lying >= 0 && lying % 2 == 0)) return;
    const msa::deaths::Step& now = way.steps[std::min(step, way.count - 1)];
    const int ahead = !fall.in_air ? now.ahead : air ? 0 : now.ahead - way.steps[way.lands].ahead;
    const int up = fall.in_air ? (air ? 0 : now.up) : fall.highest > fall.room ? now.up * fall.room / fall.highest : now.up;
    // As far as the floor lets it, and the view: a wall or a ledge ends it there.
    const int side = (fall.look != 0) == (ahead < 0) ? 1 : -1;
    for (int i = std::abs(ahead); i > 0; --i) {
        const int next = x + along + side;
        if (side < 0 ? next < fall.left_end : next > fall.right_end) break;
        if (!step_along(side, x, y, &along, &floor)) break;
    }
    // The jet of blood and the smoke first, as the first one in stays in front. The jet goes with the enemies' blood, for the same option.
    if (fall.cause == Cause::Knife && !fall.in_air && !fall.tumbles && msa::new_deaths() && step < static_cast<int>(std::size(msa::deaths::kJetWay))) {
        shows(g_jet[fall.look], msa::deaths::kJetWay[step], up);
    }
    const int puff = step - (&art == &g_art[0] ? msa::deaths::kWalterSmokeStarts : msa::deaths::kSmokeStarts);
    const Cels& smoke = g_art[1].smoke[fall.look];
    if (fall.cause == Cause::Shock && puff >= 0 && puff < static_cast<int>(smoke.size()) && step < way.lands) shows(smoke, puff, up);
    shows(cels_of(art, now.set, fall.look), now.frame, up);
}

// As sprite_art.cpp: when the sprites of a step are done, and shown with them.
void sorted_to_oam_buffer(std::uint32_t) {
    g_built_count = 0;
    const int step = msa::read16(kStep);
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    const auto on_screen = [&](std::uint32_t actor, int* x, int* y) {
        const std::uint32_t body = msa::read32(actor + kActorBody);
        if (body < 0x02000000u || body >= 0x02040000u) return false;
        *x = s16(body + kBodyX) - camera_x;
        *y = 160 - (s16(body + kBodyY) - camera_y);
        return true;
    };
    int x = 0, y = 0;
    if (g_on && !in_list(kMissionOverStates, msa::read32(kLevelManager + kActorState))) {
        for (int number = 0; number < msa::actors_made(); ++number) {
            const std::uint32_t actor = msa::actor_at(number);
            if (actor == 0u) continue;
            const std::uint32_t state = msa::read32(actor + kActorState);
            const FreeVehicle* free_one = nullptr;
            for (const FreeVehicle& vehicle : kFreeVehicles) {
                if (vehicle.state == state) free_one = &vehicle;
            }
            const bool no_life = in_list(kNoLifeStates, state);
            if ((!free_one && !no_life) || !on_screen(actor, &x, &y)) continue;
            if (free_one) {
                const int ahead = (msa::read8(actor + kActorFlip) & 1u) != 0u ? -free_one->ahead : free_one->ahead;
                // The submarine's is over its hatch, open, and there is none where one gets in by a scene.
                if (msa::mariner_scene() || msa::mariner_rests(actor)) continue;
                const bool hatch = msa::is_mariner(actor);
                const bool copter = msa::is_copter(actor);
                add_sign(g_in, step, x + (hatch ? 0 : copter ? kCopterCabin : ahead), y - (hatch ? kOverAHatch : copter ? kOverACopter : free_one->height), actor);
            } else if (!msa::seat_throws_out(actor) || msa::read16(kVehicle) == (actor & 0xFFFFu) || msa::second_vehicle() == (actor & 0xFFFFu)) {
                // The helicopter and the plane go on falling a little after the seat has thrown them out.
                add_sign(g_out, step, x, y - kVehicleHeight - kOutHigher, actor);
            }
        }
        if (step < g_sign_until[0] && msa::read16(kVehicle) == 0u && on_screen(kPlayer, &x, &y)) add_sign(g_p1, step, x, y - kPlayerHeight, kPlayer);
        const std::uint32_t second = msa::second_soldier();
        if (second != 0u && step < g_sign_until[1] && msa::second_vehicle() == 0u && on_screen(second, &x, &y)) add_sign(g_p2, step, x, y - kPlayerHeight, second);
    }
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t soldier = who == 0 ? kPlayer : msa::second_soldier();
        // The second one's actor goes when its death is over, and what it died of with it.
        if (soldier == 0u) g_falls[who] = Fall{};
        else if (soldier_falling(who, soldier)) add_fall(g_falls[who], soldier, camera_x, camera_y);
        else g_falls[who].on = g_falls[who].over = false;
    }
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t soldier = who == 0 ? kPlayer : msa::second_soldier();
        if (soldier == 0u || !entering(who, soldier) || !on_screen(soldier, &x, &y)) continue;
        if (const msa::SheetCel* const diver = msa::scuba_drop(soldier, g_enter_steps[who])) {
            static Cel shown[2];
            const bool flipped = (msa::read8(soldier + kActorFlip) & 1u) != 0u;
            const msa::Picture picture = msa::sheet_picture(*diver, flipped);
            shown[who] = {picture.left, picture.top, picture.width, picture.height, {picture.pixels, picture.pixels + picture.width * picture.height}};
            add_soldier_cel(soldier, shown[who], x, y);
            continue;
        }
        const Cels& cels = art_of(soldier).sky[msa::read8(soldier + kActorFlip) & 1u];
        add_soldier_cel(soldier, cels[std::min(static_cast<std::size_t>(g_enter_steps[who]), cels.size() - 1u)], x, y);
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

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    const int mine = g_screen_count + g_shown_count;
    if (index >= mine) return g_next_painter ? g_next_painter(index - mine, y, span) : 0;
    const bool on_top = index < g_screen_count;
    const Shown& shown = on_top ? g_screen[index] : g_shown[index - g_screen_count];
    int dx = 0, dy = 0;  // In a frame between two steps, with who it is of: still, a sign shook against its vehicle as the camera moved.
    if (!on_top) msa::between_actor(shown.actor, &dx, &dy);
    const int line = y - shown.top - dy;
    if (line >= 0 && line < shown.cel->height && shown.cel->width > 0) {
        span->pixels = shown.cel->pixels.data() + static_cast<std::size_t>(line) * shown.cel->width;
        span->x = shown.left + dx;
        span->width = shown.cel->width;
        span->key = shown.key;
        span->levels = !on_top && g_faded ? g_levels : nullptr;
    }
    return 1;
}

// In the game a tank that blows up throws out whoever stayed in it, unhurt. Here staying in is a life, as the sign says.
void tank_blows(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t tank = g_cpu.R[0] & 0xFFFFu;
    if (msa::read16(kVehicle) == tank) g_caught_inside[0] = true;
    if (msa::second_soldier() != 0u && msa::second_vehicle() == tank) g_caught_inside[1] = true;
}

// Losing the plane is no death, but the submarine, made of it, is as the slugs.
void mariner_blows(std::uint32_t pc) {
    if (msa::is_mariner(g_cpu.R[0])) tank_blows(pc);
}

void caught_inside(int who, std::uint32_t soldier) {
    if (!g_caught_inside[who] || soldier == 0u || msa::read32(soldier + kActorState) != kThrownOut) return;
    g_caught_inside[who] = false;
    write16(soldier + kActorLife, 0u);
    msa::write32(soldier + kActorState, kDying);
}

// A number as wide as it is at this point of its second, around its middle.
void turn_number(const Cel& number, int width) {
    g_turning.width = width;
    g_turning.height = number.height;
    g_turning.left = number.left + (number.width - width) / 2;
    g_turning.top = number.top;
    g_turning.pixels.resize(static_cast<std::size_t>(width) * number.height);
    for (int row = 0; row < number.height; ++row) {
        for (int x = 0; x < width; ++x)
            g_turning.pixels[static_cast<std::size_t>(row) * width + x] = number.pixels[static_cast<std::size_t>(row) * number.width + x * number.width / width];
    }
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    remember_floor(0, kPlayer, msa::read16(kVehicle));
    remember_floor(1, msa::second_soldier(), msa::second_vehicle());
    caught_inside(0, kPlayer);
    caught_inside(1, msa::second_soldier());
    g_screen_count = 0;
    if (msa::read32(kSceneActorState) == kSceneFileSelect) g_credits_anew = true;
    if (!g_continue_on) return;
    // In the middle of the view, whatever part of it the original picture is in.
    const int middle_x = 160 - gba::g_ws_native_view_left, middle_y = 112 - gba::g_ws_native_view_top;
    const auto add = [&](const Cels& set, std::size_t index, int y) {
        if (index < set.size()) g_screen[g_screen_count++] = {&set[index], middle_x + set[index].left, y + set[index].top, 0, 0u};
    };
    add(g_title, 0u, middle_y);  // Its place from the middle comes with it.
    add(g_press, 0u, middle_y + kPressBelowMiddle);
    const int frames = g_continue_frames++;
    if (frames >= 10 * kFramesForANumber || g_digits.size() < 10u) return;
    const Cel& number = g_digits[static_cast<std::size_t>(9 - frames / kFramesForANumber)];
    const int into = frames % kFramesForANumber;
    if (into == 0) msa::play_sound(kContinueSound, true);
    const int turned = std::min({into + 1, kFramesForANumber - 1 - into, kFramesOfTheTurn});
    const int width = number.width * turned / kFramesOfTheTurn;
    if (width <= 0) return;
    turn_number(number, width);
    g_screen[g_screen_count++] = {&g_turning, middle_x + g_turning.left, middle_y + kNumberBelowMiddle + g_turning.top, 0};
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

Cels* set_named(const std::string& name) {
    if (name == "in") return &g_in;
    if (name == "out") return &g_out;
    if (name == "p1") return &g_p1;
    if (name == "p2") return &g_p2;
    if (name == "digits") return &g_digits;
    if (name == "title") return &g_title;
    if (name == "press") return &g_press;
    if (name == "shot") return &g_art[0].shot[0];
    if (name == "shot_t") return &g_art[1].shot[0];
    if (name == "sky") return &g_art[0].sky[0];
    if (name == "sky_t") return &g_art[1].sky[0];
    if (name == "jet") return &g_jet[0];
    if (name == "knife") return &g_art[0].knife[0];
    if (name == "tumble") return &g_art[0].tumble[0];
    if (name == "burn") return &g_art[0].burn[0];
    if (name == "char") return &g_art[0].charred[0];
    if (name == "shock") return &g_art[0].shock[0];
    if (name == "knife_t") return &g_art[1].knife[0];
    if (name == "tumble_t") return &g_art[1].tumble[0];
    if (name == "burn_t") return &g_art[1].burn[0];
    if (name == "blaze_t") return &g_art[1].blaze[0];
    if (name == "char_t") return &g_art[1].charred[0];
    if (name == "shock_t") return &g_art[1].shock[0];
    if (name == "smoke_t") return &g_art[1].smoke[0];
    return nullptr;
}

// "MSAA", u32 sets. A set: 8 bytes of name, u32 cels. A cel: s16 left, s16 top, u16 width, u16 height, then u16 pixels with 0x8000 where they draw.
bool load_art() {
    std::ifstream file(msa::next_to_exe("arcade_art.bin"), std::ios::binary);
    char magic[4] = {};
    if (!file.read(magic, 4) || std::string(magic, 4) != "MSAA") return false;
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
        if (Cels* set = set_named(name)) *set = std::move(cels);
    }
    g_jet[1] = mirrored(g_jet[0]);
    for (PlayerArt& art : g_art) {
        art.shot[1] = mirrored(art.shot[0]);
        art.sky[1] = mirrored(art.sky[0]);
        art.more = art.shock[0].size() >= 6u;
        for (Cels(*set)[2] : {&art.knife, &art.tumble, &art.burn, &art.blaze, &art.charred, &art.shock, &art.smoke}) {
            (*set)[1] = mirrored((*set)[0]);
        }
        art.more = art.more && !art.knife[0].empty() && !art.tumble[0].empty() && !art.burn[0].empty() && !art.charred[0].empty();
    }
    return static_cast<bool>(file);
}

// Off, the word LIFE comes back. The rest of what it changed is only while it is on, as the bar's value.
void changed(bool on) {
    g_on = on;
    if (on) return;
    g_screen_count = 0;
    g_continue_on = false;
    if (first_out()) first_comes_back(false);
    const std::uint32_t first = kHudMap + kLifeColumn * 2u;
    if (msa::read16(first) != (kPanelPalette | kFreeTile)) return;
    for (std::uint32_t column = 0u; column < 5u; ++column) write16(first + column * 2u, kPanelPalette | (column < 3u ? kLifeTile + column : kPanelEmptyTile));
    write8(kHudMapChanged, 0xFFu);
}

// Soldier Select before the map of the missions, with arcade rules, as the arcade asks who plays before a game: the game only had it for a new file.
// The scene's actor (r4 in its states) leaves Base Camp for the map by 0x08005184, which once the screen is dark writes its next state, the map's start,
// 0x080051C1, and ends at 0x080051B4. That state is changed there for Soldier Select's start, 0x08005045, whose way out, 0x080050B8, writes Base Camp's,
// 0x080050DD, and ends at 0x080050D2, where it is changed for the map's. A word kept in a state says that this Soldier Select is on the way to the map.
constexpr std::uint32_t kCampLeft = 0x080051B4u, kMapStarts = 0x080051C1u, kSoldierSelectStarts = 0x08005045u, kSoldierSelectLeft = 0x080050D2u;
constexpr std::uint32_t kSceneState = 8u, kKeptToTheMap = 0x0203E258u;

void camp_left(std::uint32_t) {
    const std::uint32_t scene = g_cpu.R[4];
    if (!g_on || msa::setting("arcade.soldier_select") == "0" || msa::read32(scene + kSceneState) != kMapStarts) return;
    msa::write32(scene + kSceneState, kSoldierSelectStarts);
    msa::write32(kKeptToTheMap, 1u);
}

void soldier_select_left(std::uint32_t) {
    const std::uint32_t scene = g_cpu.R[4];
    if (msa::read32(kKeptToTheMap) == 0u || msa::read32(scene + kSceneState) != kBaseCampScene) return;
    msa::write32(scene + kSceneState, kMapStarts);
    msa::write32(kKeptToTheMap, 0u);
}

// After a mission's tally, with arcade rules, the next mission's briefing in place of Base Camp, for Missions 1 to 4. Mission 5 goes to the ending,
// and the Dungeon to Base Camp.
int g_next_mission = -1;
void asks_base_camp(std::uint32_t) {
    if (!g_on || g_cpu.R[14] != kAfterMissionEnds) return;
    const std::uint32_t mission = msa::read8(kMissionNow);
    g_next_mission = mission < kLastMission ? static_cast<int>(mission + 1u) : -1;
}

void scene_goes_on(std::uint32_t) {
    if (g_next_mission < 0) return;
    if (msa::read32(kNextScene) == kBaseCampScene) {
        msa::write32(kNextScene, kBriefing);
        write8(kMissionAsked, static_cast<std::uint32_t>(g_next_mission));
        std::fprintf(stderr, "[msa] arcade: on to mission %d\n", g_next_mission + 1);
    }
    g_next_mission = -1;
}

void install() {
    new_mission();
    // The lives, the credits and what each soldier is in the middle of, for a rewind to bring them back.
    msa::keep("arcade_spare", g_spare);
    msa::keep("arcade_continues_left", g_continues_left);
    msa::keep("arcade_credits_anew", g_credits_anew);
    msa::keep("arcade_continue_on", g_continue_on);
    msa::keep("arcade_revive_now", g_revive_now);
    msa::keep("arcade_game_over", g_game_over);
    msa::keep("arcade_level_asked", g_level_asked);
    msa::keep("arcade_caught_inside", g_caught_inside);
    msa::keep("arcade_continue_frames", g_continue_frames);
    msa::keep("arcade_sign_until", g_sign_until);
    msa::keep("arcade_entering", g_entering);
    msa::keep("arcade_short_blink", g_short_blink);
    msa::keep("arcade_keeps_what_it_has", g_keeps_what_it_has);
    msa::keep("arcade_by_parachute", g_by_parachute);
    msa::keep("arcade_enter_steps", g_enter_steps);
    msa::keep("arcade_comes_on_gun", g_comes_on_gun);
    msa::keep("arcade_ghost_steps", g_ghost_steps);
    msa::keep("arcade_floors", g_floors);
    msa::keep("arcade_stood", g_stood);
    msa::keep("arcade_ground_chosen", g_ground_chosen);
    msa::keep("arcade_next_mission", g_next_mission);
    msa::keep("arcade_falls", g_falls);
    const bool art = load_art();
    std::fprintf(stderr, "[msa] arcade: %d lives, %d continues, %s\n", g_lives, g_continues, art ? "with its pictures" : "no pictures");
    msa::before(kDamage, damage_coming);
    msa::before(kPlayerAnew, [](std::uint32_t) {
        if (g_cpu.R[0] != kPlayer) return;  // Not two_players.cpp's second one.
        new_mission();
        everyone_back();
    });
    msa::before(kLifeBarValue, life_bar_value);
    msa::before(kLoadLevel, level_loading);
    msa::before(kTankBlows, tank_blows);
    msa::before(kPlaneBlows, mariner_blows);
    msa::before(kUpdateButtons, first_out_step);
    msa::before(kAsksBaseCamp, asks_base_camp);
    msa::before(kSceneGoesOn, scene_goes_on);
    msa::before(kCampLeft, camp_left);
    msa::before(kSoldierSelectLeft, soldier_select_left);
    msa::before(kAfterFirstBox, first_box_kept);
    msa::replace("arcade_dying", kDyingOnGround, dying_on_ground);
    msa::replace("arcade_dying_out", kDyingOutOfView, dying_out_of_view);
    msa::replace("arcade_pause", kPause, pause_step, true);
    msa::replace("arcade_leave", kBothCanLeave, both_can_leave, true);
    msa::replace("arcade_draw", kDrawFrame, drawing, true);
    msa::before(kSortedToOamBuffer, sorted_to_oam_buffer);
    msa::before(kBufferToOam, buffer_to_oam);
    msa::before(kSendPalettes, palettes_sent);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

}  // namespace

bool msa::continue_on_screen() {
    return g_continue_on;
}

bool msa::first_is_out() {
    return first_out();
}

bool msa::game_waits() {
    const std::uint32_t manager = msa::read32(kLevelManager + kActorState);
    return manager != kFreeActor && (manager != kManagerPlays || (msa::read8(kLevelState) & kControlsOn) == 0u);
}

bool msa::first_gone() {
    return msa::read32(kKeptFirstGone) != 0u;
}

bool msa::first_waits() {
    return msa::read32(kKeptFirstWaits) != 0u;
}

int msa::first_countdown() {
    return static_cast<int>(msa::read32(kKeptFirstCount));
}

std::uint32_t msa::first_landing_gun() {
    return msa::read32(kKeptFirstLanding);
}

bool msa::any_continue() {
    return g_continues_left != 0;
}

int msa::credits_left() {
    return g_continues_left;
}

int msa::first_lives_left() {
    return g_spare;
}

bool msa::take_continue(int who) {
    if (g_continues_left == 0) return false;
    if (g_continues_left > 0) --g_continues_left;
    msa::score_continue(who);
    return true;
}

// The second one's last death with the first one out.
void msa::nobody_left() {
    // The first one is choosing, with its continue paid.
    if (msa::pick_on(0)) {
        msa::picks_hold(true);
        return;
    }
    if (g_continues_left != 0) {
        open_continue();
        return;
    }
    g_game_over = true;
    write8(player_data() + kDataEnded, 0xFFu);
}

// The second one's Start, while the whole screen's continue is up: it goes on, and the first one stays out, with its chance over.
bool msa::second_takes_big_continue() {
    if (!g_continue_on || !msa::take_continue(1)) return false;
    msa::stop_sound(kContinueSound);
    g_continue_on = false;
    g_screen_count = 0;
    if (!first_out()) hide_first();
    msa::write32(kKeptFirstOut, 1u);
    msa::write32(kKeptFirstCount, 0u);
    return true;
}

void msa::continue_skips() {
    if (!g_continue_on) return;
    const int number = g_continue_frames / kFramesForANumber;
    if (number >= 9) {
        g_continue_frames = 10 * kFramesForANumber;
        return;
    }
    g_continue_frames = (number + 1) * kFramesForANumber + kFramesIntoAfterAJump;
    msa::play_sound(kContinueSound, true);
}

std::uint32_t msa::countdown_skips(std::uint32_t steps) {
    const int number = (static_cast<int>(steps) - 1) / kStepsOfACornersNumber;
    return number <= 0 ? 1u : static_cast<std::uint32_t>((number - 1) * kStepsOfACornersNumber + kStepsLeftAfterAJump);
}

// The first one has chosen. As a boss dies or between parts it waits for the next one to begin.
void msa::first_picked(int how) {
    msa::picks_hold(false);
    msa::write32(kKeptFirstGone, 0u);
    if (first_out() && msa::game_waits()) {
        msa::write32(kKeptFirstWaits, 1u);
        return;
    }
    first_comes_back(how == kPickOnTheGun);
}

void msa::first_goes_on_choosing() {
    msa::picks_hold(false);
    if (first_out() || !msa::pick_on(0)) return;
    hide_first();
    g_ghost_steps = 0;
    msa::write32(kKeptFirstOut, 1u);
    msa::write32(kKeptFirstCount, 0u);
}

// As 0x08013778 sets a soldier's tables. Its colors come as it stands up (0x080136DC), and the file's soldier, which the game starts each part with, is this one too.
void msa::first_becomes(std::uint32_t soldier) {
    constexpr std::uint32_t kSoldierTables = 0x083CE0E4u, kFileSoldier = 0x0200CD68u, kArmsAnimation = 0x1Cu;
    const std::uint32_t data = player_data();
    if (msa::read8(data) == soldier) return;
    write8(data, soldier);
    write8(kFileSoldier, soldier);
    const std::uint32_t tables = msa::read32(kSoldierTables + soldier * 4u);
    msa::write32(kPlayer + 0x3Cu, msa::read32(tables));
    msa::write32(kPlayer + 0x38u, msa::read32(tables + 4u));
    msa::write32(kPlayer + 0x40u, msa::read32(tables + 8u));
    // No frame is in its tiles, so the next one is loaded: of its legs' animation, and of the other half's.
    msa::write32(msa::read32(kPlayer + 0x78u) + 4u, 0u);
    msa::write32(data + kArmsAnimation + 4u, 0u);
    std::fprintf(stderr, "[msa] arcade: the first one is %s now\n", soldier == 0u ? "Walter" : "Tyra");
}

// Time over: no hit does it, so it falls the way it was looking (0x08016C04 goes by the hit's kind, 0xFF for none). Out of what it rides first, which stays there.
bool msa::soldier_dies(int who) {
    constexpr std::uint32_t kThrowsOut = 0x0801C0B4u;  // (vehicle, index, how)
    const std::uint32_t soldier = msa::soldier_playing(who);
    if (soldier == 0u) return false;
    const std::uint32_t vehicle = msa::soldier_vehicle(who);
    if (vehicle != 0u) {
        if (who == 0) call_keeping(kThrowsOut, vehicle, 0u, 0u);
        else msa::as_the_second(kThrowsOut, vehicle, 1u, 0u);
        return false;
    }
    write8(soldier + kActorHit, 0xFFu);
    write16(soldier + kActorLife, 0u);
    write8(soldier + kActorFlags, msa::read8(soldier + kActorFlags) | kFlagDead);
    msa::write32(soldier + kActorState, kDying);
    return true;
}

bool msa::soldier_can_be_at(int x, int y) {
    return in_view(x, y);
}

bool msa::place_of_death(std::uint32_t soldier, int* x, int* y) {
    return ::place_of_death(soldier, soldier == kPlayer ? 0 : 1, x, y);
}

bool msa::place_to_come_back(int who, int* x, int* y) {
    return place_for(who, x, y);
}

std::uint32_t msa::drop_gun(int x, int y) {
    return ::drop_gun(x, y);
}

bool msa::gun_lying(std::uint32_t item, int* x, int* y) {
    return gun_there(item, x, y) && in_view(*x, *y, 0);
}

void msa::gun_step(std::uint32_t word) {
    int x = 0, y = 0;
    const std::uint32_t gun = msa::read32(word);
    if (gun <= kGunTaken) return;
    // The game keeps a taken item for 3 steps in this state (0x0805A580), so this sees it, and an item that goes by itself never goes through it.
    if (msa::read32(gun + kActorState) == kItemTaken) msa::write32(word, kGunTaken);
    else if (!gun_there(gun, &x, &y)) msa::write32(word, 0u);
}

// The first one, left out of the view, comes down to the other one, with all it has: through where a death ends, as for a Start, in the state's own step. With these rules off there is nothing to run that, and it is only put there.
void msa::first_comes_down() {
    if (!g_on) {
        const std::uint32_t second = msa::second_soldier();
        if (second == 0u) return;
        const std::uint32_t body = msa::read32(second + kActorBody);
        put_soldier(kPlayer, s16(body + kBodyX), s16(body + kBodyY), kOnTheMap);
        return;
    }
    g_comes_on_gun = false;
    g_short_blink[0] = true;
    g_keeps_what_it_has[0] = true;
    g_revive_now = true;
    msa::write32(kPlayer + kActorState, kDyingOnGroundState);
    msa::write32(player_data() + kDataTimer, 1u);
    std::fprintf(stderr, "[msa] arcade: the first one comes down\n");
}

bool msa::first_entering() {
    return g_entering[0];
}

bool msa::soldier_sign(int who, msa::Picture* picture) {
    const Cels& set = who == 0 ? g_p1 : g_p2;
    if (set.empty()) return false;
    const Cel& cel = set[static_cast<std::size_t>(msa::read16(kStep) / kStepsForASignFrame) % set.size()];
    *picture = {cel.left, cel.top, cel.width, cel.height, cel.pixels.data()};
    return true;
}

// In place, on the floor, up to its drop from the sky. False if there is no sheet for that, or these rules are off, and it stands up at once.
bool msa::second_drops(std::uint32_t soldier, int x, int y, bool by_start, bool keeps_what_it_has) {
    const std::uint32_t data = msa::read32(soldier + kActorData);
    // On the ground its place was chosen on, if it was one: the place comes from place_to_come_back, right before this.
    int left = 0, right = 0, top = 0;
    const bool on_ground = g_ground_chosen[1] != 0u && ground_top(g_ground_chosen[1], &left, &right, &top) && top == y && x >= left && x <= right;
    put_soldier(soldier, x, y, on_ground ? g_ground_chosen[1] : kOnTheMap);
    g_ground_chosen[1] = 0u;
    soldier_anew(soldier, data);
    g_short_blink[1] = by_start;
    g_keeps_what_it_has[1] = keeps_what_it_has;
    if (!g_on || art_of(soldier).sky[0].empty()) return false;
    g_entering[1] = true;
    g_enter_steps[1] = 0;
    msa::write32(soldier + kActorState, kDyingOnGroundState);
    return true;
}

bool msa::second_entering() {
    return g_entering[1];
}

bool msa::floor_top(int x, int y, int* top) {
    constexpr int kMostInAFloor = 16;
    for (int rise = 0; rise <= kMostInAFloor; ++rise) {
        if (msa::map_flags_at(x, y + rise) == 0u) {
            *top = y + rise;
            return true;
        }
    }
    return false;
}

bool msa::moving_floor_under(int x, int y, int* top) {
    bool found = false;
    for (std::uint32_t index = 0u; index < kGroundCount; ++index) {
        int left = 0, right = 0, at = 0;
        if (!ground_top(kGrounds + index * kGroundSize, &left, &right, &at) || x < left || x > right || at > y) continue;
        if (!found || at > *top) *top = at;
        found = true;
    }
    return found;
}

bool msa::soldier_parachuting(std::uint32_t soldier) {
    const std::uint32_t state = msa::read32(soldier + kActorState);
    for (const std::uint32_t parachute : kParachuteStates) {
        if (state == parachute) return true;
    }
    return false;
}

void msa::second_by_parachute() {
    g_by_parachute[1] = true;
}

MSA_LIVE_FEATURE(arcade_life, "arcade_life", nullptr, install, frame, changed);
