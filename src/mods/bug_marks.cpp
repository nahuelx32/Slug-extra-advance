// Bug marks: a key, F9, or a control of the pad, none unless one is chosen, marks where a bug starts, and the next press where it ends. Each mark is a folder in
// diagnostics/bugs next to the exe, with mark.txt, what the game was doing at each press, and saved states: from the rewind history, one a
// second from 10 seconds before the start, and on to the end, and one of each press. savestate_load takes them. A sign in the corner says it.
// Also here, the rewind's history, 60 seconds by default ([debug] rewind_seconds), which the framework had at 0, so its control did nothing.
// On closing one in a window the game stands still and a box asks what it is about, for the note that goes at the end of mark.txt ([debug] mark_note).
// The launcher makes a report to send out of one (setup/report.cpp).
// A second kind of mark, with no button unless settings.ini gives it one, is for an attack of an enemy or a boss that the player wants changed: the same, in diagnostics/attacks.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <thread>
#include <vector>

#include "gba_ppu.h"
#include "mods.h"
#include "runtime.h"

extern "C" int host_pad_input_held(const char* name);
extern "C" int host_key_held(const char* name);
namespace gbarecomp { extern std::string g_host_typed; }  // Of patches/0028-a-line-of-text.patch, as g_runtime_typing_step.
extern "C" int g_host_window_mode;  // From patches/0018-window-mode.patch: -1 with no window.

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u, kLevelManager = 0x02000100u, kStep = 0x03002B00u;
constexpr std::uint32_t kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
constexpr std::uint32_t kActorState = 8u, kActorBody = 0xA4u, kActorData = 0xCCu, kBodyX = 0x16u, kBodyY = 0x1Au;
constexpr std::uint32_t kLoadedMission = 6u, kLoadedPart = 7u;
constexpr int kSecondsBefore = 10, kFramesBetween = 60, kSignFrames = 180;
constexpr int kWidth = 320, kHeight = 224, kSignHeight = 12;
constexpr std::uint16_t kDraws = 0x8000u, kRed = kDraws | 0x001Fu, kBlack = kDraws;

// A kind of mark: its key and its control, its folder, and the one open, if one is.
struct Marks {
    const char* name;    // In its folders' names and in the log.
    const char* sign;    // On screen.
    const char* folder;  // In diagnostics.
    std::string key, pad;
    bool was_down = false, open = false;
    int number = 0, count = 0;
    std::uint64_t start_frame = 0;
    std::string dir;
};
Marks g_bugs{"bug", "BUG", "bugs", "F9", ""};
Marks g_attacks{"attack", "ATTACK", "attacks", "", ""};

// The sign: a row of letters on a dark band, with a red dot while a mark is open.
std::uint16_t g_sign[kSignHeight][kWidth];
int g_sign_width = 0, g_sign_frames = 0;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

std::string now_text(const char* format) {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_s(&local, &now);
    char out[64];
    std::strftime(out, sizeof out, format, &local);
    return out;
}

// The newest segment of the session's recording, for finding the moment in it.
std::string newest_segment() {
    std::error_code ec;
    const std::filesystem::path dir = msa::next_to_exe("diagnostics/replays");
    std::filesystem::path best;
    std::filesystem::file_time_type best_time{};
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (entry.path().extension() != ".replay") continue;
        const auto time = entry.last_write_time(ec);
        if (best.empty() || time > best_time) {
            best = entry.path();
            best_time = time;
        }
    }
    return best.filename().string();
}

std::string soldier_text(const char* who, std::uint32_t actor) {
    if (actor == 0u) return std::string(who) + " -";
    const std::uint32_t body = msa::read32(actor + kActorBody);
    char out[96];
    std::snprintf(out, sizeof out, "%s x %d y %d state 0x%08X", who, s16(body + kBodyX), s16(body + kBodyY), msa::read32(actor + kActorState));
    return out;
}

