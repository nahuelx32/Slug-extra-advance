#include "core.h"

#include <windows.h>
#include <bcrypt.h>
#include <shlobj.h>
#include <winioctl.h>

#include <algorithm>
#include <cstring>
#include <cwctype>
#include <deque>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
#include <utility>

#include "zip.h"

namespace setup {

namespace fs = std::filesystem;

namespace {

// Each text by its English, in the language now. English needs none.
std::map<std::wstring, std::wstring> g_texts;
std::string g_language = "en";

}  // namespace

bool g_testing = false;

const std::vector<Language>& languages() {
    static const std::vector<Language> all = {{"en", L"English", LANG_ENGLISH, L"Segoe UI"},   {"es", L"Español", LANG_SPANISH, L"Segoe UI"},   {"pt", L"Português", LANG_PORTUGUESE, L"Segoe UI"},
                                              {"fr", L"Français", LANG_FRENCH, L"Segoe UI"},   {"it", L"Italiano", LANG_ITALIAN, L"Segoe UI"}, {"de", L"Deutsch", LANG_GERMAN, L"Segoe UI"},
                                              {"ja", L"日本語", LANG_JAPANESE, L"Yu Gothic UI"}};
    return all;
}

const Language& language() {
    return *std::find_if(languages().begin(), languages().end(), [](const Language& one) { return one.code == g_language; });
}

// From texts.txt, which is inside of this program: a text's English and then its line in each language, after its two letters.
void set_language(const std::string& code) {
    if (std::none_of(languages().begin(), languages().end(), [&](const Language& one) { return one.code == code; })) return;
    g_language = code;
    g_texts.clear();
    const HRSRC found = FindResourceW(nullptr, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10));
    if (!found) return;
    std::istringstream lines(std::string(static_cast<const char*>(LockResource(LoadResource(nullptr, found))), SizeofResource(nullptr, found)));
    std::string line, english;
    const auto text_of = [](std::string text) {
        for (std::size_t at = 0; (at = text.find("\\n", at)) != std::string::npos; ++at) text.replace(at, 2, "\n");
        return wide(text);
    };
    while (std::getline(lines, line)) {
        while (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line.front() == '#') english.clear();
        else if (english.empty()) english = line;
        else if (line.compare(0, 3, code + " ") == 0) g_texts[text_of(english)] = text_of(line.substr(3));
    }
}

const wchar_t* tr(const wchar_t* english) {
    const auto found = g_texts.find(english);
    return found == g_texts.end() ? english : found->second.c_str();
}

void use_language_of_windows() {
    const LANGID theirs = GetUserDefaultUILanguage();
    for (const Language& one : languages()) {
        if (one.primary == PRIMARYLANGID(theirs)) set_language(one.code);
    }
}

namespace {

constexpr const char* kRomSha1 = "0719aee29b0da365e7ad52bb0ae9545bcd377152";
constexpr const char* kRomMd5 = "584fa297b632cff5b54c2def93c0de2f";
constexpr const char* kBiosSha1 = "300c20df6731a33952ded8c436f7f186d25d3492";
constexpr std::size_t kRomSize = 8u << 20;
constexpr std::size_t kBiosSize = 16u << 10;
// What a file takes of memory as it compiles, and what is left for the rest of the PC.
constexpr std::uint64_t kMemoryOfOne = 520ull << 20;
constexpr std::uint64_t kMemoryLeft = 700ull << 20;
constexpr std::uint64_t kWorkSpace = 700ull << 20;
// -O1 with real jumps between functions: half the time of -O2, and as fast in play (measured). Without those jumps each one would be a call that never returns.
constexpr const wchar_t* kFlags = L" -std=gnu++20 -DNDEBUG -O1 -foptimize-sibling-calls -g0 -pipe";
constexpr std::uint64_t kGameSpace = 150ull << 20;

std::string digest(const wchar_t* way, const std::uint8_t* data, std::size_t size) {
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    std::uint8_t sum[64];
    DWORD length = 0, got = 0;
    std::string text;
    if (BCryptOpenAlgorithmProvider(&algorithm, way, nullptr, 0) == 0) {
        BCryptGetProperty(algorithm, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&length), sizeof(length), &got, 0);
        if (BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0) == 0) {
            BCryptHashData(hash, const_cast<PUCHAR>(data), static_cast<ULONG>(size), 0);
            BCryptFinishHash(hash, sum, length, 0);
            BCryptDestroyHash(hash);
            for (DWORD n = 0; n < length; ++n) {
                char two[3];
                std::snprintf(two, sizeof(two), "%02x", sum[n]);
                text += two;
            }
        }
        BCryptCloseAlgorithmProvider(algorithm, 0);
    }
    return text;
}

std::string sha1(const std::uint8_t* data, std::size_t size) { return digest(BCRYPT_SHA1_ALGORITHM, data, size); }

std::wstring lower(std::wstring text) {
    for (wchar_t& letter : text) letter = static_cast<wchar_t>(std::towlower(letter));
    return text;
}

// The file, or the first one inside of a zip that ends so and is not over a size.
Bytes read_or_unzip(const Path& file, const std::vector<std::string>& ends, std::size_t most) {
    if (lower(file.extension().wstring()) != L".zip") {
        std::error_code error;
        const std::uint64_t size = fs::file_size(file, error);
        if (error || size > most) return {};
        return read_whole(file);
    }
    const Zip zip(file);
    for (const ZipEntry& entry : zip.entries()) {
        const std::string name = narrow(lower(wide(entry.name)));
        for (const std::string& end : ends) {
            if (entry.size <= most && name.size() > end.size() && name.compare(name.size() - end.size(), end.size(), end) == 0) return zip.read(entry);
        }
    }
    return {};
}

}  // namespace

std::wstring sentence(const wchar_t* format, const std::wstring& one) {
    std::wstring text(format);
    const std::size_t at = text.find(L"%1");
    if (at != std::wstring::npos) text.replace(at, 2, one);
    return text;
}

