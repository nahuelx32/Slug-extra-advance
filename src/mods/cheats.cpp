// A test menu over the game, in levels: Select opens it, with the game paused and dimmed. It sets the game's own debug
// options, the ones its hidden developers' menu sets (see CLAUDE.md), gives a weapon with the game's own function, and
// asks the game for another level as its ways out do. It draws on the view, so it needs that feature.
// MSA_DISABLE=cheats turns it off.
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cctype>
#include <cstring>

#include "gba_ppu.h"

extern "C" char g_host_pad_name[];

namespace {

constexpr std::uint32_t kDebugOptions = 0x03002AF8u;
constexpr std::uint16_t kInvincible = 1u << 7;
constexpr std::uint16_t kInfiniteGrenades = 1u << 10;
constexpr std::uint16_t kInfiniteAmmo = 1u << 11;
constexpr std::uint16_t kHitBoxes = (1u << 5) | (1u << 6) | (1u << 15);  // Attack, body and push.

constexpr std::uint32_t kButtonsPressed = 0x03004448u;  // New this frame.
constexpr std::uint32_t kButtonsRepeated = 0x03004450u;  // The same, and again while held.
constexpr int kButtonA = 0x01, kButtonB = 0x02, kButtonSelect = 0x04, kButtonStart = 0x08;
constexpr int kButtonRight = 0x10, kButtonLeft = 0x20, kButtonUp = 0x40, kButtonDown = 0x80;
constexpr int kButtonR = 0x100, kButtonL = 0x200;

constexpr std::uint32_t kGamePausing = 0x0300220Eu;  // The game's own pause menu is on, or
constexpr std::uint32_t kGamePauseAsked = 0x0300220Fu;  // about to be.

constexpr std::uint32_t kPlayerActor = 0x020048A0u;
constexpr std::uint32_t kActorState = 0x08u;
constexpr std::uint32_t kActorFlip = 0x27u;
constexpr std::uint32_t kActorBody = 0xA4u;
constexpr std::uint32_t kActorData = 0xCCu;
constexpr std::uint32_t kDataWeapon = 0x5Du;
constexpr std::uint8_t kOnGround = 0x80u;
constexpr std::uint32_t kBodyLocalX = 0x00u, kBodyLocalY = 0x04u, kBodySpeedX = 0x08u, kBodySpeedY = 0x0Cu;
constexpr std::uint32_t kBodyFixedX = 0x14u, kBodyFixedY = 0x18u;

constexpr std::uint32_t kFirstRegions = 0x03002BC0u;  // Of the first layer: tells levels apart.
constexpr std::uint32_t kGiveWeapon = 0x08012BD8u;  // (player, weapon)
constexpr std::uint32_t kFellInPit = 0x08016BB8u;
constexpr std::uint32_t kPlayerStanding = 0x080142F5u;
constexpr std::uint32_t kPitHeights = 0x03002270u;
constexpr std::uint32_t kWaysKnown = 0x080091F2u, kWays = 0x030022A8u, kWayNow = 0x030022A6u;  // As a part loads: its list of ways in, 16 bytes each, and which one.

// The game's camera, and its step counter, which goes up once for each step of its logic.
constexpr std::uint32_t kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
constexpr std::uint32_t kLogicSteps = 0x03002B00u;
constexpr std::uint32_t kCopySprites = 0x08000A74u;
constexpr std::uint32_t kBodyX = 0x16u, kBodyY = 0x1Au;

// The level manager keeps what it loaded at +6 and +7 of its data, and loads what these bytes say, unless the part is 0xFF.
constexpr std::uint32_t kManagerData = 0x020001CCu;
constexpr std::uint32_t kNextLevelWord = 0x03002288u;  // +2 mission, +3 part.
constexpr std::uint32_t kNextEntryWord = 0x0300228Cu;  // +3 which way in.
constexpr std::uint32_t kMissions = 0x083CD2D0u;  // To a mission, with a pointer to its parts at +4.
constexpr std::uint32_t kPartSize = 0x24u;
constexpr int kMissionCount = 6;
constexpr int kDungeon = 5;

// What the game's items give (0x080590EC on), in that order, and the big ones, from big_weapons.cpp. The rest of its table of 19 fire plain bullets, and no item gives them.
struct Weapon {
    int id;
    const char* name;
};
constexpr Weapon kWeapons[] = {
    {0, "PISTOL"},
    {5, "HEAVY MACHINE GUN"},
    {2, "SHOTGUN"},
    {3, "ROCKET LAUNCHER"},
    {4, "FLAME SHOT"},
    {6, "LASER SHOT"},
    {13, "IRON LIZARD"},
    {12, "ENEMY CHASER"},
    {15, "SUPER GRENADE"},
    {14, "DROP SHOT"},
    {10, "BIG MACHINE GUN"},
    {7, "BIG SHOTGUN"},
    {8, "BIG ROCKET LAUNCHER"},
    {9, "BIG FLAME SHOT"},
    {11, "BIG LASER SHOT"},
};
constexpr int kWeaponCount = static_cast<int>(sizeof(kWeapons) / sizeof(kWeapons[0]));

enum Line { kLineInvincible, kLineGrenades, kLineAmmo, kLineWeapon, kLineHitBoxes, kLineCards, kLineGoTo, kLineRoom, kItems };

// All 100 cards, by the game's bits: two for each, of which this one says you have it. Base Camp's Card menu then turns them on, as with those you find.
constexpr std::uint32_t kCardBits = 0x0200CD70u;
constexpr int kCardCount = 100;
bool g_cards_given = false;

void give_all_cards() {
    for (int card = 0; card < kCardCount; ++card) {
        const std::uint32_t where = kCardBits + static_cast<std::uint32_t>(card >> 3) * 2u, word = where & ~3u, shift = (where & 2u) * 8u;
        msa::write32(word, msa::read32(word) | 1u << (static_cast<std::uint32_t>(card & 7) * 2u + 1u + shift));
    }
    g_cards_given = true;
}

// After the game's missions in Go to come the test rooms, in test_rooms.cpp.
constexpr const char* kRoomNames[] = {"WEAPONS AND VEHICLES", "ENEMIES AND PALETTES", "SPRITES AND SHOTS", "UNDER WATER"};
constexpr int kRoomCount = static_cast<int>(sizeof(kRoomNames) / sizeof(kRoomNames[0]));
constexpr int kRoomWithNoCrowd = 4;

bool g_on = false;
bool g_open = false;
int g_line = 0;
int g_weapon = 0;  // In kWeapons.
int g_weapon_at_open = 0;
int g_mission = 0, g_part = 0;

// Only where the room has something to set.
int items_now() {
    return msa::room_now() != 0 && msa::room_now() != kRoomWithNoCrowd ? kItems : kItems - 1;
}

// The menu's picture, in the view's pixels. The font is 5x7 in a cell of 6x10.
constexpr int kColumns = 34, kRows = 12;
constexpr int kCellWidth = 6, kCellHeight = 10;
constexpr int kPanelWidth = kColumns * kCellWidth + 12, kPanelHeight = kRows * kCellHeight + 8;
constexpr int kPanelX = (320 - kPanelWidth) / 2, kPanelY = (224 - kPanelHeight) / 2;
constexpr std::uint16_t kColorPanel = 0x2843u, kColorBorder = 0x7FFFu, kColorText = 0x6318u, kColorChosen = 0x03FFu, kColorTitle = 0x7FFFu;

char g_text[kRows][kColumns + 1];
std::uint16_t g_row_color[kRows];

// Rows of each glyph, top first, with bit 4 as the leftmost pixel, from ' ' to 'Z'.
constexpr std::uint8_t kFont[][7] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},  // space
    {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04},  // !
    {0x0A, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00},  // "
    {0x0A, 0x1F, 0x0A, 0x0A, 0x0A, 0x1F, 0x0A},  // #
    {0x04, 0x0F, 0x14, 0x0E, 0x05, 0x1E, 0x04},  // $
    {0x19, 0x19, 0x02, 0x04, 0x08, 0x13, 0x13},  // %
    {0x08, 0x14, 0x14, 0x08, 0x15, 0x12, 0x0D},  // &
    {0x04, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00},  // '
    {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02},  // (
    {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08},  // )
    {0x00, 0x15, 0x0E, 0x1F, 0x0E, 0x15, 0x00},  // *
    {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00},  // +
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x08},  // ,
    {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00},  // -
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04},  // .
    {0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10},  // /
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E},  // 0
    {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},  // 1
    {0x0E, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1F},  // 2
    {0x0E, 0x11, 0x01, 0x06, 0x01, 0x11, 0x0E},  // 3
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02},  // 4
    {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},  // 5
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E},  // 6
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},  // 7
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E},  // 8
    {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},  // 9
    {0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00},  // :
    {0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x08},  // ;
    {0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02},  // <
    {0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00},  // =
    {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08},  // >
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04},  // ?
    {0x0E, 0x11, 0x17, 0x15, 0x17, 0x10, 0x0E},  // @
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},  // A
    {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E},  // B
    {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E},  // C
    {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E},  // D
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F},  // E
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10},  // F
    {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F},  // G
    {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},  // H
    {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E},  // I
    {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C},  // J
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11},  // K
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F},  // L
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11},  // M
    {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11},  // N
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},  // O
    {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10},  // P
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D},  // Q
    {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11},  // R
    {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E},  // S
    {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04},  // T
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},  // U
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04},  // V
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11},  // W
    {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11},  // X
    {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04},  // Y
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F},  // Z
};

