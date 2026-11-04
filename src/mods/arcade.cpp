// Arcade rules, as the Neo Geo game has them. One hit kills, with the arcade's fall. The player drops from the sky in place, on a floor, blinking, while lives last, and after that
// a continue counts down over the stopped game. The game's own Mission Failed comes when the player lets it run out. A vehicle keeps its own life, as it has in the game,
// and signs show on a free one and on one with no life. The HUD says 1UP=n in place of LIFE. The pictures are in arcade_art.bin, next to the exe, which tools/sprite_art.py makes from art/sprites. See CLAUDE.md, "Arcade rules".
#include "mods.h"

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
constexpr std::uint32_t kDataIndex = 0x01u, kDataEnded = 0x0Bu, kDataTimer = 0x14u, kDataBlink = 0x18u, kDataBlinkOn = 0x4Au, kDataVisible = 0x4Bu, kDataBombType = 0x5Eu, kDataBombs = 0x5Fu;
constexpr std::uint8_t kBlinking = 0x04u;
constexpr int kBlinkSteps = 90;  // The game's own after a hit is 48.
constexpr std::uint32_t kStanding = 0x080142B0u;  // (actor) To standing, with its animation.
constexpr std::uint32_t kDoesNothing = 0x08013A11u;  // A state, the game's own, that is only a return.
constexpr std::uint32_t kNormalBomb = 1u;
constexpr std::uint32_t kBombsAfterDying = 10u;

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
constexpr int kButtonStart = 0x08;
constexpr std::uint32_t kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
constexpr std::uint32_t kStep = 0x03002B00u;
constexpr std::uint32_t kVehicle = 0x03004730u;  // The low half of the actor the player rides, or 0.
constexpr std::uint32_t kFirstRegions = 0x03002BC0u;
constexpr std::uint32_t kPitHeights = 0x03002270u;
constexpr std::uint32_t kManagerData = 0x020001CCu;
constexpr std::uint32_t kNextLevelWord = 0x03002288u, kNextEntryWord = 0x0300228Cu;  // See cheats.cpp.
constexpr std::uint32_t kPool = 0x02004AE0u, kPoolSize = 128u, kActorSize = 0xD0u;

// The signs of vehicles, by the state of the actor. A tank with no life gives 96 steps to get out (0x0801E470), and the other two kinds do the same.
constexpr std::uint32_t kFreeStates[] = {0x0801CF65u, 0x0801F13Du};
constexpr std::uint32_t kNoLifeStates[] = {0x0801E4C9u, 0x0801F8E5u, 0x08022CD9u};
constexpr std::uint32_t kThrownOut = 0x08015281u;  // The player's state, after 0x0801C068.
constexpr std::uint32_t kTankBlows = 0x0801E7A8u;  // (actor) It throws out whoever is in it, unhurt.
constexpr std::uint32_t kDying = 0x08016C05u;      // The player's state: what comes after the last of the life.
constexpr int kVehicleHeight = 44;
constexpr int kOutHigher = 8;  // The sign with no life is as tall, with its letters at the bottom.
constexpr int kPlayerHeight = 38;
// The level manager, while the mission's end plays, with its big letters (0x08009404 on). No signs then.
constexpr std::uint32_t kLevelManager = 0x02000100u;
constexpr std::uint32_t kMissionOverStates[] = {0x08009461u, 0x08009499u, 0x08009501u, 0x08009545u};
constexpr int kStepsForASignFrame = 2;
constexpr int kStepsOfP1 = 75;

constexpr std::uint32_t kSortedToOamBuffer = 0x080028E4u, kBufferToOam = 0x08002B00u, kSpritesBeingBuilt = 0x03000C88u;
constexpr std::uint32_t kFade = 0x030020B0u, kSendPalettes = 0x08003B64u;  // See scenery.cpp.

constexpr int kFramesForANumber = 60;
constexpr int kFramesOfTheTurn = 10;  // A number narrows for these, and the next one widens for as many, of the 60 of its second.
constexpr int kNumberBelowMiddle = 9, kPressBelowMiddle = 46;  // The number's place is that of the player's picture of the arcade, where it fits pixel by pixel. That picture has the other text in another place.