namespace {

bool is_plain(const Path& path) {
    const std::wstring text = path.wstring();
    return text.size() < 120 && std::all_of(text.begin(), text.end(), [](wchar_t letter) { return letter >= 32 && letter < 127; });
}

bool can_write(const Path& folder) {
    std::error_code error;
    fs::create_directories(folder, error);
    const Path test = folder / L"setup-test.tmp";
    {
        std::ofstream file(test, std::ios::binary);
        if (!(file << "test") || !file.flush()) return false;
    }
    fs::remove(test, error);
    return !error;
}

std::wstring environment(const wchar_t* name) {
    wchar_t text[2048];
    const DWORD length = GetEnvironmentVariableW(name, text, 2048);
    return length && length < 2048 ? std::wstring(text, length) : std::wstring();
}

struct Handle {
    HANDLE is = nullptr;
    Handle() = default;
    explicit Handle(HANDLE handle) : is(handle) {}
    Handle(Handle&& other) noexcept : is(std::exchange(other.is, nullptr)) {}
    Handle& operator=(Handle&& other) noexcept {
        std::swap(is, other.is);
        return *this;
    }
    ~Handle() {
        if (is && is != INVALID_HANDLE_VALUE) CloseHandle(is);
    }
};

using Variables = std::map<std::wstring, std::wstring>;

// This PC's variables, less those that would change what the compiler or the game do, and with others.
std::wstring environment_with(const Variables& more) {
    static const wchar_t* const kNot[] = {L"GCC_", L"COMPILER_PATH", L"CPATH", L"C_INCLUDE_PATH", L"CPLUS_INCLUDE_PATH", L"LIBRARY_PATH", L"DEPENDENCIES_OUTPUT",
                                          L"SUNPRO_DEPENDENCIES", L"SOURCE_DATE_EPOCH", L"SDL_", L"MSA_", L"GBARECOMP_", L"COLLECT_", L"LD_"};
    const auto unwanted = [](const std::wstring& name) { return !g_testing && std::any_of(std::begin(kNot), std::end(kNot), [&](const wchar_t* start) { return _wcsnicmp(name.c_str(), start, std::wcslen(start)) == 0; }); };
    struct Less {
        bool operator()(const std::wstring& one, const std::wstring& other) const { return _wcsicmp(one.c_str(), other.c_str()) < 0; }
    };
    std::map<std::wstring, std::wstring, Less> all;
    wchar_t* block = GetEnvironmentStringsW();
    for (const wchar_t* at = block; *at; at += std::wcslen(at) + 1) {
        const std::wstring line(at);
        const std::size_t equals = line.find(L'=', 1);
        if (equals == std::wstring::npos) continue;
        const std::wstring name = line.substr(0, equals);
        if (!unwanted(name)) all[name] = line.substr(equals + 1);
    }
    FreeEnvironmentStringsW(block);
    for (const auto& [name, value] : more) all[name] = value;
    std::wstring made;
    for (const auto& [name, value] : all) {
        made += name + L"=" + value;
        made += L'\0';
    }
    made += L'\0';
    return made;
}

std::wstring quoted(const std::wstring& text) { return L"\"" + text + L"\""; }

class Installer {
public:
    Installer(const Order& order, const Report& report) : order_(order), report_(report) {}

    ~Installer() {
        // What still runs ends with the job, and then its folder can go.
        if (job_.is) TerminateJobObject(job_.is, 1);
        running_.clear();
        if (work_.empty()) return;
        std::error_code error;
        for (int n = 0; n < 20; ++n) {
            fs::remove_all(work_, error);
            if (!fs::exists(work_, error)) break;
            Sleep(100);
        }
    }

    void run() {
        prepare();
        make_code();
        take_parts();
        compile();
        link();
        try_it();
        put_in_place();
    }

private:
    struct Unit {
        std::string source;
        std::uint64_t size = 0;
        int tries = 0;
        std::string from;    // The sum of all that its object comes from.
        bool ready = false;  // Its object is there from the last time.
    };
    struct Running {
        Handle process;
        Unit unit;
        Path output;
        std::uint64_t since = 0;
    };

    void log(const std::wstring& line) const { report_.log(line); }
    void at(Step step, double part, int left = -1) const { report_.at(step, part, left); }
    void stop_if_asked() const {
        if (report_.cancel && report_.cancel->load()) throw Cancelled{};
    }

    // The kit is whole and is the one this program was made with.
    void prepare() {
        at(Step::Kit, 0);
        kit_ = order_.exe.parent_path() / L"kit";
        std::error_code error;
        if (!fs::exists(kit_, error)) {
            throw Failed{tr(L"The folder \"kit\", which comes with this program, is not here.\n\nIf you opened it from inside the .zip, extract the whole .zip to a folder first, and open it from there.")};
        }
        const HRSRC found = FindResourceW(nullptr, MAKEINTRESOURCEW(100), MAKEINTRESOURCEW(10));
        if (!found) throw Failed{L"kit?"};
        std::istringstream list(std::string(static_cast<const char*>(LockResource(LoadResource(nullptr, found))), SizeofResource(nullptr, found)));
        std::uint64_t all = 0, done = 0;
        std::vector<std::pair<std::string, std::string>> files;
        std::string sum, name, line;
        std::uint64_t size = 0;
        while (std::getline(list, line)) {
            std::istringstream words(line);
            if (!(words >> sum >> size) || !std::getline(words >> std::ws, name)) continue;
            files.emplace_back(sum, name);
            all += size;
        }
        for (const auto& [expected, file] : files) {
            stop_if_asked();
            const Path path = (kit_ / wide(file)).make_preferred();
            if (!fs::exists(path, error)) {
                throw Failed{sentence(tr(L"A file of this setup is missing:\nkit\\%1\n\nExtract the whole .zip again. If it goes missing again, an antivirus may have taken it away."), Path(wide(file)).make_preferred().wstring())};
            }
            const Bytes bytes = read_whole(path);
            if (digest(BCRYPT_SHA256_ALGORITHM, bytes.data(), bytes.size()) != expected) {
                throw Failed{sentence(tr(L"A file of this setup is not the original one:\nkit\\%1\n\nThe download may be incomplete, or somebody changed it. Download it again from where its author puts it up."), Path(wide(file)).make_preferred().wstring())};
            }
            done += bytes.size();
            at(Step::Kit, all ? static_cast<double>(done) / static_cast<double>(all) : 1);
        }
        log(sentence(L"Files of this setup: %1, all original", std::to_wstring(files.size())));

        // What a file of the game's own code is compiled with: the compiler, the headers and how. With what is in the file itself, that is all that its object comes from.
        for (const auto& [expected, file] : files) {
            if (file.compare(0, 3, "cc/") == 0 || file.compare(0, 4, "src/") == 0) compiled_with_ += expected + file;
        }
        compiled_with_ += narrow(kFlags);

        // The linker takes no letters of other alphabets, so the work is done in a folder of plain ones.
        std::vector<Path> places;
        if (const std::wstring temp = environment(L"TEMP"); !temp.empty()) places.push_back(Path(temp));
        places.push_back(order_.exe.parent_path());
        if (const std::wstring common = environment(L"ProgramData"); !common.empty()) places.push_back(Path(common));
        bool room = true;
        for (const Path& place : places) {
            const Path folder = place / (L"SlugExtraAdvanceSetup-" + std::to_wstring(GetCurrentProcessId()));
            if (!is_plain(folder)) continue;
            if (free_space(place) < kWorkSpace) {
                room = false;
                continue;
            }
            if (!can_write(folder)) continue;
            work_ = folder;
            break;
        }
        if (work_.empty()) {
            throw Failed{room ? tr(L"There is no folder to work in. Move this setup to a folder such as C:\\Setup and open it from there.")
                              : tr(L"There is not enough room: it takes 700 MB free while it installs.")};
        }
        log(sentence(L"Folder to work in: %1 (deleted at the end)", work_.wstring()));
        if (free_space(order_.folder) < kGameSpace) {
            throw Failed{sentence(tr(L"There is no room on the disk of\n%1"), order_.folder.wstring())};
        }
        std::error_code before;
        const bool was_there = fs::exists(order_.folder, before);
        if (!can_write(order_.folder)) {
            throw Failed{sentence(tr(L"That folder cannot be written to:\n%1\n\nChoose one of your own, as in Documents or on another disk. This setup asks for no administrator's rights."), order_.folder.wstring())};
        }
        if (!was_there) fs::remove(order_.folder, before);
        if (!is_plain(kit_)) {
            log(L"Copying the compiler to the folder to work in");
            fs::copy(kit_, work_ / L"kit", fs::copy_options::recursive, error);
            if (error) throw Failed{tr(L"The compiler could not be copied to the folder to work in.")};
            kit_ = work_ / L"kit";
        }
        for (const wchar_t* folder : {L"gen", L"bios", L"obj", L"tmp", L"out"}) fs::create_directories(work_ / folder, error);

        job_ = Handle(CreateJobObjectW(nullptr, nullptr));
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job_.is, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
        at(Step::Kit, 1);
    }