std::uint16_t options() {
    return msa::read16(kDebugOptions);
}

void toggle_option(std::uint16_t option) {
    const std::uint32_t word = msa::read32(kDebugOptions);
    msa::write32(kDebugOptions, word ^ option);
}

void write_lines() {
    const std::uint16_t on = options();
    const auto item = [on](int line, const char* name, std::uint16_t option) {
        std::snprintf(g_text[line + 2], sizeof(g_text[line + 2]), "%c %-26s %3s", g_line == line ? '>' : ' ', name, (on & option) ? "ON" : "OFF");
        g_row_color[line + 2] = g_line == line ? kColorChosen : kColorText;
    };
    std::snprintf(g_text[0], sizeof(g_text[0]), "            TEST MENU");
    g_row_color[0] = kColorTitle;
    std::snprintf(g_text[1], sizeof(g_text[1]), "PAD: %s", g_host_pad_name[0] != '\0' ? g_host_pad_name : "NONE");
    for (char* letter = g_text[1]; *letter != '\0'; ++letter) *letter = static_cast<char>(std::toupper(static_cast<unsigned char>(*letter)));
    g_row_color[1] = kColorText;
    item(kLineInvincible, "INVINCIBLE", kInvincible);
    item(kLineGrenades, "INFINITE GRENADES", kInfiniteGrenades);
    item(kLineAmmo, "INFINITE AMMO", kInfiniteAmmo);
    std::snprintf(g_text[kLineWeapon + 2], sizeof(g_text[kLineWeapon + 2]), "%c WEAPON  < %s >", g_line == kLineWeapon ? '>' : ' ', kWeapons[g_weapon].name);
    g_row_color[kLineWeapon + 2] = g_line == kLineWeapon ? kColorChosen : kColorText;
    item(kLineHitBoxes, "HIT BOXES", kHitBoxes);
    // The same numbers as in MSA_WARP and CLAUDE.md, with the mission from 1. The last one has the name the game gives it.
    if (g_mission >= kMissionCount) {
        std::snprintf(g_text[kLineGoTo + 2], sizeof(g_text[kLineGoTo + 2]), "%c GO TO   < %s >", g_line == kLineGoTo ? '>' : ' ', kRoomNames[g_mission - kMissionCount]);
    } else if (g_mission == kDungeon) {
        std::snprintf(g_text[kLineGoTo + 2], sizeof(g_text[kLineGoTo + 2]), "%c GO TO   < DUNGEON PART %d >", g_line == kLineGoTo ? '>' : ' ', g_part);
    } else {
        std::snprintf(g_text[kLineGoTo + 2], sizeof(g_text[kLineGoTo + 2]), "%c GO TO   < MISSION %d PART %d >", g_line == kLineGoTo ? '>' : ' ', g_mission + 1, g_part);
    }
    g_row_color[kLineGoTo + 2] = g_line == kLineGoTo ? kColorChosen : kColorText;
    std::snprintf(g_text[kLineCards + 2], sizeof(g_text[kLineCards + 2]), "%c GET ALL THE CARDS %s", g_line == kLineCards ? '>' : ' ', g_cards_given ? "DONE" : "");
    g_row_color[kLineCards + 2] = g_line == kLineCards ? kColorChosen : kColorText;
    g_text[9][0] = '\0';
    if (items_now() == kItems) {
        std::snprintf(g_text[9], sizeof(g_text[9]), "%c ENEMIES AT ONCE  < %d >", g_line == kLineRoom ? '>' : ' ', msa::room_how_many());
        g_row_color[9] = g_line == kLineRoom ? kColorChosen : kColorText;
    }
    const char* help = "UP DOWN: CHOOSE  LEFT RIGHT: SET";
    const char* back = "SELECT: BACK TO THE GAME";
    if (g_line == kLineHitBoxes) help = "ATTACK RED BODY GREEN PUSH YELLOW";
    if (g_line == kLineGoTo) {
        help = "LEFT RIGHT: PART  L R: MISSION";
        back = "A: GO THERE  SELECT: BACK";
    }
    if (g_line == kLineRoom) {
        help = "LEFT RIGHT: ONE  L R: TEN";
        back = "A: TAKE THEM ALL AWAY";
    }
    if (g_line == kLineCards) help = "A: ON IN BASE CAMP, CARD MENU";
    std::snprintf(g_text[10], sizeof(g_text[10]), "%s", help);
    std::snprintf(g_text[11], sizeof(g_text[11]), "%s", back);
    g_row_color[10] = g_row_color[11] = kColorText;
}

