// Achievements, the player's wish of 2026-12-29, after what RetroAchievements does: a list of things to do, each with its points, that is kept next to the records, and a notice as one is
// got. The first 23 are theirs, and the rest this port's. They come in two ways: gold in any mode, and silver once the player has rewound, loaded a state or used the test menu in that
// game. A silver one can be got again in gold. The test rooms give none. interface.cpp draws the notice and the list.
//
// It also says which of the four tables of records a run's score is for (score_table), as each mode has its own since that day: that of the mode it was played in, or CUSTOM's if
// anything of the above happened, if the mode changed on the way, or if a mission was won twice in it.
//
// Nothing here feeds the game. What a run has done is kept in memory that a saved state brings.

#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <string>

#include "runtime_arm.h"

namespace {

struct Award {
    const char* id;
    const char* name;
    const char* what;
    int points;
    const char* art;  // A set of interface_art.bin and which of its pictures, "card" for one of the game's, or "1" to "6" for the number of a mission, "!" ahead for its boss's.
    int picture;
};
constexpr Award kAwards[] = {
    // RetroAchievements' own set for this game, with its names, its points and what each one asks for, as its page has them (the player's picture of 2026-12-29). The credit goes in
    // credits.txt, which the game shows. How fast a boss has to fall is not there: those are this port's.
    {"mission1", "JUNGLE HIKE", "Complete Mission 1.", 10, "card", 43},
    {"mission2", "TREK THROUGH THE DEEP JUNGLE", "Complete Mission 2.", 10, "card", 44},
    {"mission3", "RUINS RAID", "Complete Mission 3.", 10, "card", 45},
    {"mission4", "FROM BEACH TO MOUNTAIN", "Complete Mission 4.", 10, "card", 46},
    {"mission5", "SKY AND FORTRESS", "Finish the game.", 25, "card", 47},
    {"hard1", "TOUGH JUNGLE HIKE", "Complete Mission 1 in Hard.", 10, "!1", 0},
    {"hard2", "TOUGH TREK THROUGH THE TREES", "Complete Mission 2 in Hard.", 10, "!2", 0},
    {"hard3", "RISKY RUINS RUN", "Complete Mission 3 in Hard.", 10, "!3", 0},
    {"hard4", "BRUTAL BEACH AND MIGHTY MOUNTAIN", "Complete Mission 4 in Hard.", 10, "!4", 0},
    {"hard5", "MASTER INFILTRATOR", "Finish the game in Hard.", 25, "!5", 0},
    {"paper", "HARDCORE", "Get card 004, PAPER THIN.", 5, "card", 3},
    {"thin", "HARDCORE MODE", "Complete a mission with card 004 turned on.", 10, "card", 29},
    {"allen", "SEE YOU IN HELL", "Defeat Allen Jr. and get his card.", 10, "card", 76},
    {"dungeonin", "WELCOME TO THE DUNGEON", "Get access to the Dungeon.", 10, "card", 54},
    {"tutor", "TUTOR'S LOVE", "Get into the hidden area of Mission 1.", 10, "card", 51},
    {"boss1", "THERE'S ONLY ONE METAL SLUG!", "Beat Formor in 65 seconds.", 10, "card", 78},
    {"boss2", "TWIN TOWERED!", "Beat Emain Macha in 60 seconds.", 10, "card", 79},
    {"boss3", "WHAT'S IT'S NAME AGAIN?", "Beat Kaladgolg in 60 seconds.", 10, "card", 80},
    {"boss4", "ANOTHER KEESI BITES THE DUST!", "Beat The Keesi III in 90 seconds.", 10, "card", 81},
    {"boss5", "THAT AIN'T A GOD!", "Beat Cabracan in 100 seconds.", 10, "card", 82},
    {"soldiers", "ALL DEAD", "Kill 999 soldiers.", 5, "card", 85},
    {"hundred", "ALL PRISONERS SAVED!", "Save the 100 prisoners.", 50, "card", 98},
    {"cards100", "100 CARDS!", "Collect the 100 cards.", 50, "card", 99},
    // This port's.
    {"dungeon", "TO THE BOTTOM", "Complete the Dungeon.", 25, "6", 0},
    {"onecoin", "ONE COIN", "From Mission 1 to the end with no continue.", 50, "coin", 0},
    {"nolife", "NOT A SCRATCH", "Complete a mission without losing a life.", 10, "pickface", 0},
    {"thanks", "THANK YOU!", "Rescue a prisoner.", 5, "prisold", 0},
    {"great", "GREAT!", "Complete a mission with 10 prisoners.", 10, "prisnew", 0},
    {"fifty", "HALF THE LIST", "Have 50 of the 100 prisoners.", 10, "prisold", 4},
    {"cards25", "COLLECTOR", "Have 25 of the 100 cards.", 10, "card", 5},
    {"cards50", "HALF A DECK", "Have 50 of the 100 cards.", 25, "card", 4},
    {"ridehome", "RIDE HOME", "Complete a mission in a Slug.", 5, "vehicons", 0},
    {"garage", "MOTOR POOL", "Ride the six kinds of Slug.", 25, "vehicons", 3},
    {"water", "DEEP WATER", "Find a road under water.", 10, "vehicons", 4},
    {"friends", "OLD FRIENDS", "Win a mission with Rumi, Madoka or Hyakutaro.", 10, "card", 75},
    {"fat", "OH, BIG!", "Eat until nothing fits you.", 5, "card", 60},
    {"coins", "COIN CHAIN", "Take 10 coins in a row.", 10, "coin", 2},
    {"max", "MAX!", "Fill the gauge of Rush Blaster.", 5, "armlit", 0},
    {"knife", "COLD STEEL", "Beat 20 with the knife in a mission.", 10, "card", 28},
    {"half", "HALF A MILLION", "Score 500,000 in a game.", 10, "coin", 4},
    {"million", "MILLIONAIRE", "Score 1,000,000 in a game.", 25, "coin", 6},
    {"first", "NAME IN LIGHTS", "Take the first place of a table of records.", 10, "coin", 0},
    {"together", "SIDE BY SIDE", "Complete a mission with two players.", 5, "pickface", 1},
};
constexpr int kAwardCount = static_cast<int>(std::size(kAwards));

// The run, in memory that states bring, all zero before: the mode it started in and one, and what has happened to it; the missions won in it, a bit each; the lives lost, the steps
// that the boss has been there, with its type over them, and those beaten with the knife, of the mission.
constexpr std::uint32_t kRun = 0x0200FFA0u, kWon = kRun + 4u, kLost = kRun + 8u, kBoss = kRun + 0xCu, kKnifed = kRun + 0x10u;
constexpr std::uint32_t kModeOf = 0xFFu, kWentBack = 0x100u, kTestMenu = 0x200u, kOtherRules = 0x400u, kRepeats = 0x800u;
// These two are of the mission alone: whether some step of it was not in Hard, or not with one hit enough by card 004, so that turning either on at the end is not enough.
constexpr std::uint32_t kNotHard = 0x1000u, kNotThin = 0x2000u;
constexpr int kOriginal = 1, kCustom = 2;  // As settings.ini's arcade.mode has them: 0 ARCADE and 3 MS6-MS7.

constexpr std::uint32_t kManagerState = 0x02000108u, kManagerFree = 0x080040A9u, kManagerPlays = 0x08009319u, kLettersCome = 0x08009499u, kLettersGo = 0x08009545u, kManagerData = 0x020001CCu, kLoadedMission = 6u, kPartLevel = 2u;
constexpr std::uint32_t kSteps = 0x03002B00u, kDebugOptions = 0x03002AF8u, kTestOptions = 1u << 7 | 1u << 10 | 1u << 11;  // Invincible, grenades and ammo.
constexpr std::uint32_t kScene = 0x020047C8u, kSceneCamp = 0x08005159u, kDifficulty = 0x0200CD6Au;
constexpr std::uint32_t kMissionStarts = 0x080125B8u, kMissionWon = 0x08009404u, kBossDown = 0x08009884u;
constexpr std::uint32_t kFirstOne = 0x020048A0u, kActorState = 8u, kActorType = 4u, kDies = 0x08016BB8u, kDiesEnd = 0x08016F00u;
constexpr std::uint32_t kFirstBoss = 0x76u, kLastBoss = 0x7Au, kBossCode = 0x08064288u, kBossCodeEnd = 0x08070B00u;
constexpr std::uint32_t kFileCards = 0x0200CD70u, kFilePrisoners = 0x0200CD90u;
// Kept by score.cpp, fat.cpp and rush_blaster.cpp.
constexpr std::uint32_t kScore = 0x0200F000u, kRescued = 0x0200F010u, kSpecials = 0x0200F298u, kBossRide = 0x0200F26Cu, kCredits = 0x0200F290u;
constexpr std::uint32_t kFatForm = 0x0200FBB2u, kIsFat = 2u, kCoins = 0x0200FBD8u, kGaugeIsMax = 0x0200F942u;
constexpr int kBossSeconds[] = {65, 60, 60, 90, 100}, kStepsOfASecond = 30, kKinds = 6, kNoticeFrames = 270;
constexpr std::uint32_t kFirstWater = 16u, kSecondWater = 25u, kTutorsLove = 3u;  // Levels.
constexpr std::uint32_t kStage = 0x0200CD69u, kAllenGoes = 0x08054420u;
constexpr int kPaperThin = 3, kDungeonCard = 54, kDungeon = 5;
constexpr std::uint32_t kSoldiersAsked = 999u, kSoldiersAFile = 25u;  // The count is written every so many, and as a mission is won.

bool g_log = false, g_read = false;
int g_got[kAwardCount] = {};
std::uint32_t g_rides[2] = {};  // The kinds of Slug ridden, a bit each: in any way, and in gold.
std::uint32_t g_soldiers[2] = {}, g_soldiers_written = 0u;  // The soldiers killed in all the games, the same way.
std::deque<int> g_notices;
int g_notice_frames = 0;
std::uint32_t g_step = 0u;
bool g_step_known = false, g_was_dying[2] = {};

std::string file_name() {
    if (const char* chosen = std::getenv("MSA_ACHIEVEMENTS")) return chosen;
    return (std::filesystem::path(msa::records_file()).parent_path() / "achievements.ini").string();
}

int number_of(const char* id) {
    for (int i = 0; i < kAwardCount; ++i)
        if (std::strcmp(kAwards[i].id, id) == 0) return i;
    return -1;
}

void read_file() {
    if (g_read) return;
    g_read = true;
    std::ifstream file(file_name());
    for (std::string line; std::getline(file, line);) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        const std::size_t equals = line.find(" = ");
        if (equals == std::string::npos || line[0] == '#') continue;
        const std::string id = line.substr(0, equals), value = line.substr(equals + 3u);
        if (id == "rides") {
            std::sscanf(value.c_str(), "%u %u", &g_rides[0], &g_rides[1]);
            continue;
        }
        if (id == "killed") {
            std::sscanf(value.c_str(), "%u %u", &g_soldiers[0], &g_soldiers[1]);
            g_soldiers_written = g_soldiers[0];
            continue;
        }
        if (const int number = number_of(id.c_str()); number >= 0) g_got[number] = value == "gold" ? 2 : value == "silver" ? 1 : 0;
    }
}