    static std::string sum_of(const Bytes& bytes) { return digest(BCRYPT_SHA256_ALGORITHM, bytes.data(), bytes.size()); }

    // The objects of the last time, for each file that is the very same as then and whose object nobody touched: made.txt has a line for each, what it was compiled from, its own sum
    // and its name.
    void take_parts() {
        for (Unit& unit : units_) {
            stop_if_asked();
            Bytes all = read_whole(work_ / wide(unit.source));
            all.insert(all.end(), compiled_with_.begin(), compiled_with_.end());
            unit.from = sum_of(all);
        }
        const Path parts = order_.folder / kParts;
        std::error_code error;
        if (!fs::exists(parts / L"made.txt", error)) return;
        const Bytes list = read_whole(parts / L"made.txt");
        std::istringstream lines(std::string(list.begin(), list.end()));
        std::map<std::string, std::pair<std::string, std::string>> made;
        for (std::string from, sum, name; lines >> from >> sum >> name;) made[name] = {from, sum};
        std::size_t ready = 0;
        for (Unit& unit : units_) {
            stop_if_asked();
            const Path object(object_of(unit.source));
            const auto found = made.find(narrow(object.filename().wstring()));
            if (found == made.end() || found->second.first != unit.from) continue;
            const Bytes bytes = read_whole(parts / object.filename());
            if (bytes.empty() || sum_of(bytes) != found->second.second) continue;
            write_whole(work_ / object, bytes.data(), bytes.size());
            unit.ready = true;
            at(Step::Compile, static_cast<double>(++ready) / static_cast<double>(units_.size()));
        }
        log(sentence(L"Compiled already the last time, and the same: %1", std::to_wstring(ready) + L" of " + std::to_wstring(units_.size())));
    }

    // And what is compiled now, for the next time.
    void keep_parts() {
        const Path parts = ready_ / kParts;
        std::error_code error;
        fs::create_directories(parts, error);
        std::string list;
        for (const Unit& unit : units_) {
            const Path object(object_of(unit.source));
            const Bytes bytes = read_whole(work_ / object);
            if (!unit.ready) write_whole(parts / object.filename(), bytes.data(), bytes.size());
            list += unit.from + " " + sum_of(bytes) + " " + narrow(object.filename().wstring()) + "\n";
        }
        write_whole(parts / L"made.txt", list.data(), list.size());
    }

    // A program of the kit, with no window, that ends with this one. What it says goes to a file.
    Handle start(const std::wstring& command, const Path& folder, const Path& output, const Variables& more = {}) {
        SECURITY_ATTRIBUTES inherited{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
        const Handle out(CreateFileW(output.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, &inherited, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr));
        const Handle nothing(CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherited, OPEN_EXISTING, 0, nullptr));
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = nothing.is;
        startup.hStdOutput = out.is;
        startup.hStdError = out.is;
        wchar_t system[MAX_PATH];
        GetSystemDirectoryW(system, MAX_PATH);
        Variables variables = more;
        const std::wstring temp = (work_ / L"tmp").wstring();
        variables[L"PATH"] = (kit_ / L"cc" / L"bin").wstring() + L";" + system;
        for (const wchar_t* name : {L"TMP", L"TEMP", L"TMPDIR"}) variables[name] = temp;
        variables[L"LANG"] = variables[L"LC_ALL"] = L"C";
        std::wstring environment = environment_with(variables);
        std::wstring line = command;
        PROCESS_INFORMATION made{};
        if (!CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT | BELOW_NORMAL_PRIORITY_CLASS, environment.data(),
                            folder.c_str(), &startup, &made)) {
            throw Failed{sentence(tr(L"Windows did not let this program of the setup start:\n%1\n\nIf your antivirus said something, allow the setup's folder and try again."), command.substr(0, command.find(L'"', 1) + 1))};
        }
        AssignProcessToJobObject(job_.is, made.hProcess);
        ResumeThread(made.hThread);
        CloseHandle(made.hThread);
        return Handle(made.hProcess);
    }

    std::wstring last_lines(const Path& output) const {
        const Bytes bytes = read_whole(output);
        std::string text(bytes.begin(), bytes.end());
        if (text.size() > 900) text = "..." + text.substr(text.size() - 900);
        return wide(text);
    }

    // One program, to its end.
    void run_one(const std::wstring& command, Step step, const wchar_t* what, const Path& folder, const Variables& more = {}, int most_seconds = 600) {
        const Path output = work_ / L"tmp" / L"said.txt";
        const Handle process = start(command, folder, output, more);
        const std::uint64_t since = GetTickCount64();
        while (WaitForSingleObject(process.is, 100) == WAIT_TIMEOUT) {
            stop_if_asked();
            const double seconds = static_cast<double>(GetTickCount64() - since) / 1000;
            at(step, std::min(0.9, seconds / 5));
            if (seconds > most_seconds) TerminateProcess(process.is, 99);
        }
        DWORD code = 1;
        GetExitCodeProcess(process.is, &code);
        if (code != 0) {
            const std::wstring said = last_lines(output);
            log(said);
            throw Failed{std::wstring(what) + L"\n\n" + said};
        }
    }

