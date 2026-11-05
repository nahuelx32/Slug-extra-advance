// What enemies, items and many effects draw takes blocks of 16 tiles, 24 of them from tile 0x27E, up to the end of the GBA's video memory. What finds none removes itself as
// it is born, with no word. Here there are as many as an actor pool can ask for: past the 24, their tiles are in memory the game does not use, and only the wide renderer
// reads them. Who needs none of that goes on as before, as these come last. Vehicles and what is theirs have fixed tiles, for the one vehicle of the original game, so each
// gets its own there, and as many as there can be do not go over each other. See "Blocks of tiles" in CLAUDE.md.
#include "mods.h"

#include "gba_bus.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kAskForBlocks = 0x0805B8F0u, kGiveBackBlocks = 0x0805BA40u, kBlocksCleared = 0x08008FE4u, kQueueCopy = 0x08000AD8u;
constexpr std::uint32_t kGameMask = 0x03004880u, kTypeInfo = 0x083E1880u, kTypeInfoSize = 0x18u;
constexpr std::uint32_t kType = 4u, kFrameTable = 0x38u, kFrames = 0x3Cu, kTile = 0x44u, kActorBlocks = 0x48u, kActorBlocksCount = 0x4Cu, kOurs = 0x80000000u;
constexpr std::uint32_t kGameBlocks = 24u, kBlocks = 160u, kFirstTile = 0x27Eu, kExtraFirstTile = 0x400u, kTilesEach = 16u;
// All zero in 201 recorded states, from 0x0200E2B0 up.
constexpr std::uint32_t kInUse = 0x0200E300u;
constexpr std::uint32_t kBankTiles = 88u, kBanks = 24u, kBlockTilesEnd = kExtraFirstTile + (kBlocks - kGameBlocks) * kTilesEach;
static_assert(kBlockTilesEnd + kBanks * kBankTiles == msa::kSecondFramesTile);
constexpr std::uint32_t kExtraTiles = 0x02010000u, kExtraTilesSize = (msa::kSecondTilesEnd - kExtraFirstTile) * 32u;
constexpr std::uint32_t kBankOwners = 0x0200EB00u, kBankTilesWritten = kBankOwners + kBanks * 4u, kDraws = 0x08011638u, kAnimationFrame = 4u, kState = 8u;
constexpr std::uint32_t kVehicleCodeFirst = 0x0801B6ACu, kVehicleCodeEnd = 0x08024000u;  // From its gun, a child of it.
constexpr std::uint32_t kExtraVideoFirst = 0x06018000u, kExtraVideoEnd = kExtraVideoFirst + kExtraTilesSize;

bool block_used(std::uint32_t block) {
    if (block < kGameBlocks && (msa::read32(kGameMask) >> block & 1u) != 0u) return true;  // In a state from before this.
    return (msa::read32(kInUse + block / 32u * 4u) >> (block % 32u) & 1u) != 0u;
}

void set_block(std::uint32_t block, bool used) {
    const std::uint32_t where = kInUse + block / 32u * 4u, bit = 1u << (block % 32u), word = msa::read32(where);
    msa::write32(where, used ? word | bit : word & ~bit);
}

bool find_blocks(std::uint32_t first, std::uint32_t end, std::uint32_t count, std::uint32_t* start) {
    for (std::uint32_t at = first; at + count <= end; ++at) {
        std::uint32_t free_ones = 0u;
        while (free_ones < count && !block_used(at + free_ones)) ++free_ones;
        if (free_ones == count) {
            *start = at;
            return true;
        }
        at += free_ones;
    }
    return false;
}

// As 0x0805B8F0 with no parent to share with, which goes on to the game's code.
bool blocks_asked(std::uint32_t, ArmCpuState* cpu) {
    if ((cpu->R[1] & 0xFFFFu) != 0u || !msa::past_the_hardware()) return false;
    const std::uint32_t actor = cpu->R[0];
    const std::uint32_t info = kTypeInfo + static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(msa::read16(actor + kType)))) * kTypeInfoSize;
    const int asked = static_cast<int>(cpu->R[2]);
    const int tiles = asked != 0 ? asked : static_cast<std::int16_t>(msa::read16(info + 0x12u));
    const std::uint32_t count = static_cast<std::uint32_t>((tiles < 0 ? tiles + 15 : tiles) >> 4) + 1u;
    std::uint32_t start = 0u;
    // The blocks of the GBA end at a tile that is not the start of the others, so one does not go across.
    if (!find_blocks(0u, kGameBlocks, count, &start) && !find_blocks(kGameBlocks, kBlocks, count, &start)) {
        cpu->R[0] = 1u;
        msa::guest_return(cpu);
        return true;
    }
    for (std::uint32_t block = start; block < start + count; ++block) set_block(block, true);
    msa::write32(actor + kActorBlocks, start);
    msa::write32(actor + kActorBlocksCount, kOurs | count);
    const std::uint32_t tile = start < kGameBlocks ? kFirstTile + start * kTilesEach : kExtraFirstTile + (start - kGameBlocks) * kTilesEach;
    const std::uint32_t word = (actor + kTile) & ~3u, shift = ((actor + kTile) & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | tile << shift);
    msa::write32(actor + kFrames, msa::read32(info));
    msa::write32(actor + kFrameTable, msa::read32(info + 4u));
    cpu->R[0] = 0u;
    msa::guest_return(cpu);
    return true;
}

