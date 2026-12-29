// The game's music from the player's files, in stereo. tools/music.py turns a soundtrack into build/music/songNN.msm, one for each of the game's songs
// that music.ini names, at the framework's mixing rate, with the place where it goes round. Here the game's own song still plays, silent: its voices'
// volumes are zeroed before the engine mixes them (volumes.cpp, by music_file_plays), so the engine, and whatever of the game looks at it, goes on as always. The file is played by what
// the game's music player says of that song each frame: playing, paused, fading, or another song. So the pause, the fades between scenes and a saved
// state need nothing of their own. A song with no file is the game's, as it was. See CLAUDE.md, "Music from files".
//
// The two levels under water have the song of the caves, 17, and a file of their own, 18, which is no song of the game's: which of the two is played goes by the level.
// The game goes on with a song from a part to the next one that has it too, so there the file goes out as the picture does and the other one starts.
//
// A song can also be an Ogg Vorbis file, songNN.ogg, as the add-on that is given out has them, a tenth of the size: stereo at 65536 Hz, with its round in
// two of its tags, LOOPSTART and LOOPLENGTH, in samples. It is read whole at the start and unpacked as it plays, about a millisecond for each
// quarter of a second. Where there are both, the first kind plays.
//
// Song 0 is the title's and File Select's, one track of drums going round. A song of the game's that gets to its end by itself, as Mission Failed's,
// leaves a file that plays once playing to its end.
//
// [sound] music_volume in settings.ini, in percent, 100 as the files are, and under it each song's own, [volumes] of music.ini, as some files are
// made louder than others: build/music/volumes.txt, read at the start. MSA_MUSIC_LOG=1 writes each song the game starts to the log, and
// MSA_SONG=n makes every one of them song n, both for tests.
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include "mod_audio.h"

#define STB_VORBIS_HEADER_ONLY
#define STB_VORBIS_NO_PUSHDATA_API
#include "../third_party/stb_vorbis.c"

