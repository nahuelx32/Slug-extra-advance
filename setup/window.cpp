// The setup's window, and the launcher's, which is the same program from the folder where the game is installed. All of it is drawn here, on one picture.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shlobj.h>

namespace Gdiplus {
using std::max;
using std::min;
}  // namespace Gdiplus
#include <gdiplus.h>

#include "core.h"
#include "report.h"
#include "zip.h"

namespace setup {
namespace {

using Gdiplus::Color;
using Gdiplus::RectF;

constexpr float kWidth = 720, kHeight = 540;
constexpr UINT kChanged = WM_APP + 1, kFinished = WM_APP + 2;

const Color kBack(255, 21, 23, 28), kCard(255, 31, 35, 43), kLine(255, 48, 54, 66), kText(255, 236, 238, 242), kSoft(255, 154, 163, 178), kHot(255, 226, 78, 28),
    kHotter(255, 244, 104, 50), kGood(255, 98, 204, 130), kBad(255, 255, 132, 116), kField(255, 24, 27, 33);

enum class Page { Files, Working, Broken, Launcher, Report };

struct Spot {
    RectF box;
    std::string id;
    bool on = true;
};

struct App {
    HWND window = nullptr;
    bool hidden = false;  // For tests: no window is shown and nothing is asked.
    float scale = 1;
    Page page = Page::Files;
    Path exe, folder;
    Path rom_file, bios_file;
    Checked rom, bios;
    std::vector<std::pair<Path, std::wstring>> found_mods;
    bool take_mods = true, shortcut = true;
    int jobs = 0;

    std::vector<Spot> spots;
    std::string over, pressed, focus;
    bool by_keys = false;

    // What the thread that installs writes.
    std::thread worker;
    std::atomic<bool> working{false}, cancel{false};
    std::mutex guard;
    Step step = Step::Kit;
    double part = 0;
    int left = -1;
    std::vector<std::wstring> log;
    std::wstring wrong;
    bool cancelled = false;
    bool only_mods = false;

    std::wstring banner;
    bool banner_good = true;
    std::vector<Mod> mods;
    // The page of reports: what there is to report, which one, and what is written of it.
    std::vector<Mark> marks;
    std::size_t mark = 0;
    std::wstring note;
    bool reported = false, broke = false;
    HANDLE game = nullptr;
    std::uint64_t game_since = 0;
    ITaskbarList3* taskbar = nullptr;
};
App g;

// ---- Drawing ----

class Pen {
public:
    explicit Pen(Gdiplus::Graphics& to) : to_(to) {
        to_.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        to_.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        to_.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        g.spots.clear();
    }

    void box(const RectF& at, float round, const Color& color, const Color* edge = nullptr, float width = 1) {
        Gdiplus::GraphicsPath path;
        const float d = round * 2;
        if (d <= 0) {
            path.AddRectangle(at);
        } else {
            path.AddArc(at.X, at.Y, d, d, 180, 90);
            path.AddArc(at.X + at.Width - d, at.Y, d, d, 270, 90);
            path.AddArc(at.X + at.Width - d, at.Y + at.Height - d, d, d, 0, 90);
            path.AddArc(at.X, at.Y + at.Height - d, d, d, 90, 90);
            path.CloseFigure();
        }
        const Gdiplus::SolidBrush brush(color);
        to_.FillPath(&brush, &path);
        if (edge) {
            const Gdiplus::Pen line(*edge, width);
            to_.DrawPath(&line, &path);
        }
    }

    // -1 left, 0 in the middle, 1 right. A path that does not fit loses its middle.
    void text(const std::wstring& what, const RectF& at, float size, const Color& color, bool bold = false, int side = -1, bool wrap = false, bool path = false, const wchar_t* face = nullptr,
              bool middle = false) {
        const Gdiplus::FontFamily family(face ? face : language().face.c_str());
        const Gdiplus::Font font(&family, size, bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        const Gdiplus::SolidBrush brush(color);
        Gdiplus::StringFormat format;
        format.SetAlignment(side < 0 ? Gdiplus::StringAlignmentNear : side ? Gdiplus::StringAlignmentFar : Gdiplus::StringAlignmentCenter);
        if (middle) format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        format.SetTrimming(path ? Gdiplus::StringTrimmingEllipsisPath : Gdiplus::StringTrimmingEllipsisCharacter);
        if (!wrap) format.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        to_.DrawString(what.c_str(), static_cast<INT>(what.size()), &font, at, &format, &brush);
    }

    void button(const std::string& id, const std::wstring& what, const RectF& at, bool main = false, bool on = true, float size = 14) {
        const bool over = on && g.over == id;
        const Color back = !on ? Color(255, 40, 44, 53) : main ? (over ? kHotter : kHot) : over ? Color(255, 66, 74, 90) : Color(255, 50, 56, 69);
        box(at, 6, back);
        text(what, at, size, on ? (main ? Color(255, 255, 255, 255) : kText) : Color(255, 104, 111, 126), main, 0, false, false, nullptr, true);
        spot(id, at, on);
    }

    void check(const std::string& id, const std::wstring& what, float x, float y, float width, bool ticked) {
        const RectF square(x, y + 1, 16, 16);
        const Color edge = ticked ? kHot : Color(255, 112, 120, 138);
        box(square, 4, ticked ? kHot : kField, &edge, 1.4f);
        if (ticked) tick(x + 3, y + 4, 10, Color(255, 255, 255, 255));
        text(what, RectF(x + 22, y - 1, width - 22, 20), 13.5f, g.over == id ? kText : Color(255, 208, 213, 222));
        spot(id, RectF(x - 4, y - 4, width, 26), true);
    }

    void tick(float x, float y, float size, const Color& color) {
        Gdiplus::Pen line(color, size / 5);
        line.SetLineJoin(Gdiplus::LineJoinRound);
        line.SetStartCap(Gdiplus::LineCapRound);
        line.SetEndCap(Gdiplus::LineCapRound);
        const Gdiplus::PointF points[3] = {{x, y + size * .52f}, {x + size * .36f, y + size * .86f}, {x + size, y + size * .12f}};
        to_.DrawLines(&line, points, 3);
    }

    void cross(float x, float y, float size, const Color& color) {
        Gdiplus::Pen line(color, size / 5);
        line.SetStartCap(Gdiplus::LineCapRound);
        line.SetEndCap(Gdiplus::LineCapRound);
        to_.DrawLine(&line, x + size * .12f, y + size * .12f, x + size * .88f, y + size * .88f);
        to_.DrawLine(&line, x + size * .88f, y + size * .12f, x + size * .12f, y + size * .88f);
    }

    void icon(float x, float y, float size) {
        const auto picture = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON, 96, 96, 0));
        if (!picture) return;
        Gdiplus::Bitmap copy(96, 96, PixelFormat32bppARGB);
        // GDI+ loses an icon's own see-through part, so its pixels are read here.
        ICONINFO info{};
        if (GetIconInfo(picture, &info)) {
            BITMAPINFO header{};
            header.bmiHeader = {sizeof(BITMAPINFOHEADER), 96, -96, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
            std::vector<std::uint32_t> pixels(96 * 96);
            const HDC screen = GetDC(nullptr);
            GetDIBits(screen, info.hbmColor, 0, 96, pixels.data(), &header, DIB_RGB_COLORS);
            ReleaseDC(nullptr, screen);
            for (int n = 0; n < 96 * 96; ++n) copy.SetPixel(n % 96, n / 96, Color(pixels[static_cast<std::size_t>(n)]));
            DeleteObject(info.hbmColor);
            DeleteObject(info.hbmMask);
        }
        DestroyIcon(picture);
        to_.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        to_.DrawImage(&copy, RectF(x, y, size, size));
    }