// The game draws its debug boxes through 0x0805E98C(actor, box), as four sprites of a corner, all alike. It gets them here instead,
// to draw as outlines of a color for each kind. The callers tell the kind. A step's boxes show with its sprites, so at their copy.
struct HitBox {
    int left, top, right, bottom;
    std::uint16_t color;
};
constexpr std::uint32_t kAfterPushBox = 0x0805D799u, kAfterBodyBox = 0x0805E90Bu;
constexpr std::uint16_t kColorAttack = 0x001Fu, kColorBody = 0x03E0u, kColorPush = 0x03FFu;
constexpr int kMaxHitBoxes = 256;
// The original picture's place in this picture of the boxes, as it can be anywhere in the view.
constexpr int kBoxesLeft = 96, kBoxesTop = 80, kBoxesWidth = 448, kBoxesHeight = 336;
constexpr std::uint64_t kBoxesLast = 300u;  // Frames with no new step, as out of a level, until they go.

HitBox g_hit_boxes[kMaxHitBoxes];
int g_hit_box_count = 0;
int g_boxes_step = -1;
std::uint64_t g_boxes_frame = 0u, g_frame = 0u;
std::uint16_t g_box_pixels[kBoxesHeight][kBoxesWidth];

bool box_drawn(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    if (g_hit_box_count < kMaxHitBoxes) {
        const std::uint32_t actor = cpu->R[0], box = cpu->R[1];
        int x = static_cast<std::int16_t>(msa::read16(box)), y = static_cast<std::int16_t>(msa::read16(box + 2u));
        int width = static_cast<std::int16_t>(msa::read16(box + 4u)), height = static_cast<std::int16_t>(msa::read16(box + 6u));
        const std::uint8_t flip = msa::read8(actor + kActorFlip);
        if ((flip & 1u) != 0u) {
            x = -x;
            width = -width;
        }
        if ((flip & 2u) != 0u) {
            y = -y;
            height = -height;
        }
        const std::uint32_t body = msa::read32(actor + kActorBody);
        x += static_cast<std::int16_t>(msa::read16(body + kBodyX)) - static_cast<std::int16_t>(msa::read16(kCameraX));
        y += static_cast<std::int16_t>(msa::read16(body + kBodyY)) - static_cast<std::int16_t>(msa::read16(kCameraY));
        // Y grows up in the game: on the screen it is 160 minus that.
        const std::uint32_t after = cpu->R[14];
        g_hit_boxes[g_hit_box_count++] = {std::min(x, x + width), 160 - std::max(y, y + height), std::max(x, x + width), 160 - std::min(y, y + height),
                                          after == kAfterPushBox ? kColorPush : after == kAfterBodyBox ? kColorBody : kColorAttack};
    }
    msa::guest_return(cpu);
    return true;
}

