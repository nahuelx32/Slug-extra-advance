// The report's .zip has report.txt, the settings, the keys, the game's log if it is of that moment, and game.sea: the game's states and the buttons that were pressed, packed by
// what they have in common with the ROM and with each other. The states have pieces of the ROM, as the pictures in video memory: those go as places of it, so the file has nothing
// of the game, and only opens with the ROM (tools/report.py).
//
// game.sea: "SEA1", how many files, then for each its name (u16 and letters), size and CRC-32, all u32 but where said; then one stream for all the files in a row, of turns of
// letters as they are (how many, and them) and a copy (how many, 0 at the end, and from where). Numbers go in 7 bits a byte, the lowest first. A copy is from the ROM, the BIOS and
// what is unpacked already, in a row, and its place goes as how far it is from where the last copy would go on, twice that, or less one if it is before.
#include "report.h"

#include <windows.h>
#include <shlobj.h>

#include <algorithm>
#include <cwctype>
#include <sstream>

#include "zip.h"

#ifndef SETUP_VERSION
#define SETUP_VERSION "?"
#endif

namespace setup {
namespace {

namespace fs = std::filesystem;

struct Piece {
    std::string name;
    Bytes bytes;
};

constexpr std::size_t kMostSegments = 12, kLastSegments = 3;

void number(Bytes* out, std::uint64_t value) {
    for (; value >= 0x80; value >>= 7) out->push_back(static_cast<std::uint8_t>(value | 0x80));
    out->push_back(static_cast<std::uint8_t>(value));
}

void u32(Bytes* out, std::uint32_t value) {
    for (int n = 0; n < 4; ++n) out->push_back(static_cast<std::uint8_t>(value >> (8 * n)));
}

void u16(Bytes* out, std::uint32_t value) {
    out->push_back(static_cast<std::uint8_t>(value));
    out->push_back(static_cast<std::uint8_t>(value >> 8));
}

// The stream of game.sea. Places are found by a table of the 8 bytes that start at each one, and a chain of the places before with the same.
Bytes pack(const Bytes& known, const Bytes& fresh) {
    constexpr std::size_t kLeast = 12, kSeen = 8, kTable = 1u << 21;
    constexpr int kTries = 24;
    Bytes all = known;
    all.insert(all.end(), fresh.begin(), fresh.end());
    const std::size_t end = all.size();
    std::vector<std::int32_t> newest(kTable, -1), before(end, -1);
    const auto slot = [&](std::size_t at) {
        std::uint64_t value;
        std::copy_n(all.data() + at, kSeen, reinterpret_cast<std::uint8_t*>(&value));
        return static_cast<std::size_t>(value * 0x9E3779B97F4A7C15ull >> 43);
    };
    const auto learn = [&](std::size_t at) {
        if (at + kSeen > end) return;
        const std::size_t to = slot(at);
        before[at] = newest[to];
        newest[to] = static_cast<std::int32_t>(at);
    };
    const auto same = [&](std::size_t from, std::size_t at) {
        std::size_t length = 0;
        while (at + length < end && all[from + length] == all[at + length]) ++length;
        return length;
    };
    for (std::size_t at = 0; at < known.size(); ++at) learn(at);
    Bytes out;
    std::size_t at = known.size(), letters = at, goes_on = 0;
    while (at < end) {
        std::size_t best = 0, from = 0;
        // Most copies go on where the last one left, as a state is nearly the one before.
        if (const std::size_t next = goes_on + (at - letters); next < at) best = same(next, at), from = next;
        if (best < 64 && at + kSeen <= end) {
            std::int32_t one = newest[slot(at)];
            for (int tries = 0; one >= 0 && tries < kTries; ++tries, one = before[static_cast<std::size_t>(one)]) {
                if (const std::size_t length = same(static_cast<std::size_t>(one), at); length > best + 3) best = length, from = static_cast<std::size_t>(one);
            }
        }
        if (best < kLeast) {
            learn(at++);
            continue;
        }
        number(&out, at - letters);
        out.insert(out.end(), all.begin() + static_cast<std::ptrdiff_t>(letters), all.begin() + static_cast<std::ptrdiff_t>(at));
        number(&out, best);
        const std::int64_t away = static_cast<std::int64_t>(from) - static_cast<std::int64_t>(goes_on + (at - letters));
        number(&out, away >= 0 ? static_cast<std::uint64_t>(away) * 2 : static_cast<std::uint64_t>(-away) * 2 - 1);
        goes_on = from + best;
        for (std::size_t n = 0; n < best; ++n) learn(at + n);
        letters = at += best;
    }
    number(&out, end - letters);
    out.insert(out.end(), all.begin() + static_cast<std::ptrdiff_t>(letters), all.end());
    number(&out, 0);
    return out;
}

Bytes sea(const Bytes& known, const std::vector<Piece>& pieces) {
    Bytes out{'S', 'E', 'A', '1'}, fresh;
    u32(&out, static_cast<std::uint32_t>(pieces.size()));
    for (const Piece& piece : pieces) {
        u16(&out, static_cast<std::uint32_t>(piece.name.size()));
        out.insert(out.end(), piece.name.begin(), piece.name.end());
        u32(&out, static_cast<std::uint32_t>(piece.bytes.size()));
        u32(&out, crc_of(piece.bytes));
        fresh.insert(fresh.end(), piece.bytes.begin(), piece.bytes.end());
    }
    const Bytes stream = pack(known, fresh);
    out.insert(out.end(), stream.begin(), stream.end());
    return out;
}

// A .zip with its files as they are.
Bytes zip_of(const std::vector<Piece>& pieces) {
    SYSTEMTIME now;
    GetLocalTime(&now);
    const std::uint32_t date = static_cast<std::uint32_t>((now.wYear - 1980) << 9 | now.wMonth << 5 | now.wDay), time = static_cast<std::uint32_t>(now.wHour << 11 | now.wMinute << 5 | now.wSecond / 2);
    Bytes out, list;
    for (const Piece& piece : pieces) {
        const std::uint32_t at = static_cast<std::uint32_t>(out.size()), size = static_cast<std::uint32_t>(piece.bytes.size()), sum = crc_of(piece.bytes);
        const auto common = [&](Bytes* to) {
            u16(to, 20), u16(to, 0x0800), u16(to, 0), u16(to, time), u16(to, date), u32(to, sum), u32(to, size), u32(to, size);
            u16(to, static_cast<std::uint32_t>(piece.name.size())), u16(to, 0);
        };
        u32(&out, 0x04034B50), common(&out);
        out.insert(out.end(), piece.name.begin(), piece.name.end());
        out.insert(out.end(), piece.bytes.begin(), piece.bytes.end());
        u32(&list, 0x02014B50), u16(&list, 20), common(&list);
        u16(&list, 0), u16(&list, 0), u16(&list, 0), u32(&list, 0), u32(&list, at);
        list.insert(list.end(), piece.name.begin(), piece.name.end());
    }
    const std::uint32_t at = static_cast<std::uint32_t>(out.size()), many = static_cast<std::uint32_t>(pieces.size());
    out.insert(out.end(), list.begin(), list.end());
    u32(&out, 0x06054B50), u16(&out, 0), u16(&out, 0), u16(&out, many), u16(&out, many), u32(&out, static_cast<std::uint32_t>(list.size())), u32(&out, at), u16(&out, 0);
    return out;
}

std::string text_of(const Path& file) {
    const Bytes bytes = read_whole(file);
    return std::string(bytes.begin(), bytes.end());
}

void put_out(std::string* text, const std::string& what, const std::string& in_place) {
    if (what.size() < 3) return;
    const auto alike = [](char one, char other) { return std::tolower(static_cast<unsigned char>(one)) == std::tolower(static_cast<unsigned char>(other)); };
    for (auto at = text->begin();;) {
        at = std::search(at, text->end(), what.begin(), what.end(), alike);
        if (at == text->end()) return;
        const std::ptrdiff_t place = at - text->begin();
        text->replace(static_cast<std::size_t>(place), what.size(), in_place);
        at = text->begin() + place + static_cast<std::ptrdiff_t>(in_place.size());
    }
}

// A text with no name of whoever uses this PC: neither the folder of the game, which may have one, nor their own, in any of the ways a path is written, nor the names alone.
std::string without_names(std::string text, const Path& folder) {
    std::vector<std::pair<std::wstring, std::string>> names = {{folder.wstring(), "<game>"}};
    PWSTR home = nullptr;
    Path mine;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Profile, 0, nullptr, &home))) mine = home;
    CoTaskMemFree(home);
    wchar_t name[256] = L"";
    if (!mine.empty()) {
        names.emplace_back(mine.wstring(), "<user>");
        if (GetShortPathNameW(mine.c_str(), name, 256) > 0) names.emplace_back(name, "<user>");
        names.emplace_back(L"\\" + mine.filename().wstring() + L"\\", "\\<user>\\");
        names.emplace_back(L"/" + mine.filename().wstring() + L"/", "/<user>/");
    }
    for (const wchar_t* variable : {L"USERNAME", L"COMPUTERNAME"}) {
        name[0] = 0;
        if (GetEnvironmentVariableW(variable, name, 256) > 0) names.emplace_back(name, "<user>");
    }
    for (auto [what, in_place] : names) {
        put_out(&text, narrow(what), in_place);
        std::replace(what.begin(), what.end(), L'\\', L'/');
        put_out(&text, narrow(what), in_place);
    }
    return text;
}