    void spot(const std::string& id, const RectF& at, bool on) {
        g.spots.push_back({at, id, on});
        if (g.by_keys && g.focus == id && on) {
            const Color edge(255, 255, 214, 160);
            box(RectF(at.X - 3, at.Y - 3, at.Width + 6, at.Height + 6), 8, Color(0, 0, 0, 0), &edge, 1.6f);
        }
    }

    Gdiplus::Graphics& to_;
};

std::wstring size_text(std::uint64_t bytes) {
    const double gigas = static_cast<double>(bytes) / (1ull << 30);
    wchar_t text[32];
    std::swprintf(text, 32, L"%.0f GB", gigas);
    return text;
}

void draw_head(Pen& pen, const wchar_t* under) {
    pen.icon(28, 24, 48);
    pen.text(kName, RectF(90, 22, 420, 30), 22, kText, true);
    pen.text(under, RectF(91, 51, 470, 20), 13.5f, kSoft);
    pen.button("language", language().name + L"  ▾", RectF(kWidth - 28 - 106, 28, 106, 28), false, !g.working, 12.5f);
}

constexpr float kRowTall = 80, kRowsEvery = 86, kFirstRow = 112;

void draw_file_row(Pen& pen, float y, const wchar_t* number, const wchar_t* title, const wchar_t* hint, const Path& file, const Checked* checked, const char* id) {
    pen.box(RectF(28, y, kWidth - 56, kRowTall), 8, kCard);
    pen.text(number, RectF(44, y + 10, 24, 24), 17, kHot, true);
    pen.text(title, RectF(68, y + 11, 430, 22), 15.5f, kText, true);
    pen.button(id, tr(L"Choose…"), RectF(kWidth - 44 - 96, y + 14, 96, 30));
    if (file.empty()) {
        pen.text(hint, RectF(68, y + 37, 470, 40), 13, kSoft, false, -1, true);
        return;
    }
    pen.text(file.wstring(), RectF(68, y + 34, 470, 18), 13, kSoft, false, -1, false, true);
    if (!checked) return;
    if (checked->good) pen.tick(70, y + 56, 12, kGood);
    else pen.cross(70, y + 56, 12, kBad);
    pen.text(checked->says, RectF(88, y + 52, 570, 36), 13, checked->good ? kGood : kBad, false, -1, true);
}

void draw_files(Pen& pen) {
    draw_head(pen, tr(L"Metal Slug Advance on PC, made by fans and not for profit"));
    pen.text(tr(L"This program does not bring the game: it makes it on your PC out of your own copy."),
             RectF(28, 86, kWidth - 56, 20), 13.5f, kText);
    draw_file_row(pen, kFirstRow, L"1", tr(L"Your cartridge's ROM"),
                  tr(L"A .gba file, or a .zip that has it. It has to be the European version.\nYou can also drag it here."), g.rom_file, &g.rom, "rom");
    draw_file_row(pen, kFirstRow + kRowsEvery, L"2", tr(L"Your Game Boy Advance's BIOS"), tr(L"A file of 16 KB, nearly always called gba_bios.bin."), g.bios_file, &g.bios, "bios");
    draw_file_row(pen, kFirstRow + 2 * kRowsEvery, L"3", tr(L"Where to install it"), L"", g.folder, nullptr, "folder");
    const std::uint64_t free = free_space(g.folder);
    const bool there = is_installed(g.folder);
    pen.text(there ? tr(L"It is already there: it will be updated, with your saves and settings as they are.")
                   : sentence(tr(L"It takes 120 MB. Free on that disk: %1"), size_text(free)).c_str(),
             RectF(68, kFirstRow + 2 * kRowsEvery + 53, 560, 20), 13, there ? kGood : kSoft);
    // What comes apart. There may be some in the game already.
    const float y = kFirstRow + 3 * kRowsEvery;
    pen.box(RectF(28, y, kWidth - 56, kRowTall), 8, kCard);
    pen.text(L"4", RectF(44, y + 10, 24, 24), 17, kHot, true);
    pen.text(tr(L"Pictures, sounds and music"), RectF(68, y + 11, 400, 22), 15.5f, kText, true);
    pen.button("more_mods", tr(L"Add a .zip…"), RectF(kWidth - 44 - 150, y + 14, 150, 30), g.found_mods.empty() && !there);
    if (!g.found_mods.empty()) {
        std::wstring names;
        for (const auto& [file, title] : g.found_mods) names += (names.empty() ? L"" : L", ") + title;
        pen.check("take_mods", names, 68, y + 48, kWidth - 56 - 60, g.take_mods);
    } else {
        std::wstring names;
        for (const Mod& mod : g.mods) names += (names.empty() ? L"" : L", ") + mod.title;
        if (there && !names.empty()) pen.text(sentence(tr(L"Already there: %1"), names), RectF(68, y + 40, 590, 34), 13, kGood, false, -1, true);
        else pen.text(tr(L"They come apart, in a .zip each. Without them it looks, sounds and plays as on the Game Boy Advance."), RectF(68, y + 36, 410, 36), 12.5f, kSoft, false, -1, true);
    }
    pen.check("shortcut", tr(L"Shortcut on the desktop"), 34, 462, 300, g.shortcut);
    const wchar_t* const promises[4] = {tr(L"No administrator's rights"), tr(L"Sends nothing anywhere"),
                                        tr(L"Leaves Windows' registry alone"), tr(L"To remove it, delete its folder")};
    for (int n = 0; n < 4; ++n) {
        const float x = n < 2 ? 34.f : 260.f, y = n % 2 ? 512.f : 493.f;
        pen.tick(x, y, 10, kGood);
        pen.text(promises[n], RectF(x + 16, y - 4, 210, 18), 12, kSoft);
    }
    pen.button("install", there ? tr(L"Update") : tr(L"Install"), RectF(kWidth - 28 - 160, 474, 160, 44), true, g.rom.good && g.bios.good, 17);
}

const wchar_t* step_name(Step step) {
    switch (step) {
        case Step::Kit: return tr(L"Check that this setup is whole and the original");
        case Step::Code: return tr(L"Take the game's code out of your ROM");
        case Step::Compile: return tr(L"Compile it for your PC");
        case Step::Link: return tr(L"Join it with what the port adds");
        case Step::Try: return tr(L"Try that it starts");
        case Step::Copy: return tr(L"Put it in its folder");
        default: return tr(L"Put the add-ons in");
    }
}

// How much of the whole each step is.
constexpr double kShare[] = {.01, .04, .88, .02, .03, .02, 0};

double whole_part(Step step, double part) {
    double before = 0;
    for (int n = 0; n < static_cast<int>(step); ++n) before += kShare[n];
    return std::min(1.0, before + kShare[static_cast<int>(step)] * part);
}

void draw_working(Pen& pen) {
    Step step;
    double part;
    int left;
    std::vector<std::wstring> log;
    {
        const std::lock_guard lock(g.guard);
        step = g.step;
        part = g.part;
        left = g.left;
        log.assign(g.log.size() > 7 ? g.log.end() - 7 : g.log.begin(), g.log.end());
    }
    draw_head(pen, g.only_mods ? tr(L"Putting the add-on in") : tr(L"Installing: you can go on using your PC meanwhile"));
    const double whole = g.only_mods ? part : whole_part(step, part);
    pen.box(RectF(28, 96, kWidth - 56, 16), 8, kField);
    if (whole > .01) pen.box(RectF(28, 96, static_cast<float>((kWidth - 56) * std::max(.024, whole)), 16), 8, kHot);
    std::wstring how = std::to_wstring(static_cast<int>(whole * 100)) + L"%";
    pen.text(how, RectF(28, 118, 100, 20), 14, kText, true);
    if (left >= 0 && step == Step::Compile) {
        const int seconds = (left + 4) / 5 * 5;
        const std::wstring time = seconds >= 90 ? std::to_wstring((seconds + 30) / 60) + L" min" : std::to_wstring(seconds) + L" s";
        pen.text(sentence(tr(L"about %1 left"), time), RectF(kWidth - 228, 118, 200, 20), 13.5f, kSoft, false, 1);
    }
    float y = 150;
    if (!g.only_mods) {
        for (int n = 0; n < static_cast<int>(Step::Count); ++n) {
            if (n == static_cast<int>(Step::Mods) && (g.found_mods.empty() || !g.take_mods)) continue;
            const bool done = n < static_cast<int>(step), now = n == static_cast<int>(step);
            if (done) pen.tick(33, y + 4, 12, kGood);
            else pen.box(RectF(35, y + 6, 8, 8), 4, now ? kHot : kLine);
            pen.text(step_name(static_cast<Step>(n)), RectF(58, y, 520, 20), 14, now ? kText : done ? Color(255, 190, 196, 207) : Color(255, 112, 120, 136), now);
            y += 26;
        }
    }
    pen.box(RectF(28, 346, kWidth - 56, 122), 8, kField);
    float line_y = 354;
    for (const std::wstring& line : log) {
        const std::wstring first = line.substr(0, line.find(L'\n'));
        pen.text(first, RectF(40, line_y, kWidth - 80, 16), 11.5f, kSoft, false, -1, false, false, L"Consolas");
        line_y += 15.5f;
    }
    pen.button("cancel", g.cancel ? tr(L"Cancelling…") : tr(L"Cancel"), RectF(kWidth - 28 - 120, 484, 120, 34), false, !g.cancel);
}

void draw_broken(Pen& pen) {
    draw_head(pen, tr(L"Metal Slug Advance on PC, made by fans and not for profit"));
    pen.box(RectF(28, 96, kWidth - 56, 366), 8, kCard);
    pen.cross(48, 118, 18, kBad);
    pen.text(tr(L"Something went wrong"), RectF(78, 112, 500, 28), 18, kText, true);
    pen.text(g.wrong, RectF(48, 154, kWidth - 96, 296), 13.5f, Color(255, 214, 219, 228), false, -1, true);
    pen.button("copy", tr(L"Copy the details"), RectF(28, 480, 170, 36));
    pen.button("back", tr(L"Back"), RectF(kWidth - 28 - 130, 480, 130, 36), true);
}

// The screen's own, in its real pixels, where this window is.
std::wstring screen_size() {
    MONITORINFOEXW monitor{};
    monitor.cbSize = sizeof(monitor);
    DEVMODEW mode{};
    mode.dmSize = sizeof(mode);
    GetMonitorInfoW(MonitorFromWindow(g.window, MONITOR_DEFAULTTOPRIMARY), &monitor);
    if (!EnumDisplaySettingsW(monitor.szDevice, ENUM_CURRENT_SETTINGS, &mode)) return L"—";
    return std::to_wstring(mode.dmPelsWidth) + L" × " + std::to_wstring(mode.dmPelsHeight);
}

void draw_launcher(Pen& pen) {
    draw_head(pen, tr(L"Metal Slug Advance on PC, made by fans and not for profit"));
    const Path settings = g.folder / L"game" / L"settings.ini";
    pen.button("play", tr(L"PLAY"), RectF(28, 96, kWidth - 56, 70), true, !g.game, 28);
    if (!g.banner.empty()) {
        if (g.banner_good) pen.tick(30, 181, 12, kGood);
        else pen.cross(30, 181, 12, kBad);
        pen.text(g.banner, RectF(48, 177, kWidth - 76, 20), 13, g.banner_good ? kGood : kBad);
    }
    pen.box(RectF(28, 206, kWidth - 56, 130), 8, kCard);
    pen.text(tr(L"Screen"), RectF(44, 221, 158, 22), 14.5f, kText, true);
    const std::string full = read_setting(settings, "window", "fullscreen");
    const wchar_t* const names[] = {tr(L"Window"), tr(L"Full screen"), tr(L"Exclusive")};
    for (int n = 0; n < 3; ++n) {
        const bool chosen = full == std::to_string(n) || (full.empty() && n == 0);
        const RectF at(206 + n * 122.f, 217, 114, 30);
        pen.button("full" + std::to_string(n), names[n], at, chosen);
    }
    // What each number is of, or a window's size reads as all the resolution there is (the player's word).
    const std::string scale = read_setting(settings, "window", "scale");
    const int size = std::clamp(scale.empty() ? 3 : std::atoi(scale.c_str()), 1, 8);
    if (full.empty() || full == "0") {
        pen.text(tr(L"Window size"), RectF(44, 259, 160, 22), 14.5f, kText, true);
        pen.button("smaller", L"−", RectF(206, 255, 34, 30), false, size > 1, 17);
        pen.text(std::to_wstring(320 * size) + L" × " + std::to_wstring(224 * size), RectF(242, 255, 120, 30), 14, kText, false, 0, false, false, nullptr, true);
        pen.button("larger", L"+", RectF(364, 255, 34, 30), false, size < 8, 17);
        pen.text(tr(L"This is only the size of the window, which goes by whole times the game's own picture, 320 × 224 as in the arcade. To fill your screen at its own resolution, choose Full screen."),
                 RectF(44, 293, kWidth - 88, 36), 12.5f, kSoft, false, -1, true);
    } else {
        pen.text(tr(L"Resolution"), RectF(44, 259, 160, 22), 14.5f, kText, true);
        pen.text(sentence(tr(L"%1, your screen's own"), screen_size()), RectF(206, 259, 440, 22), 14.5f, kText);
        pen.text(tr(L"The picture fills your screen from top to bottom. The game draws at 320 × 224, as the arcade did, and that is made as large as your screen allows."),
                 RectF(44, 293, kWidth - 88, 36), 12.5f, kSoft, false, -1, true);
    }

    pen.box(RectF(28, 344, kWidth - 56, 116), 8, kCard);
    pen.text(tr(L"Add-ons"), RectF(44, 357, 200, 22), 14.5f, kText, true);
    pen.button("add_mod", tr(L"Add a .zip…"), RectF(kWidth - 44 - 140, 353, 140, 30), g.mods.empty());
    if (g.mods.empty()) {
        pen.text(tr(L"None. Without them it looks, sounds and plays as on the Game Boy Advance. The arcade's pictures, sounds and music come apart, in a .zip each."),
                 RectF(44, 391, kWidth - 88, 60), 13, kSoft, false, -1, true);
    }
    float y = 387;
    for (std::size_t n = 0; n < g.mods.size() && n < 3; ++n, y += 23) pen.check("mod:" + g.mods[n].name, g.mods[n].title, 46, y, 560, g.mods[n].on);

    pen.button("open", tr(L"Open the folder"), RectF(28, 474, 150, 34));
    pen.button("shortcut_now", tr(L"Shortcut on the desktop"), RectF(188, 474, 230, 34));
    pen.button("report", tr(L"Report a bug"), RectF(kWidth - 28 - 190, 474, 190, 34), g.broke);
}

constexpr std::size_t kMarksShown = 4, kMostNote = 600;

void draw_report(Pen& pen) {
    draw_head(pen, tr(L"Report a bug"));
    std::string key = read_setting(g.folder / L"game" / L"settings.ini", "debug", "bug_key");
    if (key.empty()) key = "F9";
    // Whoever has it only on a pad has it by the pad's name.
    if (key == "none") key = read_setting(g.folder / L"game" / L"settings.ini", "debug", "bug_pad");
    if (key.empty() || key == "none") key = "F9";
    pen.text(sentence(tr(L"While you play, press %1 as you see something wrong: the 10 seconds before are kept too. Press it again once it is over, and write what happened."), wide(key)),
             RectF(28, 88, kWidth - 56, 38), 13.5f, kText, false, -1, true);
    pen.box(RectF(28, 132, kWidth - 56, 136), 8, kCard);
    pen.text(tr(L"What you marked as you played"), RectF(44, 143, 500, 22), 14.5f, kText, true);
    if (g.marks.empty()) pen.text(tr(L"There is nothing marked yet. Once there is, it will be here."), RectF(44, 174, kWidth - 88, 40), 13, kSoft, false, -1, true);
    for (std::size_t n = 0; n < g.marks.size() && n < kMarksShown; ++n) {
        const Mark& mark = g.marks[n];
        const float y = 171 + static_cast<float>(n) * 23;
        const std::string id = "mark:" + std::to_string(n);
        const Color edge = n == g.mark ? kHot : Color(255, 112, 120, 138);
        pen.box(RectF(46, y + 2, 14, 14), 7, kField, &edge, 1.4f);
        if (n == g.mark) pen.box(RectF(50, y + 6, 6, 6), 3, kHot);
        const std::wstring what = mark.folder.empty() ? tr(L"The last game closed by itself") : mark.note.empty() ? tr(L"with no note") : mark.note;
        pen.text(wide(mark.when) + L"   " + what, RectF(68, y, kWidth - 68 - 44, 19), 13, n == g.mark || g.over == id ? kText : kSoft);
        pen.spot(id, RectF(42, y - 1, kWidth - 84, 21), true);
    }
    pen.box(RectF(28, 278, kWidth - 56, 128), 8, kCard);
    pen.text(tr(L"What happened?"), RectF(44, 288, 500, 22), 14.5f, kText, true);
    pen.box(RectF(44, 314, kWidth - 88, 80), 6, kField, &kLine);
    if (!g.marks.empty() && g.note.empty()) {
        pen.text(tr(L"Write it here: what you were doing and what went wrong."), RectF(54, 320, kWidth - 108, 68), 13, Color(255, 112, 120, 136), false, -1, true);
    }
    // The end of what is written, so that it is always seen.
    if (!g.note.empty()) {
        const std::size_t shown = std::min<std::size_t>(g.note.size(), 340);
        pen.text((shown < g.note.size() ? L"…" : L"") + g.note.substr(g.note.size() - shown) + L"|", RectF(54, 320, kWidth - 108, 72), 13, kText, false, -1, true);
    }
    if (g.reported) {
        pen.tick(30, 422, 12, kGood);
        pen.text(*kReportsAt ? tr(L"Report made. Send that file to the project's Discord.") : tr(L"Report made. Keep that file: it goes to the project's Discord, which is coming soon."), RectF(48, 418, kWidth - 76, 40), 13, kGood, false, -1, true);
    } else {
        pen.text(tr(L"It has the game at that moment, your settings, the game's log, and which Windows and graphics card you have. Nothing of the ROM nor your user's name, and nothing is sent by itself."),
                 RectF(28, 416, kWidth - 56, 38), 12.5f, kSoft, false, -1, true);
    }
    pen.button("back", tr(L"Back"), RectF(28, 474, 130, 36));
    // With no Discord yet, its button is there, says so and does nothing.
    pen.button("discord", *kReportsAt ? tr(L"Open Discord") : tr(L"Discord: coming soon"), RectF(168, 474, 210, 36), *kReportsAt && g.reported, *kReportsAt != 0);
    pen.button("make_report", tr(L"Make the report"), RectF(kWidth - 28 - 200, 474, 200, 36), !g.reported, !g.marks.empty(), 15);
}

void draw(Gdiplus::Graphics& to) {
    to.ScaleTransform(g.scale, g.scale);
    Pen pen(to);
    pen.box(RectF(0, 0, kWidth, kHeight), 0, kBack);
    pen.box(RectF(0, 0, kWidth, 4), 0, kHot);
    switch (g.page) {
        case Page::Files: draw_files(pen); break;
        case Page::Working: draw_working(pen); break;
        case Page::Broken: draw_broken(pen); break;
        case Page::Launcher: draw_launcher(pen); break;
        case Page::Report: draw_report(pen); break;
    }
}

void save_picture(const Path& file, float scale) {
    const float before = std::exchange(g.scale, scale);
    Gdiplus::Bitmap picture(static_cast<INT>(kWidth * scale), static_cast<INT>(kHeight * scale), PixelFormat32bppRGB);
    {
        Gdiplus::Graphics to(&picture);
        draw(to);
    }
    g.scale = before;
    static const CLSID kPng = {0x557CF406, 0x1A04, 0x11D3, {0x9A, 0x73, 0x00, 0x00, 0xF8, 0x1E, 0xF3, 0x2E}};
    picture.Save(file.c_str(), &kPng, nullptr);
}

// ---- Doing ----

void changed() { InvalidateRect(g.window, nullptr, FALSE); }

void say(const std::wstring& what, bool good) {
    g.banner = what;
    g.banner_good = good;
}

void take_rom(const Path& file) {
    g.rom_file = file;
    g.rom = check_rom(file);
}

void take_bios(const Path& file) {
    g.bios_file = file;
    g.bios = check_bios(file);
}

// The add-on's name if a zip is one, or nothing.
std::wstring mod_title(const Path& file) {
    try {
        const Zip zip(file);
        for (const ZipEntry& entry : zip.entries()) {
            if (entry.name != "mod.txt" || entry.size > 4096) continue;
            const Bytes bytes = zip.read(entry);
            return title_of(bytes, file.stem().wstring());
        }
    } catch (const Failed&) {
    }
    return {};
}

// An add-on for the installation to put in, once each.
void find_mod(const Path& file) {
    const std::wstring title = mod_title(file);
    if (title.empty()) throw Failed{tr(L"This .zip is no add-on of this game: it has no mod.txt.")};
    for (auto& [other, name] : g.found_mods) {
        if (name != title) continue;
        other = file;
        return;
    }
    g.found_mods.emplace_back(file, title);
}

// A folder with the game in it has the ROM and the BIOS too, for an update.
void take_folder(const Path& folder) {
    g.folder = folder;
    g.mods = mods_in(folder);
    if (!is_installed(folder)) return;
    std::error_code error;
    if (!g.rom.good && std::filesystem::exists(rom_of(folder), error)) take_rom(rom_of(folder));
    if (!g.bios.good && std::filesystem::exists(bios_of(folder), error)) take_bios(bios_of(folder));
}

// What is in the folder of this program, and nowhere else: the ROM, the BIOS and the add-ons, for whoever puts all together.
void look_beside() {
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(g.exe.parent_path(), error)) {
        if (!entry.is_regular_file(error)) continue;
        const Path& file = entry.path();
        std::wstring end = file.extension().wstring();
        for (wchar_t& letter : end) letter = static_cast<wchar_t>(std::towlower(letter));
        if (end != L".gba" && end != L".bin" && end != L".zip" && end != L".agb") continue;
        if (end == L".zip") {
            if (const std::wstring title = mod_title(file); !title.empty()) {
                g.found_mods.emplace_back(file, title);
                continue;
            }
        }
        if (!g.rom.good) {
            if (Checked rom = check_rom(file); rom.good) {
                g.rom_file = file;
                g.rom = std::move(rom);
                continue;
            }
        }
        if (!g.bios.good) {
            if (Checked bios = check_bios(file); bios.good) {
                g.bios_file = file;
                g.bios = std::move(bios);
            }
        }
    }
}

// One, or as many as wanted of the same folder.
std::vector<Path> choose_files(const wchar_t* title, const wchar_t* kinds, bool many) {
    std::vector<wchar_t> name(32768);
    OPENFILENAMEW ask{};
    ask.lStructSize = sizeof(ask);
    ask.hwndOwner = g.window;
    std::wstring filter = kinds;
    filter += L'\0' + std::wstring(kinds) + L'\0' + tr(L"All files") + L'\0' + L"*.*" + L'\0';
    ask.lpstrFilter = filter.c_str();
    ask.lpstrFile = name.data();
    ask.nMaxFile = static_cast<DWORD>(name.size());
    ask.lpstrTitle = title;
    ask.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | OFN_DONTADDTORECENT | (many ? OFN_ALLOWMULTISELECT | OFN_EXPLORER : 0u);
    std::vector<Path> chosen;
    if (!GetOpenFileNameW(&ask)) return chosen;
    // With more than one, the folder and then each name.
    const Path first(name.data());
    for (const wchar_t* at = name.data() + first.native().size() + 1; *at; at += std::wcslen(at) + 1) chosen.push_back(first / at);
    if (chosen.empty()) chosen.push_back(first);
    return chosen;
}

Path choose_file(const wchar_t* title, const wchar_t* kinds) {
    const std::vector<Path> chosen = choose_files(title, kinds, false);
    return chosen.empty() ? Path() : chosen.front();
}

Path choose_folder() {
    IFileOpenDialog* ask = nullptr;
    Path chosen;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&ask)))) return chosen;
    DWORD options = 0;
    ask->GetOptions(&options);
    ask->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    ask->SetTitle(tr(L"Where to install the game"));
    IShellItem* item = nullptr;
    if (SUCCEEDED(ask->Show(g.window)) && SUCCEEDED(ask->GetResult(&item))) {
        PWSTR path = nullptr;
        if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) chosen = path;
        CoTaskMemFree(path);
        item->Release();
    }
    ask->Release();
    return chosen;
}