void plot_box_pixel(int x, int y, std::uint16_t color) {
    const int column = x + kBoxesLeft, row = y + kBoxesTop;
    if (column >= 0 && row >= 0 && column < kBoxesWidth && row < kBoxesHeight) g_box_pixels[row][column] = color;
}

void sprites_copied(std::uint32_t) {
    if (!g_on) return;
    const int step = msa::read16(kLogicSteps);
    if (step == g_boxes_step) return;
    g_boxes_step = step;
    if (g_hit_box_count == 0) return;
    std::memset(g_box_pixels, 0, sizeof(g_box_pixels));
    for (int i = 0; i < g_hit_box_count; ++i) {
        const HitBox& box = g_hit_boxes[i];
        for (int x = box.left; x <= box.right; ++x) {
            plot_box_pixel(x, box.top, box.color);
            plot_box_pixel(x, box.bottom, box.color);
        }
        for (int y = box.top; y <= box.bottom; ++y) {
            plot_box_pixel(box.left, y, box.color);
            plot_box_pixel(box.right, y, box.color);
        }
    }
    g_hit_box_count = 0;
    g_boxes_frame = g_frame;
}

// A line of what a test room has in use, under the HUD, on a dark band.
int status_pixel(int view_x, int view_y, std::uint16_t* color) {
    constexpr int kStatusX = 2, kStatusY = 30;
    const char* text = msa::room_status();
    if (text == nullptr) return 0;
    const int column = view_x - kStatusX, row = view_y - kStatusY;
    if (column < 0 || row < 0 || row >= 8 || column / kCellWidth >= static_cast<int>(std::strlen(text))) return 0;
    *color = 0u;
    const int glyph = text[column / kCellWidth] - ' ', pixel_x = column % kCellWidth;
    if (row < 7 && pixel_x < 5 && glyph >= 0 && glyph < static_cast<int>(sizeof(kFont) / sizeof(kFont[0])) && ((kFont[glyph][row] >> (4 - pixel_x)) & 1u) != 0u) *color = kColorChosen;
    return 1;
}