// Those from a state from before this are the game's, by bits.
bool blocks_given_back(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0], count = msa::read32(actor + kActorBlocksCount);
    if ((count & kOurs) == 0u) return false;
    const std::uint32_t start = msa::read32(actor + kActorBlocks);
    for (std::uint32_t block = start; block < start + (count & 0xFFFFu) && block < kBlocks; ++block) set_block(block, false);
    msa::write32(actor + kActorBlocks, 0u);
    msa::write32(actor + kActorBlocksCount, 0u);
    msa::guest_return(cpu);
    return true;
}

void write16(std::uint32_t where, std::uint32_t value) {
    const std::uint32_t word = where & ~3u, shift = (where & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

void blocks_cleared(std::uint32_t) {
    for (std::uint32_t word = 0u; word < kBlocks / 32u; ++word) msa::write32(kInUse + word * 4u, 0u);
    for (std::uint32_t index = 0u; index < kBanks; ++index) {
        msa::write32(kBankOwners + index * 4u, 0u);
        write16(kBankTilesWritten + index * 2u, 0u);
    }
}

// 0x08000AD8(source, destination, size) queues a copy for the next vertical blank. Past the video memory it goes to the extra tiles.
void copy_queued(std::uint32_t) {
    const std::uint32_t destination = g_cpu.R[1];
    if (destination >= kExtraVideoFirst && destination < kExtraVideoEnd) g_cpu.R[1] = kExtraTiles + (destination - kExtraVideoFirst);
}

// An actor of a vehicle's code as it draws, where its tile counts, and with those tiles the vehicle's frames only load when they change, so this makes them load.
// These are the tiles the game writes for them (0x0801CD16, 0x0801FCAA, 0x0801EB5C and others). An actor can draw more than one record, each from a tile of
// its own that it writes before each one, as the walker does with 0x120 and 0x168 (measured), so a bank goes to an actor and one of those tiles.
std::uint32_t bank_tile_written(std::uint32_t bank) {
    return msa::read16(kBankTilesWritten + bank * 2u);
}

void actor_draws(std::uint32_t) {
    if (!msa::past_the_hardware()) return;
    const std::uint32_t actor = g_cpu.R[0], state = msa::read32(actor + kState);
    if (state < kVehicleCodeFirst || state >= kVehicleCodeEnd) return;
    const std::uint32_t tile = msa::read16(actor + kTile);
    if (tile < msa::kVehicleTileFirst || tile >= msa::kVehicleTileEnd) return;
    std::uint32_t bank = kBanks, free_bank = kBanks;
    for (std::uint32_t index = 0u; index < kBanks; ++index) {
        const std::uint32_t owner = msa::read32(kBankOwners + index * 4u), written = bank_tile_written(index);
        // 0 is a bank from a state saved before these were kept.
        if (owner == actor && (written == tile || written == 0u)) {
            bank = index;
            break;
        }
        const bool taken = owner != 0u && msa::read32(owner + kState) >= kVehicleCodeFirst && msa::read32(owner + kState) < kVehicleCodeEnd;
        if (!taken && free_bank == kBanks) free_bank = index;
    }
    if (bank == kBanks) {
        if (free_bank == kBanks) return;
        bank = free_bank;
        msa::write32(kBankOwners + bank * 4u, actor);
        msa::write32(g_cpu.R[1] + kAnimationFrame, 0u);
    }
    write16(kBankTilesWritten + bank * 2u, tile);
    write16(actor + kTile, kBlockTilesEnd + bank * kBankTiles);
}

void install() {
    msa::before(kDraws, actor_draws);
    msa::replace("blocks_ask", kAskForBlocks, blocks_asked);
    msa::replace("blocks_back", kGiveBackBlocks, blocks_given_back);
    msa::before(kBlocksCleared, blocks_cleared);
    msa::before(kQueueCopy, copy_queued);
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    gba::GbaBus* bus = gbarecomp::active_bus();
    if (bus == nullptr) return;
    gba::g_ws_obj_extra_tiles = bus->ewram_ptr() + (kExtraTiles - 0x02000000u);
    gba::g_ws_obj_extra_tiles_size = kExtraTilesSize;
}

}  // namespace

bool msa::past_the_hardware() {
    return gba::g_ws_obj_attr_y_provider != nullptr;
}

std::uint32_t msa::blocks_in_use() {
    std::uint32_t used = 0u;
    for (std::uint32_t block = 0u; block < kBlocks; ++block) {
        if (block_used(block)) ++used;
    }
    return used;
}

MSA_FEATURE(video_blocks, "video_blocks", nullptr, install, frame);