Report report_here() {
    Report report;
    report.cancel = &g.cancel;
    report.at = [](Step step, double part, int left) {
        {
            const std::lock_guard lock(g.guard);
            g.step = step;
            g.part = part;
            g.left = left;
        }
        PostMessageW(g.window, kChanged, 0, 0);
    };
    report.log = [](const std::wstring& line) {
        const std::lock_guard lock(g.guard);
        g.log.push_back(line);
    };
    return report;
}

// Something long, in a thread of its own.
void work(bool only_mods, std::function<void(const Report&)> what) {
    if (g.worker.joinable()) g.worker.join();
    g.cancel = false;
    g.cancelled = false;
    g.only_mods = only_mods;
    g.wrong.clear();
    g.log.clear();
    g.step = only_mods ? Step::Mods : Step::Kit;
    g.part = 0;
    g.left = -1;
    g.working = true;
    g.page = Page::Working;
    g.worker = std::thread([what = std::move(what)] {
        std::wstring wrong;
        bool cancelled = false;
        try {
            what(report_here());
        } catch (const Failed& failed) {
            wrong = failed.says;
        } catch (const Cancelled&) {
            cancelled = true;
        } catch (const std::exception& error) {
            wrong = wide(error.what());
        }
        {
            const std::lock_guard lock(g.guard);
            g.wrong = wrong;
            g.cancelled = cancelled;
        }
        PostMessageW(g.window, kFinished, 0, 0);
    });
}