void write_line(const Marks& marks, const char* what, std::uint64_t frame) {
    const std::uint32_t manager = msa::read32(kLevelManager + kActorData);
    char head[200];
    std::snprintf(head, sizeof head, "%s %s frame %llu step %u mission %u part %u camera %d,%d", what, now_text("%Y-%m-%d %H:%M:%S").c_str(),
                  static_cast<unsigned long long>(frame), msa::read16(kStep), msa::read8(manager + kLoadedMission), msa::read8(manager + kLoadedPart),
                  s16(kCameraX), s16(kCameraY));
    std::ofstream out(marks.dir + "/mark.txt", std::ios::app);
    out << head << "\n  " << soldier_text("P1", kPlayer) << "\n  " << soldier_text("P2", msa::second_soldier()) << "\n  segment " << newest_segment() << "\n";
    std::printf("[bug_marks] %s, %s %d, %s\n", what, marks.name, marks.number, head);
    std::fflush(stdout);
}

// The note ------------------------------------------------------------------------------------------------------------------------------------------------

constexpr int kLetter = 8, kLineHeight = 11, kNoteColumns = 36, kNoteLines = 7, kNoteMargin = 10, kMostTyped = 600, kBlink = 40;
std::string g_note, g_note_title, g_note_file;
unsigned g_note_pictures = 0;

// The letters are the sheet's, which has none with an accent: those are the plain one with its mark drawn over it, or upside down for the two that open.
struct Letter {
    char plain;
    char mark;  // ' for an accent, ~ for a tilde, : for two dots, ^ for upside down, 0 for none.
};

// The next letter of a text in UTF-8, moving its place past it.
Letter next_letter(const std::string& text, std::size_t* at) {
    static constexpr struct { std::uint32_t code; Letter letter; } kMarked[] = {
        {0xE1, {'a', '\''}}, {0xE9, {'e', '\''}}, {0xED, {'i', '\''}}, {0xF3, {'o', '\''}}, {0xFA, {'u', '\''}}, {0xF1, {'n', '~'}}, {0xFC, {'u', ':'}}, {0xBF, {'?', '^'}},
        {0xC1, {'A', '\''}}, {0xC9, {'E', '\''}}, {0xCD, {'I', '\''}}, {0xD3, {'O', '\''}}, {0xDA, {'U', '\''}}, {0xD1, {'N', '~'}}, {0xDC, {'U', ':'}}, {0xA1, {'!', '^'}},
    };
    const unsigned char first = static_cast<unsigned char>(text[(*at)++]);
    if (first < 0x80u) return {static_cast<char>(first), 0};
    std::uint32_t code = first & (first >= 0xF0u ? 0x07u : first >= 0xE0u ? 0x0Fu : 0x1Fu);
    while (*at < text.size() && (static_cast<unsigned char>(text[*at]) & 0xC0u) == 0x80u) code = code << 6 | (static_cast<unsigned char>(text[(*at)++]) & 0x3Fu);
    for (const auto& marked : kMarked) {
        if (marked.code == code) return marked.letter;
    }
    return {'?', 0};
}

// A letter of the player's sheet, or with no sheet, as in a game with no add-ons, of the game's own font, 8 by 8, in the colors of its texts.
bool letter_picture(int code, msa::ArtPicture* picture) {
    if (msa::art_picture("white", code - 0x20, picture)) return true;
    static std::map<int, std::vector<std::uint16_t>> letters;
    if (code <= 0x20 || code >= 0x7F) return false;
    std::vector<std::uint16_t>& pixels = letters[code];
    if (pixels.empty()) {
        constexpr std::uint32_t kFont = 0x08085C70u;
        constexpr std::uint16_t kWhite = kDraws | 0x7FFFu, kEdge = kDraws | 0x1084u;
        for (int at = 0; at < 64; ++at) {
            const int entry = msa::read8(kFont + static_cast<std::uint32_t>(code) * 32u + static_cast<std::uint32_t>(at / 2)) >> (at % 2 * 4) & 15;
            pixels.push_back(entry == 0 ? 0u : entry == 1 ? kEdge : kWhite);
        }
    }
    picture->pixels = pixels.data();
    picture->width = picture->height = kLetter;
    return true;
}