void write_file() {
    const std::filesystem::path path(file_name());
    std::error_code error;
    if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path(), error);
    std::ofstream file(path, std::ios::trunc);
    if (!file) {
        std::fprintf(stderr, "[msa] achievements: could not write %s\n", path.string().c_str());
        return;
    }
    file << "# The achievements got, written by the game: gold, or silver after a rewind, a loaded state or the test menu.\n";
    file << "# And the kinds of Slug ridden, a bit each, and the soldiers killed, in any way and in gold.\n";
    for (int i = 0; i < kAwardCount; ++i)
        if (g_got[i] != 0) file << kAwards[i].id << " = " << (g_got[i] == 2 ? "gold" : "silver") << '\n';
    file << "rides = " << g_rides[0] << ' ' << g_rides[1] << '\n';
    file << "killed = " << g_soldiers[0] << ' ' << g_soldiers[1] << '\n';
    g_soldiers_written = g_soldiers[0];
}

int mode_now() {
    static unsigned version = ~0u;
    static int mode = kCustom;
    if (version != msa::settings_version()) {
        version = msa::settings_version();
        const std::string value = msa::setting("arcade.mode");
        mode = value.empty() ? kCustom : std::clamp(std::atoi(value.c_str()), 0, 3);
    }
    return mode;
}