Path desktop() {
    PWSTR path = nullptr;
    Path folder;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &path))) folder = path;
    CoTaskMemFree(path);
    return folder;
}

void go_to_launcher() {
    g.page = Page::Launcher;
    g.mods = mods_in(g.folder);
    g.broke = last_game_broke(g.folder);
    if (g.broke && g.banner.empty()) say(tr(L"The last game closed by itself. You can report it."), false);
}

void choose_mark(std::size_t which) {
    g.mark = which;
    g.note = which < g.marks.size() ? g.marks[which].note : L"";
    g.reported = false;
}

void go_to_reports() {
    g.marks = marks_in(g.folder);
    g.page = Page::Report;
    choose_mark(0);
}

void report_now() {
    if (g.mark >= g.marks.size()) return;
    SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    const Path made = make_report(g.folder, g.marks[g.mark], g.note);
    g.reported = true;
    if (g.hidden) return;
    // Its folder, with it chosen, to drag it from there.
    if (const auto item = ILCreateFromPathW(made.c_str())) {
        SHOpenFolderAndSelectItems(item, 0, nullptr, 0);
        ILFree(item);
    }
}

void start_install() {
    if (!g.rom.good || !g.bios.good || g.working) return;
    Order order{g.exe, g.rom.bytes, g.bios.bytes, g.folder, g.jobs};
    std::vector<Path> mods;
    if (g.take_mods) {
        for (const auto& [file, title] : g.found_mods) mods.push_back(file);
    }
    work(false, [order = std::move(order), mods, shortcut = g.shortcut && !g.hidden](const Report& report) {
        install(order, report);
        for (const Path& mod : mods) install_mod(mod, order.folder, report);
        if (shortcut) make_shortcut(order.folder, desktop() / (std::wstring(kName) + L".lnk"));
        write_setting(order.folder / L"game" / L"launcher.ini", "launcher", "language", language().code);
    });
}

