#include "mods.h"

#include <algorithm>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "gba_bus.h"
#include "mod_function_hooks.h"
#include "runtime_bus_bridge.h"

namespace msa {
namespace {

constexpr std::uint32_t kRomBase = 0x08000000u;
// The compiled code span; the rest of the ROM is data.
constexpr std::uint32_t kCodeSize = 0x00080000u;

struct Replacement {
    std::uint32_t pc;
    ReplaceFn fn;
};

// Function-local so features in other files can register during static initialization.
std::vector<Feature>& features() {
    static std::vector<Feature> list;
    return list;
}

// One slot per halfword of the code span, holding index + 1 into g_before_fns.
std::uint16_t g_before_slots[kCodeSize / 2u];
std::vector<std::vector<BeforeFn>> g_before_fns;
std::vector<Replacement> g_replacements;
bool g_installed = false;

void entry_hook(std::uint32_t pc) {
    const std::uint32_t offset = pc - kRomBase;
    if (offset >= kCodeSize) return;
    const std::uint16_t slot = g_before_slots[offset >> 1];
    if (slot == 0u) return;
    for (BeforeFn fn : g_before_fns[slot - 1u]) fn(pc);
}

int replacement_entry(std::uint32_t addr, int, ArmCpuState* cpu) {
    for (const Replacement& replacement : g_replacements) {
        if (replacement.pc != addr) continue;
        const ArmCpuState before = *cpu;
        if (replacement.fn(addr, cpu)) return 1;
        *cpu = before;
    }
    return 0;
}

// settings.ini, as "section.key" and value. See load_settings().
std::map<std::string, std::string> g_settings;
std::filesystem::path g_exe_folder;
std::vector<std::filesystem::path> g_settings_files;
unsigned g_settings_version = 0u;

std::string trimmed(const std::string& text) {
    const std::size_t first = text.find_first_not_of(" \t\r");
    if (first == std::string::npos) return "";
    return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

bool in_disable_list(const char* name) {
    if (const char* list = std::getenv("MSA_DISABLE")) {
        const std::string wrapped = "," + std::string(list) + ",";
        if (wrapped.find("," + std::string(name) + ",") != std::string::npos) return true;
    }
    return false;
}

// What has no line there is on, but for these: the white flashes, which can harm who is sensitive to light, so nobody gets them without asking.
// The camera and the palettes of their own are no option, as nearly all else goes by them: a line for them, as an older file has, says nothing. Only MSA_DISABLE leaves them out.
bool off_in_settings(const char* name) {
    if (std::strcmp(name, "view") == 0 || std::strcmp(name, "own_palettes") == 0) return false;
    const auto setting = g_settings.find(std::string("features.") + name);
    if (setting == g_settings.end()) return std::strcmp(name, "white_flash") == 0;
    return setting->second == "0";
}

Feature* find_feature(const char* name) {
    for (Feature& feature : features()) {
        if (std::strcmp(feature.name, name) == 0) return &feature;
    }
    return nullptr;
}

// A line of settings.ini or keybinds.ini to change.
struct Change {
    std::filesystem::path path;
    std::string section, name, value;
};

// The line of that key in its section changes, and all the rest stays, comments too. If it is not there, it goes at the end of the section, or of the file with a new one.
void change_line(std::vector<std::string>& lines, const Change& change) {
    std::string current;
    std::size_t last_in_section = std::string::npos;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string bare = trimmed(lines[i].substr(0, lines[i].find('#')));
        if (bare.size() > 2 && bare.front() == '[' && bare.back() == ']') {
            current = bare.substr(1, bare.size() - 2);
            if (current == change.section) last_in_section = i;
        } else if (current == change.section) {
            if (!bare.empty() || (!lines[i].empty() && lines[i].find('#') != std::string::npos)) last_in_section = i;
            const std::size_t equals = bare.find('=');
            if (equals != std::string::npos && trimmed(bare.substr(0, equals)) == change.name) {
                lines[i] = change.name + " = " + change.value;
                return;
            }
        }
    }
    if (last_in_section != std::string::npos) {
        lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(last_in_section) + 1, change.name + " = " + change.value);
    } else {
        lines.push_back("");
        lines.push_back("[" + change.section + "]");
        lines.push_back(change.name + " = " + change.value);
    }
}

// All the changes of one file, in their order, with the file read and written once. Its line ends stay.
void write_changes(const std::filesystem::path& path, const std::vector<Change>& changes) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return;
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    const std::string end = text.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    std::vector<std::string> lines;
    for (std::size_t at = 0; at < text.size();) {
        const std::size_t stop = text.find('\n', at);
        std::string line = text.substr(at, stop == std::string::npos ? std::string::npos : stop - at);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
        if (stop == std::string::npos) break;
        at = stop + 1u;
    }
    for (const Change& change : changes)
        if (change.path == path) change_line(lines, change);
    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        out += lines[i];
        if (i + 1u < lines.size() || text.empty() || text.back() == '\n') out += end;
    }
    if (out == text) return;
    std::ofstream(path, std::ios::binary | std::ios::trunc) << out;
}