void mark(std::uint32_t what) {
    const std::uint32_t now = msa::read32(kRun);
    if ((now & what) == what) return;
    msa::write32(kRun, now | what);
    if (g_log) std::fprintf(stderr, "[achievements] step %u: the run has %03X now\n", msa::read16(kSteps), (now | what) & 0xF00u);
}

// What one got now would be: 0 nothing, 1 silver, 2 gold.
int tier() {
    if (msa::room_now() != 0) return 0;
    return (msa::read32(kRun) & (kWentBack | kTestMenu)) != 0u ? 1 : 2;
}

int mission() { return msa::read8(msa::read32(kManagerData) + kLoadedMission); }
std::uint32_t soldier(int who) { return who == 0 ? kFirstOne : msa::second_soldier(); }

int bits_of(std::uint32_t from, int count, int apart, int first) {
    int found = 0;
    for (int i = 0; i < count; ++i) {
        const int bit = i * apart + first;
        found += msa::read16(from + static_cast<std::uint32_t>(bit >> 4) * 2u) >> (bit & 15) & 1;
    }
    return found;
}

// Which of the six one rides, from 0, or -1.
int ride_kind(int who) {
    const std::uint32_t icon = msa::ride_icon(who);
    if (icon == 0u) return -1;
    const std::uint32_t low = who == 0 ? msa::read16(0x03004730u) : msa::second_vehicle(), vehicle = 0x02000000u | low;
    if (msa::is_mariner(vehicle)) return 5;
    if (msa::is_copter(vehicle)) return 4;
    return icon == 5u ? 3 : icon == 4u ? 2 : icon == 3u ? 1 : 0;
}