void finished() {
    if (g.worker.joinable()) g.worker.join();
    g.working = false;
    if (!g.wrong.empty()) {
        g.page = Page::Broken;
    } else if (g.cancelled) {
        g.page = is_installed(g.exe.parent_path()) ? Page::Launcher : Page::Files;
    } else {
        say(g.only_mods ? tr(L"Added") : tr(L"Installed and tried"), true);
        go_to_launcher();
    }
    if (g.taskbar) g.taskbar->SetProgressState(g.window, TBPF_NOPROGRESS);
    if (!g.hidden && GetForegroundWindow() != g.window) {
        FLASHWINFO flash{sizeof(FLASHWINFO), g.window, FLASHW_TRAY | FLASHW_TIMERNOFG, 3, 0};
        FlashWindowEx(&flash);
    }
}

void add_mods(const std::vector<Path>& files) {
    work(true, [files, folder = g.folder](const Report& report) {
        for (const Path& file : files) install_mod(file, folder, report);
    });
}

void act(const std::string& id);

// The list of languages, under its button.
void choose_language() {
    const HMENU menu = CreatePopupMenu();
    for (std::size_t n = 0; n < languages().size(); ++n) AppendMenuW(menu, MF_STRING | (languages()[n].code == language().code ? MF_CHECKED : 0u), n + 1, languages()[n].name.c_str());
    POINT place{static_cast<LONG>((kWidth - 28) * g.scale), static_cast<LONG>(60 * g.scale)};
    ClientToScreen(g.window, &place);
    const int chosen = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTALIGN | TPM_NONOTIFY, place.x, place.y, 0, g.window, nullptr);
    DestroyMenu(menu);
    if (chosen > 0) act("language:" + languages()[static_cast<std::size_t>(chosen) - 1].code);
}

