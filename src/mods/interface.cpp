// The game's menus in a new skin, at 320x224, with the Neo Geo's letters from the player's sheet (tools/sprite_art.py makes interface_art.bin from it), and the options menu,
// which has all that settings.ini has. The game's logic stays: its menus go on as always, with their cursors and their text, which are read from its memory, and a picture over
// the whole canvas takes the place of what it draws. The pause and the options are this file's own. While they are open the game gets no buttons, and it is told what was chosen as if
// its own button had been pressed. See CLAUDE.md, "The interface".
#include "mods.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "gba_bus.h"
#include "gba_io.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"

// From the host: see patches/0008-controls-at-run-time.patch.
extern "C" {
extern int g_host_pad_family, g_host_pad_touched_last, g_host_menu_controls;
const char* host_menu_key(int which);
const char* host_menu_pad(int which);
void host_set_menu_key(int which, const char* name);
void host_set_menu_pad(int which, const char* name);
const char* host_key_of(int bit);
const char* host_pad_of(int bit);
void host_set_key(int bit, const char* name);
void host_set_pad(int bit, const char* name);
const char* host_key_down();
const char* host_pad_down();
// From patches/0012-controls-for-each-player.patch: player 0 is the first one, 1 the second one.
const char* host_player_key_of(int player, int bit);
const char* host_player_pad_of(int player, int bit);
void host_player_set_key(int player, int bit, const char* name);
void host_player_set_pad(int player, int bit, const char* name);
const char* host_player_key_down(int player);
const char* host_player_pad_down(int player);
const char* host_player_pad_down_for_start(int player);
int host_device(int player);
void host_set_device(int player, int device);
int host_pad_count();
const char* host_pad_name(int index);
int host_player_pad(int player, int two);
int host_pad_family_at(int index);
}

