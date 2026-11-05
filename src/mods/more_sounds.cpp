// Sound effects no longer cut each other. The game's sound engine (m4a) has 4 players for them, each with one song at a time, and a song that starts on a busy
// player cuts what that player was saying. Here a song that would cut something still heard goes to a free player of the extra ones, in memory the game does not
// use, and the engine runs them as it runs its own. A machine gun's own sound again on the guns' player still cuts itself, as it is made to. A burst of one sound, as the
// fragments of a plane's missile make, is heard as one. See CLAUDE.md, "Sound".
#include "mods.h"

namespace {

constexpr std::uint32_t kSoundInfoPointer = 0x03007FF0u, kMagic = 0x68736D53u;
constexpr std::uint32_t kInfoMaxLines = 0xCu, kInfoMainFunction = 0x20u, kInfoFirstPlayer = 0x24u;

constexpr std::uint32_t kPlayersTable = 0x080A3750u, kPlayerRecord = 12u, kSongTable = 0x080A3798u;
constexpr std::uint32_t kFirstEffectsPlayer = 2u, kPlayers = 6u, kGunsPlayer = 2u;  // Measured: the player's weapons are on 2.
constexpr std::uint32_t kStartSong = 0x08072694u, kStopSong = 0x08072074u, kStopAll = 0x080720DCu, kContinueAll = 0x08072114u;

// In a player.
constexpr std::uint32_t kPlayerSong = 0u, kPlayerStatus = 4u, kPlayerTrackCount = 8u, kPlayerMemory = 0x18u, kPlayerTracks = 0x2Cu, kPlayerIdent = 0x34u, kPlayerNextMain = 0x38u, kPlayerNext = 0x3Cu;
constexpr std::uint32_t kPlayerSize = 0x40u, kTrackSize = 0x50u, kPaused = 0x80000000u;
// In a track and a voice.
constexpr std::uint32_t kTrackVoice = 0x20u, kVoiceStatus = 0u, kVoiceTrack = 0x2Cu, kVoicePrevious = 0x30u, kVoiceNext = 0x34u;
constexpr std::uint32_t kVoiceSounds = 0xC7u, kVoiceStops = 0x40u;

// All zero in 201 recorded states, from 0x0200E2B0 up.
constexpr std::uint32_t kExtras = 0x0203F000u, kExtraCount = 12u, kTracksEach = 2u;
constexpr std::uint32_t kExtraSize = kPlayerSize + kTracksEach * kTrackSize;
// Past the extras, and as zero as they are. With no ident, 0x08072694 returns at once on this "player".
constexpr std::uint32_t kNoPlayer = kExtras + kExtraCount * kExtraSize;
constexpr std::uint32_t kSongAsked = kNoPlayer + 0x40u, kSongs = 151u;  // A byte for each song: the vertical blank it was last asked for.
constexpr std::uint32_t kBlanks = 0x03000200u, kBurstBlanks = 8u;       // The missile's fragments ask every 4.

bool g_on = true;

void write8(std::uint32_t addr, std::uint32_t value) {
    const std::uint32_t word = addr & ~3u, shift = (addr & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

std::uint32_t extra(std::uint32_t index) {
    return kExtras + index * kExtraSize;
}

std::uint32_t table_player(std::uint32_t index) {
    return msa::read32(kPlayersTable + index * kPlayerRecord);
}

bool effects_player(std::uint32_t player) {
    for (std::uint32_t index = kFirstEffectsPlayer; index < kPlayers; ++index) {
        if (table_player(index) == player) return true;
    }
    return false;
}

// If a voice of its tracks still sounds. A track that ended has let go of its voices, and nothing can cut those.
bool heard(std::uint32_t player) {
    const std::uint32_t tracks = msa::read32(player + kPlayerTracks), count = msa::read8(player + kPlayerTrackCount);
    for (std::uint32_t track = 0u; track < count; ++track) {
        for (std::uint32_t voice = msa::read32(tracks + track * kTrackSize + kTrackVoice); voice != 0u; voice = msa::read32(voice + kVoiceNext)) {
            if ((msa::read8(voice + kVoiceStatus) & kVoiceSounds) != 0u) return true;
        }
    }
    return false;
}

// As 0x0807261C does for the game's players. In a saved state from before they were here, they are opened then.
void open_extras() {
    const std::uint32_t sound = msa::read32(kSoundInfoPointer);
    if (sound == 0u || msa::read32(sound) != kMagic) return;
    for (std::uint32_t index = 0u; index < kExtraCount; ++index) {
        const std::uint32_t player = extra(index);
        if (msa::read32(player + kPlayerIdent) == kMagic) continue;
        for (std::uint32_t at = 0u; at < kExtraSize; at += 4u) msa::write32(player + at, 0u);
        msa::write32(player + kPlayerTracks, player + kPlayerSize);
        write8(player + kPlayerTrackCount, kTracksEach);
        msa::write32(player + kPlayerStatus, kPaused);
        msa::write32(player + kPlayerMemory, msa::read32(table_player(0u) + kPlayerMemory));
        msa::write32(player + kPlayerNextMain, msa::read32(sound + kInfoMainFunction));
        msa::write32(player + kPlayerNext, msa::read32(sound + kInfoFirstPlayer));
        msa::write32(sound + kInfoFirstPlayer, player);
        msa::write32(player + kPlayerIdent, kMagic);
    }
}

bool saying(std::uint32_t song) {
    for (std::uint32_t index = kFirstEffectsPlayer; index < kPlayers; ++index) {
        if (msa::read32(table_player(index) + kPlayerSong) == song && heard(table_player(index))) return true;
    }
    for (std::uint32_t index = 0u; index < kExtraCount; ++index) {
        if (msa::read32(extra(index) + kPlayerIdent) == kMagic && msa::read32(extra(index) + kPlayerSong) == song && heard(extra(index))) return true;
    }
    return false;
}

// If this song was asked for a moment ago and is still heard. Every request counts, so a burst is one sound for as long as it goes on, and the next explosion has its own.
bool part_of_a_burst(std::uint32_t song) {
    const std::uint32_t now = msa::read8(kBlanks);
    for (std::uint32_t index = 0u; index < kSongs; ++index) {
        if (msa::read32(kSongTable + index * 8u) != song) continue;
        const std::uint32_t last = msa::read8(kSongAsked + index);
        write8(kSongAsked + index, now);
        return ((now - last) & 0xFFu) < kBurstBlanks && saying(song);
    }
    return false;
}

void song_starts(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t player = g_cpu.R[0], song = g_cpu.R[1];
    if (!effects_player(player)) return;
    if (player != table_player(kGunsPlayer) && part_of_a_burst(song)) {
        g_cpu.R[0] = kNoPlayer;
        return;
    }
    if (!heard(player)) return;
    // A gun's own sound again cuts itself, wherever it is sounding: piled up, a machine gun takes all the voices.
    if (player == table_player(kGunsPlayer)) {
        if (msa::read32(player + kPlayerSong) == song) return;
        for (std::uint32_t index = 0u; index < kExtraCount; ++index) {
            if (msa::read32(extra(index) + kPlayerSong) == song && heard(extra(index))) {
                g_cpu.R[0] = extra(index);
                return;
            }
        }
    }
    for (std::uint32_t index = 0u; index < kExtraCount; ++index) {
        if (msa::read32(extra(index) + kPlayerIdent) == kMagic && !heard(extra(index))) {
            g_cpu.R[0] = extra(index);
            return;
        }
    }
}

// As a song's end does: its voices let go, and the engine ends them itself, also those of the sound chip.
void stop_player(std::uint32_t player) {
    if (msa::read32(player + kPlayerIdent) != kMagic) return;
    msa::write32(player + kPlayerStatus, msa::read32(player + kPlayerStatus) | kPaused);
    const std::uint32_t tracks = msa::read32(player + kPlayerTracks);
    for (std::uint32_t track = 0u; track < kTracksEach; ++track) {
        const std::uint32_t where = tracks + track * kTrackSize;
        std::uint32_t voice = msa::read32(where + kTrackVoice);
        while (voice != 0u) {
            const std::uint32_t next = msa::read32(voice + kVoiceNext);
            write8(voice + kVoiceStatus, msa::read8(voice + kVoiceStatus) | kVoiceStops);
            msa::write32(voice + kVoiceTrack, 0u);
            msa::write32(voice + kVoicePrevious, 0u);
            msa::write32(voice + kVoiceNext, 0u);
            voice = next;
        }
        msa::write32(where + kTrackVoice, 0u);
    }
}

void song_stops(std::uint32_t) {
    const std::uint32_t song = msa::read32(kSongTable + (g_cpu.R[0] & 0xFFFFu) * 8u);
    for (std::uint32_t index = 0u; index < kExtraCount; ++index) {
        if (msa::read32(extra(index) + kPlayerSong) == song) stop_player(extra(index));
    }
}

void all_stop(std::uint32_t) {
    for (std::uint32_t index = 0u; index < kExtraCount; ++index) stop_player(extra(index));
}

void all_continue(std::uint32_t) {
    for (std::uint32_t index = 0u; index < kExtraCount; ++index) {
        const std::uint32_t player = extra(index);
        if (msa::read32(player + kPlayerIdent) == kMagic) msa::write32(player + kPlayerStatus, msa::read32(player + kPlayerStatus) & ~kPaused);
    }
}

void install() {
    msa::before(kStartSong, song_starts);
    msa::before(kStopSong, song_stops);
    msa::before(kStopAll, all_stop);
    msa::before(kContinueAll, all_continue);
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (!g_on) return;
    open_extras();
    // The mixer leaves out the last voices if it runs past this many lines, which is no use here. 0 is no limit.
    const std::uint32_t sound = msa::read32(kSoundInfoPointer);
    if (sound != 0u && msa::read32(sound) == kMagic && msa::read8(sound + kInfoMaxLines) != 0u) write8(sound + kInfoMaxLines, 0u);
}

void changed(bool on) {
    g_on = on;
}

}  // namespace

MSA_LIVE_FEATURE(more_sounds, "more_sounds", nullptr, install, frame, changed);