namespace {

constexpr std::uint32_t kSongTable = 0x080A3798u, kSongs = 18u;  // 0 to 17 are the music, 0 the title's drums, all on player 0.
constexpr int kNoSong = -1;
// The files: one for each song, and the one of the levels under water, in place of the caves'.
constexpr std::uint32_t kFiles = kSongs + 1u;
constexpr int kCaves = 17, kUnderWater = 18;
constexpr int kWaterLevels[] = {16, 25};
// The level manager: its state, and in its data the entry of the part it is in or going to, from when the picture starts to go dark, with the level's number.
constexpr std::uint32_t kManagerState = 0x02000108u, kManagerData = 0x020001CCu, kFree = 0x080040A9u, kPartLevel = 2u;
constexpr int kLeavesIn = 30;  // Frames a file takes to go out for the other one of the same song: the picture takes 32.
// The music's player, the first of the table at 0x080A3750, and its 9 tracks.
constexpr std::uint32_t kMusicPlayer = 0x0200E150u;
// In a player: its song's header, its tracks alive in the low half of the status with the top bit for stopped (as the pause does, and a later
// "continue" goes on from there), and its fade: a level from 64 down in the bits over the low 2 of +0x28, while +0x24 is not 0.
constexpr std::uint32_t kPlayerSong = 0u, kPlayerStatus = 4u, kPlayerFadeSpeed = 0x24u, kPlayerFadeLevel = 0x28u;
constexpr std::uint32_t kStopped = 0x80000000u, kTracksAlive = 0xFFFFu;
constexpr std::uint32_t kStartSong = 0x08072694u;  // (player, song's header)

// What a saved state brings, in memory the game does not use (zero in 201 recorded states from 0x0200E2B0 up): the song the file is playing for, as
// its number and one, 19 the one under water, with a bit for a fade seen on its last frame alive and one for the game having ended it by that fade, which the player's own
// words do not tell from a song that ended by itself; and for how many frames of the game it has played. Frames, and not the file's own place, so
// that what is kept depends on nothing of the host, as fast
// forward, which leaves the sound out: a recording has to replay bit by bit. The file's place follows from them, a frame being 1097.25 samples, and is
// only looked up when a state is loaded, or a rewind, which show as these not being what was last written.
constexpr std::uint32_t kKeptSong = 0x0200E2E0u, kKeptFrames = 0x0200E2E4u;
constexpr std::uint32_t kKeptNumber = 0xFFu, kKeptFading = 0x100u, kKeptFaded = 0x200u;
constexpr double kSamplesPerFrame = 65536.0 * 280896.0 / 16777216.0;

struct Track {
    std::string path;
    std::uint32_t frames = 0u, loop_start = 0u, loop_end = 0u;
    float volume = 1.0f;  // Its own, under the options' music volume.
    std::shared_ptr<std::vector<std::uint8_t>> packed;  // An Ogg's, whole.
};

constexpr std::size_t kHeaderBytes = 24u;
constexpr long kMostPacked = 64l << 20;
constexpr std::size_t kBufferFrames = 16384u;  // A quarter of a second.
// How fast the level follows what is asked, per sample: about 20 ms to get most of the way, so a pause and the engine's fade steps make no click.
constexpr float kLevelStep = 1.0f / 1300.0f, kSilent = 0.0005f;
constexpr float kUnderARewind = 0.45f;  // Lower while the picture goes back.

Track g_tracks[kFiles];
bool g_any = false, g_on = true, g_log = false;
int g_forced = 0;
unsigned g_frames = 0u;

// The file being played. All of it is touched on the emulation thread only: the frame, the hooks, and the framework's mixing, which asks for samples.
std::FILE* g_file = nullptr;
stb_vorbis* g_ogg = nullptr;    // Or this one.
int g_song = kNoSong;           // Which file, by its number.
int g_leaving = 0;              // Frames left of it before the other one.
std::uint32_t g_position = 0u;  // The next frame of the file.
bool g_running = false;         // Going on through the file, or holding its place.
bool g_ended = false;           // A file that plays once got to its end.
float g_level = 0.0f, g_level_asked = 0.0f;
std::vector<std::int16_t> g_buffer(kBufferFrames * 2u);
std::size_t g_buffer_at = 0u, g_buffer_frames = 0u;
std::uint32_t g_written_song = ~0u, g_written_frames = ~0u;
bool g_started = false;  // The game started the song since the last frame.
int g_volume = 100;
unsigned g_volume_version = ~0u;

int song_of(std::uint32_t header) {
    static std::uint32_t headers[kSongs];
    if (headers[1] == 0u) {
        for (std::uint32_t song = 0u; song < kSongs; ++song) headers[song] = msa::read32(kSongTable + song * 8u);
    }
    for (std::uint32_t song = 0u; song < kSongs; ++song) {
        if (headers[song] == header) return static_cast<int>(song);
    }
    return kNoSong;
}

bool has_file(int song) {
    return song >= 0 && song < static_cast<int>(kFiles) && !g_tracks[song].path.empty();
}

// Which file plays for a song of the game's, here.
int file_for(int song) {
    if (song != kCaves || !has_file(kUnderWater) || msa::read32(kManagerState) == kFree) return song;
    const std::uint32_t part = msa::read32(msa::read32(kManagerData));
    if (part < 0x08000000u || part >= 0x0A000000u) return song;
    const int level = msa::read16(part + kPartLevel);
    return std::find(std::begin(kWaterLevels), std::end(kWaterLevels), level) != std::end(kWaterLevels) ? kUnderWater : song;
}

int song_of_file(int file) { return file == kUnderWater ? kCaves : file; }

// Whether the game's song goes round for as long as it is left to: a track of it with a jump (B2 and an address) back into itself, as tools/music.py
// looks for. Those that do not are 10, Mission Complete, 14, Mission Failed, 15 and 16, the staff roll.
bool goes_round(int song) {
    static std::uint8_t known[kSongs];  // 1 no, 2 yes.
    if (song < 0 || song >= static_cast<int>(kSongs)) return false;
    if (known[song] == 0u) {
        const std::uint32_t header = msa::read32(kSongTable + static_cast<std::uint32_t>(song) * 8u);
        const std::uint32_t tracks = msa::read8(header);
        known[song] = 1u;
        for (std::uint32_t track = 0u; track < tracks && known[song] == 1u; ++track) {
            const std::uint32_t start = msa::read32(header + 8u + track * 4u);
            const std::uint32_t end = track + 1u < tracks ? msa::read32(header + 12u + track * 4u) : header;
            if (end < start || end - start > 0x10000u) continue;
            for (std::uint32_t at = start; at + 5u <= end; ++at) {
                if (msa::read8(at) != 0xB2u) continue;
                const std::uint32_t target = msa::read8(at + 1u) | msa::read8(at + 2u) << 8 | msa::read8(at + 3u) << 16 | msa::read8(at + 4u) << 24;
                if (target >= start && target < at) {
                    known[song] = 2u;
                    break;
                }
            }
        }
    }
    return known[song] == 2u;
}

bool is_open() { return g_file != nullptr || g_ogg != nullptr; }

void close_file() {
    if (g_file) std::fclose(g_file);
    if (g_ogg) stb_vorbis_close(g_ogg);
    g_file = nullptr;
    g_ogg = nullptr;
    g_song = kNoSong;
    g_running = false;
    g_leaving = 0;
    g_level = g_level_asked = 0.0f;
    g_buffer_at = g_buffer_frames = 0u;
}

void seek(std::uint32_t position) {
    const Track& track = g_tracks[g_song];
    g_position = position < track.frames ? position : 0u;
    g_ended = false;
    g_buffer_at = g_buffer_frames = 0u;
    if (g_ogg) stb_vorbis_seek(g_ogg, g_position);
    if (g_file) std::fseek(g_file, static_cast<long>(kHeaderBytes + static_cast<std::size_t>(g_position) * 4u), SEEK_SET);
}

bool open_file(int song, std::uint32_t position) {
    if (g_song != song) {
        close_file();
        if (const auto& packed = g_tracks[song].packed) {
            int error = 0;
            g_ogg = stb_vorbis_open_memory(packed->data(), static_cast<int>(packed->size()), &error, nullptr);
        } else {
            g_file = std::fopen(g_tracks[song].path.c_str(), "rb");
        }
        if (!is_open()) {
            std::fprintf(stderr, "[msa] music: cannot open %s\n", g_tracks[song].path.c_str());
            g_tracks[song].path.clear();
            return false;
        }
        g_song = song;
    }
    seek(position);
    return true;
}

// The next frames of the file into the buffer, going round at the loop's end.
bool fill_buffer() {
    const Track& track = g_tracks[g_song];
    const std::uint32_t stop = track.loop_end ? track.loop_end : track.frames;
    if (g_position >= stop) {
        if (!track.loop_end) return false;
        seek(track.loop_start);
    }
    // An Ogg takes some work, so less of it at once.
    const std::size_t want = std::min<std::size_t>(g_ogg ? kBufferFrames / 4u : kBufferFrames, stop - g_position);
    if (g_ogg) g_buffer_frames = static_cast<std::size_t>(std::max(0, stb_vorbis_get_samples_short_interleaved(g_ogg, 2, g_buffer.data(), static_cast<int>(want * 2u))));
    else g_buffer_frames = std::fread(g_buffer.data(), 4u, want, g_file);
    g_buffer_at = 0u;
    if (g_ogg && g_buffer_frames == 0u && track.loop_end && g_position > track.loop_start) {
        // Shorter than it says: round from here.
        seek(track.loop_start);
        g_buffer_frames = static_cast<std::size_t>(std::max(0, stb_vorbis_get_samples_short_interleaved(g_ogg, 2, g_buffer.data(), static_cast<int>(want * 2u))));
    }
    return g_buffer_frames > 0u;
}

// For the framework's mixer, at 65536 Hz, left first. What is not given is silence.
std::size_t read_frames(void*, std::int16_t* out, std::size_t frames) {
    if (!is_open() || (!g_running && g_level < kSilent)) return 0u;
    for (std::size_t i = 0u; i < frames; ++i) {
        const float asked = !g_running ? 0.0f : gbarecomp::g_runtime_rewind.active ? g_level_asked * kUnderARewind : g_level_asked;
        g_level += (asked - g_level) * kLevelStep;
        if (!g_running && g_level < kSilent) {
            // Held: the rest is silence, and the file stays where it is.
            g_level = 0.0f;
            return i;
        }
        if (g_buffer_at >= g_buffer_frames && !fill_buffer()) {
            g_running = false;
            g_ended = true;
            g_level = 0.0f;
            return i;
        }
        out[2u * i] = static_cast<std::int16_t>(static_cast<float>(g_buffer[2u * g_buffer_at]) * g_level);
        out[2u * i + 1u] = static_cast<std::int16_t>(static_cast<float>(g_buffer[2u * g_buffer_at + 1u]) * g_level);
        ++g_buffer_at;
        ++g_position;
    }
    return frames;
}

float volume(int song) {
    if (g_volume_version != msa::settings_version()) {
        g_volume_version = msa::settings_version();
        const std::string value = msa::setting("sound.music_volume");
        g_volume = value.empty() ? 100 : std::max(0, std::min(200, std::atoi(value.c_str())));
    }
    return static_cast<float>(g_volume) / 100.0f * g_tracks[song].volume;
}

void song_starts(std::uint32_t) {
    if (g_log && g_cpu.R[0] != kMusicPlayer) {
        // Any other player's, by its place in the table of 151.
        for (std::uint32_t song = 0u; song < 151u; ++song) {
            if (msa::read32(kSongTable + song * 8u) != g_cpu.R[1]) continue;
            std::fprintf(stderr, "[msa] music: sound %u on player %08X at frame %u\n", song, g_cpu.R[0], g_frames);
            break;
        }
    }
    if (g_cpu.R[0] != kMusicPlayer) return;
    const int song = song_of(g_cpu.R[1]);
    if (g_forced > 0 && song > 0) g_cpu.R[1] = msa::read32(kSongTable + static_cast<std::uint32_t>(g_forced) * 8u);
    if (g_log) std::fprintf(stderr, "[msa] music: song %d at frame %u, scene %08X\n", song, g_frames, msa::read32(0x020047C8u));
    // From its start, whatever the file was doing: the frame that comes next sets its level.
    const int starts = file_for(g_forced > 0 && song > 0 ? g_forced : song);
    if (g_on && has_file(starts) && open_file(starts, 0u)) {
        g_leaving = 0;
        g_running = true;
        g_level = g_level_asked = volume(starts);
        g_started = true;
    }
}

// Where a song's file is after so many frames of playing: round its loop, or with none, from its start again while the game's song goes on, and at
// its end once that one is over.
std::uint32_t place_after(int song, std::uint32_t frames, bool alive, bool* ended) {
    const Track& track = g_tracks[song];
    std::uint64_t at = static_cast<std::uint64_t>(static_cast<double>(frames) * kSamplesPerFrame);
    *ended = false;
    if (track.loop_end == 0u) {
        if (alive) return static_cast<std::uint32_t>(at % track.frames);
        *ended = at >= track.frames;
        return *ended ? 0u : static_cast<std::uint32_t>(at);
    }
    if (at >= track.loop_end) at = track.loop_start + (at - track.loop_start) % (track.loop_end - track.loop_start);
    return static_cast<std::uint32_t>(at);
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    ++g_frames;
    if (!g_any) return;
    const std::uint32_t status = msa::read32(kMusicPlayer + kPlayerStatus);
    const int song = song_of(msa::read32(kMusicPlayer + kPlayerSong));
    const bool alive = (status & kTracksAlive) != 0u, stopped = (status & kStopped) != 0u;
    const bool fading = msa::read16(kMusicPlayer + kPlayerFadeSpeed) != 0u;
    const float fade = fading ? static_cast<float>(msa::read16(kMusicPlayer + kPlayerFadeLevel) >> 2) / 64.0f : 1.0f;
    if (g_log) {
        static std::uint32_t last = ~0u;
        const std::uint32_t now = static_cast<std::uint32_t>(song + 1) | (alive ? 0x100u : 0u) | (stopped ? 0x200u : 0u) | (fading ? 0x400u : 0u);
        if (now != last) std::fprintf(stderr, "[msa] music: frame %u, song %d%s%s%s\n", g_frames, song, alive ? " alive" : " over", stopped ? " stopped" : "", fading ? " fading" : "");
        last = now;
    }
    // A state loaded or a rewind: the file goes to where it was then.
    const std::uint32_t kept_song = msa::read32(kKeptSong), kept_frames = msa::read32(kKeptFrames);
    const bool restored = kept_song != g_written_song || kept_frames != g_written_frames;
    const int kept_file = static_cast<int>(kept_song & kKeptNumber) - 1;
    int file = file_for(song);
    const bool other_file = file != kept_file && song_of_file(kept_file) == song && !g_started;
    if (other_file && (fading || !alive)) file = kept_file;  // The game is ending that song, for the next part's.
    const bool same = kept_file == file && !g_started;
    std::uint32_t frames = same ? kept_frames : 0u;
    bool was_fading = same && (kept_song & kKeptFading) != 0u, faded = same && (kept_song & kKeptFaded) != 0u;
    if (g_log && kept_file != file) std::fprintf(stderr, "[msa] music: file %d for song %d at frame %u, after %d\n", file, song, g_frames, kept_file);
    if (other_file && !same && !restored && is_open() && g_song == kept_file && has_file(file)) g_leaving = kLeavesIn;
    if (g_leaving > 0 && (restored || g_started || !alive || !has_file(file))) g_leaving = 0;
    if (g_leaving > 0) {
        // Still the other one's, going out. Not as the pause holds it.
        g_running = !stopped;
        if (!stopped) {
            ++frames;
            g_level_asked = volume(g_song) * static_cast<float>(--g_leaving) / static_cast<float>(kLeavesIn);
            if (g_leaving == 0 && open_file(file, 0u)) g_level = 0.0f;
        }
    } else if (!has_file(file)) {
        if (g_song != kNoSong) close_file();
        frames = 0u;
        was_fading = faded = false;
    } else {
        // A rewind leaves a song that goes round as it was, and does not take it back: it went on under it, and each jump of it was heard as a stumble.
        static unsigned rewinds = 0u;
        const bool rewound = rewinds != gbarecomp::g_runtime_rewind.count && g_song == file && g_running && !g_ended && g_tracks[file].loop_end != 0u && alive && !stopped;
        rewinds = gbarecomp::g_runtime_rewind.count;
        if (!g_started && !rewound && (g_song != file || restored)) {
            bool ended = false;
            if (!open_file(file, place_after(file, frames, alive, &ended))) return;
            g_running = false;
            g_ended = ended;
        }
        if (g_started) {
            // The player's words are the new song's only from its first step, on the next frame.
            ++frames;
        } else if (alive && !stopped) {
            // A file that plays once and ended, with a song of the game's that goes round: once more. Not for one the game plays once, as Mission
            // Failed's: that file may be the shorter of the two.
            if (g_ended && goes_round(song)) seek(0u);
            g_running = true;
            g_level_asked = volume(file) * fade;
            ++frames;
        } else if (alive) {
            g_running = false;  // Held, as in the pause.
        } else if (was_fading || faded || g_tracks[file].loop_end != 0u) {
            faded = was_fading || faded;
            g_running = false;  // The game ended it.
        } else {
            // The game's song got to its end by itself: a file that plays once plays out.
            if (!g_ended) g_running = true;
            g_level_asked = volume(file);
            ++frames;
        }
        was_fading = fading && alive;
    }
    g_started = false;
    g_written_song = has_file(file) ? static_cast<std::uint32_t>(file + 1) | (was_fading ? kKeptFading : 0u) | (faded ? kKeptFaded : 0u) : 0u;
    g_written_frames = frames;
    if (kept_song != g_written_song) msa::write32(kKeptSong, g_written_song);
    if (kept_frames != g_written_frames) msa::write32(kKeptFrames, g_written_frames);
}

void changed(bool on) {
    g_on = on;
    if (!on) close_file();
}

// A song as an Ogg, if there is one: its length and its round, by its tags.
void take_ogg(std::uint32_t song) {
    char name[32];
    std::snprintf(name, sizeof(name), "music/song%02u.ogg", song);
    const std::string path = msa::next_to_exe(name);
    std::FILE* const file = std::fopen(path.c_str(), "rb");
    if (!file) return;
    auto packed = std::make_shared<std::vector<std::uint8_t>>();
    std::fseek(file, 0, SEEK_END);
    const long size = std::ftell(file);
    std::fseek(file, 0, SEEK_SET);
    if (size > 0 && size < kMostPacked) packed->resize(static_cast<std::size_t>(size));
    const bool read = !packed->empty() && std::fread(packed->data(), 1u, packed->size(), file) == packed->size();
    std::fclose(file);
    int error = 0;
    stb_vorbis* const ogg = read ? stb_vorbis_open_memory(packed->data(), static_cast<int>(packed->size()), &error, nullptr) : nullptr;
    if (ogg) {
        const stb_vorbis_info info = stb_vorbis_get_info(ogg);
        const stb_vorbis_comment tags = stb_vorbis_get_comment(ogg);
        const std::uint32_t frames = stb_vorbis_stream_length_in_samples(ogg);
        std::uint64_t start = 0u, length = 0u;
        for (int i = 0; i < tags.comment_list_length; ++i) {
            const char* const tag = tags.comment_list[i];
            if (std::strncmp(tag, "LOOPSTART=", 10u) == 0) start = std::strtoull(tag + 10, nullptr, 10);
            if (std::strncmp(tag, "LOOPLENGTH=", 11u) == 0) length = std::strtoull(tag + 11, nullptr, 10);
        }
        stb_vorbis_close(ogg);
        if (info.sample_rate == GBA_MOD_AUDIO_SAMPLE_RATE && info.channels == 2 && frames != 0u && start + length <= frames) {
            const float volume = g_tracks[song].volume;
            g_tracks[song] = {path, frames, static_cast<std::uint32_t>(length ? start : 0u), static_cast<std::uint32_t>(length ? start + length : 0u), volume, packed};
            g_any = true;
            std::fprintf(stderr, "[msa] music: song %u, %.1f s%s, packed\n", song, frames / 65536.0, length ? "" : ", once");
            return;
        }
    }
    std::fprintf(stderr, "[msa] music: %s is not a song of this version\n", path.c_str());
}

void install() {
    g_log = std::getenv("MSA_MUSIC_LOG") != nullptr;
    if (const char* forced = std::getenv("MSA_SONG")) g_forced = std::atoi(forced);
    for (std::uint32_t song = 0u; song < kFiles; ++song) {
        char name[32];
        std::snprintf(name, sizeof(name), "music/song%02u.msm", song);
        const std::string path = msa::next_to_exe(name);
        std::FILE* file = std::fopen(path.c_str(), "rb");
        if (!file) {
            take_ogg(song);
            continue;
        }
        char magic[4] = {};
        std::uint32_t header[5] = {};
        const bool read = std::fread(magic, 1u, 4u, file) == 4u && std::fread(header, 4u, 5u, file) == 5u;
        std::fclose(file);
        if (!read || std::memcmp(magic, "MSAM", 4u) != 0 || header[0] != 1u || header[1] != GBA_MOD_AUDIO_SAMPLE_RATE || header[2] == 0u || header[4] > header[2] || header[3] > header[4]) {
            std::fprintf(stderr, "[msa] music: %s is not a song of this version\n", path.c_str());
            continue;
        }
        g_tracks[song] = {path, header[2], header[3], header[4], 1.0f, nullptr};
        g_any = true;
        std::fprintf(stderr, "[msa] music: song %u, %.1f s%s\n", song, header[2] / 65536.0, header[4] ? "" : ", once");
    }
    if (std::FILE* volumes = std::fopen(msa::next_to_exe("music/volumes.txt").c_str(), "r")) {
        unsigned song = 0u, percent = 0u;
        while (std::fscanf(volumes, "%u %u", &song, &percent) == 2) {
            if (song >= kFiles || percent > 100u) continue;
            g_tracks[song].volume = static_cast<float>(percent) / 100.0f;
            std::fprintf(stderr, "[msa] music: song %u at %u%%\n", song, percent);
        }
        std::fclose(volumes);
    }
    msa::before(kStartSong, song_starts);
    if (!g_any) return;
    gba_mod_audio_set_stereo_source(read_frames, nullptr);
}

}  // namespace

namespace msa {

// The game's song goes on, silent: volumes.cpp gives the voices of the music's tracks no volume while this says so.
bool music_heard() {
    const std::uint32_t status = msa::read32(kMusicPlayer + kPlayerStatus);
    if ((status & kTracksAlive) != 0u && (status & kStopped) == 0u) return true;
    return g_on && is_open() && g_running && !g_ended;
}

bool music_file_plays() {
    return g_on && g_any && has_file(file_for(song_of(msa::read32(kMusicPlayer + kPlayerSong))));
}

}  // namespace msa

MSA_LIVE_FEATURE(music, "music", nullptr, install, frame, changed);
