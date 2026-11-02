#include "mods.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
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
    for (const Replacement& replacement : g_replacements)
        if (replacement.pc == addr) return replacement.fn(addr, cpu) ? 1 : 0;
    return 0;
}

bool is_disabled(const char* name) {
    const char* list = std::getenv("MSA_DISABLE");
    if (!list) return false;
    const std::string wrapped = "," + std::string(list) + ",";
    return wrapped.find("," + std::string(name) + ",") != std::string::npos;
}

// The runtime clears its seams when it starts, so hooks go in from its callbacks.
void install_features() {
    if (g_installed) return;
    g_installed = true;
    for (const Feature& feature : features())
        if (feature.install && !is_disabled(feature.name)) feature.install();
    if (!g_before_fns.empty()) g_runtime_fn_entry_hook = entry_hook;
}

void on_extended_view_init(std::uint32_t, std::uint32_t) {
    install_features();
}

void on_frame(const gbarecomp::ExtendedViewFrameInfo* frame) {
    install_features();
    for (const Feature& feature : features())
        if (feature.frame && !is_disabled(feature.name)) feature.frame(*frame);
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

void configure_features(gbarecomp::RunOptions& opts) {
    opts.extended_view_init = on_extended_view_init;
    opts.extended_view_frame = on_frame;
    for (const Feature& feature : features()) {
        const bool off = is_disabled(feature.name);
        std::fprintf(stderr, "[msa] feature %s: %s\n", feature.name, off ? "off" : "on");
        if (feature.configure && !off) feature.configure(opts);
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

void replace(const char* id, std::uint32_t pc, ReplaceFn fn) {
    g_replacements.push_back({pc, fn});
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
    if (addr >= 0x04000000u) return;
    std::uint8_t* p = const_cast<std::uint8_t*>(guest_ptr(addr, 4u));
    if (!p) return;
    p[0] = static_cast<std::uint8_t>(value);
    p[1] = static_cast<std::uint8_t>(value >> 8);
    p[2] = static_cast<std::uint8_t>(value >> 16);
    p[3] = static_cast<std::uint8_t>(value >> 24);
}

}  // namespace msa