// Writes those files in a thread of its own, all that was asked for meanwhile at once. In the game's own thread, a change of mode read and wrote two files about 25
// times, about 2 ms each, and the picture stopped for up to a tenth of a second (measured). What is left is written before the game ends.
class Saver {
public:
    ~Saver() { finish(); }
    void add(Change change) {
        std::lock_guard<std::mutex> lock(mutex_);
        waiting_.push_back(std::move(change));
        if (!thread_.joinable()) {
            stop_ = false;
            thread_ = std::thread([this] { run(); });
        }
        wake_.notify_one();
    }
    void finish() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stop_ = true;
            wake_.notify_one();
        }
        if (thread_.joinable()) thread_.join();
    }

private:
    void run() {
        std::unique_lock<std::mutex> lock(mutex_);
        for (;;) {
            wake_.wait(lock, [this] { return stop_ || !waiting_.empty(); });
            if (waiting_.empty()) return;
            const std::vector<Change> changes = std::exchange(waiting_, {});
            lock.unlock();
            std::vector<std::filesystem::path> files;
            for (const Change& change : changes)
                if (std::find(files.begin(), files.end(), change.path) == files.end()) files.push_back(change.path);
            for (const std::filesystem::path& file : files) write_changes(file, changes);
            lock.lock();
        }
    }
    std::mutex mutex_;
    std::condition_variable wake_;
    std::vector<Change> waiting_;
    std::thread thread_;
    bool stop_ = false;
};
Saver g_saver;

// The runtime clears its seams when it starts, so hooks go in from its callbacks.
void install_features() {
    if (g_installed) return;
    g_installed = true;
    for (const Feature& feature : features()) {
        const bool live = feature.changed && !feature.removed;
        if (feature.install && (!feature.off || live)) feature.install();
        if (live) feature.changed(!feature.off);
    }
    if (!g_before_fns.empty()) g_runtime_fn_entry_hook = entry_hook;
}

void on_extended_view_init(std::uint32_t, std::uint32_t) {
    install_features();
}

void on_frame(const gbarecomp::ExtendedViewFrameInfo* frame) {
    install_features();
    for (const Feature& feature : features())
        if (feature.frame && !feature.off) feature.frame(*frame);
}

const std::uint8_t* guest_ptr(std::uint32_t addr, std::uint32_t size) {
    const gba::GbaBus* bus = gbarecomp::active_bus();
    if (!bus) return nullptr;
    if (addr >= 0x02000000u && addr + size <= 0x02040000u)
        return bus->ewram_ptr() + (addr - 0x02000000u);
    if (addr >= 0x03000000u && addr + size <= 0x03008000u)
        return bus->iwram_ptr() + (addr - 0x03000000u);
    if (addr >= 0x06000000u && addr + size <= 0x06018000u)
        return bus->vram_ptr() + (addr - 0x06000000u);
    if (addr >= kRomBase && addr - kRomBase + size <= bus->rom_size())
        return bus->rom_ptr() + (addr - kRomBase);
    return nullptr;
}

}  // namespace

int register_feature(const Feature& feature) {
    features().push_back(feature);
    return 0;
}

// A mod is a folder in mods/, beside the exe's own, as the setup puts them: its files are taken as if they were next to the exe, where one there wins.
// A line with its name in [mods], at 0, leaves it out.
std::string next_to_exe(const char* name) {
    static const std::vector<std::filesystem::path> mods = [] {
        std::vector<std::filesystem::path> found;
        std::error_code error;
        for (const auto& entry : std::filesystem::directory_iterator(g_exe_folder / ".." / "mods", error)) {
            const std::string mod = entry.path().filename().string();
            if (!entry.is_directory(error) || setting(("mods." + mod).c_str()) == "0") continue;
            std::fprintf(stderr, "[msa] mod %s\n", mod.c_str());
            found.push_back(entry.path());
        }
        std::sort(found.begin(), found.end());
        return found;
    }();
    const std::filesystem::path here = g_exe_folder / name;
    std::error_code error;
    if (!mods.empty() && !std::filesystem::exists(here, error)) {
        for (const std::filesystem::path& mod : mods) {
            if (std::filesystem::exists(mod / name, error)) return (mod / name).string();
        }
    }
    return here.string();
}