Path replays_of(const Path& folder) { return folder / L"game" / L"diagnostics" / L"replays"; }

// All the segments of the recordings, by name, which is by age inside of a session: <game>-<date>-<time>-<process>-<segment, 6 digits>.replay.
std::vector<std::wstring> segments_in(const Path& folder) {
    std::vector<std::wstring> names;
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(replays_of(folder), error)) {
        if (entry.path().extension() == L".replay" && entry.path().stem().wstring().size() > 7) names.push_back(entry.path().filename().wstring());
    }
    std::sort(names.begin(), names.end());
    return names;
}

std::wstring session_of(const std::wstring& segment) { return segment.substr(0, segment.size() - 14); }  // Less "-000001.replay".

// The recording's lines of buttons and what comes before them: the sums of each picture, which are most of it, do not go.
Bytes buttons_of(const Path& file) {
    std::istringstream lines(text_of(file));
    std::string out;
    for (std::string line; std::getline(lines, line);) {
        if (line.rfind("H ", 0) != 0) out += line + "\n";
    }
    return Bytes(out.begin(), out.end());
}

std::string this_pc() {
    std::string text;
    OSVERSIONINFOW version{};
    version.dwOSVersionInfoSize = sizeof(version);
    const auto real = reinterpret_cast<LONG(WINAPI*)(OSVERSIONINFOW*)>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion")));
    if (real && real(&version) == 0) {
        text += "windows " + std::to_string(version.dwMajorVersion) + "." + std::to_string(version.dwMinorVersion) + "." + std::to_string(version.dwBuildNumber) + "\n";
    }
    DISPLAY_DEVICEW device{};
    device.cb = sizeof(device);
    for (DWORD n = 0; EnumDisplayDevicesW(nullptr, n, &device, 0); ++n) {
        DEVMODEW mode{};
        mode.dmSize = sizeof(mode);
        if (!(device.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP) || !EnumDisplaySettingsW(device.DeviceName, ENUM_CURRENT_SETTINGS, &mode)) continue;
        text += "screen " + std::to_string(mode.dmPelsWidth) + "x" + std::to_string(mode.dmPelsHeight) + " at " + std::to_string(mode.dmDisplayFrequency) + " Hz, " + narrow(device.DeviceString) + "\n";
    }
    SYSTEM_INFO system{};
    GetSystemInfo(&system);
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    GlobalMemoryStatusEx(&memory);
    return text + "processors " + std::to_string(system.dwNumberOfProcessors) + ", memory " + std::to_string((memory.ullTotalPhys + (1ull << 29)) >> 30) + " GB\n";
}

