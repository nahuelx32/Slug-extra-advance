// The game's menus in a new skin, at 320x224, with the Neo Geo's letters from the player's sheet (tools/sprite_art.py makes interface_art.bin from it), and the options menu,
// which has all that settings.ini has. The game's logic stays: its menus go on as always, with their cursors and their text, which are read from its memory, and a picture over
// the whole canvas takes the place of what it draws. File Select and Base Camp are made of the game's own pieces, its sprites, at other places, for a canvas 80 wider and 64
// taller, and the map of the missions, and a mission's picture are the game's picture in the frame of Base Camp's panel. Soldier Select and Mission Failed are the player's pictures of the whole screen. The pause, the options, the modes, the records and the cards are this file's own. While they are open the game gets no buttons, and it is told what was chosen as if
// its own button had been pressed. See CLAUDE.md, "The interface".
#include "mods.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "gba_bus.h"
#include "gba_io.h"
#include "gba_ppu.h"
#include "host_layer.h"
#include "host_mouse.h"
#include "runtime_bus_bridge.h"

// From the host: see patches/0008-controls-at-run-time.patch.
extern "C" {
extern int g_host_pad_family, g_host_pad_touched_last, g_host_menu_controls;
// The second player's KEYINPUT, active low, and the menus where it has its own controls (patches/0019-second-player-in-menus.patch).
extern unsigned g_host_keyinput2;
extern int g_host_menu_two;
// From patches/0018-window-mode.patch: the window's mode and size, -1 with no window, and what is asked of it.
extern int g_host_window_mode, g_host_window_scale, g_host_window_mode_asked, g_host_window_scale_asked;
extern int g_host_display_hz;  // The screen's rate, 0 when not known (patches/0023-presents-at-the-screens-rate.patch).
const char* host_menu_key(int which);
const char* host_menu_pad(int which);
const char* host_key_of(int bit);
const char* host_pad_of(int bit);
// From patches/0012-controls-for-each-player.patch: player 0 is the first one, 1 the second one.
const char* host_player_pad_of(int player, int bit);
// Each control's first and second key and button of a pad, by its KEYINPUT bit, 10 the switch, 11 and 12 the menus' OK and BACK. Setting one says 0 if it cannot be, as another
// control would have none, and the second one set again, or with no name, goes off.
const char* host_control_key(int player, int control, int slot);
const char* host_control_pad(int player, int control, int slot);
int host_set_control_key(int player, int control, int slot, const char* name);
int host_set_control_pad(int player, int control, int slot, const char* name);
const char* host_control_key_down(int player, int control, int slot);
const char* host_player_pad_down(int player);
const char* host_player_pad_down_for_start(int player);
int host_device(int player);
void host_set_device(int player, int device);
int host_pad_count();
const char* host_pad_name(int index);
int host_player_pad(int player, int two);
int host_pad_family_at(int index);
int host_key_held(const char* name);
}

namespace {

constexpr int kWidth = 320, kHeight = 224;
constexpr std::uint16_t kDraws = 0x8000u;

constexpr int kA = 0x01, kB = 0x02, kStart = 0x08, kRight = 0x10, kLeft = 0x20, kUp = 0x40, kDown = 0x80;
constexpr int kDirections = kRight | kLeft | kUp | kDown;
constexpr int kR = 0x100, kL = 0x200;
constexpr int kBitA = 0, kBitB = 1, kBitStart = 3, kBitRight = 4, kBitLeft = 5, kBitUp = 6, kBitDown = 7, kBitR = 8, kBitL = 9, kBitSwitch = 10;  // Of the same buttons, in KEYINPUT, and the one more that keybinds.ini has.
constexpr int kRepeatFirst = 20, kRepeatEvery = 6;  // In frames, for what is held.

constexpr std::uint32_t kReadButtons = 0x08002FD0u, kNewButtons = 0x03004448u, kHeldButtons = 0x0300444Cu, kRepeatedButtons = 0x03004450u;
constexpr std::uint32_t kSendPalettes = 0x08003B64u, kFade = 0x030020B0u;  // See scenery.cpp.

// The level manager's state, free outside the levels. An actor runs each menu, by states in these places of the code. It is the first of the pool from a new start, and any other after a mission. See CLAUDE.md.
constexpr std::uint32_t kManagerState = 0x02000108u, kFreeActor = 0x080040A9u;
constexpr std::uint32_t kPool = 0x02004AE0u, kPoolSize = 128u, kActorSize = 0xD0u, kActorState = 8u, kActorData = 0xCCu;
constexpr std::uint32_t kFileSelectFirst = 0x08026800u, kFileSelectEnd = 0x08027400u, kDifficulty = 0x08026951u;
constexpr std::uint32_t kFileList = 0x08026B55u;  // File Select with its files, Option, Delete and Copy to choose from.
constexpr std::uint32_t kBaseCampFirst = 0x08025300u, kBaseCampEnd = 0x08025500u;
constexpr std::uint32_t kSoldierSelectFirst = 0x08024800u, kSoldierSelectEnd = 0x08025000u;
constexpr std::uint32_t kTitle = 0x08004D79u, kMissionFailedMenu = 0x080058E5u;
constexpr std::uint32_t kMissionFailedActor = 0x020047C0u;  // Out of the pool, seen by finding that state in memory.
// That actor runs the scenes, one after the other, and its state says which: File Select, Base Camp, the map of the missions, a mission's picture and its letters.
constexpr std::uint32_t kSceneActor = kMissionFailedActor;
constexpr std::uint32_t kSceneFiles = 0x08004FD9u, kSceneFilesEnd = 0x0800500Du, kSceneCamp = 0x08005159u, kSceneCampEnd = 0x08005185u;
constexpr std::uint32_t kSceneMapStart = 0x080051C1u;  // Two frames, and the map is on screen in the second one, with no fade.
constexpr std::uint32_t kSceneMap = 0x08005205u, kSceneMapEnd = 0x08005231u, kSceneMissionFirst = 0x0800526Du, kSceneMissionLast = 0x0800535Du;
constexpr std::uint32_t kSceneFailed = 0x080058A9u, kSceneFailedEnd = 0x08005965u;  // Mission Failed as its letters come, before its menu, and on its way out.
// The ending and the staff roll, scene 5, after Mission 5's tally: a fade, their start with song 15, all of their pictures and the roll in one state,
// with song 16 from its actor, and the way out to Base Camp. Seen in the states of the player's game that got there.
constexpr std::uint32_t kSceneEndingFirst = 0x080059A9u, kSceneEndingLast = 0x08005A79u;
// A menu's actor on its way out, as the screen fades: the same state for all of them, among Soldier Select's.
constexpr std::uint32_t kMenuLeaves = 0x080248F1u;
// In the data of that actor.
constexpr std::uint32_t kFileCursor = 8u, kDifficultyCursor = 0x17u, kCampCursor = 0xCu, kFailedCursor = 0xEu;
constexpr int kFileOption = 3, kFileDelete = 4, kFileCopy = 5;
// What opens beside Base Camp's list, by the state of its actor. The cursor is in that actor's data. The game's list of cards (0x08025CAD, and 0x08025E25 with one open) has this port's in
// its place.
constexpr std::uint32_t kPrisonerList = 0x08025F15u, kSavePrompt = 0x08026029u, kQuitPrompt = 0x080261E5u, kProceedPrompt = 0x08025BC1u;
constexpr std::uint32_t kPromptCursor = 8u;
constexpr int kListRows[] = {3, 6, 9, 12, 15};  // On the game's layer: a number, and on the next one its name, if it is owned.
// The game's B button auto fire, 1 for on. It clears it at boot and never saves it, and only File Select's OPTION row changes it, with LEFT and RIGHT, in this step of its rows.
constexpr std::uint32_t kAutoFire = 0x030019A8u, kFileRows = 0x08026C6Cu;

// The game's pause: see 0x08006418 in CLAUDE.md.
constexpr std::uint32_t kPaused = 0x0300220Eu, kPauseCursor = 0x03002216u, kPauseRedraw = 0x03002217u;
constexpr std::uint32_t kPauseRuns = 0x0800653Cu, kPauseWindow = 0x08006498u;

void write_byte(std::uint32_t addr, std::uint32_t value) {
    const std::uint32_t word = addr & ~3u, shift = (addr & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

constexpr std::uint16_t rgb(unsigned code) {
    return static_cast<std::uint16_t>(kDraws | ((code >> 19) & 31u) | ((code >> 11) & 31u) << 5 | ((code >> 3) & 31u) << 10);
}

// Other colors for the letters: selected, in the arcade's own, and off. The left side has what the sheet's fonts use.
struct Recolor {
    unsigned from, to;
};
constexpr Recolor kToYellow[] = {{0xA098F8u, 0xF8B800u}, {0xB8B0F8u, 0xF8D800u}, {0xD0D0F8u, 0xF8F800u}, {0xE8E8F8u, 0xF8F878u}, {0x8880F8u, 0xF89800u}, {0x7060F8u, 0xF87800u},
                                 {0x586088u, 0xEF7300u}, {0x8088B0u, 0xF89000u}, {0x98A0C8u, 0xF8A820u}, {0xB0B8E0u, 0xF8D048u}, {0xD8D8F8u, 0xF8F898u}};
constexpr Recolor kToGray[] = {{0xF8F8F8u, 0xC0C0C0u}, {0xA098F8u, 0x606060u}, {0xB8B0F8u, 0x787878u}, {0xD0D0F8u, 0x909090u}, {0xE8E8F8u, 0xA8A8A8u}, {0x8880F8u, 0x505050u}, {0x7060F8u, 0x484848u},
                               {0x586088u, 0x404040u}, {0x8088B0u, 0x585858u}, {0x98A0C8u, 0x707070u}, {0xB0B8E0u, 0x888888u}, {0xD8D8F8u, 0xA0A0A0u}};

constexpr Recolor kToGreen[] = {{0xF8F8F8u, 0xE0F8D8u}, {0xA098F8u, 0x38B038u}, {0xB8B0F8u, 0x58C850u}, {0xD0D0F8u, 0x80E070u}, {0xE8E8F8u, 0xB0F0A0u}, {0x8880F8u, 0x289828u}, {0x7060F8u, 0x208020u},
                                {0x586088u, 0x188018u}, {0x8088B0u, 0x38A030u}, {0x98A0C8u, 0x50C048u}, {0xB0B8E0u, 0x78D868u}, {0xD8D8F8u, 0xA8F098u}};
constexpr Recolor kToRed[] = {{0xF8F8F8u, 0xF8D8D0u}, {0xA098F8u, 0xC83020u}, {0xB8B0F8u, 0xE04830u}, {0xD0D0F8u, 0xF07058u}, {0xE8E8F8u, 0xF8A890u}, {0x8880F8u, 0xA82018u}, {0x7060F8u, 0x901010u},
                              {0x586088u, 0x901808u}, {0x8088B0u, 0xB83020u}, {0x98A0C8u, 0xD84830u}, {0xB0B8E0u, 0xF07050u}, {0xD8D8F8u, 0xF8A088u}};

constexpr Recolor kWhiteToYellow[] = {{0xF8F8F8u, 0xF8D800u}};

using Colors = std::vector<std::uint16_t>;
Colors g_yellow, g_gray, g_white_yellow, g_green, g_red;

struct Font {
    int width = 0, height = 0;
    std::vector<std::uint16_t> pixels;
    const std::uint16_t* letter(unsigned char code) const {
        if (code < 0x20u || code >= 0x80u) code = 0x20u;
        return pixels.data() + static_cast<std::size_t>(code - 0x20u) * width * height;
    }
};

Font g_small, g_tall, g_big, g_border, g_icons;
const Font* g_white = &g_small;  // The sheet's plain white letters, 8 by 8, as the game's own are: for what is written on the game's art.
// Sets for other features, as score.cpp's, by their names.
std::map<std::string, Font> g_other_sets;
bool g_art = false;

std::uint16_t g_picture[kHeight][kWidth];
bool g_showing = false, g_use_fade = false;
int g_key = 0;  // Where the picture goes among the game's layers. 0 is in front of all.
constexpr int kKeyOverTheBack = 512;  // Over the art at the back of a menu, and under its sprites and text.
constexpr int kKeyBehindAll = 768;
std::uint16_t g_levels[3][32];
bool g_faded = false;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

// ----- Drawing at the window's own size, on the layer of patches/0030-pictures-at-the-windows-size.patch: for what is shown at another size than its picture's. On the canvas, of
// 320 by 224, a card at half its size keeps a quarter of its pixels, while on a screen of 1440 rows it has 200 by 250 for them all. Pixel art stays pixel art. The layer goes over the
// canvas, places on it are the canvas's, and not only whole ones, and with no window that has it, as in tests, all goes to the canvas as before.

bool g_to_layer = false;  // What fill and draw_cell draw goes there too, in place of the canvas: for what goes over something that is there.
std::deque<std::vector<std::uint32_t>> g_layer_pixels;  // They stay where they are.

bool has_layer() { return g_host_layer_ready != 0; }

// Whether letters can be smaller than they are there and still be read: with less of the window for each pixel of the canvas they would smudge.
bool has_fine_layer() { return has_layer() && g_host_layer.scale >= 3.0f; }

// While one of these is there, what fill and draw_cell are given is from a place of the canvas, and on the layer at another size around it.
double g_from_x = 0.0, g_from_y = 0.0, g_size = 1.0;
struct Placed {
    const double x = g_from_x, y = g_from_y, size = g_size;
    Placed(double to_x, double to_y, double at_size) {
        g_from_x = to_x;
        g_from_y = to_y;
        g_size = at_size;
    }
    ~Placed() {
        g_from_x = x;
        g_from_y = y;
        g_size = size;
    }
    Placed(const Placed&) = delete;
    Placed& operator=(const Placed&) = delete;
};

std::uint32_t layer_color(unsigned code, unsigned alpha = 255u) {
    const auto whole = [](unsigned level) { return level << 3 | level >> 2; };
    return alpha << 24 | whole(code & 31u) << 16 | whole(code >> 5 & 31u) << 8 | whole(code >> 10 & 31u);
}

// A picture of the art file or one made here, once: its number there. They have to stay as they are.
int layer_picture(const std::uint16_t* cell, int width, int height, const Colors* colors = nullptr) {
    static std::map<std::pair<const std::uint16_t*, const Colors*>, int> known;
    const auto [found, added] = known.try_emplace({cell, colors}, static_cast<int>(g_host_layer.pictures.size()));
    if (added) {
        std::vector<std::uint32_t>& pixels = g_layer_pixels.emplace_back(static_cast<std::size_t>(width) * height);
        for (std::size_t i = 0u; i < pixels.size(); ++i) {
            if (cell[i] & kDraws) pixels[i] = layer_color(colors ? (*colors)[cell[i] & 0x7FFFu] : cell[i]);
        }
        g_host_layer.pictures.push_back({pixels.data(), width, height, 0u});
    }
    return found->second;
}

// All of a picture, or what of it falls between two rows of the canvas.
void layer_put(int picture, double x, double y, double width, double height, unsigned alpha = 255u, double top = 0.0, double bottom = kHeight) {
    const HostLayerPicture& of = g_host_layer.pictures[static_cast<std::size_t>(picture)];
    const double first = std::max(y, top), last = std::min(y + height, bottom), rows = of.height / height;
    if (last <= first || width <= 0.0) return;
    g_host_layer.pieces.push_back({picture, 0.0f, static_cast<float>((first - y) * rows), static_cast<float>(of.width), static_cast<float>((last - first) * rows), static_cast<float>(x),
                                   static_cast<float>(first), static_cast<float>(width), static_cast<float>(last - first), alpha << 24 | 0xFFFFFFu, false});
}

void layer_fill(double x, double y, double width, double height, std::uint32_t color) {
    g_host_layer.pieces.push_back({-1, 0.0f, 0.0f, 0.0f, 0.0f, static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), color, false});
}

// ----- Moving, the player's wish of 2026-12-27: each menu puts itself together as it opens, as plates of metal that slide in from the sides of the picture and hit one another, with
// sparks, and then its rows one after another, and comes apart as it closes. All of it on the layer, at places that are no whole pixels, so with no window that has it, or with the
// feature menu_motion off, the menus come and go at once, as before. Only pictures: the game's steps, its fades and its buttons are what they were, and a menu takes the player's
// buttons from its first frame, however far it is.
//
// What is drawn while a Moving is there goes along with it. On the layer those are its pieces; what a menu draws on the canvas goes to a plane, a canvas apart, and from there to the
// layer, while its screen moves (g_on_planes), and to the canvas as always once all is in its place. A slab is a part of the picture that goes by a way of its own.

std::uint16_t (*g_canvas)[kWidth] = g_picture;  // Where the drawing below goes: the canvas, or a plane.
constexpr std::uint16_t kShade = 1u;            // On a plane, black that is seen through.

enum class Ease { Settle, Slam, Pop };  // Slower and slower; faster and faster until it hits, with a small jump back; past its place and back.
struct Way {
    double x = 0.0, y = 0.0, wide = 1.0, tall = 1.0, alpha = 1.0;  // Where it starts: how far from its place, at what size around its middle, and how much of it shows.
    double at = 0.0, frames = 10.0;                                // When it goes, by its clock, and for how long.
    Ease ease = Ease::Settle;
};
struct Slab {
    double left, top, width, height;
    Way way;
};
constexpr double kHitsAt = 0.72;  // Of a Slam's time.
double hits(const Way& way) { return way.at + way.frames * kHitsAt; }

constexpr int kBuilt = 10000;
unsigned g_ticks = 0;       // Frames, for what blinks and the signs.
int g_clock = kBuilt;       // Frames since the screen that is there came, or kBuilt if it was there from before.
double g_leaves = 0.0;      // How far it is on its way out, 0 to 1.
bool g_still = false;       // For a screen that is drawn behind another one: nothing of it moves.
bool g_on_planes = false;   // What is a screen of the game's, on the canvas, goes by planes for now.
bool g_own_screen = false;  // The screen is one of this port's own, which draws on the layer by itself.
bool g_over_another = false;  // It comes over another one, or leaves it: that one is on the canvas, or under it on the layer.
double g_shake_x = 0.0, g_shake_y = 0.0;
bool g_said = true;    // The title's voice has been heard, or the title was there from before.
bool g_struck = true;  // The plates of the screen that is there have been heard, or it was there from before.
bool g_title_there = false;

bool motion_on() { return has_layer() && msa::feature_on("menu_motion"); }

void tick(int& clock) {
    if (clock < kBuilt) ++clock;
}

// How much of its way something has left: 1 where it starts, 0 at its place. A screen that leaves goes the same ways back, all quicker: what is written on it first, as it goes out, and
// then its plates, the last one that came before the others.
double way_left(const Way& way, double clock) {
    const double done = std::clamp((clock - way.at) / way.frames, 0.0, 1.0), rest = 1.0 - done;
    double left = rest * rest * rest;
    if (way.ease == Ease::Slam) left = done < kHitsAt ? 1.0 - (done / kHitsAt) * (done / kHitsAt) : 0.04 * std::sin(3.14159265358979 * (done - kHitsAt) / (1.0 - kHitsAt));
    if (way.ease == Ease::Pop) left = rest * rest * (2.7 * rest - 1.7);
    if (g_leaves > 0.0) {
        const double starts = way.alpha == 0.0 ? 0.0 : 0.3 * (1.0 - std::min(way.at, 30.0) / 30.0), gone = std::clamp((g_leaves - starts) / (way.alpha == 0.0 ? 0.45 : 0.7), 0.0, 1.0);
        left = std::max(left, gone * gone);
    }
    return left;
}

void go_along(HostLayerPiece& piece, const Way& way, double left, double middle_x, double middle_y) {
    const double wide = std::max(0.0, 1.0 + (way.wide - 1.0) * left), tall = std::max(0.0, 1.0 + (way.tall - 1.0) * left);
    piece.x = static_cast<float>(middle_x + (piece.x - middle_x) * wide + way.x * left);
    piece.y = static_cast<float>(middle_y + (piece.y - middle_y) * tall + way.y * left);
    piece.width = static_cast<float>(piece.width * wide);
    piece.height = static_cast<float>(piece.height * tall);
    const double shows = 1.0 - (1.0 - way.alpha) * std::clamp(left, 0.0, 1.0);
    piece.color = (piece.color & 0xFFFFFFu) | static_cast<std::uint32_t>(std::lround((piece.color >> 24) * shows)) << 24;
}

// Only what of a piece is inside a box, and whether there is any.
bool cut_piece(HostLayerPiece& piece, double left, double top, double right, double bottom) {
    if (piece.x >= left && piece.y >= top && piece.x + piece.width <= right && piece.y + piece.height <= bottom) return true;
    const double x0 = std::max<double>(piece.x, left), y0 = std::max<double>(piece.y, top), x1 = std::min<double>(piece.x + piece.width, right), y1 = std::min<double>(piece.y + piece.height, bottom);
    if (x1 - x0 < 0.001 || y1 - y0 < 0.001) return false;
    if (piece.picture >= 0) {
        const double across = piece.from_width / piece.width, down = piece.from_height / piece.height;
        piece.from_x += static_cast<float>((x0 - piece.x) * across);
        piece.from_y += static_cast<float>((y0 - piece.y) * down);
        piece.from_width = static_cast<float>((x1 - x0) * across);
        piece.from_height = static_cast<float>((y1 - y0) * down);
        // SDL draws nothing of a whole call if a place in it is past its texture, and what is cut can be, by a millionth.
        const HostLayerPicture& of = g_host_layer.pictures[static_cast<std::size_t>(piece.picture)];
        const auto keep_in = [](float& from, float& length, float whole) {
            from = std::clamp(from, 0.0f, whole);
            while (from + length > whole) length = std::nextafter(std::min(length, whole - from), 0.0f);
        };
        keep_in(piece.from_x, piece.from_width, static_cast<float>(of.width));
        keep_in(piece.from_y, piece.from_height, static_cast<float>(of.height));
    }
    piece.x = static_cast<float>(x0);
    piece.y = static_cast<float>(y0);
    piece.width = static_cast<float>(x1 - x0);
    piece.height = static_cast<float>(y1 - y0);
    return true;
}

// What is drawn on the layer while it is there shows only inside a box, as what goes to its place in a frame from behind its side.
struct Clipped {
    const std::size_t start = g_host_layer.pieces.size();
    const double left, top, right, bottom;
    Clipped(double from_x, double from_y, double to_x, double to_y) : left(from_x), top(from_y), right(to_x), bottom(to_y) {}
    ~Clipped() {
        auto& pieces = g_host_layer.pieces;
        std::size_t kept = start;
        for (std::size_t i = start; i < pieces.size(); ++i) {
            HostLayerPiece piece = pieces[i];
            if (cut_piece(piece, left, top, right, bottom)) pieces[kept++] = piece;
        }
        pieces.resize(kept);
    }
    Clipped(const Clipped&) = delete;
    Clipped& operator=(const Clipped&) = delete;
};

// A plane's picture on the layer is only as large as what there is on it, and is made again only when that changes: most of them do not while they move.
struct Plane {
    std::uint16_t canvas[kHeight][kWidth];
    std::vector<std::uint32_t> pixels = std::vector<std::uint32_t>(static_cast<std::size_t>(kWidth) * kHeight), made;
    int picture = -1;
};
std::deque<Plane> g_planes;
std::size_t g_planes_used = 0u;

Plane& next_plane() {
    if (g_planes_used == g_planes.size()) g_planes.emplace_back();
    Plane& plane = g_planes[g_planes_used++];
    std::fill(&plane.canvas[0][0], &plane.canvas[0][0] + kWidth * kHeight, static_cast<std::uint16_t>(0u));
    return plane;
}

void put_plane(Plane& plane) {
    int left = kWidth, top = kHeight, right = 0, bottom = 0;
    for (int y = 0; y < kHeight; ++y) {
        const std::uint16_t* row = plane.canvas[y];
        int first = 0, last = kWidth - 1;
        while (first < kWidth && row[first] == 0u) ++first;
        if (first == kWidth) continue;
        while (row[last] == 0u) --last;
        left = std::min(left, first);
        right = std::max(right, last + 1);
        top = std::min(top, y);
        bottom = y + 1;
    }
    if (right <= left) return;
    const int width = right - left, height = bottom - top;
    std::vector<std::uint32_t>& made = plane.made;
    made.resize(static_cast<std::size_t>(width) * height);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const std::uint16_t code = plane.canvas[top + y][left + x];
            made[static_cast<std::size_t>(y) * width + x] = (code & kDraws) ? layer_color(code) : code == kShade ? 0xB0000000u : 0u;
        }
    }
    if (plane.picture < 0) {
        plane.picture = static_cast<int>(g_host_layer.pictures.size());
        g_host_layer.pictures.push_back({plane.pixels.data(), 0, 0, 0u});
    }
    HostLayerPicture& picture = g_host_layer.pictures[static_cast<std::size_t>(plane.picture)];
    if (picture.width != width || picture.height != height || !std::equal(made.begin(), made.end(), plane.pixels.begin())) {
        std::copy(made.begin(), made.end(), plane.pixels.begin());
        picture.width = width;
        picture.height = height;
        ++picture.version;
    }
    layer_put(plane.picture, left, top, width, height);
}

class Moving {
  public:
    // All of it by one way, around a middle.
    Moving(const Way& way, double clock, double middle_x = kWidth / 2.0, double middle_y = kHeight / 2.0, bool on_the_layer = false)
        : clock_(clock), middle_x_(middle_x), middle_y_(middle_y), whole_(true) {
        slabs_.push_back({0, 0, 0, 0, way});
        begin(on_the_layer);
    }
    // In slabs, each around its own. With on_the_layer it goes there also when it is still, as for what shakes.
    Moving(std::vector<Slab> slabs, double clock, bool on_the_layer = false) : slabs_(std::move(slabs)), clock_(clock) { begin(on_the_layer); }
    Moving(const Moving&) = delete;
    Moving& operator=(const Moving&) = delete;
    ~Moving() {
        if (!moves_) return;
        if (plane_ != nullptr) {
            g_canvas = before_;
            put_plane(*plane_);
        }
        auto& pieces = g_host_layer.pieces;
        const std::vector<HostLayerPiece> drawn(pieces.begin() + static_cast<std::ptrdiff_t>(start_), pieces.end());
        pieces.resize(start_);
        for (const Slab& slab : slabs_) {
            const double left = way_left(slab.way, clock_), x = whole_ ? middle_x_ : slab.left + slab.width / 2.0, y = whole_ ? middle_y_ : slab.top + slab.height / 2.0;
            for (HostLayerPiece piece : drawn) {
                if (!whole_ && !cut_piece(piece, slab.left, slab.top, slab.left + slab.width, slab.top + slab.height)) continue;
                go_along(piece, slab.way, left, x, y);
                if (piece.width > 0.0f && piece.height > 0.0f && (piece.color >> 24) != 0u) pieces.push_back(piece);
            }
        }
    }

  private:
    void begin(bool on_the_layer) {
        if (g_still || !motion_on()) return;
        moves_ = on_the_layer || g_leaves > 0.0 || (g_on_planes && !g_own_screen);
        for (const Slab& slab : slabs_) moves_ = moves_ || clock_ < slab.way.at + slab.way.frames;
        if (!moves_) return;
        start_ = g_host_layer.pieces.size();
        if (g_own_screen) return;
        plane_ = &next_plane();
        before_ = g_canvas;
        g_canvas = plane_->canvas;
    }
    std::vector<Slab> slabs_;
    double clock_ = 0.0, middle_x_ = 0.0, middle_y_ = 0.0;
    bool whole_ = false, moves_ = false;
    std::size_t start_ = 0u;
    Plane* plane_ = nullptr;
    std::uint16_t (*before_)[kWidth] = nullptr;
};

double by_chance(unsigned seed) {
    seed = (seed ^ 61u) ^ (seed >> 16);
    seed *= 9u;
    seed ^= seed >> 4;
    seed *= 0x27D4EB2Du;
    return ((seed ^ (seed >> 15)) & 0xFFFFu) / 65536.0;
}

// The player's sounds: one for each screen, as the first of its plates hits, at a frame of a clock, and the title's own, for the title alone, as its metal lands with the flash.
void strikes(double at, double force = 1.0, double clock = g_clock) {
    const double t = clock - at;
    if (g_struck || g_still || g_leaves > 0.0 || t < 0.0 || t >= 1.0 || !motion_on() || (g_title_there && force <= 1.0)) return;
    g_struck = true;
    msa::play_sound(g_title_there ? "title hits" : "menu hits", true);
}

// The voice that says the game's name, as the letters of the logo have just landed, also with the menus still.
void title_says_its_name() {
    constexpr double kSaysAt = 29.0;
    if (g_said || g_still || g_leaves > 0.0 || g_clock < kSaysAt) return;
    g_said = true;
    msa::play_sound("title voice", true);
}

// Two plates meet, at a frame of a clock: light along where they do, sparks that fly from there and fall, and a shake of all that is on the layer.
void plates_meet(double at, double x0, double y0, double x1, double y1, double force = 1.0, double clock = g_clock) {
    const double t = clock - at;
    if (g_still || g_leaves > 0.0 || t < 0.0 || t >= 22.0 || !motion_on()) return;
    strikes(at, force, clock);
    const bool upright = std::abs(x1 - x0) < std::abs(y1 - y0);
    const int turn = static_cast<int>(t);
    const double shake = 2.2 * force * std::exp(-0.32 * t) * (turn % 2 != 0 ? -1.0 : 1.0);
    (upright ? g_shake_x : g_shake_y) += shake;
    (upright ? g_shake_y : g_shake_x) += shake * 0.4;
    if (t < 7.0) {
        const double left = 1.0 - t / 7.0, thick = 1.0 + 5.0 * force * left;
        for (int i = 0; i < 2; ++i) {
            const double wide = i == 0 ? thick : thick / 3.0;
            HostLayerPiece light;
            light.x = static_cast<float>(std::min(x0, x1) - (upright ? wide / 2.0 : 0.0));
            light.y = static_cast<float>(std::min(y0, y1) - (upright ? 0.0 : wide / 2.0));
            light.width = static_cast<float>(upright ? wide : std::abs(x1 - x0));
            light.height = static_cast<float>(upright ? std::abs(y1 - y0) : wide);
            light.color = static_cast<std::uint32_t>(std::lround(110.0 * left * std::min(force, 1.0))) << 24 | 0xFFD890u;
            light.adds = true;
            g_host_layer.pieces.push_back(light);
        }
    }
    const int sparks = static_cast<int>(26 * force);
    for (int i = 0; i < sparks; ++i) {
        const unsigned seed = static_cast<unsigned>(i * 7 + static_cast<int>(at * 13.0) + static_cast<int>(x0 + 3.0 * y0) * 31);
        const double life = 9.0 + 12.0 * by_chance(seed), old = t / life;
        if (old >= 1.0) continue;
        const double along = by_chance(seed + 1u), way = 6.2831853 * by_chance(seed + 2u), speed = 0.8 + 3.4 * by_chance(seed + 3u) * force;
        const double slowed = (1.0 - std::exp(-0.13 * t)) / 0.13, size = 1.5 * (1.0 - old) + 0.4;
        const double x = x0 + (x1 - x0) * along + std::cos(way) * speed * slowed, y = y0 + (y1 - y0) * along + std::sin(way) * speed * 0.8 * slowed + 0.075 * t * t;
        const std::uint32_t color = old < 0.25 ? 0xFFF4C0u : old < 0.55 ? 0xFFB030u : 0xE05010u;
        HostLayerPiece spark;
        spark.x = static_cast<float>(x - size / 2.0);
        spark.y = static_cast<float>(y - size / 2.0);
        spark.width = spark.height = static_cast<float>(size);
        spark.color = static_cast<std::uint32_t>(std::lround(255.0 * (1.0 - old * old))) << 24 | color;
        spark.adds = true;
        g_host_layer.pieces.push_back(spark);
    }
}

// A band of light that crosses a picture that is on the layer, leaning, as over metal: its own pixels once more, added. How far it is goes from 0 to 1.
void light_crosses(int picture, double x, double y, double width, double height, double far, double band = 26.0, unsigned strength = 0x60u) {
    if (far <= 0.0 || far >= 1.0) return;
    const HostLayerPicture& of = g_host_layer.pictures[static_cast<std::size_t>(picture)];
    const double across = of.width / width, down = of.height / height, lean = 0.5, start = -band + far * (width + height * lean + band);
    const int rows = static_cast<int>(height);
    for (int row = 0; row < rows; ++row) {
        const double from = std::clamp(start - row * lean, 0.0, width), to = std::clamp(start - row * lean + band, 0.0, width);
        if (to <= from) continue;
        g_host_layer.pieces.push_back({picture, static_cast<float>(from * across), static_cast<float>(row * down), static_cast<float>((to - from) * across), static_cast<float>(down),
                                       static_cast<float>(x + from), static_cast<float>(y + row), static_cast<float>(to - from), 1.0f, strength << 24 | 0xFFFFFFu, true});
    }
}

// A value on its way to another: some of what is left at each frame, or all at once with nothing to move.
void glide(double& now, double to, double part = 0.38) {
    now += (to - now) * part;
    if (std::abs(to - now) < 0.01 || !motion_on()) now = to;
}

// At the end of a frame: the shake, and nothing past the canvas, which would show over what is around the game's picture. Also with nothing on its way
// in, as the results' cube is wider than the canvas seen by its edge.
void finish_moving() {
    const double grown = 1.0 + (std::abs(g_shake_x) + std::abs(g_shake_y)) * 2.0 / kHeight;
    auto& pieces = g_host_layer.pieces;
    std::size_t kept = 0u;
    for (std::size_t i = 0u; i < pieces.size(); ++i) {
        HostLayerPiece piece = pieces[i];
        if (grown > 1.0) {
            piece.x = static_cast<float>(kWidth / 2.0 + (piece.x - kWidth / 2.0) * grown + g_shake_x);
            piece.y = static_cast<float>(kHeight / 2.0 + (piece.y - kHeight / 2.0) * grown + g_shake_y);
            piece.width = static_cast<float>(piece.width * grown);
            piece.height = static_cast<float>(piece.height * grown);
        }
        if (cut_piece(piece, 0.0, 0.0, kWidth, kHeight)) pieces[kept++] = piece;
    }
    pieces.resize(kept);
}

// A picture's first time on the layer takes the window up to 15 ms, as it makes a copy of it at a larger size, and that would be in the middle of a screen's way in. So those that
// are to come are shown before, one a frame, a pixel of theirs that is as good as not there, at the size they will have.
bool g_shown_soon = false;  // In this frame.
void show_soon(int picture, double height) {
    static std::map<int, float> shown;
    if (picture < 0 || !motion_on() || g_shown_soon) return;
    float& at_scale = shown[picture];
    if (at_scale == g_host_layer.scale || g_host_layer.scale <= 0.0f) return;
    at_scale = g_host_layer.scale;
    g_shown_soon = true;
    const float size = static_cast<float>(height / g_host_layer.pictures[static_cast<std::size_t>(picture)].height);
    g_host_layer.pieces.push_back({picture, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, size, size, 0x01FFFFFFu, false});
}

// ----- Drawing, on the canvas.

void clear_picture() {
    std::fill(&g_picture[0][0], &g_picture[0][0] + kWidth * kHeight, static_cast<std::uint16_t>(0u));
}

void fill(int x, int y, int width, int height, std::uint16_t color) {
    if (g_to_layer) {
        layer_fill(g_from_x + x * g_size, g_from_y + y * g_size, width * g_size, height * g_size, layer_color(color));
        return;
    }
    x += static_cast<int>(g_from_x);
    y += static_cast<int>(g_from_y);
    for (int row = std::max(y, 0); row < std::min(y + height, kHeight); ++row) {
        for (int column = std::max(x, 0); column < std::min(x + width, kWidth); ++column) g_canvas[row][column] = color;
    }
}

// What takes the place of the game's art with none of the player's, darker down the screen.
void plain_back() {
    for (int row = 0; row < kHeight; ++row) {
        const std::uint16_t color = static_cast<std::uint16_t>(kDraws | (3 - row * 3 / kHeight) | (5 - row * 4 / kHeight) << 5 | (10 - row * 7 / kHeight) << 10);
        fill(0, row, kWidth, 1, color);
    }
}

void draw_cell(const std::uint16_t* cell, int cell_width, int cell_height, int x, int y, const Colors* colors = nullptr) {
    if (g_to_layer) {
        layer_put(layer_picture(cell, cell_width, cell_height, colors), g_from_x + x * g_size, g_from_y + y * g_size, cell_width * g_size, cell_height * g_size);
        return;
    }
    x += static_cast<int>(g_from_x);
    y += static_cast<int>(g_from_y);
    for (int row = 0; row < cell_height; ++row) {
        const int to_y = y + row;
        if (to_y < 0 || to_y >= kHeight) continue;
        for (int column = 0; column < cell_width; ++column) {
            const int to_x = x + column;
            const std::uint16_t color = cell[row * cell_width + column];
            if ((color & kDraws) == 0u || to_x < 0 || to_x >= kWidth) continue;
            g_canvas[to_y][to_x] = colors ? (*colors)[color & 0x7FFFu] : color;
        }
    }
}

// A back of the player's: a set of the art file, as wide as the canvas (tools/sprite_art.py, MENU_BACKS), or nothing.
const Font* back_set(const char* name) {
    const auto found = g_other_sets.find(name);
    return found != g_other_sets.end() && found->second.width > 0 && !found->second.pixels.empty() ? &found->second : nullptr;
}

// Behind a menu, all over the canvas: the player's picture for it, by its set's name, or their first one, a gradient, or the plain one. Theirs are
// "backtitl" for the title, "backfile" for File Select and the options, "backmap" for the map of the missions and "backcamp" for Base Camp.
void menu_back(const char* name) {
    const Font* back = back_set(name);
    if (back == nullptr) back = back_set("backmenu");
    if (back == nullptr) {
        plain_back();
        return;
    }
    for (int row = 0; row < kHeight; ++row) {
        const std::uint16_t* from = back->pixels.data() + static_cast<std::size_t>(std::min(row, back->height - 1)) * back->width;
        for (int column = 0; column < kWidth; ++column) g_canvas[row][column] = from[std::min(column, back->width - 1)];
    }
}

// The player's backs with twice the canvas's pixels, in all their colors, as they are in build/menu_backs.bin (tools/sprite_art.py, MENU_BACKS), by the number of their picture on the layer.
std::map<std::string, int> g_large_backs;

void layer_back(const char* name, unsigned alpha = 255u) {
    if (const auto large = g_large_backs.find(name); large != g_large_backs.end()) layer_put(large->second, 0, 0, kWidth, kHeight, alpha);
    else if (const Font* back = back_set(name)) layer_put(layer_picture(back->pixels.data(), back->width, back->height), 0, 0, kWidth, kHeight, alpha);
    else layer_fill(0, 0, kWidth, kHeight, alpha << 24 | 0x080818u);
}

// The back of a screen that is drawn on the layer, all that comes after it too. Where there is none, all of it goes to the canvas.
void back_of_the_screen(const char* name) {
    if (!g_over_another) menu_back(name);
    g_to_layer = has_layer();
    if (g_to_layer) layer_back(name);
}

// Once its plates are together, light crosses all of a screen's metal, some frames after a clock's 0.
void light_on_the_back(const char* name, double clock) {
    constexpr double kFrames = 34.0;
    if (g_still || g_leaves > 0.0 || clock < 0.0 || clock > kFrames || !motion_on()) return;
    const auto large = g_large_backs.find(name);
    if (large == g_large_backs.end()) return;
    light_crosses(large->second, 0, 0, kWidth, kHeight, clock / kFrames, 44.0, 0x50u);
}

// What is there seen through black: so much of each color is left, in 16ths.
constexpr int kShowsThrough = 5;

std::uint16_t seen_through(unsigned color) {
    return static_cast<std::uint16_t>(kDraws | ((color & 31u) * kShowsThrough >> 4) | ((color >> 5 & 31u) * kShowsThrough >> 4) << 5 | ((color >> 10 & 31u) * kShowsThrough >> 4) << 10);
}

// On a plane there may be nothing yet, and what is behind it shows through.
void shade(std::uint16_t& pixel) {
    pixel = (pixel & kDraws) || g_canvas == g_picture ? seen_through(pixel) : kShade;
}

void see_through(int x, int y, int width, int height) {
    if (g_to_layer) {
        layer_fill(x, y, width, height, static_cast<std::uint32_t>((16 - kShowsThrough) * 255 / 16) << 24);
        return;
    }
    for (int row = std::max(y, 0); row < std::min(y + height, kHeight); ++row) {
        for (int column = std::max(x, 0); column < std::min(x + width, kWidth); ++column) shade(g_canvas[row][column]);
    }
}

void write(const Font& font, int x, int y, const std::string& text, const Colors* colors = nullptr) {
    for (const char c : text) {
        if (c != ' ') draw_cell(font.letter(static_cast<unsigned char>(c)), font.width, font.height, x, y, colors);
        x += font.width;
    }
}

void write_centered(const Font& font, int middle, int y, const std::string& text, const Colors* colors = nullptr) {
    write(font, middle - static_cast<int>(text.size()) * font.width / 2, y, text, colors);
}

// At a size, on the layer, from a place, or up to it, or around it: what a column of a menu goes by.
void write_from(const Font& font, double x, double y, double size, const std::string& text, const Colors* colors = nullptr) {
    const Placed placed(x, y, size);
    write(font, 0, 0, text, colors);
}

void write_around(const Font& font, double middle, double y, double size, const std::string& text, const Colors* colors = nullptr) {
    const Placed placed(middle, y, size);
    write(font, -static_cast<int>(text.size()) * font.width / 2, 0, text, colors);
}

void write_up_to(const Font& font, double right, double y, double size, const std::string& text, const Colors* colors = nullptr) {
    const Placed placed(right, y, size);
    write(font, -static_cast<int>(text.size()) * font.width, 0, text, colors);
}

// Its pieces, as the sheet has them: top, bottom, left, right, and the corners.
void window(int x, int y, int width, int height, bool filled = true) {
    if (filled) fill(x + 4, y + 4, width - 8, height - 8, rgb(0x080818u));
    const auto piece = [](int index) { return g_border.pixels.data() + static_cast<std::size_t>(index) * g_border.width * g_border.height; };
    for (int at = 8; at < width - 8; at += 8) {
        const int shown = std::min(8, width - 8 - at);
        for (int row = 0; row < 8; ++row) {
            for (int column = 0; column < shown; ++column) {
                const std::uint16_t top = piece(0)[row * 8 + column], bottom = piece(1)[row * 8 + column];
                if (top & kDraws) g_canvas[std::clamp(y + row, 0, kHeight - 1)][std::clamp(x + at + column, 0, kWidth - 1)] = top;
                if (bottom & kDraws) g_canvas[std::clamp(y + height - 8 + row, 0, kHeight - 1)][std::clamp(x + at + column, 0, kWidth - 1)] = bottom;
            }
        }
    }
    for (int at = 8; at < height - 8; at += 8) {
        const int shown = std::min(8, height - 8 - at);
        for (int row = 0; row < shown; ++row) {
            for (int column = 0; column < 8; ++column) {
                const std::uint16_t left = piece(2)[row * 8 + column], right = piece(3)[row * 8 + column];
                if (left & kDraws) g_canvas[std::clamp(y + at + row, 0, kHeight - 1)][std::clamp(x + column, 0, kWidth - 1)] = left;
                if (right & kDraws) g_canvas[std::clamp(y + at + row, 0, kHeight - 1)][std::clamp(x + width - 8 + column, 0, kWidth - 1)] = right;
            }
        }
    }
    draw_cell(piece(4), 8, 8, x, y);
    draw_cell(piece(5), 8, 8, x + width - 8, y);
    draw_cell(piece(6), 8, 8, x, y + height - 8);
    draw_cell(piece(7), 8, 8, x + width - 8, y + height - 8);
}

// ----- The game's own art: its sprites as they are on screen, those of each palette apart, and a frame from the ROM. A menu is drawn with pieces of them, at other places.

constexpr int kGameWidth = 240, kGameHeight = 160;
constexpr int kGameX = (kWidth - kGameWidth) / 2, kGameY = (kHeight - kGameHeight) / 2;  // Where the game's picture is on the canvas.
constexpr std::uint32_t kPaletteTable = 0x083CD108u, kPaletteIds = 0x600u, kNoPalette = 0xFFFFu;
constexpr std::uint32_t kPartTiles = 0x083CCFB8u, kPartWidths = 0x083CD000u, kPartHeights = 0x083CD018u;  // By a part's shape and size. See "Graphics" in CLAUDE.md.

struct Sheet {
    std::uint16_t pixels[kGameHeight][kGameWidth];
    bool any = false;
    int nearest = 0;  // Its first sprite in OAM: the lower, the nearer.
    std::uint32_t id = kNoPalette;
    void clear() {
        std::fill(&pixels[0][0], &pixels[0][0] + kGameWidth * kGameHeight, static_cast<std::uint16_t>(0u));
        any = false;
        id = kNoPalette;
    }
};

Sheet g_sheets[16], g_no_sheet, g_panel_art;
bool g_panel_art_made = false;

// A palette's colors as the ROM has them, with no fade: the picture gets the game's fade as a whole.
void colors_of(std::uint32_t id, std::uint16_t* colors) {
    const std::uint32_t at = msa::read32(kPaletteTable + (id >> 9) * 4u) + (id & 0x1FFu) * 32u;
    for (std::uint32_t i = 0u; i < 16u; ++i) colors[i] = static_cast<std::uint16_t>(kDraws | (msa::read16(at + i * 2u) & 0x7FFFu));
}

// What OAM has, into the sheet of each sprite's palette.
void read_sprites() {
    static const int kSizes[3][4][2] = {{{8, 8}, {16, 16}, {32, 32}, {64, 64}}, {{16, 8}, {32, 8}, {32, 16}, {64, 32}}, {{8, 16}, {8, 32}, {16, 32}, {32, 64}}};
    const gba::GbaBus* bus = gbarecomp::active_bus();
    const std::uint8_t* oam = bus->oam_ptr();
    const std::uint8_t* tiles = bus->vram_ptr() + 0x10000u;
    const std::uint8_t* shown = bus->pal_ptr() + 0x200u;
    const bool in_a_row = (gbarecomp::active_bus()->io().read16(gba::IoReg::DISPCNT) & 0x40u) != 0u;
    std::uint16_t colors[16][16];
    bool known[16] = {};
    for (Sheet& sheet : g_sheets) {
        if (sheet.any) sheet.clear();
    }
    for (int index = 127; index >= 0; --index) {
        const unsigned a0 = oam[index * 8] | oam[index * 8 + 1] << 8, a1 = oam[index * 8 + 2] | oam[index * 8 + 3] << 8, a2 = oam[index * 8 + 4] | oam[index * 8 + 5] << 8;
        const unsigned shape = a0 >> 14, size = a1 >> 14;
        if ((a0 >> 8 & 3u) == 2u || (a0 & 0x2000u) != 0u || shape == 3u) continue;
        const int width = kSizes[shape][size][0], height = kSizes[shape][size][1];
        int x = static_cast<int>(a1 & 0x1FFu), y = static_cast<int>(a0 & 0xFFu);
        if (x >= kGameWidth) x -= 512;
        if (y >= kGameHeight) y -= 256;
        const unsigned tile = a2 & 0x3FFu, slot = a2 >> 12;
        Sheet& sheet = g_sheets[slot];
        if (!known[slot]) {
            known[slot] = true;
            sheet.id = msa::palette_id(slot);
            if (sheet.id < kPaletteIds) {
                colors_of(sheet.id, colors[slot]);
            } else {
                for (unsigned i = 0u; i < 16u; ++i) colors[slot][i] = static_cast<std::uint16_t>(kDraws | ((shown[slot * 32u + i * 2u] | shown[slot * 32u + i * 2u + 1u] << 8) & 0x7FFFu));
            }
        }
        for (int row = 0; row < height; ++row) {
            const int to_y = y + row, from_y = (a1 & 0x2000u) ? height - 1 - row : row;
            if (to_y < 0 || to_y >= kGameHeight) continue;
            for (int column = 0; column < width; ++column) {
                const int to_x = x + column, from_x = (a1 & 0x1000u) ? width - 1 - column : column;
                if (to_x < 0 || to_x >= kGameWidth) continue;
                const unsigned at = (tile + static_cast<unsigned>(from_y / 8) * (in_a_row ? static_cast<unsigned>(width / 8) : 32u) + static_cast<unsigned>(from_x / 8)) * 32u +
                                    static_cast<unsigned>(from_y % 8) * 4u + static_cast<unsigned>(from_x % 8) / 2u;
                if (at >= 0x8000u) continue;
                const unsigned value = (tiles[at] >> ((from_x & 1) ? 4 : 0)) & 15u;
                if (value == 0u) continue;
                sheet.pixels[to_y][to_x] = colors[slot][value];
                sheet.any = true;
                sheet.nearest = index;
            }
        }
    }
}

// The sprites of a palette, by its id, which is how a menu's pieces come apart.
const Sheet& sheet_of(std::uint32_t id) {
    for (const Sheet& sheet : g_sheets) {
        if (sheet.any && sheet.id == id) return sheet;
    }
    return g_no_sheet;
}

// All the sheets with something, the farthest first.
std::vector<const Sheet*> sheets_far_to_near() {
    std::vector<const Sheet*> sheets;
    for (const Sheet& sheet : g_sheets) {
        if (sheet.any) sheets.push_back(&sheet);
    }
    std::sort(sheets.begin(), sheets.end(), [](const Sheet* a, const Sheet* b) { return a->nearest > b->nearest; });
    return sheets;
}

// A frame of the ROM, at its own place: its parts, then their tiles. put gets the place of each pixel that draws and its entry of the palette.
template <typename Put>
void each_pixel_of_frame(std::uint32_t frame, const Put& put) {
    const std::uint32_t parts = msa::read8(frame), tiles = frame + 2u + parts * 6u;
    std::uint32_t tile = 0u;
    for (std::uint32_t part = 0u; part < parts; ++part) {
        const std::uint32_t at = frame + 2u + part * 6u, shape = msa::read8(at), flips = msa::read8(at + 1u);
        const int x = static_cast<std::int16_t>(msa::read8(at + 2u) << 8 | msa::read8(at + 3u)), y = static_cast<std::int16_t>(msa::read8(at + 4u) << 8 | msa::read8(at + 5u));
        const int width = msa::read16(kPartWidths + shape * 2u), height = msa::read16(kPartHeights + shape * 2u);
        for (int row = 0; row < height; ++row) {
            for (int column = 0; column < width; ++column) {
                const std::uint32_t byte = msa::read8(tiles + (tile + static_cast<std::uint32_t>((row / 8) * (width / 8) + column / 8)) * 32u + static_cast<std::uint32_t>((row % 8) * 4 + (column % 8) / 2));
                const std::uint32_t value = (column & 1) ? byte >> 4 : byte & 15u;
                if (value != 0u) put(x + ((flips & 1u) ? width - 1 - column : column), y + ((flips & 2u) ? height - 1 - row : row), value);
            }
        }
        tile += msa::read16(kPartTiles + shape * 2u);
    }
}

void frame_to_sheet(std::uint32_t frame, std::uint32_t id, Sheet* sheet, bool over_another = false) {
    std::uint16_t colors[16];
    colors_of(id, colors);
    if (!over_another) sheet->clear();
    each_pixel_of_frame(frame, [&](int x, int y, std::uint32_t value) {
        if (x < 0 || x >= kGameWidth || y < 0 || y >= kGameHeight) return;
        sheet->pixels[y][x] = colors[value];
        sheet->any = true;
    });
}

// A piece of a sheet at another place. With to_width, wider: its column seam goes on for what is added, so that what is to each side of it stays whole.
void put(const Sheet& sheet, int from_x, int from_y, int width, int height, int x, int y, int to_width = 0, int seam = 0) {
    const int added = to_width > width ? to_width - width : 0, at = seam - from_x;
    for (int row = 0; row < height; ++row) {
        const int to_y = y + row, source_y = from_y + row;
        if (to_y < 0 || to_y >= kHeight || source_y < 0 || source_y >= kGameHeight) continue;
        for (int column = 0; column < width + added; ++column) {
            const int to_x = x + column, source_x = from_x + (added == 0 || column < at ? column : column < at + added ? at : column - added);
            if (to_x < 0 || to_x >= kWidth || source_x < 0 || source_x >= kGameWidth) continue;
            const std::uint16_t color = sheet.pixels[source_y][source_x];
            if (color & kDraws) g_canvas[to_y][to_x] = color;
        }
    }
}

// Base Camp's panel, one frame of the ROM: a border 3 thick with a triangle in each corner, around a dark picture. It makes the frame of any box: its
// corners as they are, and its sides as long as it takes.
constexpr std::uint32_t kPanelFrame = 0x083F2DB2u, kPanelPalette = 0x158u;
constexpr int kPanelX = 101, kPanelY = 3, kPanelWidth = 134, kPanelHeight = 154, kPanelEdge = 3, kPanelCorner = 13;

const Sheet& panel_art() {
    if (!g_panel_art_made) frame_to_sheet(kPanelFrame, kPanelPalette, &g_panel_art);
    g_panel_art_made = true;
    return g_panel_art;
}

void put_frame(int x, int y, int width, int height) {
    const Sheet& sheet = panel_art();
    const auto along = [](int from_start, int from_end, int length, int whole) {
        if (from_start < kPanelCorner) return from_start;
        if (from_end < kPanelCorner) return whole - 1 - from_end;
        return kPanelCorner + (from_start - kPanelCorner) * (whole - 2 * kPanelCorner) / std::max(length - 2 * kPanelCorner, 1);
    };
    for (int row = 0; row < height; ++row) {
        const int to_y = y + row, up = std::min(row, height - 1 - row);
        if (to_y < 0 || to_y >= kHeight) continue;
        for (int column = 0; column < width; ++column) {
            const int to_x = x + column, side = std::min(column, width - 1 - column);
            if (to_x < 0 || to_x >= kWidth || (side >= kPanelEdge && up >= kPanelEdge && side + up >= kPanelCorner)) continue;
            const std::uint16_t color = sheet.pixels[kPanelY + along(row, height - 1 - row, height, kPanelHeight)][kPanelX + along(column, width - 1 - column, width, kPanelWidth)];
            if (color & kDraws) g_canvas[to_y][to_x] = color;
        }
    }
}

// The panel at another size: its frame, around what is behind it seen through black. The game's has a darker copy of its back's picture there, as
// the GBA had no better way to show one thing through another, and the player asked for the real thing.
void put_panel(int x, int y, int width, int height) {
    for (int row = kPanelEdge - 1; row < height - kPanelEdge + 1; ++row) {
        for (int column = kPanelEdge - 1; column < width - kPanelEdge + 1; ++column) {
            // Not past the frame's cut corners.
            if (std::min(column, width - 1 - column) + std::min(row, height - 1 - row) < kPanelCorner - 1) continue;
            if (x + column < 0 || x + column >= kWidth || y + row < 0 || y + row >= kHeight) continue;
            shade(g_canvas[y + row][x + column]);
        }
    }
    put_frame(x, y, width, height);
}

// The game's own picture, where it is, in the panel's frame, on the back of the other menus.
void draw_framed(const char* back) {
    constexpr int kLeft = kGameX - kPanelEdge, kTop = kGameY - kPanelEdge, kTall = kGameHeight + 2 * kPanelEdge;
    const Way over = {0, -1.0 * kTop, 1, 1, 1, 6, 12, Ease::Slam}, under = {0, 1.0 * kTop, 1, 1, 1, 6, 12, Ease::Slam}, left = {-1.0 * kLeft, 0, 1, 1, 1, 1, 12, Ease::Slam}, right = {1.0 * kLeft, 0, 1, 1, 1, 1, 12, Ease::Slam};
    {
        const Moving plates({{0, kTop, kLeft + 3, kTall, left}, {kWidth - kLeft - 3, kTop, kLeft + 3, kTall, right}, {0, 0, kWidth, kTop + 3, over}, {0, kTop + kTall - 3, kWidth, kTop + 3, under}}, g_clock);
        menu_back(back);
        fill(kGameX, kGameY, kGameWidth, kGameHeight, 0u);
        put_frame(kLeft, kTop, kGameWidth + 2 * kPanelEdge, kTall);
    }
    if (g_on_planes) fill(kGameX, kGameY, kGameWidth, kGameHeight, 0u);
    plates_meet(hits(over), kLeft, kTop, kWidth - kLeft, kTop, 0.6);
    plates_meet(hits(under), kLeft, kTop + kTall, kWidth - kLeft, kTop + kTall, 0.6);
}

// ----- What the game has written on its layers.

std::unordered_map<std::uint64_t, char> g_letters;

std::uint64_t tile_key(std::uint32_t addr) {
    std::uint64_t key = 0xCBF29CE484222325ull;
    for (std::uint32_t word = 0u; word < 8u; ++word) {
        key ^= msa::read32(addr + word * 4u);
        key *= 0x100000001B3ull;
    }
    return key;
}

// The tile of each letter of the game's fonts, as they go to video memory as they are. See "Text" in CLAUDE.md.
void learn_letters() {
    if (!g_letters.empty()) return;
    for (const std::uint32_t font : {0x08085C70u, 0x08087C70u}) {
        for (std::uint32_t code = 0x21u; code < 0x7Fu; ++code) g_letters.emplace(tile_key(font + code * 32u), static_cast<char>(code));
    }
    for (std::uint32_t code = 0x21u; code < 0x60u; ++code) {
        if (code != '@') g_letters.emplace(tile_key(0x08086070u + (code - 0x20u) * 32u), static_cast<char>(code));
    }
    g_letters.erase(tile_key(0x08085C70u + 0x20u * 32u));
}

constexpr int kLayerRows = 20, kLayerColumns = 30;

struct Layer {
    std::string rows[kLayerRows];
};

void read_layer(int bg, Layer* layer) {
    learn_letters();
    const std::uint16_t control = gbarecomp::active_bus()->io().read16(gba::IoReg::BG0CNT + static_cast<std::uint32_t>(bg) * 2u);
    const std::uint32_t tiles = 0x06000000u + ((control >> 2) & 3u) * 0x4000u, map = 0x06000000u + ((control >> 8) & 31u) * 0x800u;
    for (int row = 0; row < kLayerRows; ++row) {
        std::string& text = layer->rows[row];
        text.assign(kLayerColumns, ' ');
        for (int column = 0; column < kLayerColumns; ++column) {
            const std::uint32_t tile = msa::read16(map + static_cast<std::uint32_t>(row * 32 + column) * 2u) & 0x3FFu;
            const auto found = g_letters.find(tile_key(tiles + tile * 32u));
            if (found != g_letters.end()) text[static_cast<std::size_t>(column)] = found->second;
        }
        // Its fonts have one picture for 0 and O: it is a letter next to a letter.
        const auto letter = [&](int column) { return column >= 0 && column < kLayerColumns && std::isalpha(static_cast<unsigned char>(text[static_cast<std::size_t>(column)])); };
        for (int column = 0; column < kLayerColumns; ++column) {
            if (text[static_cast<std::size_t>(column)] == '0' && (letter(column - 1) || letter(column + 1))) text[static_cast<std::size_t>(column)] = 'O';
        }
    }
}

std::string trimmed(const std::string& text) {
    const std::size_t first = text.find_first_not_of(' ');
    if (first == std::string::npos) return "";
    return text.substr(first, text.find_last_not_of(' ') - first + 1u);
}

// Lines of text, which keep their columns against each other, in a block around a middle, one under the other. A word can stand out.
void write_block(const Font& font, int middle, int y, const std::vector<std::string>& lines, int line_height, const std::string& word = "") {
    std::size_t first = std::string::npos, last = 0u;
    for (const std::string& line : lines) {
        const std::size_t start = line.find_first_not_of(' ');
        if (start == std::string::npos) continue;
        first = std::min(first, start);
        last = std::max(last, line.find_last_not_of(' ') + 1u);
    }
    if (first == std::string::npos) return;
    const int x = middle - static_cast<int>(last - first) * font.width / 2;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string text = lines[i].size() > first ? lines[i].substr(first) : "";
        write(font, x, y + static_cast<int>(i) * line_height, text);
        if (word.empty()) continue;
        const std::size_t at = text.find(word);
        if (at != std::string::npos) write(font, x + static_cast<int>(at) * font.width, y + static_cast<int>(i) * line_height, word, &g_yellow);
    }
}

// ----- Buttons. Read from the host, once a frame, whatever the game gets.

int g_held = 0, g_pressed = 0, g_repeated = 0;
int g_held_frames[10] = {};
bool g_capture = false;       // The game gets no buttons.
bool g_until_released = false;
bool g_wait_release = false;  // Nothing is new for these menus either: what is held may have just become one of their buttons.

void read_host_buttons() {
    const int raw = ~gbarecomp::active_bus()->io().host_keyinput() & 0x3FF;
    g_pressed = raw & ~g_held;
    g_repeated = g_pressed;
    for (int bit = 0; bit < 10; ++bit) {
        if ((raw >> bit & 1) == 0) {
            g_held_frames[bit] = 0;
        } else if (++g_held_frames[bit] > kRepeatFirst && (g_held_frames[bit] - kRepeatFirst) % kRepeatEvery == 0) {
            g_repeated |= 1 << bit;
        }
    }
    g_held = raw;
    // The directions mean the same everywhere, and a hand on them should not hold the game back.
    if ((raw & ~kDirections) == 0) g_until_released = g_wait_release = false;
    if (g_wait_release) g_pressed = g_repeated = 0;
}

// The second player's, from its own controls, in the menus where it has them: Soldier Select and the map.
int g_held2 = 0, g_pressed2 = 0, g_repeated2 = 0;
int g_held_frames2[10] = {};

// Tools drive it by the word two_players.cpp keeps for that, buttons held, as --tcp has no second control.
constexpr std::uint32_t kSecondTestKeys = 0x0203E014u;

void read_second_buttons() {
    const int raw = static_cast<int>((~g_host_keyinput2 & 0x3FFu) | (msa::read32(kSecondTestKeys) & 0x3FFu));
    g_pressed2 = raw & ~g_held2;
    g_repeated2 = g_pressed2;
    for (int bit = 0; bit < 10; ++bit) {
        if ((raw >> bit & 1) == 0) g_held_frames2[bit] = 0;
        else if (++g_held_frames2[bit] > kRepeatFirst && (g_held_frames2[bit] - kRepeatFirst) % kRepeatEvery == 0) g_repeated2 |= 1 << bit;
    }
    g_held2 = raw;
}

// As 0x08002FD0 with nothing pressed.
bool read_buttons(std::uint32_t, ArmCpuState* cpu) {
    if (!g_capture) return false;
    msa::write32(kNewButtons, msa::read32(kNewButtons) & 0xFFFF0000u);
    msa::write32(kHeldButtons, msa::read32(kHeldButtons) & 0xFFFF0000u);
    msa::write32(kRepeatedButtons, msa::read32(kRepeatedButtons) & 0xFFFF0000u);
    msa::guest_return(cpu);
    return true;
}

// ----- The mouse, the player's wish of 2026-12-29: in all the menus, the game's own and this port's. As each screen is drawn it says what is where, and at the next frame what the
// arrow has gone to is the one chosen, as the directions would have it, and a click is OK on it. The right button is BACK anywhere, and the wheel is up and down. A button that a click
// stands for goes in KEYINPUT, as from a key, so that the game's menus and these take it the same way.

void write_half(std::uint32_t addr, std::uint32_t value);
void play_song(std::uint32_t song);
void call_with(std::uint32_t function, std::uint32_t argument);

struct Spot {
    double left, top, right, bottom;
    bool chosen;
    std::function<void()> point;  // Has it chosen. With none it only takes clicks.
    std::function<void()> click;  // With none, OK.
};
std::vector<Spot> g_spots;
int g_anywhere = -1;                    // The button that a click is where there is no spot, or -1.
std::function<void(int)> g_turns;       // What the wheel does, 1 for up and -1 for down, in place of the directions.
std::function<void(double, double)> g_drags;  // What moving with the left button held does.
constexpr int kPressFrames = 4;         // The game's menus look every second frame.
int g_wheel_left = 0, g_wheel_waits = 0;
bool g_right_clicked = false;

void press(int bit) {
    g_host_press = 1u << bit;
    g_host_press_frames = kPressFrames;
}

// A box of the canvas. Of a screen that is behind another one, or on its way out, there are none.
void spot(double x, double y, double width, double height, bool chosen, std::function<void()> point, std::function<void()> click = nullptr) {
    if (g_still || g_leaves > 0.0) return;
    g_spots.push_back({x, y, x + width, y + height, chosen, std::move(point), std::move(click)});
}

// A button drawn is one that can be clicked.
void button_spot(int bit, int x, int y, int width) {
    const double size = g_to_layer ? g_size : 1.0;
    if (bit < 10) spot(g_from_x + x * size, g_from_y + y * size, width * size, 16.0 * size, true, nullptr, [bit] { press(bit); });
}

void mouse_step(bool taken) {
    static HostMouse before;
    const HostMouse now = g_host_mouse;
    const bool moved = now.moves != before.moves, left = now.lefts != before.lefts, right = now.rights != before.rights;
    const int turned = now.wheel - before.wheel;
    const double across = now.x - before.x, down = now.y - before.y;
    const bool held = now.left_held != 0 && before.left_held != 0;
    before = now;
    g_right_clicked = right;
    const std::vector<Spot> spots = std::move(g_spots);
    g_spots.clear();
    const std::function<void(int)> turns = std::move(g_turns);
    const std::function<void(double, double)> drags = std::move(g_drags);
    g_turns = nullptr;
    g_drags = nullptr;
    const int anywhere = g_anywhere;
    g_anywhere = -1;
    if (g_host_menu_controls == 0 || taken) {
        g_wheel_left = 0;
        return;
    }
    if (turned != 0 && turns) turns(turned > 0 ? 1 : -1);
    else g_wheel_left = std::clamp(g_wheel_left + turned, -3, 3);
    // A step of the wheel is a press and letting go.
    if (g_wheel_waits > 0) --g_wheel_waits;
    else if (g_wheel_left != 0) {
        press(g_wheel_left > 0 ? kBitUp : kBitDown);
        g_wheel_left += g_wheel_left > 0 ? -1 : 1;
        g_wheel_waits = 2 * kPressFrames;
    }
    if (right) press(kBitB);
    if (held && moved && drags) drags(across, down);
    if (now.inside == 0 || (!moved && !left)) return;
    const Spot* under = nullptr;
    for (const Spot& one : spots) {
        if (now.x >= one.left && now.x < one.right && now.y >= one.top && now.y < one.bottom) under = &one;
    }
    if (under == nullptr) {
        if (left && anywhere >= 0) press(anywhere);
        return;
    }
    if (!under->chosen && under->point) under->point();
    if (!left) return;
    if (under->click) under->click();
    else press(kBitA);
}

// ----- The buttons on screen, as the pad in use or the keyboard has them. A menu asks for a button of the GBA, and what it shows is what the player has to press for it.

enum class Family { Xbox, PlayStation, Switch, Keyboard };
// The columns of the sheet of icons, whose rows are those families. See tools/button_icons.py.
constexpr const char* kIconColumns[] = {"a", "b", "x", "y", "lb", "rb", "lt", "rt", "l3", "r3", "start", "back", "dpad"};
constexpr int kIconSize = 16, kIconColumnCount = static_cast<int>(std::size(kIconColumns));

int icons_setting() {
    return std::atoi(msa::setting("game.button_icons").c_str());
}

// What the options show for a pad's controls. Keyboard is that there is no pad to show.
Family family_of_the_pad() {
    const int chosen = icons_setting();
    if (chosen >= 1 && chosen <= 3) return static_cast<Family>(chosen - 1);
    return g_host_pad_family >= 1 ? static_cast<Family>(g_host_pad_family - 1) : Family::Keyboard;
}

// What the menus show, by what was touched last.
Family family_shown() {
    const int chosen = icons_setting();
    if (chosen >= 1 && chosen <= 4) return static_cast<Family>(chosen - 1);
    return g_host_pad_touched_last != 0 ? family_of_the_pad() : Family::Keyboard;
}

std::string first_word(const std::string& text) {
    return text.substr(0, text.find(' '));
}

void draw_pad_icon(std::string control, Family family, int x, int y) {
    if (control.rfind("dpad", 0) == 0 || control.find("stick_") != std::string::npos) control = "dpad";
    for (int column = 0; column < kIconColumnCount; ++column) {
        if (control != kIconColumns[column]) continue;
        const std::size_t picture = static_cast<std::size_t>(static_cast<int>(family) * kIconColumnCount + column);
        if ((picture + 1u) * kIconSize * kIconSize <= g_icons.pixels.size()) draw_cell(g_icons.pixels.data() + picture * kIconSize * kIconSize, kIconSize, kIconSize, x, y);
    }
}

// What fits on a key.
std::string key_label(const std::string& name) {
    static const struct { const char* from; const char* to; } kShort[] = {
        {"Return", "ENTER"}, {"Right Shift", "RSHFT"}, {"Left Shift", "LSHFT"}, {"Right Ctrl", "RCTRL"}, {"Left Ctrl", "LCTRL"}, {"Right Alt", "RALT"}, {"Left Alt", "LALT"},
        {"Escape", "ESC"}, {"Backspace", "BKSP"}, {"CapsLock", "CAPS"}, {"PageUp", "PGUP"}, {"PageDown", "PGDN"}, {"Delete", "DEL"}, {"Insert", "INS"},
    };
    for (const auto& change : kShort) {
        if (name == change.from) return change.to;
    }
    std::string label;
    for (const char c : name) {
        if (c != ' ') label += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    if (label.rfind("KEYPAD", 0) == 0) label = "KP" + label.substr(6);
    return label.substr(0, 5);
}

int key_width(const std::string& label) {
    return label.empty() ? 0 : static_cast<int>(label.size()) * 8 + 8;
}

void draw_key(const std::string& label, int x, int y) {
    if (label.empty()) return;
    const int width = key_width(label);
    fill(x + 1, y, width - 2, kIconSize, rgb(0x101018u));
    fill(x, y + 1, width, kIconSize - 2, rgb(0x101018u));
    fill(x + 1, y + 1, width - 2, kIconSize - 2, rgb(0x505058u));
    fill(x + 1, y + 1, width - 2, 1, rgb(0x707078u));
    fill(x + 1, y + 13, width - 2, 2, rgb(0x303038u));
    write(g_small, x + 4, y + 3, label);
}

// What a menu asks for. Its A, B, L and R are OK, BACK and the tabs, on controls of their own.
int menu_control_of(int bit) {
    return bit == kBitA ? 0 : bit == kBitB ? 1 : bit == kBitL ? 2 : bit == kBitR ? 3 : -1;
}

std::string key_of_button(int bit) {
    return key_label(menu_control_of(bit) >= 0 ? host_menu_key(menu_control_of(bit)) : host_key_of(bit));
}

std::string pad_of_button(int bit) {
    return first_word(menu_control_of(bit) >= 0 ? host_menu_pad(menu_control_of(bit)) : host_pad_of(bit));
}

int button_width(int bit) {
    return family_shown() == Family::Keyboard ? key_width(key_of_button(bit)) : kIconSize;
}

void draw_button(int bit, int x, int y) {
    button_spot(bit, x, y, button_width(bit));
    const Family family = family_shown();
    if (family == Family::Keyboard) draw_key(key_of_button(bit), x, y);
    else draw_pad_icon(pad_of_button(bit), family, x, y);
}

struct Hint {
    int bit;
    const char* word;
};
constexpr int kHintGap = 2, kHintsApart = 14;

int hint_width(const Hint& hint) {
    return button_width(hint.bit) + kHintGap + static_cast<int>(std::string(hint.word).size()) * g_small.width;
}

void draw_hint(const Hint& hint, int x, int y) {
    button_spot(hint.bit, x, y, hint_width(hint));
    draw_button(hint.bit, x, y);
    write(g_small, x + button_width(hint.bit) + kHintGap, y + 4, hint.word);
}

// In a row, around a middle. One with no word goes next to the one after it, whose word is for both.
void draw_hints(int middle, int y, std::initializer_list<Hint> hints) {
    const auto whole = [](const Hint& hint) { return hint_width(hint) + (*hint.word != 0 ? kHintsApart : 0); };
    int width = -kHintsApart;
    for (const Hint& hint : hints) width += whole(hint);
    int x = middle - width / 2;
    for (const Hint& hint : hints) {
        draw_hint(hint, x, y);
        x += whole(hint);
    }
}

// A sound of the game that a screen of this port's asks for, by its song: one of the game's steps plays it, Base Camp's, File Select's or the pause's.
constexpr std::uint32_t kCursorSound = 0x51u, kChosenSound = 0x50u, kDeniedSound = 0x54u;
std::uint32_t g_menu_song = 0u;
void play_menu_song();

// ----- Changing the controls: jump, fire and grenade, on whatever is touched next, the pad in use or the keyboard.

// In keybinds.ini: the GBA's buttons, by bit, and then the menus' own, which a row says as these numbers.
constexpr const char* kControlNames[] = {"a", "b", "select", "start", "right", "left", "up", "down", "r", "l", "switch", "menu_ok", "menu_back"};
constexpr int kMenuOk = 11, kMenuBack = 12, kControls = 13;
// And past those, what marks a bug, which is in settings.ini and any pad's (bug_marks.cpp). It takes no button that something else has, as nobody wants to jump with
// the one it leaves, and what takes its own leaves it another. The attacks' mark, which has no row, goes the same way.
constexpr int kBugMark = 13;
// The rewind's, the same way (rewind.cpp).
constexpr int kRewindControl = 14;
// Those two have one key and one button of any pad, and not two of each player's.
bool is_single(int control) { return control == kBugMark || control == kRewindControl; }
std::string single_button(int control, bool pad) { return control == kBugMark ? msa::mark_button(false, pad) : msa::rewind_button(pad); }
constexpr int kListenFrames = 300;
int g_listening = -1;  // The button a row is waiting for.
int g_listen_left = 0;
bool g_listen_armed = false, g_listen_denied = false;
int g_slot = 0;  // Each control has two keys, and two buttons of a pad (the player's wish of 2026-12-29): which of the two the rows are on.
std::string g_saved_keys[2][kControls][2], g_saved_pads[2][kControls];
int g_controls_player = 0;  // Whose controls the options show: 0 the first player, 1 the second.
// keybinds.ini [devices], for host_device: which pad each player plays with.
constexpr const char* kDeviceNames[] = {"AUTO", "KEYBOARD", "PAD 1", "PAD 2"};
constexpr const char* kDeviceWords[] = {"auto", "keyboard", "pad1", "pad2"};

// The menus' own are the first player's: the second one has none. And the mark has only one.
std::string key_of_control(int player, int control, int slot = 0) {
    if (is_single(control)) return player == 0 && slot == 0 ? single_button(control, false) : "";
    return host_control_key(player, control, slot);
}

std::string pad_of_control(int player, int control, int slot = 0) {
    if (is_single(control)) return player == 0 && slot == 0 ? single_button(control, true) : "";
    return host_control_pad(player, control, slot);
}

// All of a pad's, as keybinds.ini has them, in one line.
std::string pad_line(int player, int control) {
    if (control < kMenuOk) return host_player_pad_of(player, control);
    const std::string first = pad_of_control(player, control), second = pad_of_control(player, control, 1);
    return second.empty() ? first : first + " " + second;
}

bool is_direction(int control) { return control >= kBitRight && control <= kBitDown; }

void remember_controls() {
    for (int player = 0; player < 2; ++player) {
        for (int control = 0; control < kControls; ++control) {
            for (int slot = 0; slot < 2; ++slot) g_saved_keys[player][control][slot] = key_of_control(player, control, slot);
            g_saved_pads[player][control] = pad_line(player, control);
        }
    }
}

// Only the lines that changed: a swap may take another button with it.
void save_controls() {
    for (int player = 0; player < 2; ++player) {
        for (int control = 0; control < kControls; ++control) {
            if (player == 1 && control >= kMenuOk) continue;
            // The second key is in a line of its own, with a 2 after the control's name, and a pad's second one in the same line.
            for (int slot = 0; slot < 2; ++slot) {
                const std::string key = key_of_control(player, control, slot);
                std::string& saved = g_saved_keys[player][control][slot];
                if (key != saved) msa::save_keybind(player == 0 ? "player1" : "player2", (std::string(kControlNames[control]) + (slot == 0 ? "" : "2")).c_str(), key);
                saved = key;
            }
            const std::string pad = pad_line(player, control);
            if (pad != g_saved_pads[player][control]) msa::save_keybind(player == 0 ? "gamepad" : "gamepad2", kControlNames[control], pad);
            g_saved_pads[player][control] = pad;
        }
    }
}

// As keybinds.ini comes, for the player shown.
void default_controls() {
    static const struct { int bit; const char* key; const char* key2; const char* pad; } kDefaults[] = {
        {kBitUp, "W", "Up", nullptr}, {kBitDown, "S", "Down", nullptr}, {kBitLeft, "A", "Left", nullptr}, {kBitRight, "D", "Right", nullptr},
        {kBitA, "K", ".", "a"}, {kBitB, "J", ",", "x"}, {kBitR, "L", "/", "b"}, {kBitL, "U", ";", "lb"}, {kBitSwitch, "E", "Keypad 0", "rb"}, {kBitStart, "Return", "Right Ctrl", "start"},
        {kMenuOk, "K", nullptr, "a"}, {kMenuBack, "J", nullptr, "b"}};
    const int player = g_controls_player;
    // Nothing on the second ones first, so that none of them is in the way.
    for (const auto& control : kDefaults) {
        host_set_control_key(player, control.bit, 1, "");
        if (control.pad != nullptr) host_set_control_pad(player, control.bit, 1, "");
    }
    for (const auto& control : kDefaults) {
        const char* const key = player == 0 ? control.key : control.key2;
        if (key != nullptr) host_set_control_key(player, control.bit, 0, key);
        if (key != nullptr && control.pad != nullptr) host_set_control_pad(player, control.bit, 0, control.pad);
    }
    if (player == 0) {
        host_set_control_key(0, kBitStart, 1, "Escape");
        host_set_control_key(0, kMenuBack, 1, "Escape");
        // No pad has it as it comes: a stick is pressed without meaning to (the player's word of 2026-12-29).
        msa::set_mark_button(false, false, "F9");
        msa::set_mark_button(false, true, "");
        msa::set_rewind_button(false, "1");
        msa::set_rewind_button(true, "lt");
    }
    save_controls();
}

bool same_name(const std::string& one, const std::string& other) {
    return one.size() == other.size() && std::equal(one.begin(), one.end(), other.begin(), [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); });
}

// What any player's button is on, one of the menus' among them, or the rewind or the fast forward, which is the right trigger's if that is no button's.
bool in_use(bool pad, const std::string& name, bool by_the_rewind = true) {
    if ((pad && name == "rt") || (by_the_rewind && same_name(msa::rewind_button(pad), name))) return true;
    for (int player = 0; player < 2; ++player) {
        for (int control = 0; control < kControls; ++control) {
            std::istringstream names(pad ? pad_line(player, control) : "");
            for (std::string one; names >> one;) {
                if (same_name(one, name)) return true;
            }
            if (!pad && (same_name(key_of_control(player, control), name) || same_name(key_of_control(player, control, 1), name))) return true;
        }
    }
    return false;
}

// A mark whose button a control has just taken gets what that control had, or the first one that nothing else has.
void marks_give_way(bool pad, const std::string& taken, const std::string& left) {
    static constexpr const char* kSpareKeys[] = {"F9", "F10", "F11", "F12"};
    static constexpr const char* kSparePads[] = {"r3", "l3", "y", "x", "b", "a", "lb", "rb"};
    for (const bool attack : {false, true}) {
        if (!same_name(msa::mark_button(attack, pad), taken)) continue;
        const auto free = [&](const std::string& name) { return !name.empty() && !in_use(pad, name) && !same_name(msa::mark_button(!attack, pad), name); };
        std::string next = free(left) ? left : "";
        if (pad) {
            for (const char* name : kSparePads) next = next.empty() && free(name) ? name : next;
        } else {
            for (const char* name : kSpareKeys) next = next.empty() && free(name) ? name : next;
        }
        msa::set_mark_button(attack, pad, next);
    }
}

// The rewind the same way: what that control had, or one that nothing has.
void rewind_gives_way(bool pad, const std::string& taken, const std::string& left) {
    if (!same_name(msa::rewind_button(pad), taken)) return;
    static constexpr const char* kSpareKeys[] = {"1", "3", "4", "R"};
    static constexpr const char* kSparePads[] = {"lt", "y", "l3", "r3"};
    const auto free = [&](const std::string& name) { return !name.empty() && !in_use(pad, name, false) && !same_name(msa::mark_button(false, pad), name) && !same_name(msa::mark_button(true, pad), name); };
    std::string next = free(left) ? left : "";
    for (int i = 0; i < 4; ++i) {
        const char* const name = pad ? kSparePads[i] : kSpareKeys[i];
        next = next.empty() && free(name) ? name : next;
    }
    msa::set_rewind_button(pad, next);
}

// The rewind's button: false if a control has it. A mark that had it gets the rewind's old one.
bool set_rewind_control(bool pad, const std::string& name) {
    if (in_use(pad, name, false)) return false;
    const std::string old = msa::rewind_button(pad);
    if (same_name(old, name)) return true;
    for (const bool attack : {false, true}) {
        if (same_name(msa::mark_button(attack, pad), name)) msa::set_mark_button(attack, pad, old);
    }
    msa::set_rewind_button(pad, name);
    return true;
}

// The bug marks' button: false if something else has it. The attacks' takes the old one if that was its own.
bool set_bug_mark(bool pad, const std::string& name) {
    if (in_use(pad, name)) return false;
    const std::string old = msa::mark_button(false, pad);
    if (same_name(old, name)) {
        if (pad) msa::set_mark_button(false, true, "");  // A pad's own again takes it off: the key stays, or nothing would mark a bug.
        return true;
    }
    if (same_name(msa::mark_button(true, pad), name)) msa::set_mark_button(true, pad, old);
    msa::set_mark_button(false, pad, name);
    return true;
}

// Escape ends it with nothing changed, but where it can be one of the two: to pause and to go back. A pad's directions stay as they are.
void listen_step() {
    const int player = g_controls_player, slot = is_single(g_listening) ? 0 : g_slot;
    const char* key = host_control_key_down(player, is_single(g_listening) ? 0 : g_listening, slot);
    const char* pad = is_direction(g_listening) ? nullptr : g_listening == kBitStart ? host_player_pad_down_for_start(player) : host_player_pad_down(player);
    const bool escapes = !key && !pad && (g_right_clicked || host_key_held("Escape"));
    bool done = --g_listen_left <= 0;
    if (g_listening == kBugMark && !key) {
        // The keys that no control can have, but those that only load a state.
        for (const char* name : {"F9", "F10", "F11", "F12"}) {
            if (host_key_held(name)) key = name;
        }
    }
    if (g_listening == kRewindControl && !key && host_key_held("1")) key = "1";  // The host keeps that one from the others for this.
    const std::string old_key = key_of_control(player, g_listening, slot), old_pad = pad_of_control(player, g_listening, slot);
    const auto denied = [] {
        g_menu_song = kDeniedSound;
        g_listen_armed = false;
        g_listen_denied = true;
    };
    if (!g_listen_armed) {
        // What opened it has to be let go first.
        g_listen_armed = !key && !pad && !escapes;
    } else if (escapes) {
        done = true;
    } else if (g_listening == kBugMark && (pad || key)) {
        done = set_bug_mark(pad != nullptr, pad ? pad : key);
        if (!done) denied();
    } else if (g_listening == kRewindControl && (pad || key)) {
        done = set_rewind_control(pad != nullptr, pad ? pad : key);
        if (!done) denied();
    } else if (pad || key) {
        // Not if another control would be left with none.
        done = (pad ? host_set_control_pad(player, g_listening, slot, pad) : host_set_control_key(player, g_listening, slot, key)) != 0;
        if (done) {
            marks_give_way(pad != nullptr, pad ? pad : key, pad ? old_pad : old_key);
            rewind_gives_way(pad != nullptr, pad ? pad : key, pad ? old_pad : old_key);
        } else {
            denied();
        }
    }
    if (!done) return;
    save_controls();
    g_listening = -1;
    g_wait_release = true;
}

// The pad a player has as it would be with two, by the order they were connected in, or -1.
int pad_of_player(int player) {
    return host_player_pad(player, 1);
}

Family family_of_pad(int index) {
    const int family = index >= 0 ? host_pad_family_at(index) : 0;
    return family >= 1 ? static_cast<Family>(family - 1) : Family::Keyboard;
}

void draw_controls_of(int control, int slot, int right, int y) {
    const std::string key = key_label(key_of_control(g_controls_player, control, slot)), pad = pad_of_control(g_controls_player, control, slot);
    // The first player's pad is the one in use, as the menus go by it. The second one's is the pad it plays with.
    const Family family = g_controls_player == 0 ? family_of_the_pad() : family_of_pad(pad_of_player(1));
    const bool with_pad = family != Family::Keyboard && !pad.empty() && !(slot == 1 && is_direction(control));
    // Where there is none, a line where its key would be.
    if (key.empty() && !with_pad) {
        fill(right - 16, y + 7, 8, 2, rgb(0x505058u));
        return;
    }
    const int x = right - key_width(key);
    draw_key(key, x, y);
    if (with_pad) draw_pad_icon(pad, family, x - (key.empty() ? 0 : kHintGap) - kIconSize, y);
}

// What a player plays with, as the device row says it: its keys, and the name of its pad if it has one.
std::string plays_with(int player) {
    const int pad = pad_of_player(player);
    std::string name = pad >= 0 ? host_pad_name(pad) : "";
    for (char& c : name) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return pad >= 0 ? "KEYS AND PAD " + std::to_string(pad + 1) + " " + name : "KEYS ONLY";
}

// ----- The options menu.

enum class Kind { Section, OnOff, Number, Choice, Control, Action, Player, Device, Modes, Sprites, AllSprites, Page, Hidden };
enum class When { Now, NextMission, Restart };

constexpr const char* kWindowModes[] = {"WINDOW", "BORDER", "FULL"};
constexpr const char* kIconChoices[] = {"AUTO", "XBOX", "PLAYSTATION", "SWITCH", "KEYBOARD"};
constexpr const char* kDifficulties[] = {"NORMAL", "HARD"};
constexpr const char* kNoticeChoices[] = {"OFF", "ICON", "FULL"};
// The game's mode, the player's wish of 2026-12-13, so that nobody has to set the arcade's rules one by one: ARCADE puts them all at once (one hit,
// 3 lives, 3 credits, the harder bosses, Soldier Select each time), ORIGINAL the GBA's, and CUSTOM leaves each to the player. Only the rules: the
// pictures and the sounds stay in VIDEO and AUDIO, as they will be mods. The rules are only in GAME MODE, since 2026-12-27, and do not change but in
// CUSTOM, whose own values are kept apart in [custom] when the mode leaves it and come back with it. With no line, CUSTOM, so that a settings file
// from before keeps what it had. MS6-MS7, the player's wish of 2026-12-15, is ARCADE with what Metal Slug 6 and 7 add to it, their two weapons
// carried at once (weapon_slots.cpp) and their gauge of points (rush_blaster.cpp). It is the number after CUSTOM, as those were there first, and next to ARCADE, as the row goes round.
constexpr const char* kModes[] = {"ARCADE", "ORIGINAL", "CUSTOM", "MS6-MS7"};
constexpr const char* kModeKey = "arcade.mode";
constexpr int kModeArcade = 0, kModeOriginal = 1, kModeCustom = 2, kModeSixSeven = 3;
struct Preset {
    const char* key;
    int arcade, original, six_seven;
};
// A rule that a mode leaves to the player: it changes there as in CUSTOM.
constexpr int kLeftToThePlayer = -1000;
constexpr Preset kPresets[] = {
    {"features.arcade_life", 1, 0, 1},
    {"features.arcade_difficulty", 1, 0, 1},
    {"arcade.lives", 3, 3, 3},
    {"arcade.continues", 3, 3, 3},
    {"arcade.soldier_select", 1, 0, 1},
    {"features.mission_time", 1, 0, 1},
    {"features.weapon_slots", 0, 0, 1},
    {"features.rush_blaster", 0, 0, 1},
    {"features.no_cards", 1, 0, 1},
    {"features.arcade_tanks", 1, 0, 1},
    {"features.soldier_abilities", 0, 0, 1},
    {"features.big_weapons", 1, 0, 1},
    {"features.big_damage", 0, 0, 1},
    {"features.more_japanese", 1, 0, 1},
    // Metal Slug 2 to 5 have it, and 6 and 7 do not.
    {"features.fat_mode", 1, 0, 0},
    {"features.arcade_enemies", 1, 0, 1},
    {"features.soldier_deaths", 1, 0, 1},
    {"features.open_paths", 1, 0, 1},
    {"features.water_paths", 1, 0, 1},
    // The arcade's modes are always in Hard, the player's word of 2026-12-23.
    {"game.difficulty", 1, kLeftToThePlayer, 1},
};
// The game's difficulty: a byte of the file in play, 0 for Normal, which File Select's Difficulty writes (0x08007A5C) and the game saves and loads with the file. At each
// mission's start 0x08007A04 makes the rank from it, 3 or 8, which is all that enemies and bosses read. The player wants it chosen once and kept until it is changed, so it
// is a setting: once it has a line, the byte is kept as that says, whatever file is loaded, and this row and a new file's question write the line. The row also writes the
// rank at once. With no line yet, each file has its own, as the game has it.
constexpr const char* kDifficultyKey = "game.difficulty";
constexpr std::uint32_t kDifficultyByte = 0x0200CD6Au, kRank = 0x030047C0u, kRankNormal = 3u, kRankHard = 8u, kDifficultyWritten = 0x08007A5Cu, kDifficultyAsked = 0x08026A78u;

// The frame rate, the player's wish of 2026-12-14, in place of smooth motion's ON and OFF. ORIGINAL is the game as it comes, each of its 30 steps
// a second shown twice, which is smooth motion off. A number is smooth motion with that many pictures a second at most: 60 draws the frame the game
// repeats half a step on, and more draws pictures between frames too, on a faster screen. Only rates the screen shows evenly: 60, the multiples of
// 60 that go into its rate a whole number of times, and its own rate. 120 on a screen of 180 Hz would show a picture for 1 refresh and the next
// for 2. The row's value is the rate, 0 for ORIGINAL, kept in `frame_rate` of [window], with no line the screen's rate, and a rate the screen
// does not have shows as the most it has under it.
constexpr const char* kFrameRateKey = "window.frame_rate";
constexpr const char* kSmoothKey = "features.smooth_motion";

std::vector<int> frame_rates() {
    std::vector<int> rates{0, 60};
    const int hz = g_host_display_hz;
    if (hz < 90) return rates;
    for (int rate = 120; rate < hz; rate += 60)
        if (hz % rate == 0) rates.push_back(rate);
    rates.push_back(hz);
    return rates;
}

int frame_rate_shown(int wanted) {
    if (wanted == 0) return 0;
    int most = 60;
    for (const int rate : frame_rates())
        if (rate != 0 && rate <= wanted) most = rate;
    return most;
}

struct Row {
    const char* label;
    const char* key;
    Kind kind;
    When when;
    int low, high, otherwise;
    const char* help;
    const char* const* names = nullptr;  // Of a choice.
    int value = 0, at_start = 0;
};

Row g_rows[] = {
    {"CONTROLS", nullptr, Kind::Section, When::Now, 0, 0, 0, ""},
    {"Player", nullptr, Kind::Player, When::Now, 0, 1, 0, "Whose controls the rows below are. The menus go by the first player's."},
    {"Plays with", nullptr, Kind::Device, When::Now, 0, 3, 0, "Which pad. AUTO: alone, any pad; with two, the second pad is player 2's, or the only one. Each player's keys work too."},
    {"Jump", "a", Kind::Control, When::Now, kBitA, 0, 0, "In play only. LEFT, RIGHT: first or second one. The second one again takes it off."},
    {"Fire", "b", Kind::Control, When::Now, kBitB, 0, 0, "In play only. LEFT, RIGHT: first or second one. The second one again takes it off."},
    {"Grenade", "r", Kind::Control, When::Now, kBitR, 0, 0, "In play only. LEFT, RIGHT: first or second one. The second one again takes it off."},
    {"Throw/Self-destruct", "l", Kind::Control, When::Now, kBitL, 0, 0, "On foot, with Two weapons on, throws the one in hand. In a vehicle, out, and it blows up."},
    {"Switch weapon", "switch", Kind::Control, When::Now, kBitSwitch, 0, 0, "With Two weapons on: the first, the second, the pistol. If the button is in use, they swap."},
    {"Start", "start", Kind::Control, When::Now, kBitStart, 0, 0, "To pause, to join and to continue. Escape can be one of its two, and a pad's START or BACK."},
    {"Menu OK", "menu_ok", Kind::Control, When::Now, kMenuOk, 0, 0, "In all the menus. LEFT, RIGHT: first or second one. The second one again takes it off."},
    {"Menu BACK", "menu_back", Kind::Control, When::Now, kMenuBack, 0, 0, "To go back in all the menus. Escape can be one of its two, and the mouse's right button is it too."},
    {"Up", "up", Kind::Control, When::Now, kBitUp, 0, 0, "A key, here and in the menus. LEFT, RIGHT: first or second one. The second one again takes it off."},
    {"Down", "down", Kind::Control, When::Now, kBitDown, 0, 0, "A key, here and in the menus. LEFT, RIGHT: first or second one. The second one again takes it off."},
    {"Left", "left", Kind::Control, When::Now, kBitLeft, 0, 0, "A key, here and in the menus. LEFT, RIGHT: first or second one. The second one again takes it off."},
    {"Right", "right", Kind::Control, When::Now, kBitRight, 0, 0, "A key, here and in the menus. LEFT, RIGHT: first or second one. The second one again takes it off."},
    {"Rewind", "rewind", Kind::Control, When::Now, kRewindControl, 0, 0, "Held in a level, goes back up to a minute. It takes a button that no control has, as a trigger."},
    {"Bug report", "bug", Kind::Control, When::Now, kBugMark, 0, 0, "Marks where a bug starts, then where it ends, with a note, for a report. A pad needs none: its own again takes it off."},
    {"Auto fire", "game.auto_fire", Kind::OnOff, When::Now, 0, 1, 0, "Hold the fire button to keep firing."},
    {"Button icons", "game.button_icons", Kind::Choice, When::Now, 0, 4, 0, "Which buttons the menus show. AUTO goes by what was touched last.", kIconChoices},
    {"Default controls", "", Kind::Action, When::Now, 0, 0, 0, "The buttons above as they came, on the pad and the keyboard, for the player shown."},
    {"GAMEPLAY", nullptr, Kind::Section, When::Now, 0, 0, 0, ""},
    {"Game mode", nullptr, Kind::Modes, When::Now, 0, 0, 0, "ARCADE, MS6-MS7, ORIGINAL or your own, and each of its rules, in a screen of their own."},
    {"Two players", "features.two_players", Kind::OnOff, When::Now, 0, 1, 0, "A second soldier joins with Start on another control. With one pad, player one has the keys."},
    {"Bubble", "features.bubble", Kind::OnOff, When::Now, 0, 1, 1, "Whoever the camera leaves out shows in a little bubble, with the ground they are on."},
    {"Comes down after", "two_players.come_down", Kind::Number, When::Now, 0, 30, 8, "Seconds until who the camera left out drops to the other player. 0 is only by Start."},
    {"Rewind", "features.rewind", Kind::OnOff, When::Now, 0, 1, 1, "Hold its button in a level to go back, up to a minute. From then on, achievements are silver in that game."},
    {"Test menu on Select", "features.cheats", Kind::OnOff, When::Now, 0, 1, 1, "Invincible, weapons, hit boxes and going to any part."},
    {"VIDEO", nullptr, Kind::Section, When::Now, 0, 0, 0, ""},
    {"Arcade sprites", nullptr, Kind::Sprites, When::Now, 0, 0, 0, "Characters, vehicles, shots and explosions with all the arcade's frames. ADVANCED: one by one."},
    {"Backdrop", "features.backdrop", Kind::OnOff, When::Now, 0, 1, 1, "The picture of art/fondo around the game where the window has room, as in full screen, with a frame."},
    {"Art painted on levels", "features.scenery", Kind::OnOff, When::Now, 0, 1, 1, "What art/scenery changes in the levels."},
    {"New colors", "features.palettes", Kind::OnOff, When::Restart, 0, 1, 1, "The colors of palettes.txt."},
    {"White flashes", "features.white_flash", Kind::OnOff, When::Now, 0, 1, 0, "The whole screen white for an instant as a shotgun fires or an aircraft of yours blows up. Careful if light bothers you."},
    {"Shadows", "features.shadows", Kind::OnOff, When::Now, 0, 1, 1, "A shadow on the ground under soldiers, enemies and vehicles, as the sun at noon, whatever their height."},
    {"Frame rate", kFrameRateKey, Kind::Number, When::Now, 0, 1000, 0, "ORIGINAL as the GBA. Higher: moves drawn between the game's steps, that many a second, up to the screen's."},
    {"Achievement notice", "game.achievement_notice", Kind::Choice, When::Now, 0, 2, 2, "What shows as you get one: all of it, its picture alone, or nothing, with no sound.", kNoticeChoices},
    {"Menu animations", "features.menu_motion", Kind::OnOff, When::Now, 0, 1, 1, "The menus put themselves together as they open, plate by plate, and come apart as they close."},
    {"AUDIO", nullptr, Kind::Section, When::Now, 0, 0, 0, ""},
    {"Cleaner sound", "features.better_sound", Kind::OnOff, When::Now, 0, 1, 1, "The same music without the GBA's 8 bits."},
    {"More sounds at once", "features.more_sounds", Kind::OnOff, When::Now, 0, 1, 1, "Sound effects no longer cut each other. Off, the game has 4 at a time."},
    {"Arcade sounds", "features.arcade_sounds", Kind::OnOff, When::Now, 0, 1, 1, "Shots, blows, explosions, voices and screams of the arcade, by sounds.ini, in place of the GBA's."},
    {"Stereo", "features.stereo", Kind::OnOff, When::Now, 0, 1, 1, "The game's own music and sounds to left and right, as its songs pan them. It needs the cleaner sound."},
    {"Music from files", "features.music", Kind::OnOff, When::Now, 0, 1, 1, "The soundtrack of music.ini in place of the game's songs, in stereo."},
    {"Master volume", "sound.master_volume", Kind::Number, When::Now, 0, 100, 100, "How loud all of it is, in percent."},
    {"Music volume", "sound.music_volume", Kind::Number, When::Now, 0, 200, 100, "How loud the music is, in percent. Over 100 only the music from files gets louder."},
    {"Effects volume", "sound.effects_volume", Kind::Number, When::Now, 0, 100, 100, "How loud shots, explosions, voices and the arcade's sounds are, in percent."},
    {"SYSTEM", nullptr, Kind::Section, When::Now, 0, 0, 0, ""},
    {"Faster CPU", "features.overclock", Kind::OnOff, When::Now, 0, 1, 1, "No slowdowns in busy scenes. The game's speed stays the same."},
    {"Less input lag", "features.low_lag", Kind::OnOff, When::Now, 0, 1, 1, "Less time from a button to the picture. Works best with the faster CPU."},
    {"Window mode", "window.fullscreen", Kind::Choice, When::Now, 0, 2, 0, "Window, borderless or exclusive full screen. Alt+Return also changes it, and it stays for the next time.", kWindowModes},
    {"Window size", "window.scale", Kind::Number, When::Now, 1, 8, 3, "How many times the game's size, in a window."},
    {"Credits", "credits", Kind::Action, When::Now, 0, 0, 0, "Whose work is in this game."},
    // What Arcade sprites in VIDEO turns on and off, one by one: a page of that tab, with no tab of its own.
    {"ARCADE SPRITES", nullptr, Kind::Page, When::Now, 0, 0, 0, ""},
    {"All of them", nullptr, Kind::AllSprites, When::Now, 0, 0, 0, "All of these at once. What is off is as the GBA draws it."},
    {"Walter", "features.walter_art", Kind::OnOff, When::Now, 0, 1, 1, "Walter with all the arcade's frames. With any weapon, and what he does by himself."},
    {"Tyra", "features.tyra_art", Kind::OnOff, When::Now, 0, 1, 1, "Tyra with all the arcade's frames. With any weapon, and what she does by herself."},
    {"Weapon effects", "features.weapon_art", Kind::OnOff, When::Now, 0, 1, 1, "What the soldier's weapons fire and the bombs with the arcade's pictures, and the slugs' blue bullets."},
    {"Arcade explosions", "features.sprite_art", Kind::OnOff, When::Now, 0, 1, 1, "Explosions from the pictures in art/sprites."},
    {"Arcade flame shot", "features.flame_shot", Kind::OnOff, When::Now, 0, 1, 1, "The flame shot's fire as the arcade has it. It needs Arcade explosions."},
    {"Slug effects", "features.slug_art", Kind::OnOff, When::Now, 0, 1, 1, "The four slugs with the arcade's pictures: bodies, guns, cannons, missiles and smoke."},
    {"Food", "features.food_art", Kind::OnOff, When::Now, 0, 1, 1, "Food with all of the arcade's frames, and bananas that turn as they fall."},
    {"Old prisoners", "features.prisoner_art", Kind::OnOff, When::Now, 0, 1, 1, "The old prisoners, Hyakutaro and Rumi with all the arcade's frames."},
    {"Recruits", "features.recruit_art", Kind::OnOff, When::Now, 0, 1, 1, "The young prisoners of Mission 1 with more frames to walk and run."},
    {"Soldiers", "features.soldier_art", Kind::OnOff, When::Now, 0, 1, 1, "The common soldier with the arcade's animations: how he moves, his knife, what he throws and how it blows up."},
    {"Shield soldiers", "features.shield_art", Kind::OnOff, When::Now, 0, 1, 1, "The soldiers with a shield with the arcade's animations."},
    {"Bazooka soldiers", "features.bazooka_art", Kind::OnOff, When::Now, 0, 1, 1, "The soldiers with a bazooka with the arcade's animations, their smoke and their parachutes."},
    {"Rifle soldiers", "features.rifle_art", Kind::OnOff, When::Now, 0, 1, 1, "The soldiers with a rifle with the arcade's animations: the bolt, loading, turning and taking cover."},
    {"Mortar soldiers", "features.mortar_art", Kind::OnOff, When::Now, 0, 1, 1, "The soldiers with a mortar, their shells and their smoke with the arcade's animations."},
    {"Divers", "features.diver_art", Kind::OnOff, When::Now, 0, 1, 1, "The diver who throws a rocket, his fall and the rocket, with the arcade's animations."},
    {"Floaters", "features.floater_art", Kind::OnOff, When::Now, 0, 1, 1, "The soldier with a bazooka on a tube in the water, with the arcade's animations."},
    {"Bikers", "features.biker_art", Kind::OnOff, When::Now, 0, 1, 1, "The soldier on a motorbike, the bike he throws at you and its dust, with the arcade's animations."},
    {"Japanese soldiers", "features.japanese_art", Kind::OnOff, When::Now, 0, 1, 1, "The swordsmen of Mission 2 and the Dungeon with all of the arcade's animations, from the picture in art/sprites."},
    {"Natives", "features.native_art", Kind::OnOff, When::Now, 0, 1, 1, "The natives of Mission 3 and the Dungeon with more frames, from Yossho's sprites."},
    {"Bats", "features.bat_art", Kind::OnOff, When::Now, 0, 1, 1, "The bats of Mission 3 with smoother wings."},
    {"Maggots", "features.maggot_art", Kind::OnOff, When::Now, 0, 1, 1, "The maggots of Mission 3 with the arcade's frames, on slopes too."},
    {"Squid and mines", "features.sea_enemies", Kind::OnOff, When::Now, 0, 1, 1, "The squid and the mines under water with the arcade's frames and colors."},
    {"Arcade sea", "features.sea_back", Kind::OnOff, When::Now, 0, 1, 1, "Under water, Metal Slug 5's sea behind and its colors on the rocks."},
    {"Girida-O", "features.girida_art", Kind::OnOff, When::Now, 0, 1, 1, "The green tank drives, starts, recoils, shakes and breaks with all the arcade's frames, and its ball cools."},
    {"Sarubia", "features.sarubia_art", Kind::OnOff, When::Now, 0, 1, 1, "The tall tank jolts, recoils, shakes and breaks with all the arcade's frames and smoke."},
    {"Melty Honey", "features.meltyhoney_art", Kind::OnOff, When::Now, 0, 1, 1, "The tank with a blade and the man at its cannon with all the arcade's frames, in Metal Slug 2's dark colors."},
    {"R-Shobu", "features.rshobu_art", Kind::OnOff, When::Now, 0, 1, 1, "The helicopter with bombs tilts as it flies, with the arcade's rotor, bombs and smoke."},
    {"Marksnell", "features.masknell_art", Kind::OnOff, When::Now, 0, 1, 1, "The small helicopter with the arcade's rotor and the colors of its shots."},
    {"Eaca-B", "features.eacab_art", Kind::OnOff, When::Now, 0, 1, 1, "The blue plane banks as it climbs and dives, and its missiles point where they go."},
    {"Allen Jr.", "features.allen_art", Kind::OnOff, When::Now, 0, 1, 1, "Allen, in Mission 5, with all his frames and the arcade's colors."},
    // Not in a tab: the screen of the modes has them, the mode at its left and its rules at its right, as the player asked. Their help is that screen's too, of two lines of 46 letters.
    {"Game mode", kModeKey, Kind::Hidden, When::Now, 0, 3, kModeCustom, "", kModes},
    {"One hit kills", "features.arcade_life", Kind::OnOff, When::Now, 0, 1, 1, "One hit kills, lives, continues and signs on vehicles. Off, the game's life bar."},
    {"Lives", "arcade.lives", Kind::Number, When::NextMission, 1, 9, 3, "How many lives a mission starts with. From the next mission."},
    {"Credits", "arcade.continues", Kind::Number, When::NextMission, -1, 99, 3, "How many continues a whole game has. INF is free play. From the next mission."},
    {"Difficulty", kDifficultyKey, Kind::Choice, When::Now, 0, 1, 0, "How often enemies attack. It is kept for every file until it is changed here.", kDifficulties},
    {"Harder bosses", "features.arcade_difficulty", Kind::OnOff, When::Now, 0, 1, 1, "Harder attacks, as the arcade's. Their numbers are in arcade_difficulty.ini."},
    {"Soldier Select", "arcade.soldier_select", Kind::OnOff, When::Now, 0, 1, 1, "Choose Walter or Tyra before each mission, and as you come back by a continue."},
    {"Time limit", "features.mission_time", Kind::OnOff, When::Now, 0, 1, 1, "60 to 0, as the arcade: at 0 you die. A death, a part or a fight won restarts it."},
    {"Two weapons", "features.weapon_slots", Kind::OnOff, When::Now, 0, 1, 1, "As Metal Slug 6 and 7: carry two. Switch weapon changes them, Throw lets one go."},
    {"Rush Blaster", "features.rush_blaster", Kind::OnOff, When::Now, 0, 1, 1, "As Metal Slug 6 and 7: quick hits fill a gauge for more points, and coins at MAX."},
    {"Big weapons", "features.big_weapons", Kind::OnOff, When::Now, 0, 1, 1, "The large H, S, R, F and L in six places. X1.5 hurts half as much again, as in MS6."},
    {"Big weapon power", "features.big_damage", Kind::OnOff, When::Now, 0, 1, 1, ""},  // With the one before, in one line.
    {"Abilities", "features.soldier_abilities", Kind::OnOff, When::Now, 0, 1, 1, "Walter takes a hit and has strong grenades. Tyra has fire bombs and hits harder."},
    {"Getting fat", "features.fat_mode", Kind::OnOff, When::Now, 0, 1, 1, "Eat too much and they swell: slower, wider, with a fork and a belt, for a while."},
    {"Cards do nothing", "features.no_cards", Kind::OnOff, When::Now, 0, 1, 1, "The cards you find are kept, but they give no ammo, power, armor or tanks."},
    {"Tanks by mission", "features.arcade_tanks", Kind::OnOff, When::Now, 0, 1, 1, "Red in Mission 2, walker in 3, black in 4, either in 5. And the Slug Copter."},
    {"Open paths", "features.open_paths", Kind::OnOff, When::Now, 0, 1, 1, "The ways that cards open, open without them: in Missions 1 and 3, and the Dungeon."},
    {"Water paths", "features.water_paths", Kind::OnOff, When::Now, 0, 1, 1, "Two roads under water: from the low cave of Mission 3 and a ledge of Mission 4."},
    {"Arcade enemies", "features.arcade_enemies", Kind::OnOff, When::Now, 0, 1, 1, "Shields follow your jumps, riflemen take cover, mortars smoke, and they laugh."},
    {"Arcade deaths", "features.soldier_deaths", Kind::OnOff, When::Now, 0, 1, 1, "Soldiers, natives and bats die by what killed them, with the arcade's blood."},
    {"More Japanese", "features.more_japanese", Kind::OnOff, When::Now, 0, 1, 1, "One more by each, that does not blow up. Strong weapons and fire stop the fuse."},
};
constexpr int kRowCount = static_cast<int>(std::size(g_rows));
constexpr int kRowsShown = 8, kRowHeight = 16, kFirstRowY = 42, kTabsY = 28, kTabsApart = 8, kHelpY = 172, kOptionHintsY = 198;

bool g_options_open = false, g_records_open = false, g_modes_open = false, g_cards_open = false, g_prisoners_open = false, g_part_map_open = false, g_credits_open = false;
int g_section = 0, g_option = 1;  // Rows of g_rows: the section whose tab is open, and the row chosen in it.

// Where a tab's rows end: at the next section.
int section_end(int section) {
    int end = section + 1;
    while (end < kRowCount && g_rows[end].kind != Kind::Section && g_rows[end].kind != Kind::Page && g_rows[end].kind != Kind::Hidden) ++end;
    return end;
}

int row_of_kind(Kind kind) {
    int index = 0;
    while (index < kRowCount - 1 && g_rows[index].kind != kind) ++index;
    return index;
}

// The page of the sprites, and the tab that it is of, which stays marked while the page is open.
bool in_sprites() { return g_rows[g_section].kind == Kind::Page; }
int open_tab() {
    int tab = in_sprites() ? row_of_kind(Kind::Sprites) : g_section;
    while (tab > 0 && g_rows[tab].kind != Kind::Section) --tab;
    return tab;
}

void open_section(int section) {
    g_section = section;
    g_option = section + 1;
}

const char* feature_of(const Row& row) {
    const std::string key(row.key ? row.key : "");
    return key.rfind("features.", 0) == 0 ? row.key + 9 : nullptr;
}

// The window's mode and size as the settings have them. Alt+Return and the size's hotkeys change the window by themselves, and what they
// leave is saved here, so the next start is as this one ended. Only a change is saved: what the command line asked for at the start is not.
constexpr const char* kWindowModeKey = "window.fullscreen";
constexpr const char* kWindowScaleKey = "window.scale";
int g_window_mode_kept = -1, g_window_scale_kept = -1;
bool g_window_scale_waits = false;  // A size chosen in full screen, for when it is a window again.

void keep_window() {
    if (g_host_window_mode < 0) return;
    if (g_window_mode_kept < 0) {
        g_window_mode_kept = g_host_window_mode;
        g_window_scale_kept = g_host_window_scale;
        return;
    }
    // What the options asked for is taken at the next pump: until then the window still has the old one.
    if (g_host_window_mode_asked < 0 && g_host_window_mode != g_window_mode_kept) {
        g_window_mode_kept = g_host_window_mode;
        msa::save_setting(kWindowModeKey, std::to_string(g_window_mode_kept));
    }
    if (g_host_window_mode == 0 && g_host_window_scale_asked < 0 && g_host_window_scale != g_window_scale_kept && g_host_window_scale >= 1) {
        if (g_window_scale_waits) g_host_window_scale_asked = g_window_scale_kept;
        else {
            g_window_scale_kept = g_host_window_scale;
            msa::save_setting(kWindowScaleKey, std::to_string(g_window_scale_kept));
        }
    }
    if (g_host_window_mode == 0) g_window_scale_waits = false;
}

void read_rows() {
    for (Row& row : g_rows) {
        if (!row.key || row.kind == Kind::Control || row.kind == Kind::Action) continue;
        const std::string text = msa::setting(row.key);
        if (row.key == kFrameRateKey) {
            const std::string smooth = msa::setting(kSmoothKey);
            row.value = smooth.empty() || std::atoi(smooth.c_str()) == 0 ? 0 : frame_rate_shown(text.empty() ? row.high : std::atoi(text.c_str()));
            continue;
        }
        if (row.key == kDifficultyKey && text.empty()) {
            row.value = gbarecomp::active_bus() != nullptr && msa::read8(kDifficultyByte) != 0u ? 1 : 0;
            continue;
        }
        row.value = text.empty() ? row.otherwise : std::atoi(text.c_str());
        row.value = std::clamp(row.value, row.low, row.high);
    }
}

Row* row_of(const char* key) {
    for (Row& row : g_rows) {
        if (row.key && std::string(row.key) == key) return &row;
    }
    return nullptr;
}

int game_mode() {
    const Row* mode = row_of(kModeKey);
    return mode ? mode->value : kModeCustom;
}

const Preset* preset_of(const Row& row) {
    for (const Preset& preset : kPresets) {
        if (row.key && std::string(row.key) == preset.key) return &preset;
    }
    return nullptr;
}

// What a mode has for a rule, or kLeftToThePlayer, as all of them in CUSTOM.
int value_in(const Preset& preset, int mode) {
    return mode == kModeArcade ? preset.arcade : mode == kModeSixSeven ? preset.six_seven : mode == kModeOriginal ? preset.original : kLeftToThePlayer;
}

}  // namespace

// What ORIGINAL sets, for a game with no pictures of its own menus, where no mode can be chosen.
std::vector<std::pair<std::string, int>> msa::original_rules() {
    std::vector<std::pair<std::string, int>> rules{{kModeKey, kModeOriginal}};
    for (const Preset& preset : kPresets) {
        if (preset.original != kLeftToThePlayer) rules.emplace_back(preset.key, preset.original);
    }
    return rules;
}

namespace {

// A rule the game's mode sets: it changes only in CUSTOM, or where the mode leaves it to the player.
bool set_by_mode(const Row& row) {
    const Preset* const preset = preset_of(row);
    return preset != nullptr && value_in(*preset, game_mode()) != kLeftToThePlayer;
}

// Where a rule's own value waits while the mode is not CUSTOM: [custom], by its key with the dot as an underscore.
std::string custom_key(const char* key) {
    std::string name(key);
    std::replace(name.begin(), name.end(), '.', '_');
    return "custom." + name;
}

void store_row(Row& row);

// The rules as a mode has them, written as their rows would: in settings.ini, and a feature at once. Those it leaves to the player get what the player had, only as the mode is chosen.
void put_mode(int mode, bool chosen) {
    for (const Preset& preset : kPresets) {
        Row* row = row_of(preset.key);
        if (!row) continue;
        int value = value_in(preset, mode);
        if (value == kLeftToThePlayer) {
            const std::string kept = msa::setting(custom_key(preset.key).c_str());
            if (!chosen || (kept.empty() && mode == kModeCustom)) continue;
            value = kept.empty() ? row->otherwise : std::clamp(std::atoi(kept.c_str()), row->low, row->high);
        }
        if (row->value == value) continue;
        row->value = value;
        store_row(*row);
    }
}

// A file whose mode says ARCADE or ORIGINAL but whose rules say other, as by a hand, gets the mode's.
void keep_mode() {
    if (game_mode() != kModeCustom) put_mode(game_mode(), false);
}

void change_row(Row& row, int by) {
    if (set_by_mode(row)) return;
    if (row.key == kFrameRateKey) {
        const std::vector<int> rates = frame_rates();
        const int count = static_cast<int>(rates.size());
        int at = 0;
        for (int i = 0; i < count; ++i)
            if (rates[static_cast<std::size_t>(i)] <= row.value) at = i;
        row.value = rates[static_cast<std::size_t>(((at + by) % count + count) % count)];
        store_row(row);
        return;
    }
    const int range = row.high - row.low + 1;
    // A volume goes by fives, and stops at its ends.
    if (std::string(row.key).rfind("sound.", 0) == 0) row.value = std::clamp(row.value + by * 5, row.low, row.high);
    else row.value = row.low + (((row.value - row.low + by) % range) + range) % range;
    store_row(row);
}

// The game's mode, from its screen in Base Camp: what CUSTOM has goes to its own section as it is left, and the rules are the new mode's at once.
void choose_mode(int mode) {
    Row* const row = row_of(kModeKey);
    if (row == nullptr || row->value == mode) return;
    for (const Preset& preset : kPresets) {
        const Row* const rule = row_of(preset.key);
        if (rule != nullptr && value_in(preset, row->value) == kLeftToThePlayer) msa::save_setting(custom_key(preset.key).c_str(), std::to_string(rule->value));
    }
    row->value = mode;
    msa::save_setting(kModeKey, std::to_string(mode));
    put_mode(mode, true);
}

void store_row(Row& row) {
    if (row.key == kFrameRateKey) {
        msa::save_setting(kSmoothKey, row.value != 0 ? "1" : "0");
        if (row.value != 0) msa::save_setting(kFrameRateKey, std::to_string(row.value));
        msa::set_feature("smooth_motion", row.value != 0);
        return;
    }
    msa::save_setting(row.key, std::to_string(row.value));
    if (std::string(row.key) == kWindowModeKey) {
        g_host_window_mode_asked = row.value;
        g_window_mode_kept = row.value;
        return;
    }
    if (std::string(row.key) == kWindowScaleKey) {
        // In full screen the window has no size to change: it gets this one when it is a window again.
        g_window_scale_kept = row.value;
        if (g_host_window_mode == 0) g_host_window_scale_asked = row.value;
        else g_window_scale_waits = true;
        return;
    }
    if (row.key == kDifficultyKey) {
        write_byte(kDifficultyByte, static_cast<std::uint32_t>(row.value));
        write_byte(kRank, row.value != 0 ? kRankHard : kRankNormal);
        return;
    }
    if (const char* feature = feature_of(row)) {
        if (row.when == When::Now) msa::set_feature(feature, row.value != 0);
    }
}

// How many of the sprites' rows are on, and all of them at once: on, but if all are.
int sprites_on(int* all) {
    const int first = row_of_kind(Kind::AllSprites) + 1, end = section_end(first - 1);
    int on = 0;
    for (int index = first; index < end; ++index) on += g_rows[index].value != 0 ? 1 : 0;
    *all = end - first;
    return on;
}

void switch_sprites() {
    int all = 0;
    const int wanted = sprites_on(&all) == all ? 0 : 1, first = row_of_kind(Kind::AllSprites) + 1;
    for (int index = first; index < first + all; ++index) {
        Row& row = g_rows[index];
        if (row.value == wanted) continue;
        row.value = wanted;
        store_row(row);
    }
}

std::string value_text(const Row& row) {
    if (row.kind == Kind::Sprites || row.kind == Kind::AllSprites) {
        int all = 0;
        const int on = sprites_on(&all);
        return on == all ? "ON" : on == 0 ? "OFF" : "SOME";
    }
    if (row.key == kFrameRateKey) return row.value == 0 ? "ORIGINAL" : std::to_string(row.value);
    if (row.kind == Kind::OnOff) return row.value != 0 ? "ON" : "OFF";
    if (row.kind == Kind::Choice) return row.names[row.value];
    if (row.value < 0) return "INF";
    if (std::string(row.key) == "window.scale") return "x" + std::to_string(row.value);
    return std::to_string(row.value);
}

// As many lines as it takes, by words.
std::vector<std::string> wrapped(const std::string& text, std::size_t width) {
    std::vector<std::string> lines;
    std::string line;
    std::size_t at = 0u;
    while (at < text.size()) {
        std::size_t stop = text.find(' ', at);
        if (stop == std::string::npos) stop = text.size();
        const std::string word = text.substr(at, stop - at);
        if (!line.empty() && line.size() + 1u + word.size() > width) {
            lines.push_back(line);
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
        at = stop + 1u;
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}

// One of this port's own screens on its way out: it is there, and takes no buttons, for the frames that it takes.
enum class Own { None, Options, Modes, Records, Cards, Prisoners, Map, Credits };
constexpr int kLeaveFrames = 11;
Own g_leaving = Own::None;
int g_leave_left = 0;

bool& is_open(Own screen) {
    return screen == Own::Credits ? g_credits_open : screen == Own::Options ? g_options_open : screen == Own::Modes ? g_modes_open : screen == Own::Records ? g_records_open : screen == Own::Cards ? g_cards_open : screen == Own::Map ? g_part_map_open : g_prisoners_open;
}

void gone(Own screen) {
    is_open(screen) = false;
    g_leaving = Own::None;
    g_leave_left = 0;
    g_until_released = g_wait_release = true;  // Nor is that button for what is behind.
}

void leave(Own screen) {
    if (!motion_on()) {
        gone(screen);
        return;
    }
    g_leaving = screen;
    g_leave_left = kLeaveFrames;
}

// What changes in the options as they are used: another tab, whose rows come in from the side it is at, a value, and where the band of light and the rows are.
int g_tab_clock = kBuilt, g_tab_side = 1, g_value_clock = kBuilt;
int g_options_first = 0;  // The first row in view of the tab that is open.
double g_band_row = 0.0, g_rows_scroll = 0.0, g_line_middle = 0.0, g_line_width = 0.0;

void go_to_tab(int section, int side) {
    g_tab_clock = 0;
    g_tab_side = side;
    g_menu_song = kChosenSound;
    g_options_first = 0;
    open_section(section);
}

// Back from the sprites' page to their row, in its tab.
void leave_sprites() {
    go_to_tab(open_tab(), -1);
    g_option = row_of_kind(Kind::Sprites);
}

void open_options() {
    if (in_sprites()) open_section(open_tab());
    read_rows();
    keep_mode();
    remember_controls();
    g_listening = -1;
    g_slot = 0;
    g_options_first = 0;
    g_options_open = true;
    g_capture = true;
    g_tab_clock = g_value_clock = kBuilt;
    g_line_width = 0.0;
}

void close_options() {
    leave(Own::Options);
    g_menu_song = kChosenSound;
}

void open_modes();
void open_credits();
constexpr const char* kModesSeenKey = "game.modes_seen";

void options_step() {
    if (g_listening >= 0) {
        listen_step();
        return;
    }
    tick(g_tab_clock);
    tick(g_value_clock);
    if (g_pressed & kR) {
        const int next = section_end(open_tab());
        go_to_tab(next < kRowCount && g_rows[next].kind == Kind::Section ? next : 0, 1);
    } else if (g_pressed & kL) {
        int previous = open_tab() == 0 ? kRowCount - 1 : open_tab() - 1;
        while (g_rows[previous].kind != Kind::Section) --previous;
        go_to_tab(previous, -1);
    }
    const int first = g_section + 1, count = section_end(g_section) - first;
    if (g_repeated & kDown) g_option = first + (g_option - first + 1) % count;
    if (g_repeated & kUp) g_option = first + (g_option - first + count - 1) % count;
    if (g_repeated & (kUp | kDown)) g_menu_song = kCursorSound;
    Row& row = g_rows[g_option];
    const int side = (g_repeated & kRight) ? 1 : (g_repeated & kLeft) ? -1 : (g_pressed & kA) ? 1 : 0;
    if (((g_repeated & (kLeft | kRight)) && row.kind != Kind::Control && row.kind != Kind::Action) || (g_pressed & kA)) {
        g_value_clock = 0;
        g_menu_song = kChosenSound;
    }
    if (row.kind == Kind::Player) {
        if (side != 0) g_controls_player = 1 - g_controls_player;
    } else if (row.kind == Kind::Device) {
        if (side != 0) {
            const int device = (host_device(g_controls_player) + side + 4) % 4;
            host_set_device(g_controls_player, device);
            msa::save_keybind("devices", g_controls_player == 0 ? "player1" : "player2", kDeviceWords[device]);
        }
    } else if (row.kind == Kind::Control) {
        if ((g_repeated & (kLeft | kRight)) && !is_single(row.low)) {
            g_slot = 1 - g_slot;
            g_menu_song = kCursorSound;
        }
        // The second player has no menu buttons of its own.
        if ((g_pressed & kA) && !(g_controls_player == 1 && row.low >= kMenuOk)) {
            g_listening = row.low;
            g_listen_left = kListenFrames;
            g_listen_armed = g_listen_denied = false;
        }
    } else if (row.kind == Kind::Modes) {
        if ((g_pressed & kA) || (g_repeated & kRight)) open_modes();
    } else if (row.kind == Kind::Sprites && (g_pressed & kA)) {
        go_to_tab(row_of_kind(Kind::Page), 1);
        return;
    } else if (row.kind == Kind::Sprites || row.kind == Kind::AllSprites) {
        if (side != 0) switch_sprites();
    } else if (row.kind == Kind::Action) {
        if ((g_pressed & kA) && std::string(row.key) == "credits") {
            open_credits();
        } else if (g_pressed & kA) {
            default_controls();
            g_wait_release = true;
        }
    } else if (g_repeated & kRight) change_row(row, 1);
    else if (g_repeated & kLeft) change_row(row, -1);
    else if ((g_pressed & kA) && row.kind != Kind::Number) change_row(row, 1);
    if ((g_pressed & kB) && in_sprites()) leave_sprites();
    else if (g_pressed & (kB | kStart)) close_options();
}

// Where things go in the options: as this file lays them out on a back of the menus, in a window, or on the player's picture of the screen, of 640 by
// 448, which has, in the canvas's pixels, the title on a plate from 124 to 197 and row 7 to 25, a bar of five cells for the tabs' names between the
// lines at kOwnTabLines, rows 35 to 53, and a box for the rows and their help, from 17,61 to 305,201, over a band for the buttons' hints.
//
// On a window with several pixels for each of the canvas's the letters are smaller, by "size", and what that leaves goes between the rows, which on
// the canvas touch one another: 15 of a letter's 16 rows are ink. "beside" is how far down its row a small letter goes next to a tall one.
struct OptionsLayout {
    int rows, first_row, cursor, label, value_right, tag, scroll, help_x, help_y, hints_y;
    double row_height = kRowHeight, size = 1.0, beside = 4.0, help_height = 9.0;
    std::size_t help_letters = 36;
};
constexpr OptionsLayout kPlainOptions = {kRowsShown, kFirstRowY, 14, 24, 248, 252, 300, 14, kHelpY, kOptionHintsY};
constexpr OptionsLayout kOwnOptions = {6, 64, 21, 31, 236, 240, 297, 19, 172, 208, 17.4};
constexpr OptionsLayout kFinePlainOptions = {kRowsShown, 44, 14, 24, 251, 258, 300, 14, kHelpY, kOptionHintsY, 15.6, 0.72, 3.0, 9.0, 48};
constexpr OptionsLayout kFineOwnOptions = {7, 65, 22, 31, 244, 252, 296, 22, 176, 209, 15.5, 0.72, 3.0, 8.2, 47};
constexpr int kOwnTabLines[] = {8, 79, 153, 206, 254, 311}, kOwnTabsMiddle = 44, kOwnPlateLeft = 123, kOwnPlateRight = 198, kOwnTabButtonsMiddle = 21;
constexpr Way kHintsWay = {0, 12, 1, 1, 0, 26, 9};  // The buttons' hints, on all the screens.
constexpr double kFineTabs = 0.85, kFineHints = 0.85, kFineTabButtons = 0.75;
// A control's two, each a button of the pad and a key of up to 5 letters.
constexpr double kSlotWidth = kIconSize + kHintGap + 48, kSlotsApart = kSlotWidth + 6;

// The hints of the sprites' row, whose sides change it and whose OK opens its page.
void draw_sprites_hints() {
    const bool both_sides = family_shown() == Family::Keyboard;
    const Hint set = {both_sides ? kBitRight : kBitLeft, "SET"}, open = {kBitA, "ADVANCED"}, back = {kBitB, "BACK"};
    const int sides = both_sides ? button_width(kBitLeft) + kHintGap : 0;
    int x = -(sides + hint_width(set) + hint_width(open) + hint_width(back) + 2 * kHintsApart) / 2;
    if (both_sides) draw_button(kBitLeft, x, 0);
    x += sides;
    draw_hint(set, x, 0);
    draw_hint(open, x += hint_width(set) + kHintsApart, 0);
    draw_hint(back, x + hint_width(open) + kHintsApart, 0);
}

// The hints of a row that changes, around a middle. A number only goes with the sides, which on a pad are one icon.
void draw_change_hints(bool number, const char* word) {
    const bool both_sides = number && family_shown() == Family::Keyboard;
    const Hint set = {number ? (both_sides ? kBitRight : kBitLeft) : kBitA, word}, back = {kBitB, "BACK"};
    const int sides = both_sides ? button_width(kBitLeft) + kHintGap : 0;
    int x = -(sides + hint_width(set) + kHintsApart + hint_width(back)) / 2;
    if (both_sides) draw_button(kBitLeft, x, 0);
    x += sides;
    draw_hint(set, x, 0);
    draw_hint(back, x + hint_width(set) + kHintsApart, 0);
}

// What the row chosen does, under the rows.
void draw_options_help(const OptionsLayout& at, bool waiting) {
    const Moving moving({0, 8, 1, 1, 0, 24, 9}, g_clock);
    const Row& row = g_rows[g_option];
    const char* applies = row.when == When::Now ? "Changes now." : row.when == When::NextMission ? "Changes from the next mission." : "Changes when the game starts again.";
    const bool one = row.kind == Kind::Control && is_single(row.low), keys = row.kind == Kind::Control && is_direction(row.low);
    const std::string asked = std::string(g_listen_denied ? "That one is all another control has. " : "") + "Press the " + std::string(one ? "new" : g_slot == 0 ? "first" : "second") + (keys ? " key for " : " button or key for ") + std::string(row.label) + ". This ends in " +
                              std::to_string((g_listen_left + 59) / 60) + ".";
    // With a change waiting for it the last line says so, and there is no room for both.
    std::string help = waiting && row.when == When::Restart ? std::string(row.help) : std::string(row.help) + " " + applies;
    if (row.kind == Kind::Modes || row.kind == Kind::Sprites) help = row.help;
    // Who plays with what, as it is now, with the pads connected: the two lines of the device row.
    if (row.kind == Kind::Device) help = "P1: " + plays_with(0) + ". P2: " + plays_with(1) + ". " + std::to_string(host_pad_count()) + " pads connected.";
    const std::vector<std::string> lines = wrapped(g_listening >= 0 ? asked : help, at.help_letters);
    for (std::size_t i = 0; i < lines.size() && i < (waiting ? 2u : 3u); ++i) write_from(g_small, at.help_x, at.help_y + static_cast<double>(i) * at.help_height, at.size, lines[i], &g_gray);
    // 36 letters, as wide as the help's lines.
    if (waiting) write_from(g_small, at.help_x, at.help_y + 2.0 * at.help_height, at.size, "Restart the game to apply changes.", &g_yellow);
}

// A back as the options' own puts itself together in three plates: the box, from below, the tabs' bar, from the left, and the title's, from above, with what more goes on them. The bar
// goes from one row to the other.
template <typename More>
void three_plates(const char* name, int bar_top, int bar_bottom, More&& more) {
    const Way box = {0, 166, 1, 1, 1, 0, 11, Ease::Slam}, bar = {-322, 0, 1, 1, 1, 3, 12, Ease::Slam}, plate = {0, -30, 1, 1, 1, 11, 8, Ease::Slam};
    {
        const double top = bar_top, bottom = bar_bottom;
        const Moving plates({{0, bottom, kWidth, kHeight - bottom, box}, {0, top, kWidth, bottom - top, bar}, {0, 0, kWidth, top, plate}}, g_clock);
        back_of_the_screen(name);
        more();
    }
    if (g_to_layer) light_on_the_back(name, g_clock - 18);
    plates_meet(hits(box), 0, bar_bottom, kWidth, bar_bottom, 0.7);
    plates_meet(hits(bar), kWidth, bar_top + 2, kWidth, bar_bottom, 0.9);
    plates_meet(hits(plate), 118, bar_top, 203, bar_top, 0.6);
}

void draw_options() {
    const bool own = back_set("backopts") != nullptr;
    const bool fine = has_fine_layer();
    const OptionsLayout& at = fine ? (own ? kFineOwnOptions : kFinePlainOptions) : own ? kOwnOptions : kPlainOptions;
    // How far the menus' help and hints come from, and the rows, one after another, from a side: the right as the screen opens, or that of the tab gone to.
    const bool new_tab = g_tab_clock < 40;
    const double rows_clock = new_tab ? g_tab_clock : g_clock;
    int tabs = 0, tabs_width = -kTabsApart;
    for (const Row& row : g_rows) {
        if (row.kind != Kind::Section) continue;
        ++tabs;
        tabs_width += static_cast<int>(std::string(row.label).size()) * g_small.width + kTabsApart;
    }
    // The picture's cells are for the tabs there are: with another number of them, the names in a row as on the plain back.
    const bool in_cells = own && tabs + 1 == static_cast<int>(std::size(kOwnTabLines));
    if (own) {
        three_plates("backopts", 28, 60, [] {});
        // What changes the tabs, at the sides of the title's plate.
        const Moving moving({0, 0, 0.3, 0.3, 0, 17, 9, Ease::Pop}, g_clock, kWidth / 2.0, kOwnTabButtonsMiddle);
        const double size = fine ? kFineTabButtons : 1.0;
        const Placed left(kOwnPlateLeft - 5, kOwnTabButtonsMiddle, size);
        draw_button(kBitL, -button_width(kBitL), -kIconSize / 2);
        const Placed right(kOwnPlateRight + 5, kOwnTabButtonsMiddle, size);
        draw_button(kBitR, 0, -kIconSize / 2);
    } else {
        menu_back("backfile");
        // Under the help's small gray letters, which a back can make hard to read.
        see_through(6, kHelpY - 5, kWidth - 12, kHeight - 6 - (kHelpY - 5));
        window(2, 2, kWidth - 4, kHeight - 4, false);
        write_centered(g_big, kWidth / 2, 9, "OPTIONS");
        // The tabs, with what changes them at the sides of the title.
        draw_button(kBitL, 14, 8);
        draw_button(kBitR, 306 - button_width(kBitR), 8);
        g_to_layer = fine;
    }
    const int tab_open = open_tab();
    int tab_x = (kWidth - tabs_width) / 2, tab = 0;
    for (int index = 0; index < kRowCount; ++index) {
        if (g_rows[index].kind != Kind::Section) continue;
        const int width = static_cast<int>(std::string(g_rows[index].label).size()) * g_small.width;
        const double middle = in_cells ? (kOwnTabLines[tab] + 1 + kOwnTabLines[tab + 1]) / 2.0 : tab_x + width / 2.0;
        const double size = own && fine ? kFineTabs : 1.0, row = own ? kOwnTabsMiddle : kTabsY + 4;
        {
            const Moving moving({0, -9, 1, 1, 0, 14.0 + 2 * tab, 8}, g_clock);
            const Placed placed(middle, row, size);
            write(g_small, -width / 2, -4, g_rows[index].label, index == tab_open ? &g_yellow : &g_gray);
            const double wide = in_cells ? kOwnTabLines[tab + 1] - kOwnTabLines[tab] - 1.0 : width + kTabsApart;
            if (g_listening < 0) spot(middle - wide / 2.0, row - 9.0, wide, 18.0, true, nullptr, [index] {
                if (in_sprites() && index == open_tab()) leave_sprites();
                else if (index != g_section) go_to_tab(index, index > open_tab() ? 1 : -1);
            });
            if (index == tab_open && !g_to_layer) fill(-width / 2, 5, width, 1, rgb(0xF8B800u));
        }
        // The line under the tab that is open, which goes from one to another.
        if (index == tab_open && g_to_layer) {
            if (g_line_width == 0.0) g_line_middle = middle, g_line_width = width * size;
            glide(g_line_middle, middle);
            glide(g_line_width, width * size);
            const Moving moving({0, 0, 0, 1, 0, 22, 10}, g_clock, g_line_middle, row);
            layer_fill(g_line_middle - g_line_width / 2.0, row + 5 * size, g_line_width, size, layer_color(rgb(0xF8B800u)));
        }
        tab_x += width + kTabsApart;
        ++tab;
    }
    if (g_listening < 0) {
        const Moving moving(kHintsWay, g_clock);
        const Placed placed(kWidth / 2, at.hints_y, own && fine ? kFineHints : 1.0);
        if (g_rows[g_option].kind == Kind::Sprites) draw_sprites_hints();
        else draw_change_hints(g_rows[g_option].kind == Kind::Number, g_rows[g_option].kind == Kind::Modes ? "OPEN" : "SET");
    }
    bool waiting = false;
    for (const Row& row : g_rows) {
        if (row.key && row.when == When::Restart && row.value != row.at_start) waiting = true;
    }
    const int rows_end = section_end(g_section);
    // More rows than fit scroll with the one chosen, which stays in view.
    const int row_chosen = g_option - (g_section + 1);
    g_options_first = std::clamp(g_options_first, std::max(0, row_chosen - (at.rows - 1)), row_chosen);
    const int scroll = g_options_first;
    const bool glides = g_to_layer && motion_on() && !g_still;
    if (!glides || g_clock == 0 || g_tab_clock == 0) {
        g_rows_scroll = scroll;
        g_band_row = g_option;
    }
    glide(g_rows_scroll, scroll);
    glide(g_band_row, g_option, 0.45);
    // Past the tags of the rows, in a column of their own on the picture, whose box starts 3 over its first row.
    std::optional<Moving> arrows;
    arrows.emplace(Way{0, 0, 1, 1, 0, 24, 9}, g_clock);
    if (scroll > 0) write(g_small, at.scroll, at.first_row - (own ? 3 : 6), "^", &g_gray);
    if (g_section + 1 + scroll + at.rows < rows_end) write(g_small, at.scroll, static_cast<int>(at.first_row + at.rows * at.row_height) - 10, "v", &g_gray);
    arrows.reset();
    std::optional<Clipped> clipped;
    clipped.emplace(own ? 17.0 : 6.0, at.first_row - 3.0, own ? 306.0 : kWidth - 6.0, at.first_row + at.rows * at.row_height + 1.0);
    // Behind the one chosen, a band of light, which the room between the rows leaves a place for.
    if (fine) {
        const double y = at.first_row + (g_band_row - (g_section + 1) - g_rows_scroll) * at.row_height;
        const Moving moving({0, 0, 0, 1, 0, new_tab ? 0.0 : 16.0, 9}, rows_clock, at.cursor, y);
        layer_fill(at.cursor - 4, y - (at.row_height - 15.0 * at.size) / 2.0 + 0.5, at.scroll - 3 - (at.cursor - 4), at.row_height - 1.0, 0x24FFD060u);
    }
    const int first = static_cast<int>(g_rows_scroll);
    for (int i = 0; i <= at.rows && g_section + 1 + first + i < rows_end; ++i) {
        const int index = g_section + 1 + first + i;
        const Row& row = g_rows[index];
        const double y = at.first_row + (first + i - g_rows_scroll) * at.row_height;
        if (i == at.rows && first == scroll) break;
        const Moving moving(new_tab ? Way{38.0 * g_tab_side, 0, 1, 1, 0, 0.8 * i, 9} : Way{70, 0, 1, 1, 0, 14 + 1.6 * i, 12}, rows_clock);
        const bool chosen = index == g_option;
        const Colors* colors = chosen ? &g_yellow : nullptr;
        if (g_listening < 0 && i < at.rows) {
            const auto point = [index] {
                g_option = index;
                g_menu_song = kCursorSound;
            };
            // A click on a number is less at its left half and more at its right one, and on the rest the next one.
            const double middle = at.value_right - static_cast<double>(row.kind == Kind::Number ? value_text(row).size() : 0u) * g_tall.width * at.size / 2.0;
            const bool number = row.kind == Kind::Number;
            spot(at.cursor - 4, y - 1.0, at.scroll - at.cursor + 4, at.row_height, chosen, point, [number, middle] { press(!number ? kBitA : g_host_mouse.x < middle ? kBitLeft : kBitRight); });
        }
        const auto tag = [&](const char* word, const Colors* in) { write_from(g_small, at.tag, y + at.beside, at.size, word, in); };
        const auto value = [&](const std::string& text, const Colors* in) {
            // One that has just changed is larger for a moment.
            const double width = static_cast<double>(text.size()) * g_tall.width * at.size;
            const Moving pop({0, 0, 1.4, 1.4, 1, 0, 9}, chosen ? g_value_clock : kBuilt, at.value_right - width / 2.0, y + 8.0 * at.size);
            write_up_to(g_tall, at.value_right, y, at.size, text, in);
        };
        if (chosen) write_from(g_tall, at.cursor, y, at.size, ">", &g_yellow);
        write_from(g_tall, at.label, y, at.size, row.label, colors);
        if (row.kind == Kind::Action) continue;
        if (row.kind == Kind::Player || row.kind == Kind::Device) {
            value(row.kind == Kind::Player ? (g_controls_player == 0 ? "PLAYER 1" : "PLAYER 2") : kDeviceNames[host_device(g_controls_player)], colors);
            tag("NOW", &g_gray);
            continue;
        }
        if (row.kind == Kind::Control && g_controls_player == 1 && row.low >= kMenuOk) {
            value("PLAYER 1", &g_gray);
            continue;
        }
        if (row.kind == Kind::Control) {
            // Its two, side by side, or with whole letters only the one that LEFT and RIGHT are on.
            const bool two = fine && !is_single(row.low);
            const int shown = is_single(row.low) ? 0 : fine ? 0 : chosen ? g_slot : 0;
            for (int slot = shown; slot <= (two ? 1 : shown); ++slot) {
                const double right = at.value_right - (two && slot == 0 ? kSlotsApart * at.size : 0.0), wide = kSlotWidth * at.size;
                const bool here = chosen && (is_single(row.low) || slot == g_slot);
                // The mouse goes to either.
                if (two && g_listening < 0) spot(right - wide - 1.0, y - 1.0, wide + 2.0, at.row_height, here, [index, slot] {
                    g_option = index;
                    g_slot = slot;
                    g_menu_song = kCursorSound;
                });
                if (two && here) layer_fill(right - wide - 1.0, y - 0.5, wide + 2.0, at.row_height - 3.0, 0x40FFD060u);
                if (g_listening == row.low && here) {
                    if (g_listen_left / 8 % 2 == 0) write_up_to(g_tall, right - (two ? 10.0 * at.size : 0.0), y, at.size, "PRESS", &g_yellow);
                } else {
                    const Placed placed(right, y, at.size);
                    draw_controls_of(row.low, slot, 0, 0);
                }
            }
            if (!fine && chosen && !is_single(row.low)) {
                tag(g_slot == 0 ? "1ST" : "2ND", &g_yellow);
                continue;
            }
        } else {
            const std::string text = row.kind == Kind::Modes ? kModes[game_mode()] : value_text(row);
            value(text, text == "OFF" && !chosen ? &g_gray : colors);
        }
        if (row.kind == Kind::Modes || row.kind == Kind::Sprites) {
            tag("OPEN", chosen ? &g_yellow : &g_gray);
            continue;
        }
        const char* when = row.when == When::Now ? "NOW" : row.when == When::NextMission ? "NEXT" : "RESTART";
        const bool pending = row.when == When::Restart && row.value != row.at_start;
        tag(when, pending ? &g_yellow : &g_gray);
    }
    clipped.reset();
    draw_options_help(at, waiting);
    g_to_layer = false;
}

// The map of the missions, whose step has at its data +8 the one chosen, from 1, and at +0 on, for each number, the one it goes to, as they go round.
constexpr std::uint32_t kMapStep = 0x08027B88u, kMapCursor = 8u;
// Where the game has a star for each, on the canvas, for the mouse.
constexpr int kMapStars[][2] = {{97, 98}, {129, 106}, {153, 90}, {169, 162}, {227, 90}, {73, 59}}, kMapStar = 11;
void map_spots() {
    for (std::uint32_t i = 0u; i < kPoolSize; ++i) {
        const std::uint32_t actor = kPool + i * kActorSize;
        if (msa::read32(actor + kActorState) != (kMapStep | 1u)) continue;
        const std::uint32_t data = msa::read32(actor + kActorData);
        for (std::uint32_t mission = 1u; mission <= std::size(kMapStars); ++mission) {
            if (msa::read8(data + mission) != mission) break;  // From here on they are not there yet.
            spot(kMapStars[mission - 1u][0] - kMapStar, kMapStars[mission - 1u][1] - kMapStar, 2 * kMapStar, 2 * kMapStar, msa::read8(data + kMapCursor) == mission, [data, mission] {
                write_byte(data + kMapCursor, mission);
                g_menu_song = kCursorSound;
            });
        }
        return;
    }
}

constexpr int kAlwaysHardY = 171, kHintsY = 206;  // On the screens with nothing else there.

// ----- File Select.

// QUIT, the player's wish of 2026-12-29, as Base Camp's goes back to here: beside DELETE and COPY, and the game knows nothing of it. While it is chosen the game's cursor stays on COPY,
// from which RIGHT goes to it, and gets no buttons but UP. It asks first, and so does BACK in the list of files and in the title.
//
// The list's step, 0x08026B54, has at its data +8 the row, 0 to 3, or 4 for the bar, with +5 then 1 for DELETE and 2 for COPY, and going from the rows to the bar calls two functions that
// shut the row that was open. Bit 0 of +0x16 is the game's own mark that the cursor has moved.
constexpr std::uint32_t kFileListStep = 0x08026B54u, kFileBarSide = 5u, kFileMoved = 0x16u, kFileShutsRow = 0x08026638u, kFileShutsBox = 0x0802665Cu, kCopyTo = 0x15u;
constexpr std::uint32_t kFileDeletes = 0x08026E5Du, kFileCopies = 0x0802701Du, kFileCopiesTo = 0x080270A9u;
constexpr int kFileQuit = 6;
bool g_file_quit = false;
int g_file_goes = -1;  // Where the mouse has it go at the list's next step: a row, kFileDelete, kFileCopy or kFileQuit.

bool g_quit_asks = false, g_quit_yes = false;
int g_quit_clock = kBuilt;

void ask_to_quit() {
    g_quit_asks = true;
    g_quit_yes = false;
    g_quit_clock = 0;
    g_menu_song = kChosenSound;
}

void quit_step() {
    tick(g_quit_clock);
    if (g_repeated & (kLeft | kRight)) {
        const bool yes = (g_repeated & kLeft) != 0;
        if (yes != g_quit_yes) g_menu_song = kCursorSound;
        g_quit_yes = yes;
    }
    if ((g_pressed & (kA | kB | kStart)) == 0) return;
    g_menu_song = kChosenSound;
    if ((g_pressed & kB) == 0 && g_quit_yes) {
        g_host_quit_asked = 1;
        return;
    }
    g_quit_asks = false;
    g_until_released = g_wait_release = true;
}

void file_moves(std::uint32_t data) {
    write_byte(data + kFileMoved, (msa::read8(data + kFileMoved) & 4u) | 1u);
}

void file_list(std::uint32_t) {
    play_menu_song();
    const std::uint32_t actor = g_cpu.R[0], data = msa::read32(actor + kActorData);
    const int asked = g_file_goes;
    g_file_goes = -1;
    if (asked >= 0) {
        g_file_quit = asked == kFileQuit;
        if (asked < kFileDelete) {
            write_byte(data + kFileCursor, static_cast<std::uint32_t>(asked));
            write_byte(data + kFileBarSide, 0u);
            file_moves(data);
        } else {
            if (msa::read8(data + kFileCursor) != kFileDelete) {
                write_byte(data + kFileCursor, static_cast<std::uint32_t>(kFileDelete));
                call_with(kFileShutsRow, actor);
                call_with(kFileShutsBox, actor);
            }
            write_byte(data + kFileBarSide, asked == kFileDelete ? 1u : 2u);
        }
    }
    const auto taken = [](int buttons) { msa::write32(kNewButtons, msa::read32(kNewButtons) & ~static_cast<std::uint32_t>(buttons)); };
    taken(kB);
    if (msa::read8(data + kFileCursor) != kFileDelete) {
        g_file_quit = false;
        return;
    }
    const int pressed = static_cast<int>(msa::read16(kNewButtons));
    if (!g_file_quit) {
        if ((pressed & kRight) == 0 || msa::read8(data + kFileBarSide) != 2u) return;
        g_file_quit = true;
        play_song(kCursorSound);
        taken(kRight);
        return;
    }
    if (pressed & kUp) {
        g_file_quit = false;
        return;
    }
    if (pressed & kLeft) g_file_quit = false;
    if (pressed & (kLeft | kRight | kDown)) play_song((pressed & kLeft) != 0 ? kCursorSound : kDeniedSound);
    taken(kA | kB | kLeft | kRight | kDown | kStart);
}

// With OPTIONS chosen, LEFT and RIGHT would change auto fire unseen, with its sound, and that belongs to the options menu now.
void file_rows(std::uint32_t) {
    if (msa::read8(msa::read32(g_cpu.R[0] + kActorData) + kFileCursor) != kFileOption) return;
    msa::write32(kNewButtons, msa::read32(kNewButtons) & ~static_cast<std::uint32_t>(kLeft | kRight));
}

constexpr const char* kFileLabels[] = {"001", "002", "003", "OPTION"};

// The game's own pieces, on a canvas 80 wider and 64 taller. Its title goes in the middle. Its rows are as wide as the canvas: two columns of them go on, one before what a
// row holds and one after it, so that this stays whole and in the middle, as what the game writes there. Its bar of DELETE and COPY goes in the middle, lower.
constexpr std::uint32_t kFilesTitleId = 0x16Bu, kFilesRowsId = 0x16Au;
constexpr int kFilesRows = 16, kFilesBar = 138;  // Where its rows and its bar start, on the game's picture.
constexpr int kFilesTitleY = 12, kFilesRowsDown = 30, kFilesBarDown = 44, kFilesMiddle = (kWidth - kGameWidth) / 2;
constexpr int kFilesSeamLeft = 40, kFilesSeamRight = 210, kFilesSplit = 125;
// On the bar, by the game's columns: a cap of 7, DELETE's field of 65, what is between the two, COPY's field and another cap. QUIT is a plate of its own, a cap, a field and a cap, and the
// bar goes as much to the left as both take to be in the middle.
constexpr int kBarX = 32, kBarWidth = 176, kBarCap = 7, kBarDelete = 39, kBarCopy = 136, kBarField = 65, kBarEnd = 201, kQuitField = 48, kQuitWidth = 2 * kBarCap + kQuitField, kQuitApart = 10;
constexpr int kBarAside = (kQuitWidth + kQuitApart) / 2, kQuitX = kFilesMiddle + kBarX - kBarAside + kBarWidth + kQuitApart;
constexpr int kBarTop = 184, kBarHeight = 16;
constexpr int kFileRowsTop = 46, kFileRow = 24, kFileRowOpens = 24;  // The row that is open is as much taller.

// Around what is chosen in a row, as the game's own, which is on a layer: Difficulty's NORMAL and HARD.
void cursor_box(int x, int y, int width, int height) {
    const std::uint16_t edge = rgb(0xA83000u), line = rgb(0xF88800u);
    for (int i = 0; i < 2; ++i) {
        const std::uint16_t color = i == 0 ? edge : line;
        fill(x + i + 1, y + i, width - 2 * i - 2, 1, color);
        fill(x + i + 1, y + height - 1 - i, width - 2 * i - 2, 1, color);
        fill(x + i, y + i + 1, 1, height - 2 * i - 2, color);
        fill(x + width - 1 - i, y + i + 1, 1, height - 2 * i - 2, color);
    }
}

std::string upper(std::string words) {
    for (char& c : words) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return words;
}

// What the game writes there, on its bar of DELETE and COPY or in all the rest.
void draw_file_texts(const Layer& text, const Layer& prompts, std::uint32_t state, std::uint32_t data, bool bar, bool on_the_bar) {
    // OPTION's row has the game's one option, auto fire, which is in the options menu now, as its A opens that.
    const bool options = state == kFileList && msa::read8(data + kFileCursor) == kFileOption;
    int options_rows = 0, options_y = 0;
    const std::string difficulty = state != kDifficulty ? "" : msa::read8(data + kDifficultyCursor) == 0u ? "NORMAL" : "HARD";
    for (const Layer* layer : {&text, &prompts}) {
        for (int row = 0; row < kLayerRows; ++row) {
            const std::string& whole = layer->rows[row];
            const std::string line = trimmed(whole);
            if (line.empty()) continue;
            if (line.rfind("A Button : ", 0) == 0 || line.rfind("B Button : ", 0) == 0) continue;
            bool label = false;
            for (const char* name : kFileLabels) label = label || line == name;
            const bool at_bar = bar && row * 8 >= kFilesBar - 2;
            if (at_bar != on_the_bar) continue;
            const int x = label ? 0 : at_bar ? kFilesMiddle - kBarAside : kFilesMiddle, y = row * 8 + (at_bar ? kFilesBarDown : kFilesRowsDown);
            if (options && !label && !at_bar) {
                ++options_rows;
                options_y += y;
                continue;
            }
            for (int hard = 0; hard < 2 && state == kDifficulty; ++hard) {
                const std::string name = kDifficulties[hard];
                const std::size_t there = whole.find(name);
                if (there == std::string::npos) continue;
                spot(x + static_cast<double>(there) * g_white->width - 8, y - 4, static_cast<double>(name.size()) * g_white->width + 16, 16, name == difficulty, [data, hard] {
                    const Row* const row = row_of(kDifficultyKey);
                    if (row != nullptr && set_by_mode(*row)) return;
                    write_byte(data + kDifficultyCursor, static_cast<std::uint32_t>(hard));
                    g_menu_song = kCursorSound;
                });
            }
            const std::size_t at = difficulty.empty() ? std::string::npos : whole.find(difficulty);
            if (at != std::string::npos) cursor_box(x + static_cast<int>(at) * g_white->width - 6, y - 3, static_cast<int>(difficulty.size()) * g_white->width + 12, 14);
            write(*g_white, x, y, whole);
            if (at != std::string::npos) write(*g_white, x + static_cast<int>(at) * g_white->width, y, difficulty, &g_white_yellow);
        }
    }
    if (options_rows != 0) write_centered(*g_white, kWidth / 2, options_y / options_rows, "Sound, picture, controls and more");
}

void draw_file_select(std::uint32_t state, std::uint32_t data) {
    menu_back("backfile");
    read_sprites();
    Layer text, prompts;
    read_layer(1, &text);
    read_layer(0, &prompts);
    // With its bar of DELETE and COPY, or a question in a box that reaches the bottom, which goes with the rows.
    bool bar = false;
    for (const std::string& row : prompts.rows) bar = bar || (row.find("DELETE") != std::string::npos && row.find("COPY") != std::string::npos);
    const int rows_end = bar ? kFilesBar : kGameHeight;
    // Its rows and its bar are behind the rest, whatever OAM's order says of their palette as a whole.
    std::vector<const Sheet*> sheets = sheets_far_to_near();
    std::stable_partition(sheets.begin(), sheets.end(), [](const Sheet* sheet) { return sheet->id == kFilesRowsId; });
    {
        const Way lands = {0, -42, 1, 1, 1, 6, 12, Ease::Slam};
        const Moving moving(lands, g_clock);
        strikes(hits(lands));
        for (const Sheet* sheet : sheets) {
            if (sheet->id == kFilesTitleId) put(*sheet, 0, 0, kGameWidth, kFilesRows, kFilesMiddle, kFilesTitleY);
        }
    }
    if (bar) {
        const Moving moving({0, 52, 1, 1, 1, 12, 13, Ease::Slam}, g_clock);
        for (const Sheet* sheet : sheets) {
            if (sheet->id == kFilesTitleId) continue;
            const int rows = kGameHeight - kFilesBar, y = kFilesBar + kFilesBarDown, x = kFilesMiddle - kBarAside;
            put(*sheet, 0, kFilesBar, kGameWidth, rows, x, y);
            // With QUIT chosen the game has COPY so: each takes the field of the other.
            const bool copy = state == kFileList && msa::read8(data + kFileCursor) == kFileDelete && msa::read8(data + kFileBarSide) == 2u;
            if (g_file_quit) put(*sheet, kBarDelete - 1, kFilesBar, kBarField + 1, rows, x + kBarCopy - 1, y);
            put(*sheet, kBarX, kFilesBar, kBarCap, rows, kQuitX, y);
            put(*sheet, copy == g_file_quit ? kBarCopy : kBarDelete, kFilesBar, kQuitField, rows, kQuitX + kBarCap, y);
            put(*sheet, kBarEnd, kFilesBar, kBarCap, rows, kQuitX + kBarCap + kQuitField, y);
        }
        draw_file_texts(text, prompts, state, data, bar, true);
        write_centered(*g_white, kQuitX + kQuitWidth / 2, kBarTop + 4, "QUIT");
        if (state == kFileList) {
            const int side = msa::read8(data + kFileCursor) == kFileDelete ? static_cast<int>(msa::read8(data + kFileBarSide)) : 0, x = kFilesMiddle + kBarX - kBarAside;
            const auto place = [](int left, int width, bool chosen, int to) {
                spot(left, kBarTop - 2, width, kBarHeight + 4, chosen, [to] { g_file_goes = to; g_menu_song = kCursorSound; });
            };
            place(x, kBarWidth / 2, side == 1, kFileDelete);
            place(x + kBarWidth / 2, kBarWidth / 2, side == 2 && !g_file_quit, kFileCopy);
            place(kQuitX, kQuitWidth, g_file_quit, kFileQuit);
        }
    }
    // Its rows, one under another, with the one chosen open. In the copy's second step that is still the one copied, and what is chosen is where it goes.
    if (state == kFileList || state == kFileDeletes || state == kFileCopies || state == kFileCopiesTo) {
        const bool goes = state == kFileCopiesTo;
        const int cursor = static_cast<int>(msa::read8(data + kFileCursor)), open = goes ? static_cast<int>(msa::read8(data + kCopyTo - 1u)) : cursor;
        for (int row = 0, y = kFileRowsTop; row < (state == kFileList ? 4 : 3); ++row) {
            const int height = kFileRow + (row == open ? kFileRowOpens : 0);
            if (!goes || row != open) spot(8, y, kWidth - 16, height, row == cursor, [data, state, row, goes] {
                g_menu_song = kCursorSound;
                if (state == kFileList) {
                    g_file_goes = row;
                    return;
                }
                write_byte(data + kFileCursor, static_cast<std::uint32_t>(row));
                if (goes) write_byte(data + kCopyTo, static_cast<std::uint32_t>(row));
                file_moves(data);
            });
            y += height;
        }
    }
    {
        // In strips, each a little after the one over it: they come as one that leans.
        std::vector<Slab> strips;
        for (int y = kFilesRows + kFilesRowsDown - 8; y < kHeight; y += 4) strips.push_back({0, 1.0 * y, kWidth, 4, {-kWidth - 24.0, 0, 1, 1, 1, 2 + (y - 38) * 0.11, 15}});
        const Moving moving(strips, g_clock);
        for (const Sheet* sheet : sheets) {
            if (sheet->id == kFilesTitleId) continue;
            const int rows = rows_end - kFilesRows, y = kFilesRows + kFilesRowsDown;
            put(*sheet, 0, kFilesRows, kFilesSplit, rows, 0, y, kFilesSplit + kFilesMiddle, kFilesSeamLeft);
            put(*sheet, kFilesSplit, kFilesRows, kGameWidth - kFilesSplit, rows, kFilesSplit + kFilesMiddle, y, kGameWidth - kFilesSplit + kFilesMiddle, kFilesSeamRight);
        }
        draw_file_texts(text, prompts, state, data, bar, false);
    }
    const Row* const hard = row_of(kDifficultyKey);
    if (state == kDifficulty && hard != nullptr && set_by_mode(*hard)) write_centered(*g_white, kWidth / 2, kAlwaysHardY, std::string("Always ") + kDifficulties[hard->value] + " in " + kModes[game_mode()]);
    // The game names its buttons in only one question, at 0x080849A2. They go as what they are on this pad.
    std::string on_a, on_b;
    for (const Layer* layer : {&text, &prompts}) {
        for (const std::string& row : layer->rows) {
            const std::string line = trimmed(row);
            if (line.rfind("A Button : ", 0) == 0) on_a = upper(line.substr(11));
            if (line.rfind("B Button : ", 0) == 0) on_b = upper(line.substr(11));
        }
    }
    const Moving moving(kHintsWay, g_clock);
    // In Difficulty B does nothing, and in the list of files it is QUIT's.
    if (!on_a.empty()) draw_hints(kWidth / 2, kHintsY, {{kBitA, on_a.c_str()}, {kBitB, on_b.c_str()}});
    else if (state == kFileList) draw_hints(kWidth / 2, kHintsY, {{kBitA, "OK"}, {kBitB, "QUIT"}});
    else if (state == kDifficulty || state == kMenuLeaves) draw_hints(kWidth / 2, kHintsY, {{kBitA, "OK"}});
    else draw_hints(kWidth / 2, kHintsY, {{kBitA, "OK"}, {kBitB, "BACK"}});
}

// ----- Base Camp. The game's own pieces again: its title and its buttons at the left, and its panel, of the size the canvas leaves, with its bar's two halves at
// its bottom corners. What the panel holds is written anew, larger, with the game's cursor around the row chosen, as wide as the panel. The list has one more
// than the game's five, the options, before its last: the game knows nothing of it, and its cursor stays on the row before or after while that one is chosen.

// ----- Records: the best ten scores, best first, in records.ini next to the save (msa::records_file). The final result's screen, between the last
// mission's tally and the ending, gives a place in them to whoever made one, with three letters, and Base Camp's RECORDS shows them. A table for each of the game's modes, the
// player's wish of 2026-12-29, as their rules are not alike: which one a score is for is msa::score_table's to say.

constexpr int kRecordCount = 10, kInitials = 3;
constexpr const char* kRecordsTitle = "HIGH SCORES";
struct Record {
    std::uint32_t score = 0u;
    std::string initials;
};
constexpr int kTables = 4;
std::vector<Record> g_tables[kTables];  // By mode.
constexpr const char* kTableSections[kTables] = {"[arcade]", "[original]", "[custom]", "[ms6-ms7]"};
bool g_records_read = false;
int g_newest_record = -1, g_newest_table = -1;  // The place last given, which the list shows in another color, until the game closes.

// Before anyone has made one: the two soldiers, from 500,000 down.
void default_records() {
    static const char* const kNames[] = {"WAL", "TYR"};
    for (std::vector<Record>& table : g_tables) {
        table.clear();
        for (int i = 0; i < kRecordCount; ++i) table.push_back({static_cast<std::uint32_t>(500000 - i * 50000), kNames[i % 2]});
    }
}

std::string initials_of(std::string text) {
    for (char& c : text) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    text.resize(kInitials, ' ');
    return text;
}

// A line each, "score initials", best first, under the name of its mode. Those with none over them are from before there were four, and nobody knows with which rules they were made:
// CUSTOM's. Lines it does not understand are left out.
void read_records() {
    if (g_records_read) return;
    g_records_read = true;
    default_records();
    std::ifstream file(msa::records_file());
    if (!file) return;
    std::vector<Record> read[kTables];
    int table = kModeCustom;
    for (std::string line; std::getline(file, line);) {
        line = line.substr(0, line.find('#'));
        const std::size_t start = line.find_first_not_of(" \t\r");
        for (int i = 0; i < kTables; ++i)
            if (line.rfind(kTableSections[i], 0) == 0) table = i;
        if (start == std::string::npos || !std::isdigit(static_cast<unsigned char>(line[start]))) continue;
        char* end = nullptr;
        const unsigned long score = std::strtoul(line.c_str() + start, &end, 10);
        std::string rest(end);
        if (!rest.empty() && rest.front() == ' ') rest.erase(0, 1);
        while (!rest.empty() && (rest.back() == '\r' || rest.back() == '\n')) rest.pop_back();
        read[table].push_back({static_cast<std::uint32_t>(std::min<unsigned long>(score, 99999999ul)), initials_of(rest)});
    }
    for (int i = 0; i < kTables; ++i) {
        if (read[i].empty()) continue;
        std::stable_sort(read[i].begin(), read[i].end(), [](const Record& a, const Record& b) { return a.score > b.score; });
        read[i].resize(kRecordCount, {0u, "---"});
        g_tables[i] = read[i];
    }
}

void save_records() {
    const std::filesystem::path path(msa::records_file());
    std::error_code error;
    if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path(), error);
    std::ofstream file(path, std::ios::trunc);
    if (!file) {
        std::fprintf(stderr, "[msa] records: could not write %s\n", path.string().c_str());
        return;
    }
    file << "# The best scores of each mode, best first: the score, a space, and three letters. Written by the game at the end of each run.\n";
    for (int i = 0; i < kTables; ++i) {
        file << kTableSections[i] << '\n';
        for (const Record& record : g_tables[i]) file << record.score << ' ' << initials_of(record.initials) << '\n';
    }
    std::fprintf(stderr, "[msa] records: written to %s\n", path.string().c_str());
}

// The place a score would take, or -1. It has to be more than the one it pushes down.
int record_place(std::uint32_t score) {
    read_records();
    if (score == 0u) return -1;
    for (int i = 0; i < kRecordCount; ++i) {
        if (score > g_tables[msa::score_table()][static_cast<std::size_t>(i)].score) return i;
    }
    return -1;
}

void add_record(std::uint32_t score, const std::string& initials) {
    const int place = record_place(score);
    if (place < 0) return;
    std::vector<Record>& table = g_tables[msa::score_table()];
    table.insert(table.begin() + place, {score, initials_of(initials)});
    table.resize(kRecordCount);
    g_newest_record = place;
    g_newest_table = msa::score_table();
    if (place == 0) msa::achieved("first");
}

const char* place_suffix(int place) {
    return place == 0 ? "ST" : place == 1 ? "ND" : place == 2 ? "RD" : "TH";
}

// Their back: the player's picture for it if there is one (set "backrec"), or the map's, darker so that the letters stand out.
void records_back() {
    if (back_set("backrec") != nullptr) {
        menu_back("backrec");
        return;
    }
    menu_back("backmap");
    see_through(0, 0, kWidth, kHeight);
}

// Their place, as "1ST": the number in the big letters, and the two small ones at its foot. Its right side at right.
void draw_place(int place, int right, int y, const Colors* colors = nullptr) {
    const std::string number = std::to_string(place + 1);
    write(g_big, right - 16 - static_cast<int>(number.size()) * g_big.width, y, number, colors);
    write(*g_white, right - 16, y + g_big.height - g_white->height, place_suffix(place), colors);
}

void draw_digits_right(const Font& font, int right, int y, const std::string& digits, const Colors* colors = nullptr) {
    write(font, right - static_cast<int>(digits.size()) * font.width, y, digits, colors);
}

// Behind the result, as the arcade has it: the player's two blueprints, the tank from the front and from its side (set "recfaces"), as the faces of a
// cube that turns to the left around an upright axis, seen from in front, a face every kCubeQuarter frames, at an even speed. The face going away
// narrows to the left as the next one comes in at the right, each as wide as its side of the cube shows, the cube's middle in the canvas's.
// Without the set, the records' back.
constexpr int kCubeQuarter = 132;  // 2.2 seconds, as a face takes to go by in the player's video of the arcade.

void draw_cube_back(int frames) {
    const Font* faces = back_set("recfaces");
    if (faces == nullptr || faces->pixels.size() < static_cast<std::size_t>(faces->width) * faces->height * 2u) {
        records_back();
        return;
    }
    // On the layer, with what goes over it, as a face that turns is narrower than its picture and here would lose its lines.
    if (!g_over_another) fill(0, 0, kWidth, kHeight, kDraws);
    g_to_layer = has_layer();
    fill(0, 0, kWidth, kHeight, kDraws);
    const int width = faces->width, height = faces->height, top = (kHeight - height) / 2;
    const int turn = frames / kCubeQuarter;
    const double angle = (frames % kCubeQuarter) * 1.5707963267948966 / kCubeQuarter, half = width / 2.0, middle = kWidth / 2.0;
    const double left = middle - half * (std::cos(angle) + std::sin(angle)), seam = middle + half * (std::cos(angle) - std::sin(angle));
    const double right = middle + half * (std::cos(angle) + std::sin(angle));
    const auto face = [&](int which) { return faces->pixels.data() + static_cast<std::size_t>(which % 2) * width * height; };
    if (g_to_layer) {
        layer_put(layer_picture(face(turn), width, height), left, top, seam - left, height);
        layer_put(layer_picture(face(turn + 1), width, height), seam, top, right - seam, height);
        return;
    }
    // Each column of the canvas takes the column of its face that falls on it.
    for (int x = std::max(0, static_cast<int>(std::floor(left))); x < std::min(kWidth, static_cast<int>(std::ceil(right))); ++x) {
        const double at = x + 0.5;
        if (at < left || at >= right) continue;
        const bool going = at < seam;
        const double from = going ? left : seam, to = going ? seam : right;
        if (to - from < 0.5) continue;
        const int column = std::clamp(static_cast<int>((at - from) / (to - from) * width), 0, width - 1);
        const std::uint16_t* pixels = face(going ? turn : turn + 1);
        for (int row = 0; row < height; ++row) {
            const int y = top + row;
            if (y < 0 || y >= kHeight) continue;
            const std::uint16_t color = pixels[row * width + column];
            if (color & kDraws) g_picture[y][x] = color;
        }
    }
}

// The list, from Base Camp: its rows come one by one from the first, each kRecordEvery frames. L and R, or the sides, go from one mode's table to another's, and to the achievements.
constexpr int kRecordsTitleY = 4, kRecordsTabsY = 25, kRecordsFirstY = 40, kRecordsApart = 16, kRecordEvery = 5;
constexpr int kRecordsPlaceRight = 74, kRecordsScoreRight = 232, kRecordsInitialsX = 248;
constexpr int kPageModes[] = {kModeArcade, kModeSixSeven, kModeOriginal, kModeCustom}, kPages = 5, kAwardsPage = 4;
constexpr const char* kAwardsTitle = "ACHIEVEMENTS";
int g_records_frames = 0, g_records_page = 0, g_award = 0;
double g_awards_scroll = 0.0;
int g_records_turn = 0;  // Frames since it opened, for its back, which turns as the result's does.

// Any of the game's cards, found or not, as its picture is.
struct CardPicture {
    const std::uint16_t* pixels;
    int width, height;
};
CardPicture card_picture(int card);

const char* page_name(int page) { return page == kAwardsPage ? kAwardsTitle : kModes[kPageModes[page]]; }

void open_records() {
    read_records();
    g_records_open = true;
    g_records_frames = 0;
    g_records_turn = 0;
    g_records_page = 0;
    const int table = g_newest_table >= 0 ? g_newest_table : game_mode();
    for (int i = 0; i < kAwardsPage; ++i)
        if (kPageModes[i] == table) g_records_page = i;
}

void go_to_page(int page) {
    g_records_page = (page % kPages + kPages) % kPages;
    g_records_frames = 0;
    g_menu_song = kCursorSound;
}

void records_step() {
    ++g_records_frames;
    ++g_records_turn;
    if (g_repeated & (kL | kLeft)) return go_to_page(g_records_page - 1);
    if (g_repeated & (kR | kRight)) return go_to_page(g_records_page + 1);
    if (g_records_page == kAwardsPage && (g_repeated & (kUp | kDown))) {
        const int count = msa::achievement_count();
        g_award = (g_award + (g_repeated & kDown ? 1 : count - 1)) % count;
        g_menu_song = kCursorSound;
    }
    const bool all_shown = g_records_page == kAwardsPage || g_records_frames >= kRecordCount * kRecordEvery;
    if ((g_pressed & (kA | kB | kStart)) == 0) return;
    // A button shows the rest at once, and then closes.
    if (!all_shown) {
        g_records_frames = kRecordCount * kRecordEvery;
        return;
    }
    leave(Own::Records);
    g_menu_song = kChosenSound;
}

// The five pages, with L and R at the ends. With no room for smaller letters, only the one that is there, between two arrows.
void draw_pages() {
    const Moving moving({0, 0, 1, 1, 0, 14, 9}, g_clock);
    draw_button(kBitL, 8, kRecordsTabsY - 5);
    draw_button(kBitR, kWidth - 8 - button_width(kBitR), kRecordsTabsY - 5);
    if (!has_fine_layer()) {
        write_centered(*g_white, kWidth / 2, kRecordsTabsY, std::string("< ") + page_name(g_records_page) + " >", &g_yellow);
        return;
    }
    constexpr double size = 0.72, apart = 9.0;
    double width = -apart;
    for (int i = 0; i < kPages; ++i) width += static_cast<double>(std::string(page_name(i)).size()) * g_white->width * size + apart;
    double x = (kWidth - width) / 2.0;
    for (int i = 0; i < kPages; ++i) {
        const std::string name(page_name(i));
        const double wide = static_cast<double>(name.size()) * g_white->width * size;
        spot(x - apart / 2.0, kRecordsTabsY - 5.0, wide + apart, 16.0, i == g_records_page, [i] { if (i != g_records_page) go_to_page(i); }, [] {});
        write_from(*g_white, x, kRecordsTabsY, size, name, i == g_records_page ? &g_yellow : &g_gray);
        if (i == g_records_page) layer_fill(x - 1.0, kRecordsTabsY + 8.0, wide + 1.0, 1.0, layer_color(rgb(0xF8B800u)));
        x += wide + apart;
    }
}

// An achievement's picture in its plate, with an edge of gold or silver, or dark if it is not there yet. Without the layer only what fits as it is.
void draw_award_picture(const msa::Achievement& award, double x, double y, double size) {
    const bool boss = award.art[0] == '!', number = boss || (award.art[0] >= '1' && award.art[0] <= '9');
    const std::uint32_t edge = award.got == 2 ? 0xF8B800u : award.got == 1 ? 0xB8C0C8u : 0x404048u, inside = boss ? 0x601810u : number ? 0x183860u : 0x202830u;
    if (g_to_layer) {
        layer_fill(x, y, size, size, layer_color(rgb(edge)));
        layer_fill(x + 1.0, y + 1.0, size - 2.0, size - 2.0, layer_color(rgb(inside)));
    } else {
        fill(static_cast<int>(x), static_cast<int>(y), static_cast<int>(size), static_cast<int>(size), rgb(edge));
        fill(static_cast<int>(x) + 1, static_cast<int>(y) + 1, static_cast<int>(size) - 2, static_cast<int>(size) - 2, rgb(inside));
    }
    const std::uint16_t* pixels = nullptr;
    int width = 0, height = 0;
    if (std::string(award.art) == "card") {
        const CardPicture card = card_picture(award.picture);
        pixels = card.pixels;
        width = card.width;
        height = card.height;
    } else if (const Font* set = back_set(number ? "timer" : award.art)) {
        const std::size_t cell = static_cast<std::size_t>(set->width) * set->height, which = number ? static_cast<std::size_t>(award.art[boss ? 1 : 0] - '0') : static_cast<std::size_t>(award.picture);
        if ((which + 1u) * cell <= set->pixels.size()) pixels = set->pixels.data() + which * cell;
        width = set->width;
        height = set->height;
    }
    if (pixels == nullptr) return;
    const double room = size - 3.0, scale = std::min({room / width, room / height, 1.0});
    if (g_to_layer) {
        layer_put(layer_picture(pixels, width, height), x + (size - width * scale) / 2.0, y + (size - height * scale) / 2.0, width * scale, height * scale);
        if (award.got == 0) layer_fill(x + 1.0, y + 1.0, size - 2.0, size - 2.0, 0xB0080810u);
    } else if (scale == 1.0 && award.got != 0) {
        draw_cell(pixels, width, height, static_cast<int>(x + (size - width) / 2.0), static_cast<int>(y + (size - height) / 2.0));
    }
}

void draw_awards() {
    const int count = msa::achievement_count();
    int got = 0, gold = 0, points = 0, all = 0;
    for (int i = 0; i < count; ++i) {
        const msa::Achievement award = msa::achievement(i);
        all += award.points;
        if (award.got == 0) continue;
        ++got;
        if (award.got == 2) ++gold;
        points += award.points;
    }
    const bool fine = has_fine_layer();
    const int rows = fine ? 6 : 4, first_y = 50;
    const double apart = fine ? 25.0 : 37.0, letters = fine ? 0.8 : 1.0, icon = fine ? 22.0 : 24.0;
    if (g_to_layer) layer_fill(8, first_y - 13, kWidth - 16, rows * apart + 15, 0xB0080810u);
    else see_through(8, first_y - 13, kWidth - 16, static_cast<int>(rows * apart) + 15);
    const std::string so_far = std::to_string(got) + " OF " + std::to_string(count) + (fine ? "   GOLD " + std::to_string(gold) : ""), sum = std::to_string(points) + " OF " + std::to_string(all) + " POINTS";
    write_from(*g_white, 14, first_y - 10, letters, so_far, &g_yellow);
    write_up_to(*g_white, kWidth - 14, first_y - 10, letters, sum, &g_yellow);
    const int first = std::clamp(g_award - rows / 2 + (g_award < rows / 2 ? 0 : 1), 0, count - rows);
    if (!g_to_layer || g_records_frames <= 1) g_awards_scroll = first;
    glide(g_awards_scroll, first);
    const Clipped clipped(8, first_y, kWidth - 8, first_y + rows * apart);
    const int start = static_cast<int>(g_awards_scroll);
    for (int i = start; i < std::min(count, start + rows + (g_awards_scroll > start ? 1 : 0)); ++i) {
        const msa::Achievement award = msa::achievement(i);
        const double y = first_y + (i - g_awards_scroll) * apart;
        const Moving moving({70, 0, 1, 1, 0, 1.6 * (i - start), 11}, g_records_frames);
        if (i == g_award) {
            if (g_to_layer) layer_fill(10, y, kWidth - 20, apart - 1.0, 0x30FFD060u);
            else write(*g_white, 8, static_cast<int>(y) + 9, ">", &g_yellow);
        }
        spot(10, y, kWidth - 20, apart, i == g_award, [i] { g_award = i; }, [] {});
        draw_award_picture(award, 16, y + 1.0, icon);
        const Colors* const colors = award.got == 2 ? &g_yellow : award.got == 1 ? nullptr : &g_gray;
        write_from(g_tall, 46, y + 1.0, fine ? 0.75 : 1.0, award.name, colors);
        const std::vector<std::string> lines = wrapped(award.what, fine ? 46u : 31u);
        for (std::size_t line = 0u; line < lines.size() && line < 2u; ++line) write_from(*g_white, 46, y + (fine ? 15.0 : 17.0) + 9.0 * line, fine ? 0.68 : 1.0, lines[line], award.got != 0 ? nullptr : &g_gray);
        write_up_to(g_tall, kWidth - 16, y + (fine ? 5.0 : 1.0), fine ? 0.75 : 1.0, std::to_string(award.points), colors);
    }
}

void draw_records() {
    {
        const Moving moving({0, 0, 1.5, 1.5, 0, 0, 16}, g_clock);
        draw_cube_back(g_records_turn);
    }
    {
        const Way lands = {0, -34, 1, 1, 1, 3, 11, Ease::Slam};
        const Moving moving(lands, g_clock);
        strikes(hits(lands));
        write_centered(g_big, kWidth / 2, kRecordsTitleY, g_records_page == kAwardsPage ? kAwardsTitle : kRecordsTitle);
    }
    draw_pages();
    if (g_records_page == kAwardsPage) {
        draw_awards();
    } else {
        const int table = kPageModes[g_records_page], shown = std::min(kRecordCount, g_records_frames / kRecordEvery + 1);
        for (int i = 0; i < shown; ++i) {
            const Record& record = g_tables[table][static_cast<std::size_t>(i)];
            const int y = kRecordsFirstY + i * kRecordsApart;
            // The one just written blinks in yellow.
            const Colors* colors = table == g_newest_table && i == g_newest_record && (g_records_frames / 16) % 2 == 0 ? &g_yellow : nullptr;
            const Moving moving({i % 2 == 0 ? 150.0 : -150.0, 0, 1, 1, 0, 0, 13}, g_records_frames - i * kRecordEvery);
            draw_place(i, kRecordsPlaceRight, y, colors);
            draw_digits_right(g_big, kRecordsScoreRight, y, std::to_string(record.score), colors);
            write(g_big, kRecordsInitialsX, y, initials_of(record.initials), colors);
        }
    }
    const Moving moving(kHintsWay, g_clock);
    draw_hints(kWidth / 2, kHintsY, {{kBitB, "BACK"}});
}

// The notice of one just got: in the bottom right corner, out of the way of the game (the player's word), as wide as its name asks for. It comes in from the right, stays, and goes back.
// Over whatever is there, a level or a menu.
void draw_notice() {
    int frame = 0, frames = 0;
    const int number = msa::achievement_told(&frame, &frames);
    if (number < 0) return;
    const msa::Achievement award = msa::achievement(number);
    const bool words = msa::achievement_notice() == 2;  // Or its picture alone, as the options have it.
    constexpr double kEdge = 4.0, tall = 25.0, icon = 19.0, beside = 25.0, kHeadSize = 0.5, kNameMost = 0.68, kNameWide = 130.0;
    constexpr int kSlides = 14;
    const std::string head = award.got == 2 ? "GOLD ACHIEVEMENT" : "SILVER ACHIEVEMENT", worth = "+" + std::to_string(award.points), name(award.name);
    const double kNameSize = std::min(kNameMost, kNameWide / (static_cast<double>(name.size()) * g_tall.width));  // The longest ones, smaller.
    const auto across = [](const Font& font, const std::string& text, double size) { return static_cast<double>(text.size()) * font.width * size; };
    const double wide = !words ? tall : has_layer() ? beside + std::max(across(g_tall, name, kNameSize), across(*g_white, head + "  " + worth, kHeadSize)) + 5.0 : beside + across(*g_white, name, 1.0) + 5.0;
    const double top = kHeight - kEdge - tall;
    const double in = std::clamp(std::min(frame, frames - frame) / static_cast<double>(kSlides), 0.0, 1.0), way = 1.0 - (1.0 - in) * (1.0 - in) * (1.0 - in);
    const double left = kWidth - (wide + kEdge) * way;
    const bool gold = award.got == 2;
    if (!has_layer()) {
        // With no window of its own, as in the tests, on the canvas, and only if there is nothing else on it.
        if (g_showing) return;
        clear_picture();
        g_showing = true;
        g_use_fade = false;
        g_key = 0;
        const int x = static_cast<int>(left);
        fill(x, static_cast<int>(top), static_cast<int>(wide), static_cast<int>(tall), rgb(gold ? 0xF8B800u : 0xB8C0C8u));
        fill(x + 1, static_cast<int>(top) + 1, static_cast<int>(wide) - 2, static_cast<int>(tall) - 2, rgb(0x101018u));
        draw_award_picture(award, x + 3, top + 3.0, icon);
        if (!words) return;
        write(*g_white, x + static_cast<int>(beside), static_cast<int>(top) + 3, gold ? "GOLD" : "SILVER");
        write(*g_white, x + static_cast<int>(beside), static_cast<int>(top) + 14, name, &g_yellow);
        return;
    }
    g_to_layer = true;
    layer_fill(left, top, wide, tall, layer_color(rgb(gold ? 0xF8B800u : 0xB8C0C8u)));
    layer_fill(left + 1.0, top + 1.0, wide - 2.0, tall - 2.0, 0xF0101018u);
    draw_award_picture(award, left + 3.0, top + 3.0, icon);
    if (words) {
        write_from(*g_white, left + beside, top + 4.0, kHeadSize, head);
        write_from(g_tall, left + beside, top + 11.0 + (kNameMost - kNameSize) * g_tall.height / 2.0, kNameSize, name, &g_yellow);
        write_up_to(*g_white, left + wide - 4.0, top + 4.0, kHeadSize, worth);
    }
    g_to_layer = false;
}

// ----- Whose work is in the game, by credits.txt (the player's wish of 2026-12-29): its lines go up by themselves over the records' cube, slower or back with UP and DOWN, or the wheel.
struct CreditLine {
    std::string text;
    int kind;  // 0 a name, 1 what they did, 2 a part's title, 3 a line of its own, 4 nothing.
};
std::vector<CreditLine> g_credit_lines;
double g_credits_at = 0.0, g_credits_height = 0.0;
constexpr double kCreditsTop = 34.0, kCreditsBottom = 204.0, kCreditSizes[] = {0.75, 0.75, 1.0, 0.75, 1.0}, kCreditHeights[] = {13.0, 9.0, 26.0, 13.0, 8.0};
bool credits_small() { return has_fine_layer(); }

void open_credits() {
    g_credit_lines.clear();
    std::ifstream file(msa::next_to_exe("credits.txt"));
    const std::size_t wide = credits_small() ? 48u : 36u;
    const auto add = [&](const std::string& text, int kind, std::size_t most) {
        for (const std::string& line : wrapped(text, most)) g_credit_lines.push_back({line, kind});
    };
    for (std::string line; std::getline(file, line);) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (!line.empty() && line[0] == '#') continue;
        const std::size_t does = line.find(" :: ");
        if (line.empty()) g_credit_lines.push_back({"", 4});
        else if (line.compare(0, 3, "== ") == 0) add(line.substr(3), 2, 36u);
        else if (does == std::string::npos) add(line, 3, credits_small() ? 50u : 36u);
        else {
            add(line.substr(0, does), 0, 38u);
            add(line.substr(does + 4u), 1, wide);
            g_credit_lines.push_back({"", 4});
        }
    }
    if (g_credit_lines.empty()) g_credit_lines.push_back({"credits.txt is not here", 3});
    g_credits_height = 0.0;
    for (const CreditLine& line : g_credit_lines) g_credits_height += kCreditHeights[line.kind];
    g_credits_at = -40.0;
    g_credits_open = true;
    g_menu_song = kChosenSound;
}

void credits_step() {
    ++g_records_turn;
    const bool up = (g_held & kUp) != 0u, down = (g_held & kDown) != 0u;
    g_credits_at += up ? -3.0 : down ? 3.0 : 0.4;
    // Past its end it begins again, and going back it stops at the start.
    if (g_credits_at > g_credits_height + 10.0) g_credits_at = kCreditsTop - kCreditsBottom;
    if (up) g_credits_at = std::max(g_credits_at, -40.0);
    if ((g_pressed & (kA | kB | kStart)) == 0u) return;
    leave(Own::Credits);
    g_menu_song = kChosenSound;
}

void draw_credits_screen() {
    draw_cube_back(g_records_turn);
    {
        const Moving moving({0, -34, 1, 1, 1, 3, 11, Ease::Slam}, g_clock);
        write_centered(g_big, kWidth / 2, 8, "CREDITS");
    }
    if (g_to_layer) layer_fill(8, kCreditsTop - 4.0, kWidth - 16, kCreditsBottom - kCreditsTop + 8.0, 0xB0080810u);
    else see_through(8, static_cast<int>(kCreditsTop) - 4, kWidth - 16, static_cast<int>(kCreditsBottom - kCreditsTop) + 8);
    const Clipped clipped(8, kCreditsTop, kWidth - 8, kCreditsBottom);
    double y = kCreditsTop - g_credits_at;
    for (const CreditLine& line : g_credit_lines) {
        const double tall = kCreditHeights[line.kind];
        const Font& font = line.kind == 1 ? *g_white : g_tall;
        const double size = credits_small() ? kCreditSizes[line.kind] : 1.0, wide = static_cast<double>(line.text.size()) * font.width * size;
        if (!line.text.empty() && y + tall > kCreditsTop && y < kCreditsBottom) {
            if (g_to_layer) write_from(font, (kWidth - wide) / 2.0, y + (line.kind == 2 ? 6.0 : 0.0), size, line.text, line.kind == 2 ? &g_yellow : line.kind == 1 ? &g_gray : nullptr);
            else if (y >= kCreditsTop && y + 16.0 <= kCreditsBottom) write(font, static_cast<int>((kWidth - wide) / 2.0), static_cast<int>(y), line.text, line.kind == 2 ? &g_yellow : nullptr);
        }
        y += tall;
    }
    const Moving moving(kHintsWay, g_clock);
    draw_hints(kWidth / 2, kHintsY, {{kBitB, "BACK"}});
}

// A word in the top right corner once the game has saved by itself, for two seconds and a half.
void draw_saved() {
    int frames = 0;
    const int frame = msa::saved_by_itself(&frames);
    if (frame < 0 || !has_layer()) return;
    constexpr double kSize = 0.6, kEdge = 5.0;
    constexpr int kSlides = 12;
    const std::string says = "GAME SAVED";
    const double in = std::clamp(std::min(frame, frames - frame) / static_cast<double>(kSlides), 0.0, 1.0), wide = says.size() * g_white->width * kSize + 8.0, tall = g_white->height * kSize + 6.0;
    const double top = kEdge - (tall + kEdge) * (1.0 - in) * (1.0 - in);
    g_to_layer = true;
    layer_fill(kWidth - kEdge - wide, top, wide, tall, 0xC0101018u);
    write_from(*g_white, kWidth - kEdge - wide + 4.0, top + 3.0, kSize, says, &g_yellow);
    g_to_layer = false;
}

// ----- The game's modes, the player's wish of 2026-12-15: a screen of their own in Base Camp, beside the cards and the records, and not a row of the options. The four at the
// left, and at the right the rules of the one pointed at, CUSTOM's being the player's own: choosing it goes
// into them, to change each one there (2026-12-27).
struct ModeShown {
    int mode;
    const char* help;
};
constexpr ModeShown kModesShown[] = {
    {kModeArcade, "One hit, lives, credits, and a tank of its own in each mission."},
    {kModeSixSeven, "ARCADE with two weapons, Rush Blaster and soldier abilities."},
    {kModeOriginal, "The game as it came out on the GBA, with its life bar and its cards."},
    {kModeCustom, "Your own rules. Choose it to change them, one by one."},
};
constexpr int kModeCount = static_cast<int>(std::size(kModesShown));
// The rules, by what they are about. Big weapons are two of them in one line: whether there are any, and if they hurt more.
struct RuleShown {
    const char* key;
    const char* also = nullptr;
    bool starts = false;  // The first one of what it is about.
};
constexpr RuleShown kRulesShown[] = {
    {"features.arcade_life"}, {"arcade.lives"}, {"arcade.continues"}, {kDifficultyKey}, {"features.arcade_difficulty"}, {"arcade.soldier_select"}, {"features.mission_time"},
    {"features.weapon_slots", nullptr, true}, {"features.rush_blaster"}, {"features.big_weapons", "features.big_damage"}, {"features.soldier_abilities"}, {"features.fat_mode"},
    {"features.no_cards", nullptr, true}, {"features.arcade_tanks"}, {"features.open_paths"}, {"features.water_paths"},
    {"features.arcade_enemies", nullptr, true}, {"features.soldier_deaths"}, {"features.more_japanese"},
};
constexpr int kRuleCount = static_cast<int>(std::size(kRulesShown));
constexpr int kModesTitleY = 5, kModesTop = 23, kModesHeight = 157, kModesLeft = 10, kModesWidth = 106, kRulesLeft = 122, kRulesWidth = 188;
constexpr int kModesFirst = 50, kModesApart = 26, kRulesFirst = 32, kRulesApart = 9, kModesHelpY = 184;
// With smaller letters, on a window with room for them, there is more room between the 18 rules, and a band of light under every other one leads
// from its name to what it is. The player's picture of the screen, of 640 by 448, has, in the canvas's pixels, the title, a box from 18,32 to 109,174
// for the modes and one from 130,32 to 305,174 for the rules, and the wall under them for the help and the buttons' hints.
struct ModesLayout {
    double modes_x, modes_first, modes_apart, band_x, band_width, rules_x, rules_right, rules_first, rules_apart, stripe_x, stripe_width, help_x, help_y, help_apart, size;
    std::size_t help_letters;
    double hints_y, hints_size;
    int rules_shown;  // More than those go by with the one chosen.
};
constexpr ModesLayout kPlainModes = {18, kModesFirst, kModesApart, 14, 98, 134, 298, kRulesFirst, kRulesApart, 127, 178, 16, kModesHelpY, 8, 1.0, 36, 208, 1.0, 16};
constexpr ModesLayout kFinePlainModes = {18, 38, 35, 14, 98, 134, 298, 30.6, 7.7, 127, 178, 16, 186, 9, 0.75, 47, 206, 1.0, kRuleCount};
constexpr ModesLayout kOwnModes = {23, 41, 35, 19, 90, 140, 296, 33, 8.8, 131, 174, 16, 182, 8, 1.0, 36, 207, 1.0, 16};
constexpr ModesLayout kFineOwnModes = {23, 41, 35, 19, 90, 143, 295, 33.7, 7.42, 131, 174, 18, 184, 9, 0.76, 46, 206, 0.85, kRuleCount};
int g_mode_cursor = 0;
int g_flip_clock = kBuilt;                       // Since another mode was pointed at: what changes of its rules turns over, from the first one down.
std::string g_words_before[kRuleCount];          // And what they said before.
double g_mode_band = 0.0, g_rule_band = 0.0;
int g_rule = -1;  // Of kRulesShown, the one being changed, or none, with the modes to choose from.
int g_rules_first = 0;  // The first one in view, where they do not all fit.

void open_modes() {
    if (msa::setting(kModesSeenKey) == "0") msa::save_setting(kModesSeenKey, "1");
    read_rows();
    keep_mode();
    g_modes_open = true;
    g_rule = -1;
    g_flip_clock = g_value_clock = kBuilt;
    for (int i = 0; i < kModeCount; ++i) {
        if (kModesShown[i].mode == game_mode()) g_mode_cursor = i;
    }
    g_mode_band = g_mode_cursor;
}

// Whether the mode there is leaves a rule to the player: all of them in CUSTOM, and the difficulty in ORIGINAL.
bool rule_changes(int rule) {
    const Row* const row = row_of(kRulesShown[rule].key);
    return row != nullptr && !set_by_mode(*row);
}

int next_rule(int from, int by) {
    for (int i = 1; i <= kRuleCount; ++i) {
        const int rule = ((from + by * i) % kRuleCount + kRuleCount) % kRuleCount;
        if (rule_changes(rule)) return rule;
    }
    return -1;
}

void change_rule(int rule, int by) {
    Row* const row = row_of(kRulesShown[rule].key);
    if (kRulesShown[rule].also == nullptr) {
        change_row(*row, by);
        return;
    }
    Row* const more = row_of(kRulesShown[rule].also);
    const int now = ((row->value != 0 ? 1 + (more->value != 0 ? 1 : 0) : 0) + by + 3) % 3;
    row->value = now != 0 ? 1 : 0;
    more->value = now == 2 ? 1 : 0;
    store_row(*row);
    store_row(*more);
}

void rules_step() {
    if (g_repeated & (kDown | kUp)) {
        g_rule = next_rule(g_rule, (g_repeated & kDown) ? 1 : -1);
        g_menu_song = kCursorSound;
    }
    const bool number = row_of(kRulesShown[g_rule].key)->kind == Kind::Number;
    const int by = (g_repeated & kRight) ? 1 : (g_repeated & kLeft) ? -1 : (g_pressed & kA) && !number ? 1 : 0;
    if (by != 0) {
        change_rule(g_rule, by);
        g_value_clock = 0;
        g_menu_song = kChosenSound;
    }
    if (g_pressed & (kB | kStart)) {
        g_rule = -1;
        g_menu_song = kChosenSound;
    }
}

std::string rule_words(const RuleShown& rule, int mode);

void point_at_mode(int mode) {
    for (int i = 0; i < kRuleCount; ++i) g_words_before[i] = rule_words(kRulesShown[i], kModesShown[g_mode_cursor].mode);
    g_flip_clock = 0;
    g_mode_cursor = mode;
    g_menu_song = kCursorSound;
}

void modes_step() {
    tick(g_flip_clock);
    tick(g_value_clock);
    if (g_rule >= 0) {
        rules_step();
        return;
    }
    if (g_repeated & (kDown | kUp)) point_at_mode((g_mode_cursor + ((g_repeated & kDown) ? 1 : kModeCount - 1)) % kModeCount);
    const int mode = kModesShown[g_mode_cursor].mode;
    const bool chosen = mode == game_mode(), a = (g_pressed & (kA | kStart)) != 0;
    if (a) choose_mode(mode);
    // CUSTOM goes on to its rules as it is chosen, and any mode with something to change once it is the one there is.
    const int first = a || (g_repeated & kRight) ? next_rule(-1, 1) : -1;
    if (first >= 0 && (chosen || (a && mode == kModeCustom))) g_rule = first;
    if (a || g_rule >= 0) g_menu_song = a && chosen && g_rule < 0 ? kDeniedSound : kChosenSound;
    if (g_pressed & kB) {
        leave(Own::Modes);
        g_menu_song = kChosenSound;
    }
}

// What a mode has for a rule: CUSTOM's is the row's own while it is the mode, and what was put aside for it if not.
int rule_in_mode(const char* key, int mode) {
    const Row* const row = row_of(key);
    const Preset* const preset = row != nullptr ? preset_of(*row) : nullptr;
    if (preset == nullptr) return 0;
    if (const int value = value_in(*preset, mode); value != kLeftToThePlayer) return value;
    if (!set_by_mode(*row)) return row->value;
    const std::string kept = msa::setting(custom_key(key).c_str());
    return kept.empty() ? row->otherwise : std::atoi(kept.c_str());
}

std::string rule_words(const RuleShown& rule, int mode) {
    const int value = rule_in_mode(rule.key, mode);
    const std::string key(rule.key);
    // Lives and credits are of the arcade's rules: with the game's own there are none.
    if ((key == "arcade.lives" || key == "arcade.continues") && rule_in_mode("features.arcade_life", mode) == 0) return "-";
    if (key == kDifficultyKey) return kDifficulties[value != 0 ? 1 : 0];
    if (key == "arcade.lives" || key == "arcade.continues") return value < 0 ? "INF" : std::to_string(value);
    if (rule.also != nullptr && value != 0 && rule_in_mode(rule.also, mode) != 0) return "X1.5";
    return value != 0 ? "ON" : "OFF";
}

void draw_modes() {
    const bool own = back_set("backmode") != nullptr, fine = has_fine_layer();
    const ModesLayout& at = own ? (fine ? kFineOwnModes : kOwnModes) : fine ? kFinePlainModes : kPlainModes;
    if (own) {
        // Four plates: the two boxes, one from each side, the title's from above, and what is under them.
        const Way left = {-122, 0, 1, 1, 1, 0, 12, Ease::Slam}, right = {204, 0, 1, 1, 1, 0, 12, Ease::Slam}, title = {0, -26, 1, 1, 1, 8, 9, Ease::Slam}, under = {0, 44, 1, 1, 1, 3, 11, Ease::Slam};
        {
            const Moving plates({{0, 23, 119.5, 159, left}, {119.5, 23, kWidth - 119.5, 159, right}, {0, 0, kWidth, 23, title}, {0, 182, kWidth, kHeight - 182, under}}, g_clock);
            back_of_the_screen("backmode");
            // Its bricks a little darker in the boxes, for what is off, in gray.
            if (g_to_layer) {
                layer_fill(18, 32, 92, 142, 0x48000000u);
                layer_fill(130.5, 32, 175, 142, 0x48000000u);
            }
        }
        if (g_to_layer) light_on_the_back("backmode", g_clock - 16);
        plates_meet(hits(left), 119.5, 23, 119.5, 182, 1.0);
        plates_meet(hits(title), 60, 23, 260, 23, 0.5);
    } else {
        menu_back("backfile");
        see_through(kModesLeft, kModesTop, kModesWidth, kModesHeight);
        see_through(kRulesLeft, kModesTop, kRulesWidth, kModesHeight);
        see_through(kModesLeft, kModesHelpY - 4, kRulesLeft + kRulesWidth - kModesLeft, 26);
        window(kModesLeft, kModesTop, kModesWidth, kModesHeight, false);
        window(kRulesLeft, kModesTop, kRulesWidth, kModesHeight, false);
        g_to_layer = fine;
        write_centered(g_big, kWidth / 2, kModesTitleY, "GAME MODE");
    }
    const int now = game_mode();
    if (g_still) g_mode_band = g_mode_cursor;
    glide(g_mode_band, g_mode_cursor, 0.45);
    std::optional<Clipped> box;
    box.emplace(at.band_x, 0, at.band_x + at.band_width, kHeight);
    if (g_to_layer) {
        const Moving moving({0, 0, 0, 1, 0, 16, 9}, g_clock, at.band_x);
        layer_fill(at.band_x, at.modes_first + g_mode_band * at.modes_apart - 5.0, at.band_width, 27.0, g_rule < 0 ? 0x30FFD060u : 0x18FFD060u);
    }
    for (int i = 0; i < kModeCount; ++i) {
        const Moving moving({-80, 0, 1, 1, 0, 10.0 + 2.5 * i, 12}, g_clock);
        const double y = at.modes_first + i * at.modes_apart;
        const bool pointed = i == g_mode_cursor;
        // From the rules, only a click goes to a mode.
        const auto point = [i] {
            if (g_rule < 0) point_at_mode(i);
        };
        spot(at.band_x, y - 5.0, at.band_width, at.modes_apart, pointed, point, [i] {
            g_rule = -1;
            if (i != g_mode_cursor) point_at_mode(i);
            press(kBitA);
        });
        if (pointed && g_rule < 0) write_from(g_tall, at.modes_x, y, 1.0, ">", &g_yellow);
        write_from(g_tall, at.modes_x + 12, y, 1.0, kModes[kModesShown[i].mode], pointed ? &g_yellow : nullptr);
        if (kModesShown[i].mode == now) write_from(g_small, at.modes_x + 12, y + (fine ? 15.5 : 15.0), fine ? 0.75 : 1.0, "NOW", &g_yellow);
    }
    box.reset();
    box.emplace(at.stripe_x, 0, at.stripe_x + at.stripe_width + 2, kHeight);
    const ModeShown& shown = kModesShown[g_mode_cursor];
    if (g_rule >= 0) g_rules_first = std::clamp(g_rules_first, std::min(g_rule - at.rules_shown + 2, kRuleCount - at.rules_shown), std::max(g_rule - 1, 0));
    else g_rules_first = 0;
    const int skipped = g_rules_first = std::clamp(g_rules_first, 0, kRuleCount - at.rules_shown);
    if (g_rule < 0 || at.rules_shown < kRuleCount) g_rule_band = std::max(g_rule, 0);
    glide(g_rule_band, g_rule, 0.45);
    if (g_to_layer && g_rule >= 0) layer_fill(at.stripe_x, at.rules_first + (g_rule_band - skipped) * at.rules_apart - (at.rules_apart - 7.0 * at.size) / 2.0, at.stripe_width, at.rules_apart, 0x48FFD060u);
    for (int i = 0; i < at.rules_shown; ++i) {
        const Moving moving({90, 0, 1, 1, 0, 12 + 0.7 * i, 12}, g_clock);
        const int index = skipped + i;
        const RuleShown& rule = kRulesShown[index];
        const double y = at.rules_first + i * at.rules_apart, band = y - (at.rules_apart - 7.0 * at.size) / 2.0;
        const bool chosen = index == g_rule;
        // Those of the mode there is that it leaves to the player.
        if (shown.mode == now && rule_changes(index)) {
            const auto point = [index] {
                if (g_rule < 0) return;
                g_rule = index;
                g_menu_song = kCursorSound;
            };
            const bool number = rule.also == nullptr && row_of(rule.key)->kind == Kind::Number;
            const double half = at.rules_right - 8.0 * at.size;
            spot(at.stripe_x, band, at.stripe_width, at.rules_apart, chosen, point, [index, number, half] {
                g_rule = index;
                press(!number ? kBitA : g_host_mouse.x < half ? kBitLeft : kBitRight);
            });
        }
        if (fine && index % 2 == 0) layer_fill(at.stripe_x, band, at.stripe_width, at.rules_apart, 0x12FFFFFFu);
        if (fine && rule.starts) layer_fill(at.stripe_x, band - 0.25, at.stripe_width, 0.5, 0x90FFD060u);
        std::string words = rule_words(rule, shown.mode);
        // One that another mode has otherwise turns over, half of the way with what it said.
        const double turns = std::clamp((g_flip_clock - 0.45 * i) / 10.0, 0.0, 1.0);
        const bool flips = turns < 1.0 && g_to_layer && motion_on() && words != g_words_before[index];
        if (flips && turns < 0.5) words = g_words_before[index];
        const bool off = words == "OFF" || words == "-";
        if (chosen) write_from(*g_white, at.rules_x - 9.0 * at.size, y, at.size, ">", &g_white_yellow);
        write_from(*g_white, at.rules_x, y, at.size, row_of(rule.key)->label, chosen ? &g_white_yellow : off ? &g_gray : nullptr);
        const double middle = y + 3.5 * at.size, wide = static_cast<double>(words.size()) * g_white->width * at.size;
        const std::size_t start = g_host_layer.pieces.size();
        {
            const Moving pop({0, 0, 1.5, 1.5, 1, 0, 9}, chosen ? g_value_clock : kBuilt, at.rules_right - wide / 2.0, middle);
            write_up_to(*g_white, at.rules_right, y, at.size, words, off && !chosen ? &g_gray : &g_white_yellow);
        }
        for (std::size_t piece = start; flips && piece < g_host_layer.pieces.size(); ++piece) go_along(g_host_layer.pieces[piece], {0, 0, 1, std::abs(1.0 - 2.0 * turns)}, 1.0, 0.0, middle);
    }
    // More than fit, in a small window.
    if (skipped > 0) write_from(g_small, at.rules_right + 1, at.rules_first, 1.0, "^", &g_gray);
    if (skipped + at.rules_shown < kRuleCount) write_from(g_small, at.rules_right + 1, at.rules_first + (at.rules_shown - 1) * at.rules_apart, 1.0, "v", &g_gray);
    box.reset();
    const std::vector<std::string> help = wrapped(g_rule >= 0 ? row_of(kRulesShown[g_rule].key)->help : shown.help, at.help_letters);
    for (std::size_t i = 0; i < help.size() && i < (fine ? 2u : 3u); ++i) {
        const Moving moving({0, 8, 1, 1, 0, 22.0 + 2 * static_cast<double>(i), 9}, g_clock);
        write_from(g_small, at.help_x, at.help_y + static_cast<double>(i) * at.help_apart, at.size, help[i], nullptr);
    }
    const Moving moving(kHintsWay, g_clock);
    const Placed placed(kWidth / 2, at.hints_y, at.hints_size);
    if (g_rule >= 0) draw_change_hints(row_of(kRulesShown[g_rule].key)->kind == Kind::Number, "CHANGE");
    else draw_hints(0, 0, {{kBitA, shown.mode == now && next_rule(-1, 1) >= 0 ? "RULES" : "CHOOSE"}, {kBitB, "BACK"}});
    g_to_layer = false;
}

// ----- The final result, as the arcade has it: after the last mission's tally, before the ending, and with the arcade's rules after the game over too,
// on to Base Camp. The scene's actor goes from the ending's first frame, in the dark (0x080059A9), to its start (0x080059CD), which fades in, starts
// song 15 and the actor that shows it all. That start is replaced by nothing while this screen is up, so the game waits in the dark, and when it is
// over the start runs as always. After a game over it is Mission Failed's menu that waits, as it gets no buttons, and then gets Back to camp.
constexpr std::uint32_t kEndingStarts = 0x080059CCu, kSceneEndingStart = 0x080059CDu;
enum class ResultKind { Ending, GameOver };
ResultKind g_result_kind = ResultKind::Ending;
const char* result_title() { return g_result_kind == ResultKind::Ending ? "MISSION ALL CLEAR!" : "GAME OVER"; }
// Its music is the title's, song 0, started as the scenes start theirs: 0x08002DCC keeps its number at 0x03001990 for the fade that ends it.
constexpr std::uint32_t kStartSong = 0x08002DCCu, kTitleSong = 0u, kCallReturns = 0xF0000001u;

// A call to the game's code with one argument, which comes back here: only from a hook in the game's logic.
void call_with(std::uint32_t function, std::uint32_t argument) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = argument;
    g_cpu.R[14] = kCallReturns;
    g_cpu.R[15] = function;
    runtime_call_push_return(kCallReturns);
    runtime_dispatch(function);
    runtime_call_cancel_return(kCallReturns);
    g_cpu = saved;
}
// The letters of a name, in order, and how long one has to write it.
constexpr const char kLetters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ.!? ";
constexpr int kLetterCount = static_cast<int>(sizeof(kLetters)) - 1;
constexpr int kEntryFrames = 30 * 60;
// Its times, in frames of 60 a second, measured in the player's video of the arcade: the title a letter at a time, then each line, its number running
// for a while before it stops on its own, then the place and the letters, and at the end a second to see it and the fade out.
constexpr int kResultFadeIn = 20, kTitleLetterEvery = 3, kResultLineGap = 30, kNumberRuns = 40, kResultHold = 60, kResultFadeOut = 30;

enum class Result { Idle, Showing, Done };
Result g_result = Result::Idle;
int g_result_frames = 0, g_result_finished = -1, g_result_table = 0;
struct Entry {
    bool plays = false;
    msa::RunResult run{};
    int place = -1;
    std::string initials;
    int slot = 0, letter = 0, frames = 0;
    bool done = false;
};
Entry g_entries[2];
int g_entering = 0;  // Who writes now: one at a time, as in the menus anyone's pad is the first one's.

int result_title_end() { return kResultFadeIn + static_cast<int>(std::string(result_title()).size()) * kTitleLetterEvery; }
int result_line_at(int line) { return result_title_end() + kResultLineGap * (line + 1) + (line >= 2 ? kNumberRuns : 0) + (line >= 3 ? kNumberRuns : 0); }
int result_entry_at() { return result_line_at(4) + kResultLineGap; }

bool start_result(ResultKind kind) {
    if (!msa::feature_on("score") || !g_art) return false;
    g_result_kind = kind;
    for (int who = 0; who < 2; ++who) {
        Entry& entry = g_entries[who];
        entry = Entry{};
        if (!msa::run_result(who, &entry.run)) return false;
        entry.plays = who == 0 || entry.run.score != 0u;
    }
    // Both places, as they will be: the better score goes in first, and pushes the other one down if it is ahead of it.
    read_records();
    const int better = g_entries[1].plays && g_entries[1].run.score > g_entries[0].run.score ? 1 : 0;
    g_entries[better].place = record_place(g_entries[better].run.score);
    if (g_entries[1 - better].plays) {
        int place = record_place(g_entries[1 - better].run.score);
        if (place >= 0 && g_entries[better].place >= 0 && g_entries[better].place <= place) ++place;
        g_entries[1 - better].place = place < kRecordCount ? place : -1;
    }
    for (Entry& entry : g_entries) entry.done = entry.place < 0;
    g_entering = g_entries[0].done ? 1 : 0;
    g_result = Result::Showing;
    g_result_table = msa::score_table();
    g_result_frames = 0;
    g_result_finished = -1;
    call_with(kStartSong, kTitleSong);
    std::fprintf(stderr, "[msa] records: result after the %s, first %u (place %d), second %u (place %d)\n", kind == ResultKind::Ending ? "ending" : "game over", g_entries[0].run.score, g_entries[0].place, g_entries[1].plays ? g_entries[1].run.score : 0u,
                 g_entries[1].plays ? g_entries[1].place : -1);
    return true;
}

// The ending's start waits for this screen.
bool ending_starts(std::uint32_t, ArmCpuState* cpu) {
    if (g_result == Result::Done) return false;
    if (g_result == Result::Idle && !start_result(ResultKind::Ending)) {
        g_result_kind = ResultKind::Ending;
        g_result = Result::Done;
        return false;
    }
    msa::guest_return(cpu);
    return true;
}

void finish_entry(Entry& entry) {
    entry.initials = initials_of(entry.initials);
    entry.done = true;
}

void entry_step(Entry& entry) {
    ++entry.frames;
    const int keys = g_repeated;
    if (keys & (kRight | kUp)) entry.letter = (entry.letter + 1) % kLetterCount;
    if (keys & (kLeft | kDown)) entry.letter = (entry.letter + kLetterCount - 1) % kLetterCount;
    if (g_pressed & kA) {
        entry.initials += kLetters[entry.letter];
        if (static_cast<int>(entry.initials.size()) >= kInitials) finish_entry(entry);
    } else if ((g_pressed & kB) && !entry.initials.empty()) {
        // Back to the last letter, chosen again.
        const char last = entry.initials.back();
        entry.initials.pop_back();
        for (int i = 0; i < kLetterCount; ++i) {
            if (kLetters[i] == last) entry.letter = i;
        }
    } else if ((g_pressed & kStart) || entry.frames >= kEntryFrames) {
        if (!(g_pressed & kStart) || entry.initials.size() < static_cast<std::size_t>(kInitials)) entry.initials += kLetters[entry.letter];
        finish_entry(entry);
    }
}

void result_step() {
    ++g_result_frames;
    // A hurries the lines to the letters.
    if (g_result_frames < result_entry_at() && (g_pressed & kA)) {
        g_result_frames = result_entry_at();
        g_pressed = g_repeated = 0;
    }
    if (g_result_frames < result_entry_at() || g_result_finished >= 0) return;
    if (g_entering < 2 && !g_entries[g_entering].done) {
        entry_step(g_entries[g_entering]);
        if (!g_entries[g_entering].done) return;
        g_pressed = g_repeated = 0;
    }
    while (g_entering < 2 && (g_entries[g_entering].done || !g_entries[g_entering].plays)) ++g_entering;
    if (g_entering < 2) return;
    // All written: in the table, the better one first, and the run is over.
    const int better = g_entries[1].plays && g_entries[1].run.score > g_entries[0].run.score ? 1 : 0;
    int newest = -1;
    for (const int who : {better, 1 - better}) {
        const Entry& entry = g_entries[who];
        if (!entry.plays || entry.place < 0) continue;
        add_record(entry.run.score, entry.initials);
        if (who == 0 || newest < 0) newest = g_newest_record;
    }
    g_newest_record = newest;
    if (newest >= 0) save_records();
    msa::run_over();
    g_result_finished = g_result_frames;
}

// Dark at its start and end: 16 is as it is.
void dim_picture(int level) {
    if (level >= 16) return;
    if (g_to_layer) {
        layer_fill(0, 0, kWidth, kHeight, static_cast<std::uint32_t>(255 - std::max(level, 0) * 255 / 16) << 24);
        return;
    }
    for (int row = 0; row < kHeight; ++row) {
        for (int column = 0; column < kWidth; ++column) {
            const std::uint16_t color = g_picture[row][column];
            g_picture[row][column] = static_cast<std::uint16_t>(kDraws | ((color & 31u) * level >> 4) | ((color >> 5 & 31u) * level >> 4) << 5 | ((color >> 10 & 31u) * level >> 4) << 10);
        }
    }
}

// A number that runs before it stops on its own.
std::string running_number(int line, std::uint32_t value) {
    const int frames = g_result_frames - result_line_at(line);
    if (frames >= kNumberRuns) return std::to_string(value);
    const std::uint32_t mixed = static_cast<std::uint32_t>(g_result_frames / 2 * 2654435761u + static_cast<unsigned>(line) * 40503u);
    return std::to_string((mixed >> 7) % 1000u);
}

void draw_result_column(int who, int x, int width) {
    const Entry& entry = g_entries[who];
    const int right = x + width;
    const auto at = [&](int line) { return g_result_frames >= result_line_at(line); };
    if (at(0)) write(g_tall, x + 8, 50, who == 0 ? "1P RESULT" : "2P RESULT", g_entering == who && g_result_frames >= result_entry_at() && !entry.done ? &g_yellow : nullptr);
    if (at(1)) {
        write(g_tall, x, 78, "CONTINUE");
        draw_digits_right(g_tall, right, 78, running_number(1, entry.run.continues));
    }
    if (at(2)) {
        write(*g_white, x, 102, "RECAPTURED");
        write(*g_white, x, 110, "PRISONER");
        draw_digits_right(g_tall, right, 102, running_number(2, entry.run.prisoners));
    }
    if (at(3)) {
        write(g_tall, x, 132, "SCORE");
        draw_digits_right(g_tall, right, 132, std::to_string(entry.run.score));
    }
    if (g_result_frames < result_entry_at() || entry.place < 0) return;
    draw_place(entry.place, x + 40, 160);
    // The letters written, and the one being chosen, blinking in yellow.
    const int letters_x = x + 56;
    write(g_big, letters_x, 160, entry.initials);
    if (!entry.done && g_entering == who) {
        const char shown = kLetters[entry.letter] == ' ' ? '_' : kLetters[entry.letter];
        write(g_big, letters_x + static_cast<int>(entry.initials.size()) * g_big.width, 160, std::string(1, shown), (entry.frames / 8) % 2 == 0 ? &g_yellow : nullptr);
    }
}

void draw_result() {
    draw_cube_back(g_result_frames);
    const std::string title(result_title());
    const int letters = std::clamp((g_result_frames - kResultFadeIn) / kTitleLetterEvery + 1, 0, static_cast<int>(title.size()));
    write(g_big, (kWidth - static_cast<int>(title.size()) * g_big.width) / 2, 10, title.substr(0, static_cast<std::size_t>(letters)));
    // Which mode's table this one is for.
    if (g_result_frames >= result_title_end()) write_centered(*g_white, kWidth / 2, 28, kModes[g_result_table], &g_gray);
    if (g_entries[1].plays) {
        draw_result_column(0, 16, 136);
        draw_result_column(1, 168, 136);
    } else {
        draw_result_column(0, 88, 144);
    }
    const bool writing = g_result_frames >= result_entry_at() && g_result_finished < 0 && g_entering < 2;
    if (writing) {
        const int left = std::max(0, (kEntryFrames - g_entries[g_entering].frames + 59) / 60);
        char time[16];
        std::snprintf(time, sizeof(time), "TIME %02d", left);
        draw_digits_right(g_tall, kWidth - 16, 186, time);
        draw_hints(kWidth / 2, kHintsY, {{kBitA, "OK"}, {kBitB, "BACK"}, {kBitStart, "END"}});
    }
    int level = std::min(16, g_result_frames * 16 / kResultFadeIn);
    if (g_result_finished >= 0) {
        const int after = g_result_frames - g_result_finished - kResultHold;
        if (after > 0) level = std::max(0, 16 - after * 16 / kResultFadeOut);
    }
    dim_picture(level);
}

// When its fade out is over, the ending goes on.
bool result_over() {
    return g_result_finished >= 0 && g_result_frames - g_result_finished >= kResultHold + kResultFadeOut;
}

constexpr const char* kCampItems[] = {"MISSION", "CARD", "PRISONER", "SAVE", "MODES", "OPTION", "RECORDS", "BACK"};  // The last one is the game's QUIT.
// MODES, OPTION and RECORDS are this port's, between the game's SAVE and QUIT.
constexpr int kCampShown = 8, kCampOptionRow = 4, kCampExtras = 3, kCampGameRows = 5;
constexpr std::uint32_t kCampTitleId = 0x157u, kCampButtonsId = 0x156u, kCampBarId = 0x159u;
// On the game's picture: its buttons, 24 apart, each with its end, which reaches the panel when it is the one chosen, and the middle of what is written on it.
constexpr int kCampButtonsY = 44, kCampButtonsEvery = 24, kCampButtonWidth = 112, kCampButtonHeight = 16, kCampLabelMiddle = 48;
// Its bar, 3 in from the panel's sides and 3 past its bottom, and its cursor in a list: an arrow and a box, 24 apart as the rows.
constexpr std::uint32_t kCampAnswer = 8u;  // Of a question: 1 for YES.
constexpr int kCampBarX = 104, kCampBarY = 144, kCampBarHalf = 64, kCampBarHeight = 16, kCampBarInset = 3, kCampBarUp = 13;
constexpr int kCampCursorX = 104, kCampCursorY = 20, kCampCursorWidth = 128, kCampCursorHeight = 24, kCampCursorSeam = 170;
// On the canvas. The player's back has a frame around its machinery, 6 thick, from 1,38 to 317,189, under a dark band for the title: the buttons go
// inside it, and the panel takes its top, its right side and its bottom, with its own frame over the picture's.
constexpr int kCampButtonsUp = 8;  // How far up the first one's frame is drawn from its actor's place.
constexpr int kCampLeft = 8, kCampTitleY = 6, kCampFirstButton = 45, kCampButtonsApart = 17;
constexpr int kCampPanelX = kCampLeft + kPanelX, kCampPanelY = 38, kCampPanelWidth = kWidth - 2 - kCampPanelX, kCampPanelHeight = 152;
constexpr int kCampPanelMiddle = kCampPanelX + kCampPanelWidth / 2;
constexpr int kCampListFirst = 30, kCampListApart = 22;
constexpr int kCampLitWidth = 99, kModesLitFrom = 40;  // The button without the end that reaches the panel, and the frames that this screen takes to put itself together.

// The step of the list, 0x08025320: its cursor at data +0xC, 0 to 4, moves by what is held (0x080252A0) when the count at +0xE is 0, to 3 after each move, with
// sound 0x51, and A opens the item. Before it: on the way from SAVE down or from QUIT up, the move is held back and this port's rows are what is chosen,
// MODES, OPTION and RECORDS, and from the last of them the game gets its move only if its cursor is not yet on the row gone to. A on one opens it, and the game's
// item gets no button.
constexpr std::uint32_t kCampList = 0x08025320u, kCampWait = 0xEu, kPlaySong = 0x08071FA8u, kReturnsHere = 0xF0000001u;
constexpr int kCampCards = 1, kCampPrisoners = 2, kCampSave = 3, kCampQuit = 4, kCampMoveWait = 4;
int g_camp_extra = 0, g_camp_asks = 0;  // Which of this port's rows is chosen, 1 MODES, 2 OPTION and 3 RECORDS, or 0; and which one A opens, or kAsksCards.
constexpr int kAsksCards = 4, kAsksPrisoners = 5;
// QUIT, once it has asked whether to save, went to the logos, as if the game started again. Now it is BACK, to the saved games (the player's wish of 2026-12-29), and closing the game is
// File Select's QUIT. Base Camp's scene writes what comes next in the dark, at its last block: in place of the logos, the state that the title's leads to, with the title's song, which is
// File Select's too. The game's own words go as what it is now.
constexpr std::uint32_t kQuitSaves = 0x08026255u;  // The second question, whether to save.
constexpr std::uint32_t kCampSceneLeaves = 0x080051B4u, kSceneLogosStart = 0x080046C1u, kSceneFilesStart = 0x08004F99u, kSceneAsked = 0x030020E7u;

void camp_leaves(std::uint32_t) {
    const std::uint32_t next = g_cpu.R[4] + kActorState;
    if (msa::read32(next) != kSceneLogosStart) return;
    msa::write32(next, kSceneFilesStart);
    write_byte(kSceneAsked, 0u);
    call_with(kStartSong, kTitleSong);
}

void write_half(std::uint32_t addr, std::uint32_t value) {
    const std::uint32_t word = addr & ~3u, shift = (addr & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

void play_song(std::uint32_t song) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = song;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = kPlaySong;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(kPlaySong);
    runtime_call_cancel_return(kReturnsHere);
    g_cpu = saved;
}

void play_menu_song() {
    const std::uint32_t song = g_menu_song;
    g_menu_song = 0u;
    if (song != 0u) play_song(song);
}

bool load_prisoners();

void camp_list(std::uint32_t) {
    const std::uint32_t data = msa::read32(g_cpu.R[0] + kActorData);
    const int cursor = msa::read16(data + kCampCursor), held = static_cast<int>(msa::read16(kHeldButtons));
    play_menu_song();
    // BACK anywhere in the list is its last button, pressed.
    if (msa::read16(kNewButtons) & kB) {
        g_camp_extra = 0;
        write_half(data + kCampCursor, static_cast<std::uint32_t>(kCampQuit));
        msa::write32(kNewButtons, (msa::read32(kNewButtons) & ~static_cast<std::uint32_t>(kB)) | static_cast<std::uint32_t>(kA));
        return;
    }
    const bool free_to_move = msa::read16(data + kCampWait) == 0u, up = (held & kUp) != 0, down = !up && (held & kDown) != 0;
    // The game does nothing but count down from this, and the cursor's sound is this one's to make.
    const auto moved_here = [&]() {
        write_half(data + kCampWait, static_cast<std::uint32_t>(kCampMoveWait));
        play_song(kCursorSound);
    };
    if (g_camp_extra == 0) {
        if (free_to_move && ((down && cursor == kCampSave) || (up && cursor == kCampQuit))) {
            g_camp_extra = down ? 1 : kCampExtras;
            moved_here();
        } else if ((cursor == kCampCards || (cursor == kCampPrisoners && load_prisoners())) && (msa::read16(kNewButtons) & kA)) {
            g_camp_asks = cursor == kCampCards ? kAsksCards : kAsksPrisoners;
            g_menu_song = kChosenSound;
            msa::write32(kNewButtons, msa::read32(kNewButtons) & ~static_cast<std::uint32_t>(kA));
        }
        return;
    }
    if (msa::read16(kNewButtons) & kA) {
        g_camp_asks = g_camp_extra;
        g_menu_song = kChosenSound;
    }
    msa::write32(kNewButtons, msa::read32(kNewButtons) & ~static_cast<std::uint32_t>(kA | kB | kLeft | kRight));
    if (!free_to_move || (!up && !down)) return;
    const int next = g_camp_extra + (down ? 1 : -1);
    if (next >= 1 && next <= kCampExtras) {
        g_camp_extra = next;
        moved_here();
        return;
    }
    g_camp_extra = 0;
    if (cursor == (up ? kCampSave : kCampQuit)) moved_here();
}

// The actor of what is open beside the list, if something is.
std::uint32_t camp_panel(std::uint32_t* state) {
    for (std::uint32_t i = 0u; i < kPoolSize; ++i) {
        const std::uint32_t actor = kPool + i * kActorSize;
        const std::uint32_t now = msa::read32(actor + kActorState);
        if (now == kPrisonerList || now == kSavePrompt || now == kQuitPrompt || now == kQuitSaves || now == kProceedPrompt) {
            *state = now;
            return msa::read32(actor + kActorData);
        }
    }
    *state = 0u;
    return 0u;
}

void draw_camp_bar(const Sheet& bar) {
    const int y = kCampPanelY + kCampPanelHeight - kCampBarUp;
    put(bar, kCampBarX, kCampBarY, kCampBarHalf, kCampBarHeight, kCampPanelX + kCampBarInset, y);
    put(bar, kCampBarX + kCampBarHalf, kCampBarY, kCampBarHalf, kCampBarHeight, kCampPanelX + kCampPanelWidth - kCampBarInset - kCampBarHalf, y);
}

// The prisoners saved, five at a time.
void draw_list(const Layer& text, const Sheet& bar) {
    const std::string count = trimmed(text.rows[1]);
    write(g_tall, kCampPanelX + kCampPanelWidth - 14 - static_cast<int>(count.size()) * g_tall.width, kCampPanelY + 8, count);
    write(g_tall, kCampPanelX + 14, kCampPanelY + 8, trimmed(text.rows[2]));
    for (int i = 0; i < 5; ++i) {
        const int row = kListRows[i];
        const int line_y = kCampPanelY + kCampListFirst + i * kCampListApart;
        // The game's cursor, if it is on this row.
        put(bar, kCampCursorX, kCampCursorY + i * kCampButtonsEvery, kCampCursorWidth, kCampCursorHeight, kCampPanelX + kCampBarInset, line_y - 4,
            kCampCursorWidth + kCampPanelWidth - kPanelWidth, kCampCursorSeam);
        const std::string number = trimmed(text.rows[row]), name = trimmed(text.rows[row + 1]);
        write(g_tall, kCampPanelX + 24, line_y, number);
        write(g_tall, kCampPanelX + 56, line_y, name);
    }
}

// The title: the player's, both words in a row, in the middle of the band over the back's frame, or the game's own, BASE over CAMP, at the left.
void draw_camp_title() {
    const Font* title = back_set("camptitl");
    if (title != nullptr) draw_cell(title->pixels.data(), title->width, title->height, (kWidth - title->width) / 2, (kCampPanelY - title->height) / 2);
    else put(sheet_of(kCampTitleId), 0, 0, kCampButtonWidth, kCampButtonsY, kCampLeft, kCampTitleY - kPanelY);
}

// Now and then light crosses the title's gold.
void light_on_the_title() {
    constexpr int kEvery = 420, kFrames = 40;
    const Font* title = back_set("camptitl");
    const int clock = (g_clock < kBuilt ? g_clock : static_cast<int>(g_ticks)) % kEvery - 34;
    if (title == nullptr || g_still || g_leaves > 0.0 || clock < 0 || clock > kFrames || !motion_on()) return;
    light_crosses(layer_picture(title->pixels.data(), title->width, title->height), (kWidth - title->width) / 2, (kCampPanelY - title->height) / 2, title->width, title->height, 1.0 * clock / kFrames, 14.0, 0xA0u);
}

// Its buttons, from the ROM: the game's own come in by themselves, in steps of a thirtieth of a second, and these go by the screen's clock. One that is not chosen, and the one that
// is, in two frames.
constexpr std::uint32_t kCampButtonFrame = 0x083F24FEu, kCampChosenFrame = 0x083F211Cu, kCampChosenEnd = 0x083F2476u;

const Sheet& camp_button(bool chosen) {
    static Sheet sheets[2];
    static bool made = false;
    if (!made) {
        frame_to_sheet(kCampButtonFrame, kCampButtonsId, &sheets[0]);
        frame_to_sheet(kCampChosenFrame, kCampButtonsId, &sheets[1]);
        frame_to_sheet(kCampChosenEnd, kCampButtonsId, &sheets[1], true);
        made = true;
    }
    return sheets[chosen ? 1 : 0];
}

int g_panel_clock = 0;  // Since what is open beside the list came.
bool g_panel_is_list = false;  // The prisoners', which stays written for two frames past its actor's state.

// Until the modes have been opened once, in a game just installed, which starts in ORIGINAL (`modes_seen = 0` in [game], and with no line they have): a light goes over their button
// now and then, slow and never a flash, and a sign beside it says what is there.
bool modes_are_new() { return msa::setting(kModesSeenKey) == "0"; }

void light_on_the_modes(int x, int y, int width, bool sign) {
    constexpr int kEvery = 110, kTakes = 46, kBand = 16, kAdded = 13, kSignX = 116, kSignEnd = 312;
    static int clock = 0;
    clock = g_clock < kEvery ? g_clock : clock + 1;
    const int at = clock % kEvery;
    if (at < kTakes) {
        for (int row = 0; row < kCampButtonHeight; ++row) {
            const int middle = x - kBand + (width + 2 * kBand + kCampButtonHeight / 2) * at / kTakes - row / 2;
            for (int column = std::max(x, middle - kBand); column < std::min(x + width, middle + kBand); ++column) {
                std::uint16_t& pixel = g_canvas[y + row][column];
                if (!(pixel & kDraws)) continue;
                const int more = kAdded * (kBand - std::abs(column - middle)) / kBand;
                const auto lighter = [pixel, more](int shift) { return static_cast<std::uint16_t>(std::min(31, ((pixel >> shift) & 31) + more) << shift); };
                pixel = static_cast<std::uint16_t>(kDraws | lighter(0) | lighter(5) | lighter(10));
            }
        }
    }
    if (!sign) return;
    // Its arrow goes a pixel back and forth.
    see_through(kSignX - 4, y - 2, kSignEnd - kSignX + 4, kCampButtonHeight + 3);
    write(*g_white, kSignX + (clock / 24) % 2 * 2, y + 4, "<", &g_white_yellow);
    write(*g_white, kSignX + 14, y + 4, "ARCADE MODES IN HERE!", &g_white_yellow);
}

void draw_base_camp(std::uint32_t list) {
    const Way left = {-162, 0, 1, 1, 1, 0, 12, Ease::Slam}, right = {162, 0, 1, 1, 1, 0, 12, Ease::Slam};
    {
        const Moving plates({{0, 0, kWidth / 2.0, kHeight, left}, {kWidth / 2.0, 0, kWidth / 2.0, kHeight, right}}, g_clock);
        menu_back("backcamp");
    }
    plates_meet(hits(left), kWidth / 2.0, 36, kWidth / 2.0, 191, 1.0);
    read_sprites();
    std::uint32_t state = 0u;
    const std::uint32_t data = camp_panel(&state);
    Layer text;
    read_layer(1, &text);
    std::vector<std::string> lines;
    for (const std::string& row : text.rows) {
        if (!trimmed(row).empty()) lines.push_back(row);
    }
    const bool panel = sheet_of(kPanelPalette).any;
    g_panel_clock = panel ? std::min(g_panel_clock + 1, kBuilt) : 0;
    if (!panel || state != 0u) g_panel_is_list = panel && state == kPrisonerList;
    {
        // It opens from the list.
        const Moving moving({0, 0, 0, 1, 1, 0, 10}, panel ? g_panel_clock : kBuilt, kCampPanelX);
        if (panel) put_panel(kCampPanelX, kCampPanelY, kCampPanelWidth, kCampPanelHeight);
        const Sheet& bar = sheet_of(kCampBarId);
        if (g_panel_is_list) {
            draw_list(text, bar);
        } else {
            // A question, with YES and NO on the bar, or what is not known by its state, as "Game data saved", which has only text.
            if (state == kQuitPrompt && !lines.empty()) lines = {"Back to the", "saved games?"};
            if (state == kQuitSaves && !lines.empty()) lines = {"Save game", "data before", "going back?"};
            write_block(g_tall, kCampPanelMiddle, kCampPanelY + 44, lines, 18);
        }
        draw_camp_bar(bar);
        // What only says something goes on with a click anywhere.
        if (panel && data == 0u && !g_still) g_anywhere = kBitA;
        if (panel && data != 0u && state != kPrisonerList) {
            const auto answer = [data](int x, int yes) {
                spot(x, kCampPanelY + kCampPanelHeight - kCampBarUp - 2, kCampBarHalf, kCampBarHeight + 4, msa::read8(data + kCampAnswer) == static_cast<unsigned>(yes), [data, yes] {
                    write_byte(data + kCampAnswer, static_cast<std::uint32_t>(yes));
                    g_menu_song = kCursorSound;
                });
            };
            answer(kCampPanelX + kCampBarInset, 1);
            answer(kCampPanelX + kCampPanelWidth - kCampBarInset - kCampBarHalf, 0);
        }
    }
    {
        const Moving moving({0, -40, 1, 1, 1, 9, 12, Ease::Slam}, g_clock);
        draw_camp_title();
    }
    light_on_the_title();
    const int cursor = std::min<int>(msa::read16(list + kCampCursor), kCampGameRows - 1);
    for (int i = 0; i < kCampShown; ++i) {
        const int y = kCampFirstButton + i * kCampButtonsApart;
        const int own = i < kCampOptionRow ? i : i < kCampOptionRow + kCampExtras ? -1 : i - kCampExtras;
        const bool chosen = g_camp_extra != 0 ? i == kCampOptionRow + g_camp_extra - 1 : own == cursor;
        const Moving moving({-126, 0, 1, 1, 1, 9 + 2.2 * i, 13, Ease::Slam}, g_clock);
        // This port's are between SAVE and the last one: with one of them chosen the game's cursor waits at SAVE.
        if (!panel && lines.empty()) spot(kCampLeft - 2, y - 1, kCampButtonWidth - 8, kCampButtonsApart, chosen, [list, own, i] {
            g_camp_extra = own < 0 ? i - kCampOptionRow + 1 : 0;
            write_half(list + kCampCursor, static_cast<std::uint32_t>(own < 0 ? kCampSave : own));
            g_menu_song = kCursorSound;
        });
        put(camp_button(chosen), 0, kCampButtonsY - kCampButtonsUp, kCampButtonWidth, kCampButtonHeight, kCampLeft, y);
        write_centered(*g_white, kCampLeft + kCampLabelMiddle, y + 4, kCampItems[i]);
        if (i == kCampOptionRow && !g_still && g_leaves == 0.0 && g_clock > kModesLitFrom && modes_are_new()) light_on_the_modes(kCampLeft, y, kCampLitWidth, !panel && lines.empty());
    }
    const Moving moving(kHintsWay, g_clock);
    draw_hints(kWidth / 2, kHintsY, {{kBitA, "OK"}, {kBitB, "BACK"}});
}

// Base Camp's button with its field as wide as its word: its ends are the first 15 and the last 18 of its 99 columns.
constexpr int kButtonField = 15, kButtonFieldEnd = 81, kButtonEnd = 99, kButtonEnds = kButtonField + kButtonEnd - kButtonFieldEnd;
const std::vector<std::uint16_t>& button_cell(bool chosen, int field) {
    static std::map<std::pair<bool, int>, std::vector<std::uint16_t>> cells;
    std::vector<std::uint16_t>& cell = cells[{chosen, field}];
    const int width = field + kButtonEnds;
    if (cell.empty()) {
        const Sheet& sheet = camp_button(chosen);
        cell.resize(static_cast<std::size_t>(width) * kCampButtonHeight);
        for (int row = 0; row < kCampButtonHeight; ++row) {
            for (int column = 0; column < width; ++column) {
                const int from = column < kButtonField ? column : column < kButtonField + field ? kButtonField + 1 : column - field - kButtonField + kButtonFieldEnd;
                cell[static_cast<std::size_t>(row) * width + column] = sheet.pixels[kCampButtonsY - kCampButtonsUp + row][from];
            }
        }
    }
    return cell;
}

// ----- "Close the game?", over File Select or the title, in Base Camp's panel with its buttons.
void draw_quit() {
    g_spots.clear();
    g_turns = nullptr;
    constexpr int width = 176, height = 104, x = (kWidth - width) / 2, y = (kHeight - height) / 2;
    const bool layered = motion_on();
    if (layered) layer_fill(0, 0, kWidth, kHeight, static_cast<std::uint32_t>(std::lround(150.0 * std::min(1.0, g_quit_clock / 8.0))) << 24);
    else see_through(0, 0, kWidth, kHeight);
    const Moving moving({0, 0, 0.4, 0.1, 0.2, 0, 9, Ease::Pop}, g_quit_clock, kWidth / 2.0, y + height / 2.0, true);
    fill(x + kPanelEdge, y + kPanelEdge, width - 2 * kPanelEdge, height - 2 * kPanelEdge, rgb(0x101010u));
    put_frame(x, y, width, height);
    write_centered(g_tall, kWidth / 2, y + 15, "Close the game?");
    for (const bool yes : {true, false}) {
        constexpr int field = 34, wide = field + kButtonEnds;
        const int left = kWidth / 2 + (yes ? -4 - wide : 4);
        const bool chosen = yes == g_quit_yes;
        draw_cell(button_cell(chosen, field).data(), wide, kCampButtonHeight, left, y + 46);
        write_centered(*g_white, left + kButtonField + field / 2, y + 50, yes ? "YES" : "NO");
        spot(left, y + 44, wide, 20, chosen, [yes] {
            g_quit_yes = yes;
            g_menu_song = kCursorSound;
        });
    }
    draw_hints(kWidth / 2, y + height - 27, {{kBitA, "OK"}, {kBitB, "BACK"}});
}

// ----- The cards, the player's wish of 2026-12-27: a screen of their own, as the options have, that opens from CARD in place of the game's list of names, five at a time. All 100 on the
// player's wall (their cards.png, set "backcard"), in rows that glide, with the one chosen at the right, and A brings it to the front at twice its size, to go from one to the next.
// Read from the ROM: card n is the frames 2n and 2n + 1 of a table, what is behind and what goes in front, each with a palette of its own, from 0x57 on, in a card of 64 by 80
// whose drawing goes up to 8 past it on every side. The game's viewer (0x080280C9) shows them so, and turns on and off only the cards that change how one plays (0x080284FC). Which
// ones there are, and which of them are on, are two bits for each in the file's data, which are written here as the game does. Only the pictures are made anew: at half and at twice
// their size, and an empty one, for those not found, of what most cards have behind their drawings. At the window's own size, where there is one, the cards of the rows and the one in
// front keep all of the ROM's pixels at any size.
constexpr std::uint32_t kCardFrames = 0x08755F98u, kCardPalettes = 0x57u, kCardBits = 0x0200CD70u, kEnglishTexts = 0x083CEC54u, kCardTexts = 1u, kCardNames = 201u;
constexpr int kCardCount = 100, kCardWidth = 64, kCardHeight = 80, kCardOver = 8, kCardBoxWidth = kCardWidth + 2 * kCardOver, kCardBoxHeight = kCardHeight + 2 * kCardOver - 8;
constexpr int kLastSwitch = 42, kLastHelp = 0x2A, kTankCardFirst = 4, kTankCardLast = 6;
constexpr int kCardColumns = 5, kCardRows = kCardCount / kCardColumns, kCardRowsShown = 3;
// The player's picture of the screen, of 640 by 448, has its title on a plate over a wall that goes, in the canvas's pixels, from 8,20 to 311,210. The rows are at the left, with a
// bar for how far down they are, the one chosen at the right, and how many are found under them, with the buttons' hints. On a window with room for smaller letters the rows are
// larger, as the pane beside them takes less.
constexpr int kCardsWallLeft = 8, kCardsWallTop = 20, kCardsWallRight = 311, kCardsWallBottom = 210;
constexpr int kCardsClipTop = 22, kCardsClipBottom = 186;
struct CardsLayout {
    double left, top, across, down, size, bar_x, pane_x, pane_width, card_size, name_y, text_y, text_apart, state_y, name_letters, letters;
    std::size_t text_width;
    double count_size, hints_y, hints_size;
};
constexpr CardsLayout kCoarseCards = {14, 29, 35, 54, 0.5, 190, 197, 112, 1.0, 113, 131, 9, 172, 1.0, 1.0, 14, 1.0, 190, 1.0};
constexpr CardsLayout kFineCards = {13, 29, 39, 54.3, 0.57, 208.5, 214, 96, 1.1, 121.5, 138, 8.8, 175.5, 0.85, 0.78, 15, 0.9, 191.5, 0.85};
constexpr double kCardPaneCardY = 32.0, kCardsCountX = 14.0, kCardsHintsMiddle = 192.0;
constexpr int kCardViewX = 22, kCardViewY = 41, kCardViewLeft = 180, kCardViewMiddle = 240;

const CardsLayout& cards_layout() { return has_fine_layer() ? kFineCards : kCoarseCards; }
constexpr int kCardZoomFrames = 12, kCardFlipFrames = 12, kCardShineEvery = 220, kCardShineSpeed = 5, kCardShineWide = 18, kNoShine = -1000;


struct CardArt {
    std::vector<std::uint16_t> whole, half;  // kCardBoxWidth by kCardBoxHeight, with the card from kCardOver of both, and half of that.
};
std::vector<CardArt> g_cards;  // One more at the end: the empty one.
bool g_card_viewed = false;
int g_card = 0, g_card_zoom = 0, g_card_flip = 0, g_card_flip_from = 0, g_card_view_frames = 0;
double g_cards_scroll = 0.0;  // In rows.
int g_cards_first = 0;           // Where it goes, by the one chosen, or by the wheel.
bool g_cards_by_mouse = false;   // With the mouse the rows stay where they are as another one is chosen.

bool card_bit(int card, int which) {
    return (msa::read16(kCardBits + static_cast<std::uint32_t>(card >> 3) * 2u) >> ((card & 7) * 2 + which) & 1) != 0;
}

bool card_found(int card) { return card_bit(card, 1); }
bool card_is_on(int card) { return card_bit(card, 0); }
// The game's own that can be turned on and off, while cards do something at all.
bool card_switches(int card) { return !msa::feature_on("no_cards") && (card <= 6 || card == 38 || card == 39 || card == 41 || card == kLastSwitch); }

// As the game does: of the three that say what a tank is, one at a time.
void switch_card(int card, bool on) {
    const auto write_on = [](int which, bool value) {
        const std::uint32_t at = kCardBits + static_cast<std::uint32_t>(which >> 3) * 2u, bit = 1u << (which & 7) * 2;
        write_half(at, value ? msa::read16(at) | bit : msa::read16(at) & ~bit);
    };
    if (on && card >= kTankCardFirst && card <= kTankCardLast) {
        for (int other = kTankCardFirst; other <= kTankCardLast; ++other) write_on(other, false);
    }
    write_on(card, on);
}

// A text of the game in English, less its font's code, in one line.
std::string card_text(std::uint32_t number) {
    std::uint32_t at = msa::read32(msa::read32(kEnglishTexts) + number * 4u) + 2u;
    std::string text;
    for (int i = 0; i < 120; ++i, ++at) {
        const char c = static_cast<char>(msa::read8(at));
        if (c == 0) break;
        // Its small III is a sign of its own.
        if (static_cast<unsigned char>(c) == 0x87u) text += "II";
        else if (c != '\n') text += static_cast<unsigned char>(c) < 0x80u ? c : ' ';
        else if (!text.empty() && text.back() != ' ') text += ' ';
    }
    return trimmed(text);
}

std::vector<std::uint16_t> half_of(const std::vector<std::uint16_t>& whole) {
    std::vector<std::uint16_t> half(static_cast<std::size_t>(kCardBoxWidth / 2) * (kCardBoxHeight / 2));
    for (int y = 0; y < kCardBoxHeight / 2; ++y) {
        for (int x = 0; x < kCardBoxWidth / 2; ++x) {
            unsigned red = 0u, green = 0u, blue = 0u, drawn = 0u;
            for (int i = 0; i < 4; ++i) {
                const unsigned color = whole[static_cast<std::size_t>(y * 2 + i / 2) * kCardBoxWidth + x * 2 + i % 2];
                if ((color & kDraws) == 0u) continue;
                ++drawn;
                red += color & 31u, green += color >> 5 & 31u, blue += color >> 10 & 31u;
            }
            if (drawn >= 2u) half[static_cast<std::size_t>(y) * (kCardBoxWidth / 2) + x] = static_cast<std::uint16_t>(kDraws | red / drawn | (green / drawn) << 5 | (blue / drawn) << 10);
        }
    }
    return half;
}

// All of them from the ROM, the first time.
void make_cards() {
    if (!g_cards.empty()) return;
    g_cards.resize(kCardCount + 1);
    constexpr std::size_t kPixels = static_cast<std::size_t>(kCardWidth) * kCardHeight;
    std::vector<std::uint8_t> votes(kPixels * 16u);
    std::vector<std::uint8_t> entries(kPixels);
    for (int card = 0; card < kCardCount; ++card) {
        std::vector<std::uint16_t>& whole = g_cards[card].whole;
        whole.assign(static_cast<std::size_t>(kCardBoxWidth) * kCardBoxHeight, 0u);
        std::fill(entries.begin(), entries.end(), std::uint8_t{0});
        for (std::uint32_t layer = 0u; layer < 2u; ++layer) {
            const std::uint32_t frame = static_cast<std::uint32_t>(card) * 2u + layer;
            std::uint16_t colors[16];
            colors_of(kCardPalettes + frame, colors);
            each_pixel_of_frame(msa::read32(kCardFrames + frame * 4u), [&](int x, int y, std::uint32_t value) {
                if (x >= -kCardOver && x < kCardBoxWidth - kCardOver && y >= -kCardOver && y < kCardBoxHeight - kCardOver)
                    whole[static_cast<std::size_t>(y + kCardOver) * kCardBoxWidth + x + kCardOver] = colors[value];
                if (layer == 0u && x >= 0 && x < kCardWidth && y >= 0 && y < kCardHeight) entries[static_cast<std::size_t>(y) * kCardWidth + x] = static_cast<std::uint8_t>(value);
            });
        }
        for (std::size_t i = 0u; i < kPixels; ++i) ++votes[i * 16u + entries[i]];
        g_cards[card].half = half_of(whole);
    }
    // The empty one, by what the cards have at each place: near their sides the edge and the lines, entries 1 and 2, where nearly half have them, and else the camouflage, 3 to 7,
    // which all of them share, in grays with some blue. The middle has none, as every card has a drawing there, and gets the darkest of it.
    std::uint16_t colors[16];
    colors_of(kCardPalettes, colors);
    std::vector<std::uint16_t>& empty = g_cards[kCardCount].whole;
    empty.assign(static_cast<std::size_t>(kCardBoxWidth) * kCardBoxHeight, 0u);
    for (int y = 0; y < kCardHeight; ++y) {
        for (int x = 0; x < kCardWidth; ++x) {
            const std::uint8_t* const of = &votes[(static_cast<std::size_t>(y) * kCardWidth + x) * 16u];
            if (std::min(x, kCardWidth - 1 - x) + std::min(y, kCardHeight - 1 - y) < 4 && of[0] > kCardCount / 2) continue;
            int entry = of[1] >= of[2] ? 1 : 2;
            const bool by_the_side = std::min(x, kCardWidth - 1 - x) < 6 || std::min(y, kCardHeight - 1 - y) < 3;
            if (!by_the_side || of[entry] < kCardCount * 2 / 5) entry = static_cast<int>(std::max_element(of + 3, of + 8) - of);
            const unsigned color = colors[entry], light = ((color & 31u) * 2u + (color >> 5 & 31u) * 5u + (color >> 10 & 31u)) / 8u;
            empty[static_cast<std::size_t>(y + kCardOver) * kCardBoxWidth + x + kCardOver] = static_cast<std::uint16_t>(kDraws | light * 5u / 8u | (light * 5u / 8u) << 5 | (light * 6u / 8u) << 10);
        }
    }
    g_cards[kCardCount].half = half_of(empty);
}

CardPicture card_picture(int card) {
    make_cards();
    return {g_cards[static_cast<std::size_t>(card)].whole.data(), kCardBoxWidth, kCardBoxHeight};
}

const CardArt& art_of_card(int card) { return g_cards[static_cast<std::size_t>(card_found(card) ? card : kCardCount)]; }

void open_cards() {
    make_cards();
    g_cards_open = true;
    g_card_viewed = false;
    g_card_zoom = g_card_flip = 0;
    g_cards_by_mouse = false;
    g_cards_scroll = g_cards_first = std::clamp(g_card / kCardColumns - 1, 0, kCardRows - kCardRowsShown);
}

void cards_step() {
    if (g_card_flip > 0) --g_card_flip;
    g_card_zoom = std::clamp(g_card_zoom + (g_card_viewed ? 1 : -1), 0, kCardZoomFrames);
    ++g_card_view_frames;
    // The rows go after the one chosen, which stays in the middle but at both ends.
    if (!g_cards_by_mouse || g_card_viewed) g_cards_first = std::clamp(g_card / kCardColumns - 1, 0, kCardRows - kCardRowsShown);
    const double wanted = g_cards_first;
    g_cards_scroll += (wanted - g_cards_scroll) * 0.3;
    if (std::abs(wanted - g_cards_scroll) < 0.005) g_cards_scroll = wanted;
    if (g_card_viewed) {
        if (g_pressed & (kB | kStart)) {
            g_card_viewed = false;
            g_menu_song = kChosenSound;
        } else if (g_repeated & (kLeft | kRight)) {
            const int by = (g_repeated & kRight) ? 1 : kCardCount - 1;
            int next = g_card;
            do next = (next + by) % kCardCount;
            while (next != g_card && !card_found(next));
            if (next == g_card) return;
            g_card_flip_from = g_card;
            g_card_flip = kCardFlipFrames;
            g_card = next;
            g_card_view_frames = 0;
            g_menu_song = kCursorSound;
        } else if (g_pressed & kA) {
            if (card_switches(g_card)) switch_card(g_card, !card_is_on(g_card));
            g_menu_song = card_switches(g_card) ? kChosenSound : kDeniedSound;
        }
        return;
    }
    if (g_pressed & (kB | kStart)) {
        leave(Own::Cards);
        g_menu_song = kChosenSound;
        return;
    }
    if (g_pressed & kA) {
        g_card_viewed = card_found(g_card);
        g_card_view_frames = 0;
        g_menu_song = g_card_viewed ? kChosenSound : kDeniedSound;
        return;
    }
    const int page = kCardColumns * kCardRowsShown;
    const int by = (g_repeated & kRight) ? 1 : (g_repeated & kLeft) ? -1 : (g_repeated & kDown) ? kCardColumns : (g_repeated & kUp) ? -kCardColumns : 0;
    int next = (g_card + by + kCardCount) % kCardCount;
    // By pages up to the first row and the last one, in the same column.
    if ((g_repeated & kR) && g_card < kCardCount - kCardColumns) next = std::min(g_card + page, kCardCount - kCardColumns + g_card % kCardColumns);
    if ((g_repeated & kL) && g_card >= kCardColumns) next = std::max(g_card - page, g_card % kCardColumns);
    if (next == g_card) return;
    g_card = next;
    g_cards_by_mouse = false;
    g_menu_song = kCursorSound;
}

// Between two rows of the canvas.
void draw_cell_between(const std::uint16_t* cell, int width, int height, int x, int y, int top, int bottom) {
    const int skipped = std::max(0, top - y), shown = std::min(height, bottom - y) - skipped;
    if (shown > 0) draw_cell(cell + static_cast<std::size_t>(skipped) * width, width, shown, x, y + skipped);
}

// On the layer: from where a card's corner goes, in the size asked for its width and its height, 1 for the ROM's.
void layer_card(int card, double x, double y, double wide, double tall, unsigned alpha, double top = 0.0, double bottom = kHeight) {
    const int picture = layer_picture(art_of_card(card).whole.data(), kCardBoxWidth, kCardBoxHeight);
    layer_put(picture, x - kCardOver * wide, y - kCardOver * tall, kCardBoxWidth * wide, kCardBoxHeight * tall, alpha, top, bottom);
}

// A card in the size asked for. shine is where a light is on its way over it, in half pixels of its picture, going down to the left.
void draw_card(int card, double x, double y, double wide, double tall, int shine = kNoShine) {
    if (g_to_layer) {
        layer_card(card, x, y, wide, tall, 255u);
        const int picture = layer_picture(art_of_card(card).whole.data(), kCardBoxWidth, kCardBoxHeight);
        for (int row = 0; row < kCardBoxHeight && shine != kNoShine; ++row) {
            const double from = std::clamp((shine - row) / 2.0, 0.0, 1.0 * kCardBoxWidth), to = std::clamp((shine - row + kCardShineWide) / 2.0, 0.0, 1.0 * kCardBoxWidth);
            if (to <= from) continue;
            g_host_layer.pieces.push_back({picture, static_cast<float>(from), static_cast<float>(row), static_cast<float>(to - from), 1.0f, static_cast<float>(x + (from - kCardOver) * wide),
                                           static_cast<float>(y + (row - kCardOver) * tall), static_cast<float>((to - from) * wide), static_cast<float>(tall), 0x99FFFFFFu, true});
        }
        return;
    }
    const std::vector<std::uint16_t>& whole = art_of_card(card).whole;
    const int left = static_cast<int>(std::lround(x - kCardOver * wide)), top = static_cast<int>(std::lround(y - kCardOver * tall));
    const int width = static_cast<int>(std::lround(kCardBoxWidth * wide)), height = static_cast<int>(std::lround(kCardBoxHeight * tall));
    for (int row = std::max(0, -top); row < std::min(height, kHeight - top); ++row) {
        const int from_y = (row * 2 + 1) * kCardBoxHeight / height;
        for (int column = std::max(0, -left); column < std::min(width, kWidth - left); ++column) {
            const int from_x = (column * 2 + 1) * kCardBoxWidth / width;
            unsigned color = whole[static_cast<std::size_t>(from_y / 2) * kCardBoxWidth + from_x / 2];
            if ((color & kDraws) == 0u) continue;
            if (const int lit = from_x + from_y / 2 - shine; lit >= 0 && lit < kCardShineWide) {
                const auto lighter = [](unsigned level) { return std::min(31u, level * 8u / 5u); };
                color = kDraws | lighter(color & 31u) | lighter(color >> 5 & 31u) << 5 | lighter(color >> 10 & 31u) << 10;
            }
            g_picture[top + row][left + column] = static_cast<std::uint16_t>(color);
        }
    }
}

// What a card does now, for those that do something: with the mode's rules having none, nothing.
std::string card_state(int card, const Colors** colors) {
    *colors = &g_gray;
    if (card > kLastHelp) return "";
    if (msa::feature_on("no_cards")) return "NOT IN USE";
    if (card_switches(card) && !card_is_on(card)) return "OFF";
    *colors = &g_yellow;
    return card_switches(card) ? "ON" : "ALWAYS ON";
}

std::string card_number(int card) {
    const std::string number = std::to_string(card + 1);
    return "No." + std::string(3u - std::min<std::size_t>(number.size(), 3u), '0') + number;
}

// One wall in two plates with the title's over them, as the cards' screen and the map's are.
void draw_wall(const char* name, const char* word) {
    const char* const back = back_set(name) != nullptr ? name : "backfile";
    const Way left = {-162, 0, 1, 1, 1, 0, 12, Ease::Slam}, right = {162, 0, 1, 1, 1, 0, 12, Ease::Slam}, title = {0, -24, 1, 1, 1, 7, 9, Ease::Slam};
    {
        const Moving plates({{0, 20, kWidth / 2.0, kHeight - 20, left}, {kWidth / 2.0, 20, kWidth / 2.0, kHeight - 20, right}, {0, 0, kWidth, 20, title}}, g_clock);
        back_of_the_screen(back);
    }
    if (g_to_layer) light_on_the_back(back, g_clock - 15);
    plates_meet(hits(left), kWidth / 2.0, 20, kWidth / 2.0, kHeight, 1.0);
    plates_meet(hits(title), 60, 20, 260, 20, 0.5);
    if (back_set(name) == nullptr) write_centered(g_big, kWidth / 2, 2, word);
}

// Where a card of the rows has its corner now.
double card_left(int card) { return cards_layout().left + card % kCardColumns * cards_layout().across; }
double card_top(int card) { return cards_layout().top + (card / kCardColumns - g_cards_scroll) * cards_layout().down; }

// One in the rows, with a question while it is not found.
void draw_card_in_rows(int card) {
    const CardsLayout& at = cards_layout();
    const double x = card_left(card), y = card_top(card), width = kCardWidth * at.size, height = kCardHeight * at.size;
    if (y + height <= kCardsClipTop || y - kCardOver * at.size >= kCardsClipBottom) return;
    if (!g_card_viewed) {
        const double top = std::max(y - 2.0, 1.0 * kCardsClipTop), bottom = std::min(y + at.down - 2.0, 1.0 * kCardsClipBottom);
        spot(x - 2.0, top, at.across, bottom - top, card == g_card, [card] {
            g_card = card;
            g_cards_by_mouse = true;
            g_menu_song = kCursorSound;
        });
    }
    // Two pixels of light around the one chosen, which comes and goes.
    const unsigned glow = static_cast<unsigned>(std::abs(static_cast<int>(g_ticks / 2u % 24u) - 12));
    const std::uint16_t light = static_cast<std::uint16_t>(kDraws | 31u | (18u + glow) << 5 | glow / 2u << 10);
    const double question_x = x + (width - g_tall.width) / 2.0, question_y = y + (height - g_tall.height) / 2.0;
    if (g_to_layer) {
        const double top = std::max(y - 2.0, 1.0 * kCardsClipTop), bottom = std::min(y + height + 2.0, 1.0 * kCardsClipBottom);
        if (card == g_card && bottom > top) layer_fill(x - 2.0, top, width + 4.0, bottom - top, layer_color(light));
        layer_card(card, x, y, at.size, at.size, 255u, kCardsClipTop, kCardsClipBottom);
        if (!card_found(card)) layer_put(layer_picture(g_tall.letter('?'), g_tall.width, g_tall.height), question_x, question_y, g_tall.width, g_tall.height, 255u, kCardsClipTop, kCardsClipBottom);
        return;
    }
    // On the canvas they are half as large, at whole places.
    const int left = static_cast<int>(x), row = static_cast<int>(std::lround(y));
    if (card == g_card) {
        const int top = std::max(row - 2, kCardsClipTop), bottom = std::min(row + kCardHeight / 2 + 2, kCardsClipBottom);
        fill(left - 2, top, kCardWidth / 2 + 4, bottom - top, light);
    }
    draw_cell_between(art_of_card(card).half.data(), kCardBoxWidth / 2, kCardBoxHeight / 2, left - kCardOver / 2, row - kCardOver / 2, kCardsClipTop, kCardsClipBottom);
    if (!card_found(card)) draw_cell_between(g_tall.letter('?'), g_tall.width, g_tall.height, static_cast<int>(question_x), static_cast<int>(std::lround(question_y)), kCardsClipTop, kCardsClipBottom);
}

// The one chosen, at the right, at the ROM's size or a little more: its picture has its name too, but in letters that are hard to read.
void draw_card_pane() {
    const CardsLayout& at = cards_layout();
    see_through(static_cast<int>(at.pane_x) - 1, kCardsClipTop, static_cast<int>(at.pane_width) + 2, kCardsClipBottom - kCardsClipTop);
    const bool found = card_found(g_card);
    const double middle = at.pane_x + at.pane_width / 2.0;
    draw_card(g_card, middle - kCardWidth * at.card_size / 2.0, kCardPaneCardY, at.card_size, at.card_size);
    if (!found) write_around(g_big, middle, kCardPaneCardY + (kCardHeight / 2 - 18) * at.card_size, at.card_size, "?");
    write_around(g_tall, middle, at.name_y, at.name_letters, found ? card_text(kCardNames + static_cast<std::uint32_t>(g_card)) : card_number(g_card), found ? &g_yellow : &g_gray);
    const std::vector<std::string> lines = wrapped(found ? card_text(kCardTexts + static_cast<std::uint32_t>(g_card)) : "Not found yet.", at.text_width);
    for (std::size_t i = 0u; i < lines.size() && i < 4u; ++i) write_around(*g_white, middle, at.text_y + static_cast<double>(i) * at.text_apart, at.letters, lines[i]);
    const Colors* colors = nullptr;
    const std::string state = found ? card_state(g_card, &colors) : "";
    write_around(*g_white, middle, at.state_y, at.letters, state, colors == &g_yellow ? &g_white_yellow : colors);
}

// A card in its place in the rows, to which it is dealt from the right as the screen opens, small and turning over.
void deal_card(int card) {
    const CardsLayout& at = cards_layout();
    const double row = card / kCardColumns - g_cards_scroll;
    if (row <= -1.5 || row >= kCardRowsShown + 0.5) return;
    const double x = card_left(card) + kCardWidth * at.size / 2.0, y = card_top(card) + kCardHeight * at.size / 2.0;
    const Moving moving({kWidth - 20 - x, kHeight + 48 - y, 0.1, 1.4, 1, 11 + 1.3 * (card % kCardColumns) + 2.4 * std::max(row, 0.0), 13}, g_clock, x, y);
    draw_card_in_rows(card);
}

void draw_card_rows() {
    const CardsLayout& at = cards_layout();
    int found = 0;
    if (!g_card_viewed && !g_still) g_turns = [](int up) {
        g_cards_by_mouse = true;
        g_cards_first = std::clamp(g_cards_first - up, 0, kCardRows - kCardRowsShown);
    };
    for (int card = 0; card < kCardCount; ++card) {
        found += card_found(card) ? 1 : 0;
        if (card != g_card) deal_card(card);
    }
    deal_card(g_card);
    // How far down the rows are.
    const double length = (kCardRowsShown - 1) * at.down + kCardHeight * at.size, part = length * kCardRowsShown / kCardRows;
    const double down = at.top + g_cards_scroll * (length - part) / (kCardRows - kCardRowsShown);
    {
        const Moving moving({0, 0, 1, 0, 0, 20, 10}, g_clock, 0, at.top);
        see_through(static_cast<int>(at.bar_x), static_cast<int>(at.top), 3, static_cast<int>(length));
        if (g_to_layer) layer_fill(static_cast<int>(at.bar_x), down, 3, part, layer_color(rgb(0xF8B800u)));
        else fill(static_cast<int>(at.bar_x), static_cast<int>(std::lround(down)), 3, static_cast<int>(part), rgb(0xF8B800u));
    }
    {
        const Moving moving({110, 0, 1, 1, 0, 11, 13}, g_clock);
        draw_card_pane();
    }
    const Moving moving(kHintsWay, g_clock);
    write_from(g_tall, kCardsCountX, at.hints_y, at.count_size, std::to_string(found) + "/" + std::to_string(kCardCount), found == kCardCount ? &g_yellow : nullptr);
    const Placed placed(kCardsHintsMiddle, at.hints_y, at.hints_size);
    if (card_found(g_card)) draw_hints(0, 0, {{kBitA, "VIEW"}, {kBitB, "BACK"}, {kBitL, ""}, {kBitR, "PAGE"}});
    else draw_hints(0, 0, {{kBitB, "BACK"}, {kBitL, ""}, {kBitR, "PAGE"}});
}

// What goes beside the one in front.
void draw_card_words() {
    const int sway = static_cast<int>(g_ticks / 16u % 2u);
    write_centered(g_tall, kCardViewMiddle, 36, card_number(g_card));
    write(g_tall, kCardViewMiddle - 48 - sway, 36, "<", &g_white_yellow);
    write(g_tall, kCardViewMiddle + 40 + sway, 36, ">", &g_yellow);
    // The card itself is what turns it on and off, its two arrows and the wheel go to the next ones.
    spot(kCardViewX, kCardViewY, 2 * kCardWidth, 2 * kCardHeight, true, nullptr);
    spot(kCardViewMiddle - 60, 30, 60, 26, true, nullptr, [] { press(kBitLeft); });
    spot(kCardViewMiddle, 30, 60, 26, true, nullptr, [] { press(kBitRight); });
    g_turns = [](int up) { press(up > 0 ? kBitLeft : kBitRight); };
    write_centered(g_tall, kCardViewMiddle, 58, card_text(kCardNames + static_cast<std::uint32_t>(g_card)), &g_yellow);
    const std::vector<std::string> lines = wrapped(card_text(kCardTexts + static_cast<std::uint32_t>(g_card)), 15);
    for (std::size_t i = 0u; i < lines.size() && i < 4u; ++i) write_centered(g_tall, kCardViewMiddle, 82 + static_cast<int>(i) * 17, lines[i]);
    const Colors* colors = nullptr;
    const std::string state = card_state(g_card, &colors);
    write_centered(g_tall, kCardViewMiddle, 150, state, colors);
    if (card_switches(g_card)) draw_hint({kBitA, card_is_on(g_card) ? "TURN OFF" : "TURN ON"}, kCardViewLeft, 170);
    draw_hint({kBitB, "BACK"}, kCardViewLeft, 189);
}

// The rows as the one in front comes: out into the wall, which gets darker, by how far it has come.
void rows_go_out(double on) {
    if (g_to_layer) {
        layer_back(back_set("backcard") != nullptr ? "backcard" : "backfile", static_cast<unsigned>(std::lround(on * 255.0)));
        layer_fill(kCardsWallLeft, kCardsWallTop, kCardsWallRight - kCardsWallLeft, kCardsWallBottom - kCardsWallTop, static_cast<std::uint32_t>(std::lround(on * 64.0)) << 24);
        return;
    }
    static std::uint16_t rows[kHeight][kWidth];
    std::copy(&g_picture[0][0], &g_picture[0][0] + kWidth * kHeight, &rows[0][0]);
    draw_wall("backcard", "CARDS");
    const int there = static_cast<int>(std::lround(on * 16.0));
    for (int y = kCardsWallTop; y < kCardsWallBottom; ++y) {
        for (int x = kCardsWallLeft; x < kCardsWallRight; ++x) {
            unsigned mixed = 0u;
            for (int shift = 0; shift < 15; shift += 5) {
                const int wall = (g_picture[y][x] >> shift & 31) * 3 / 4, row = rows[y][x] >> shift & 31;
                mixed |= static_cast<unsigned>((row * (16 - there) + wall * there) / 16) << shift;
            }
            g_picture[y][x] = static_cast<std::uint16_t>(kDraws | mixed);
        }
    }
}

void draw_cards_and_the_one_in_front() {
    // The one in front comes from its place in the rows and grows, slower at its end, as the rows go out.
    const double left_to_go = 1.0 - static_cast<double>(g_card_zoom) / kCardZoomFrames, on = 1.0 - left_to_go * left_to_go * left_to_go;
    draw_wall("backcard", "CARDS");
    if (g_card_zoom < kCardZoomFrames) draw_card_rows();
    if (g_card_zoom == 0) return;
    rows_go_out(on);
    const double from_x = card_left(g_card), from_y = card_top(g_card), small = cards_layout().size;
    const double x = from_x + (kCardViewX - from_x) * on, y = from_y + (kCardViewY - from_y) * on, size = small + (2.0 - small) * on;
    // One gives way to the next as a card that turns around.
    const double turned = static_cast<double>(g_card_flip) / kCardFlipFrames;
    const double wide = std::abs(std::cos(turned * 3.14159265358979)) * size;
    const int shine = g_card_view_frames % kCardShineEvery * kCardShineSpeed;
    if (wide > 0.02) draw_card(turned > 0.5 ? g_card_flip_from : g_card, x + kCardWidth * (size - wide) / 2.0, y, wide, size, g_card_zoom == kCardZoomFrames && g_card_flip == 0 ? shine : kNoShine);
    if (g_card_zoom == kCardZoomFrames) draw_card_words();
}

void draw_cards() {
    draw_cards_and_the_one_in_front();
    g_to_layer = false;
}

// ----- The prisoners, the player's wish of 2026-12-27: a screen of their own in place of the game's list of names, that opens from PRISONER. Of the 100 there are 15 in each mission and
// 25 in the Dungeon, a tab for each, and they are shown as the game's cards have the old one, in the pose they wait in. At the right the one chosen where it was found, in the level's own
// art, with all of the level under it, small, and A opens the map over the screen, to go around in it. One not found yet is dark and has no name, and of its place only the mission and
// the part are told, with the map in blocks of gray. All that is seen is in build/prisoners_menu.bin (tools/prisoners_menu.py), made from the ROM and the player's pictures of the levels.
// Without it PRISONER opens the game's list, as before.
constexpr std::uint32_t kPrisonerBits = 0x0200CD90u, kPrisonerNames = 300u;  // Those the file has, number n at bit n - 1, and their names, number n at text 300 + n.
constexpr int kPrisonerCount = 100, kPrisonerColumns = 5, kPrisonerTabs = 6, kMostPortraitWidth = 56;

struct Prisoner {
    std::uint8_t mission, part;
    std::uint16_t level;
    std::int16_t x, y;
    std::uint8_t portrait, body;
    std::uint16_t hangs;
};
static_assert(sizeof(Prisoner) == 12);
struct PrisonerPortrait {
    std::int16_t face_x = 0, face_y = 0;
    std::vector<std::uint16_t> found, missing;
};
struct PrisonerBody {
    std::int16_t left = 0, top = 0;
    std::uint16_t width = 0, height = 0;
    std::vector<std::uint16_t> pixels;
};
struct PrisonerLevel {
    std::uint16_t width, height, far_width, far_height, small_width, small_height, none[2];
    std::uint32_t at, size;
};
static_assert(sizeof(PrisonerLevel) == 24);

Prisoner g_prisoners[kPrisonerCount] = {};
std::vector<PrisonerPortrait> g_prisoner_portraits;
std::vector<PrisonerBody> g_prisoner_bodies;
std::vector<PrisonerLevel> g_prisoner_levels;
int g_portrait_width = 0, g_portrait_height = 0;

// A picture of the layer whose pixels change, no larger than it was made for.
struct LivePicture {
    std::vector<std::uint32_t> pixels;
    int picture = -1;
    explicit LivePicture(std::size_t most) : pixels(most) {}
    int changed(int width, int height) {
        if (picture < 0) {
            picture = static_cast<int>(g_host_layer.pictures.size());
            g_host_layer.pictures.push_back({pixels.data(), 0, 0, 0u});
        }
        HostLayerPicture& of = g_host_layer.pictures[static_cast<std::size_t>(picture)];
        of.width = width;
        of.height = height;
        ++of.version;
        return picture;
    }
};

// The map of one level, the last one asked for: its bytes are numbers of its colors, 0 for nothing.
constexpr std::size_t kMostSmallMap = 170u * 36u * 16u;
int g_map_level = -1;
std::uint16_t g_map_colors[256];
std::vector<std::uint8_t> g_map_near, g_map_far;
std::vector<std::uint16_t> g_map_small;
LivePicture g_map_view(static_cast<std::size_t>(kWidth) * kHeight), g_map_whole(kMostSmallMap);
std::vector<std::uint16_t> g_map_shown, g_map_made;  // What the view's picture has, and what it is to have.
int g_map_shown_width = 0;

int g_prisoner = -1, g_prisoner_of_tab[kPrisonerTabs] = {-1, -1, -1, -1, -1, -1};
int g_prisoner_clock = kBuilt, g_prisoner_tab_clock = kBuilt, g_prisoner_tab_side = 1;  // Since another one was chosen, and another tab.
bool g_map_open = false;
int g_map_zoom = 0;
double g_map_x = 0.0, g_map_y = 0.0, g_map_speed_x = 0.0, g_map_speed_y = 0.0;  // The middle of what the map shows, and how it moves by the player's hand.
bool g_map_by_hand = false;
constexpr int kMapZoomFrames = 12, kMapFadeFrames = 9;

bool load_prisoners() {
    static bool looked = false, there = false;
    if (looked) return there;
    looked = true;
    std::ifstream file(msa::next_to_exe("prisoners_menu.bin"), std::ios::binary);
    char magic[4] = {};
    std::uint16_t counts[6] = {};
    const auto read = [&](void* to, std::size_t bytes) { return static_cast<bool>(file.read(static_cast<char*>(to), static_cast<std::streamsize>(bytes))); };
    if (!read(magic, 4) || std::string(magic, 4) != "MSPM" || !read(counts, sizeof(counts)) || !read(g_prisoners, sizeof(g_prisoners))) return false;
    g_portrait_width = counts[4];
    g_portrait_height = counts[5];
    if (g_portrait_width > kMostPortraitWidth) return false;
    const std::size_t pixels = static_cast<std::size_t>(g_portrait_width) * g_portrait_height;
    g_prisoner_portraits.resize(counts[0]);
    for (PrisonerPortrait& portrait : g_prisoner_portraits) {
        portrait.found.resize(pixels);
        portrait.missing.resize(pixels);
        if (!read(&portrait.face_x, 4) || !read(portrait.found.data(), pixels * 2u) || !read(portrait.missing.data(), pixels * 2u)) return false;
    }
    g_prisoner_bodies.resize(counts[1]);
    for (PrisonerBody& body : g_prisoner_bodies) {
        if (!read(&body.left, 8)) return false;
        body.pixels.resize(static_cast<std::size_t>(body.width) * body.height);
        if (!read(body.pixels.data(), body.pixels.size() * 2u)) return false;
    }
    g_prisoner_levels.resize(counts[2]);
    if (!read(g_prisoner_levels.data(), g_prisoner_levels.size() * sizeof(PrisonerLevel))) return false;
    for (const Prisoner& one : g_prisoners) {
        if (one.mission >= kPrisonerTabs || one.level >= g_prisoner_levels.size() || one.portrait >= g_prisoner_portraits.size() || one.body >= g_prisoner_bodies.size()) return false;
    }
    for (const PrisonerLevel& level : g_prisoner_levels) {
        const std::size_t small = static_cast<std::size_t>(level.small_width) * level.small_height;
        if (level.width == 0 || level.height == 0 || small == 0u || small > kMostSmallMap || level.size != 512u + level.width * level.height + level.far_width * level.far_height + small * 2u) return false;
    }
    return there = true;
}

void load_map(int level) {
    if (level == g_map_level) return;
    g_map_level = level;
    g_map_shown.clear();
    const PrisonerLevel& of = g_prisoner_levels[static_cast<std::size_t>(level)];
    g_map_near.assign(static_cast<std::size_t>(of.width) * of.height, 0u);
    g_map_far.assign(static_cast<std::size_t>(of.far_width) * of.far_height, 0u);
    g_map_small.assign(static_cast<std::size_t>(of.small_width) * of.small_height, 0u);
    static std::ifstream file(msa::next_to_exe("prisoners_menu.bin"), std::ios::binary);
    file.clear();
    file.seekg(of.at);
    file.read(reinterpret_cast<char*>(g_map_colors), sizeof(g_map_colors));
    file.read(reinterpret_cast<char*>(g_map_near.data()), static_cast<std::streamsize>(g_map_near.size()));
    file.read(reinterpret_cast<char*>(g_map_far.data()), static_cast<std::streamsize>(g_map_far.size()));
    file.read(reinterpret_cast<char*>(g_map_small.data()), static_cast<std::streamsize>(g_map_small.size() * 2u));
    for (std::size_t i = 0u; i < g_map_small.size(); ++i) g_map_whole.pixels[i] = layer_color(g_map_small[i]);
    g_map_whole.changed(of.small_width, of.small_height);
}

bool prisoner_found(int one) { return (msa::read8(kPrisonerBits + static_cast<std::uint32_t>(one >> 3)) >> (one & 7) & 1) != 0; }

// The first of a mission, and how many it has: they go by missions, in order.
int first_of_tab(int tab) {
    int first = 0;
    while (first < kPrisonerCount && g_prisoners[first].mission != tab) ++first;
    return first;
}

int count_of_tab(int tab) {
    return static_cast<int>(std::count_if(std::begin(g_prisoners), std::end(g_prisoners), [&](const Prisoner& one) { return one.mission == tab; }));
}

// Where the cursor starts in a mission: at the first one found.
int start_of_tab(int tab) {
    const int first = first_of_tab(tab);
    for (int one = first; one < kPrisonerCount && g_prisoners[one].mission == tab; ++one) {
        if (prisoner_found(one)) return one;
    }
    return first;
}

int found_of(int tab, int part = -1, int* all = nullptr) {
    int found = 0, count = 0;
    for (int one = 0; one < kPrisonerCount; ++one) {
        if ((tab >= 0 && g_prisoners[one].mission != tab) || (part >= 0 && g_prisoners[one].part != part)) continue;
        ++count;
        found += prisoner_found(one) ? 1 : 0;
    }
    if (all != nullptr) *all = count;
    return found;
}

// Where things go, in the canvas's pixels, on the player's picture of the screen, of 640 by 448: its title over a bar for the tabs, black from 9,32 to 312,50 and with its metal from row
// 25 to 57, and a wall from 17,58 to 306,201, whose boxes are drawn here.
constexpr int kPrisonersBarTop = 25, kPrisonersBarBottom = 57;
constexpr double kTabsLeft = 22.0, kTabsRight = 299.0;
constexpr double kGridLeft = 20.0, kGridTop = 63.0, kCellAcross = 21.25, kCellWidth = 19.75;
constexpr double kMapLeft = 131.0, kMapTop = 63.0, kMapWidth = 171.0, kMapHeight = 82.0, kSmallTop = 149.0, kSmallHeight = 36.0;
// For a level that is taller, the small one stands at the side.
constexpr double kStandingWidth = 131.0, kStandingHeight = 122.0, kSmallLeft = 266.0, kSmallWidth = 36.0;
constexpr double kLargeLeft = 8.0, kLargeTop = 8.0, kLargeWidth = 304.0, kLargeHeight = 193.0;

struct Box {
    double x, y, width, height;
};

// On a window with less than three pixels for each of the canvas's, or with none, the letters are whole and say less.
struct PrisonersLayout {
    bool portrait, counts;
    double tab_y, tab_size, word_x, number, name, rank, state, letters, name_letters, caption_size, hints_y, hints_size;
};
constexpr PrisonersLayout kCoarsePrisoners = {false, false, 36, 1.0, 20, 0, 10, 28, 38, 1.0, 1.0, 1.0, 208, 1.0};
constexpr PrisonersLayout kFinePrisoners = {true, true, 33.5, 0.75, 66, 0.5, 6, 20.5, 28.5, 0.5, 0.75, 0.75, 209, 0.8};
const PrisonersLayout& prisoners_layout() { return has_fine_layer() ? kFinePrisoners : kCoarsePrisoners; }

double grid_row_height(int tab) { return count_of_tab(tab) <= 15 ? 20.0 : 14.5; }

bool map_stands(const PrisonerLevel& of) { return of.small_height > of.small_width && of.small_height > 144; }

Box map_box(const PrisonerLevel& of) {
    return map_stands(of) ? Box{kMapLeft, kMapTop, kStandingWidth, kStandingHeight} : Box{kMapLeft, kMapTop, kMapWidth, kMapHeight};
}

// Where the middle of the map goes for who is there: their feet some way over its bottom, or who hangs in its middle, and not past the level but where it is smaller.
double kept_in(double middle, double shown, double whole) { return shown >= whole ? whole / 2.0 : std::clamp(middle, shown / 2.0, whole - shown / 2.0); }

void map_place_of(int one, double height, double* x, double* y) {
    const Prisoner& of = g_prisoners[one];
    *x = of.x;
    *y = of.hangs != 0 ? of.y - 24.0 : of.y + 22.0 - height / 2.0;
}

void choose_prisoner(int one) {
    const bool same_level = g_prisoners[one].level == g_map_level;
    g_prisoner = one;
    g_prisoner_of_tab[g_prisoners[one].mission] = one;
    load_map(g_prisoners[one].level);
    g_map_by_hand = false;
    // On another level's map it is there at once, coming out of the dark, and on the same one the picture goes to it.
    if (!same_level) {
        const Box box = map_box(g_prisoner_levels[static_cast<std::size_t>(g_map_level)]);
        map_place_of(one, box.height, &g_map_x, &g_map_y);
    }
    if (!same_level || !prisoner_found(one)) g_prisoner_clock = 0;
}

void open_prisoners() {
    g_prisoners_open = true;
    g_map_open = false;
    g_map_zoom = 0;
    g_map_level = -1;
    g_prisoner_tab_clock = kBuilt;
    choose_prisoner(g_prisoner >= 0 ? g_prisoner : start_of_tab(0));
    g_prisoner_clock = kBuilt;
}

// Another one of those found in the same level, or the same one if there is no other.
int next_on_the_map(int by) {
    int next = g_prisoner;
    do next = (next + by + kPrisonerCount) % kPrisonerCount;
    while (next != g_prisoner && !(g_prisoners[next].level == g_prisoners[g_prisoner].level && prisoner_found(next)));
    return next;
}

void map_step() {
    const PrisonerLevel& of = g_prisoner_levels[static_cast<std::size_t>(g_map_level)];
    if (g_pressed & (kB | kStart | kA)) {
        g_map_open = false;
        g_map_by_hand = false;
        g_menu_song = kChosenSound;
        return;
    }
    if (g_pressed & (kL | kR)) {
        const int next = next_on_the_map((g_pressed & kR) ? 1 : -1);
        g_menu_song = next == g_prisoner ? kDeniedSound : kCursorSound;
        choose_prisoner(next);
        return;
    }
    // By hand it goes quicker the longer it is held.
    const auto pushed = [](double& speed, bool less, bool more) {
        const double wanted = more == less ? 0.0 : more ? 9.0 : -9.0;
        speed += (wanted - speed) * (wanted == 0.0 ? 0.3 : 0.07);
        if (std::abs(speed) < 0.05) speed = 0.0;
    };
    pushed(g_map_speed_x, (g_held & kLeft) != 0, (g_held & kRight) != 0);
    pushed(g_map_speed_y, (g_held & kUp) != 0, (g_held & kDown) != 0);
    if (g_held & kDirections) g_map_by_hand = true;
    if (!g_map_by_hand) return;
    g_map_x = kept_in(g_map_x + g_map_speed_x, kLargeWidth, of.width);
    g_map_y = kept_in(g_map_y + g_map_speed_y, kLargeHeight, of.height);
}

void go_to_prisoner_tab(int tab, int side) {
    g_prisoner_tab_side = side;
    g_prisoner_tab_clock = 0;
    choose_prisoner(g_prisoner_of_tab[tab] >= 0 ? g_prisoner_of_tab[tab] : start_of_tab(tab));
    g_menu_song = kChosenSound;
}

void prisoners_step() {
    tick(g_prisoner_clock);
    tick(g_prisoner_tab_clock);
    g_map_zoom = std::clamp(g_map_zoom + (g_map_open ? 1 : -1), 0, kMapZoomFrames);
    if (!g_map_open) g_map_speed_x = g_map_speed_y = 0.0;
    if (!g_map_by_hand) {
        const Box box = map_box(g_prisoner_levels[static_cast<std::size_t>(g_map_level)]);
        double x = 0.0, y = 0.0;
        map_place_of(g_prisoner, g_map_open ? kLargeHeight * 0.7 : box.height, &x, &y);
        g_map_x += (x - g_map_x) * 0.2;
        g_map_y += (y - g_map_y) * 0.2;
        if (std::abs(x - g_map_x) + std::abs(y - g_map_y) < 0.5) g_map_x = x, g_map_y = y;
    }
    if (g_map_open) {
        map_step();
        return;
    }
    if (g_pressed & (kB | kStart)) {
        leave(Own::Prisoners);
        g_menu_song = kChosenSound;
        return;
    }
    if (g_pressed & kA) {
        g_map_open = prisoner_found(g_prisoner);
        g_menu_song = g_map_open ? kChosenSound : kDeniedSound;
        return;
    }
    const int tab = g_prisoners[g_prisoner].mission;
    if (g_pressed & (kL | kR)) {
        const int side = (g_pressed & kR) ? 1 : -1;
        go_to_prisoner_tab((tab + side + kPrisonerTabs) % kPrisonerTabs, side);
        return;
    }
    const int by = (g_repeated & kRight) ? 1 : (g_repeated & kLeft) ? -1 : (g_repeated & kDown) ? kPrisonerColumns : (g_repeated & kUp) ? -kPrisonerColumns : 0;
    if (by == 0) return;
    const int first = first_of_tab(tab), count = count_of_tab(tab);
    choose_prisoner(first + (g_prisoner - first + by + count) % count);
    g_menu_song = kCursorSound;
}

// ----- Its drawing. A plain color, on the layer or the canvas, where one that is seen through is only darker.
void plain(double x, double y, double width, double height, std::uint32_t color) {
    if (g_to_layer) layer_fill(x, y, width, height, color);
    else if (color >> 24 == 255u) fill(static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y)), static_cast<int>(std::lround(width)), static_cast<int>(std::lround(height)), rgb(color & 0xFFFFFFu));
    else if ((color & 0xFFFFFFu) == 0u) see_through(static_cast<int>(x), static_cast<int>(y), static_cast<int>(width), static_cast<int>(height));
}

constexpr std::uint32_t kLineColor = 0xFF968C7Cu, kDimLineColor = 0xFF5C5448u;

void outlined(const Box& box, std::uint32_t line, double thick = 1.0) {
    const double dark = thick + 0.5;
    plain(box.x - dark, box.y - dark, box.width + 2.0 * dark, box.height + 2.0 * dark, 0xFF080606u);
    plain(box.x - thick, box.y - thick, box.width + 2.0 * thick, box.height + 2.0 * thick, line);
    plain(box.x, box.y, box.width, box.height, 0xFF0A0808u);
}

// A part of a picture, each of its pixels as wide as asked for.
void put_part(const std::uint16_t* pixels, int width, int height, double from_x, double from_y, double from_width, double from_height, double x, double y, double size) {
    if (g_to_layer) {
        g_host_layer.pieces.push_back({layer_picture(pixels, width, height), static_cast<float>(from_x), static_cast<float>(from_y), static_cast<float>(from_width), static_cast<float>(from_height),
                                       static_cast<float>(x), static_cast<float>(y), static_cast<float>(from_width * size), static_cast<float>(from_height * size), 0xFFFFFFFFu, false});
        return;
    }
    for (int row = 0; row < static_cast<int>(from_height * size); ++row) {
        for (int column = 0; column < static_cast<int>(from_width * size); ++column) {
            const std::uint16_t color = pixels[static_cast<std::size_t>(from_y + (row + 0.5) / size) * width + static_cast<std::size_t>(from_x + (column + 0.5) / size)];
            const int to_x = static_cast<int>(x) + column, to_y = static_cast<int>(y) + row;
            if ((color & kDraws) != 0u && to_x >= 0 && to_x < kWidth && to_y >= 0 && to_y < kHeight) g_canvas[to_y][to_x] = color;
        }
    }
}

// A portrait in a box, with the face in it however low the box is.
void draw_portrait(int one, const Box& box, double size) {
    const PrisonerPortrait& of = g_prisoner_portraits[g_prisoners[one].portrait];
    const double width = std::min(box.width / size, 1.0 * g_portrait_width), height = std::min(box.height / size, 1.0 * g_portrait_height);
    const double x = std::clamp(of.face_x - width / 2.0, 0.0, g_portrait_width - width), y = std::clamp(of.face_y - height * 0.42, 0.0, g_portrait_height - height);
    put_part((prisoner_found(one) ? of.found : of.missing).data(), g_portrait_width, g_portrait_height, std::floor(x), std::floor(y), width, height, box.x, box.y, size);
}

constexpr int kArrowUnder = 6;  // Under the feet of who hangs.

// What the map shows, a pixel for each of the canvas's, from a corner of the level: its layers, who was found there, and an arrow over the one chosen.
void make_view(int left, int top, int width, int height) {
    const PrisonerLevel& of = g_prisoner_levels[static_cast<std::size_t>(g_map_level)];
    g_map_made.assign(static_cast<std::size_t>(width) * height, kDraws);
    const auto far_from = [](int at, int shown, int whole, int far) { return whole > shown ? std::clamp(at, 0, whole - shown) * std::max(far - shown, 0) / (whole - shown) : 0; };
    const int far_x = far_from(left, width, of.width, of.far_width), far_y = far_from(top, height, of.height, of.far_height);
    for (int row = 0; row < height; ++row) {
        const int y = top + row;
        if (y < 0 || y >= of.height) continue;
        std::uint16_t* const to = g_map_made.data() + static_cast<std::size_t>(row) * width;
        const std::uint8_t* const near = g_map_near.data() + static_cast<std::size_t>(y) * of.width;
        const std::uint8_t* const far = g_map_far.empty() ? nullptr : g_map_far.data() + static_cast<std::size_t>((far_y + row) % of.far_height) * of.far_width;
        for (int column = std::max(0, -left); column < std::min(width, of.width - left); ++column) {
            const std::uint8_t in_front = near[left + column], behind = far != nullptr ? far[(far_x + column) % of.far_width] : std::uint8_t{0};
            if (in_front != 0u || behind != 0u) to[column] = g_map_colors[in_front != 0u ? in_front : behind];
        }
    }
    const auto put = [&](const std::uint16_t* pixels, int wide, int tall, int x, int y) {
        for (int row = std::max(0, -y); row < std::min(tall, height - y); ++row) {
            for (int column = std::max(0, -x); column < std::min(wide, width - x); ++column) {
                const std::uint16_t color = pixels[static_cast<std::size_t>(row) * wide + column];
                if (color & kDraws) g_map_made[static_cast<std::size_t>(y + row) * width + x + column] = color;
            }
        }
    };
    const auto stands = [&](int one) {
        const Prisoner& who = g_prisoners[one];
        const PrisonerBody& body = g_prisoner_bodies[who.body];
        put(body.pixels.data(), body.width, body.height, who.x + body.left - left, who.y + body.top - top);
    };
    for (int one = 0; one < kPrisonerCount; ++one) {
        if (one != g_prisoner && g_prisoners[one].level == g_map_level && prisoner_found(one)) stands(one);
    }
    if (prisoner_found(g_prisoner)) {
        stands(g_prisoner);
        constexpr const char* kArrow[] = {"#########", "#ooooooo#", " #ooooo# ", "  #ooo#  ", "   #o#   ", "    #    "};
        std::uint16_t arrow[6 * 9] = {};
        const Prisoner& who = g_prisoners[g_prisoner];
        // Over a head, and under the feet of who hangs, upside down, as over them there is the rope and often the end of the level.
        const bool under = who.hangs != 0;
        for (int row = 0; row < 6; ++row) {
            for (int column = 0; column < 9; ++column) {
                const char c = kArrow[under ? 5 - row : row][column];
                arrow[row * 9 + column] = c == '#' ? kDraws : c == 'o' ? rgb(row < 3 ? 0xF8E060u : 0xF8B000u) : std::uint16_t{0};
            }
        }
        const int step = static_cast<int>(g_ticks / 8u % 4u), away = step == 3 ? 1 : step;
        put(arrow, 9, 6, who.x - (under ? 4 : 3) - left, (under ? who.y + kArrowUnder + away : who.y + g_prisoner_bodies[who.body].top - 8 - away) - top);
        return;
    }
    // One not found: blocks of gray, which tell a cave from a sky and not much more.
    constexpr int kBlock = 10;
    for (int row = 0; row < height; row += kBlock) {
        for (int column = 0; column < width; column += kBlock) {
            const int down = std::min(kBlock, height - row), across = std::min(kBlock, width - column);
            unsigned light = 0u;
            for (int i = 0; i < down * across; ++i) {
                const unsigned color = g_map_made[static_cast<std::size_t>(row + i / across) * width + column + i % across];
                light += (color & 31u) * 2u + (color >> 5 & 31u) * 5u + (color >> 10 & 31u);
            }
            light = light * 2u / (8u * 5u * static_cast<unsigned>(down * across));
            for (int i = 0; i < down * across; ++i) g_map_made[static_cast<std::size_t>(row + i / across) * width + column + i % across] = static_cast<std::uint16_t>(kDraws | light | light << 5 | light << 10);
        }
    }
}

// The map in a box, the same pixels however large it is. It says where the box's corner is in the level.
void draw_map(const Box& box, int* left, int* top) {
    const PrisonerLevel& of = g_prisoner_levels[static_cast<std::size_t>(g_map_level)];
    const int width = static_cast<int>(box.width), height = static_cast<int>(box.height);
    *left = static_cast<int>(std::floor(kept_in(g_map_x, width, of.width) - width / 2.0));
    *top = static_cast<int>(std::floor(kept_in(g_map_y, height, of.height) - height / 2.0));
    make_view(*left, *top, width, height);
    if (!g_to_layer) {
        draw_cell(g_map_made.data(), width, height, static_cast<int>(box.x), static_cast<int>(box.y));
        return;
    }
    if (g_map_made != g_map_shown || g_map_shown_width != width) {
        g_map_shown = g_map_made;
        g_map_shown_width = width;
        for (std::size_t i = 0u; i < g_map_shown.size(); ++i) g_map_view.pixels[i] = layer_color(g_map_shown[i]);
        g_map_view.changed(width, height);
    }
    layer_put(g_map_view.picture, box.x, box.y, width, height);
}

// A round mark for the small map, with a dark edge.
const std::uint16_t* map_dot(bool chosen) {
    constexpr const char* kDot[] = {"  ###  ", " #ooo# ", "#ooooo#", "#ooooo#", "#ooooo#", " #ooo# ", "  ###  "};
    static std::uint16_t dots[2][7 * 7] = {};
    if (dots[0][3] == 0u) {
        for (int i = 0; i < 2 * 7 * 7; ++i) {
            const char c = kDot[i % 49 / 7][i % 7];
            dots[i / 49][i % 49] = c == '#' ? kDraws : c == 'o' ? rgb(i / 49 == 0 ? 0xE8E8E8u : 0xF8D040u) : std::uint16_t{0};
        }
    }
    return dots[chosen ? 1 : 0];
}

// All of the level, small, in its box, with who was found and what the map shows of it.
void draw_small_map(const Box& box, const Box& shown) {
    const PrisonerLevel& of = g_prisoner_levels[static_cast<std::size_t>(g_map_level)];
    const bool found = prisoner_found(g_prisoner);
    const double times = std::min(box.width / of.width, box.height / of.height), width = of.width * times, height = of.height * times;
    const double x = box.x + (box.width - width) / 2.0, y = box.y + (box.height - height) / 2.0;
    outlined(box, kDimLineColor);
    if (g_to_layer) {
        layer_put(g_map_whole.picture, x, y, width, height);
        g_host_layer.pieces.back().color = found ? 0xFFC8C8C8u : 0xFF707070u;
    } else {
        put_part(g_map_small.data(), of.small_width, of.small_height, 0, 0, of.small_width, of.small_height, x, y, width / of.small_width);
    }
    if (!found) return;
    const double x0 = std::max(shown.x, 0.0) * times, y0 = std::max(shown.y, 0.0) * times;
    const double x1 = std::min(shown.x + shown.width, 1.0 * of.width) * times, y1 = std::min(shown.y + shown.height, 1.0 * of.height) * times;
    constexpr double kThick = 0.7;
    if (g_to_layer) {
        for (const Box& side : {Box{x0, y0, x1 - x0, kThick}, Box{x0, y1 - kThick, x1 - x0, kThick}, Box{x0, y0, kThick, y1 - y0}, Box{x1 - kThick, y0, kThick, y1 - y0}})
            layer_fill(x + side.x, y + side.y, side.width, side.height, 0xFFF0F0F0u);
    }
    const auto dot = [&](int one, double size) {
        put_part(map_dot(one == g_prisoner), 7, 7, 0, 0, 7, 7, x + g_prisoners[one].x * times - 3.5 * size, y + (g_prisoners[one].y - 12) * times - 3.5 * size, size);
    };
    for (int one = 0; one < kPrisonerCount; ++one) {
        if (one != g_prisoner && g_prisoners[one].level == g_map_level && prisoner_found(one)) dot(one, g_to_layer ? 0.45 : 1.0);
    }
    dot(g_prisoner, g_to_layer ? 0.65 + 0.12 * std::sin(g_ticks * 0.13) : 1.0);
}

// A name of the game's, "CSM.ERMINIDE", in its two parts, with the rank's whole word where the letters before the point are one of the army's.
std::string prisoner_name(int one) {
    const std::string name = card_text(kPrisonerNames + static_cast<std::uint32_t>(one) + 1u);
    const std::size_t point = name.find('.');
    return point == std::string::npos ? name : name.substr(point + 1u);
}

std::string prisoner_rank(int one) {
    static const std::map<std::string, const char*> ranks = {{"PVT", "PRIVATE"}, {"PFC", "PRIVATE 1ST"}, {"CPL", "CORPORAL"}, {"SSG", "STAFF SGT."}, {"PSG", "PLATOON SGT."}, {"FSG", "FIRST SGT."},
                                                             {"MSG", "MASTER SGT."}, {"SMA", "SGT. MAJOR"}, {"CSM", "COMMAND SGT."}, {"LCL", "LT. COLONEL"}, {"GEN", "GENERAL"}};
    const std::string name = card_text(kPrisonerNames + static_cast<std::uint32_t>(one) + 1u), letters = name.substr(0u, name.find('.'));
    const auto found = ranks.find(letters);
    return found != ranks.end() ? found->second : name == letters ? "" : letters;
}

std::string prisoner_place(int one) {
    const Prisoner& of = g_prisoners[one];
    return (of.mission == kPrisonerTabs - 1 ? std::string("DUNGEON") : "MISSION " + std::to_string(of.mission + 1)) + " - PART " + std::to_string(of.part + 1);
}

void draw_prisoner_tabs(const PrisonersLayout& at) {
    const int chosen = g_prisoners[g_prisoner].mission;
    const auto name_of = [](int tab) { return tab == 0 ? std::string("MISSION 1") : tab == kPrisonerTabs - 1 ? std::string("DUNGEON") : std::to_string(tab + 1); };
    // As far one from the next all of them.
    double apart = kTabsRight - kTabsLeft, x = kTabsLeft;
    for (int tab = 0; tab < kPrisonerTabs; ++tab) apart -= static_cast<double>(name_of(tab).size()) * 8.0 * at.tab_size;
    apart /= kPrisonerTabs - 1;
    for (int tab = 0; tab < kPrisonerTabs; ++tab) {
        const Moving moving({0, -9, 1, 1, 0, 14.0 + 2 * tab, 8}, g_clock);
        const std::string name = name_of(tab);
        const double half = static_cast<double>(name.size()) * 4.0 * at.tab_size, middle = x + half;
        x += 2.0 * half + apart;
        const Colors* const colors = tab == chosen ? &g_yellow : nullptr;
        if (g_map_zoom == 0) spot(middle - half - 4.0, at.tab_y - 4.0, 2.0 * half + 8.0, 20.0, true, nullptr, [tab] {
            if (tab != g_prisoners[g_prisoner].mission) go_to_prisoner_tab(tab, tab > g_prisoners[g_prisoner].mission ? 1 : -1);
        });
        write_around(g_small, middle, at.tab_y, at.tab_size, name, colors);
        int all = 0;
        const int found = found_of(tab, -1, &all);
        if (at.counts) write_around(g_small, middle, at.tab_y + 9.0, 0.5, std::to_string(found) + "/" + std::to_string(all), tab == chosen ? &g_yellow : found == all ? &g_green : &g_gray);
        if (tab == chosen) plain(middle - half, at.tab_y + (at.counts ? 6.8 : 9.0), 2.0 * half, 0.8, 0xFFF8B800u);
    }
}

void draw_prisoner_grid() {
    const int tab = g_prisoners[g_prisoner].mission, first = first_of_tab(tab), count = count_of_tab(tab);
    const double apart = grid_row_height(tab), height = apart - 1.5;
    const bool new_tab = g_prisoner_tab_clock < 40;
    const auto cell = [&](int one) {
        const int i = one - first;
        const Box box = {kGridLeft + i % kPrisonerColumns * kCellAcross, kGridTop + i / kPrisonerColumns * apart, kCellWidth, height};
        const Way way = new_tab ? Way{26.0 * g_prisoner_tab_side, 0, 1, 1, 0, 0.45 * (i % kPrisonerColumns + i / kPrisonerColumns), 8}
                                : Way{0, 0, 0.1, 0.1, 0, 13 + 0.9 * (i % kPrisonerColumns + 1.5 * (i / kPrisonerColumns)), 10, Ease::Pop};
        const Moving moving(way, new_tab ? g_prisoner_tab_clock : g_clock, box.x + box.width / 2.0, box.y + box.height / 2.0);
        if (g_map_zoom == 0) spot(box.x, box.y, kCellAcross, apart, one == g_prisoner, [one] {
            choose_prisoner(one);
            g_menu_song = kCursorSound;
        });
        const unsigned glow = static_cast<unsigned>(std::abs(static_cast<int>(g_ticks / 2u % 24u) - 12));
        outlined(box, one == g_prisoner ? 0xFFF80000u | (0x90u + glow * 8u) << 8 | glow * 4u : kDimLineColor, one == g_prisoner ? 1.2 : 0.6);
        draw_portrait(one, box, 0.5);
    };
    for (int one = first; one < first + count; ++one) {
        if (one != g_prisoner) cell(one);
    }
    cell(g_prisoner);
}

// Who it is, under the others.
void draw_prisoner_words(const PrisonersLayout& at) {
    const int tab = g_prisoners[g_prisoner].mission;
    const bool found = prisoner_found(g_prisoner);
    const double top = kGridTop + (count_of_tab(tab) + kPrisonerColumns - 1) / kPrisonerColumns * grid_row_height(tab) + 2.5;
    if (at.portrait) {
        const Moving moving({-60, 0, 1, 1, 0, 17, 11}, g_clock);
        const Box box = {kGridLeft, top, 0.75 * g_portrait_width, 0.75 * g_portrait_height};
        outlined(box, kLineColor);
        draw_portrait(g_prisoner, box, 0.75);
    }
    const Moving moving({-90, 0, 1, 1, 0, 19, 11}, g_clock);
    write_from(g_small, at.word_x, top + at.number, at.letters, card_number(g_prisoner), &g_gray);
    const std::string name = found ? prisoner_name(g_prisoner) : "?????";
    // The longest have to fit up to the map.
    write_from(g_tall, at.word_x, top + at.name, std::min(at.name_letters, (kMapLeft - 4.0 - at.word_x) / (8.0 * static_cast<double>(std::max<std::size_t>(name.size(), 1u)))), name, found ? &g_yellow : &g_gray);
    if (found) write_from(g_small, at.word_x, top + at.rank, at.letters, prisoner_rank(g_prisoner));
    write_from(g_small, at.word_x, top + at.state, at.letters, found ? "RESCUED" : "MISSING", found ? &g_green : &g_red);
}

// The map as it goes from its box to nearly all of the screen, the names over who is on it as it is large.
void draw_large_map(const Box& from) {
    const double left_to_go = 1.0 - static_cast<double>(g_map_zoom) / kMapZoomFrames, on = 1.0 - left_to_go * left_to_go * left_to_go;
    const auto between = [&](double a, double b) { return static_cast<double>(std::lround(a + (b - a) * on)); };
    const Box box = {between(from.x, kLargeLeft), between(from.y, kLargeTop), between(from.width, kLargeWidth), between(from.height, kLargeHeight)};
    plain(0, 0, kWidth, kHeight, static_cast<std::uint32_t>(std::lround(170.0 * on)) << 24);
    outlined(box, kLineColor);
    int left = 0, top = 0;
    draw_map(box, &left, &top);
    if (g_map_zoom < kMapZoomFrames) return;
    // Held with the mouse it goes along with it.
    if (!g_still) g_drags = [](double across, double down) {
        const PrisonerLevel& of = g_prisoner_levels[static_cast<std::size_t>(g_map_level)];
        g_map_by_hand = true;
        g_map_x = kept_in(g_map_x - across, kLargeWidth, of.width);
        g_map_y = kept_in(g_map_y - down, kLargeHeight, of.height);
    };
    const bool fine = has_fine_layer();
    const double size = fine ? 0.5 : 1.0;
    {
        std::optional<Clipped> clipped;
        if (g_to_layer) clipped.emplace(box.x, box.y, box.x + box.width, box.y + box.height);
        for (int one = 0; one < kPrisonerCount; ++one) {
            const Prisoner& of = g_prisoners[one];
            if (of.level != g_map_level || !prisoner_found(one) || (!g_to_layer && one != g_prisoner)) continue;
            const std::string name = prisoner_name(one);
            const double half = static_cast<double>(name.size()) * 4.0 * size, x = std::clamp(box.x + of.x - left, box.x + half + 2.0, box.x + box.width - half - 2.0), y = box.y + of.y - top + (of.hangs != 0 && one == g_prisoner ? 16.0 : 4.0);
            plain(x - half - 1.5, y - 1.0, 2.0 * half + 3.0, 8.0 * size + 2.0, 0xB0000000u);
            write_around(g_small, x, y, size, name, one == g_prisoner ? &g_yellow : nullptr);
        }
    }
    const Prisoner& chosen = g_prisoners[g_prisoner];
    int all = 0;
    const int found = found_of(chosen.mission, chosen.part, &all);
    const std::string words = prisoner_place(g_prisoner) + "   " + std::to_string(found) + "/" + std::to_string(all);
    const double letters = fine ? 0.75 : 1.0, width = static_cast<double>(words.size()) * 8.0 * letters;
    plain(kLargeLeft, kLargeTop, width + 8.0, 8.0 * letters + 6.0, 0xB0000000u);
    write_from(g_small, kLargeLeft + 4.0, kLargeTop + 3.0, letters, words, found == all ? &g_green : nullptr);
    const Placed placed(kWidth / 2, prisoners_layout().hints_y, prisoners_layout().hints_size);
    const bool keys = family_shown() == Family::Keyboard, others = next_on_the_map(1) != g_prisoner;
    if (keys && others) draw_hints(0, 0, {{kBitLeft, ""}, {kBitRight, "MOVE"}, {kBitL, ""}, {kBitR, "NEXT"}, {kBitB, "BACK"}});
    else if (keys) draw_hints(0, 0, {{kBitLeft, ""}, {kBitRight, "MOVE"}, {kBitB, "BACK"}});
    else if (others) draw_hints(0, 0, {{kBitLeft, "MOVE"}, {kBitL, ""}, {kBitR, "NEXT"}, {kBitB, "BACK"}});
    else draw_hints(0, 0, {{kBitLeft, "MOVE"}, {kBitB, "BACK"}});
}

const char* prisoners_back() { return back_set("backpris") != nullptr ? "backpris" : "backfile"; }

void draw_prisoners() {
    const PrisonersLayout& at = prisoners_layout();
    const PrisonerLevel& of = g_prisoner_levels[static_cast<std::size_t>(g_map_level)];
    const char* const back = prisoners_back();
    three_plates(back, kPrisonersBarTop, kPrisonersBarBottom, [&] {
        if (back_set("backpris") == nullptr) write_around(g_big, kWidth / 2.0, 7, 1.0, "PRISONERS");
    });
    draw_prisoner_tabs(at);
    draw_prisoner_grid();
    draw_prisoner_words(at);
    const Box box = map_box(of);
    int left = 0, top = 0;
    {
        // It opens from a line at its middle.
        const Moving moving({0, 0, 1, 0, 0, 17, 12}, g_clock, box.x + box.width / 2.0, box.y + box.height / 2.0);
        outlined(box, kLineColor);
        if (g_map_zoom == 0) spot(box.x, box.y, box.width, box.height, true, nullptr);
        if (g_map_zoom == 0 || !g_to_layer) draw_map(box, &left, &top);
        const double dark = 1.0 - std::min(1.0, 1.0 * g_prisoner_clock / kMapFadeFrames);
        if (dark > 0.0 && g_to_layer && motion_on()) layer_fill(box.x, box.y, box.width, box.height, static_cast<std::uint32_t>(std::lround(dark * 255.0)) << 24 | 0x0A0808u);
        if (!prisoner_found(g_prisoner)) write_around(g_big, box.x + box.width / 2.0, box.y + box.height / 2.0 - (g_to_layer ? 16.0 : 8.0), 2.0, "?", &g_gray);
    }
    {
        const Box small = map_stands(of) ? Box{kSmallLeft, kMapTop, kSmallWidth, kStandingHeight} : Box{kMapLeft, kSmallTop, kMapWidth, kSmallHeight};
        const Moving moving({0, 0, 1, 0, 0, 21, 11}, g_clock, small.x + small.width / 2.0, small.y + small.height / 2.0);
        draw_small_map(small, {1.0 * left, 1.0 * top, box.width, box.height});
    }
    {
        const Moving moving({0, 8, 1, 1, 0, 24, 9}, g_clock);
        write_around(g_small, kMapLeft + kMapWidth / 2.0, 190.5, at.caption_size, prisoner_place(g_prisoner));
        const int found = found_of(-1);
        write_up_to(g_small, 301, 9, 1.0, std::to_string(found) + "/" + std::to_string(kPrisonerCount), found == kPrisonerCount ? &g_green : &g_yellow);
    }
    if (g_map_zoom == 0) {
        const Moving moving(kHintsWay, g_clock);
        const Placed placed(kWidth / 2, at.hints_y, at.hints_size);
        if (prisoner_found(g_prisoner)) draw_hints(0, 0, {{kBitL, ""}, {kBitR, "MISSION"}, {kBitA, "MAP"}, {kBitB, "BACK"}});
        else draw_hints(0, 0, {{kBitL, ""}, {kBitR, "MISSION"}, {kBitB, "BACK"}});
    } else draw_large_map(box);
    g_to_layer = false;
}

// ----- The pause, over the game's own, which goes on holding the logic back and the picture dim. The player asked for one at the level of the other menus (2026-12-28).
//
// On the layer, over the game's picture: a low bar of metal under where anyone stands, the player's picture "backpaus", 640 by 448 and seen through where there is nothing
// (tools/pause_menu.py), with its buttons in a row. The first one was two frames over most of the picture, and in a fight nobody saw where they were as the game went on (the player,
// that same day). So what it had at its right, where one is, has a screen of its own that a button of the bar opens. Leaving the mission asks first, as it was one press away from
// going on. With no layer, or with no such picture, a window with the same words.

enum class PauseDoes { GoOn, Map, Options, Asks, Stay, Leave };
struct PauseItem {
    PauseDoes does;
    const char* label;  // On its button.
    const char* plain;  // In the window.
};
bool g_pause_open = false, g_pause_asks = false;
int g_pause_item = 0, g_pause_clock = kBuilt;  // And the frames since the buttons changed for others.
int g_pause_order = -1;  // What the game has to do next, as its own cursor: 0 go on, 1 back to camp.
bool g_pause_up = false;  // The bar is at the top, under the HUD, as someone is where it would be.

const std::vector<PauseItem>& pause_items() {
    static const std::vector<PauseItem> with_map = {{PauseDoes::GoOn, "CONTINUE", "Continue"}, {PauseDoes::Map, "MAP", "Map"}, {PauseDoes::Options, "OPTIONS", "Options"}, {PauseDoes::Asks, "BASE CAMP", "Back to camp"}};
    static const std::vector<PauseItem> without = {with_map[0], with_map[2], with_map[3]};
    static const std::vector<PauseItem> asks = {{PauseDoes::Stay, "STAY", "Stay"}, {PauseDoes::Leave, "LEAVE", "Leave the mission"}};
    return g_pause_asks ? asks : has_layer() ? with_map : without;  // The map is only drawn on the layer.
}

void point_at_pause(int item) {
    g_pause_item = item;
    g_menu_song = kCursorSound;
}

void pause_step() {
    tick(g_pause_clock);
    const int count = static_cast<int>(pause_items().size()), by = (g_repeated & (kDown | kRight)) ? 1 : (g_repeated & (kUp | kLeft)) ? -1 : 0;
    if (by != 0) {
        g_pause_item = (g_pause_item + by + count) % count;
        g_menu_song = kCursorSound;
    }
    const auto asks = [](bool now) {
        g_pause_asks = now;
        g_pause_item = now ? 0 : static_cast<int>(pause_items().size()) - 1;
        g_pause_clock = 0;
        g_menu_song = kChosenSound;
    };
    if (g_pressed & kStart) {
        g_pause_order = 0;
    } else if (g_pressed & kB) {
        if (g_pause_asks) asks(false);
        else g_pause_order = 0;
    } else if (g_pressed & kA) {
        switch (pause_items()[static_cast<std::size_t>(g_pause_item)].does) {
            case PauseDoes::GoOn: g_pause_order = 0; break;
            case PauseDoes::Leave: g_pause_order = 1; break;
            case PauseDoes::Asks: asks(true); break;
            case PauseDoes::Stay: asks(false); break;
            case PauseDoes::Map:
                g_menu_song = kChosenSound;
                g_part_map_open = true;
                break;
            case PauseDoes::Options:
                g_menu_song = kChosenSound;
                open_options();
                break;
        }
    }
    // Still held when the game goes on, it would take it as new: the player jumped on leaving the pause with A.
    if (g_pause_order >= 0) g_until_released = true;
}

// The map's own screen goes back to the pause, or with START right to the game.
void map_screen_step() {
    if (g_pressed & kStart) {
        gone(Own::Map);
        g_pause_order = 0;
        g_until_released = true;
    } else if (g_pressed & (kA | kB)) {
        leave(Own::Map);
        g_menu_song = kChosenSound;
    }
}

// The maps of all the levels, and the picture of the one on the layer.
struct LevelMap {
    std::uint16_t width, height, small_width, small_height;
    std::uint32_t at;
};
static_assert(sizeof(LevelMap) == 12);
constexpr std::uint32_t kManagerPart = 0x020001CCu, kPartLevelAt = 2u, kLoadedMission = 6u, kLoadedPart = 7u, kSavedNow = 0x0200CDD0u;
constexpr std::uint32_t kActorBody = 0xA4u, kBodyPlaceX = 0x16u, kBodyPlaceY = 0x1Au, kViewY = 0x0300443Eu;
constexpr std::size_t kMostLevelMap = 160u * 40u * 16u;
std::vector<LevelMap> g_level_maps;
LivePicture g_level_map(kMostLevelMap);
int g_level_map_of = -1;

// The one of the level that is there, its picture ready, or null.
const LevelMap* level_map_now() {
    static bool looked = false;
    static std::ifstream file;
    if (!looked) {
        looked = true;
        file.open(msa::next_to_exe("level_maps.bin"), std::ios::binary);
        char magic[4] = {};
        std::uint32_t count = 0u;
        if (file.read(magic, 4) && std::string(magic, 4) == "MSLM" && file.read(reinterpret_cast<char*>(&count), 4) && count <= 1024u) {
            g_level_maps.resize(count);
            if (!file.read(reinterpret_cast<char*>(g_level_maps.data()), static_cast<std::streamsize>(count * sizeof(LevelMap)))) g_level_maps.clear();
        }
    }
    const int level = msa::read16(msa::read32(msa::read32(kManagerPart)) + kPartLevelAt);
    if (level < 0 || level >= static_cast<int>(g_level_maps.size())) return nullptr;
    const LevelMap& of = g_level_maps[static_cast<std::size_t>(level)];
    const std::size_t pixels = static_cast<std::size_t>(of.small_width) * of.small_height;
    if (of.width == 0u || of.height == 0u || pixels == 0u || pixels > kMostLevelMap) return nullptr;
    if (level != g_level_map_of) {
        std::vector<std::uint16_t> colors(pixels);
        file.clear();
        file.seekg(of.at);
        if (!file.read(reinterpret_cast<char*>(colors.data()), static_cast<std::streamsize>(pixels * 2u))) return nullptr;
        g_level_map_of = level;
        for (std::size_t i = 0u; i < pixels; ++i) g_level_map.pixels[i] = layer_color(colors[i]);
        g_level_map.changed(of.small_width, of.small_height);
    }
    return &of;
}

bool pause_on_the_layer() { return has_layer() && g_large_backs.count("backpaus") != 0u; }

// Where things go on that picture, in the canvas's pixels: its bar is from 6,190 to 314,222, 7 thick, and its plate from 129,180 to 190,197. At the top it is all of it that much higher.
constexpr double kPauseBarLeft = 6.0, kPauseBarRight = 314.0, kPauseBarBottom = 222.0, kPauseInnerLeft = 13.5, kPauseInnerRight = 306.5, kPauseButtonsY = 200.0, kPauseUp = 142.0;
constexpr int kPauseLowRow = 188;  // Feet from this row of the canvas down would be under it.
constexpr double kPauseButtonSize = 0.75, kPauseButtonsApart = 6.0;

bool someone_is_low() {
    const int top = static_cast<std::int16_t>(msa::read16(kViewY)) + 160 + gba::g_ws_native_view_top;
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t soldier = msa::soldier_playing(who);
        if (soldier == 0u) continue;
        const int row = top - static_cast<std::int16_t>(msa::read16(msa::read32(soldier + kActorBody) + kBodyPlaceY));
        if (row >= kPauseLowRow && row < kHeight + 40) return true;
    }
    return false;
}

// Base Camp's button, as a picture for the layer.
int button_field(const std::string& label) { return static_cast<int>(label.size()) * 8 + 2; }
int pause_button(bool chosen, int field) {
    return layer_picture(button_cell(chosen, field).data(), field + kButtonEnds, kCampButtonHeight);
}

void draw_pause_buttons() {
    const std::vector<PauseItem>& items = pause_items();
    double width = -kPauseButtonsApart;
    for (const PauseItem& item : items) width += (button_field(item.label) + kButtonEnds) * kPauseButtonSize + kPauseButtonsApart;
    // In the middle of the bar, or at its right with the question at its left.
    double x = g_pause_asks ? kPauseInnerRight - 5.0 - width : (kPauseInnerLeft + kPauseInnerRight - width) / 2.0;
    const bool changed = g_pause_clock < 30;
    for (std::size_t i = 0u; i < items.size(); ++i) {
        const int field = button_field(items[i].label);
        const double wide = (field + kButtonEnds) * kPauseButtonSize, high = kCampButtonHeight * kPauseButtonSize;
        const Moving moving({0, 0, 0.5, 0.5, 0, changed ? 1.0 * i : 5.0 + 1.5 * i, 8, Ease::Pop}, changed ? g_pause_clock : g_clock, x + wide / 2.0, kPauseButtonsY + high / 2.0);
        layer_put(pause_button(static_cast<int>(i) == g_pause_item, field), x, kPauseButtonsY, wide, high);
        spot(x, kPauseButtonsY - (g_pause_up ? kPauseUp : 0.0) - 2.0, wide, high + 4.0, static_cast<int>(i) == g_pause_item, [i] { point_at_pause(static_cast<int>(i)); });
        write_around(*g_white, x + (kButtonField + field / 2.0) * kPauseButtonSize, kPauseButtonsY + 4.0 * kPauseButtonSize, kPauseButtonSize, items[i].label);
        x += wide + kPauseButtonsApart;
    }
    if (!g_pause_asks) return;
    const Moving moving({-20, 0, 1, 1, 0, 0, 8}, g_pause_clock);
    write_from(g_small, kPauseInnerLeft + 6.0, kPauseButtonsY - 0.5, 0.75, "LEAVE THE MISSION?", &g_yellow);
    write_from(g_small, kPauseInnerLeft + 6.0, kPauseButtonsY + 7.0, 0.6, "Score and prisoners are lost.");
}

// The part, small, and who plays on it.
void draw_pause_map(const LevelMap& of, const Box& box) {
    const Moving moving({0, 0, 1, 0, 0, 10, 10}, g_clock, box.x + box.width / 2.0, box.y + box.height / 2.0);
    const double times = std::min(box.width / of.width, box.height / of.height), width = of.width * times, height = of.height * times;
    const double x = box.x + (box.width - width) / 2.0, y = box.y + (box.height - height) / 2.0;
    outlined(box, kLineColor, 0.8);
    layer_put(g_level_map.picture, x, y, width, height);
    const bool two = msa::soldier_playing(0) != 0u && msa::soldier_playing(1) != 0u;
    for (int who = 1; who >= 0; --who) {
        const std::uint32_t soldier = msa::soldier_playing(who);
        if (soldier == 0u) continue;
        const std::uint32_t body = msa::read32(soldier + kActorBody);
        const double at_x = std::clamp<double>(static_cast<std::int16_t>(msa::read16(body + kBodyPlaceX)), 0.0, of.width);
        const double at_y = std::clamp<double>(of.height - static_cast<std::int16_t>(msa::read16(body + kBodyPlaceY)) - 16, 0.0, of.height);
        const double size = 1.0 + 0.18 * std::sin(g_ticks * 0.13 + who * 3.0);
        const double dot_x = x + at_x * times, dot_y = y + at_y * times;
        put_part(map_dot(who == 0), 7, 7, 0, 0, 7, 7, dot_x - 3.5 * size, dot_y - 3.5 * size, size);
        if (!two) continue;
        // One over its mark and the other one under it, as they are together most of the time.
        const double name_y = who == 0 ? std::max(dot_y - 10.0, box.y - 6.0) : std::min(dot_y + 4.6, box.y + box.height + 1.0), name_x = std::clamp(dot_x, box.x + 6.0, box.x + box.width - 6.0);
        write_around(g_small, name_x, name_y, 0.65, who == 0 ? "1P" : "2P", who == 0 ? &g_yellow : nullptr);
    }
}

// The mission's prisoners in rows, as the corner's icon, with how many at their right: those the file has, those freed in this mission, in a brighter light, and in the dark the rest.
// Down to where they go is what it gives back.
double draw_map_prisoners(int mission, double left, double y, double right, int in_a_row, bool fine) {
    const Font* icon = back_set("prison");
    if (icon == nullptr || !load_prisoners()) return y;
    const int first = first_of_tab(mission), count = count_of_tab(mission);
    if (count == 0) return y;
    const double size = fine ? 0.75 : 1.0;
    in_a_row = std::min(in_a_row, count);
    int found = 0;
    const auto freed_now = [](int one) { return (msa::read8(kSavedNow + static_cast<std::uint32_t>(one >> 3)) >> (one & 7) & 1) != 0; };
    for (int one = first; one < first + count; ++one) found += prisoner_found(one) || freed_now(one) ? 1 : 0;
    const std::string words = std::to_string(found) + "/" + std::to_string(count);
    const Moving moving({30, 0, 1, 1, 0, 14, 9}, g_clock);
    const double apart = std::min(16.0, (right - left - static_cast<double>(words.size()) * 8.0 * size - 6.0) / in_a_row), wide = std::min(12.0, apart - 0.6), down = wide + 2.0;
    const int rows = (count + in_a_row - 1) / in_a_row;
    write_up_to(g_small, rows == 1 ? right : std::min(right, left + in_a_row * apart + 6.0 + static_cast<double>(words.size()) * 8.0 * size), y + (rows * down - 2.0 - 8.0 * size) / 2.0, size, words, found == count ? &g_green : nullptr);
    const int picture = layer_picture(icon->pixels.data(), icon->width, icon->height);
    for (int i = 0; i < count; ++i) {
        const int one = first + i;
        layer_put(picture, left + i % in_a_row * apart, y + i / in_a_row * down, wide, wide);
        const double shine = 0.5 + 0.5 * std::sin(g_ticks * 0.12);
        g_host_layer.pieces.back().color = freed_now(one) ? 0xFFFFFFFFu : prisoner_found(one) ? 0xFFC8C8C8u : 0xFF303030u;
        if (!freed_now(one)) continue;
        HostLayerPiece light = g_host_layer.pieces.back();
        light.color = static_cast<std::uint32_t>(std::lround(110.0 * shine)) << 24 | 0xFFFFFFu;
        light.adds = true;
        g_host_layer.pieces.push_back(light);
    }
    return y + rows * down;
}

// What each button does in play, the first player's, on what was touched last.
void draw_map_controls(double y, double left, double right, int columns) {
    const Moving moving({0, 10, 1, 1, 0, 17, 9}, g_clock);
    struct Control {
        int control;
        const char* word;
    };
    std::vector<Control> controls = {{kBitA, "Jump"}, {kBitB, "Fire"}, {kBitR, "Grenade"}};
    if (msa::feature_on("weapon_slots")) {
        controls.push_back({kBitSwitch, "Switch"});
        controls.push_back({kBitL, "Throw gun"});
    } else controls.push_back({kBitL, "Blow up"});
    layer_fill(left, y - 5.0, right - left, 0.6, 0x90968C7Cu);
    constexpr double kSize = 0.72, kApart = 13.5;
    const Family family = family_shown();
    const double across = (right - left) / columns;
    for (std::size_t i = 0u; i < controls.size(); ++i) {
        const double x = left + static_cast<double>(i % static_cast<std::size_t>(columns)) * across, row = y + static_cast<double>(i / static_cast<std::size_t>(columns)) * kApart;
        const std::string key = key_label(key_of_control(0, controls[i].control));
        const int wide = family == Family::Keyboard ? key_width(key) : kIconSize;
        {
            const Placed placed(x, row, kSize);
            if (family == Family::Keyboard) draw_key(key, 0, 0);
            else draw_pad_icon(first_word(pad_of_control(0, controls[i].control)), family, 0, 0);
        }
        write_from(g_small, x + wide * kSize + 3.0, row + 3.0, 0.7, controls[i].word);
    }
}

// The map's screen, on the cards' wall: all of the part as large as it goes, the mission's prisoners and what each button does. A long level goes across, with the rest under it, and one
// about as tall as it is wide, or taller, stands at the right with the rest beside it.
constexpr double kMapScreenLeft = 17.0, kMapScreenRight = 303.0, kMapScreenTop = 27.0, kMapScreenBottom = 188.0, kMapAcrossTop = 45.0, kMapAcrossHeight = 92.0, kMapStandsWidth = 184.0;
void draw_map_screen() {
    draw_wall("backplan", "MAP");
    const bool fine = has_fine_layer();
    const std::uint32_t manager = msa::read32(kManagerPart);
    const int mission = msa::read8(manager + kLoadedMission), part = msa::read8(manager + kLoadedPart);
    const LevelMap* const map = level_map_now();
    const double shape = map == nullptr ? 4.0 : 1.0 * map->width / map->height;
    const bool stands = shape < 2.0;
    double width = kMapScreenRight - kMapScreenLeft, height = width / shape;
    if (stands) {
        height = std::min(kMapScreenBottom - kMapScreenTop, kMapStandsWidth / shape);
        width = height * shape;
    } else if (height > kMapAcrossHeight) {
        height = kMapAcrossHeight;
        width = height * shape;
    }
    // What a long one leaves of its room goes over it and under it.
    const double spare = stands ? 0.0 : kMapAcrossHeight - height, right = stands ? kMapScreenRight - width - 10.0 : kMapScreenRight;
    {
        const Moving moving({24, 0, 1, 1, 0, 9, 9}, g_clock);
        const std::string name = mission >= kPrisonerTabs ? "" : mission == kPrisonerTabs - 1 ? "DUNGEON" : "MISSION " + std::to_string(mission + 1), word = "PART " + std::to_string(part + 1);
        write_from(g_tall, kMapScreenLeft, kMapScreenTop - 1.0, 0.9, name, &g_yellow);
        if (stands) write_from(g_tall, kMapScreenLeft, kMapScreenTop + 15.0, 0.9, word);
        else write_up_to(g_tall, right, kMapScreenTop - 1.0, 0.9, word);
    }
    if (map != nullptr) draw_pause_map(*map, stands ? Box{kMapScreenRight - width, kMapScreenTop + (kMapScreenBottom - kMapScreenTop - height) / 2.0, width, height}
                                                    : Box{(kMapScreenLeft + kMapScreenRight - width) / 2.0, kMapAcrossTop + spare * 0.4, width, height});
    double y = stands ? kMapScreenTop + 38.0 : kMapAcrossTop + kMapAcrossHeight + 6.0 - spare * 0.25;
    const bool roomy = right - kMapScreenLeft > 170.0;  // Beside one that stands.
    if (stands && roomy) y += 8.0;
    if (mission < kPrisonerTabs) y = draw_map_prisoners(mission, kMapScreenLeft, y, right, stands ? roomy ? 9 : count_of_tab(mission) > 15 ? 7 : 5 : 25, fine);
    if (fine) draw_map_controls(y + (stands && roomy ? 18.0 : 10.0) + spare * 0.1, kMapScreenLeft, right, !stands ? 3 : roomy ? 2 : 1);
    const Moving moving({0, 10, 1, 1, 0, 16, 8}, g_clock);
    const Placed placed(kWidth / 2.0, 192.5, 0.9);
    draw_hints(0, 0, {{kBitB, "BACK"}, {kBitStart, "CONTINUE"}});
    g_to_layer = false;
}

// In a window of the canvas.
void draw_plain_pause() {
    constexpr int width = 176;
    const std::vector<PauseItem>& items = pause_items();
    const int count = static_cast<int>(items.size()), height = 64 + 20 * std::max(count, 3);
    const int x = (kWidth - width) / 2, y = (kHeight - height) / 2;
    {
        const Moving moving({0, 0, 0.35, 0.1, 0.2, 0, 9, Ease::Pop}, g_clock);
        window(x, y, width, height);
        write_centered(g_big, kWidth / 2, y + 10, "PAUSE");
    }
    for (int i = 0; i < count; ++i) {
        const Moving moving({-26, 0, 1, 1, 0, 5.0 + 2 * i, 8}, g_clock);
        const bool chosen = i == g_pause_item;
        const std::string item = items[static_cast<std::size_t>(i)].plain;
        spot(x + 8, y + 32 + i * 20, width - 16, 20, chosen, [i] { point_at_pause(i); });
        write_centered(g_tall, kWidth / 2, y + 34 + i * 20, item, chosen ? &g_yellow : nullptr);
        if (chosen) write(g_tall, kWidth / 2 - static_cast<int>(item.size()) * 4 - 12, y + 34 + i * 20, ">", &g_yellow);
    }
    const Moving moving({0, 6, 1, 1, 0, 11, 7}, g_clock);
    draw_hints(kWidth / 2, y + height - 28, {{kBitA, "OK"}, {kBitB, "BACK"}});
}

void draw_pause() {
    if (!pause_on_the_layer()) {
        draw_plain_pause();
        return;
    }
    // Low, or all of it as much higher as the top is, from the side it is at.
    const std::size_t first = g_host_layer.pieces.size();
    const Way bar = {0, g_pause_up ? -90.0 : 46.0, 1, 1, 1, 0, 9, Ease::Slam};
    {
        const Moving moving(bar, g_clock);
        layer_put(g_large_backs["backpaus"], 0, 0, kWidth, kHeight);
    }
    g_to_layer = true;
    light_on_the_back("backpaus", g_clock - 14);
    draw_pause_buttons();
    plates_meet(hits(bar), kPauseBarLeft, kPauseBarBottom, kPauseBarRight, kPauseBarBottom, 0.6);
    g_to_layer = false;
    if (!g_pause_up) return;
    for (std::size_t i = first; i < g_host_layer.pieces.size(); ++i) g_host_layer.pieces[i].y -= static_cast<float>(kPauseUp);
}

// The game takes it as its own button on its next step.
void pause_runs(std::uint32_t) {
    play_menu_song();
    if (g_pause_order < 0) return;
    write_byte(kPauseCursor, static_cast<std::uint32_t>(g_pause_order));
    msa::write32(kNewButtons, msa::read32(kNewButtons) | static_cast<std::uint32_t>(kA));
    g_pause_order = -1;
}

// In place of the game's window and its text.
bool pause_window(std::uint32_t, ArmCpuState* cpu) {
    write_byte(kPauseRedraw, 0u);
    msa::guest_return(cpu);
    return true;
}

// ----- Soldier Select: the player's picture of the whole screen, in front of all the game's, with a face behind each of its two holes. The tool made
// the four screens there are (tools/sprite_art.py, SOLDIER_SELECT): the cursor on the first or the second, and the first or the second chosen.

// The menu's own actor is the scene's child, among others of its code: its data has the cursor at +0, 1 or 2, and at +2 not 0 once one is chosen
// (states 0x08024A8D choosing, 0x08024B19, 0x08024B49 and 0x08024B95 chosen, then the one all menus leave by).
constexpr std::uint32_t kActorParent = 0x14u, kSoldierCursor = 0u, kSoldierChosen = 2u;
// The game stamps the face chosen, sprites of a palette of their own, from 7 to the left of the face and 32 down it. A face is at 24 or 128, 32 on the
// game's picture, and at 53 or 180, 72 on the new one.
constexpr std::uint32_t kSoldierStampId = 0x164u;
constexpr int kGameFaceX[] = {24, 128}, kGameFaceY = 32, kSoldierFaceX[] = {53, 180}, kSoldierFaceY = 72;
constexpr int kSoldierHintY = 180;  // Between the two names.

std::uint32_t soldier_menu_data() {
    for (std::uint32_t i = 0u; i < kPoolSize; ++i) {
        const std::uint32_t actor = kPool + i * kActorSize, now = msa::read32(actor + kActorState);
        if (msa::read32(actor + kActorParent) != kSceneActor) continue;
        if (now == kMenuLeaves || (now >= kSoldierSelectFirst && now < kSoldierSelectEnd)) return msa::read32(actor + kActorData);
    }
    return 0u;
}

// With two players (feature two_players), the second one comes in with its Start, and from then on has a cursor of its own: each moves its own
// until one of them chooses, and that soldier is the other one's no more. The game's menu is the first one's, as always: if the second one chose first,
// before the menu's step (0x08024A8C, the state 0x08024A8D while choosing) its cursor is written on the other soldier and the directions are taken off
// its buttons, so it can only take that one. Once the first one has chosen, the second one has the other, and its Start from then on, or on the map
// and a mission's picture, brings it in with that one. Whoever the second one is, it is the soldier the first one is not (two_players.cpp, new_second).
// Each cursor has the player's sign over it, its arrow down to the top of the face's frame, and on one face both side by side, P1 at the left.
constexpr std::uint32_t kSoldierChoosing = 0x08024A8Cu;
struct SecondSelect {
    bool joined = false, chosen = false;
    int cursor = 1;  // 0 Walter, 1 Tyra.
};
SecondSelect g_second_select;
bool g_was_in_soldier_select = false;
// What moves there: the face that a cursor has just come to, and the stamp on the one chosen.
int g_face_pointed = -1, g_face_last = 0, g_face_clock = kBuilt, g_stamp_clock = 0;
bool g_face_taken = false;

bool two_choose() {
    return msa::feature_on("two_players") && g_second_select.joined;
}

void soldier_select_step(std::uint32_t data) {
    if (!msa::feature_on("two_players") || data == 0u) return;
    const int first_cursor = msa::read8(data + kSoldierCursor) == 2u ? 1 : 0;
    const bool first_chose = msa::read16(data + kSoldierChosen) != 0u;
    SecondSelect& second = g_second_select;
    if (!g_was_in_soldier_select) {
        g_face_pointed = -1;
        second = SecondSelect{};
        second.joined = msa::second_in_game();
        second.cursor = 1 - first_cursor;
    }
    if (!second.joined) {
        if ((g_pressed2 & kStart) == 0) return;
        second.joined = true;
        second.cursor = 1 - first_cursor;
        msa::second_joins();
    }
    if (first_chose) {
        second.cursor = 1 - first_cursor;
        second.chosen = true;
        return;
    }
    if (second.chosen) {
        if (g_pressed2 & kB) second.chosen = false;
        return;
    }
    if (g_repeated2 & kLeft) second.cursor = 0;
    if (g_repeated2 & kRight) second.cursor = 1;
    if (g_pressed2 & kA) second.chosen = true;
}

void soldier_choosing(std::uint32_t) {
    play_menu_song();
    if (!two_choose() || !g_second_select.chosen) return;
    const std::uint32_t data = msa::read32(g_cpu.R[0] + kActorData);
    write_byte(data + kSoldierCursor, static_cast<std::uint32_t>(1 - g_second_select.cursor) + 1u);
    const std::uint32_t directions = static_cast<std::uint32_t>(kDirections);
    for (const std::uint32_t buttons : {kNewButtons, kHeldButtons, kRepeatedButtons}) msa::write32(buttons, msa::read32(buttons) & ~directions);
}

// A sign's frame, from the middle of its bottom, a frame every 4 of the game's.
void draw_sign(const char* set, int middle, int bottom) {
    const Font* sign = back_set(set);
    if (sign == nullptr) return;
    const int frames = static_cast<int>(sign->pixels.size() / (static_cast<std::size_t>(sign->width) * sign->height));
    if (frames <= 0) return;
    const int frame = static_cast<int>(g_ticks / 4u) % frames;
    draw_cell(sign->pixels.data() + static_cast<std::size_t>(frame) * sign->width * sign->height, sign->width, sign->height, middle - sign->width / 2, bottom - sign->height);
}

// For the second one, as long as it is not in: PRESS START, blinking, in the tall letters.
void draw_second_prompt(int y) {
    if (!msa::feature_on("two_players")) return;
    if (msa::second_in_game()) return;
    if ((g_ticks / 32u) % 2u == 0u) write_centered(g_tall, kWidth / 2, y, "2P PRESS START");
}

bool draw_soldier_select() {
    const Font* screens = back_set("soldsel");
    constexpr std::size_t kScreen = static_cast<std::size_t>(kWidth) * kHeight;
    if (screens == nullptr || screens->width != kWidth || screens->height != kHeight || screens->pixels.size() < 4u * kScreen) return false;
    const std::uint32_t data = soldier_menu_data();
    const int cursor = data != 0u && msa::read8(data + kSoldierCursor) == 2u ? 1 : 0;
    const bool chosen = data != 0u && msa::read16(data + kSoldierChosen) != 0u;
    const std::uint16_t* screen = screens->pixels.data() + static_cast<std::size_t>(cursor + (chosen ? 2 : 0)) * kScreen;
    // With two, each face by both cursors: chosen by either, or with either's cursor on it, or neither.
    const Font* every = back_set("soldall");
    const bool two = two_choose() && every != nullptr && every->width == kWidth && every->height == kHeight && every->pixels.size() >= 9u * kScreen;
    if (two) {
        const SecondSelect& second = g_second_select;
        int look[2];
        for (int soldier = 0; soldier < 2; ++soldier) {
            const bool taken = (chosen && cursor == soldier) || (second.chosen && second.cursor == soldier);
            look[soldier] = taken ? 2 : cursor == soldier || second.cursor == soldier ? 1 : 0;
        }
        screen = every->pixels.data() + static_cast<std::size_t>(look[0] * 3 + look[1]) * kScreen;
    }
    // Three plates: the title's, from above, and a soldier from each side.
    const Way over = {0, -66, 1, 1, 1, 6, 12, Ease::Slam}, left = {-162, 0, 1, 1, 1, 0, 12, Ease::Slam}, right = {162, 0, 1, 1, 1, 0, 12, Ease::Slam};
    if (chosen) read_sprites();
    const Sheet& stamp = chosen ? sheet_of(kSoldierStampId) : g_no_sheet;
    if (stamp.any) tick(g_stamp_clock);
    else g_stamp_clock = 0;
    // While the stamp falls all of it is on the layer too, as it shakes.
    const bool stamped = stamp.any && g_stamp_clock < 32;
    {
        const Moving plates({{0, 0, kWidth, 63, over}, {0, 63, kWidth / 2.0, kHeight - 63, left}, {kWidth / 2.0, 63, kWidth / 2.0, kHeight - 63, right}}, g_clock, stamped);
        std::copy(screen, screen + kScreen, &g_canvas[0][0]);
    }
    plates_meet(hits(left), kWidth / 2.0, 63, kWidth / 2.0, kHeight, 1.0);
    plates_meet(hits(over), 0, 63, kWidth, 63, 0.7);
    // The face that a cursor has just come to is larger for a moment.
    const int pointed = cursor + (two ? 2 * g_second_select.cursor : 0) + (chosen ? 4 : 0) + (two && g_second_select.chosen ? 8 : 0);
    if (pointed != g_face_pointed) {
        const int changed = pointed ^ std::max(g_face_pointed, 0);
        g_face_clock = g_face_pointed < 0 ? kBuilt : 0;
        g_face_last = (changed & 5) != 0 ? cursor : g_second_select.cursor;
        g_face_taken = (changed & 12) != 0;
        g_face_pointed = pointed;
    } else tick(g_face_clock);
    // What goes over either of those has to be on the layer with it.
    const bool pressed = g_face_clock < 14, layered = stamped || pressed;
    if (pressed) {
        constexpr int kFaceLeft[] = {44, 171}, kFaceTop = 64, kAllWidth = 106, kAllHeight = 135;
        const Way presses = {0, 0, 1.1, 1.1, 1, 0, 14};
        const double middle_x = kFaceLeft[g_face_last] + kAllWidth / 2.0, middle_y = kFaceTop + kAllHeight / 2.0;
        std::optional<Moving> face;
        face.emplace(presses, g_face_clock, middle_x, middle_y);
        for (int y = kFaceTop; y < kFaceTop + kAllHeight; ++y) std::copy(screen + y * kWidth + kFaceLeft[g_face_last], screen + y * kWidth + kFaceLeft[g_face_last] + kAllWidth, &g_canvas[y][kFaceLeft[g_face_last]]);
        // And white for an instant as it is chosen.
        if (g_face_taken && g_face_clock < 12 && motion_on() && !g_still) {
            face.emplace(presses, g_face_clock, middle_x, middle_y);
            layer_fill(kSoldierFaceX[g_face_last] + 4, kSoldierFaceY + 6, 82, 98, static_cast<std::uint32_t>(std::lround(200.0 * (1.0 - g_face_clock / 12.0))) << 24 | 0xFFFFFFu);
        }
    }
    if (two) {
        // Over the middle of the face, their arrows down to the top of its frame, which is at row 65 in the player's picture. Both on one face, side by side.
        constexpr int kFaceWidth = 88, kFrameTop = 65, kSignsApart = 16;
        const int second = g_second_select.cursor, apart = cursor == second ? kSignsApart : 0;
        const Moving moving({0, -50, 1, 1, 0, 17, 12, Ease::Slam}, g_clock, kWidth / 2.0, kHeight / 2.0, layered);
        draw_sign("p1sign", kSoldierFaceX[cursor] + kFaceWidth / 2 - apart, kFrameTop);
        draw_sign("p2sign", kSoldierFaceX[second] + kFaceWidth / 2 + apart, kFrameTop);
    }
    {
        const Moving moving(kHintsWay, g_clock, kWidth / 2.0, kHeight / 2.0, layered);
        draw_second_prompt(kHintsY);
    }
    if (chosen) {
        // It falls on the face from in front.
        constexpr double kStampX = 51.0, kStampY = 56.0;  // Its middle, from the face's corner.
        const double middle_x = kSoldierFaceX[cursor] + kStampX - 7.0, middle_y = kSoldierFaceY + kStampY;
        const Way falls = {0, 0, 3.2, 3.2, 0, 0, 12, Ease::Slam};
        {
            const Moving moving(falls, g_stamp_clock, middle_x, middle_y, stamped);
            if (stamp.any) put(stamp, 0, 0, kGameWidth, kGameHeight, kSoldierFaceX[cursor] - kGameFaceX[cursor], kSoldierFaceY - kGameFaceY);
        }
        if (stamp.any) plates_meet(hits(falls), middle_x - 40, middle_y + 9, middle_x + 40, middle_y - 9, 0.8, g_stamp_clock);
    } else {
        for (int soldier = 0; soldier < 2 && data != 0u; ++soldier) {
            spot(kSoldierFaceX[soldier], kSoldierFaceY, 88, 122, soldier == cursor, [data, soldier] {
                if (two_choose() && g_second_select.chosen) return;
                write_byte(data + kSoldierCursor, static_cast<std::uint32_t>(soldier) + 1u);
                g_menu_song = kCursorSound;
            });
        }
        const Moving moving(kHintsWay, g_clock, kWidth / 2.0, kHeight / 2.0, layered);
        draw_hints(kWidth / 2, kSoldierHintY, {{kBitA, "OK"}});
    }
    return true;
}

// ----- Mission Failed. With the player's picture of the whole screen, that is all of it, from the first step of its letters, which it has written
// itself, and its two choices go over its dark top. Without it, the game's big letters and picture stay, in a frame, and the choices in a window.

constexpr const char* kFailedItems[] = {"Continue", "Back to camp"};
constexpr int kOverChoicesY = 8, kOverChoicesApart = 18, kOverHintY = 46;

void write_failed_choices(std::uint32_t data, int y, int apart) {
    const int cursor = msa::read16(data + kFailedCursor);
    for (int i = 0; i < 2; ++i) {
        const bool chosen = i == cursor;
        const std::string item = kFailedItems[i];
        spot(kWidth / 2 - 70, y + i * apart - 1, 140, apart, chosen, [data, i] {
            write_half(data + kFailedCursor, static_cast<std::uint32_t>(i));
            g_menu_song = kCursorSound;
        });
        write_centered(g_tall, kWidth / 2, y + i * apart, item, chosen ? &g_yellow : nullptr);
        if (chosen) write(g_tall, kWidth / 2 - static_cast<int>(item.size()) * 4 - 12, y + i * apart, ">", &g_yellow);
    }
}

int g_failed_frames = 0, g_failed_quiet = 0;

// It comes from nearer, slower and slower.
void draw_over_back() {
    const Moving moving({0, 0, 1.5, 1.5, 0, 0, 44}, g_clock);
    menu_back("backover");
}

// The screen as its letters come and on its way out: nothing to choose.
void draw_failed_scene() {
    if (back_set("backover") != nullptr) draw_over_back();
    else draw_framed("backfile");
}

// With the arcade's rules there is no continue there: the game over picture for a while, then the result, and Base Camp. failed_menu, before the
// menu's step (0x080058E4, the scene's actor in r0), starts the result, and once it is over writes Back to camp in its cursor and A in the new buttons,
// so the game goes on as if it was chosen.
constexpr std::uint32_t kFailedMenuStep = 0x080058E4u, kFailedBackToCamp = 1u;
// The game over's picture stays until its music, song 14, has ended, the file's if it has one, and a moment more, or at most kGameOverLongest.
constexpr int kGameOverHold = 60, kGameOverQuiet = 30, kGameOverLongest = 20 * 60;  // Frames in the menu's state, after the 64 steps of its letters.

bool arcade_game_over() {
    return msa::feature_on("arcade_life") && msa::feature_on("score");
}

void failed_menu(std::uint32_t) {
    play_menu_song();
    if (!arcade_game_over()) return;
    const bool waited = g_failed_frames >= kGameOverHold && (g_failed_quiet >= kGameOverQuiet || g_failed_frames >= kGameOverLongest);
    if (g_result == Result::Idle && waited && !start_result(ResultKind::GameOver)) {
        g_result_kind = ResultKind::GameOver;
        g_result = Result::Done;
    }
    if (g_result != Result::Done || g_result_kind != ResultKind::GameOver || g_result_finished < 0) return;
    write_half(msa::read32(g_cpu.R[0] + kActorData) + kFailedCursor, kFailedBackToCamp);
    msa::write32(kNewButtons, msa::read32(kNewButtons) | kA);
}

void draw_mission_failed(std::uint32_t data) {
    if (back_set("backover") != nullptr) {
        draw_over_back();
        if (arcade_game_over()) return;
        const Moving moving({0, -30, 1, 1, 0, 0, 16}, g_failed_frames);
        write_failed_choices(data, kOverChoicesY, kOverChoicesApart);
        draw_hints(kWidth / 2, kOverHintY, {{kBitA, "OK"}});
        return;
    }
    constexpr int kFailedWidth = 160, kFailedHeight = 56;
    draw_framed("backfile");
    if (arcade_game_over()) return;
    const int x = (kWidth - kFailedWidth) / 2, y = 118;
    fill(x + 1, y + 1, kFailedWidth - 2, kFailedHeight - 2, rgb(0x101010u));
    put_frame(x, y, kFailedWidth, kFailedHeight);
    write_failed_choices(data, y + 10, 18);
    draw_hints(kWidth / 2, kHintsY, {{kBitA, "OK"}});
}

// ----- Each frame.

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
    if (!g_showing) return g_next_painter ? g_next_painter(index, y, span) : 0;
    if (index > 0) return g_next_painter ? g_next_painter(index - 1, y, span) : 0;
    const int row = y + gba::g_ws_native_view_top;
    if (row >= 0 && row < kHeight) {
        span->pixels = g_picture[row];
        span->x = -gba::g_ws_native_view_left;
        span->width = kWidth;
        span->key = g_key;
        span->levels = g_use_fade && g_faded ? g_levels : nullptr;
    }
    return 1;
}

// ----- The title. The game has its logo in layers, which come one after another: the red of its letters, from in front, their metal over it, and ADVANCE from a side. Once they are
// together it is the game's own picture again, over the player's back, and now and then light crosses it.

// A layer of the game's with 16 colors, of 256 by 256 and where it starts, with the colors its palettes come from, whatever the game's fade is at.
void read_picture_layer(int bg, Sheet* sheet) {
    constexpr std::uint32_t kPaletteSources = 0x03001C58u;
    const gba::GbaBus* bus = gbarecomp::active_bus();
    const std::uint8_t *video = bus->vram_ptr(), *shown = bus->pal_ptr();
    const std::uint16_t control = gbarecomp::active_bus()->io().read16(gba::IoReg::BG0CNT + static_cast<std::uint32_t>(bg) * 2u);
    const std::uint32_t tiles = ((control >> 2) & 3u) * 0x4000u, map = ((control >> 8) & 31u) * 0x800u;
    std::uint16_t colors[16][16];
    for (std::uint32_t slot = 0u; slot < 16u; ++slot) {
        const std::uint32_t source = msa::read32(kPaletteSources + slot * 4u);
        const bool known = source >= 0x08000000u && source < 0x08800000u;
        for (std::uint32_t i = 0u; i < 16u; ++i) {
            const std::uint32_t at = slot * 32u + i * 2u;
            colors[slot][i] = static_cast<std::uint16_t>(kDraws | ((known ? msa::read16(source + i * 2u) : shown[at] | shown[at + 1u] << 8) & 0x7FFFu));
        }
    }
    sheet->clear();
    for (int y = 0; y < kGameHeight; ++y) {
        for (int x = 0; x < kGameWidth; ++x) {
            const std::uint32_t cell = map + static_cast<std::uint32_t>((y / 8) * 32 + x / 8) * 2u, entry = video[cell] | video[cell + 1u] << 8;
            const int column = (entry & 0x400u) ? 7 - x % 8 : x % 8, row = (entry & 0x800u) ? 7 - y % 8 : y % 8;
            const unsigned value = video[(tiles + (entry & 0x3FFu) * 32u + static_cast<std::uint32_t>(row * 4 + column / 2)) & 0xFFFFu] >> ((column & 1) * 4) & 15u;
            if (value == 0u) continue;
            sheet->pixels[y][x] = colors[entry >> 12][value];
            sheet->any = true;
        }
    }
}

void draw_title() {
    constexpr int kLogoRows = 95, kLogoMiddle = kGameY + 52, kTextLayer = 0, kMetalLayer = 1, kRedLayer = 2, kEvery = 400, kLightFrames = 46;
    static Sheet layer;
    title_says_its_name();
    {
        const Moving moving({0, 0, 1.25, 1.25, 0, 0, 24}, g_clock);
        menu_back("backtitl");
    }
    const auto part = [&](int bg, int top, int bottom) {
        read_picture_layer(bg, &layer);
        put(layer, 0, top, kGameWidth, bottom - top, kGameX, kGameY + top);
    };
    if (g_on_planes) {
        const Way red = {0, 0, 4, 4, 0, 4, 14, Ease::Slam}, metal = {0, 0, 2.2, 2.2, 0, 14, 12, Ease::Slam}, advance = {250, 0, 1, 1, 1, 22, 14, Ease::Slam};
        {
            const Moving moving(red, g_clock, kWidth / 2.0, kLogoMiddle);
            part(kRedLayer, 0, kGameHeight);
        }
        {
            const Moving moving(metal, g_clock, kWidth / 2.0, kLogoMiddle);
            part(kMetalLayer, 0, kLogoRows);
        }
        {
            const Moving moving(advance, g_clock);
            part(kMetalLayer, kLogoRows, kGameHeight);
        }
        {
            const Moving moving({0, 0, 1, 1, 0, 34, 8}, g_clock);
            read_sprites();
            for (const Sheet* sheet : sheets_far_to_near()) put(*sheet, 0, 0, kGameWidth, kGameHeight, kGameX, kGameY);
        }
        {
            const Moving moving({0, 14, 1, 1, 0, 34, 12}, g_clock);
            part(kTextLayer, 0, kGameHeight);
        }
        plates_meet(hits(red), 90, kLogoMiddle, 230, kLogoMiddle, 0.6);
        plates_meet(hits(metal), 90, kLogoMiddle, 230, kLogoMiddle, 1.3);
        plates_meet(hits(advance), 92, kGameY + 105, 228, kGameY + 105, 0.8);
        // White for an instant as the metal hits.
        const double lit = 1.0 - (g_clock - hits(metal)) / 9.0;
        if (lit > 0.0 && lit <= 1.0 && g_leaves <= 0.0) layer_fill(0, 0, kWidth, kHeight, static_cast<std::uint32_t>(std::lround(170.0 * lit)) << 24 | 0xFFFFFFu);
        return;
    }
    const int clock = static_cast<int>(g_ticks % kEvery);
    if (clock >= kLightFrames || !motion_on() || g_still) return;
    Plane& logo = next_plane();
    g_canvas = logo.canvas;
    part(kRedLayer, 0, kGameHeight);
    part(kMetalLayer, 0, kGameHeight);
    g_canvas = g_picture;
    const std::size_t before = g_host_layer.pieces.size();
    put_plane(logo);
    if (g_host_layer.pieces.size() == before) return;
    const HostLayerPiece all = g_host_layer.pieces.back();
    light_crosses(logo.picture, all.x, all.y, all.width, all.height, 1.0 * clock / kLightFrames, 22.0, 0x90u);
}

// The logos at the start, by the scene's state: from "Licensed by Nintendo" to the last one's fade, before the title's scene (0x08004CF5). The game's
// picture as it is, and around it its backdrop, white under two of them, as the colors have it now, with the game's fade already in it.
constexpr std::uint32_t kSceneLogosFirst = 0x08004700u, kSceneLogosEnd = 0x08004B00u;
// Start goes past them to the title, the player's wish of 2026-12-27. The game has this for other versions of the cartridge, any button but in the first two logos, by a byte
// (0x03002B08, 2 there and 1 in the European one). Here the scene is taken to the last step of the last logo, with one of its count left: it takes the logo's pictures away and
// starts the fade to the dark, which is made shorter, and from there the game comes to its title by itself.
constexpr std::uint32_t kSceneLastLogo = 0x08004979u, kSceneLogosFade = 0x080049E1u, kSceneCount = 4u, kFadeStep = 0xCu, kFadeLeft = 0x12u;
constexpr int kShortFade = 6;
bool g_past_the_logos = false;

void skip_logos() {
    const std::uint32_t scene = msa::read32(kMissionFailedActor + kActorState);
    if (g_pressed & kStart) g_past_the_logos = true;
    if (!g_past_the_logos) return;
    if (scene != kSceneLogosFade) {
        write_half(kMissionFailedActor + kSceneCount, 1u);
        msa::write32(kMissionFailedActor + kActorState, kSceneLastLogo);
        return;
    }
    if (static_cast<std::int16_t>(msa::read16(kFade + kFadeLeft)) <= kShortFade) return;
    for (std::uint32_t channel = 0u; channel < 6u; channel += 2u) {
        const int now = static_cast<std::int16_t>(msa::read16(kFade + channel)), goal = static_cast<std::int16_t>(msa::read16(kFade + 6u + channel));
        write_half(kFade + kFadeStep + channel, static_cast<std::uint16_t>((goal - now) / kShortFade));
    }
    write_half(kFade + kFadeLeft, static_cast<std::uint32_t>(kShortFade));
}

void draw_logos() {
    const std::uint8_t* colors = gbarecomp::active_bus()->pal_ptr();
    fill(0, 0, kWidth, kHeight, static_cast<std::uint16_t>(kDraws | ((colors[0] | colors[1] << 8) & 0x7FFFu)));
    fill(kGameX, kGameY, kGameWidth, kGameHeight, 0u);
}

// Framed is the game's own picture with a frame around it: the map of the missions, a mission's picture as it starts, and the ending with its staff roll.
enum class Screen { None, Title, FileSelect, SoldierSelect, BaseCamp, MissionFailed, Framed, Logos };

// The menu on screen, by the actor that runs it.
Screen find_menu(std::uint32_t* state, std::uint32_t* data) {
    const std::uint32_t scene = msa::read32(kSceneActor + kActorState);
    for (std::uint32_t i = 0u; i < kPoolSize; ++i) {
        const std::uint32_t actor = kPool + i * kActorSize;
        const std::uint32_t now = msa::read32(actor + kActorState);
        Screen screen = Screen::None;
        // On its way out a menu is still on screen, fading, and only the scene says which one it is.
        if (now == kMenuLeaves) screen = scene == kSceneFiles || scene == kSceneFilesEnd ? Screen::FileSelect : scene == kSceneCamp || scene == kSceneCampEnd ? Screen::BaseCamp :
                                         scene == kSceneMap || scene == kSceneMapEnd ? Screen::Framed : Screen::SoldierSelect;
        else if (now >= kFileSelectFirst && now < kFileSelectEnd) screen = Screen::FileSelect;
        else if (now >= kBaseCampFirst && now < kBaseCampEnd) screen = Screen::BaseCamp;
        else if (now >= kSoldierSelectFirst && now < kSoldierSelectEnd) screen = Screen::SoldierSelect;
        else if (now == kTitle) screen = Screen::Title;
        if (screen != Screen::None) {
            *state = now;
            *data = msa::read32(actor + kActorData);
            return screen;
        }
    }
    if (msa::read32(kMissionFailedActor + kActorState) == kMissionFailedMenu) {
        *state = kMissionFailedMenu;
        *data = msa::read32(kMissionFailedActor + kActorData);
        return Screen::MissionFailed;
    }
    if (scene == kSceneMapStart || scene == kSceneMap || (scene >= kSceneMissionFirst && scene <= kSceneMissionLast) || scene == kSceneFailed || scene == kSceneFailedEnd ||
        (scene >= kSceneEndingFirst && scene <= kSceneEndingLast)) {
        *state = scene;
        return Screen::Framed;
    }
    if (scene >= kSceneLogosFirst && scene < kSceneLogosEnd) return Screen::Logos;
    return Screen::None;
}

// The difficulty as the settings have it, if they do: whatever file is loaded, it is this one.
void keep_difficulty() {
    const std::string chosen = msa::setting(kDifficultyKey);
    if (chosen.empty()) return;
    const std::uint32_t wanted = std::atoi(chosen.c_str()) != 0 ? 1u : 0u;
    if (msa::read8(kDifficultyByte) == wanted) return;
    write_byte(kDifficultyByte, wanted);
    write_byte(kRank, wanted != 0u ? kRankHard : kRankNormal);
}

// The game writes what was chosen in a new file's question: that is the difficulty from now on.
void difficulty_written(std::uint32_t) {
    if (const Row* row = row_of(kDifficultyKey); row != nullptr && set_by_mode(*row)) {
        g_cpu.R[0] = static_cast<std::uint32_t>(row->value);
        return;
    }
    msa::save_setting(kDifficultyKey, (g_cpu.R[0] & 0xFFu) != 0u ? "1" : "0");
}

// That question's step, with its data in r4: where the mode says the difficulty, it is on that and does not move.
void difficulty_asked(std::uint32_t) {
    const Row* const row = row_of(kDifficultyKey);
    if (row == nullptr || !set_by_mode(*row)) return;
    write_byte(g_cpu.R[4] + kDifficultyCursor, static_cast<std::uint32_t>(row->value));
    for (const std::uint32_t buttons : {kNewButtons, kHeldButtons, kRepeatedButtons}) msa::write32(buttons, msa::read32(buttons) & ~static_cast<std::uint32_t>(kDirections));
}

// The screens, by how far in they are, in tens: one that comes over another builds itself, and the one it leaves is there already.
constexpr int kNoScreen = 0, kStillScreen = 1, kTitleScreen = 10, kFilesScreen = 11, kSoldiersScreen = 12, kCampScreen = 13, kMapScreen = 14, kMissionScreen = 15, kFailedScreen = 16;
constexpr int kPauseScreen = 20, kOptionsScreen = 30, kRecordsScreen = 31, kCardsScreen = 32, kPrisonersScreen = 33, kPauseMapScreen = 34, kModesScreen = 40, kCreditsScreen = 41, kResultScreen = 50;
constexpr int kBuildFrames = 50, kOverFrames = 22, kPauseLeaves = 8;
int g_screen = kNoScreen, g_pause_out = 0;
bool g_was_light = false;  // The game's fade has let the screen be seen: from then on, going dark is its way out.

int screen_of(Screen menu, std::uint32_t state) {
    switch (menu) {
        case Screen::Title: return kTitleScreen;
        case Screen::FileSelect: return kFilesScreen;
        case Screen::SoldierSelect: return back_set("soldsel") != nullptr ? kSoldiersScreen : kStillScreen;
        case Screen::BaseCamp: return kCampScreen;
        case Screen::MissionFailed: return kFailedScreen;
        case Screen::Framed:
            if (state == kSceneFailed || state == kSceneFailedEnd) return kFailedScreen;
            if (state >= kSceneMissionFirst && state <= kSceneMissionLast) return kMissionScreen;
            return state >= kSceneEndingFirst && state <= kSceneEndingLast ? kStillScreen : kMapScreen;
        case Screen::Logos: return kStillScreen;
        default: return kNoScreen;
    }
}

// Where the screen that shows is on its way in or out. This port's own leave by their own count, and the game's as its fade takes them to the dark.
void follow_screen(int screen) {
    if (screen != g_screen) {
        g_clock = screen / 10 >= g_screen / 10 ? 0 : kBuilt;
        g_was_light = g_struck = g_said = g_clock == kBuilt;
        g_title_there = screen == kTitleScreen;
        g_leaves = 0.0;
        g_screen = screen;
    } else tick(g_clock);
    const bool was_leaving = g_leaves > 0.0;
    const bool own = screen >= kOptionsScreen && screen < kResultScreen, game = screen >= kTitleScreen && screen < kPauseScreen;
    if (own) {
        g_leaves = g_leave_left > 0 ? 1.0 - (g_leave_left - 1.0) / kLeaveFrames : 0.0;
    } else if (game) {
        double dark = 0.0;
        bool to_the_dark = true;
        for (std::uint32_t channel = 0u; channel < 3u; ++channel) {
            const auto level = [&](std::uint32_t at) { return static_cast<std::int16_t>(msa::read16(kFade + at + channel * 2u)) / 256.0; };
            dark += std::clamp(-level(0u) / 31.0, 0.0, 1.0) / 3.0;
            to_the_dark = to_the_dark && level(6u) <= -30.0;
        }
        if (dark < 0.01) g_was_light = true;
        const double to = g_was_light && to_the_dark ? dark : 0.0;
        g_leaves += std::clamp(to - g_leaves, -0.07, 0.07);
    } else g_leaves = 0.0;
    if (!was_leaving && g_leaves > 0.0 && motion_on()) msa::play_sound("menu leaves", true);
    g_on_planes = game && motion_on() && ((screen == kTitleScreen && g_quit_asks) || g_clock < kBuildFrames || !g_was_light || g_leaves > 0.0);
    g_own_screen = own || screen == kResultScreen || (screen == kPauseScreen && pause_on_the_layer());
    // Without the player's picture of it a screen's back is on the canvas, where the other one would be, and only what it says moves.
    const char* const back = screen == kOptionsScreen ? "backopts" : screen == kModesScreen ? "backmode" : screen == kRecordsScreen || screen == kCreditsScreen ? "recfaces" : screen == kPrisonersScreen ? prisoners_back() : nullptr;
    g_over_another = own && motion_on() && (back == nullptr || back_set(back) != nullptr) && (g_clock < kOverFrames || g_leaves > 0.0);
}

void menus_frame() {
    g_to_layer = false;
    const std::uint32_t auto_fire = msa::setting("game.auto_fire") == "1" ? 1u : 0u;
    if (msa::read8(kAutoFire) != auto_fire) write_byte(kAutoFire, auto_fire);
    keep_difficulty();
    keep_window();
    // Once, with the features all in: a file whose mode and rules differ gets the mode's.
    static bool mode_kept = false;
    if (!mode_kept) {
        mode_kept = true;
        keep_mode();
    }
    read_host_buttons();
    mouse_step(g_listening >= 0 || g_leave_left > 0);
    const bool in_level = msa::read32(kManagerState) != kFreeActor;
    std::uint32_t state = 0u, data = 0u;
    const Screen menu = in_level ? Screen::None : find_menu(&state, &data);
    const bool paused = in_level && msa::read8(kPaused) != 0u;
    // Where there is nothing to choose, a click is what goes on.
    if (menu == Screen::Title || menu == Screen::Logos) g_anywhere = kBitStart;
    else if ((menu == Screen::Framed && state >= kSceneMissionFirst && state <= kSceneMissionLast) || (menu == Screen::None && !in_level)) g_anywhere = kBitA;
    if (menu != Screen::Title && menu != Screen::FileSelect) g_quit_asks = false;
    if (menu != Screen::FileSelect) g_file_quit = false, g_file_goes = -1;
    if (paused && !g_pause_open) {
        g_pause_open = true;
        g_pause_asks = false;
        g_pause_item = 0;
        g_pause_clock = kBuilt;
        g_pause_order = -1;
        g_pause_up = someone_is_low();
        // The game sees a button before this does: this one has just opened it.
        g_pressed = g_repeated = 0;
    }
    // Its window closes over the game, which goes on.
    if (g_pause_out > 0) --g_pause_out;
    if (!paused && g_pause_open && in_level && motion_on()) {
        g_pause_out = kPauseLeaves;
        msa::play_sound("menu leaves", true);
    }
    if (!paused) g_pause_open = g_part_map_open = false;
    // In the menus OK and BACK are their own, and in play the game's. What is held means another thing from now on, so it does not count until it is let go.
    const int in_menus = !in_level || paused ? 1 : 0;
    if (in_menus != g_host_menu_controls) {
        g_host_menu_controls = in_menus;
        g_until_released = g_wait_release = true;
    }
    if (g_options_open && !paused && menu != Screen::FileSelect && menu != Screen::BaseCamp) g_options_open = false;
    if (menu != Screen::BaseCamp) g_camp_extra = g_camp_asks = 0, g_records_open = g_cards_open = g_prisoners_open = false;
    // The rest have no step of the game's that plays it.
    if (menu == Screen::None || menu == Screen::Logos || (menu == Screen::Framed && state != kSceneMap)) g_menu_song = paused ? g_menu_song : 0u;
    if (menu != Screen::BaseCamp && !g_options_open) g_modes_open = false;
    if (!g_options_open) g_credits_open = false;
    // The final result, while the ending's start waits for it. A state loaded from somewhere else ends it.
    const std::uint32_t scene = msa::read32(kSceneActor + kActorState);
    const bool in_failed = scene >= kSceneFailed && scene <= kSceneFailedEnd;
    g_failed_frames = scene == kMissionFailedMenu ? g_failed_frames + 1 : 0;
    g_failed_quiet = scene == kMissionFailedMenu && !msa::music_heard() ? g_failed_quiet + 1 : 0;
    const bool by_ending = g_result_kind == ResultKind::Ending;
    if (g_result == Result::Showing && scene != (by_ending ? kSceneEndingStart : kMissionFailedMenu)) g_result = Result::Idle;
    if (g_result == Result::Done && !(by_ending ? scene >= kSceneEndingFirst && scene <= kSceneEndingLast : in_failed)) g_result = Result::Idle;
    const bool result_up = g_result == Result::Showing;
    // After a game over's result, dark until Base Camp, where the game would show its picture of it again as it fades out.
    const bool result_dark = g_result == Result::Done && !by_ending && g_result_finished >= 0;

    // The second player in Soldier Select and on the way to a mission: its own controls, a cursor of its own, and its Start to come in.
    ++g_ticks;
    const bool map_screen = menu == Screen::Framed && (state == kSceneMapStart || state == kSceneMap || (state >= kSceneMissionFirst && state <= kSceneMissionLast));
    g_host_menu_two = msa::feature_on("two_players") && (menu == Screen::SoldierSelect || map_screen) ? 1 : 0;
    read_second_buttons();
    if (menu == Screen::SoldierSelect) soldier_select_step(soldier_menu_data());
    g_was_in_soldier_select = menu == Screen::SoldierSelect;
    if (map_screen && msa::feature_on("two_players") && (g_pressed2 & kStart)) msa::second_joins();
    if (menu == Screen::Logos) skip_logos();
    else g_past_the_logos = false;

    if (g_leave_left > 0 && !is_open(g_leaving)) g_leave_left = 0;
    if (result_up) {
        result_step();
        if (result_over()) g_result = Result::Done;
    } else if (g_leave_left > 0) {
        if (--g_leave_left == 0) gone(g_leaving);
    } else if (g_quit_asks) {
        quit_step();
    } else if (g_credits_open) {
        credits_step();
    } else if (g_modes_open) {
        modes_step();
    } else if (g_options_open) {
        options_step();
    } else if (g_records_open) {
        records_step();
    } else if (g_cards_open) {
        cards_step();
    } else if (g_prisoners_open) {
        prisoners_step();
    } else if (g_part_map_open) {
        map_screen_step();
    } else if (g_pause_open && g_pause_order < 0) {
        pause_step();
    } else if (menu == Screen::FileSelect && state == kFileList && (g_pressed & kA) && msa::read8(data + kFileCursor) == kFileOption) {
        g_menu_song = kChosenSound;
        open_section(0);
        open_options();
    } else if ((menu == Screen::Title && (g_pressed & kB)) || (menu == Screen::FileSelect && state == kFileList && ((g_pressed & kB) || (g_file_quit && (g_pressed & (kA | kStart)))))) {
        ask_to_quit();
        g_wait_release = true;
    } else if (g_camp_asks != 0) {
        // The game saw that button first, and it may be new here only on the next frame.
        if (g_camp_asks == 1) {
            open_modes();
        } else if (g_camp_asks == 2) {
            open_section(0);
            open_options();
        } else if (g_camp_asks == kAsksCards) {
            open_cards();
        } else if (g_camp_asks == kAsksPrisoners) {
            open_prisoners();
        } else {
            open_records();
        }
        g_wait_release = true;
    }
    g_camp_asks = 0;

    // Screens of this port's own, over all of the game's.
    const bool own_screen = g_options_open || g_records_open || g_modes_open || g_cards_open || g_prisoners_open || g_part_map_open || result_up || result_dark;
    g_capture = own_screen || g_pause_open || g_quit_asks || g_until_released;
    const bool continuing = msa::continue_on_screen();
    g_showing = own_screen || g_pause_open || menu != Screen::None || continuing;
    g_use_fade = !g_pause_open && !own_screen && !continuing && menu != Screen::Logos;
    // These have art of their own all over, and the rest of the canvas stays as it is around it.
    msa::set_canvas_open(menu != Screen::None || result_up || result_dark);
    const int screen = result_up || result_dark ? kResultScreen : g_credits_open ? kCreditsScreen : g_modes_open ? kModesScreen : g_options_open ? kOptionsScreen : g_records_open ? kRecordsScreen : g_cards_open ? kCardsScreen : g_prisoners_open ? kPrisonersScreen : g_part_map_open ? kPauseMapScreen :
                       g_pause_open ? kPauseScreen : screen_of(menu, state);
    follow_screen(screen);
    if (!g_showing) {
        if (g_pause_out > 0) {
            g_leaves = 1.0 - (g_pause_out - 1.0) / kPauseLeaves;
            g_own_screen = pause_on_the_layer();
            draw_pause();
        }
        return;
    }
    // Out of the levels a screen can come with no fade, as the map of the missions does, on a step that sends no colors: the fade is read as it is now.
    if (!in_level) palettes_sent(0u);
    clear_picture();
    bool whole_soldier_select = false;  // The player's picture of that screen, in front of all the game's.
    const auto draw_menu = [&] {
        if (menu == Screen::FileSelect) draw_file_select(state, data);
        else if (menu == Screen::BaseCamp) draw_base_camp(data);
        else if (menu == Screen::MissionFailed) draw_mission_failed(data);
        else if (menu == Screen::Framed && (state == kSceneFailed || state == kSceneFailedEnd)) draw_failed_scene();
        else if (menu == Screen::Framed) draw_framed("backmap");
        else if (menu == Screen::Logos) draw_logos();
        else if (menu == Screen::Title) draw_title();
        else if (menu == Screen::SoldierSelect && draw_soldier_select()) whole_soldier_select = true;
        else if (menu != Screen::None) menu_back("backfile");
    };
    if (g_over_another) {
        // What it comes over, as it is, and darker the more of this one there is.
        g_still = true;
        if (g_pause_open) draw_pause();
        else draw_menu();
        if ((g_modes_open || g_credits_open) && g_options_open) {
            g_over_another = false;
            draw_options();
            g_over_another = true;
        }
        g_still = false;
        const double most = screen == kRecordsScreen || screen == kCreditsScreen ? 255.0 : 150.0;
        layer_fill(0, 0, kWidth, kHeight, static_cast<std::uint32_t>(std::lround(most * std::min(1.0, g_clock / 9.0) * (1.0 - g_leaves))) << 24);
    }
    if (g_on_planes) fill(0, 0, kWidth, kHeight, kDraws);
    if (result_up) draw_result();
    else if (result_dark) fill(0, 0, kWidth, kHeight, kDraws);
    else if (g_credits_open) draw_credits_screen();
    else if (g_modes_open) draw_modes();
    else if (g_options_open) draw_options();
    else if (g_records_open) draw_records();
    else if (g_cards_open) draw_cards();
    else if (g_prisoners_open) draw_prisoners();
    else if (g_part_map_open) draw_map_screen();
    else if (g_pause_open) draw_pause();
    else draw_menu();
    if (g_quit_asks) draw_quit();
    // The large pictures of the screens that can come next.
    if (g_clock > 6 && (!g_own_screen || screen == kPauseScreen) && (g_pause_open || menu == Screen::FileSelect || menu == Screen::BaseCamp)) {
        for (const auto& [name, picture] : g_large_backs) show_soon(picture, kHeight);
    }
    // Without that picture Soldier Select's art is at the back, with the game's faces and frames over it. The title's logo is part of its art.
    g_key = own_screen || whole_soldier_select ? 0 : menu == Screen::SoldierSelect ? kKeyOverTheBack : menu == Screen::Title && !g_on_planes && !g_quit_asks ? kKeyBehindAll : 0;
    if (own_screen || g_pause_open || g_quit_asks) return;
    // Beside the arcade's PUSH START, which goes from 120 to 198 and from row 150 to 163.
    if (continuing) draw_button(kBitStart, 202, 149);
    if (menu == Screen::SoldierSelect && !whole_soldier_select) draw_hints(kWidth / 2, kHintsY, {{kBitA, "OK"}});
    const Moving moving(kHintsWay, g_clock);
    if (menu == Screen::Title) draw_hints(kWidth / 2, kHintsY, {{kBitStart, "START"}});
    if (menu == Screen::Framed && state == kSceneMap) map_spots();
    if (menu == Screen::Framed && state == kSceneMap) draw_hints(kWidth / 2, kHintsY, {{kBitA, "OK"}, {kBitB, "BACK"}});
    if (map_screen && msa::feature_on("two_players")) {
        if (msa::second_in_game()) write_centered(g_tall, kWidth / 2, 8, "2P READY");
        else draw_second_prompt(8);
    }
}

// "MSAI", u32 sets. A set: 8 bytes of name, u16 width, u16 height, u32 pictures, then their u16 pixels, with 0x8000 where they draw.
bool load_art() {
    std::ifstream file(msa::next_to_exe("interface_art.bin"), std::ios::binary);
    char magic[4] = {};
    if (!file.read(magic, 4) || std::string(magic, 4) != "MSAI") return false;
    std::uint32_t sets = 0u;
    file.read(reinterpret_cast<char*>(&sets), 4);
    for (std::uint32_t i = 0u; i < sets && file; ++i) {
        char name[9] = {};
        std::uint16_t size[2] = {};
        std::uint32_t pictures = 0u;
        file.read(name, 8);
        file.read(reinterpret_cast<char*>(size), sizeof(size));
        file.read(reinterpret_cast<char*>(&pictures), 4);
        const std::string which(name);
        Font& font = which == "small" ? g_small : which == "big" ? g_big : which == "tall" ? g_tall : which == "icons" ? g_icons : which == "border" ? g_border : g_other_sets[which];
        font.width = size[0];
        font.height = size[1];
        font.pixels.resize(static_cast<std::size_t>(size[0]) * size[1] * pictures);
        file.read(reinterpret_cast<char*>(font.pixels.data()), static_cast<std::streamsize>(font.pixels.size() * 2u));
    }
    return file && !g_small.pixels.empty() && !g_tall.pixels.empty() && !g_big.pixels.empty() && !g_border.pixels.empty();
}

void load_large_backs() {
    std::ifstream file(msa::next_to_exe("menu_backs.bin"), std::ios::binary);
    char magic[4] = {};
    std::uint32_t count = 0u;
    if (!file.read(magic, 4) || std::string(magic, 4) != "MSBK" || !file.read(reinterpret_cast<char*>(&count), 4)) return;
    for (std::uint32_t i = 0u; i < count; ++i) {
        char name[9] = {};
        std::uint16_t size[2] = {};
        file.read(name, 8);
        file.read(reinterpret_cast<char*>(size), sizeof(size));
        std::vector<std::uint32_t> pixels(static_cast<std::size_t>(size[0]) * size[1]);
        if (!file || pixels.empty() || !file.read(reinterpret_cast<char*>(pixels.data()), static_cast<std::streamsize>(pixels.size() * 4u))) return;
        g_large_backs[name] = static_cast<int>(g_host_layer.pictures.size());
        g_host_layer.pictures.push_back({g_layer_pixels.emplace_back(std::move(pixels)).data(), size[0], size[1], 0u});
    }
}

template <std::size_t N>
Colors make_colors(const Recolor (&list)[N]) {
    Colors colors(32768u);
    for (std::uint32_t i = 0u; i < 32768u; ++i) colors[i] = static_cast<std::uint16_t>(kDraws | i);
    for (const Recolor& recolor : list) colors[rgb(recolor.from) & 0x7FFFu] = rgb(recolor.to);
    return colors;
}

void install() {
    g_art = load_art();
    std::fprintf(stderr, "[msa] interface: %s\n", g_art ? "with its letters" : "no letters: the game's own menus");
    if (!g_art || !msa::feature_on("view")) return;
    load_large_backs();
    g_yellow = make_colors(kToYellow);
    g_gray = make_colors(kToGray);
    g_green = make_colors(kToGreen);
    g_red = make_colors(kToRed);
    g_white_yellow = make_colors(kWhiteToYellow);
    if (g_other_sets.count("white") != 0u && !g_other_sets["white"].pixels.empty()) g_white = &g_other_sets["white"];
    read_rows();
    for (Row& row : g_rows) row.at_start = row.value;
    msa::replace("interface_read", kReadButtons, read_buttons);
    msa::replace("interface_pause_window", kPauseWindow, pause_window);
    msa::before(kPauseRuns, pause_runs);
    msa::before(kSendPalettes, palettes_sent);
    msa::before(kFileListStep, file_list);
    msa::before(kFileRows, file_rows);
    msa::before(kTitle & ~1u, [](std::uint32_t) { play_menu_song(); });
    msa::before(kCampSceneLeaves, camp_leaves);
    msa::before(kMapStep, [](std::uint32_t) { play_menu_song(); });
    msa::before(kCampList, camp_list);
    msa::before(kSoldierChoosing, soldier_choosing);
    msa::replace("interface_ending", kEndingStarts, ending_starts);
    msa::before(kFailedMenuStep, failed_menu);
    msa::before(kDifficultyWritten, difficulty_written);
    msa::before(kDifficultyAsked, difficulty_asked);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    g_host_layer.width = kWidth;
    g_host_layer.height = kHeight;
    g_host_layer.pieces.clear();
    g_canvas = g_picture;
    g_planes_used = 0u;
    g_shake_x = g_shake_y = 0.0;
    g_shown_soon = g_still = false;
    menus_frame();
    draw_notice();
    draw_saved();
    finish_moving();
}

void guarded_frame(const gbarecomp::ExtendedViewFrameInfo& info) {
    if (g_art && g_next_painter != nullptr) frame(info);
}

}  // namespace

// Over the pictures going back: thin lines as a tape's, which stay still, as nothing here may flash, and at the bottom how far back it is, out of all there is.
void msa::draw_rewind(double back, double all) {
    g_host_layer.pieces.clear();
    if (!g_art || !has_layer()) return;
    g_to_layer = true;
    for (int y = 0; y < kHeight; y += 2) layer_fill(0, y, kWidth, 1, 0x28000000u);
    constexpr double kBarLeft = 96.0, kBarWide = 160.0, kTop = kHeight - 18.0, kSize = 0.7;
    layer_fill(0, kTop - 3.0, kWidth, 21.0, 0xE0080810u);
    // Two arrows to the left.
    for (int arrow = 0; arrow < 2; ++arrow) {
        for (int column = 0; column < 7; ++column) layer_fill(12.0 + arrow * 8.0 + column, kTop + 7.0 - column * 0.8, 1.0, 1.0 + column * 1.6, 0xFFF8B800u);
    }
    write_from(*g_white, 32.0, kTop + 4.5, kSize, "REWIND", &g_yellow);
    layer_fill(kBarLeft - 1.0, kTop + 5.0, kBarWide + 2.0, 6.0, 0xFFB8C0C8u);
    layer_fill(kBarLeft, kTop + 6.0, kBarWide, 4.0, 0xFF181820u);
    const double left = all > 0.0 ? std::clamp(1.0 - back / all, 0.0, 1.0) : 0.0;
    layer_fill(kBarLeft, kTop + 6.0, kBarWide * left, 4.0, 0xFFF8B800u);
    char text[24];
    std::snprintf(text, sizeof(text), "-%.1f s", back);
    write_up_to(*g_white, kWidth - 10.0, kTop + 4.5, kSize, text);
    g_to_layer = false;
}

bool msa::options_take(bool pad, const std::string& name) {
    if (!g_options_open) return false;
    return g_listening >= 0 || same_name(pad ? host_menu_pad(2) : host_menu_key(2), name) || same_name(pad ? host_menu_pad(3) : host_menu_key(3), name);
}

// With the interface off its sheet was not read.
const std::uint16_t* msa::tall_letter(char letter) {
    static bool looked = false;
    if (!looked && g_tall.pixels.empty()) load_art();
    looked = true;
    return g_tall.pixels.empty() ? nullptr : g_tall.letter(static_cast<unsigned char>(letter));
}

bool msa::art_picture(const char* set, int index, ArtPicture* picture) {
    static bool looked = false;
    if (!looked && g_tall.pixels.empty()) load_art();
    looked = true;
    const Font* font = nullptr;
    const std::string name(set);
    if (name == "tall") font = &g_tall;
    else if (name == "small") font = &g_small;
    else if (name == "big") font = &g_big;
    else if (name == "border") font = &g_border;
    else if (g_other_sets.count(name) != 0u) font = &g_other_sets[name];
    if (font == nullptr || font->pixels.empty()) return false;
    const std::size_t size = static_cast<std::size_t>(font->width) * font->height;
    if (index < 0 || static_cast<std::size_t>(index) >= font->pixels.size() / size) return false;
    picture->pixels = font->pixels.data() + size * static_cast<std::size_t>(index);
    picture->width = font->width;
    picture->height = font->height;
    return true;
}

MSA_FEATURE(interface, "interface", nullptr, install, guarded_frame);
MSA_LIVE_FEATURE(menu_motion, "menu_motion", nullptr, nullptr, nullptr, nullptr);