struct Canvas {
    std::uint8_t* rgb;
    int width, height;
    void put(int x, int y, std::uint32_t color) const {
        if (x < 0 || y < 0 || x >= width || y >= height) return;
        std::uint8_t* pixel = rgb + (y * width + x) * 3;
        pixel[0] = static_cast<std::uint8_t>(color >> 16);
        pixel[1] = static_cast<std::uint8_t>(color >> 8);
        pixel[2] = static_cast<std::uint8_t>(color);
    }
};

void draw_letter(const Canvas& canvas, int x, int y, Letter letter) {
    msa::ArtPicture picture{};
    if (letter.plain <= ' ' || !letter_picture(letter.plain, &picture)) return;
    for (int row = 0; row < picture.height; ++row) {
        for (int column = 0; column < picture.width; ++column) {
            const std::uint16_t pixel = picture.pixels[row * picture.width + column];
            if ((pixel & kDraws) == 0u) continue;
            const auto to8 = [](std::uint32_t five) { return five << 3 | five >> 2; };
            canvas.put(x + column, letter.mark == '^' ? y + picture.height - 1 - row : y + row, to8(pixel & 31u) << 16 | to8(pixel >> 5 & 31u) << 8 | to8(pixel >> 10 & 31u));
        }
    }
    constexpr std::uint32_t kWhite = 0xF8F8F8u;
    if (letter.plain >= 'a') y += 2;  // The small ones are lower.
    if (letter.mark == '\'') for (int i = 0; i < 2; ++i) canvas.put(x + 3 + i, y - 1 - i, kWhite);
    if (letter.mark == ':') for (const int at : {2, 5}) canvas.put(x + at, y - 1, kWhite);
    if (letter.mark == '~') for (int i = 0; i < 5; ++i) canvas.put(x + 1 + i, y - 1 - (i == 1 || i == 2 ? 1 : 0), kWhite);
}

void draw_text(const Canvas& canvas, int x, int y, const std::string& text) {
    for (std::size_t at = 0; at < text.size(); x += kLetter) draw_letter(canvas, x, y, next_letter(text, &at));
}

// In lines of the box, cut at a space where there is one.
std::vector<std::vector<Letter>> lines_of(const std::string& text) {
    std::vector<std::vector<Letter>> lines(1);
    for (std::size_t at = 0; at < text.size();) {
        const Letter letter = next_letter(text, &at);
        lines.back().push_back(letter);
        if (lines.back().size() <= static_cast<std::size_t>(kNoteColumns)) continue;
        std::vector<Letter>& full = lines.back();
        std::size_t cut = full.size() - 1u;
        while (cut > 0u && full[cut - 1u].plain != ' ') --cut;
        if (cut == 0u) cut = full.size() - 1u;
        std::vector<Letter> rest(full.begin() + static_cast<std::ptrdiff_t>(cut), full.end());
        full.resize(cut);
        lines.push_back(std::move(rest));
    }
    return lines;
}

