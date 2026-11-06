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

constexpr std::uint32_t kPlayer = 0x020048A0u, kState = 8u, kType = 4u, kData = 0xCCu, kDead = 0xBCu, kIsDead = 0x80u, kIsSafe = 0x40u, kLife = 0xA8u;
constexpr std::uint32_t kFirstRides = 0x03004730u;
constexpr std::uint32_t kLevelManager = 0x02000100u, kFreeState = 0x080040A9u, kManagerTimer = 4u;
constexpr std::uint32_t kEndLettersStep = 0x08009500u;  // The level manager's state 0x08009501: MISSION COMPLETE for 160 steps, then the fade out.
constexpr std::uint32_t kMakeHit = 0x0805D948u, kDamage = 0x0805DB08u, kPrisonerSaved = 0x08007BFCu, kNewMission = 0x080125B8u, kMakeActor = 0x080041E0u;
constexpr std::uint32_t kFreeList = 0x02004890u;
constexpr std::uint32_t kRecordClass = 8u, kKnife = 2u;
constexpr std::uint32_t kPrisonerType = 0xBFu, kPrisonerCodeFirst = 0x0804F000u, kPrisonerCodeEnd = 0x08051000u, kPrisonerNumber = 6u, kFirstNumber = 0x22u, kNumbers = 100u;
constexpr std::uint32_t kFailedMenu = 0x020047C0u, kFailedMenuState = 0x080058E5u;
constexpr std::uint32_t kStepCounter = 0x03002B00u, kFade = 0x030020B0u;
constexpr std::uint32_t kTexts = 0x083CEC50u, kLanguage = 0x0200CCE0u, kEnglish = 1u, kFirstName = 301u;

// What it keeps, in memory that a saved state brings, all zero in 201 recorded states (0x0200E2B0 up).
constexpr std::uint32_t kKept = 0x0200F000u;
constexpr std::uint32_t kScore = kKept, kContinues = kKept + 8u, kCount = kKept + 0x10u, kGenerics = kKept + 0x18u, kWasDead = kKept + 0x1Cu;
constexpr std::uint32_t kList = kKept + 0x20u, kListLength = 64u;  // u16 each: a number of the game's 100, or 0x100 + one of the generic names.
constexpr std::uint32_t kCounted = kKept + 0x120u;                  // A byte for each actor: freed and counted.
constexpr std::uint32_t kNamed = kKept + 0x220u;                    // A bit for each of the 100 counted in this mission.
constexpr std::uint32_t kTally = kKept + 0x240u;                    // Phase, steps in it, counted so far of each, bonus of each.
constexpr std::uint32_t kGeneric = 0x100u;

constexpr std::uint32_t kPointsHit = 100u, kPointsKnife = 500u, kPointsPrisoner = 10000u, kGreatBonus = 100000u, kGreatCount = 10u, kMostContinuePoints = 9u;
constexpr int kMostIcons = 14;

// The tally's phases.
enum : std::uint32_t { kIdle = 0u, kDimming = 1u, kCounting = 2u, kBonus = 3u, kHolding = 4u, kDone = 5u };
constexpr std::uint32_t kDimSteps = 12u, kStepsEach = 8u, kStepsEachFast = 2u, kBonusSteps = 30u, kHoldSteps = 45u;

// Rookies of the US army, for those the game gives no name: the tied soldiers who give weapons.
constexpr const char* kRookies[] = {"PVT.SMITH",  "PVT.JOHNSON", "PVT.MILLER", "PVT.DAVIS",  "PVT.WILSON",  "PVT.MOORE",   "PVT.TAYLOR", "PVT.ANDERSON",
                                    "PVT.THOMAS", "PVT.JACKSON", "PVT.WHITE",  "PVT.HARRIS", "PVT.MARTIN",  "PVT.GARCIA",  "PVT.CLARK",  "PVT.LEWIS",
                                    "PVT.WALKER", "PVT.HALL",    "PVT.YOUNG",  "PVT.KING",   "PVT.WRIGHT",  "PVT.HILL",    "PVT.SCOTT",  "PVT.GREEN"};