    // The settings of the recompiler: where the functions of this ROM are, by the calls and the pointers that lead to them, and what was found by hand.
    // As tools/make_game_toml.py, line by line.
    std::string game_toml() const {
        constexpr std::uint32_t kBase = 0x08000000, kFrom = 0xC0, kTo = 0x79800;
        const Bytes& rom = order_.rom;
        const auto half = [&](std::uint32_t at) { return static_cast<std::uint32_t>(rom[at] | rom[at + 1] << 8); };
        const auto starts = [&](std::int64_t at) { return at >= 0 && at < kTo && at % 2 == 0 && (half(static_cast<std::uint32_t>(at)) & 0xFF00) == 0xB500; };
        std::set<std::uint32_t> found;
        for (std::uint32_t at = kFrom; at + 2 < kTo; at += 2) {
            const std::uint32_t high = half(at), low = half(at + 2);
            if (high < 0xF000 || high > 0xF7FF || low < 0xF800) continue;
            std::int32_t distance = static_cast<std::int32_t>((high & 0x7FF) << 12 | (low & 0x7FF) << 1);
            if (distance & 0x400000) distance -= 0x800000;
            const std::int64_t target = static_cast<std::int64_t>(at) + 4 + distance;
            if (starts(target)) found.insert(static_cast<std::uint32_t>(target));
        }
        for (std::uint32_t at = 0; at + 4 <= rom.size(); at += 4) {
            const std::uint32_t value = half(at) | half(at + 2) << 16;
            if ((value & 1) && value >= kBase + kFrom && value < kBase + kTo && starts(value - 1 - kBase)) found.insert(value - 1 - kBase);
        }
        std::string text =
            "# Metal Slug Advance (BSMP, revision 0).\n# Generated by tools/make_game_toml.py; the addresses only fit this exact ROM.\n\n"
            "[game]\nname = \"Metal Slug Advance\"\nshort_name = \"metal_slug_advance\"\n\n"
            "[bios]\npath = \"bios/gba_bios.bin\"\nsha1 = \"" + std::string(kBiosSha1) + "\"\nhle = false\nskip_intro = true\n\n"
            "[rom]\npath = \"rom/MSA.gba\"\nsha1 = \"" + kRomSha1 + "\"\n\n"
            "[save]\ntype = \"eeprom\"\npath = \"saves/metal_slug_advance.sav\"\n\n"
            "[program]\nname = \"Metal Slug Advance (BSMP)\"\nid = \"BSMP\"\nload_address = 0x08000000\nsize = 0x00800000\nentry_pc = 0x08000000\n"
            "speculative_literal_harvest = false\ncodegen_shards = 32\n\n"
            "[identity]\nsha1 = \"" + kRomSha1 + "\"\nmd5 = \"" + kRomMd5 + "\"\n\n"
            "[[data_range]]\nstart = 0x08080000\nend = 0x081D0000\nnote = \"not code\"\n\n"
            "[[data_range]]\nstart = 0x081E0000\nend = 0x08800000\nnote = \"not code\"\n";
        for (const char* what : {"extra_func", "mod_function_hook"}) {
            for (const std::uint32_t at : found) {
                char entry[96];
                std::snprintf(entry, sizeof(entry), "\n[[%s]]\naddr = 0x%08X\nmode = \"thumb\"\n", what, static_cast<unsigned>(kBase + at));
                text += entry;
            }
        }
        const Bytes reviewed = read_whole(kit_ / L"recompiler" / L"reviewed.toml");
        text += "\n";
        text.append(reviewed.begin(), reviewed.end());
        return text;
    }

    void make_code() {
        at(Step::Code, 0);
        const std::string toml = game_toml();
        write_whole(work_ / L"game.toml", toml.data(), toml.size());
        write_whole(work_ / L"rom.gba", order_.rom.data(), order_.rom.size());
        write_whole(work_ / L"bios.bin", order_.bios.data(), order_.bios.size());
        fs::copy_file(kit_ / L"recompiler" / L"gba_bios.toml", work_ / L"gba_bios.toml", fs::copy_options::overwrite_existing);
        const std::wstring recompiler = quoted((kit_ / L"recompiler" / L"recompiler.exe").wstring());
        const wchar_t* wrong = tr(L"The ROM's code could not be turned into C++.");
        run_one(recompiler + L" --rom rom.gba --config game.toml --out gen --codegen-shards 32", Step::Code, wrong, work_);
        run_one(recompiler + L" --bios bios.bin --config gba_bios.toml --out bios", Step::Code, wrong, work_);
        for (const char* folder : {"gen", "bios"}) {
            for (const auto& entry : fs::directory_iterator(work_ / folder)) {
                if (entry.path().extension() == L".cpp") units_.push_back({std::string(folder) + "/" + entry.path().filename().string(), entry.file_size(), 0});
            }
        }
        std::sort(units_.begin(), units_.end(), [](const Unit& one, const Unit& other) { return one.size > other.size; });
        std::uint64_t size = 0;
        for (const Unit& unit : units_) size += unit.size;
        log(sentence(L"The game's code, turned into C++: %1 MB", std::to_wstring(size >> 20)));
        at(Step::Code, 1);
    }

    int how_many_at_once() const {
        if (order_.jobs > 0) return std::min(order_.jobs, 48);
        SYSTEM_INFO system{};
        GetSystemInfo(&system);
        MEMORYSTATUSEX memory{};
        memory.dwLength = sizeof(memory);
        GlobalMemoryStatusEx(&memory);
        const int processors = static_cast<int>(system.dwNumberOfProcessors);
        const std::uint64_t free = std::min(memory.ullAvailPhys, memory.ullAvailPageFile);
        const int by_memory = free > kMemoryLeft ? static_cast<int>((free - kMemoryLeft) / kMemoryOfOne) : 1;
        // On a PC with some, a few stay for whoever uses it meanwhile.
        return std::clamp(std::min(processors > 4 ? processors - processors / 4 : processors, by_memory), 1, 24);
    }

    static std::wstring object_of(const std::string& source) {
        std::string name = source.substr(0, source.size() - 4);
        std::replace(name.begin(), name.end(), '/', '_');
        return L"obj/" + wide(name) + L".o";
    }