// Each picture while the game stands still: what was typed since the last one, and the box over the game's picture, darker. False once it is over.
bool note_step(std::uint8_t* rgb, int width, int height) {
    std::string typed;
    typed.swap(gbarecomp::g_host_typed);
    for (const char c : typed) {
        if (c == '\b') {
            // A whole letter, which may be more than a byte.
            while (!g_note.empty() && (static_cast<unsigned char>(g_note.back()) & 0xC0u) == 0x80u) g_note.pop_back();
            if (!g_note.empty()) g_note.pop_back();
        } else if (c == '\r' || c == '\x1b') {
            while (!g_note.empty() && g_note.back() == ' ') g_note.pop_back();
            const bool kept = c == '\r' && !g_note.empty();
            if (kept) std::ofstream(g_note_file, std::ios::app) << "note " << g_note << "\n";
            std::printf("[bug_marks] %s\n", kept ? ("note: " + g_note).c_str() : "no note");
            std::fflush(stdout);
            return false;
        } else if (static_cast<unsigned char>(c) >= 0x20u && g_note.size() < static_cast<std::size_t>(kMostTyped)) {
            g_note += c;
        }
    }
    const Canvas canvas{rgb, width, height};
    const int box_width = std::min(kNoteColumns * kLetter + 2 * kNoteMargin, width - 4), box_height = kNoteLines * kLineHeight + 44;
    const int left = (width - box_width) / 2, top = (height - box_height) / 2;
    for (int i = 0; i < width * height * 3; ++i) rgb[i] = static_cast<std::uint8_t>(rgb[i] / 2);
    for (int y = top; y < top + box_height; ++y) {
        for (int x = left; x < left + box_width; ++x) {
            const bool edge = y == top || x == left || y == top + box_height - 1 || x == left + box_width - 1;
            canvas.put(x, y, edge ? 0xC8D8F8u : 0x081020u);
        }
    }
    const int inside = left + kNoteMargin;
    draw_text(canvas, inside, top + 7, g_note_title);
    const std::vector<std::vector<Letter>> lines = lines_of(g_note);
    const std::size_t first = lines.size() > static_cast<std::size_t>(kNoteLines) ? lines.size() - kNoteLines : 0u;
    int y = top + 24;
    for (std::size_t line = first; line < lines.size(); ++line, y += kLineHeight) {
        for (std::size_t i = 0; i < lines[line].size(); ++i) draw_letter(canvas, inside + static_cast<int>(i) * kLetter, y, lines[line][i]);
    }
    if (++g_note_pictures % (2 * kBlink) < static_cast<unsigned>(kBlink)) {
        const int x = inside + static_cast<int>(lines.back().size()) * kLetter;
        for (int row = 0; row < kLetter; ++row) canvas.put(x + 1, y - kLineHeight + row, 0xF8F8F8u);
    }
    draw_text(canvas, inside, top + box_height - 14, "ENTER: save      ESC: no note");
    return true;
}

void ask_for_note(const Marks& marks) {
    // Only a window has a keyboard.
    if (g_host_window_mode < 0 || msa::setting("debug.mark_note") == "0") return;
    g_note.clear();
    g_note_pictures = 0;
    g_note_title = std::string(marks.sign) + " " + std::to_string(marks.number) + ": what happens?";
    g_note_file = marks.dir + "/mark.txt";
    gbarecomp::g_runtime_typing_step = note_step;
}

void build_sign(const std::string& words, bool dot) {
    for (auto& row : g_sign) std::fill(std::begin(row), std::end(row), 0);
    int x = 2;
    if (dot) {
        for (int y = 3; y < 9; ++y) {
            for (int cx = x; cx < x + 6; ++cx) g_sign[y][cx] = kRed;
        }
        x += 8;
    }
    msa::ArtPicture picture{};
    for (const char letter : words) {
        if (!letter_picture(static_cast<unsigned char>(letter), &picture)) {
            x += kLetter;
            continue;
        }
        for (int y = 0; y < picture.height && y + 2 < kSignHeight; ++y) {
            for (int cx = 0; cx < picture.width && x + cx < kWidth; ++cx) {
                const std::uint16_t pixel = picture.pixels[y * picture.width + cx];
                if (pixel & kDraws) g_sign[y + 2][x + cx] = pixel;
            }
        }
        x += picture.width;
    }
    g_sign_width = std::min(x + 2, kWidth);
    for (auto& row : g_sign) {
        for (int cx = 0; cx < g_sign_width; ++cx) {
            if (!(row[cx] & kDraws)) row[cx] = kBlack;
        }
    }
}

void ask_for_states(const Marks& marks, std::uint64_t since) {
    gbarecomp::g_runtime_state_dump.dir = marks.dir;
    gbarecomp::g_runtime_state_dump.since = since;
    gbarecomp::g_runtime_state_dump.every = kFramesBetween;
    gbarecomp::g_runtime_state_dump.pending = true;
}