int box_pixel(int x, int y, std::uint16_t* color) {
    const int column = x + kBoxesLeft, row = y + kBoxesTop;
    if (column < 0 || row < 0 || column >= kBoxesWidth || row >= kBoxesHeight || g_box_pixels[row][column] == 0u) return 0;
    *color = g_box_pixels[row][column];
    return 1;
}

// In the coordinates of the original picture, which sits anywhere inside the view.
int overlay_pixel(int x, int y, std::uint16_t* color) {
    const int panel_x = x + gba::g_ws_native_view_left - kPanelX;
    const int panel_y = y + gba::g_ws_native_view_top - kPanelY;
    if (!g_open || panel_x < 0 || panel_y < 0 || panel_x >= kPanelWidth || panel_y >= kPanelHeight) {
        if (status_pixel(x + gba::g_ws_native_view_left, y + gba::g_ws_native_view_top, color) != 0) return 1;
        return box_pixel(x, y, color);
    }
    *color = kColorPanel;
    if (panel_x == 0 || panel_y == 0 || panel_x == kPanelWidth - 1 || panel_y == kPanelHeight - 1) {
        *color = kColorBorder;
        return 1;
    }
    const int cell_x = (panel_x - 6) / kCellWidth, cell_y = (panel_y - 4) / kCellHeight;
    if (panel_x < 6 || panel_y < 4 || cell_x >= kColumns || cell_y >= kRows) return 1;
    const char* text = g_text[cell_y];
    if (cell_x >= static_cast<int>(std::strlen(text))) return 1;
    const int glyph = text[cell_x] - ' ';
    const int pixel_x = (panel_x - 6) % kCellWidth, pixel_y = (panel_y - 4) % kCellHeight;
    if (glyph < 0 || glyph >= static_cast<int>(sizeof(kFont) / sizeof(kFont[0])) || pixel_x >= 5 || pixel_y >= 7) return 1;
    if ((kFont[glyph][pixel_y] >> (4 - pixel_x)) & 1u) *color = g_row_color[cell_y];
    return 1;
}