    void compile() {
        const std::wstring compiler = quoted((kit_ / L"cc" / L"bin" / L"g++.exe").wstring());
        std::wstring headers = (kit_ / L"src" / L"gbarecomp").wstring();
        std::replace(headers.begin(), headers.end(), L'\\', L'/');
        const std::wstring flags = kFlags + std::wstring(L" -I") + quoted(headers + L"/src/armv4t") + L" -I" +
                                   quoted(headers + L"/external/arm-recomp-core/profiles/armv4t_gba") + L" -c ";
        std::deque<Unit> waiting;
        std::uint64_t all = 0, done = 0;
        for (const Unit& unit : units_) {
            if (unit.ready) continue;
            waiting.push_back(unit);
            all += unit.size;
        }
        if (waiting.empty()) return;
        const std::size_t many = waiting.size();
        int most = how_many_at_once();
        log(sentence(L"Compiling %1 files at once", std::to_wstring(most)));
        double rate = 1.7e-6;  // Seconds for each byte, until this PC's own is known.
        double timed_seconds = 0, timed_bytes = 0;
        const std::uint64_t began = GetTickCount64();
        std::size_t finished = 0;
        while (!waiting.empty() || !running_.empty()) {
            stop_if_asked();
            while (!waiting.empty() && static_cast<int>(running_.size()) < most) {
                Unit unit = waiting.front();
                waiting.pop_front();
                const Path output = work_ / L"tmp" / (wide(unit.source.substr(unit.source.find('/') + 1)) + L".txt");
                Handle process = start(compiler + flags + wide(unit.source) + L" -o " + object_of(unit.source), work_, output);
                running_.push_back({std::move(process), std::move(unit), output, GetTickCount64()});
            }
            std::vector<HANDLE> handles;
            for (const Running& one : running_) handles.push_back(one.process.is);
            WaitForMultipleObjects(static_cast<DWORD>(handles.size()), handles.data(), FALSE, 150);
            const std::uint64_t now = GetTickCount64();
            for (std::size_t n = 0; n < running_.size();) {
                Running& one = running_[n];
                DWORD code = STILL_ACTIVE;
                if (WaitForSingleObject(one.process.is, 0) == WAIT_TIMEOUT) {
                    ++n;
                    continue;
                }
                GetExitCodeProcess(one.process.is, &code);
                if (code == 0) {
                    ++finished;
                    done += one.unit.size;
                    timed_seconds += static_cast<double>(now - one.since) / 1000;
                    timed_bytes += static_cast<double>(one.unit.size);
                    if (timed_bytes > 0) rate = timed_seconds / timed_bytes;
                    log(sentence(L"Compiled %1", wide(one.unit.source) + L" (" + std::to_wstring(finished) + L"/" + std::to_wstring(many) + L")"));
                } else if (++one.unit.tries < 3) {
                    // Most likely there was not enough memory for so many: fewer at once, and this one again.
                    log(last_lines(one.output));
                    most = std::max(1, most / 2);
                    log(sentence(L"One failed: again, %1 at once", std::to_wstring(most)));
                    waiting.push_front(one.unit);
                } else {
                    const std::wstring said = last_lines(one.output);
                    log(said);
                    throw Failed{sentence(tr(L"A part of the game could not be compiled. There may not be enough memory or room on the disk: close other programs and try again.\n\n%1"), said)};
                }
                running_.erase(running_.begin() + static_cast<std::ptrdiff_t>(n));
            }
            double part = static_cast<double>(done);
            for (const Running& one : running_) {
                const double should = std::max(1.0, rate * static_cast<double>(one.unit.size));
                part += static_cast<double>(one.unit.size) * std::min(0.95, static_cast<double>(now - one.since) / 1000 / should);
            }
            const double left = (static_cast<double>(all) - part) * rate / most;
            at(Step::Compile, part / static_cast<double>(all), finished >= 2 ? static_cast<int>(left) + 3 : -1);
        }
        log(sentence(L"Compiled in %1 seconds", std::to_wstring((GetTickCount64() - began) / 1000)));
    }

    void link() {
        at(Step::Link, 0);
        std::wstring command = quoted((kit_ / L"cc" / L"bin" / L"g++.exe").wstring()) + L" -static -static-libgcc -static-libstdc++ -fno-use-linker-plugin -o out/game.exe";
        for (const Unit& unit : units_) command += L" " + object_of(unit.source);
        const Path port = kit_ / L"port";
        // The whole library: each of the port's features signs up by itself, and nobody calls it by name.
        command += L" " + quoted((port / L"app.o").wstring()) + L" -Wl,--whole-archive " + quoted((port / L"libport.a").wstring()) +
                   L" -Wl,--no-whole-archive -lSDL2.dll -lws2_32 -lcomdlg32 -luser32 -lwinmm -lgdi32 -lole32 -lshell32 -ladvapi32 -Wl,--stack,16777216 -s";
        run_one(command, Step::Link, tr(L"The parts of the game could not be joined."), work_);
        at(Step::Link, 1);
    }

    // The folder as it will be, and the game run in it for two seconds of play with no window, so that what is installed is known to start.
    void try_it() {
        at(Step::Try, 0);
        ready_ = work_ / L"new";
        std::error_code error;
        fs::create_directories(ready_ / L"game", error);
        for (const wchar_t* folder : {L"rom", L"bios", L"saves", L"mods"}) fs::create_directories(ready_ / folder, error);
        fs::copy(kit_ / L"game", ready_ / L"game", fs::copy_options::recursive | fs::copy_options::overwrite_existing);
        fs::rename(work_ / L"out" / L"game.exe", ready_ / kGameExe);
        write_whole(ready_ / L"rom" / L"MSA.gba", order_.rom.data(), order_.rom.size());
        write_whole(ready_ / L"bios" / L"gba_bios.bin", order_.bios.data(), order_.bios.size());
        fs::copy_file(work_ / L"game.toml", ready_ / L"game.toml", fs::copy_options::overwrite_existing);
        const Path apart = work_ / L"try";
        fs::create_directories(apart, error);
        for (const wchar_t* name : {L"settings.ini", L"keybinds.ini"}) fs::copy_file(ready_ / L"game" / name, apart / name, fs::copy_options::overwrite_existing);
        const Variables quiet = {{L"SDL_VIDEODRIVER", L"dummy"}, {L"SDL_AUDIODRIVER", L"dummy"}, {L"GBARECOMP_DIAGNOSTICS", L"0"}, {L"GBARECOMP_SELFHEAL_RECOMPILE", L"0"},
                                 {L"GBARECOMP_MISS_FRAG", (apart / L"misses.txt").wstring()}, {L"GBARECOMP_COVERAGE_JSON", (apart / L"coverage.txt").wstring()},
                                 {L"MSA_SETTINGS", (apart / L"settings.ini").wstring()}, {L"MSA_KEYBINDS", (apart / L"keybinds.ini").wstring()},
                                 {L"MSA_RECORDS", (apart / L"records.ini").wstring()}, {L"MSA_ACHIEVEMENTS", (apart / L"achievements.ini").wstring()},
                                 {L"SDL_XINPUT_ENABLED", L"0"}, {L"SDL_DIRECTINPUT_ENABLED", L"0"}, {L"SDL_JOYSTICK_HIDAPI", L"0"}, {L"SDL_JOYSTICK_RAWINPUT", L"0"}, {L"SDL_JOYSTICK_WGI", L"0"}};
        run_one(quoted((ready_ / kGameExe).wstring()) + L" --config game.toml --save-path " + quoted((apart / L"try.sav").wstring()) + L" --window --frames 120 --uncapped", Step::Try,
                tr(L"The game was made, but it did not start when tried."), ready_, quiet, 60);
        // What two seconds of a game may leave.
        for (const wchar_t* left : {L"game\\bios.cfg", L"game\\rom.cfg", L"game\\diagnostics", L"diagnostics", L"recomp_cache"}) fs::remove_all(ready_ / left, error);
        log(L"The game started well when tried");
        at(Step::Try, 1);
    }