constexpr std::uint32_t kRookieCount = sizeof(kRookies) / sizeof(kRookies[0]);

constexpr int kWidth = 320, kHeight = 224;
std::uint16_t g_overlay[kHeight][kWidth];
bool g_row_used[kHeight];
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;
bool g_on = false, g_knife = false;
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
}

void new_mission() {
    for (int who = 0; who < 2; ++who) forget_prisoners(who);
    for (std::uint32_t at_byte = 0u; at_byte < 16u; at_byte += 4u) msa::write32(kNamed + at_byte, 0u);
    for (std::uint32_t at_byte = 0u; at_byte < 0x20u; at_byte += 4u) msa::write32(kTally + at_byte, 0u);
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
    g_knife = msa::read16(g_cpu.R[2] + kRecordClass) == kKnife;
}

// 0x0805DB08(attacker, target, ?, ?, damage), the damage on the stack at +4.
void damage(std::uint32_t) {
    const bool knife = g_knife;
    g_knife = false;
    if (!g_on) return;
    const std::uint32_t attacker = g_cpu.R[0], target = g_cpu.R[1];
    if (msa::actor_number(target) < 0 || is_a_player(target)) return;
    const int who = msa::is_seconds(attacker) ? 1 : 0;
    const std::uint32_t state = msa::read32(target + kState);
    if (msa::read16(target + kType) == kPrisonerType && state >= kPrisonerCodeFirst && state < kPrisonerCodeEnd) {
        const std::uint32_t number = static_cast<std::uint32_t>(msa::actor_number(target));
        if (msa::read8(kCounted + number) != 0u) return;
        write8(kCounted + number, 1u);
        // A prisoner of the game's 100 has its number there until it is freed, and the game clears it then if it was saved before (0x0804FD2A).
        const std::uint32_t mark = msa::read16(msa::read32(target + kData) + kPrisonerNumber);
        std::uint32_t name = mark - kFirstNumber;
        if (mark < kFirstNumber || name >= kNumbers) {
            name = kGeneric + msa::read32(kGenerics) % kRookieCount;
            msa::write32(kGenerics, msa::read32(kGenerics) + 1u);
        }
        freed(who, name);
        return;
    }
    if ((msa::read8(target + kDead) & (kIsDead | kIsSafe)) != 0u || msa::read16(g_cpu.R[13] + 4u) == 0u) return;
    add_points(who, knife ? kPointsKnife : kPointsHit);
}

// The game marks one of its 100 as saved, as when the item a prisoner leaves is taken, in the step of whoever took it.
void prisoner_saved(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t number = g_cpu.R[0] & 0xFFFFu;
    if (number < kNumbers) freed(msa::second_is_the_player() ? 1 : 0, number);
}

void actor_made(std::uint32_t) {
    const int number = msa::actor_number(msa::read32(kFreeList));
    if (number >= 0) write8(kCounted + static_cast<std::uint32_t>(number), 0u);
}

void mission_starts(std::uint32_t) {
    if (!msa::second_is_the_player()) new_mission();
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
            bool more = false;
            for (int who = 0; who < players; ++who) {
                const std::uint32_t shown = msa::read32(kTally + 8u + static_cast<std::uint32_t>(who) * 4u), count = msa::read32(at(kCount, who));
                if (shown < count) {
                    msa::write32(kTally + 8u + static_cast<std::uint32_t>(who) * 4u, shown + 1u);
                    add_points(who, kPointsPrisoner);
                    more = more || shown + 1u < count;
                }
            }
            if (!more) {
                phase = kBonus;
                // Ten or more by one alone, or with two, whoever freed more.
                const std::uint32_t first = msa::read32(at(kCount, 0)), second = players == 2 ? msa::read32(at(kCount, 1)) : 0u;
                for (int who = 0; who < players; ++who) {
                    const std::uint32_t mine = who == 0 ? first : second, other = who == 0 ? second : first;
                    const bool great = players == 1 ? mine >= kGreatCount : mine > other;
                    msa::write32(kTally + 0x10u + static_cast<std::uint32_t>(who) * 4u, great ? kGreatBonus : 0u);
                    if (great) add_points(who, kGreatBonus);
                }
            }
        }
    } else if (phase == kBonus && steps >= kBonusSteps) {
        phase = kHolding;
        steps = 0u;
    } else if (phase == kHolding && steps >= kHoldSteps) {
        phase = kDone;
        for (int who = 0; who < 2; ++who) forget_prisoners(who);
        write16(timer, 1u);  // It runs out on this step, as it would have.
    }
    msa::write32(kTally, phase);
    msa::write32(kTally + 4u, steps);
}

