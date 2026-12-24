// MSA_POP_LOG=1: how much of each enemy or thing that a level's script places shows on the first step it is seen, to find those that come out of nowhere.
//
// The game's spawner (0x0802EE08) places the actor with 0x08009F20, with the record in its data: that is where one starts being watched. Its frames, as 0x080026DC
// gets them, say what it covers. On the first step any of it is in the view, the way it would take to be out of it, by the nearest side, is how much it popped in:
// a few pixels for one that walks in, and as much as its size and more for one that was not there and then is.
#include "mods.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>

#include "gba_ppu.h"

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kPlaces = 0x08009F20u, kSpawnerPlaces = 0x0802EEFDu, kDrawFrame = 0x080026DCu, kBufferToOam = 0x08002B00u;
constexpr std::uint32_t kAfterActorDrawn = 0x0801191Fu, kAfterActorDrawnFromSet = 0x080119E7u, kPartWidths = 0x083CD000u, kPartHeights = 0x083CD018u, kRemoves = 0x08004334u;
constexpr std::uint32_t kState = 8u, kFree = 0x080040A9u, kBody = 0xA4u, kGroup = 0xC5u, kForced = 0x51u, kLayers = 0x03002BB0u, kFirstPass = 0x03004838u;
constexpr int kWidth = 320, kHeight = 224;

struct Watched {
    std::uint32_t record = 0u, type = 0u;
    int x = 0, y = 0, since = 0, group = 0, forced = 0, first = 0;
    bool drawn = false, was_out = false;
    int left = 0, right = 0, top = 0, bottom = 0;
    std::uint32_t by = 0u;
    int went_x = 0, went_y = 0;
};
std::map<std::uint32_t, Watched> g_watched;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }
int now() { return static_cast<int>(msa::read16(kSteps)); }

void placed(std::uint32_t) {
    if (g_cpu.R[14] != kSpawnerPlaces) return;
    const std::uint32_t actor = g_cpu.R[5], record = msa::read32(g_cpu.R[7] + 0xCu);
    Watched one;
    one.record = record, one.type = msa::read16(actor + 4u), one.x = s16(record + 4u), one.y = s16(record + 6u), one.since = now();
    one.group = msa::read8(record + 2u), one.forced = msa::read8(actor + kForced), one.first = msa::read8(kFirstPass);
    g_watched[actor] = one;
}

bool frame_drawn(std::uint32_t, ArmCpuState* cpu) {
    if (cpu->R[14] != kAfterActorDrawn && cpu->R[14] != kAfterActorDrawnFromSet) return false;
    const auto found = g_watched.find(cpu->R[8]);
    if (found == g_watched.end()) return false;
    const std::uint32_t frame = cpu->R[0], stack = cpu->R[13], count = frame >= 0x08000000u && frame < 0x0A000000u ? msa::read8(frame) : 0u;
    if (count == 0u || count > 0x1Fu) return false;
    const bool flip_x = (msa::read32(stack + 0xCu) & 0xFFu) != 0u, flip_y = (msa::read32(stack + 0x10u) & 0xFFu) != 0u;
    const int dx = static_cast<std::int16_t>(cpu->R[3]), dy = static_cast<std::int16_t>(msa::read32(stack));
    const int x = static_cast<std::int16_t>(cpu->R[1]) + (flip_x ? -dx : dx) + gba::g_ws_native_view_left;
    const int y = static_cast<std::int16_t>(cpu->R[2]) + (flip_y ? -dy : dy) + gba::g_ws_native_view_top;
    Watched& one = found->second;
    for (std::uint32_t part = 0u; part < count; ++part) {
        const std::uint32_t at = frame + 2u + part * 6u, shape = msa::read8(at);
        if (shape >= 12u) break;
        const int part_x = static_cast<std::int16_t>(msa::read8(at + 2u) << 8 | msa::read8(at + 3u)), part_y = static_cast<std::int16_t>(msa::read8(at + 4u) << 8 | msa::read8(at + 5u));
        const int width = msa::read16(kPartWidths + shape * 2u), height = msa::read16(kPartHeights + shape * 2u);
        const int left = x + (flip_x ? -part_x - width : part_x), top = y + (flip_y ? -part_y - height : part_y);
        if (!one.drawn) one.left = left, one.right = left + width, one.top = top, one.bottom = top + height, one.drawn = true;
        else one.left = std::min(one.left, left), one.right = std::max(one.right, left + width), one.top = std::min(one.top, top), one.bottom = std::max(one.bottom, top + height);
    }
    return false;
}

// Who asks for one to go, for those that leave with nobody having seen them.
void asked_to_go(std::uint32_t) {
    const auto found = g_watched.find(g_cpu.R[0]);
    if (found == g_watched.end()) return;
    const std::uint32_t body = msa::read32(g_cpu.R[0] + kBody);
    found->second.by = g_cpu.R[14], found->second.went_x = s16(body + 0x16u), found->second.went_y = s16(body + 0x1Au);
}

void step_shown(std::uint32_t) {
    for (auto it = g_watched.begin(); it != g_watched.end();) {
        Watched& one = it->second;
        if (msa::read32(it->first + kState) == kFree) {
            std::fprintf(stderr, "[gone] step %d rec %08X type %02X forced %d at %d,%d age %d camera %d,%d by %08X from %d,%d regions %08X\n", now(), one.record, one.type, one.forced, one.x, one.y, now() - one.since, s16(0x0300443Au),
                         s16(0x0300443Eu), one.by, one.went_x, one.went_y, msa::read32(kLayers + 0x10u));
            it = g_watched.erase(it);
            continue;
        }
        if (!one.drawn) {
            ++it;
            continue;
        }
        const int in = std::min({one.right, kWidth - one.left, one.bottom, kHeight - one.top});
        if (in <= 0) {
            one.drawn = false, one.was_out = true;
            ++it;
            continue;
        }
        const std::uint32_t body = msa::read32(it->first + kBody);
        std::fprintf(stderr, "[pop] step %d rec %08X type %02X group %02X forced %d at %d,%d in %d age %d seen out %d now %d,%d box %d,%d %d,%d camera %d,%d view %d,%d first %d regions %08X\n", now(), one.record, one.type,
                     one.group, one.forced, one.x, one.y, in, now() - one.since, one.was_out ? 1 : 0, s16(body + 0x16u), s16(body + 0x1Au), one.left, one.top, one.right, one.bottom, s16(0x0300443Au),
                     s16(0x0300443Eu), gba::g_ws_native_view_left, gba::g_ws_native_view_top, one.first, msa::read32(kLayers + 0x10u));
        it = g_watched.erase(it);
    }
}

void install() {
    const char* log = std::getenv("MSA_POP_LOG");
    if (log == nullptr || log[0] != '1') return;
    msa::before(kPlaces, placed);
    msa::replace("pop_ins_frames", kDrawFrame, frame_drawn, true);
    msa::before(kRemoves, asked_to_go);
    msa::before(kBufferToOam, step_shown);
}

}  // namespace

MSA_FEATURE(pop_ins, "pop_ins", nullptr, install, nullptr);