    // Windows 10 keeps a file packed as compact.exe /exe:xpress16k does, and reads it as any other: less than a third here. On a disk that cannot, it stays as it is.
    static void pack(const Path& file) {
        const Handle open(CreateFileW(file.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr));
        struct {
            DWORD version = 1, provider = 2;                 // WOF_EXTERNAL_INFO, by file.
            DWORD of_file = 1, algorithm = 3, flags = 0;     // FILE_PROVIDER_EXTERNAL_INFO_V1, XPRESS16K.
        } how;
        constexpr DWORD kSetExternalBacking = CTL_CODE(FILE_DEVICE_FILE_SYSTEM, 195, METHOD_BUFFERED, FILE_SPECIAL_ACCESS);
        DWORD given = 0;
        if (open.is && open.is != INVALID_HANDLE_VALUE) DeviceIoControl(open.is, kSetExternalBacking, &how, sizeof(how), nullptr, 0, &given, nullptr);
    }

    void put_in_place() {
        at(Step::Copy, 0);
        stop_if_asked();
        fs::copy_file(order_.exe, ready_ / kLauncherExe, fs::copy_options::overwrite_existing);
        const Path papers = order_.exe.parent_path();
        std::error_code error;
        for (const wchar_t* name : {L"licenses", L"README.txt", L"LEEME.txt"}) {
            if (fs::exists(papers / name, error)) fs::copy(papers / name, ready_ / name, fs::copy_options::recursive | fs::copy_options::overwrite_existing, error);
        }
        keep_parts();
        std::vector<fs::path> files;
        for (const auto& entry : fs::recursive_directory_iterator(ready_)) {
            const Path to = order_.folder / fs::relative(entry.path(), ready_);
            if (entry.is_directory()) fs::create_directories(to, error);
            else files.push_back(entry.path());
        }
        // Who comes out where is this port's until somebody changes it: the one there stays only if it is not what the last version brought.
        const Path places = Path(L"game") / L"spawns.txt", brought = order_.folder / kParts / L"spawns.sum";
        const Bytes last = read_whole(brought), there = read_whole(order_.folder / places);
        const bool places_changed = !last.empty() && !there.empty() && sum_of(there) != std::string(last.begin(), last.end());
        std::size_t done = 0;
        for (const Path& file : files) {
            const Path name = fs::relative(file, ready_);
            const Path to = order_.folder / name;
            // In a folder with the game already, what whoever plays has set stays.
            const bool theirs = name == Path(L"game") / L"settings.ini" || name == Path(L"game") / L"keybinds.ini" || (name == places && places_changed);
            if (!(theirs && fs::exists(to, error)) && !fs::equivalent(order_.exe, to, error)) {
                fs::copy_file(file, to, fs::copy_options::overwrite_existing, error);
                if (error) {
                    throw Failed{sentence(tr(L"This file could not be written:\n%1\n\nIf the game is open, close it and try again."),
                                          to.wstring())};
                }
            }
            if (name.parent_path() == Path(kParts)) pack(to);
            at(Step::Copy, static_cast<double>(++done) / static_cast<double>(files.size()));
        }
        const std::string places_now = sum_of(read_whole(ready_ / places));
        write_whole(brought, places_now.data(), places_now.size());
        log(sentence(L"Installed in %1", order_.folder.wstring()));
    }

    const Order& order_;
    const Report& report_;
    Path kit_, work_, ready_;
    Handle job_;
    std::vector<Unit> units_;
    std::vector<Running> running_;
    std::string compiled_with_;
};

std::wstring region_of(const std::string& code) {
    return code[3] == 'E' ? tr(L"United States") : code[3] == 'J' ? tr(L"Japan") : wide(code);
}

}  // namespace

std::string narrow(const std::wstring& text) {
    const int length = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    std::string made(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), made.data(), length, nullptr, nullptr);
    return made;
}

std::wstring wide(const std::string& text) {
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring made(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), made.data(), length);
    return made;
}

Bytes read_whole(const Path& file) {
    std::ifstream in(file, std::ios::binary);
    std::error_code error;
    const std::uint64_t size = fs::file_size(file, error);
    if (!in || error) return {};
    Bytes bytes(static_cast<std::size_t>(size));
    in.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size));
    bytes.resize(static_cast<std::size_t>(in.gcount()));
    return bytes;
}

void write_whole(const Path& file, const void* data, std::size_t size) {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    if (!out.write(static_cast<const char*>(data), static_cast<std::streamsize>(size)) || !out.flush()) {
        throw Failed{sentence(tr(L"This file could not be written. Is there room on the disk?\n%1"), file.wstring())};
    }
}