// One of a page's buttons.
void act(const std::string& id) {
    const Path settings = g.folder / L"game" / L"settings.ini";
    try {
        if (id == "language") {
            choose_language();
        } else if (id.compare(0, 9, "language:") == 0) {
            set_language(id.substr(9));
            if (g.rom_file != Path()) take_rom(g.rom_file);
            if (g.bios_file != Path()) take_bios(g.bios_file);
            for (auto& [file, title] : g.found_mods) title = mod_title(file);
            g.banner.clear();
            if (g.page == Page::Launcher) {
                write_setting(g.folder / L"game" / L"launcher.ini", "launcher", "language", language().code);
                g.mods = mods_in(g.folder);
            }
        } else if (id == "rom") {
            const Path file = choose_file(tr(L"Choose the ROM of Metal Slug Advance"), L"*.gba;*.agb;*.zip;*.bin");
            if (!file.empty()) take_rom(file);
        } else if (id == "bios") {
            const Path file = choose_file(tr(L"Choose the Game Boy Advance's BIOS"), L"*.bin;*.rom;*.zip");
            if (!file.empty()) take_bios(file);
        } else if (id == "folder") {
            const Path folder = choose_folder();
            if (!folder.empty()) take_folder(folder_for(folder));
        } else if (id == "more_mods") {
            for (const Path& file : choose_files(tr(L"Choose the add-on's .zip"), L"*.zip", true)) find_mod(file);
            g.take_mods = true;
        } else if (id == "shortcut") {
            g.shortcut = !g.shortcut;
        } else if (id == "take_mods") {
            g.take_mods = !g.take_mods;
        } else if (id == "install") {
            start_install();
        } else if (id == "cancel") {
            g.cancel = true;
        } else if (id == "back") {
            g.page = is_installed(g.exe.parent_path()) || g.only_mods || g.page == Page::Report ? Page::Launcher : Page::Files;
            g.banner.clear();
        } else if (id == "report") {
            go_to_reports();
        } else if (id.compare(0, 5, "mark:") == 0) {
            choose_mark(static_cast<std::size_t>(std::atoi(id.c_str() + 5)));
        } else if (id == "make_report") {
            report_now();
        } else if (id == "discord") {
            ShellExecuteW(g.window, L"open", kReportsAt, nullptr, nullptr, SW_SHOWNORMAL);
        } else if (id == "copy") {
            std::wstring text = g.wrong + L"\r\n\r\n";
            for (const std::wstring& line : g.log) text += line + L"\r\n";
            if (OpenClipboard(g.window)) {
                EmptyClipboard();
                if (const HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t))) {
                    std::copy(text.c_str(), text.c_str() + text.size() + 1, static_cast<wchar_t*>(GlobalLock(memory)));
                    GlobalUnlock(memory);
                    SetClipboardData(CF_UNICODETEXT, memory);
                }
                CloseClipboard();
            }
        } else if (id == "play") {
            g.game = play(g.folder);
            g.game_since = GetTickCount64();
            say(tr(L"Opening the game…"), true);
            SetTimer(g.window, 2, 200, nullptr);
        } else if (id.compare(0, 4, "full") == 0) {
            write_setting(settings, "window", "fullscreen", id.substr(4));
        } else if (id == "smaller" || id == "larger") {
            const std::string scale = read_setting(settings, "window", "scale");
            write_setting(settings, "window", "scale", std::to_string(std::clamp((scale.empty() ? 3 : std::atoi(scale.c_str())) + (id == "larger" ? 1 : -1), 1, 8)));
        } else if (id == "add_mod") {
            if (const std::vector<Path> files = choose_files(tr(L"Choose the add-on's .zip"), L"*.zip", true); !files.empty()) add_mods(files);
        } else if (id.compare(0, 4, "mod:") == 0) {
            for (Mod& mod : g.mods) {
                if (mod.name != id.substr(4)) continue;
                mod.on = !mod.on;
                write_setting(settings, "mods", mod.name, mod.on ? "1" : "0");
            }
        } else if (id == "open") {
            ShellExecuteW(g.window, L"open", g.folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        } else if (id == "shortcut_now") {
            make_shortcut(g.folder, desktop() / (std::wstring(kName) + L".lnk"));
            say(tr(L"Shortcut made"), true);
        }
    } catch (const Failed& failed) {
        g.wrong = failed.says;
        g.only_mods = g.page == Page::Launcher;
        g.page = Page::Broken;
    }
    changed();
}