// Drawing, into a picture of the canvas.
void put(const msa::ArtPicture& picture, int x, int y) {
    for (int row = 0; row < picture.height; ++row) {
        const int cy = y + row;
        if (cy < 0 || cy >= kHeight) continue;
        for (int column = 0; column < picture.width; ++column) {
            const int cx = x + column;
            const std::uint16_t pixel = picture.pixels[row * picture.width + column];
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

void big_digits(const std::string& digits, int right, int y) {
    msa::ArtPicture picture{};
    int x = right - number_width("timer", digits);
    for (const char digit : digits) {
        if (!msa::art_picture("timer", digit - '0', &picture)) return;
        put(picture, x, y);
        x += picture.width;
    }
}

// "PSG.ULFIUS" as "PSG. Ulfius", as the arcade writes them.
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
    std::string out = raw.substr(0, dot + 1) + " ";
    for (std::size_t i = dot + 1; i < raw.size(); ++i) out += static_cast<char>(i == dot + 1 ? raw[i] : std::tolower(static_cast<unsigned char>(raw[i])));
    return out;
}

void border(int x, int y, int width, int height) {
    msa::ArtPicture piece{};
    fill(x, y, width, height, 0x8000u);
    if (!msa::art_picture("border", 0, &piece)) return;
    const int size = piece.width;
    for (int cx = x + size; cx < x + width - size; cx += size) {
        if (msa::art_picture("border", 0, &piece)) put(piece, cx, y);
        if (msa::art_picture("border", 1, &piece)) put(piece, cx, y + height - size);
    }
    for (int cy = y + size; cy < y + height - size; cy += size) {
        if (msa::art_picture("border", 2, &piece)) put(piece, x, cy);
        if (msa::art_picture("border", 3, &piece)) put(piece, x + width - size, cy);
    }
    const int corners[4][2] = {{x, y}, {x + width - size, y}, {x, y + height - size}, {x + width - size, y + height - size}};
    for (int i = 0; i < 4; ++i)
        if (msa::art_picture("border", 4 + i, &piece)) put(piece, corners[i][0], corners[i][1]);
}

void draw_window(int who, int x, int y) {
    constexpr int kWindowWidth = 136, kWindowHeight = 152, kRows = 7, kRowHeight = 9;
    border(x, y, kWindowWidth, kWindowHeight);
    text("big", who == 0 ? "1P" : "2P", x + kWindowWidth / 2 - 16, y + 8);
    const std::uint32_t shown = msa::read32(kTally + 8u + static_cast<std::uint32_t>(who) * 4u);
    char digits[16];
    std::snprintf(digits, sizeof(digits), "%02u", shown);
    big_digits(digits, x + 56, y + 30);
    text("white", "x10000", x + 60, y + 38);
    std::snprintf(digits, sizeof(digits), "%u", shown * kPointsPrisoner);
    big_digits(digits, x + kWindowWidth - 12, y + 52);
    const std::uint32_t bonus = msa::read32(kTally + 0x10u + static_cast<std::uint32_t>(who) * 4u);
    const std::uint32_t phase = msa::read32(kTally);
    if (bonus != 0u && phase >= kBonus) text("white", "BONUS 100000", x + 12, y + 72);
    fill(x + 10, y + 82, kWindowWidth - 20, 1, static_cast<std::uint16_t>(0xFED9u));
    const int first = std::max(0, static_cast<int>(shown) - kRows);
    for (int i = first; i < static_cast<int>(std::min<std::uint32_t>(shown, kListLength)); ++i) {
        const std::uint32_t name = msa::read16(kList + static_cast<std::uint32_t>(who) * kListLength * 2u + static_cast<std::uint32_t>(i) * 2u);
        text("white", shown_name(name), x + 10, y + 86 + (i - first) * kRowHeight);
    }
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

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    std::memset(g_row_used, 0, sizeof(g_row_used));
    if (!g_on || !gba::g_ws_obj_attr_y_provider) return;
    if (g_settings_seen != msa::settings_version()) read_hud_settings();
    // A game over starts the score again, as a new credit would.
    if (msa::read32(kFailedMenu + kState) == kFailedMenuState) {
        for (int who = 0; who < 2; ++who) msa::write32(at(kScore, who), 0u), msa::write32(at(kContinues, who), 0u);
        new_mission();
    }
    if (msa::read32(kLevelManager + kState) == kFreeState) return;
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
    // The score, under the HUD's panel, right of the soldier's picture, and the prisoners in a row at the bottom.
    constexpr int kPanelWidth = 144, kPicture = 24, kScoreDigits = 6;
    msa::ArtPicture icon{};
    const bool has_icon = msa::art_picture("prison", 0, &icon);
    for (int who = 0; who < (second ? 2 : 1); ++who) {
        char digits[16];
        std::snprintf(digits, sizeof(digits), "%u", msa::read32(at(kScore, who)));
        const int panel_left = who == 0 ? g_hud_left : kWidth - g_hud_left - kPanelWidth + 1;
        const int right = panel_left + kPicture + kScoreDigits * 8;
        text("white", digits, right - number_width("white", digits), g_hud_down + 24 + g_hud_panel_down + 2);
        if (!has_icon) continue;
        const std::uint32_t phase = msa::read32(kTally);
        const std::uint32_t tallied = phase == kIdle ? 0u : msa::read32(kTally + 8u + static_cast<std::uint32_t>(who) * 4u);
        const int icons = std::min(kMostIcons, static_cast<int>(msa::read32(at(kCount, who)) - std::min(tallied, msa::read32(at(kCount, who)))));
        for (int i = 0; i < icons; ++i) {
            const int x = who == 0 ? g_hud_left + i * icon.width : kWidth - g_hud_left - (i + 1) * icon.width;
            put(icon, x, kHeight - g_hud_down - icon.height);
        }
    }
    const std::uint32_t phase = msa::read32(kTally);
    if (phase >= kCounting && phase < kDone) {
        text("tall", "RECAPTURED PRISONER", kWidth / 2 - 76, 46);
        draw_window(0, second_in_tally() ? 20 : kWidth / 2 - 68, 64);
        if (second_in_tally()) draw_window(1, kWidth - 20 - 136, 64);
    }
}

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    if (index > 0) return g_next_painter ? g_next_painter(index - 1, y, span) : 0;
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
    msa::ArtPicture probe{};
    g_on = msa::feature_on("view") && msa::art_picture("white", 0, &probe) && msa::art_picture("timer", 0, &probe);
    std::fprintf(stderr, "[msa] score: %s\n", g_on ? "on" : "off: it needs the view and the sheet of letters with its white font and the timer's digits");
    if (!g_on) return;
    msa::before(kMakeHit, hit_made);
    msa::before(kDamage, damage);
    msa::before(kPrisonerSaved, prisoner_saved);
    msa::before(kMakeActor, actor_made);
    msa::before(kNewMission, mission_starts);
    msa::before(kEndLettersStep, end_letters);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

}  // namespace

void msa::score_continue(int who) {
    if (!g_on) return;
    const std::uint32_t used = msa::read32(at(kContinues, who));
    if (used < kMostContinuePoints) {
        msa::write32(at(kContinues, who), used + 1u);
        add_points(who, 1u);
    }
}

MSA_FEATURE(score, "score", nullptr, install, frame);