void rides(int who) {
    const int kind = ride_kind(who), way = tier();
    if (kind < 0 || way == 0) return;
    const std::uint32_t bit = 1u << kind, all = (1u << kKinds) - 1u;
    if ((g_rides[0] & bit) == 0u || (way == 2 && (g_rides[1] & bit) == 0u)) {
        g_rides[0] |= bit;
        if (way == 2) g_rides[1] |= bit;
        if (g_log) std::fprintf(stderr, "[achievements] ridden: %02X, %02X in gold\n", g_rides[0], g_rides[1]);
        write_file();
    }
    if (g_rides[way - 1] == all) msa::achieved("garage");
}

// The boss there is, by its type, or 0. All of its parts have it too.
std::uint32_t boss_here() {
    for (int i = 0; i < msa::actors_made(); ++i) {
        const std::uint32_t actor = msa::actor_at(i), state = msa::read32(actor + kActorState), type = msa::read16(actor + kActorType);
        if (type >= kFirstBoss && type <= kLastBoss && state >= kBossCode && state < kBossCodeEnd) return type;
    }
    return 0u;
}

void collection() {
    if (tier() == 0) return;
    const int prisoners = bits_of(kFilePrisoners, 100, 1, 0), cards = bits_of(kFileCards, 100, 2, 1);
    if (prisoners >= 50) msa::achieved("fifty");
    if (prisoners >= 100) msa::achieved("hundred");
    if (cards >= 25) msa::achieved("cards25");
    if (cards >= 50) msa::achieved("cards50");
    if (cards >= 100) msa::achieved("cards100");
    if (bits_of(kFileCards, 1, 1, kPaperThin * 2 + 1) != 0) msa::achieved("paper");
    if (msa::read8(kStage) > 4u && bits_of(kFileCards, 1, 1, kDungeonCard * 2 + 1) != 0) msa::achieved("dungeonin");
}

// Whether one hit is enough and by the card, or by a mode's own rule with the card on too.
bool paper_thin() {
    if (bits_of(kFileCards, 1, 1, kPaperThin * 2) == 0) return false;
    return msa::feature_on("arcade_life") || !msa::feature_on("no_cards");
}

