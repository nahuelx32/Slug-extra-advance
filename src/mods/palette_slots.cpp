// A request for a palette that finds no free slot fails with no word, and the actor goes on drawing with the slot it had, or with nothing. A slot nobody uses stays out of
// the free list for up to two steps, and goes to a flat green when it gets there, so what blinks by changing its palette each step, as the actor in state 0x0802CD55 does, holds three
// of the 16. With two players there are few left. So when none is free, this frees at once one that nobody uses, and if there are none it gives one of the extra ones,
// numbers from 16 on, which only the wide renderer knows, in memory the game does not use. See "Palette slots" in CLAUDE.md.
#include "mods.h"

#include <cstdio>

#include "gba_bus.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kAskForPalette = 0x08003DBCu;
constexpr std::uint32_t kSlots = 0x030019C0u, kSlotSize = 0x14u, kSlotCount = 16u, kFreeList = 0x03001B14u;
constexpr std::uint32_t kNext = 0u, kPrevious = 4u, kUsers = 0xAu, kId = 0xCu, kIdToo = 0xEu, kFlags = 0x11u;
constexpr std::uint32_t kNoId = 0xFFFFu, kFlagsWhenFree = 2u, kOnItsWayOut = 0x40u;
constexpr std::uint32_t kActorPalettes = 0x2Eu, kMostPalettes = 3u, kActorSlotNow = 0x26u, kActorSlots = 0x2Au;
constexpr std::uint32_t kLetGo = 0x08003EA8u, kSendPalettes = 0x08003B64u, kFade = 0x030020B0u, kPaletteTable = 0x083CD108u;
// All zero in 201 recorded states, from 0x0200E2B0 up. A word for each: id in the low half, and users in the high one.
constexpr std::uint32_t kGameColors = 0x03001CA8u;  // The copy of the sprites' palettes that goes to the screen.
constexpr std::uint32_t kExtraRecords = 0x0200E400u, kExtraColors = 0x0200E500u, kExtraCount = 48u - msa::kTintPalettes - msa::kLitPalettes, kFirstExtra = 16u;  // The last ones are arcade_tanks.cpp's and weapon_fx.cpp's.

// Requests that found nothing at all, for the test rooms' line.
std::uint32_t g_failures = 0u;

