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
// 0x08072140(player, speed) fades a player out. The game asks it of the player a song belongs to, as 0x08002F88(song) does to end the laser's sound, 85, on
// player 5, a sound that loops until then (0x0801A744). When player 5 was busy, the laser went to an extra player, and the fade went to player 5: the laser
// went on for good, also past a change of part (the player's report, measured in their recording).
constexpr std::uint32_t kFadeOut = 0x08072140u;
// 0x08002F5C(song, speed) is what asks that fade, by the song: 0x08002F88(song) calls it, from 16 places, for the six sounds that loop until the game
// ends them: 70 and 85 on player 5, a vehicle's and the laser's, and 78, 131, 134 and 147 on player 3, the bosses'. Going by the player's last song
// was not enough: the train's beam, 147, went to an extra player, another sound came to player 3 before the beam ended, and its end found nothing
// to stop, so it went on for the rest of the fight and after it (the player's bug mark). Here the song itself is ended, wherever it went.
constexpr std::uint32_t kFadeSong = 0x08002F5Cu;
// And what a boss was sounding as it died never gets its end: on the game's own player the next sound took its place, which no sound does on an
// extra one. So a boss's end, 0x08009884 or 0x08009A50 from a level's own step, ends the bosses' four, and a level's load, 0x08009090, all six.
constexpr std::uint32_t kBossEnds = 0x08009884u, kLevelEnds = 0x08009A50u, kLevelLoads = 0x08009090u;
constexpr std::uint32_t kBossLoops[] = {78u, 131u, 134u, 147u}, kOtherLoops[] = {70u, 85u};
// 0x080093A4(level manager) is every way out of a level that is not won: back to camp from the pause, and Mission Failed. 0x080095D0 is its end, in the dark. Nothing of a level
// sounds past them.
constexpr std::uint32_t kLevelLeft = 0x080093A4u, kLevelOver = 0x080095D0u;

// In a player.
constexpr std::uint32_t kPlayerSong = 0u, kPlayerStatus = 4u, kPlayerTrackCount = 8u, kPlayerMemory = 0x18u, kPlayerTracks = 0x2Cu, kPlayerIdent = 0x34u, kPlayerNextMain = 0x38u, kPlayerNext = 0x3Cu;
constexpr std::uint32_t kPlayerFadeSpeed = 0x24u;
constexpr std::uint32_t kPlayerSize = 0x40u, kTrackSize = 0x50u, kPaused = 0x80000000u;
// In a track and a voice.
constexpr std::uint32_t kTrackFlags = 0u, kTrackVoice = 0x20u, kVoiceStatus = 0u, kVoiceTrack = 0x2Cu, kVoicePrevious = 0x30u, kVoiceNext = 0x34u;
constexpr std::uint32_t kVoiceSounds = 0xC7u, kVoiceStops = 0x40u;

// All zero in 201 recorded states, from 0x0200E2B0 up.
constexpr std::uint32_t kExtras = 0x0203F000u, kExtraCount = 12u, kTracksEach = 2u;
constexpr std::uint32_t kExtraSize = kPlayerSize + kTracksEach * kTrackSize;
// Past the extras, and as zero as they are. With no ident, 0x08072694 returns at once on this "player".
constexpr std::uint32_t kNoPlayer = kExtras + kExtraCount * kExtraSize;
constexpr std::uint32_t kSongAsked = kNoPlayer + 0x40u, kSongs = 151u;  // A byte for each song: the vertical blank it was last asked for.
constexpr std::uint32_t kBlanks = 0x03000200u, kBurstBlanks = 8u;       // The missile's fragments ask every 4.
// For each of the game's players, where its last song went: the extra's number + 1, or 0 on its own, and that song. What the game ends on that player ends
// there too. Also zero in those states.
constexpr std::uint32_t kLastWent = kSongAsked + 0x98u, kLastSong = kLastWent + 8u;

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

int table_index(std::uint32_t player) {
    for (std::uint32_t index = 0u; index < kPlayers; ++index) {
        if (table_player(index) == player) return static_cast<int>(index);
    }
    return -1;
}