namespace {

constexpr int kWidth = 320, kHeight = 224;
constexpr std::uint16_t kDraws = 0x8000u;

constexpr int kA = 0x01, kB = 0x02, kStart = 0x08, kRight = 0x10, kLeft = 0x20, kUp = 0x40, kDown = 0x80;
constexpr int kDirections = kRight | kLeft | kUp | kDown;
constexpr int kR = 0x100, kL = 0x200;
constexpr int kBitA = 0, kBitB = 1, kBitStart = 3, kBitRight = 4, kBitLeft = 5, kBitR = 8, kBitL = 9;  // Of the same buttons, in KEYINPUT.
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
// In the data of that actor.
constexpr std::uint32_t kFileCursor = 8u, kDifficultyCursor = 0x17u, kCampCursor = 0xCu, kFailedCursor = 0xEu;
constexpr int kFileOption = 3, kFileDelete = 4, kFileCopy = 5;
// What opens beside Base Camp's list, by the state of its actor. The cursor is in that actor's data.
constexpr std::uint32_t kCardList = 0x08025CADu, kCardOpen = 0x08025E25u, kPrisonerList = 0x08025F15u, kSavePrompt = 0x08026029u, kQuitPrompt = 0x080261E5u, kProceedPrompt = 0x08025BC1u;
constexpr std::uint32_t kListCursor = 2u, kPromptCursor = 8u;
constexpr int kListCursorMask = 0x0F;  // The higher bit is a card being open.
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

using Colors = std::vector<std::uint16_t>;
Colors g_yellow, g_gray;

struct Font {
    int width = 0, height = 0;
    std::vector<std::uint16_t> pixels;
    const std::uint16_t* letter(unsigned char code) const {
        if (code < 0x20u || code >= 0x80u) code = 0x20u;
        return pixels.data() + static_cast<std::size_t>(code - 0x20u) * width * height;
    }
};

Font g_small, g_tall, g_big, g_border, g_icons;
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

// ----- Drawing, on the canvas.

void clear_picture() {
    std::fill(&g_picture[0][0], &g_picture[0][0] + kWidth * kHeight, static_cast<std::uint16_t>(0u));
}

void fill(int x, int y, int width, int height, std::uint16_t color) {
    for (int row = std::max(y, 0); row < std::min(y + height, kHeight); ++row) {
        for (int column = std::max(x, 0); column < std::min(x + width, kWidth); ++column) g_picture[row][column] = color;
    }
}

// What takes the place of the game's art for now, darker down the screen. The player's own goes here later.
void plain_back() {
    for (int row = 0; row < kHeight; ++row) {
        const std::uint16_t color = static_cast<std::uint16_t>(kDraws | (3 - row * 3 / kHeight) | (5 - row * 4 / kHeight) << 5 | (10 - row * 7 / kHeight) << 10);
        fill(0, row, kWidth, 1, color);
    }
}

void draw_cell(const std::uint16_t* cell, int cell_width, int cell_height, int x, int y, const Colors* colors = nullptr) {
    for (int row = 0; row < cell_height; ++row) {
        const int to_y = y + row;
        if (to_y < 0 || to_y >= kHeight) continue;
        for (int column = 0; column < cell_width; ++column) {
            const int to_x = x + column;
            const std::uint16_t color = cell[row * cell_width + column];
            if ((color & kDraws) == 0u || to_x < 0 || to_x >= kWidth) continue;
            g_picture[to_y][to_x] = colors ? (*colors)[color & 0x7FFFu] : color;
        }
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

// Its pieces, as the sheet has them: top, bottom, left, right, and the corners.
void window(int x, int y, int width, int height) {
    fill(x + 4, y + 4, width - 8, height - 8, rgb(0x080818u));
    const auto piece = [](int index) { return g_border.pixels.data() + static_cast<std::size_t>(index) * g_border.width * g_border.height; };
    for (int at = 8; at < width - 8; at += 8) {
        const int shown = std::min(8, width - 8 - at);
        for (int row = 0; row < 8; ++row) {
            for (int column = 0; column < shown; ++column) {
                const std::uint16_t top = piece(0)[row * 8 + column], bottom = piece(1)[row * 8 + column];
                if (top & kDraws) g_picture[std::clamp(y + row, 0, kHeight - 1)][std::clamp(x + at + column, 0, kWidth - 1)] = top;
                if (bottom & kDraws) g_picture[std::clamp(y + height - 8 + row, 0, kHeight - 1)][std::clamp(x + at + column, 0, kWidth - 1)] = bottom;
            }
        }
    }
    for (int at = 8; at < height - 8; at += 8) {
        const int shown = std::min(8, height - 8 - at);
        for (int row = 0; row < shown; ++row) {
            for (int column = 0; column < 8; ++column) {
                const std::uint16_t left = piece(2)[row * 8 + column], right = piece(3)[row * 8 + column];
                if (left & kDraws) g_picture[std::clamp(y + at + row, 0, kHeight - 1)][std::clamp(x + column, 0, kWidth - 1)] = left;
                if (right & kDraws) g_picture[std::clamp(y + at + row, 0, kHeight - 1)][std::clamp(x + width - 8 + column, 0, kWidth - 1)] = right;
            }
        }
    }
    draw_cell(piece(4), 8, 8, x, y);
    draw_cell(piece(5), 8, 8, x + width - 8, y);
    draw_cell(piece(6), 8, 8, x, y + height - 8);
    draw_cell(piece(7), 8, 8, x + width - 8, y + height - 8);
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

// As 0x08002FD0 with nothing pressed.
bool read_buttons(std::uint32_t, ArmCpuState* cpu) {
    if (!g_capture) return false;
    msa::write32(kNewButtons, msa::read32(kNewButtons) & 0xFFFF0000u);
    msa::write32(kHeldButtons, msa::read32(kHeldButtons) & 0xFFFF0000u);
    msa::write32(kRepeatedButtons, msa::read32(kRepeatedButtons) & 0xFFFF0000u);
    msa::guest_return(cpu);
    return true;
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
        {"Backspace", "BKSP"}, {"CapsLock", "CAPS"}, {"PageUp", "PGUP"}, {"PageDown", "PGDN"}, {"Delete", "DEL"}, {"Insert", "INS"},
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
    draw_button(hint.bit, x, y);
    write(g_small, x + button_width(hint.bit) + kHintGap, y + 4, hint.word);
}

// In a row, around a middle.
void draw_hints(int middle, int y, std::initializer_list<Hint> hints) {
    int width = -kHintsApart;
    for (const Hint& hint : hints) width += hint_width(hint) + kHintsApart;
    int x = middle - width / 2;
    for (const Hint& hint : hints) {
        draw_hint(hint, x, y);
        x += hint_width(hint) + kHintsApart;
    }
}

// ----- Changing the controls: jump, fire and grenade, on whatever is touched next, the pad in use or the keyboard.

// In keybinds.ini: the GBA's buttons, by bit, and then the menus' own, which a row says as these numbers.
constexpr const char* kControlNames[] = {"a", "b", "select", "start", "right", "left", "up", "down", "r", "l", "menu_ok", "menu_back"};
constexpr int kMenuOk = 10, kMenuBack = 11, kControls = 12;
constexpr int kListenFrames = 300;
int g_listening = -1;  // The button a row is waiting for.
int g_listen_left = 0;
bool g_listen_armed = false;
std::string g_saved_keys[2][kControls], g_saved_pads[2][kControls];
int g_controls_player = 0;  // Whose controls the options show: 0 the first player, 1 the second.
// keybinds.ini [devices], for host_device: which pad each player plays with.
constexpr const char* kDeviceNames[] = {"AUTO", "KEYBOARD", "PAD 1", "PAD 2"};
constexpr const char* kDeviceWords[] = {"auto", "keyboard", "pad1", "pad2"};

// The menus' own are the first player's: the second one has none.
std::string key_of_control(int player, int control) {
    if (control >= kMenuOk) return player == 0 ? host_menu_key(control - kMenuOk) : "";
    return host_player_key_of(player, control);
}

std::string pad_of_control(int player, int control) {
    if (control >= kMenuOk) return player == 0 ? host_menu_pad(control - kMenuOk) : "";
    return host_player_pad_of(player, control);
}

void remember_controls() {
    for (int player = 0; player < 2; ++player) {
        for (int control = 0; control < kControls; ++control) {
            g_saved_keys[player][control] = key_of_control(player, control);
            g_saved_pads[player][control] = pad_of_control(player, control);
        }
    }
}

// Only the lines that changed: a swap may take another button with it.
void save_controls() {
    for (int player = 0; player < 2; ++player) {
        for (int control = 0; control < kControls; ++control) {
            if (player == 1 && control >= kMenuOk) continue;
            const std::string key = key_of_control(player, control), pad = pad_of_control(player, control);
            if (key != g_saved_keys[player][control]) msa::save_keybind(player == 0 ? "player1" : "player2", kControlNames[control], key);
            if (pad != g_saved_pads[player][control]) msa::save_keybind(player == 0 ? "gamepad" : "gamepad2", kControlNames[control], pad);
            g_saved_keys[player][control] = key;
            g_saved_pads[player][control] = pad;
        }
    }
}

// As keybinds.ini comes, for the player shown.
void default_controls() {
    static const struct { int bit; const char* key; const char* key2; const char* pad; } kDefaults[] = {
        {kBitA, "K", ".", "a"}, {kBitB, "J", ",", "x"}, {kBitR, "L", "/", "b"}, {kBitL, "U", ";", "lb"}, {kBitStart, "Return", "Right Ctrl", "start"}};
    for (const auto& control : kDefaults) {
        host_player_set_key(g_controls_player, control.bit, g_controls_player == 0 ? control.key : control.key2);
        host_player_set_pad(g_controls_player, control.bit, control.pad);
    }
    if (g_controls_player == 0) {
        host_set_menu_key(0, "K");
        host_set_menu_key(1, "J");
        host_set_menu_pad(0, "a");
        host_set_menu_pad(1, "b");
    }
    save_controls();
}

void listen_step() {
    const char* key = host_player_key_down(g_controls_player);
    const char* pad = g_listening == kBitStart ? host_player_pad_down_for_start(g_controls_player) : host_player_pad_down(g_controls_player);
    bool done = --g_listen_left <= 0;
    if (!g_listen_armed) {
        // What opened it has to be let go first.
        g_listen_armed = !key && !pad;
    } else if (pad) {
        if (g_listening >= kMenuOk) host_set_menu_pad(g_listening - kMenuOk, pad);
        else host_player_set_pad(g_controls_player, g_listening, pad);
        done = true;
    } else if (key) {
        if (g_listening >= kMenuOk) host_set_menu_key(g_listening - kMenuOk, key);
        else host_player_set_key(g_controls_player, g_listening, key);
        done = true;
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

void draw_controls_of(int control, int y) {
    const std::string label = key_label(key_of_control(g_controls_player, control));
    const int x = 248 - key_width(label);
    draw_key(label, x, y);
    // The first player's pad is the one in use, as the menus go by it. The second one's is the pad it plays with.
    const Family family = g_controls_player == 0 ? family_of_the_pad() : family_of_pad(pad_of_player(1));
    if (family != Family::Keyboard) draw_pad_icon(first_word(pad_of_control(g_controls_player, control)), family, x - kIconSize - kHintGap, y);
}

// What a player plays with, as the device row says it: its keys, and the name of its pad if it has one.
std::string plays_with(int player) {
    const int pad = pad_of_player(player);
    std::string name = pad >= 0 ? host_pad_name(pad) : "";
    for (char& c : name) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return pad >= 0 ? "KEYS AND PAD " + std::to_string(pad + 1) + " " + name : "KEYS ONLY";
}

// ----- The options menu.

enum class Kind { Section, OnOff, Number, Choice, Control, Action, Player, Device };
enum class When { Now, NextMission, Restart };

constexpr const char* kWindowModes[] = {"WINDOW", "BORDER", "FULL"};
constexpr const char* kSecondSoldiers[] = {"WALTER", "TYRA"};
constexpr const char* kIconChoices[] = {"AUTO", "XBOX", "PLAYSTATION", "SWITCH", "KEYBOARD"};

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
    {"Jump", "a", Kind::Control, When::Now, kBitA, 0, 0, "Only in play: the menus keep their OK and BACK. If the new button is in use, the two swap."},
    {"Fire", "b", Kind::Control, When::Now, kBitB, 0, 0, "Only in play: the menus keep their OK and BACK. If the new button is in use, the two swap."},
    {"Grenade", "r", Kind::Control, When::Now, kBitR, 0, 0, "Only in play: the menus keep their OK and BACK. If the new button is in use, the two swap."},
    {"Self-destruct", "l", Kind::Control, When::Now, kBitL, 0, 0, "Out of the vehicle, which goes on and blows up. If the new button is in use, the two swap."},
    {"Start", "start", Kind::Control, When::Now, kBitStart, 0, 0, "To pause, to join and to continue. On a pad it can also be its START or BACK. If the new button is in use, the two swap."},
    {"Menu OK", "menu_ok", Kind::Control, When::Now, kMenuOk, 0, 0, "To choose in all the menus. If the other menu button has the new one, the two swap."},
    {"Menu BACK", "menu_back", Kind::Control, When::Now, kMenuBack, 0, 0, "To go back in all the menus. If the other menu button has the new one, the two swap."},
    {"Auto fire", "game.auto_fire", Kind::OnOff, When::Now, 0, 1, 0, "Hold the fire button to keep firing."},
    {"Button icons", "game.button_icons", Kind::Choice, When::Now, 0, 4, 0, "Which buttons the menus show. AUTO goes by what was touched last.", kIconChoices},
    {"Default controls", "", Kind::Action, When::Now, 0, 0, 0, "Jump, fire, grenade and the menu buttons of the player shown as they came, on the pad and the keyboard."},
    {"GAMEPLAY", nullptr, Kind::Section, When::Now, 0, 0, 0, ""},
    {"Arcade rules", "features.arcade_life", Kind::OnOff, When::Now, 0, 1, 1, "One hit kills, lives, continues and the signs on vehicles. Off, the game's life bar."},
    {"Lives", "arcade.lives", Kind::Number, When::NextMission, 1, 9, 3, "How many lives a mission starts with."},
    {"Continues", "arcade.continues", Kind::Number, When::NextMission, -1, 9, 3, "How many continues a mission has. INF is as many as you want."},
    {"Tank on the steps", "features.tank_steps", Kind::OnOff, When::Now, 0, 1, 1, "The tank climbs the steps of Mission 3 part 0 with one jump."},
    {"Game fixes", "features.game_fixes", Kind::OnOff, When::Now, 0, 1, 1, "No stop at the stairs of Mission 5 part 10, and the holes of the Dungeon fall out of view."},
    {"Two players (test)", "features.two_players", Kind::OnOff, When::Now, 0, 1, 0, "A second soldier joins with Start on another control. With one pad, player one has the keys."},
    {"Second soldier", "two_players.soldier", Kind::Choice, When::NextMission, 0, 1, 1, "Who the second player is, from the next time they join.", kSecondSoldiers},
    {"Bubble", "features.bubble", Kind::OnOff, When::Now, 0, 1, 1, "Whoever the camera leaves out shows in a little bubble, with the ground they are on."},
    {"Comes down after", "two_players.come_down", Kind::Number, When::Now, 0, 30, 8, "Seconds until who the camera left out drops to the other player. 0 is only by Start."},
    {"Test menu on Select", "features.cheats", Kind::OnOff, When::Now, 0, 1, 1, "Invincible, weapons, hit boxes and going to any part."},
    {"VIDEO", nullptr, Kind::Section, When::Now, 0, 0, 0, ""},
    {"Arcade camera", "features.view", Kind::OnOff, When::Restart, 0, 1, 1, "320x224. Off, 240x160 and no menus: settings.ini turns it on."},
    {"Art painted on levels", "features.scenery", Kind::OnOff, When::Now, 0, 1, 1, "What art/scenery changes in the levels."},
    {"New colors", "features.palettes", Kind::OnOff, When::Restart, 0, 1, 1, "The colors of palettes.txt."},
    {"Tank and mine colors", "features.own_palettes", Kind::OnOff, When::Restart, 0, 1, 1, "Palettes of their own, so palettes.txt can change them alone."},
    {"Arcade explosions", "features.sprite_art", Kind::OnOff, When::Now, 0, 1, 1, "Explosions from the pictures in art/sprites."},
    {"HUD down", "hud.down", Kind::Number, When::Now, 0, 40, 7, "How far the HUD is from the top of the screen."},
    {"HUD panel down", "hud.panel_down", Kind::Number, When::Now, 0, 20, 4, "How much lower the panel goes than the soldier's picture."},
    {"HUD left", "hud.left", Kind::Number, When::Now, 0, 40, 7, "How far the HUD is from the left of the screen."},
    {"AUDIO", nullptr, Kind::Section, When::Now, 0, 0, 0, ""},
    {"Cleaner sound", "features.better_sound", Kind::OnOff, When::Now, 0, 1, 1, "The same music without the GBA's 8 bits."},
    {"More sounds at once", "features.more_sounds", Kind::OnOff, When::Now, 0, 1, 1, "Sound effects no longer cut each other. Off, the game has 4 at a time."},
    {"SYSTEM", nullptr, Kind::Section, When::Now, 0, 0, 0, ""},
    {"Faster CPU", "features.overclock", Kind::OnOff, When::Now, 0, 1, 1, "No slowdowns in busy scenes. The game's speed stays the same."},
    {"Less input lag", "features.low_lag", Kind::OnOff, When::Now, 0, 1, 1, "Less time from a button to the picture. Works best with the faster CPU."},
    {"Window mode", "window.fullscreen", Kind::Choice, When::Restart, 0, 2, 0, "Window, borderless or exclusive full screen. Alt+Return also changes it.", kWindowModes},
    {"Window size", "window.scale", Kind::Number, When::Restart, 1, 8, 3, "How many times the game's size, in a window."},
};
constexpr int kRowCount = static_cast<int>(std::size(g_rows));
constexpr int kRowsShown = 8, kRowHeight = 16, kFirstRowY = 42, kTabsY = 28, kTabsApart = 8, kHelpY = 172, kOptionHintsY = 198;

bool g_options_open = false;
int g_section = 0, g_option = 1;  // Rows of g_rows: the section whose tab is open, and the row chosen in it.

// Where a tab's rows end: at the next section.
int section_end(int section) {
    int end = section + 1;
    while (end < kRowCount && g_rows[end].kind != Kind::Section) ++end;
    return end;
}

void open_section(int section) {
    g_section = section;
    g_option = section + 1;
}

const char* feature_of(const Row& row) {
    const std::string key(row.key ? row.key : "");
    return key.rfind("features.", 0) == 0 ? row.key + 9 : nullptr;
}

void read_rows() {
    for (Row& row : g_rows) {
        if (!row.key || row.kind == Kind::Control || row.kind == Kind::Action) continue;
        const std::string text = msa::setting(row.key);
        row.value = text.empty() ? row.otherwise : std::atoi(text.c_str());
        row.value = std::clamp(row.value, row.low, row.high);
    }
}

void change_row(Row& row, int by) {
    const int range = row.high - row.low + 1;
    row.value = row.low + (((row.value - row.low + by) % range) + range) % range;
    msa::save_setting(row.key, std::to_string(row.value));
    if (const char* feature = feature_of(row)) {
        if (row.when == When::Now) msa::set_feature(feature, row.value != 0);
    }
}

std::string value_text(const Row& row) {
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

void open_options() {
    read_rows();
    remember_controls();
    g_listening = -1;
    g_options_open = true;
    g_capture = true;
}

void close_options() {
    g_options_open = false;
    g_until_released = true;
}

void options_step() {
    if (g_listening >= 0) {
        listen_step();
        return;
    }
    if (g_pressed & kR) {
        const int next = section_end(g_section);
        open_section(next < kRowCount ? next : 0);
    } else if (g_pressed & kL) {
        int previous = g_section == 0 ? kRowCount - 1 : g_section - 1;
        while (g_rows[previous].kind != Kind::Section) --previous;
        open_section(previous);
    }
    const int first = g_section + 1, count = section_end(g_section) - first;
    if (g_repeated & kDown) g_option = first + (g_option - first + 1) % count;
    if (g_repeated & kUp) g_option = first + (g_option - first + count - 1) % count;
    Row& row = g_rows[g_option];
    const int side = (g_repeated & kRight) ? 1 : (g_repeated & kLeft) ? -1 : (g_pressed & kA) ? 1 : 0;
    if (row.kind == Kind::Player) {
        if (side != 0) g_controls_player = 1 - g_controls_player;
    } else if (row.kind == Kind::Device) {
        if (side != 0) {
            const int device = (host_device(g_controls_player) + side + 4) % 4;
            host_set_device(g_controls_player, device);
            msa::save_keybind("devices", g_controls_player == 0 ? "player1" : "player2", kDeviceWords[device]);
        }
    } else if (row.kind == Kind::Control) {
        // The second player has no menu buttons of its own.
        if ((g_pressed & kA) && !(g_controls_player == 1 && row.low >= kMenuOk)) {
            g_listening = row.low;
            g_listen_left = kListenFrames;
            g_listen_armed = false;
        }
    } else if (row.kind == Kind::Action) {
        if (g_pressed & kA) {
            default_controls();
            g_wait_release = true;
        }
    } else if (g_repeated & kRight) change_row(row, 1);
    else if (g_repeated & kLeft) change_row(row, -1);
    else if ((g_pressed & kA) && row.kind != Kind::Number) change_row(row, 1);
    if (g_pressed & (kB | kStart)) close_options();
}

void draw_options(bool over_the_game) {
    if (!over_the_game) plain_back();
    window(2, 2, kWidth - 4, kHeight - 4);
    write_centered(g_big, kWidth / 2, 9, "OPTIONS");
    // The tabs, with what changes them at the sides of the title.
    draw_button(kBitL, 14, 8);
    draw_button(kBitR, 306 - button_width(kBitR), 8);
    int tabs_width = -kTabsApart;
    for (const Row& row : g_rows) {
        if (row.kind == Kind::Section) tabs_width += static_cast<int>(std::string(row.label).size()) * g_small.width + kTabsApart;
    }
    int tab_x = (kWidth - tabs_width) / 2;
    for (int index = 0; index < kRowCount; ++index) {
        if (g_rows[index].kind != Kind::Section) continue;
        const int width = static_cast<int>(std::string(g_rows[index].label).size()) * g_small.width;
        write(g_small, tab_x, kTabsY, g_rows[index].label, index == g_section ? &g_yellow : &g_gray);
        if (index == g_section) fill(tab_x, kTabsY + 9, width, 1, rgb(0xF8B800u));
        tab_x += width + kTabsApart;
    }
    if (g_listening < 0) {
        // A number only goes with the sides, which on a pad are one icon.
        const bool number = g_rows[g_option].kind == Kind::Number, both_sides = number && family_shown() == Family::Keyboard;
        const Hint set = {number ? (both_sides ? kBitRight : kBitLeft) : kBitA, "SET"}, back = {kBitB, "BACK"};
        const int sides = both_sides ? button_width(kBitLeft) + kHintGap : 0;
        int x = (kWidth - sides - hint_width(set) - kHintsApart - hint_width(back)) / 2;
        if (both_sides) draw_button(kBitLeft, x, kOptionHintsY);
        x += sides;
        draw_hint(set, x, kOptionHintsY);
        draw_hint(back, x + hint_width(set) + kHintsApart, kOptionHintsY);
    }
    bool waiting = false;
    for (const Row& row : g_rows) {
        if (row.key && row.when == When::Restart && row.value != row.at_start) waiting = true;
    }
    const int rows_end = section_end(g_section);
    // More rows than fit scroll with the one chosen.
    const int scroll = std::max(0, g_option - (g_section + 1) - (kRowsShown - 1));
    if (scroll > 0) write(g_small, 300, kFirstRowY - 6, "^", &g_gray);
    if (g_section + 1 + scroll + kRowsShown < rows_end) write(g_small, 300, kFirstRowY + kRowsShown * kRowHeight - 10, "v", &g_gray);
    for (int i = 0; i < kRowsShown && g_section + 1 + scroll + i < rows_end; ++i) {
        const int index = g_section + 1 + scroll + i;
        const Row& row = g_rows[index];
        const int y = kFirstRowY + i * kRowHeight;
        const bool chosen = index == g_option;
        const Colors* colors = chosen ? &g_yellow : nullptr;
        if (chosen) write(g_tall, 14, y, ">", &g_yellow);
        write(g_tall, 24, y, row.label, colors);
        if (row.kind == Kind::Action) continue;
        if (row.kind == Kind::Player || row.kind == Kind::Device) {
            const std::string value = row.kind == Kind::Player ? (g_controls_player == 0 ? "PLAYER 1" : "PLAYER 2") : kDeviceNames[host_device(g_controls_player)];
            write(g_tall, 248 - static_cast<int>(value.size()) * 8, y, value, colors);
            write(g_small, 252, y + 4, "NOW", &g_gray);
            continue;
        }
        if (row.kind == Kind::Control && g_controls_player == 1 && row.low >= kMenuOk) {
            write(g_tall, 248 - 8 * 8, y, "PLAYER 1", &g_gray);
            continue;
        }
        if (row.kind == Kind::Control) {
            if (g_listening != row.low) draw_controls_of(row.low, y);
            else if (g_listen_left / 8 % 2 == 0) write(g_tall, 248 - 5 * 8, y, "PRESS", &g_yellow);
        } else {
            const std::string value = value_text(row);
            write(g_tall, 248 - static_cast<int>(value.size()) * 8, y, value, row.kind == Kind::OnOff && row.value == 0 && !chosen ? &g_gray : colors);
        }
        const char* tag = row.when == When::Now ? "NOW" : row.when == When::NextMission ? "NEXT" : "RESTART";
        const bool pending = row.when == When::Restart && row.value != row.at_start;
        write(g_small, 252, y + 4, tag, pending ? &g_yellow : &g_gray);
    }
    const Row& row = g_rows[g_option];
    const char* applies = row.when == When::Now ? "Changes now." : row.when == When::NextMission ? "Changes from the next mission." : "Changes when the game starts again.";
    const std::string asked = "Press the new button or key for " + std::string(row.label) + ". This ends in " + std::to_string((g_listen_left + 59) / 60) + ".";
    std::string help = std::string(row.help) + " " + applies;
    // Who plays with what, as it is now, with the pads connected: the two lines of the device row.
    if (row.kind == Kind::Device) help = "P1: " + plays_with(0) + ". P2: " + plays_with(1) + ". " + std::to_string(host_pad_count()) + " pads connected.";
    const std::vector<std::string> lines = wrapped(g_listening >= 0 ? asked : help, 36);
    for (std::size_t i = 0; i < lines.size() && i < (waiting ? 2u : 3u); ++i) write(g_small, 14, kHelpY + static_cast<int>(i) * 9, lines[i], &g_gray);
    if (waiting) write(g_small, 14, kHelpY + 18, "Restart the game to apply the changes.", &g_yellow);
}

// ----- The pause, over the game's own, which goes on holding the logic back and the picture dim.

constexpr const char* kPauseItems[] = {"Continue", "Options", "Back to camp"};
bool g_pause_open = false;
int g_pause_item = 0;
int g_pause_order = -1;  // What the game has to do next, as its own cursor: 0 go on, 1 back to camp.

void pause_step() {
    if (g_repeated & kDown) g_pause_item = (g_pause_item + 1) % 3;
    if (g_repeated & kUp) g_pause_item = (g_pause_item + 2) % 3;
    if (g_pressed & (kB | kStart)) {
        g_pause_order = 0;
    } else if (g_pressed & kA) {
        if (g_pause_item == 0) g_pause_order = 0;
        else if (g_pause_item == 2) g_pause_order = 1;
        else open_options();
    }
    // Still held when the game goes on, it would take it as new: the player jumped on leaving the pause with A.
    if (g_pause_order >= 0) g_until_released = true;
}

void draw_pause() {
    constexpr int width = 176, height = 124;
    const int x = (kWidth - width) / 2, y = (kHeight - height) / 2;
    window(x, y, width, height);
    write_centered(g_big, kWidth / 2, y + 10, "PAUSE");
    for (int i = 0; i < 3; ++i) {
        const bool chosen = i == g_pause_item;
        const std::string item = kPauseItems[i];
        write_centered(g_tall, kWidth / 2, y + 34 + i * 20, item, chosen ? &g_yellow : nullptr);
        if (chosen) write(g_tall, kWidth / 2 - static_cast<int>(item.size()) * 4 - 12, y + 34 + i * 20, ">", &g_yellow);
    }
    draw_hints(kWidth / 2, y + 96, {{kBitA, "OK"}, {kBitB, "BACK"}});
}

// The game takes it as its own button on its next step.
void pause_runs(std::uint32_t) {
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

constexpr int kHintsY = 206;  // On the screens with nothing else there.

// ----- File Select.

// With OPTIONS chosen, LEFT and RIGHT would change auto fire unseen, with its sound, and that belongs to the options menu now.
void file_rows(std::uint32_t) {
    if (msa::read8(msa::read32(g_cpu.R[0] + kActorData) + kFileCursor) != kFileOption) return;
    msa::write32(kNewButtons, msa::read32(kNewButtons) & ~static_cast<std::uint32_t>(kLeft | kRight));
}

constexpr const char* kFileLabels[] = {"001", "002", "003", "OPTION"};

void draw_file_select(std::uint32_t state, std::uint32_t data) {
    plain_back();
    Layer text, prompts;
    read_layer(1, &text);
    read_layer(0, &prompts);
    const int cursor = msa::read8(data + kFileCursor);
    write_centered(g_big, kWidth / 2, 8, "FILE SELECT");
    // The rows of the labels on the game's layer, and what is under the chosen one.
    int label_rows[4] = {-1, -1, -1, -1};
    for (int row = 0; row < kLayerRows; ++row) {
        const std::string line = trimmed(text.rows[row]);
        for (int i = 0; i < 4; ++i) {
            if (line == kFileLabels[i]) label_rows[i] = row;
        }
    }
    for (int i = 0; i < 4; ++i) {
        const bool chosen = i == cursor;
        const std::string label = i == 3 ? "OPTIONS" : "FILE " + std::to_string(i + 1);
        const int y = 30 + i * 18;
        write(g_tall, 64, y, label, chosen ? &g_yellow : nullptr);
        if (chosen) write(g_tall, 52, y, ">", &g_yellow);
    }
    std::vector<std::string> lines;
    // OPTIONS has nothing under it: its A goes straight to the options menu.
    if (cursor >= 0 && cursor < kFileOption && label_rows[cursor] >= 0) {
        for (int row = label_rows[cursor] + 1; row < kLayerRows; ++row) {
            bool is_label = false;
            for (const int other : label_rows) is_label = is_label || other == row;
            if (is_label) break;
            if (!trimmed(text.rows[row]).empty()) lines.push_back(text.rows[row]);
        }
    }
    std::string word;
    if (state == kDifficulty) word = msa::read8(data + kDifficultyCursor) == 0u ? "NORMAL" : "HARD";
    if (!lines.empty()) {
        window(32, 104, 256, 64);
        write_block(g_tall, kWidth / 2, 104 + (64 - static_cast<int>(lines.size()) * 16) / 2, lines, 16, word);
    }
    // What the game asks on its other layer, or else its two buttons.
    std::vector<std::string> asked;
    bool buttons = false;
    // The game names its buttons in only one question, at 0x080849A2. They go as what they are on this pad.
    std::string on_a, on_b;
    const auto upper = [](std::string text) {
        for (char& c : text) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return text;
    };
    for (int row = 0; row < kLayerRows; ++row) {
        const std::string line = trimmed(prompts.rows[row]);
        if (line.empty()) continue;
        if (line.find("DELETE") != std::string::npos) buttons = true;
        else if (line.rfind("A Button : ", 0) == 0) on_a = upper(line.substr(11));
        else if (line.rfind("B Button : ", 0) == 0) on_b = upper(line.substr(11));
        else asked.push_back(prompts.rows[row]);
    }
    if (buttons) {
        write(g_tall, 88, 186, "DELETE", cursor == kFileDelete ? &g_yellow : nullptr);
        write(g_tall, 192, 186, "COPY", cursor == kFileCopy ? &g_yellow : nullptr);
        if (cursor == kFileDelete) write(g_tall, 76, 186, ">", &g_yellow);
        if (cursor == kFileCopy) write(g_tall, 180, 186, ">", &g_yellow);
    } else {
        write_block(g_tall, kWidth / 2, 172, asked, 16);
    }
    // In the list of files and in Difficulty, B does nothing.
    if (!on_a.empty()) draw_hints(kWidth / 2, kHintsY, {{kBitA, on_a.c_str()}, {kBitB, on_b.c_str()}});
    else if (state == kFileList || state == kDifficulty) draw_hints(kWidth / 2, kHintsY, {{kBitA, "OK"}});
    else draw_hints(kWidth / 2, kHintsY, {{kBitA, "OK"}, {kBitB, "BACK"}});
}

// ----- Base Camp.

constexpr const char* kCampItems[] = {"MISSION", "CARD", "PRISONER", "SAVE", "QUIT"};

// The actor of what is open beside the list, if something is.
std::uint32_t camp_panel(std::uint32_t* state) {
    for (std::uint32_t i = 0u; i < kPoolSize; ++i) {
        const std::uint32_t actor = kPool + i * kActorSize;
        const std::uint32_t now = msa::read32(actor + kActorState);
        if (now == kCardList || now == kCardOpen || now == kPrisonerList || now == kSavePrompt || now == kQuitPrompt || now == kProceedPrompt) {
            *state = now;
            return msa::read32(actor + kActorData);
        }
    }
    *state = 0u;
    return 0u;
}

void draw_list(const Layer& text, bool cards, int cursor, int x, int y, int width, int height) {
    write(g_tall, x + width - 72, y + 8, trimmed(text.rows[1]));
    if (!cards) write(g_tall, x + 16, y + 8, trimmed(text.rows[2]));
    for (int i = 0; i < 5; ++i) {
        const int row = kListRows[i];
        const int line_y = y + 30 + i * 24;
        const bool chosen = cards && i == cursor;
        const std::string number = trimmed(text.rows[row]), name = trimmed(text.rows[row + 1]);
        write(g_tall, x + 26, line_y, number, chosen ? &g_yellow : nullptr);
        write(g_tall, x + 60, line_y, name, chosen ? &g_yellow : nullptr);
        if (chosen) write(g_tall, x + 14, line_y, ">", &g_yellow);
    }
    write(g_small, x + 16, y + height - 18, "< BACK", &g_gray);
    write(g_small, x + width - 64, y + height - 18, "NEXT >", &g_gray);
}

// A card has its own screen, with its picture, its arrows and its ON and OFF, which are the game's and stay where they are, in a hole in the window, with its name above and what it does below.
void draw_card(const Layer& text, int x, int y, int width, int height) {
    constexpr int kHoleX = 150, kHoleY = 57, kHoleWidth = 124, kHoleHeight = 80;
    write_centered(g_tall, x + width / 2, y + 4, trimmed(text.rows[1]) + " " + trimmed(text.rows[2]));
    fill(kHoleX, kHoleY, kHoleWidth, kHoleHeight, 0u);
    std::vector<std::string> lines;
    for (int row = 3; row < kLayerRows; ++row) {
        if (!trimmed(text.rows[row]).empty()) lines.push_back(text.rows[row]);
    }
    write_block(g_tall, x + width / 2, y + height - 64, lines, 16);
}

void draw_base_camp(std::uint32_t menu_data) {
    plain_back();
    write(g_big, 16, 8, "BASE CAMP");
    const int cursor = msa::read8(menu_data + kCampCursor);
    for (int i = 0; i < 5; ++i) {
        const int y = 44 + i * 26;
        const bool chosen = i == cursor;
        write(g_tall, 28, y, kCampItems[i], chosen ? &g_yellow : nullptr);
        if (chosen) write(g_tall, 16, y, ">", &g_yellow);
    }
    std::uint32_t state = 0u;
    const std::uint32_t data = camp_panel(&state);
    Layer text;
    read_layer(1, &text);
    std::vector<std::string> lines;
    for (const std::string& row : text.rows) {
        if (!trimmed(row).empty()) lines.push_back(row);
    }
    draw_hint({kBitA, "OK"}, 16, 182);
    if (data != 0u || !lines.empty()) draw_hint({kBitB, "BACK"}, 16, 200);
    // Also what is not known by its state, as "Game data saved", which has only text.
    if (data == 0u && lines.empty()) return;
    constexpr int x = 112, y = 32, width = 200, height = 184;
    window(x, y, width, height);
    if (state == kCardList || state == kPrisonerList) {
        draw_list(text, state == kCardList, msa::read8(data + kListCursor) & kListCursorMask, x, y, width, height);
        return;
    }
    if (state == kCardOpen) {
        draw_card(text, x, y, width, height);
        return;
    }
    write_block(g_tall, x + width / 2, y + 36, lines, 18);
    if (state == kSavePrompt || state == kQuitPrompt || state == kProceedPrompt) {
        const bool yes = msa::read8(data + kPromptCursor) != 0u;
        write(g_big, x + 36, y + height - 40, "YES", yes ? &g_yellow : &g_gray);
        write(g_big, x + width - 68, y + height - 40, "NO", yes ? &g_gray : &g_yellow);
    }
}

// ----- Mission Failed: its big letters and its picture stay, and its two choices go in a window over its own.

void draw_mission_failed(std::uint32_t data) {
    constexpr int kFailedWidth = 160, kFailedHeight = 56;
    const int x = (kWidth - kFailedWidth) / 2, y = 118;
    window(x, y, kFailedWidth, kFailedHeight);
    const int cursor = msa::read16(data + kFailedCursor);
    const char* const items[] = {"Continue", "Back to camp"};
    for (int i = 0; i < 2; ++i) {
        const bool chosen = i == cursor;
        const std::string item = items[i];
        write_centered(g_tall, kWidth / 2, y + 10 + i * 18, item, chosen ? &g_yellow : nullptr);
        if (chosen) write(g_tall, kWidth / 2 - static_cast<int>(item.size()) * 4 - 12, y + 10 + i * 18, ">", &g_yellow);
    }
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

enum class Screen { None, Title, FileSelect, SoldierSelect, BaseCamp, MissionFailed };

// The menu on screen, by the actor that runs it.
Screen find_menu(std::uint32_t* state, std::uint32_t* data) {
    for (std::uint32_t i = 0u; i < kPoolSize; ++i) {
        const std::uint32_t actor = kPool + i * kActorSize;
        const std::uint32_t now = msa::read32(actor + kActorState);
        Screen screen = Screen::None;
        if (now >= kFileSelectFirst && now < kFileSelectEnd) screen = Screen::FileSelect;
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
    return Screen::None;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    const std::uint32_t auto_fire = msa::setting("game.auto_fire") == "1" ? 1u : 0u;
    if (msa::read8(kAutoFire) != auto_fire) write_byte(kAutoFire, auto_fire);
    read_host_buttons();
    const bool in_level = msa::read32(kManagerState) != kFreeActor;
    std::uint32_t state = 0u, data = 0u;
    const Screen menu = in_level ? Screen::None : find_menu(&state, &data);
    const bool paused = in_level && msa::read8(kPaused) != 0u;
    if (paused && !g_pause_open) {
        g_pause_open = true;
        g_pause_item = 0;
        g_pause_order = -1;
        // The game sees a button before this does: this one has just opened it.
        g_pressed = g_repeated = 0;
    }
    if (!paused) g_pause_open = false;
    // In the menus OK and BACK are their own, and in play the game's. What is held means another thing from now on, so it does not count until it is let go.
    const int in_menus = !in_level || paused ? 1 : 0;
    if (in_menus != g_host_menu_controls) {
        g_host_menu_controls = in_menus;
        g_until_released = g_wait_release = true;
    }
    if (g_options_open && !paused && menu != Screen::FileSelect) g_options_open = false;

    if (g_options_open) {
        options_step();
    } else if (g_pause_open && g_pause_order < 0) {
        pause_step();
    } else if (menu == Screen::FileSelect && state == kFileList && (g_pressed & kA) && msa::read8(data + kFileCursor) == kFileOption) {
        open_section(0);
        open_options();
    }

    g_capture = g_options_open || g_pause_open || g_until_released;
    const bool continuing = msa::continue_on_screen();
    g_showing = g_options_open || g_pause_open || menu != Screen::None || continuing;
    g_use_fade = !g_pause_open && !g_options_open && !continuing;
    // These have art of their own all over, and the rest of the canvas stays as it is around it.
    msa::set_canvas_open(menu == Screen::Title || menu == Screen::FileSelect || menu == Screen::SoldierSelect || menu == Screen::BaseCamp);
    if (!g_showing) return;
    // Soldier Select's art is at the back, with its faces and frames over it. The title's logo is part of its art.
    g_key = g_options_open ? 0 : menu == Screen::SoldierSelect ? kKeyOverTheBack : menu == Screen::Title ? kKeyBehindAll : 0;
    clear_picture();
    if (g_options_open) draw_options(paused);
    else if (g_pause_open) draw_pause();
    else if (menu == Screen::FileSelect) draw_file_select(state, data);
    else if (menu == Screen::BaseCamp) draw_base_camp(data);
    else if (menu == Screen::MissionFailed) draw_mission_failed(data);
    else if (menu != Screen::None) plain_back();
    // Beside the arcade's PUSH START, which goes from 120 to 198 and from row 150 to 163.
    if (continuing && !g_options_open && !g_pause_open) draw_button(kBitStart, 202, 149);
    if (!g_options_open && !g_pause_open && menu == Screen::SoldierSelect) draw_hints(kWidth / 2, kHintsY, {{kBitA, "OK"}});
    if (!g_options_open && !g_pause_open && menu == Screen::Title) draw_hints(kWidth / 2, kHintsY, {{kBitStart, "START"}});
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
    g_yellow = make_colors(kToYellow);
    g_gray = make_colors(kToGray);
    read_rows();
    for (Row& row : g_rows) row.at_start = row.value;
    msa::replace("interface_read", kReadButtons, read_buttons);
    msa::replace("interface_pause_window", kPauseWindow, pause_window);
    msa::before(kPauseRuns, pause_runs);
    msa::before(kSendPalettes, palettes_sent);
    msa::before(kFileRows, file_rows);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

void guarded_frame(const gbarecomp::ExtendedViewFrameInfo& info) {
    if (g_art && g_next_painter != nullptr) frame(info);
}

}  // namespace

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