bool runs_now(const Path& exe) {
    const HANDLE file = CreateFileW(exe.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return true;
    CloseHandle(file);
    return false;
}

std::string time_of(const Path& file) {
    WIN32_FILE_ATTRIBUTE_DATA about{};
    SYSTEMTIME far_time{}, time{};
    if (!GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &about) || !FileTimeToSystemTime(&about.ftLastWriteTime, &far_time) || !SystemTimeToTzSpecificLocalTime(nullptr, &far_time, &time)) return "?";
    char text[32];
    std::snprintf(text, sizeof(text), "%04d-%02d-%02d %02d:%02d", time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute);
    return text;
}

}  // namespace

bool last_game_broke(const Path& folder) {
    const Path said = folder / L"game" / L"last_session.txt";
    const std::string text = text_of(said);
    // The last thing that a game writes as it ends.
    return !text.empty() && text.find("self_heal_coverage=", text.size() > 4096 ? text.size() - 4096 : 0) == std::string::npos && !segments_in(folder).empty() && !runs_now(folder / kGameExe);
}

std::vector<Mark> marks_in(const Path& folder) {
    std::vector<Mark> marks;
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(folder / L"game" / L"diagnostics" / L"bugs", error)) {
        std::istringstream lines(text_of(entry.path() / L"mark.txt"));
        Mark mark{entry.path(), "", L""};
        for (std::string line; std::getline(lines, line);) {
            if (line.rfind("start ", 0) == 0 && line.size() >= 22) mark.when = line.substr(6, 16);
            if (line.rfind("note ", 0) == 0) mark.note = wide(line.substr(5));
        }
        if (!mark.when.empty()) marks.push_back(std::move(mark));
    }
    std::sort(marks.begin(), marks.end(), [](const Mark& one, const Mark& other) { return one.folder.filename() > other.folder.filename(); });
    if (last_game_broke(folder)) marks.insert(marks.begin(), Mark{Path(), time_of(folder / L"game" / L"last_session.txt"), L""});
    return marks;
}