int part_count(int mission) {
    if (mission >= kMissionCount) return 1;
    const std::uint32_t parts = msa::read32(msa::read32(kMissions + static_cast<std::uint32_t>(mission) * 4u) + 4u);
    int count = 0;
    while (msa::read16(parts + static_cast<std::uint32_t>(count) * kPartSize) != 0xFFFFu) ++count;
    return count;
}

void open_menu() {
    g_open = true;
    g_line = 0;
    const int weapon = msa::read8(msa::read32(kPlayerActor + kActorData) + kDataWeapon);
    g_weapon = 0;
    for (int i = 0; i < kWeaponCount; ++i)
        if (kWeapons[i].id == weapon) g_weapon = i;
    g_weapon_at_open = g_weapon;
    const std::uint32_t manager = msa::read32(kManagerData);
    g_mission = msa::read8(manager + 6u);
    g_part = msa::read8(manager + 7u);
    if (g_mission >= kMissionCount || g_part >= part_count(g_mission)) g_mission = g_part = 0;
    if (msa::room_now() != 0) {
        g_mission = kMissionCount + msa::room_now() - 1;
        g_part = 0;
    }
    write_lines();
}

void change_part(int change) {
    g_part += change;
    if (g_part < 0) {
        g_mission = (g_mission + kMissionCount + kRoomCount - 1) % (kMissionCount + kRoomCount);
        g_part = part_count(g_mission) - 1;
    } else if (g_part >= part_count(g_mission)) {
        g_mission = (g_mission + 1) % (kMissionCount + kRoomCount);
        g_part = 0;
    }
}

// What the game's ways out of a room do, through 0x08009734. From the first way in of that part.
bool g_level_asked = false;

// Where the manager goes next, once both can leave.
bool g_by_hand = false;  // The part that is loading was asked for here, and not by a way out.

void ask_for_part(std::uint32_t mission, std::uint32_t part) {
    msa::write32(kNextLevelWord, (msa::read32(kNextLevelWord) & 0xFFFFu) | mission << 16 | part << 24);
    msa::write32(kNextEntryWord, (msa::read32(kNextEntryWord) & 0x00FFFFFFu) | static_cast<std::uint32_t>(msa::way_by_hand(static_cast<int>(mission), static_cast<int>(part))) << 24);
    g_level_asked = true;
    msa::test_menu_used();
}

void ask_for_level() {
    const bool room = g_mission >= kMissionCount;
    msa::room_wanted(room ? g_mission - kMissionCount + 1 : 0);
    const msa::RoomPlace place = room ? msa::room_place(g_mission - kMissionCount + 1) : msa::RoomPlace{g_mission, g_part, 0};
    ask_for_part(static_cast<std::uint32_t>(place.mission), static_cast<std::uint32_t>(place.part));
}

// 0x08009944: whether both players can leave, which is what the manager waits for. Not in some vehicles, or dead.
bool players_can_leave(std::uint32_t, ArmCpuState* cpu) {
    if (!g_level_asked) return false;
    cpu->R[0] = 1u;
    msa::guest_return(cpu);
    return true;
}

void level_loading(std::uint32_t) {
    g_level_asked = false;
}

// The list of ways in is known, and the player is still where the part before had it, until that way places it. A way out of the new part that is there takes it
// at once, which the game's own ways do not have, as they lead where nothing is: so it is where the way in is from the start.
void ways_known(std::uint32_t) {
    if (!g_by_hand) return;
    g_by_hand = false;
    const std::uint32_t way = msa::read32(kWays) + msa::read8(kWayNow) * 16u, body = msa::read32(kPlayerActor + kActorBody);
    for (const std::uint32_t at : {0u, 0x14u, 0x1Cu}) {
        msa::write32(body + at, msa::read32(way) << 16);
        msa::write32(body + at + 4u, msa::read32(way + 4u) << 16);
    }
}