// From these places the game draws an actor's frame, with the actor in r8. See sprite_art.cpp.
constexpr std::uint32_t kDrawFrame = 0x080026DCu, kAfterActorDrawn = 0x0801191Fu, kAfterActorDrawnFromSet = 0x080119E7u;
constexpr std::uint32_t kActorPriority = 0x2Fu;
constexpr std::uint32_t kSpriteList = 0x03000D90u, kSpriteListSize = 12u, kSpriteListDepth = 8u, kSpriteCount = 0x03000C80u;

// The fall when shot on the ground: a frame of the sheet for this many steps, staying on the last one until the game's own time of it ends (48 steps, 0x08016D55). A knife and a death in the air have the game's own.
constexpr int kStepsForADeathFrame = 2;
// How far back the player goes on arriving at each frame of the sheet, by eye. The game's own death stays in place.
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
};

constexpr int kMostShown = 16;
constexpr int kKeyWorld = 256;  // In front of the world's sprites, behind the HUD's.

// The player's animations: by character, Walter and then Tyra, and looking right and then left.
struct PlayerArt {
    Cels shot[2], sky[2];
};

Cels g_in, g_out, g_p1, g_digits, g_title, g_press;
PlayerArt g_art[2];
Cel g_turning;  // The number, as wide as it is now.
Shown g_built[kMostShown], g_shown[kMostShown], g_screen[4];
int g_built_count = 0, g_shown_count = 0, g_screen_count = 0;
std::uint16_t g_levels[3][32];
bool g_faded = false;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

int g_lives = 3, g_continues = 3;  // From settings.ini. Continues below 0: no limit.
int g_spare = 2, g_continues_left = 3;
bool g_continue_on = false, g_revive_now = false, g_game_over = false, g_level_asked = false, g_caught_inside = false;
int g_continue_frames = 0;
int g_p1_until = -1;
bool g_on = false;
bool g_entering = false, g_fall_on = false, g_by_knife = false, g_died_in_air = false;
int g_enter_steps = 0;
std::size_t g_fall_frame = 0u;
int g_fall_steps = 0, g_fall_x = 0, g_fall_y = 0, g_fall_look = 0;

std::int32_t g_floor_x = 0, g_floor_y = 0;
std::uint32_t g_floor_regions = 0u, g_floor_parent = kOnTheMap;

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

const PlayerArt& player_art() {
    return g_art[msa::read8(player_data()) != 0u ? 1 : 0];
}

int setting_number(const char* key, int otherwise) {
    const std::string value = msa::setting(key);
    return value.empty() ? otherwise : std::atoi(value.c_str());
}

// Those numbers count from each new mission, also when they change in the options menu.
void new_mission() {
    g_lives = std::max(setting_number("arcade.lives", 3), 1);
    g_continues = setting_number("arcade.continues", 3);
    g_spare = g_lives - 1;
    g_continues_left = g_continues;
    g_continue_on = g_revive_now = g_game_over = g_entering = g_by_knife = g_died_in_air = false;
    g_screen_count = 0;
    g_p1_until = -1;
    std::fprintf(stderr, "[msa] arcade: lives and continues anew\n");
}

// Any hit is the last: the game goes on as for the one that takes the last of the life.
void damage_coming(std::uint32_t) {
    if (!g_on || g_cpu.R[1] != kPlayer) return;
    if ((msa::read32(g_cpu.R[13] + 4u) & 0xFFFFu) == 0u || (msa::read8(kPlayer + kActorFlags) & (kFlagDead | kFlagSafe)) != 0u) return;
    write16(kPlayer + kActorLife, 1u);
    const std::uint32_t attack_class = msa::read16(g_cpu.R[2] + kAttackClass);
    g_by_knife = attack_class == kClassKnife;
    std::fprintf(stderr, "[msa] arcade: hit by class %u\n", attack_class);
}

// 0x08008C48(x): how low the player can go at x, from pairs of an x and a y.
int pit_height(int x) {
    std::uint32_t pair = msa::read32(kPitHeights);
    if (pair == 0u) return 0;
    while (x > s16(pair)) pair += 4u;
    return s16(pair + 2u);
}