void pressed(Marks& marks, std::uint64_t frame) {
    if (!marks.open) {
        marks.open = true;
        marks.number = ++marks.count;
        marks.start_frame = frame;
        marks.dir = msa::next_to_exe((std::string("diagnostics/") + marks.folder + "/" + now_text("%Y%m%d-%H%M%S") + "-" + marks.name + std::to_string(marks.number)).c_str());
        std::error_code ec;
        std::filesystem::create_directories(marks.dir, ec);
        write_line(marks, "start", frame);
        const std::uint64_t before = static_cast<std::uint64_t>(kSecondsBefore) * 60u;
        ask_for_states(marks, frame > before ? frame - before : 0u);
        build_sign(std::string(marks.sign) + " " + std::to_string(marks.number), true);
        g_sign_frames = -1;
        return;
    }
    // A rewind in between can take the frame back past the start.
    marks.open = false;
    write_line(marks, "end", frame);
    ask_for_states(marks, std::min(marks.start_frame, frame));
    // Where the game was installed by its setup, the launcher is what makes the report.
    std::error_code ec;
    const bool installed = &marks == &g_bugs && std::filesystem::exists(msa::next_to_exe("launcher.ini"), ec);
    build_sign(std::string(marks.sign) + " " + std::to_string(marks.number) + (installed ? " SAVED, SEE THE LAUNCHER" : " SAVED"), false);
    g_sign_frames = installed ? 2 * kSignFrames : kSignFrames;
    ask_for_note(marks);
}

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    if (index > 0) return g_next_painter ? g_next_painter(index - 1, y, span) : 0;
    // At the bottom, out of the HUD's way: of the view, or of the game's own picture in a screen with black around it, as the menus with no add-ons.
    const int bottom = gba::g_ws_pillarbox ? gba::g_ws_native_view_top + 160 : kHeight;
    const int row = y + gba::g_ws_native_view_top - (bottom - kSignHeight - 2);
    if (g_sign_frames == 0 || row < 0 || row >= kSignHeight) return 1;
    span->pixels = g_sign[row];
    span->x = (kWidth - g_sign_width) / 2 - gba::g_ws_native_view_left;
    span->width = g_sign_width;
    span->key = 0;
    span->levels = nullptr;
    return 1;
}

void forget_old_sessions();

void frame(const gbarecomp::ExtendedViewFrameInfo& info) {
    // One at a time: the states of a press are asked for with one request, which the next pump answers.
    for (Marks* marks : {&g_bugs, &g_attacks}) {
        const bool by_key = !marks->key.empty() && host_key_held(marks->key.c_str()), by_pad = !marks->pad.empty() && host_pad_input_held(marks->pad.c_str());
        const bool down = by_key || by_pad;
        const bool press = down && !marks->was_down && !(by_key ? msa::options_take(false, marks->key) : msa::options_take(true, marks->pad));
        marks->was_down = down;
        if (press && !gbarecomp::g_runtime_state_dump.pending) pressed(*marks, info.frame_count);
    }
    if (g_sign_frames > 0) --g_sign_frames;
    // Once, on the first frame of a window: the session's own recording has its name by then.
    static bool looked = false;
    if (!looked && g_host_window_mode >= 0) {
        looked = true;
        forget_old_sessions();
    }
}