bool close_menu(ArmCpuState* cpu) {
    g_open = false;
    if (g_weapon != g_weapon_at_open) {
        // In place of the pause, as a call the main step made: whatever it returns only says whether to run a step.
        cpu->R[0] = 0u;
        cpu->R[1] = static_cast<std::uint32_t>(kWeapons[g_weapon].id);
        msa::test_menu_used();
        cpu->R[15] = kGiveWeapon;
        runtime_dispatch(kGiveWeapon);
        return true;
    }
    cpu->R[0] = 1u;
    msa::guest_return(cpu);
    return true;
}

// 0x08006418: the game's pause, once a frame in a level. Returning 0 holds the logic back and dims the picture.
bool pause_step(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    const int pressed = msa::read16(kButtonsPressed);
    if (!g_open) {
        if ((pressed & kButtonSelect) == 0 || gba::g_ws_tilemap_provider == nullptr ||
            msa::read8(kGamePausing) != 0u || msa::read8(kGamePauseAsked) != 0u)
            return false;
        open_menu();
    } else if ((pressed & (kButtonSelect | kButtonB | kButtonStart)) != 0) {
        return close_menu(cpu);
    } else if (g_line == kLineGoTo && (pressed & kButtonA) != 0) {
        ask_for_level();
        return close_menu(cpu);
    } else if (g_line == kLineRoom && (pressed & kButtonA) != 0) {
        msa::room_clear();
        return close_menu(cpu);
    } else if (g_line == kLineCards && (pressed & kButtonA) != 0) {
        give_all_cards();
        write_lines();
    } else {
        const int repeated = msa::read16(kButtonsRepeated);
        if ((repeated & kButtonUp) != 0) g_line = (g_line + items_now() - 1) % items_now();
        if ((repeated & kButtonDown) != 0) g_line = (g_line + 1) % items_now();
        const int change = ((repeated & kButtonRight) != 0 ? 1 : 0) - ((repeated & kButtonLeft) != 0 ? 1 : 0);
        if (g_line == kLineWeapon) {
            g_weapon = (g_weapon + change + kWeaponCount) % kWeaponCount;
        } else if (g_line == kLineGoTo) {
            change_part(change);
            if ((pressed & (kButtonL | kButtonR)) != 0) {
                g_mission = (g_mission + ((pressed & kButtonR) != 0 ? 1 : kMissionCount + kRoomCount - 1)) % (kMissionCount + kRoomCount);
                g_part = 0;
            }
        } else if (g_line == kLineRoom) {
            msa::room_change_how_many(change + ((pressed & kButtonR) != 0 ? 10 : 0) - ((pressed & kButtonL) != 0 ? 10 : 0));
        } else if (g_line == kLineCards) {
        } else if (change != 0 || (pressed & kButtonA) != 0) {
            toggle_option(g_line == kLineInvincible ? kInvincible : g_line == kLineGrenades ? kInfiniteGrenades : g_line == kLineAmmo ? kInfiniteAmmo : kHitBoxes);
        }
        write_lines();
    }
    cpu->R[0] = 0u;
    msa::guest_return(cpu);
    return true;
}

// The game's invincible option does not cover falling in a pit: back to the last ground, in the same level.
std::int32_t g_ground_x = 0, g_ground_y = 0;
std::uint32_t g_ground_regions = 0u;

bool fell_in_pit(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on || cpu->R[0] != kPlayerActor) return false;  // two_players.cpp's second one goes on as the game has it.
    const std::uint32_t regions = msa::read32(kFirstRegions);
    if ((options() & kInvincible) == 0u || g_ground_regions != regions) return false;
    const std::uint32_t body = msa::read32(kPlayerActor + kActorBody);
    msa::write32(body + kBodyLocalX, static_cast<std::uint32_t>(g_ground_x));
    msa::write32(body + kBodyFixedX, static_cast<std::uint32_t>(g_ground_x));
    msa::write32(body + kBodyLocalY, static_cast<std::uint32_t>(g_ground_y));
    msa::write32(body + kBodyFixedY, static_cast<std::uint32_t>(g_ground_y));
    msa::write32(body + kBodySpeedX, 0u);
    msa::write32(body + kBodySpeedY, 0u);
    msa::write32(kPlayerActor + kActorState, kPlayerStanding);
    msa::guest_return(cpu);
    return true;
}