// Each step of the level's, as it plays.
void plays() {
    const std::uint32_t run = msa::read32(kRun);
    if ((run & kModeOf) == 0u) msa::write32(kRun, run | static_cast<std::uint32_t>(mode_now() + 1));
    else if (static_cast<int>(run & kModeOf) - 1 != mode_now()) mark(kOtherRules);
    if ((msa::read16(kDebugOptions) & kTestOptions) != 0u) mark(kTestMenu);

    for (int who = 0; who < 2; ++who) {
        const std::uint32_t actor = soldier(who), state = actor == 0u ? 0u : msa::read32(actor + kActorState);
        const bool dying = state >= kDies && state < kDiesEnd;
        if (dying && !g_was_dying[who]) msa::write32(kLost, msa::read32(kLost) + 1u);
        g_was_dying[who] = dying;
        if (actor == 0u) continue;
        rides(who);
        const std::uint32_t mine = static_cast<std::uint32_t>(who) * 4u;
        if (msa::read32(kRescued + mine) != 0u) msa::achieved("thanks");
        if (msa::read32(kScore + mine) >= 500000u) msa::achieved("half");
        if (msa::read32(kScore + mine) >= 1000000u) msa::achieved("million");
        if (msa::feature_on("fat_mode") && msa::read8(kFatForm + static_cast<std::uint32_t>(who) * 12u) == kIsFat) msa::achieved("fat");
        if ((msa::read32(kCoins + mine) >> 16) >= 10u) msa::achieved("coins");
        if (msa::feature_on("rush_blaster") && msa::read8(kGaugeIsMax + static_cast<std::uint32_t>(who) * 16u) != 0u) msa::achieved("max");
    }
    const std::uint32_t level = msa::read16(msa::read32(msa::read32(kManagerData)) + kPartLevel);
    if (level == kFirstWater || level == kSecondWater) msa::achieved("water");
    if (level == kTutorsLove) msa::achieved("tutor");
    if (mission() == kDungeon) msa::achieved("dungeonin");
    if (msa::read8(kDifficulty) == 0u) mark(kNotHard);
    if (!paper_thin()) mark(kNotThin);

    const std::uint32_t type = boss_here(), before = msa::read32(kBoss);
    if (type != 0u) msa::write32(kBoss, before >> 16 == type ? before + 1u : type << 16 | 1u);
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    read_file();
    if (msa::achievement_notice() == 0) {
        g_notices.clear();
        g_notice_frames = 0;
    }
    // None starts from when MISSION COMPLETE's letters come, or it would be over the prisoners being counted: the next one waits for the next mission, or Base Camp.
    const std::uint32_t manager = msa::read32(kManagerState);
    if (!g_notices.empty() && (g_notice_frames != 0 || manager < kLettersCome || manager > kLettersGo)) {
        if (g_notice_frames == 0) msa::play_sound("achievement", true);
        if (++g_notice_frames > kNoticeFrames) {
            g_notices.pop_front();
            g_notice_frames = 0;
        }
    }
    // The game counts its steps, one after another, and from 0 as a mission starts: anything else is a rewind or a state loaded.
    const std::uint32_t step = msa::read16(kSteps), moved = (step - g_step) & 0xFFFFu;
    const bool known = g_step_known, new_step = moved != 0u;
    static unsigned rewinds = 0u;
    if (rewinds != gbarecomp::g_runtime_rewind.count) {
        rewinds = gbarecomp::g_runtime_rewind.count;
        mark(kWentBack);
        g_was_dying[0] = g_was_dying[1] = false;
    }
    g_step = step;
    g_step_known = true;
    if (known && moved > 8u && step > 8u) {
        if (g_log) std::fprintf(stderr, "[achievements] steps went from %u to %u\n", (step - moved) & 0xFFFFu, step);
        mark(kWentBack);
        g_was_dying[0] = g_was_dying[1] = false;
    }
    if (manager == kManagerPlays && new_step) plays();
    static int waits = 0;
    if (++waits >= 60) {
        waits = 0;
        if (manager == kManagerPlays || msa::read32(kScene) == kSceneCamp) collection();
    }
}

void mission_starts(std::uint32_t) {
    if (msa::second_is_the_player()) return;
    msa::write32(kLost, 0u);
    msa::write32(kBoss, 0u);
    msa::write32(kKnifed, 0u);
    msa::write32(kRun, msa::read32(kRun) & ~(kNotHard | kNotThin));
}

void boss_down(std::uint32_t) {
    const std::uint32_t boss = msa::read32(kBoss), type = boss >> 16;
    if (type < kFirstBoss || type > kLastBoss) return;
    const int number = static_cast<int>(type - kFirstBoss), steps = static_cast<int>(boss & 0xFFFFu);
    std::fprintf(stderr, "[msa] achievements: the boss of mission %d took %d.%d seconds\n", number + 1, steps / kStepsOfASecond, steps % kStepsOfASecond * 10 / kStepsOfASecond);
    static constexpr const char* kIds[] = {"boss1", "boss2", "boss3", "boss4", "boss5"};
    if (steps <= kBossSeconds[number] * kStepsOfASecond) msa::achieved(kIds[number]);
}