// Where the player last stood on the map, not on something that moves, riding or not.
void remember_floor() {
    if ((msa::read8(kPlayer + kActorFlags) & kFlagDead) != 0u) return;
    const std::uint32_t ridden = msa::read16(kVehicle);
    const std::uint32_t actor = ridden != 0u ? 0x02000000u | ridden : kPlayer;
    if ((msa::read8(actor + kActorFlip) & kOnGround) == 0u) return;
    const std::uint32_t body = msa::read32(actor + kActorBody);
    if (body < 0x02000000u || body >= 0x02040000u) return;
    const std::uint32_t parent = msa::read32(body + kBodyParent);
    if (parent != kOnTheMap && parent != kOnTheOtherMap) return;
    const std::int32_t x = static_cast<std::int32_t>(msa::read32(body + kBodyFixedX));
    const std::int32_t y = static_cast<std::int32_t>(msa::read32(body + kBodyFixedY));
    if ((y >> 16) < pit_height(x >> 16)) return;
    g_floor_x = x;
    g_floor_y = y;
    g_floor_parent = parent;
    g_floor_regions = msa::read32(kFirstRegions);
}

// Where the player can stand on column x, from the top of what the GBA's screen shows: free for the player's height, and over the pits' height.
bool floor_in_column(int x, int camera_y, int* floor_y) {
    int free_rows = 0;
    for (int y = camera_y + 168; y >= camera_y - 8; --y) {
        if (msa::map_flags_at(x, y) == 0u) {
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

// The last floor, if the camera still has it. If not, the nearest floor to the middle of the screen. In a part where the player has not stood on anything, as falling with a
// parachute, there is none to go by, and what is under the player may be nowhere the game means them to stand.
bool place_to_come_back(int* x, int* y) {
    if (g_floor_regions != msa::read32(kFirstRegions)) return false;
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    const int floor_x = g_floor_x >> 16, floor_y = g_floor_y >> 16;
    if (floor_x >= camera_x + 8 && floor_x <= camera_x + 232 && floor_y >= camera_y - 8 && floor_y <= camera_y + 160) {
        *x = floor_x;
        *y = floor_y;
        return true;
    }
    g_floor_parent = kOnTheMap;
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

void put_player(int x, int y) {
    const std::uint32_t body = msa::read32(kPlayer + kActorBody);
    const std::uint32_t fixed_x = static_cast<std::uint32_t>(x) << 16, fixed_y = static_cast<std::uint32_t>(y) << 16;
    msa::write32(body + kBodyParent, g_floor_parent);
    msa::write32(body + kBodyLocalX, fixed_x);
    msa::write32(body + kBodyFixedX, fixed_x);
    msa::write32(body + kBodyLastX, fixed_x);
    msa::write32(body + kBodyLocalY, fixed_y);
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

// In place of a state, as its caller expects: it takes the call off the stack of calls when it returns.
bool stand_up(ArmCpuState* cpu) {
    const std::uint32_t back = cpu->R[14];
    const std::uint32_t data = player_data();
    g_entering = false;
    // The game's blink after a hit, for longer.
    write16(data + kDataBlink, kBlinkSteps);
    write8(data + kDataBlinkOn, kBlinking);
    write8(data + kDataBombType, kNormalBomb);
    write8(data + kDataBombs, kBombsAfterDying);
    g_p1_until = msa::read16(kStep) + kStepsOfP1;
    guest_call(cpu, kSetForm, kPlayer, 1u);
    guest_call(cpu, kSetGun, kPlayer);
    guest_call(cpu, kSetGunPicture, kPlayer);
    guest_call(cpu, kLoadGun, kPlayer);
    cpu->R[0] = kPlayer;
    cpu->R[14] = back;
    cpu->R[15] = kStanding;
    runtime_dispatch(kStanding);
    return true;
}

// What 0x080137EC does for the start of a level, less the way in, which would walk the player in from somewhere else. The player then drops from the sky, in the state of the dying player
// on the ground, which this file replaces, or stands up at once if there is no sheet for it.
bool revive(ArmCpuState* cpu) {
    int x = 0, y = 0;
    const std::uint32_t data = player_data();
    const std::uint32_t flags = msa::read16(kLevelFlags);
    g_by_knife = g_died_in_air = false;
    const bool on_foot = (flags & 0x48u) == 0u;
    const bool placed = on_foot && place_to_come_back(&x, &y);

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

    put_player(x, y);
    write16(kPlayer + 0x44u, 0u);
    write8(kPlayer + kActorFlags, (msa::read8(kPlayer + kActorFlags) & ~kFlagDead) | kFlagSafe);
    write8(kPlayer + kActorFlip, msa::read8(kPlayer + kActorFlip) | 0x40u);
    write16(kPlayer + kActorDepth, 0x8834u);
    write16(kPlayer + kActorDepth2, 0x8834u);
    msa::write32(kPlayer + 0xACu, 0u);
    msa::write32(kPlayer + 0xC0u, 0u);
    write8(kPlayer + kActorHit, 0u);
    msa::write32(data + 0x10u, 0x08015875u);
    write8(data + 0x02u, 0u);
    write8(data + 0x03u, 0u);
    write16(data + 0x1Au, 0u);
    for (const std::uint32_t field : {0x40u, 0x41u, 0x47u, 0x48u, 0x49u, 0x4Bu, 0x4Cu, 0x4Eu, 0x4Fu}) write8(data + field, 0u);
    write8(data + 0x4Du, 1u);
    for (const std::uint32_t field : {0x50u, 0x52u, 0x54u}) write16(data + field, 0u);
    write8(kPlayer + kActorPlayers, msa::read8(kPlayer + kActorPlayers) | (1u << msa::read8(data + kDataIndex)));
    std::fprintf(stderr, "[msa] arcade: back at %d,%d; %d left, continues %d\n", x, y, g_spare, g_continues_left);
    if (player_art().sky[0].empty()) return stand_up(cpu);
    g_entering = true;
    g_enter_steps = 0;
    msa::write32(kPlayer + kActorState, kDyingOnGroundState);
    msa::guest_return(cpu);
    return true;
}

void open_continue() {
    g_continue_on = true;
    g_continue_frames = 0;
    std::fprintf(stderr, "[msa] arcade: continue? %d left\n", g_continues_left);
}

// The moment the game would end the mission.
bool death_over(ArmCpuState* cpu) {
    if (g_game_over) return false;
    if (g_revive_now) {
        g_revive_now = false;
        return revive(cpu);
    }
    if (g_spare > 0) {
        --g_spare;
        return revive(cpu);
    }
    if (g_continues_left != 0) {
        open_continue();
        msa::guest_return(cpu);
        return true;
    }
    g_game_over = true;
    return false;
}

bool dying_on_ground(std::uint32_t, ArmCpuState* cpu) {
    if (g_entering) {
        if (++g_enter_steps >= kStepsOfTheDrop) return stand_up(cpu);
        msa::guest_return(cpu);
        return true;
    }
    if (!g_on || msa::read32(msa::read32(cpu->R[0] + kActorData) + kDataTimer) != 1u) return false;
    return death_over(cpu);
}

bool dying_out_of_view(std::uint32_t, ArmCpuState* cpu) {
    return g_on && death_over(cpu);
}

void show_lives();

// While the continue counts down, the logic stops, as in the game's pause, with the picture dimmed.
bool pause_step(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    show_lives();  // This is once a frame and only in a level: other screens can have other tiles where the HUD's are.
    if (!g_continue_on) return false;
    if ((msa::read16(kButtonsPressed) & kButtonStart) != 0) {
        if (g_continues_left > 0) --g_continues_left;
        g_spare = g_lives - 1;
        g_revive_now = true;
        g_continue_on = false;
        g_screen_count = 0;
    } else if (g_continue_frames >= 10 * kFramesForANumber) {
        g_continue_on = false;
        g_game_over = true;
        g_screen_count = 0;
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
    g_level_asked = g_entering = false;
    if (g_game_over) new_mission();  // After Mission Failed, the game's own continue.
}

// On foot the bar is empty, as the arcade's. Riding, it has the vehicle's life, and the game draws it orange.
void life_bar_value(std::uint32_t) {
    if (!g_on || g_cpu.R[14] != kAfterLifeBarValue || msa::read16(kVehicle) != 0u) return;
    g_cpu.R[0] = 0u;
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

void add_sign(const Cels& set, int step, int x, int bottom) {
    if (set.empty() || g_built_count >= kMostShown) return;
    const Cel& cel = set[static_cast<std::size_t>(step / kStepsForASignFrame) % set.size()];
    g_built[g_built_count++] = {&cel, x + cel.left, bottom + cel.top, kKeyWorld};
}

// Only for what is shot at the player on the ground. One who dies in the air lands in the same state, with the game's own frames.
bool player_falling() {
    if (!g_on || (msa::read8(kPlayer + kActorFlags) & kFlagDead) == 0u) return false;
    const std::uint32_t state = msa::read32(kPlayer + kActorState);
    if (state == kDyingInAirState) g_died_in_air = true;
    return state == kDyingOnGroundState && !g_by_knife && !g_died_in_air && !player_art().shot[0].empty();
}

// The game's own frames of the player give way to the sheet's.
bool drawing(std::uint32_t, ArmCpuState* cpu) {
    if (cpu->R[8] != kPlayer || (cpu->R[14] != kAfterActorDrawn && cpu->R[14] != kAfterActorDrawnFromSet)) return false;
    if (!g_entering && !player_falling()) return false;
    cpu->R[0] = 0u;  // No tiles of a frame to load.
    msa::guest_return(cpu);
    return true;
}

// Back along the floor, as far as the map lets the player go, on what the body has as its place.
void slide_back(int pixels, int x, int y) {
    const int way = g_fall_look != 0 ? 1 : -1;
    for (int i = 0; i < pixels; ++i) {
        const int next = x + g_fall_x + way;
        const int from = y + g_fall_y;
        if (msa::map_flags_at(next, from + kFeetCanClimb) != 0u) return;
        int floor = from + kFeetCanClimb;
        while (floor > from - kFeetCanDrop && msa::map_flags_at(next, floor - 1) == 0u) --floor;
        if (floor <= from - kFeetCanDrop) return;
        g_fall_x += way;
        g_fall_y = floor - y;
    }
}

// In front of the sprites whose depth is less than the player's, as sprite_art.cpp.
void add_player_cel(const Cel& cel, int x, int y) {
    if (g_built_count >= kMostShown) return;
    const std::uint32_t depth = msa::read16(kPlayer + kActorDepth2);
    const int count = msa::read8(kSpriteCount);
    int in_front = 0;
    for (int entry = 0; entry < count; ++entry) {
        if (msa::read16(kSpriteList + static_cast<std::uint32_t>(entry) * kSpriteListSize + kSpriteListDepth) > depth) ++in_front;
    }
    g_built[g_built_count++] = {&cel, x + cel.left, y + cel.top, (msa::read8(kPlayer + kActorPriority) & 3) * 256 + std::min(in_front, 127)};
}

void add_fall(int camera_x, int camera_y) {
    const std::uint32_t body = msa::read32(kPlayer + kActorBody);
    if (body < 0x02000000u || body >= 0x02040000u) return;
    const int x = s16(body + kBodyX), y = s16(body + kBodyY);
    if (!g_fall_on) {
        g_fall_on = true;
        g_fall_frame = 0u;
        g_fall_steps = 0;
        g_fall_x = g_fall_y = 0;
        g_fall_look = msa::read8(kPlayer + kActorFlip) & 1u;
    }
    const Cels& cels = player_art().shot[g_fall_look];
    if (++g_fall_steps >= kStepsForADeathFrame && g_fall_frame + 1u < cels.size()) {
        g_fall_steps = 0;
        ++g_fall_frame;
        if (g_fall_frame < std::size(kDeathSlide)) slide_back(kDeathSlide[g_fall_frame], x, y);
    }
    add_player_cel(cels[g_fall_frame], x + g_fall_x - camera_x, 160 - (y + g_fall_y - camera_y));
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
        for (std::uint32_t i = 0u; i < kPoolSize; ++i) {
            const std::uint32_t actor = kPool + i * kActorSize;
            const std::uint32_t state = msa::read32(actor + kActorState);
            const bool free_one = in_list(kFreeStates, state), no_life = in_list(kNoLifeStates, state);
            if ((free_one || no_life) && on_screen(actor, &x, &y)) add_sign(free_one ? g_in : g_out, step, x, y - kVehicleHeight - (free_one ? 0 : kOutHigher));
        }
        if (step < g_p1_until && msa::read16(kVehicle) == 0u && on_screen(kPlayer, &x, &y)) add_sign(g_p1, step, x, y - kPlayerHeight);
    }
    if (player_falling()) {
        add_fall(camera_x, camera_y);
    } else {
        g_fall_on = false;
    }
    if (g_entering && on_screen(kPlayer, &x, &y)) {
        const Cels& cels = player_art().sky[msa::read8(kPlayer + kActorFlip) & 1u];
        add_player_cel(cels[std::min(static_cast<std::size_t>(g_enter_steps), cels.size() - 1u)], x, y);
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
    const int line = y - shown.top;
    if (line >= 0 && line < shown.cel->height && shown.cel->width > 0) {
        span->pixels = shown.cel->pixels.data() + static_cast<std::size_t>(line) * shown.cel->width;
        span->x = shown.left;
        span->width = shown.cel->width;
        span->key = shown.key;
        span->levels = !on_top && g_faded ? g_levels : nullptr;
    }
    return 1;
}

// In the game a tank that blows up throws out whoever stayed in it, unhurt. Here staying in is a life, as the sign says.
void tank_blows(std::uint32_t) {
    g_caught_inside = g_on && msa::read16(kVehicle) == (g_cpu.R[0] & 0xFFFFu);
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
    remember_floor();
    if (g_caught_inside && msa::read32(kPlayer + kActorState) == kThrownOut) {
        g_caught_inside = false;
        write16(kPlayer + kActorLife, 0u);
        msa::write32(kPlayer + kActorState, kDying);
    }
    g_screen_count = 0;
    if (!g_continue_on) return;
    // In the middle of the view, whatever part of it the original picture is in.
    const int middle_x = 160 - gba::g_ws_native_view_left, middle_y = 112 - gba::g_ws_native_view_top;
    const auto add = [&](const Cels& set, std::size_t index, int y) {
        if (index < set.size()) g_screen[g_screen_count++] = {&set[index], middle_x + set[index].left, y + set[index].top, 0};
    };
    add(g_title, 0u, middle_y);  // Its place from the middle comes with it.
    add(g_press, 0u, middle_y + kPressBelowMiddle);
    const int frames = g_continue_frames++;
    if (frames >= 10 * kFramesForANumber || g_digits.size() < 10u) return;
    const Cel& number = g_digits[static_cast<std::size_t>(9 - frames / kFramesForANumber)];
    const int into = frames % kFramesForANumber;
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
    if (name == "digits") return &g_digits;
    if (name == "title") return &g_title;
    if (name == "press") return &g_press;
    if (name == "shot") return &g_art[0].shot[0];
    if (name == "shot_t") return &g_art[1].shot[0];
    if (name == "sky") return &g_art[0].sky[0];
    if (name == "sky_t") return &g_art[1].sky[0];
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
    for (PlayerArt& art : g_art) {
        art.shot[1] = mirrored(art.shot[0]);
        art.sky[1] = mirrored(art.sky[0]);
    }
    return static_cast<bool>(file);
}

// Off, the word LIFE comes back. The rest of what it changed is only while it is on, as the bar's value.
void changed(bool on) {
    g_on = on;
    if (on) return;
    g_screen_count = 0;
    g_continue_on = false;
    const std::uint32_t first = kHudMap + kLifeColumn * 2u;
    if (msa::read16(first) != (kPanelPalette | kFreeTile)) return;
    for (std::uint32_t column = 0u; column < 5u; ++column) write16(first + column * 2u, kPanelPalette | (column < 3u ? kLifeTile + column : kPanelEmptyTile));
    write8(kHudMapChanged, 0xFFu);
}

void install() {
    new_mission();
    const bool art = load_art();
    std::fprintf(stderr, "[msa] arcade: %d lives, %d continues, %s\n", g_lives, g_continues, art ? "with its pictures" : "no pictures");
    msa::before(kDamage, damage_coming);
    msa::before(kPlayerAnew, [](std::uint32_t) { new_mission(); });
    msa::before(kLifeBarValue, life_bar_value);
    msa::before(kLoadLevel, level_loading);
    msa::before(kTankBlows, tank_blows);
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

MSA_LIVE_FEATURE(arcade_life, "arcade_life", nullptr, install, frame, changed);