// The recordings: every session in a window leaves its segments in diagnostics/replays, about 26 MB a minute, and nothing took old ones away.
// At each start only the newest [debug] keep_sessions stay, 10, and 0 keeps them all. A session is the files whose names start alike, up to the
// segment's number, and its name has its date and time, so the names sort by age. A session started with --frames is a test with no window: it
// does not count among those kept, and goes when it is older than the oldest one kept. In a thread, as the first time it is thousands of files.
// Only with a window, and not when the session itself is a test, so that a test never takes the player's away.
void forget_old_sessions() {
    const std::string asked = msa::setting("debug.keep_sessions");
    const int keep = asked.empty() ? 10 : std::atoi(asked.c_str());
    if (keep <= 0) return;
    // GBARECOMP_DIAGNOSTICS_DIR names another folder for the recordings, as a test does, and then that is the one.
    const char* named = std::getenv("GBARECOMP_DIAGNOSTICS_DIR");
    const bool elsewhere = named != nullptr && named[0] != 0;
    if (const char* driver = std::getenv("SDL_VIDEODRIVER"); !elsewhere && driver != nullptr && std::string(driver) == "dummy") return;
    const std::filesystem::path dir = elsewhere ? std::filesystem::path(named) : std::filesystem::path(msa::next_to_exe("diagnostics/replays"));
    std::thread([dir, keep] {
        std::error_code ec;
        std::map<std::string, std::vector<std::filesystem::path>> sessions;
        for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
            const std::string name = entry.path().filename().string();
            // <tag>-<date>-<time>-<process>-<segment, 6 digits>[-frame-N].replay...
            const std::size_t end = name.find(".replay");
            if (end == std::string::npos) continue;
            std::size_t cut = name.find("-frame-");
            if (cut == std::string::npos || cut > end) cut = end;
            if (cut < 8u || name[cut - 7u] != '-') continue;
            const std::string session = name.substr(0, cut - 7u);
            std::size_t stamp = session.size();
            for (int field = 0; field < 3 && stamp != std::string::npos && stamp > 0u; ++field) stamp = session.rfind('-', stamp - 1u);
            if (stamp == std::string::npos) continue;
            sessions[session.substr(stamp + 1u) + " " + session.substr(0, stamp)].push_back(entry.path());
        }
        const auto is_test = [&](const std::string& session) {
            for (const auto& path : sessions[session]) {
                if (path.filename().string().find(".replay.args.txt") == std::string::npos) continue;
                std::ifstream file(path);
                for (std::string line; std::getline(file, line);)
                    if (line.rfind("--frames", 0) == 0) return true;
                return false;
            }
            return false;
        };
        // Newest first: the player's to keep, and then the rest.
        int kept = 0, gone = 0;
        std::uintmax_t bytes = 0;
        for (auto session = sessions.rbegin(); session != sessions.rend(); ++session) {
            const bool test = is_test(session->first);
            if (kept < keep) {
                if (!test) ++kept;
                continue;
            }
            for (const auto& path : session->second) {
                const std::uintmax_t size = std::filesystem::file_size(path, ec);
                if (std::filesystem::remove(path, ec)) bytes += ec ? 0u : size;
            }
            ++gone;
        }
        if (gone > 0) std::printf("[msa] recordings: %d old sessions taken away, %llu MB, the newest %d kept\n", gone, static_cast<unsigned long long>(bytes >> 20), kept);
    }).detach();
}

void configure(gbarecomp::RunOptions& opts) {
    const std::string seconds = msa::setting("debug.rewind_seconds");
    opts.rewind_history_seconds = static_cast<std::uint8_t>(std::clamp(seconds.empty() ? 60 : std::atoi(seconds.c_str()), 0, 255));
    opts.rewind_capture_interval_frames = 10;  // 6 a second, packed: a rewind ends at one of them.
}

void install() {
    for (Marks* marks : {&g_bugs, &g_attacks}) {
        const std::string key = msa::setting((std::string("debug.") + marks->name + "_key").c_str()), pad = msa::setting((std::string("debug.") + marks->name + "_pad").c_str());
        if (!key.empty()) marks->key = key == "none" ? "" : key;
        if (!pad.empty()) marks->pad = pad == "none" ? "" : pad;
    }
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

}  // namespace

namespace msa {

std::string mark_button(bool attack, bool pad) {
    const Marks& marks = attack ? g_attacks : g_bugs;
    return pad ? marks.pad : marks.key;
}

void set_mark_button(bool attack, bool pad, const std::string& name) {
    Marks& marks = attack ? g_attacks : g_bugs;
    std::string& kept = pad ? marks.pad : marks.key;
    marks.was_down = true;  // That press is not a mark.
    if (kept == name) return;
    kept = name;
    save_setting((std::string("debug.") + marks.name + (pad ? "_pad" : "_key")).c_str(), name.empty() ? "none" : name);
}

}  // namespace msa

MSA_FEATURE(bug_marks, "bug_marks", configure, install, frame);