void load_settings(const char* exe) {
    g_exe_folder = std::filesystem::path(exe).parent_path();
    const char* chosen = std::getenv("MSA_SETTINGS");
    const std::filesystem::path path = chosen ? std::filesystem::path(chosen) : g_exe_folder / "settings.ini";
    g_settings_files.push_back(path);
    if (!chosen) {
        std::error_code error;
        const std::filesystem::path above = g_exe_folder.parent_path() / "settings.ini";
        if (std::filesystem::exists(above, error)) g_settings_files.push_back(above);
    }
    std::ifstream file(path);
    if (!file) {
        std::fprintf(stderr, "[msa] no settings in %s\n", path.string().c_str());
        return;
    }
    std::string section, line;
    while (std::getline(file, line)) {
        line = trimmed(line.substr(0, line.find('#')));
        if (line.size() > 2 && line.front() == '[' && line.back() == ']') {
            section = line.substr(1, line.size() - 2);
        } else if (const std::size_t equals = line.find('='); equals != std::string::npos) {
            g_settings[section + "." + trimmed(line.substr(0, equals))] = trimmed(line.substr(equals + 1));
        } else if (!line.empty()) {
            std::fprintf(stderr, "[msa] settings: ignoring \"%s\"\n", line.c_str());
        }
    }
    std::fprintf(stderr, "[msa] settings from %s\n", path.string().c_str());
}

std::string setting(const char* key) {
    const auto found = g_settings.find(key);
    return found == g_settings.end() ? std::string() : found->second;
}

void save_setting(const char* key, const std::string& value) {
    g_settings[key] = value;
    ++g_settings_version;
    const std::string whole(key);
    const std::size_t dot = whole.find('.');
    if (dot == std::string::npos) return;
    for (const std::filesystem::path& path : g_settings_files) g_saver.add({path, whole.substr(0, dot), whole.substr(dot + 1u), value});
}

void finish_saving() {
    g_saver.finish();
}

unsigned settings_version() {
    return g_settings_version;
}

void save_keybind(const char* section, const char* name, const std::string& value) {
    if (const char* chosen = std::getenv("MSA_KEYBINDS")) {
        g_saver.add({chosen, section, name, value});
    } else if (!std::getenv("MSA_SETTINGS")) {
        g_saver.add({g_exe_folder / "keybinds.ini", section, name, value});
        g_saver.add({g_exe_folder.parent_path() / "keybinds.ini", section, name, value});
    }
}

bool feature_on(const char* name) {
    const Feature* feature = find_feature(name);
    return feature && !feature->off;
}

bool feature_exists(const char* name) {
    const Feature* feature = find_feature(name);
    return feature && !feature->removed;
}

bool feature_live(const char* name) {
    const Feature* feature = find_feature(name);
    return feature && feature->changed && !feature->removed;
}

void set_feature(const char* name, bool on) {
    Feature* feature = find_feature(name);
    if (!feature || !feature->changed || feature->removed || feature->off == !on) return;
    feature->off = !on;
    feature->changed(on);
    std::fprintf(stderr, "[msa] feature %s: %s now\n", feature->name, on ? "on" : "off");
}

// The save's place if the command line says it, as a test does, for the records to go next to it.
std::string g_save_path;

std::string records_file() {
    if (const char* chosen = std::getenv("MSA_RECORDS")) return chosen;
    // game.toml has the save in saves/, from the folder above the exe's.
    const std::filesystem::path save = g_save_path.empty() ? g_exe_folder.parent_path() / "saves" / "metal_slug_advance.sav" : std::filesystem::path(g_save_path);
    return (save.parent_path() / "records.ini").string();
}

