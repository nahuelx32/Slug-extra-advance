#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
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

std::string trimmed(const std::string& text) {
    const std::size_t first = text.find_first_not_of(" \t\r");
    if (first == std::string::npos) return "";
    return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

bool is_disabled(const char* name) {
    if (const char* list = std::getenv("MSA_DISABLE")) {
        const std::string wrapped = "," + std::string(list) + ",";
        if (wrapped.find("," + std::string(name) + ",") != std::string::npos) return true;
    }
    const auto setting = g_settings.find(std::string("features.") + name);
    return setting != g_settings.end() && setting->second == "0";
}

// The runtime clears its seams when it starts, so hooks go in from its callbacks.
void install_features() {
    if (g_installed) return;
    g_installed = true;
    for (const Feature& feature : features())
        if (feature.install && !feature.off) feature.install();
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

std::string next_to_exe(const char* name) {
    return (g_exe_folder / name).string();
}

void load_settings(const char* exe) {
    g_exe_folder = std::filesystem::path(exe).parent_path();
    const char* chosen = std::getenv("MSA_SETTINGS");
    const std::filesystem::path path = chosen ? std::filesystem::path(chosen) : g_exe_folder / "settings.ini";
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

std::vector<char*> arguments_with_settings(int argc, char** argv) {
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
    for (Feature& feature : features()) {
        feature.off = is_disabled(feature.name);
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