void write8(std::uint32_t addr, std::uint32_t value) {
    const std::uint32_t word = addr & ~3u, shift = (addr & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void write16(std::uint32_t addr, std::uint32_t value) {
    const std::uint32_t word = addr & ~3u, shift = (addr & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

std::uint32_t read16(std::uint32_t addr) {
    return msa::read32(addr & ~3u) >> ((addr & 2u) * 8u) & 0xFFFFu;
}

// As 0x08003D84 does, with no green: the slot gets its colors at the next step.
void make_free(std::uint32_t slot) {
    const std::uint32_t next = msa::read32(slot + kNext), previous = msa::read32(slot + kPrevious);
    msa::write32(next + kPrevious, previous);
    msa::write32(previous + kNext, next);
    const std::uint32_t list = msa::read32(kFreeList), last = msa::read32(list + kPrevious);
    msa::write32(slot + kNext, list);
    msa::write32(slot + kPrevious, last);
    msa::write32(last + kNext, slot);
    msa::write32(list + kPrevious, slot);
    write16(slot + kId, kNoId);
    write16(slot + kIdToo, kNoId);
    write8(slot + kFlags, kFlagsWhenFree);
}

void load_colors(std::uint32_t index, std::uint32_t id) {
    const std::uint32_t source = msa::read32(kPaletteTable + (id >> 9) * 4u) + (id & 0x1FFu) * 32u;
    const int red = static_cast<std::int16_t>(read16(kFade)) >> 8, green = static_cast<std::int16_t>(read16(kFade + 2u)) >> 8, blue = static_cast<std::int16_t>(read16(kFade + 4u)) >> 8;
    const auto level = [](int value) { return static_cast<std::uint32_t>(value < 0 ? 0 : value > 31 ? 31 : value); };
    for (std::uint32_t entry = 0u; entry < 16u; ++entry) {
        const std::uint32_t color = read16(source + entry * 2u);
        const std::uint32_t faded = level(static_cast<int>(color & 31u) + red) | level(static_cast<int>(color >> 5 & 31u) + green) << 5 | level(static_cast<int>(color >> 10 & 31u) + blue) << 10;
        write16(kExtraColors + index * 32u + entry * 2u, faded);
    }
}

// As the game does with its own at each step, for its fades.
void palettes_sent(std::uint32_t) {
    for (std::uint32_t index = 0u; index < kExtraCount; ++index) {
        const std::uint32_t record = msa::read32(kExtraRecords + index * 4u);
        if (record >> 16 != 0u) load_colors(index, record & 0xFFFFu);
    }
}

bool extra_slot(ArmCpuState* cpu) {
    const std::uint32_t id = cpu->R[1] & 0xFFFFu, actor = cpu->R[0];
    std::uint32_t chosen = kExtraCount;
    for (std::uint32_t index = 0u; index < kExtraCount; ++index) {
        const std::uint32_t record = msa::read32(kExtraRecords + index * 4u);
        if (record >> 16 != 0u && (record & 0xFFFFu) == id) {
            chosen = index;
            break;
        }
        if (record >> 16 == 0u && chosen == kExtraCount) chosen = index;
    }
    if (chosen == kExtraCount) return false;
    const std::uint32_t record = msa::read32(kExtraRecords + chosen * 4u), users = (record & 0xFFFFu) == id ? record >> 16 : 0u;
    msa::write32(kExtraRecords + chosen * 4u, id | (users + 1u) << 16);
    if (users == 0u) load_colors(chosen, id);
    const std::uint32_t count = msa::read8(actor + kActorPalettes), slot = kFirstExtra + chosen;
    write8(actor + kActorSlotNow, slot);
    write8(actor + kActorSlots + count, slot);
    write8(actor + kActorPalettes, count + 1u);
    cpu->R[0] = slot;
    msa::guest_return(cpu);
    return true;
}

bool palette_asked(std::uint32_t, ArmCpuState* cpu) {
    if (msa::read8(cpu->R[0] + kActorPalettes) > kMostPalettes) return false;
    const std::uint32_t list = msa::read32(kFreeList);
    if (msa::read32(list + kPrevious) != list) return false;
    std::uint32_t nobody = 0u;
    for (std::uint32_t index = 0u; index < kSlotCount; ++index) {
        const std::uint32_t slot = kSlots + index * kSlotSize, flags = msa::read8(slot + kFlags);
        if (read16(slot + kId) == kNoId) continue;
        if ((flags & kOnItsWayOut) == 0u && read16(slot + kId) == (cpu->R[1] & 0xFFFFu)) return false;  // It is there, and it needs no room.
        if (read16(slot + kUsers) != 0u) continue;
        if (nobody == 0u || (flags & kOnItsWayOut) != 0u) nobody = slot;
    }
    if (nobody != 0u) {
        make_free(nobody);
        return false;
    }
    if (extra_slot(cpu)) return true;
    ++g_failures;
    std::fprintf(stderr, "[msa] no palette slot for %03X, asked from %08X\n", cpu->R[1] & 0xFFFFu, cpu->R[14]);
    return false;
}

// The game's function goes through the actor's list and takes the users of each in its records, so the extra ones come off that list first.
void palettes_let_go(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0], count = msa::read8(actor + kActorPalettes);
    std::uint32_t kept = 0u;
    for (std::uint32_t index = 0u; index < count && index <= kMostPalettes; ++index) {
        const std::uint32_t slot = msa::read8(actor + kActorSlots + index);
        if (slot >= kFirstExtra && slot < kFirstExtra + kExtraCount) {
            const std::uint32_t where = kExtraRecords + (slot - kFirstExtra) * 4u, record = msa::read32(where);
            if (record >> 16 != 0u) msa::write32(where, record - 0x10000u);
        } else {
            write8(actor + kActorSlots + kept++, slot);
        }
    }
    write8(actor + kActorPalettes, kept);
}

void install() {
    msa::replace("palette_slots_ask", kAskForPalette, palette_asked);
    msa::before(kLetGo, palettes_let_go);
    msa::before(kSendPalettes, palettes_sent);
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    gba::GbaBus* bus = gbarecomp::active_bus();
    if (bus != nullptr) gba::g_ws_obj_extra_palettes = bus->ewram_ptr() + (kExtraColors - 0x02000000u);
}

}  // namespace

std::uint32_t msa::palette_failures() {
    return g_failures;
}

std::uint32_t msa::palette_id(std::uint32_t slot) {
    if (slot >= kFirstExtra) return msa::read32(kExtraRecords + (slot - kFirstExtra) * 4u) & 0xFFFFu;
    return read16(kSlots + slot * kSlotSize + kId);
}

std::uint32_t msa::palette_colors(std::uint32_t slot) {
    if (slot >= kFirstExtra) return kExtraColors + (slot - kFirstExtra) * 32u;
    return kGameColors + slot * 32u;
}

std::uint32_t msa::extra_palettes_in_use() {
    std::uint32_t used = 0u;
    for (std::uint32_t index = 0u; index < kExtraCount; ++index) {
        if (msa::read32(kExtraRecords + index * 4u) >> 16 != 0u) ++used;
    }
    return used;
}

MSA_FEATURE(palette_slots, "palette_slots", nullptr, install, frame);