Checked check_rom(const Path& file) {
    Checked checked;
    try {
        checked.bytes = read_or_unzip(file, {".gba", ".agb", ".bin"}, 64u << 20);
    } catch (const Failed& failed) {
        checked.says = failed.says;
        return checked;
    }
    Bytes& rom = checked.bytes;
    if (rom.size() < 0xC0 || rom[0xB2] != 0x96) {
        checked.says = tr(L"This file is not a Game Boy Advance ROM.");
        return checked;
    }
    const std::string code(rom.begin() + 0xAC, rom.begin() + 0xB0);
    if (code.compare(0, 3, "BSM") != 0) {
        std::string title(rom.begin() + 0xA0, rom.begin() + 0xAC);
        for (char& letter : title) letter = letter >= 32 && letter < 127 ? letter : ' ';
        title.erase(title.find_last_not_of(' ') + 1);
        checked.says = sentence(tr(L"It is another game (\"%1\"). Metal Slug Advance is needed."), wide(title));
        return checked;
    }
    if (code[3] != 'P') {
        checked.says = sentence(tr(L"It is Metal Slug Advance from another region (%1), which is not compatible. The European version is needed."), region_of(code));
        return checked;
    }
    // Some dumps go on past the cartridge's size.
    if (rom.size() > kRomSize && sha1(rom.data(), kRomSize) == kRomSha1) rom.resize(kRomSize);
    if (rom.size() != kRomSize || sha1(rom.data(), rom.size()) != kRomSha1) {
        checked.says = rom.size() < kRomSize ? tr(L"It is the European version, but it is incomplete. Dump your cartridge again.")
                                             : tr(L"It is the European version, but it was changed (a patch, cheats or a bad dump). The original is needed.");
        return checked;
    }
    checked.good = true;
    checked.says = tr(L"Metal Slug Advance, European version: this is the right one");
    return checked;
}

Checked check_bios(const Path& file) {
    Checked checked;
    try {
        checked.bytes = read_or_unzip(file, {".bin", ".rom", ".gba"}, 64u << 20);
    } catch (const Failed& failed) {
        checked.says = failed.says;
        return checked;
    }
    if (checked.bytes.size() != kBiosSize) {
        checked.says = tr(L"It is not the Game Boy Advance's BIOS, which is 16 KB exactly.");
    } else if (sha1(checked.bytes.data(), checked.bytes.size()) != kBiosSha1) {
        checked.says = tr(L"It has the right size, but it is not the Game Boy Advance's original (it may be a DS's, or a free one).");
    } else {
        checked.good = true;
        checked.says = tr(L"The Game Boy Advance's BIOS: this is the right one");
    }
    return checked;
}

bool is_installed(const Path& folder) {
    std::error_code error;
    return fs::exists(folder / kGameExe, error) && fs::exists(folder / L"game.toml", error);
}

void install(const Order& order, const Report& report) {
    try {
        Installer(order, report).run();
    } catch (const fs::filesystem_error& error) {
        throw Failed{sentence(tr(L"Windows did not let a file be read or written:\n%1"), error.path1().wstring())};
    } catch (const std::bad_alloc&) {
        throw Failed{tr(L"There is not enough memory. Close other programs and try again.")};
    }
}

std::string install_mod(const Path& file, const Path& folder, const Report& report) {
    const Zip zip(file);
    const auto card = std::find_if(zip.entries().begin(), zip.entries().end(), [](const ZipEntry& entry) { return entry.name == "mod.txt"; });
    if (card == zip.entries().end() || card->size > 4096) {
        throw Failed{tr(L"This .zip is no add-on of this game: it has no mod.txt.")};
    }
    const Bytes text = zip.read(*card);
    std::istringstream lines(std::string(text.begin(), text.end()));
    std::string line, name;
    while (std::getline(lines, line)) {
        if (line.compare(0, 7, "name = ") == 0) name = line.substr(7);
    }
    while (!name.empty() && std::isspace(static_cast<unsigned char>(name.back()))) name.pop_back();
    if (name.empty() || name.size() > 32 || !std::all_of(name.begin(), name.end(), [](char letter) { return (letter >= 'a' && letter <= 'z') || (letter >= '0' && letter <= '9') || letter == '_' || letter == '-'; })) {
        throw Failed{tr(L"This .zip's mod.txt has no good name.")};
    }
    // Only pictures, sounds and texts, and only inside of its folder: nothing that runs.
    static const std::set<std::string> kKinds = {".bin", ".txt", ".bmp", ".msm", ".ogg", ".wav", ".ini"};
    std::uint64_t all = 0, done = 0;
    for (const ZipEntry& entry : zip.entries()) {
        const Path path(wide(entry.name));
        const bool inside = entry.name.find(':') == std::string::npos && !path.is_absolute() && entry.name.front() != '/' &&
                            std::none_of(path.begin(), path.end(), [](const Path& part) { return part == L".." || part == L"."; });
        if (!inside || !kKinds.count(narrow(lower(path.extension().wstring())))) {
            throw Failed{sentence(tr(L"Not installed: this .zip has a file that an add-on should not have:\n%1"), wide(entry.name))};
        }
        all += entry.size;
    }
    if (free_space(folder) < all + (50ull << 20)) throw Failed{tr(L"There is no room on the disk for this add-on.")};
    const Path to = folder / L"mods" / wide(name), made = folder / L"mods" / (wide(name) + L".new");
    std::error_code error;
    fs::remove_all(made, error);
    try {
        for (const ZipEntry& entry : zip.entries()) {
            if (report.cancel && report.cancel->load()) throw Cancelled{};
            const Bytes bytes = zip.read(entry);
            const Path path = made / Path(wide(entry.name)).make_preferred();
            fs::create_directories(path.parent_path(), error);
            write_whole(path, bytes.data(), bytes.size());
            done += entry.size;
            report.at(Step::Mods, all ? static_cast<double>(done) / static_cast<double>(all) : 1, -1);
        }
        fs::remove_all(to, error);
        fs::rename(made, to, error);
        if (error) throw Failed{tr(L"The add-on's files could not be changed. If the game is open, close it and try again.")};
    } catch (...) {
        fs::remove_all(made, error);
        throw;
    }
    report.log(sentence(L"Added: %1", wide(name)));
    return name;
}

std::wstring title_of(const Bytes& card, const std::wstring& otherwise) {
    std::istringstream lines(std::string(card.begin(), card.end()));
    const std::string any = "title = ", theirs = "title_" + language().code + " = ";
    std::wstring title = otherwise;
    bool in_theirs = false;
    for (std::string line; std::getline(lines, line);) {
        while (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.compare(0, theirs.size(), theirs) == 0) {
            title = wide(line.substr(theirs.size()));
            in_theirs = true;
        } else if (!in_theirs && line.compare(0, any.size(), any) == 0) {
            title = wide(line.substr(any.size()));
        }
    }
    return title;
}