// The game was started: once it has been there for a while this window goes, and if it ended at once its last words are shown.
void watch_game() {
    if (!g.game) return;
    DWORD code = 0;
    const bool ended = WaitForSingleObject(g.game, 0) == WAIT_OBJECT_0;
    if (!ended && GetTickCount64() - g.game_since < 2500) return;
    KillTimer(g.window, 2);
    GetExitCodeProcess(g.game, &code);
    CloseHandle(g.game);
    g.game = nullptr;
    if (!ended) {
        DestroyWindow(g.window);
        return;
    }
    g.banner.clear();
    if (code != 0) {
        const Bytes bytes = read_whole(g.folder / L"game" / L"last_session.txt");
        std::string text(bytes.begin(), bytes.end());
        if (text.size() > 700) text = "..." + text.substr(text.size() - 700);
        g.wrong = std::wstring(tr(L"The game closed as it started.")) + L"\n\n" + wide(text);
        g.only_mods = true;
        g.page = Page::Broken;
    }
    changed();
}

void dropped(HDROP drop) {
    const UINT many = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
    std::vector<Path> mods;
    for (UINT n = 0; n < many && !g.working; ++n) {
        wchar_t name[4096];
        if (!DragQueryFileW(drop, n, name, 4096)) continue;
        const Path file(name);
        if (g.page == Page::Launcher) {
            mods.push_back(file);
            continue;
        }
        if (g.page != Page::Files) break;
        if (const std::wstring title = file.extension() == L".zip" ? mod_title(file) : L""; !title.empty()) {
            find_mod(file);
            continue;
        }
        Checked bios = check_bios(file);
        if (bios.good || bios.bytes.size() == 16384) {
            g.bios_file = file;
            g.bios = std::move(bios);
        } else {
            take_rom(file);
        }
    }
    DragFinish(drop);
    if (!mods.empty()) add_mods(mods);
    changed();
}

const Spot* spot_at(int x, int y) {
    for (auto one = g.spots.rbegin(); one != g.spots.rend(); ++one) {
        if (one->on && one->box.Contains(static_cast<float>(x) / g.scale, static_cast<float>(y) / g.scale)) return &*one;
    }
    return nullptr;
}

void move_focus(int way) {
    std::vector<std::string> ids;
    for (const Spot& one : g.spots) {
        if (one.on) ids.push_back(one.id);
    }
    if (ids.empty()) return;
    const auto found = std::find(ids.begin(), ids.end(), g.focus);
    const int many = static_cast<int>(ids.size());
    const int at = found == ids.end() ? (way > 0 ? -1 : many) : static_cast<int>(found - ids.begin());
    g.focus = ids[static_cast<std::size_t>((at + way + many) % many)];
    g.by_keys = true;
    changed();
}