Path make_report(const Path& folder, const Mark& mark, const std::wstring& note) {
    std::error_code error;
    std::vector<Piece> states;
    std::vector<std::wstring> segments = segments_in(folder), wanted;
    std::string about = text_of(mark.folder / L"mark.txt"), name = "game-" + mark.when;
    if (mark.folder.empty()) {
        // The end of the newest recording, by its time, as two games' names may not be in order.
        const auto newest = std::max_element(segments.begin(), segments.end(), [&](const std::wstring& one, const std::wstring& other) {
            return fs::last_write_time(replays_of(folder) / one, error) < fs::last_write_time(replays_of(folder) / other, error);
        });
        about.clear();
        for (auto one = newest; newest != segments.end() && wanted.size() < kLastSegments && session_of(*one) == session_of(*newest); --one) {
            wanted.push_back(*one);
            if (one == segments.begin()) break;
        }
        std::replace_if(name.begin(), name.end(), [](char letter) { return letter == ' ' || letter == ':'; }, '-');
    } else {
        name = narrow(mark.folder.filename().wstring());
        std::vector<Path> files;
        for (const auto& entry : fs::directory_iterator(mark.folder, error)) {
            if (entry.path().extension() == L".state") files.push_back(entry.path());
        }
        const auto frame_of = [](const Path& file) { return std::wcstoull(file.stem().c_str() + std::min<std::size_t>(6, file.stem().native().size()), nullptr, 10); };
        std::sort(files.begin(), files.end(), [&](const Path& one, const Path& other) { return frame_of(one) < frame_of(other); });
        for (const Path& file : files) states.push_back({narrow(file.filename().wstring()), read_whole(file)});
        // From the segment where it starts to the one where it ends.
        std::wstring first, last;
        std::istringstream lines(about);
        for (std::string line; std::getline(lines, line);) {
            if (line.rfind("  segment ", 0) != 0) continue;
            last = wide(line.substr(10));
            while (!last.empty() && std::iswspace(last.back())) last.pop_back();
            if (first.empty()) first = last;
        }
        for (const std::wstring& one : segments) {
            if (!first.empty() && one >= first && one <= last && wanted.size() < kMostSegments && session_of(one) == session_of(first)) wanted.push_back(one);
        }
    }
    std::sort(wanted.begin(), wanted.end());
    bool of_the_last_game = mark.folder.empty();
    for (const std::wstring& one : wanted) {
        const Path file = replays_of(folder) / one;
        states.push_back({narrow(one), buttons_of(file)});
        for (const wchar_t* end : {L".state", L".sav"}) {
            if (Bytes bytes = read_whole(Path(file.wstring() + end)); !bytes.empty()) states.push_back({narrow(one + end), std::move(bytes)});
        }
        // The log is written again at each game: only of any use if it is that one's.
        const auto of_that = fs::last_write_time(file, error), of_the_log = fs::last_write_time(folder / L"game" / L"last_session.txt", error);
        of_the_last_game = of_the_last_game || (!segments.empty() && of_the_log >= of_that && std::none_of(segments.begin(), segments.end(), [&](const std::wstring& other) {
            return session_of(other) != session_of(one) && fs::last_write_time(replays_of(folder) / other, error) > of_that;
        }));
    }
    std::string text = std::string("Slug Extra Advance ") + SETUP_VERSION + "\nwhat " + (mark.folder.empty() ? "the game closed by itself" : "a mark") + "\nwhen " + mark.when + "\n" + this_pc();
    for (const Mod& mod : mods_in(folder)) text += "mod " + mod.name + (mod.on ? "\n" : " (off)\n");
    text += "\n" + narrow(note) + "\n\n" + about;
    Bytes known = read_whole(rom_of(folder));
    const Bytes bios = read_whole(bios_of(folder));
    known.insert(known.end(), bios.begin(), bios.end());
    const auto as_bytes = [&](const std::string& from) {
        const std::string clean = without_names(from, folder);
        return Bytes(clean.begin(), clean.end());
    };
    std::vector<Piece> files = {{"report.txt", as_bytes(text)}};
    for (const wchar_t* one : {L"settings.ini", L"keybinds.ini"}) files.push_back({narrow(one), as_bytes(text_of(folder / L"game" / one))});
    if (of_the_last_game) files.push_back({"log.txt", as_bytes(text_of(folder / L"game" / L"last_session.txt"))});
    files.push_back({"game.sea", sea(known, states)});
    const Bytes packed = zip_of(files);
    const Path to = folder / L"reports";
    fs::create_directories(to, error);
    const Path file = to / (L"SlugExtraAdvance-report-" + wide(name) + L".zip");
    write_whole(file, packed.data(), packed.size());
    return file;
}

}  // namespace setup