std::vector<char*> arguments_with_settings(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        const std::string argument(argv[i]);
        if ((argument == "--save" || argument == "--save-path") && i + 1 < argc) g_save_path = argv[i + 1];
        else if (argument.rfind("--save-path=", 0) == 0) g_save_path = argument.substr(12);
    }
    // Kept for as long as the game runs. They go before the command line's, which win.
    static std::vector<std::string> added;
    if (const std::string mode = setting("window.fullscreen"); !mode.empty()) added.push_back("--fullscreen=" + mode);
    if (const std::string scale = setting("window.scale"); !scale.empty()) {
        added.push_back("--scale");
        added.push_back(scale);
    }
    std::vector<char*> arguments;
    if (argc > 0) arguments.push_back(argv[0]);
    for (std::string& argument : added) arguments.push_back(argument.data());
    for (int i = 1; i < argc; ++i) arguments.push_back(argv[i]);
    arguments.push_back(nullptr);
    return arguments;
}

void configure_features(gbarecomp::RunOptions& opts) {
    opts.extended_view_init = on_extended_view_init;
    opts.extended_view_frame = on_frame;
    // With no pictures at all, as the setup leaves it before any add-on, there are no menus to choose a mode in, nor signs, numbers or scores to show the arcade's
    // rules with: it is played as on the GBA. Only for this run: settings.ini stays as it is.
    if (std::error_code error; !std::filesystem::exists(next_to_exe("interface_art.bin"), error)) {
        for (const auto& [key, value] : original_rules()) g_settings[key] = std::to_string(value);
        std::fprintf(stderr, "[msa] no pictures: the rules are the GBA's\n");
    }
    for (Feature& feature : features()) {
        feature.removed = in_disable_list(feature.name);
        feature.off = feature.removed || off_in_settings(feature.name);
        std::fprintf(stderr, "[msa] feature %s: %s\n", feature.name, feature.off ? "off" : "on");
        if (feature.configure && !feature.off) feature.configure(opts);
    }
    for (const auto& [key, value] : g_settings) {
        if (key.rfind("features.", 0) != 0) continue;
        const std::string name = key.substr(9);
        const bool known = std::any_of(features().begin(), features().end(), [&](const Feature& feature) { return name == feature.name; });
        if (!known) std::fprintf(stderr, "[msa] settings: no feature called \"%s\"\n", name.c_str());
    }
}

void before(std::uint32_t pc, BeforeFn fn) {
    const std::uint32_t offset = pc - kRomBase;
    if (offset >= kCodeSize || (offset & 1u) != 0u) {
        std::fprintf(stderr, "[msa] before(): 0x%08X is not in the code span\n", pc);
        return;
    }
    std::uint16_t& slot = g_before_slots[offset >> 1];
    if (slot == 0u) {
        g_before_fns.emplace_back();
        slot = static_cast<std::uint16_t>(g_before_fns.size());
    }
    g_before_fns[slot - 1u].push_back(fn);
}

void replace(const char* id, std::uint32_t pc, ReplaceFn fn, bool first) {
    const bool hooked = std::any_of(g_replacements.begin(), g_replacements.end(), [&](const Replacement& other) { return other.pc == pc; });
    g_replacements.insert(first ? g_replacements.begin() : g_replacements.end(), {pc, fn});
    if (hooked) return;
    if (!gba_mod_register_function_entry_plugin(id, pc, 1, replacement_entry) ||
        !gba_mod_set_function_hook_enabled(id, 1)) {
        std::fprintf(stderr, "[msa] replace(): could not hook %s at 0x%08X\n", id, pc);
    }
}

std::uint8_t read8(std::uint32_t addr) {
    const std::uint8_t* p = guest_ptr(addr, 1u);
    return p ? p[0] : 0u;
}

std::uint16_t read16(std::uint32_t addr) {
    const std::uint8_t* p = guest_ptr(addr, 2u);
    return p ? static_cast<std::uint16_t>(p[0] | (p[1] << 8)) : 0u;
}

std::uint32_t read32(std::uint32_t addr) {
    const std::uint8_t* p = guest_ptr(addr, 4u);
    return p ? static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
                   (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24)
             : 0u;
}

void write32(std::uint32_t addr, std::uint32_t value) {
    if (addr >= 0x04000000u && (addr < 0x06000000u || addr >= 0x06018000u)) return;
    std::uint8_t* p = const_cast<std::uint8_t*>(guest_ptr(addr, 4u));
    if (!p) return;
    p[0] = static_cast<std::uint8_t>(value);
    p[1] = static_cast<std::uint8_t>(value >> 8);
    p[2] = static_cast<std::uint8_t>(value >> 16);
    p[3] = static_cast<std::uint8_t>(value >> 24);
}

}  // namespace msa