LRESULT CALLBACK window_step(HWND window, UINT message, WPARAM first, LPARAM second) {
    switch (message) {
        case WM_PAINT: {
            PAINTSTRUCT paint;
            const HDC to = BeginPaint(window, &paint);
            RECT area;
            GetClientRect(window, &area);
            const HDC memory = CreateCompatibleDC(to);
            const HBITMAP picture = CreateCompatibleBitmap(to, area.right, area.bottom);
            const HGDIOBJ before = SelectObject(memory, picture);
            {
                Gdiplus::Graphics on(memory);
                draw(on);
            }
            BitBlt(to, 0, 0, area.right, area.bottom, memory, 0, 0, SRCCOPY);
            SelectObject(memory, before);
            DeleteObject(picture);
            DeleteDC(memory);
            EndPaint(window, &paint);
            return 0;
        }
        case WM_ERASEBKGND: return 1;
        case kChanged:
            if (g.taskbar) g.taskbar->SetProgressValue(window, static_cast<ULONGLONG>(whole_part(g.step, g.part) * 1000), 1000);
            changed();
            return 0;
        case kFinished:
            finished();
            changed();
            return 0;
        case WM_MOUSEMOVE: {
            const Spot* on = spot_at(GET_X_LPARAM(second), GET_Y_LPARAM(second));
            const std::string id = on ? on->id : std::string();
            if (id != g.over) {
                g.over = id;
                changed();
            }
            TRACKMOUSEEVENT track{sizeof(TRACKMOUSEEVENT), TME_LEAVE, window, 0};
            TrackMouseEvent(&track);
            return 0;
        }
        case WM_MOUSELEAVE:
            g.over.clear();
            changed();
            return 0;
        case WM_SETCURSOR:
            if (LOWORD(second) == HTCLIENT) {
                SetCursor(LoadCursorW(nullptr, g.over.empty() ? IDC_ARROW : IDC_HAND));
                return TRUE;
            }
            break;
        case WM_LBUTTONDOWN:
            g.by_keys = false;
            g.pressed = g.over;
            SetCapture(window);
            return 0;
        case WM_LBUTTONUP: {
            ReleaseCapture();
            const Spot* on = spot_at(GET_X_LPARAM(second), GET_Y_LPARAM(second));
            const std::string id = on ? on->id : std::string();
            if (!id.empty() && id == g.pressed) act(id);
            g.pressed.clear();
            return 0;
        }
        case WM_KEYDOWN:
            if (first == VK_TAB) move_focus(GetKeyState(VK_SHIFT) < 0 ? -1 : 1);
            else if (first == VK_DOWN || first == VK_RIGHT) move_focus(1);
            else if (first == VK_UP || first == VK_LEFT) move_focus(-1);
            else if (first == VK_RETURN || first == VK_SPACE) {
                if (g.by_keys && std::any_of(g.spots.begin(), g.spots.end(), [](const Spot& one) { return one.on && one.id == g.focus; })) act(std::string(g.focus));
                else if (g.page == Page::Launcher && first == VK_RETURN) act("play");
            }
            return 0;
        case WM_CHAR:
            // What is written of a bug, with no need to click anywhere first.
            if (g.page != Page::Report || g.marks.empty() || (g.by_keys && (first == L' ' || first < 8))) return 0;
            if (g.by_keys && first != L'\r' && first != L'\t') g.by_keys = false;
            if (first == VK_BACK) {
                if (!g.note.empty()) g.note.pop_back();
                if (!g.note.empty() && IS_HIGH_SURROGATE(g.note.back())) g.note.pop_back();
            } else if (first == 0x16 && OpenClipboard(window)) {
                if (const HANDLE data = GetClipboardData(CF_UNICODETEXT)) {
                    if (const auto text = static_cast<const wchar_t*>(GlobalLock(data))) {
                        for (const wchar_t* at = text; *at && g.note.size() < kMostNote; ++at) g.note += *at < L' ' ? L' ' : *at;
                        GlobalUnlock(data);
                    }
                }
                CloseClipboard();
            } else if (first >= L' ' && first != 0x7F && g.note.size() < kMostNote) {
                g.note += static_cast<wchar_t>(first);
            }
            g.reported = false;
            changed();
            return 0;
        case WM_TIMER:
            if (first == 2) watch_game();
            return 0;
        case WM_DROPFILES:
            dropped(reinterpret_cast<HDROP>(first));
            return 0;
        case WM_DPICHANGED: {
            g.scale = static_cast<float>(HIWORD(first)) / 96;
            const RECT* where = reinterpret_cast<const RECT*>(second);
            SetWindowPos(window, nullptr, where->left, where->top, where->right - where->left, where->bottom - where->top, SWP_NOZORDER | SWP_NOACTIVATE);
            changed();
            return 0;
        }
        case WM_CLOSE:
            if (g.working) {
                if (MessageBoxW(window, tr(L"Cancel the installation?"), kName, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return 0;
                g.cancel = true;
                if (g.worker.joinable()) g.worker.join();
                g.working = false;
            }
            DestroyWindow(window);
            return 0;
        case WM_DESTROY: PostQuitMessage(0); return 0;
        default: break;
    }
    return DefWindowProcW(window, message, first, second);
}

void pump() {
    MSG message;
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

// For tests, with no window shown: "rom=PATH;bios=PATH;folder=PATH;install;at=0.5;picture=NAME.png;wait;..." as somebody would do it.
int run_script(const std::wstring& script) {
    std::size_t at = 0;
    while (at < script.size()) {
        const std::size_t end = std::min(script.find(L';', at), script.size());
        const std::wstring one = script.substr(at, end - at);
        at = end + 1;
        const std::size_t equals = one.find(L'=');
        const std::wstring what = one.substr(0, equals), with = equals == std::wstring::npos ? L"" : one.substr(equals + 1);
        if (what == L"rom") take_rom(with);
        else if (what == L"bios") take_bios(with);
        else if (what == L"folder") take_folder(folder_for(Path(with).make_preferred()));
        else if (what == L"say") {
            const Path file(with);
            Bytes before = read_whole(file);
            std::string text(before.begin(), before.end());
            text += narrow(g.rom.says + L" | " + g.bios.says + L" | " + g.wrong + L" | " + g.banner) + "\n";
            for (const std::wstring& line : g.log) text += "    " + narrow(line) + "\n";
            write_whole(file, text.data(), text.size());
        }
        else if (what == L"jobs") g.jobs = _wtoi(with.c_str());
        else if (what == L"mod") find_mod(with);
        else if (what == L"add") add_mods({with});
        else if (what == L"note") for (const wchar_t letter : with) SendMessageW(g.window, WM_CHAR, letter, 0);
        else if (what == L"focus") g.focus = narrow(with), g.by_keys = !with.empty();
        else if (what == L"picture") save_picture(with, 1.5f);
        else if (what == L"seconds") {
            const std::uint64_t until = GetTickCount64() + static_cast<std::uint64_t>(_wtof(with.c_str()) * 1000);
            while (GetTickCount64() < until) pump(), Sleep(20);
        } else if (what == L"wait") {
            while (g.working) pump(), Sleep(20);
        } else act(narrow(what));
        pump();
    }
    if (g.wrong.empty()) return 0;
    write_whole(g.exe.parent_path() / L"script-wrong.txt", narrow(g.wrong).data(), narrow(g.wrong).size());
    return 1;
}

}  // namespace

int run(HINSTANCE instance) {
    wchar_t name[4096];
    GetModuleFileNameW(nullptr, name, 4096);
    g.exe = name;
    use_language_of_windows();
    int many = 0;
    wchar_t** words = CommandLineToArgvW(GetCommandLineW(), &many);
    std::wstring script;
    for (int n = 1; n + 1 < many; ++n) {
        if (std::wstring(words[n]) == L"--script") script = words[++n];
    }
    LocalFree(words);
    g.hidden = g_testing = !script.empty();

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    ULONG_PTR token = 0;
    const Gdiplus::GdiplusStartupInput input;
    Gdiplus::GdiplusStartup(&token, &input, nullptr);

    if (is_installed(g.exe.parent_path())) {
        g.folder = g.exe.parent_path();
        if (const std::string chosen = read_setting(g.folder / L"game" / L"launcher.ini", "launcher", "language"); !chosen.empty()) set_language(chosen);
        go_to_launcher();
    } else {
        look_beside();
        // The game may be there already, and then this is an update. Not in a test, which would find the player's.
        const Path there = g.hidden ? Path() : installed_game();
        take_folder(there.empty() ? proposed_folder() : there);
    }

    WNDCLASSEXW kind{};
    kind.cbSize = sizeof(kind);
    kind.lpfnWndProc = window_step;
    kind.hInstance = instance;
    kind.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    kind.hIconSm = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0));
    kind.lpszClassName = L"SlugExtraAdvanceSetup";
    RegisterClassExW(&kind);
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    g.window = CreateWindowExW(0, kind.lpszClassName, kName, style, CW_USEDEFAULT, CW_USEDEFAULT, 100, 100, nullptr, nullptr, instance, nullptr);
    g.scale = static_cast<float>(GetDpiForWindow(g.window)) / 96;
    RECT area{0, 0, static_cast<LONG>(std::lround(kWidth * g.scale)), static_cast<LONG>(std::lround(kHeight * g.scale))};
    AdjustWindowRectExForDpi(&area, style, FALSE, 0, GetDpiForWindow(g.window));
    MONITORINFO monitor{};
    monitor.cbSize = sizeof(monitor);
    GetMonitorInfoW(MonitorFromWindow(g.window, MONITOR_DEFAULTTONEAREST), &monitor);
    const int width = area.right - area.left, height = area.bottom - area.top;
    SetWindowPos(g.window, nullptr, (monitor.rcWork.left + monitor.rcWork.right - width) / 2, (monitor.rcWork.top + monitor.rcWork.bottom - height) / 2, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
    const BOOL dark = TRUE;
    DwmSetWindowAttribute(g.window, 20, &dark, sizeof(dark));
    DragAcceptFiles(g.window, TRUE);

    int result = 0;
    if (g.hidden) {
        result = run_script(script);
    } else {
        CoCreateInstance(CLSID_TaskbarList, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&g.taskbar));
        ShowWindow(g.window, SW_SHOWNORMAL);
        MSG message;
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if (g.taskbar) g.taskbar->Release();
    }
    if (g.worker.joinable()) g.worker.join();
    Gdiplus::GdiplusShutdown(token);
    CoUninitialize();
    return result;
}

}  // namespace setup

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) { return setup::run(instance); }