void mission_won(std::uint32_t) {
    const int number = mission();
    if (number < 0 || number > 5) return;
    static constexpr const char* kIds[] = {"mission1", "mission2", "mission3", "mission4", "mission5", "dungeon"};
    const std::uint32_t won = msa::read32(kWon), bit = 1u << number;
    // Over and over the same one would make a score of any size. What is done in it counts all the same.
    if ((won & bit) != 0u) mark(kRepeats);
    msa::write32(kWon, won | bit);
    const bool arcade = msa::feature_on("arcade_life");
    msa::achieved(kIds[number]);
    static constexpr const char* kHardIds[] = {"hard1", "hard2", "hard3", "hard4", "hard5"};
    const std::uint32_t run = msa::read32(kRun);
    if (number < 5 && (run & kNotHard) == 0u) msa::achieved(kHardIds[number]);
    if ((run & kNotThin) == 0u) msa::achieved("thin");
    if (g_soldiers[0] != g_soldiers_written) write_file();
    if (number == 4 && arcade && (won & 0xFu) == 0xFu && msa::read32(kCredits) == 0u && msa::read32(kCredits + 4u) == 0u) msa::achieved("onecoin");
    if (arcade && msa::read32(kLost) == 0u) msa::achieved("nolife");
    for (std::uint32_t who = 0u; who < 2u; ++who) {
        if (msa::read32(kRescued + who * 4u) >= 10u) msa::achieved("great");
        if (msa::read32(kBossRide + who * 4u) != 0u) msa::achieved("ridehome");
        if (msa::read32(kSpecials + who * 4u) != 0u) msa::achieved("friends");
    }
    if (msa::second_soldier() != 0u && !msa::first_is_out()) msa::achieved("together");
}

void install() {
    g_log = std::getenv("MSA_ACHIEVEMENTS_LOG") != nullptr;
    msa::before(kMissionStarts, mission_starts);
    msa::before(kBossDown, boss_down);
    msa::before(kMissionWon, mission_won);
    msa::before(kAllenGoes, [](std::uint32_t) { msa::achieved("allen"); });
}

}  // namespace

int msa::score_table() {
    const std::uint32_t run = msa::read32(kRun);
    if ((run & (kWentBack | kTestMenu | kOtherRules | kRepeats)) != 0u) return kCustom;
    return (run & kModeOf) != 0u ? static_cast<int>(run & kModeOf) - 1 : mode_now();
}

void msa::run_anew() {
    for (std::uint32_t at = 0u; at < 0x14u; at += 4u) msa::write32(kRun + at, 0u);
}

void msa::test_menu_used() { mark(kTestMenu); }

void msa::beaten_with_the_knife() {
    const std::uint32_t so_far = msa::read32(kKnifed) + 1u;
    msa::write32(kKnifed, so_far);
    if (so_far >= 20u) msa::achieved("knife");
}

void msa::soldier_beaten() {
    const int way = tier();
    if (way == 0 || !msa::feature_on("achievements")) return;
    read_file();
    ++g_soldiers[0];
    if (way == 2) ++g_soldiers[1];
    if (g_soldiers[way - 1] >= kSoldiersAsked) msa::achieved("soldiers");
    if (g_soldiers[0] >= g_soldiers_written + kSoldiersAFile) write_file();
}

void msa::achieved(const char* id) {
    const int number = number_of(id);
    if (number < 0 || !msa::feature_on("achievements") || g_got[number] == 2) return;
    const int now = tier();
    if (now <= g_got[number]) return;
    read_file();
    if (now <= g_got[number]) return;
    g_got[number] = now;
    write_file();
    if (g_notices.empty()) g_notice_frames = 0;
    g_notices.push_back(number);
    std::fprintf(stderr, "[msa] achievements: %s, in %s\n", kAwards[number].name, now == 2 ? "gold" : "silver");
}

int msa::achievement_count() { return kAwardCount; }

msa::Achievement msa::achievement(int number) {
    read_file();
    const Award& award = kAwards[std::clamp(number, 0, kAwardCount - 1)];
    return {award.name, award.what, award.points, award.art, award.picture, g_got[std::clamp(number, 0, kAwardCount - 1)]};
}

int msa::achievement_notice() {
    static unsigned version = ~0u;
    static int notice = 2;
    if (version != msa::settings_version()) {
        version = msa::settings_version();
        const std::string text = msa::setting("game.achievement_notice");
        notice = text.empty() ? 2 : std::clamp(std::atoi(text.c_str()), 0, 2);
    }
    return notice;
}

int msa::achievement_told(int* frame, int* frames) {
    *frame = g_notice_frames;
    *frames = kNoticeFrames;
    return g_notices.empty() || g_notice_frames == 0 ? -1 : g_notices.front();
}

MSA_FEATURE(achievements, "achievements", nullptr, install, frame);