std::vector<Mod> mods_in(const Path& folder) {
    std::vector<Mod> found;
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(folder / L"mods", error)) {
        if (!entry.is_directory(error) || entry.path().extension() == L".new") continue;
        Mod mod;
        mod.name = narrow(entry.path().filename().wstring());
        mod.title = title_of(read_whole(entry.path() / L"mod.txt"), entry.path().filename().wstring());
        mod.on = read_setting(folder / L"game" / L"settings.ini", "mods", mod.name) != "0";
        found.push_back(std::move(mod));
    }
    return found;
}

namespace {

std::string trimmed(const std::string& text) {
    const std::size_t from = text.find_first_not_of(" \t\r");
    return from == std::string::npos ? std::string() : text.substr(from, text.find_last_not_of(" \t\r") - from + 1);
}

}  // namespace

std::string read_setting(const Path& file, const std::string& section, const std::string& name) {
    std::ifstream in(file);
    std::string line, here, found;
    while (std::getline(in, line)) {
        line = trimmed(line.substr(0, line.find('#')));
        if (line.size() > 2 && line.front() == '[' && line.back() == ']') here = line.substr(1, line.size() - 2);
        else if (const std::size_t equals = line.find('='); equals != std::string::npos && here == section && trimmed(line.substr(0, equals)) == name) found = trimmed(line.substr(equals + 1));
    }
    return found;
}

void write_setting(const Path& file, const std::string& section, const std::string& name, const std::string& value) {
    const Bytes bytes = read_whole(file);
    const std::string text(bytes.begin(), bytes.end());
    const std::string end = text.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    std::vector<std::string> lines;
    std::istringstream in(text);
    for (std::string line; std::getline(in, line);) {
        while (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
    }
    std::string here;
    std::ptrdiff_t place = -1;
    bool written = false;
    for (std::size_t n = 0; n < lines.size() && !written; ++n) {
        const std::string line = trimmed(lines[n].substr(0, lines[n].find('#')));
        if (line.size() > 2 && line.front() == '[' && line.back() == ']') {
            here = line.substr(1, line.size() - 2);
            if (here == section) place = static_cast<std::ptrdiff_t>(n) + 1;
        } else if (const std::size_t equals = line.find('='); equals != std::string::npos && here == section) {
            place = static_cast<std::ptrdiff_t>(n) + 1;
            if (trimmed(line.substr(0, equals)) == name) {
                lines[n] = name + " = " + value;
                written = true;
            }
        }
    }
    if (!written && place >= 0) lines.insert(lines.begin() + place, name + " = " + value);
    else if (!written) lines.insert(lines.end(), {"", "[" + section + "]", name + " = " + value});
    std::string made;
    for (const std::string& line : lines) made += line + end;
    write_whole(file, made.data(), made.size());
}

void* play(const Path& folder) {
    const Path said = folder / L"game" / L"last_session.txt";
    SECURITY_ATTRIBUTES inherited{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    const Handle out(CreateFileW(said.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, &inherited, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr));
    const Handle nothing(CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherited, OPEN_EXISTING, 0, nullptr));
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = nothing.is;
    startup.hStdOutput = out.is;
    startup.hStdError = out.is;
    std::wstring environment = environment_with({{L"GBARECOMP_SELFHEAL_RECOMPILE", L"0"},
                                                 {L"GBARECOMP_MISS_FRAG", (folder / L"game" / L"misses.txt").wstring()},
                                                 {L"GBARECOMP_COVERAGE_JSON", (folder / L"game" / L"coverage.json").wstring()}});
    std::wstring line = quoted((folder / kGameExe).wstring()) + L" --config game.toml";
    PROCESS_INFORMATION made{};
    if (!CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT, environment.data(), folder.c_str(), &startup, &made)) {
        throw Failed{sentence(tr(L"Windows did not let the game start:\n%1\n\nIf your antivirus said something, allow that folder."),
                              (folder / kGameExe).wstring())};
    }
    CloseHandle(made.hThread);
    return made.hProcess;
}

void make_shortcut(const Path& folder, const Path& link) {
    const HRESULT ready = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IShellLinkW* shell = nullptr;
    HRESULT result = CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, reinterpret_cast<void**>(&shell));
    if (SUCCEEDED(result)) {
        shell->SetPath((folder / kLauncherExe).c_str());
        shell->SetWorkingDirectory(folder.c_str());
        shell->SetDescription(kName);
        IPersistFile* file = nullptr;
        result = shell->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&file));
        if (SUCCEEDED(result)) {
            result = file->Save(link.c_str(), TRUE);
            file->Release();
        }
        shell->Release();
    }
    if (SUCCEEDED(ready)) CoUninitialize();
    if (FAILED(result)) throw Failed{tr(L"The shortcut could not be made.")};
}

Path rom_of(const Path& folder) { return folder / L"rom" / L"MSA.gba"; }
Path bios_of(const Path& folder) { return folder / L"bios" / L"gba_bios.bin"; }

Path installed_game() {
    Path found;
    PWSTR desktop = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &desktop))) {
        const Path link = Path(desktop) / (std::wstring(kName) + L".lnk");
        const HRESULT ready = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        IShellLinkW* shell = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, reinterpret_cast<void**>(&shell)))) {
            IPersistFile* file = nullptr;
            if (SUCCEEDED(shell->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&file)))) {
                wchar_t path[MAX_PATH] = L"";
                if (SUCCEEDED(file->Load(link.c_str(), STGM_READ)) && shell->GetPath(path, MAX_PATH, nullptr, SLGP_RAWPATH) == S_OK) found = Path(path).parent_path();
                file->Release();
            }
            shell->Release();
        }
        if (SUCCEEDED(ready)) CoUninitialize();
    }
    CoTaskMemFree(desktop);
    if (!found.empty() && is_installed(found)) return found;
    return is_installed(proposed_folder()) ? proposed_folder() : Path();
}

Path proposed_folder() {
    PWSTR home = nullptr;
    Path folder = L"C:\\";
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Profile, 0, nullptr, &home))) folder = home;
    CoTaskMemFree(home);
    return folder / L"Games" / kName;
}

Path folder_for(const Path& chosen) {
    std::error_code error;
    if (!fs::exists(chosen, error) || is_installed(chosen) || (fs::is_empty(chosen, error) && !error)) return chosen;
    return chosen.filename() == kName ? chosen : chosen / kName;
}

std::uint64_t free_space(Path folder) {
    std::error_code error;
    while (!fs::exists(folder, error) && folder.has_parent_path() && folder != folder.parent_path()) folder = folder.parent_path();
    ULARGE_INTEGER free{};
    return GetDiskFreeSpaceExW(folder.c_str(), &free, nullptr, nullptr) ? free.QuadPart : 0;
}

}  // namespace setup