// The song asked of a player of the game goes to that player itself, or to an extra one.
void went(std::uint32_t player, std::uint32_t song, std::uint32_t to) {
    const int index = table_index(player);
    if (index < 0) return;
    std::uint32_t where = 0u;
    for (std::uint32_t extra_index = 0u; extra_index < kExtraCount; ++extra_index) {
        if (to == kExtras + extra_index * kExtraSize) where = extra_index + 1u;
    }
    write8(kLastWent + static_cast<std::uint32_t>(index), where);
    msa::write32(kLastSong + static_cast<std::uint32_t>(index) * 4u, song);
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

void choose_player(std::uint32_t);

void song_starts(std::uint32_t pc) {
    if (!g_on) return;
    const std::uint32_t player = g_cpu.R[0], song = g_cpu.R[1];
    choose_player(pc);
    if (g_cpu.R[0] != kNoPlayer) went(player, song, g_cpu.R[0]);
}

void choose_player(std::uint32_t) {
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

// As a song's end does: its voices let go, and the engine ends them itself, also those of the sound chip. In a pause that is all, as the song waits. Else its tracks are over too: the game's own stop, 0x08072778, leaves them
// as they are, and 0x08072114, which lets all go on after a pause, takes a song that was stopped for one that was only waiting. So a boss's beam or a tank's engine that had
// ended came back at the next pause, and went on for good (the player's bug mark, saved with the final boss's beam over and then back at the camp).
void stop_player(std::uint32_t player, bool waits = false) {
    if (msa::read32(player + kPlayerIdent) != kMagic) return;
    msa::write32(player + kPlayerStatus, waits ? msa::read32(player + kPlayerStatus) | kPaused : kPaused);
    const std::uint32_t tracks = msa::read32(player + kPlayerTracks), count = msa::read8(player + kPlayerTrackCount);
    for (std::uint32_t track = 0u; track < count; ++track) {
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
        if (!waits) write8(where + kTrackFlags, 0u);
    }
}

// A song by its number, on whichever of the extra players have it.
void stop_song(std::uint32_t number) {
    if (number >= kSongs) return;
    const std::uint32_t song = msa::read32(kSongTable + number * 8u);
    for (std::uint32_t index = 0u; index < kExtraCount; ++index) {
        if (msa::read32(extra(index) + kPlayerSong) == song) stop_player(extra(index));
    }
}

// And on the game's own players of the effects too.
void stop_song_everywhere(std::uint32_t number) {
    if (number >= kSongs) return;
    stop_song(number);
    const std::uint32_t song = msa::read32(kSongTable + number * 8u);
    for (std::uint32_t index = kFirstEffectsPlayer; index < kPlayers; ++index) {
        if (msa::read32(table_player(index) + kPlayerSong) == song) stop_player(table_player(index));
    }
}

void song_stops(std::uint32_t) {
    stop_song_everywhere(g_cpu.R[0] & 0xFFFFu);
}

void song_fades(std::uint32_t) {
    stop_song(g_cpu.R[0] & 0xFFFFu);
}

// On the game's players too: with the extra ones no other sound comes to take the place of one that goes round.
void boss_ends(std::uint32_t) {
    for (const std::uint32_t number : kBossLoops) stop_song_everywhere(number);
}

// A part goes on to the next one: a slug's and the laser's, on the game's own player, get their end from the game, as whoever fires still does as the picture goes dark.
void level_loads(std::uint32_t) {
    for (const std::uint32_t number : kBossLoops) stop_song_everywhere(number);
    for (const std::uint32_t number : kOtherLoops) stop_song(number);
}

void level_left(std::uint32_t) {
    for (const std::uint32_t number : kBossLoops) stop_song_everywhere(number);
    for (const std::uint32_t number : kOtherLoops) stop_song_everywhere(number);
}

// A player of the game fades out: its last song, if it went to an extra one and is still there, stops with it.
void fades_out(std::uint32_t) {
    if (!g_on) return;
    const int index = table_index(g_cpu.R[0]);
    if (index < 0) return;
    const std::uint32_t where = msa::read8(kLastWent + static_cast<std::uint32_t>(index));
    if (where == 0u || where > kExtraCount) return;
    const std::uint32_t player = extra(where - 1u);
    if (msa::read32(player + kPlayerSong) == msa::read32(kLastSong + static_cast<std::uint32_t>(index) * 4u)) stop_player(player);
    write8(kLastWent + static_cast<std::uint32_t>(index), 0u);
}

void all_stop(std::uint32_t) {
    for (std::uint32_t index = 0u; index < kExtraCount; ++index) stop_player(extra(index), true);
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
    msa::before(kFadeOut, fades_out);
    msa::before(kFadeSong, song_fades);
    msa::before(kBossEnds, boss_ends);
    msa::before(kLevelEnds, boss_ends);
    msa::before(kLevelLoads, level_loads);
    msa::before(kLevelLeft, level_left);
    msa::before(kLevelOver, level_left);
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

// Whichever player of the effects has a song, with tracks going, not stopped and not on its way out, or 0.
std::uint32_t player_with(std::uint32_t song) {
    const auto has = [song](std::uint32_t player) {
        const std::uint32_t status = msa::read32(player + kPlayerStatus);
        return msa::read32(player + kPlayerSong) == song && (status & kPaused) == 0u && (status & 0xFFFFu) != 0u && msa::read16(player + kPlayerFadeSpeed) == 0u;
    };
    for (std::uint32_t index = kFirstEffectsPlayer; index < kPlayers; ++index) {
        if (has(table_player(index))) return table_player(index);
    }
    for (std::uint32_t index = 0u; index < kExtraCount; ++index) {
        if (msa::read32(extra(index) + kPlayerIdent) == kMagic && has(extra(index))) return extra(index);
    }
    return 0u;
}

}  // namespace

bool msa::song_plays(std::uint32_t number) {
    return number < kSongs && player_with(read32(kSongTable + number * 8u)) != 0u;
}

bool msa::track_plays(std::uint32_t track, std::uint32_t number) {
    if (number >= kSongs) return false;
    const std::uint32_t song = read32(kSongTable + number * 8u);
    const auto has = [track, song](std::uint32_t player) {
        const std::uint32_t tracks = read32(player + kPlayerTracks);
        return read32(player + kPlayerSong) == song && track >= tracks && track < tracks + read8(player + kPlayerTrackCount) * kTrackSize;
    };
    for (std::uint32_t index = kFirstEffectsPlayer; index < kPlayers; ++index) {
        if (has(table_player(index))) return true;
    }
    for (std::uint32_t index = 0u; index < kExtraCount; ++index) {
        if (read32(extra(index) + kPlayerIdent) == kMagic && has(extra(index))) return true;
    }
    return false;
}

MSA_LIVE_FEATURE(more_sounds, "more_sounds", nullptr, install, frame, changed);