// 0x08008C48(x): how low the player can go at x, from pairs of an x and a y.
int pit_height(int x) {
    std::uint32_t pair = msa::read32(kPitHeights);
    if (pair == 0u) return 0;
    while (x > static_cast<std::int16_t>(msa::read16(pair))) pair += 4u;
    return static_cast<std::int16_t>(msa::read16(pair + 2u));
}

void frame(const gbarecomp::ExtendedViewFrameInfo& info) {
    g_frame = info.frame_count;
    const bool boxes = (options() & kHitBoxes) != 0u;
    gba::g_ws_ui_pixel_provider = g_open || boxes || msa::room_status() != nullptr ? overlay_pixel : nullptr;
    if (!boxes) g_hit_box_count = 0;
    if (!boxes || g_frame - g_boxes_frame > kBoxesLast) std::memset(g_box_pixels, 0, sizeof(g_box_pixels));
    if ((options() & kInvincible) == 0u || (msa::read8(kPlayerActor + kActorFlip) & kOnGround) == 0u) return;
    const std::uint32_t body = msa::read32(kPlayerActor + kActorBody);
    if (body < 0x02000000u || body >= 0x02040000u) return;
    const std::int32_t x = static_cast<std::int32_t>(msa::read32(body + kBodyFixedX));
    const std::int32_t y = static_cast<std::int32_t>(msa::read32(body + kBodyFixedY));
    if ((y >> 16) <= pit_height(x >> 16)) return;
    g_ground_x = x;
    g_ground_y = y;
    g_ground_regions = msa::read32(kFirstRegions);
}

void comes_in(std::uint32_t) {
    if (g_on && g_cpu.R[0] == kPlayerActor) msa::first_needs_a_plane();
}
// With it off, what it had turned on goes off too, or the player would stay invincible with no way to change it.
void changed(bool on) {
    g_on = on;
    if (on) return;
    g_open = false;
    gba::g_ws_ui_pixel_provider = nullptr;
    msa::write32(kDebugOptions, msa::read32(kDebugOptions) & 0xFFFF0000u);
}

void install() {
    msa::replace("cheats_menu", 0x08006418u, pause_step);
    msa::replace("cheats_pit", kFellInPit, fell_in_pit);
    msa::replace("cheats_box", 0x0805E98Cu, box_drawn);
    msa::before(kCopySprites, sprites_copied);
    msa::replace("cheats_leave", 0x08009944u, players_can_leave);
    msa::before(0x08009090u, level_loading);
    msa::before(kWaysKnown, ways_known);
    msa::before(0x080137ECu, comes_in);
}

}  // namespace

int msa::way_by_hand(int mission, int part) {
    g_by_hand = true;
    // The first way into that room is under its floor, and the second one out of the level: the only two like that, and no way out leads to them. One falls into it.
    return mission == 5 && part == 43 ? 2 : 0;
}

void msa::go_to_part(int mission, int part) {
    room_wanted(0);
    ask_for_part(static_cast<std::uint32_t>(mission), static_cast<std::uint32_t>(part));
}

// On foot in the air battle a soldier never ends its walk in or lands, and it stands still for good, in the game too. Only Go to takes anyone there without a plane, so it comes with one, as 0x0800969C gives what a soldier carries to the next part.
void msa::first_needs_a_plane() {
    constexpr std::uint32_t kLevelManagerData = 0x020001CCu, kCarries = 0x03004490u, kGivesVehicle = 0x0800969Cu, kReturnsHere = 0xF0000001u;
    constexpr std::uint32_t kAirBattle = 48u, kPlane = 2u;
    if (msa::first_is_out() || msa::read16(msa::read32(msa::read32(kLevelManagerData)) + 2u) != kAirBattle || msa::read8(kCarries) != 0u) return;
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = 0u;
    g_cpu.R[1] = kPlane;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = kGivesVehicle;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(kGivesVehicle);
    runtime_call_cancel_return(kReturnsHere);
    g_cpu = saved;
    // That one fills in what a kind has, and not the kind (0x0801C414).
    msa::write32(kCarries, (msa::read32(kCarries) & ~0xFFu) | kPlane);
    msa::copter_is_for(0, false);
}

MSA_LIVE_FEATURE(cheats, "cheats", nullptr, install, frame, changed);
