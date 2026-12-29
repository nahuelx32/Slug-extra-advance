// Game changes live here, one file per feature, on top of the untouched recompiled game.
// Adding or editing a feature only recompiles its file and relinks, in about a second.
//
// A feature registers itself with MSA_FEATURE and can use, from its install() function:
//   msa::before(pc, fn)       run fn when the game enters the code block at pc; fn can read and
//                             change the CPU state and memory, then the original code continues.
//   msa::replace(pc, fn)      run fn instead of the guest function at pc (any function listed in
//                             game.toml as [[mod_function_hook]], which is every known function).
//   msa::read8/16/32(addr)    read guest memory (EWRAM, IWRAM, VRAM, ROM) without side effects.
//   msa::write32(addr, value) write guest EWRAM, IWRAM or VRAM without side effects.
//   and the PPU's g_ws_* providers (gba_ppu.h) and g_rom_read32_override (gba_bus.h).
//
// settings.ini, next to the exe, turns features on and off with a line in [features]. Running with
// MSA_DISABLE=name1,name2 also turns them off to compare behavior, and MSA_SETTINGS=path reads another file.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <type_traits>
#include <vector>

#include "runtime.h"
#include "runtime_arm.h"

namespace msa {

struct Feature {
    const char* name;
    // Before the game starts: set RunOptions fields. May be null.
    void (*configure)(gbarecomp::RunOptions& opts);
    // After the runtime cleared its seams: install hooks and providers. May be null.
    void (*install)();
    // At the start of every emulated frame, while it is on. May be null.
    void (*frame)(const gbarecomp::ExtendedViewFrameInfo& info);
    // Not null if it can change as the game runs, from the options menu. It installs even if it starts off, and this
    // tells it how it is then, with no machine yet, and at each change.
    void (*changed)(bool on) = nullptr;
    bool off = false;      // From settings.ini or MSA_DISABLE when the game starts, and from then on by set_feature.
    bool removed = false;  // By MSA_DISABLE: it is not there at all.
};

int register_feature(const Feature& feature);

// Called once from main(), in this order. exe is its argv[0].
void load_settings(const char* exe);
void configure_features(gbarecomp::RunOptions& opts);
// The command line with what settings.ini says for the window, ended by a null.
std::vector<char*> arguments_with_settings(int argc, char** argv);
// Where a file next to the exe is, or in one of the folders of mods/, beside the exe's own.
std::string next_to_exe(const char* name);
// The lines of settings.ini that the mode ORIGINAL sets, with their values (interface.cpp).
std::vector<std::pair<std::string, int>> original_rules();
// A line of settings.ini, as "section.key", or empty if it is not there.
std::string setting(const char* key);
// Changes a line of settings.ini, for what reads it from now on and in the file, keeping the rest of the file as it is. That is the file
// the game read, and the one in the folder above it if it is there, as the play scripts copy that one over it at each start.
void save_setting(const char* key, const std::string& value);
// Waits for what save_setting and save_keybind write, in a thread of theirs. From main(), as the game ends.
void finish_saving();
// Counts those changes, for what keeps a setting in a variable.
unsigned settings_version();
// The same for a line of keybinds.ini, which the host only reads when the game starts. A test, with MSA_SETTINGS, does not write the player's: MSA_KEYBINDS=path says which file it may.
void save_keybind(const char* section, const char* name, const std::string& value);
// The key, or the pad's control, that marks a bug, or an attack: by their names, or empty. Setting one also writes it in settings.ini. From bug_marks.cpp.
std::string mark_button(bool attack, bool pad);
void set_mark_button(bool attack, bool pad, const std::string& name);
// If that button marks nothing just now: the options wait for a new one, or it changes their tabs. From interface.cpp.
bool options_take(bool pad, const std::string& name);
bool feature_on(const char* name);
bool feature_exists(const char* name);
// If it can change as the game runs.
bool feature_live(const char* name);
void set_feature(const char* name, bool on);
// The interface draws on all of the canvas, also on the screens that have black around the original picture. From view.cpp.
void set_canvas_open(bool open);
// The game's HUD panel in levels, left out of the picture while the arcade's is drawn in its place, by score.cpp. From view.cpp.
void hide_game_hud(bool hidden);
bool game_hud_hidden();
// The lives left after this one under the arcade's rules, the first player's. From arcade.cpp.
int first_lives_left();
// What the second player's HUD shows, asked each step in its context: ammo (-1 none to count), bombs, the bar of a vehicle's life from 0 to 40, the bomb's word
// (0 BOMB, 1 CANNON, 2 MISSILE, 3 LASER, 4 FIRE), whether it rides and its lives left. False with no second player. From two_players.cpp.
struct HudShown {
    int ammo, bombs, bar;
    std::uint32_t word;
    bool riding;
    int lives;
};
bool second_hud(HudShown* shown);
// Cells of a player's HUD panel as the game draws them, 8 by 8 each, row 0 to 2 and column 0 to 17 of its map, count of them side by side into pixels, 8 rows
// of count * 8, with 0x8000 where they draw: the first one's from the game's own map, the second one's as two_players.cpp builds it. False if there is none.
bool hud_cells(int who, int row, int column, int count, std::uint16_t* pixels);
// If the continue's picture is up. From arcade.cpp.
bool continue_on_screen();
// Two players under the arcade's rules: who runs out of lives stays out while the other plays, until their Start. See CLAUDE.md, "Two players". From arcade.cpp.
bool first_is_out();
// The steps left of its countdown, 0 when it has ended.
int first_countdown();
// The gun that lands with it where it left none to land on, which only it can take, or 0.
std::uint32_t first_landing_gun();
// If there is a continue left, and taking one. Both players take from the same ones.
bool any_continue();
bool take_continue(int who = 0);
// How many are left, the arcade's credits, below 0 for as many as wanted.
int credits_left();
// A file is playing in place of the game's song, which goes on with no sound. From music.cpp.
bool music_file_plays();
// The music is still heard: the game's song has tracks going and is not stopped, or its file is still playing out.
bool music_heard();
// How loud the effects are, in percent, for what sounds apart from the game's engine. From volumes.cpp.
int effects_volume();
// The game has taken the controls, as a boss dies, on a way out or at a part's start, or the mission is over: a Start to come in waits (PLEASE WAIT).
bool game_waits();
// The first one, out of lives, took a continue while the game waited, and comes in next.
bool first_waits();
// The first one, out of lives, let its countdown run out with the second one playing: out of the game, its score lost, until its Start brings it in anew.
bool first_gone();
// The second one's last death with the first one out: the whole screen's continue, or with none left the game's Mission Failed.
void nobody_left();
// Its Start while that continue is up.
bool second_takes_big_continue();
// Its jump, or the first one's: the next number at once.
void continue_skips();
// What is left of a corner's countdown after a jump, in steps: the next number at once, and past 0 its last step.
std::uint32_t countdown_skips(std::uint32_t steps);
// Choosing a soldier on coming back by a continue, with their portraits in the player's corner. From soldier_pick.cpp. pick_starts says no if it is not to be
// chosen, and then who asked comes in at once; how is for who asked, which gets it back in first_picked or second_picked once it is chosen.
bool pick_starts(int who, int how);
bool pick_on(int who);
void pick_buttons(int who, std::uint32_t fresh);
void picks_end();
void picks_forget();
// The game stands still while they choose, as nobody plays.
bool pick_still();
void picks_hold(bool still);
// From arcade.cpp: the first one comes, and the first one, not playing just now, is that soldier from here on, 0 Walter or 1 Tyra. And the second one came first, so
// the first one, still choosing after the whole screen's continue, is out like any other.
constexpr int kPickNoGun = 0, kPickOnTheGun = 1;
void first_picked(int how);
void first_becomes(std::uint32_t soldier);
void first_goes_on_choosing();
// From two_players.cpp: the second one comes. And it is dying of its last life.
void second_picked(int how);
bool second_dies_for_good();
// Any soldier in play dies where it is, whatever it had left, out of what it rides first: true once it is dying. From arcade.cpp.
bool soldier_dies(int who);
// Runs something of the game's with the second one as "the player". From two_players.cpp.
void as_the_second(std::uint32_t function, std::uint32_t r0, std::uint32_t r1, std::uint32_t r2);
// Where a soldier's death leaves what it leaves, and where one can come back, by who is playing: 0 or 1. False if there is no floor to go by.
bool place_of_death(std::uint32_t soldier, int* x, int* y);
bool place_to_come_back(int who, int* x, int* y);
// If the view shows that place, inside the walls it gives the player.
bool soldier_can_be_at(int x, int y);
// The heavy machine gun that a soldier out of lives leaves, for the time of a countdown. It gives its actor, or 0.
std::uint32_t drop_gun(int x, int y);
// If it is there, in view, and where.
bool gun_lying(std::uint32_t item, int* x, int* y);
// A word that keeps a gun's actor, kept up to date each step: 0 once it has gone by itself, or with the view, and this if someone took it.
constexpr std::uint32_t kGunTaken = 1u;
void gun_step(std::uint32_t word);
// The second one's drop from the sky, in place. False if there is no sheet for it, and then it is in place and must stand. by_start: it blinks for less. keeps_what_it_has: it did not die.
bool second_drops(std::uint32_t soldier, int x, int y, bool by_start, bool keeps_what_it_has = false);
// If a soldier is coming down on a parachute, and that the second one's next drop ends on one of its own.
bool soldier_parachuting(std::uint32_t soldier);
// The top of the floor at a place: floors only stop what comes from above, so feet under that fall through. False if it goes on up, as a wall does.
bool floor_top(int x, int y, int* top);
// The top of a ground that moves (the bodies at 0x030022B8, as the final battle's platforms) under a place, the highest at or under y. From arcade.cpp.
bool moving_floor_under(int x, int y, int* top);
// The soldiers' deaths drawn from the player's sheets as they are now, for their shadows: each picture at its place in the GBA's picture, its pixels
// not 0 where it draws. And whether an actor's frames are one of those, not shown. From soldier_deaths.cpp.
struct DeathPicture {
    const std::uint16_t* pixels;
    int left, top, width, height;
    bool mirrored;
    int priority;
    std::uint32_t depth;  // As the game's sprites have it, 0x80026DC's: the greater goes in front.
};
int death_pictures(DeathPicture* pictures, int most);
bool death_drawn_by_sheet(std::uint32_t actor);
// Whether this is one of the parts under water, and whether a player's soldier swims there, drawn by scuba.cpp and by nobody else.
bool stone_says_its_name();  // The voice about to be heard is a stone's being taken, which the game has as the grenades'.
bool is_under_water();
bool is_water_bomb(std::uint32_t actor);  // What a swimmer throws, which scuba.cpp draws and moves.
bool swims(std::uint32_t actor);
// Whether they are swimming with down held, whatever stops them.
bool swims_down(std::uint32_t actor);
// Their picture as it is this step, from the soldier's place. False if they do not.
bool scuba_picture(std::uint32_t actor, struct Picture* picture);
// Whether an actor is a part of the submarine, which mariner.cpp makes of the plane, and whether this is one of the shores where one gets in it, a scene of that file's.
bool is_mariner(std::uint32_t actor);
bool mariner_scene();
bool mariner_picture(std::uint32_t actor, struct Picture* picture);  // For the bubble.
bool mariner_hides_gun(std::uint32_t gun);  // The plane's gun, which slugs.cpp draws, is under the surface.
bool mariner_hides_shot(std::uint32_t shot);  // A bullet of its gun just made, which its fire covers.
bool mariner_rises(int who);  // Whoever left the water in one, whom it takes up to the surface: mariner.cpp has them until they are out of it.
bool mariner_rests(std::uint32_t actor);  // One that did, which nobody gets on again.
// Whether an actor is the helicopter that copter.cpp makes of the plane, or a part of it, one of its bombs or one of its gun's bullets, all drawn there, and whether an
// attack's record is its rotor's. copter_waits is whether there is one on the bridge of the last mission, and copter_with whether a player brings one from the last part.
bool is_copter(std::uint32_t actor);
bool copter_bomb(std::uint32_t actor);
bool copter_shot(std::uint32_t actor);
bool of_copter(std::uint32_t record);
// Hyakutaro. Whether a hit's record is one of his, or his kick's, and whether it is the second player he goes with, by him or by what he throws. And what he shows, or that, by a set of
// the prisoners' sheet and a number in it, which goes round. From hyakutaro.cpp.
bool of_hyakutaro(std::uint32_t record);
bool kick_of_hyakutaro(std::uint32_t record);
bool hyakutaro_is_seconds(std::uint32_t attacker);
bool hyakutaro_shows(std::uint32_t actor, const char** set, std::size_t* index);
bool copter_waits();
void make_copter(std::uint32_t plane);  // A plane just made is one from now on.
bool copter_with(int who);
void copter_is_for(int who, bool copter);
bool seat_throws_out(std::uint32_t hull);  // Whether that is how one leaves an actor that is a plane or one of those, as it is lost or goes off by itself.
bool copter_seats(std::uint32_t actor);  // A soldier in the seat that throws them out of one, or of a plane, which copter.cpp draws.
bool copter_picture(std::uint32_t actor, struct Picture* picture);  // For the bubble.
int copter_pictures(struct DeathPicture* pictures, int most);       // For shadows.cpp, once for each step.
// What the art of the level draws, by the world's column and row, with Y growing up, and a move that a shape makes, by its edge's points from its place, along that art. Under
// water, where the game's map is for someone far wider than what is seen. From view.cpp.
bool rock_at(int x, int y);
// With by_subs, for the soldiers and what they ride, the U25U stops them too.
void moves_by_rock(const std::vector<std::array<int, 2>>& shape, double x, double y, double* vx, double* vy, bool by_subs = false);
// The hulls of the U25Us there are now, looked up by the first one, which says if there is any, and asked for a point by the second one. From subs.cpp.
bool large_subs();
bool in_large_sub(int x, int y);
// The edge of who swims, from their feet, and of the Slug Mariner, from its middle, at a place. From scuba.cpp and mariner.cpp.
const std::vector<std::array<int, 2>>& swimmer_edge();
const std::vector<std::array<int, 2>>& mariner_edge(double x, double y);
bool rock_is_broken(std::uint32_t record);  // Whether an object of a level's script is one of the water's loose rocks that was broken before. From water.cpp.
// The columns of the world at the sides of what the view shows. From view.cpp.
void view_sides(int* left, int* right);
// The splash of who falls in water with its surface at y, and its sound, from the diver's. From divers.cpp.
void water_splash(std::uint32_t actor, int y);
// A player's soldier with nothing eaten, as with a new life: 0 the first one's, 1 the second one's. From fat.cpp.
void fat_anew(int who);
// The same for the players' soldiers drawn fat, as they are in this step: once for each step. From fat.cpp.
int fat_pictures(DeathPicture* pictures, int most);
// What killed an actor, by the last hit it took, if it was just now, or else Shot. From soldier_deaths.cpp.
// Clubbed is Tyra's blow with the butt of her gun, which draws no blood.
enum class DeathKind { Shot, Knife, Pierced, Thrown, Blown, Burn, Vanish, Blasted, Clubbed };
DeathKind death_kind(std::uint32_t actor);
// Whether what killed it, just now, is a bullet: the pistol's, the machine gun's or a slug's gun. Also from soldier_deaths.cpp.
bool killed_by_bullet(std::uint32_t actor);
// Who a bullet kills stays on his feet for a while and stops some more of them, as in the arcade. From bodies.cpp. Whether it is so, by the modes' rules; one more
// body, for a death that starts, or 0 if this one just falls; and once for each step of it, how far it leans, 0 to 5, or that it falls now, or is thrown back.
bool bodies_stand();
int body_stands(std::uint32_t actor);
constexpr int kBodyFalls = -1, kBodyThrown = -2;
int body_step(int body);
// The same two for those drawn from other sheets (enemy_sheets.h), which soldier_deaths.cpp's give too.
int sheet_death_pictures(DeathPicture* pictures, int most);
bool sheet_death_of(std::uint32_t actor);
// The blood of a soldier's death for another's, from its place as it dies. From soldier_deaths.cpp, and only with it on.
void splash_blood(std::uint32_t actor, DeathKind kind, int nearer = 0, int lower = 0);
// A soldier's death that the game has another one for, as his at a window: he leaps out in flames, or burns as he falls, and goes on to the floor. False if it
// is not one for this, with those deaths off or with no room, and then nothing is done. From soldier_deaths.cpp.
bool leaps_in_flames(std::uint32_t actor, DeathKind kind);
// Whether the deaths that the GBA does not have are on, for whoever has some: the modes' rule, "Arcade deaths". Also from soldier_deaths.cpp.
bool new_deaths();
// Whether enemies do what they do in the arcade and not on the GBA, the modes' rule "Arcade enemies". From shields.cpp.
bool arcade_enemies();
// The color of a uniform by its palette's id, 1 yellow, 2 blue or 3 red, or 0 for green and what is no uniform, and the palette a soldier has on if it is
// one of those, or else the green one given. From soldier_colors.cpp.
std::uint32_t soldier_color(std::uint32_t palette);
std::uint32_t uniform_of(std::uint32_t actor, std::uint32_t green);
// If a hit that is coming, at 0x0805DB08, does nothing to its target: the shield of a soldier who holds it up or low, and a native who guards from what
// comes from ahead, as the game has it. From shields.cpp and natives.cpp.
bool shield_stops(std::uint32_t attacker, std::uint32_t soldier);
bool native_guards(std::uint32_t native);
// In the air battle, what the first one brings is a plane if it was nothing.
void first_needs_a_plane();
void second_by_parachute();
bool second_entering();
// The first one's, left out of the view.
void first_comes_down();
bool first_entering();
// A picture kept by a feature: where it goes from its place, its size, and its pixels, by rows, with 0x8000 where they draw.
struct Picture {
    int left, top, width, height;
    const std::uint16_t* pixels;
    bool in_order = false;  // Behind the sprites of its depth that the game draws after it, as its own frame would be, and not in front of them all.
    bool each = false;  // For this frame alone, whose address is in r0 of g_cpu, and not for all of the actor's in the step: a laser is some twenty.
};
// A picture in place of all that an actor draws in a step, from the point it draws at: asked of each feature that gave a function, for each frame an
// actor draws, with the flip the game draws it with. True if this actor is its own, and then its frames are not drawn; with pixels, the picture
// is, once a step. From sprite_art.cpp, and only with it on.
using ActorArt = bool (*)(std::uint32_t actor, bool flipped, Picture* picture);
void actor_art(ActorArt provider);
// From one of those: its picture is so many pixels to the side of where the game draws it, and goes by leaps, each with a foot that stays where it is, so that the frames between two
// steps leave it in its place in the level. From view.cpp.
void picture_moved(std::uint32_t actor, int pixels);
int picture_moved_by(std::uint32_t actor);  // That, for what else is drawn of it in the step.
// The same, for a part of another actor, whose picture stays where it is on that one: between two steps it goes as that one does.
void picture_goes_with(std::uint32_t actor, std::uint32_t other);
// If an actor is Allen as he hits with the gun in his hands, which arcade_difficulty.cpp draws.
bool allen_hits(std::uint32_t actor);
// The sign that goes over a soldier's head, as it is this step, from the middle of its bottom. who is 0 or 1.
bool soldier_sign(int who, Picture* picture);
// From two_players.cpp. Its actor, or 0.
std::uint32_t second_soldier();
// After the tally of a mission won, when the soldiers cheer (score.cpp).
bool soldiers_cheer();
// If an actor is the second one's: itself, what it rides and its gun, and what those made. From two_players.cpp.
bool is_seconds(std::uint32_t actor);
// If "the player" of the game's code is the second one just now, as in its step or when it took an item.
bool second_is_the_player();
std::uint32_t second_vehicle();
// How far up and down the view can have two soldiers.
constexpr int kRowsInOneView = 160;
// If they are too far apart for one view, who it left out: 0 for nobody, 1 for the first one and 2 for the second one.
int left_out_soldier();
// If this actor is that one, or what it rides.
bool left_out_moves(std::uint32_t actor);
// The height of the ground a soldier last stood on, or lower in a fall, so that a jump does not count. who is 0 or 1.
int soldier_ground(int who);
// Its Start, if it is the one left out: true if that was taken, and it comes down to the other one.
bool first_asks_to_come_down();
// Who is in the game walking the world, by who: 0 if it is not, as when out of lives, dead or still in the air on its way back.
std::uint32_t soldier_playing(int who);
// What it rides: its actor, or 0.
std::uint32_t soldier_vehicle(int who);
// From targets.cpp, whom an enemy goes for with two players: 1 the first one, 2 the second one, 0 with nothing to choose. anew for what the game chooses at random.
int enemy_goes_for(std::uint32_t actor, bool anew = false);
// It goes for this one from now on, as one that got within its reach.
void enemy_goes_to(std::uint32_t actor, int who);
// The soldier itself, for the enemies of this port: the only one there is, or the one it goes for, or the nearer one with share_targets off. 0 with nobody.
std::uint32_t target_of(std::uint32_t actor);
// For MSA_TARGET_LOG=1.
void note_target(std::uint32_t actor, int who);
// If the game can go on with the second one when the first one runs out.
bool second_plays();
// If the second one is in the game, or has asked to come in, and its Start from the menus, as at Soldier Select or the map: in from the next mission's start.
bool second_in_game();
void second_joins();
bool second_holds_start();
void second_starts_anew();
// Who the view goes by, one or both. 0 if nobody is there.
void followed_soldiers(std::uint32_t* soldier, std::uint32_t* also);
// A letter of the tall font of the player's sheet, 8 by 16 with 0x8000 where it draws, or null with no sheet. From interface.cpp.
const std::uint16_t* tall_letter(char letter);
// A picture of a set of the sheet of letters, build/interface_art.bin, with 0x8000 where it draws: a font from code 0x20, or other sets by their order. False with no sheet. From interface.cpp.
struct ArtPicture {
    const std::uint16_t* pixels;
    int width, height;
};
bool art_picture(const char* set, int index, ArtPicture* picture);
// Those who give a bonus of their own at a mission's end, and a picture of each for the tally, if the player's sheet has it. From prisoners.cpp.
enum class Special { Rumi, Hyakutaro, Madoka };
bool special_picture(Special which, ArtPicture* picture);
// Rumi for the game, and Madoka for the player: one of spawns.cpp's with her mark.
bool is_madoka(std::uint32_t actor);
// The red helicopter that goes first in a row of them, and who killed it, 0 or 1, for the points of the others, which go with it. From helicopters.cpp.
bool leads_a_row(std::uint32_t actor);
void row_leader_beaten(std::uint32_t leader, int who);
// A set of the R-Shobu's sheet played where it is, by the priority of an actor: the fire of a missile as it leaves and the smoke it leaves behind. From rshobu.cpp.
void rshobu_effect(std::uint32_t actor, const char* set, int x, int y, bool to_the_right);
// The golden bat among those of the player's own, which hurts nobody and gives points to who touches it. From golden_bat.cpp.
bool is_golden_bat(std::uint32_t actor);
constexpr std::uint32_t kGoldenPoints = 30000u;
// The player's sounds from the arcade, by the names of [events] in sounds.ini, mixed into the game's at the level that tools/sounds.py gives them. cut
// stops that sound first if it is still playing. False with no such sound, or game_sounds off. From game_sounds.cpp.
bool play_sound(const char* name, bool cut = false);
void stop_sound(const char* name);
// One that goes round, for as long as it is asked for on each step.
void hold_sound(const char* name);
// What the game's explosion with the large sound sounds as when a submarine of subs.cpp made it: the name of its torpedo's, "" for none, as the ones of one that
// breaks are in that one's own sound, or null for any other explosion.
const char* subs_blast(std::uint32_t explosion);
// Whether that is a Mini-Sub's torpedo or a mine that a U25U let out, which are shots of theirs and no enemies to be paid for: there is no end to them.
bool shot_of_a_sub(std::uint32_t actor);
// A soldier's scream as it dies, by what killed it, in place of the game's voice, which is left out if this gives true. A new one stops the last.
enum class Scream { None, Any, Blast, Fire, Heavy };  // Heavy is by a tank or the shotgun.
Scream scream_of(DeathKind kind);
bool scream(Scream which);
// The songs of the game that go on with no sound, with a file of the player's that goes round in their place. From game_sounds.cpp.
int followed_songs(const std::uint32_t** songs);
// If a song of the effects is going, on whichever of the game's players or of those added, and if a track is of it then. From more_sounds.cpp.
bool song_plays(std::uint32_t number);
bool track_plays(std::uint32_t track, std::uint32_t number);
// Two weapons carried at once, a button to change and one thrown as an item: the second one's buttons in its step, which the throw adds to, and whether its switch button is down.
// From weapon_slots.cpp.
void second_weapon_buttons(std::uint32_t* held, std::uint32_t* fresh, bool switch_down);
bool weapon_slots_on();
// The weapon in hand goes away in the soldier's next step and the pistol comes, with nothing lost. Nothing with the slots off.
void weapon_put_away(int who);
// The tanks of the arcade's modes, from arcade_tanks.cpp: whether the card of the red, black or walking tank is on for this mission, 1 or 0, or -1 for what the cards say. And the
// palette for an actor's frame: another one if it is the second tank's, of those kept for that at the end of the extra ones.
int tank_card(std::uint32_t card);
constexpr std::uint32_t kTintPalettes = 4u, kFirstTintPalette = 16u + 48u - kTintPalettes, kLitPalettes = 2u, kFirstLitPalette = kFirstTintPalette - kLitPalettes;
std::uint32_t tinted_palette(std::uint32_t actor, std::uint32_t slot);
std::uint32_t second_tank_color(std::uint32_t color);  // What that does to a color.
// The same for a soldier who has just taken a weapon, light blue for a moment. From weapon_fx.cpp.
std::uint32_t lit_palette(std::uint32_t actor, std::uint32_t slot);
// The same for a soldier drawn from pictures: how much of them is lit in this step, all or the gun alone, entries 2 and 3, and what a color is then.
enum class Lit { No, All, Gun };
Lit lit_soldier(std::uint32_t actor);
std::uint32_t lit_color(std::uint32_t color);
// If a card of the game helps now, by having it (owned) or having it on: not with no_cards, and some for a soldier of their own. From abilities.cpp.
bool card_helps(std::uint32_t card, bool owned);

// Whether spawns.txt gives other contents to a hidden place, crate or trunk of the game's, by its record in the level's script. From spawns.cpp.
bool contents_changed(std::uint32_t record);
// What each soldier does better, to a hit about to take life, in 0x0805DB08's registers. Once a hit, whoever asks first.
void adjust_hit();
// If a hit's record is one of the big weapons' that big_weapons.cpp adds to the game's own, which are all in one stretch of the ROM.
bool of_big_weapon(std::uint32_t record);
// The same for the stone's, the grenade's own hit in another place, and if an actor is one, as it flies. From stone.cpp.
bool of_stone(std::uint32_t record);
// Whether a hit's record is that of a grenade's explosion on a machine. From blasts.cpp.
bool of_a_blast(std::uint32_t record);
bool is_stone(std::uint32_t actor);
// Under the arcade's rules: whether a soldier still has a hit to take in this life, and taking it, true if it does not die of this one.
bool hit_to_spare(int who);
// Whose kills with the knife fill the gauge of points as a grenade does.
bool kills_up_close(int who);
bool takes_the_hit(std::uint32_t soldier);
// Metal Slug 6 and 7's gauge of points: what a hit is worth with it, whose hit it is, if it kills, and how much it multiplies by now, MAX being 16. From rush_blaster.cpp.
bool rush_on();
std::uint32_t rush_hit(int who, std::uint32_t target, std::uint32_t record, bool kills, std::uint32_t points);
int rush_times(int who, bool* full);
// The left of a player's corner at the bottom, with the gauge and the prisoners as those games have them. The second one's is as the first one's, moved.
int corner_left(int who, int hud_left);
// Points for a player, and a number over a place of the world, or times that number, as the arcade shows them. From score.cpp.
void score_points(int who, std::uint32_t points);
void show_number(std::uint32_t number, bool times, int x, int y);
// Points and prisoners, as the arcade has them. From score.cpp.
void score_continue(int who);
// Its score back to 0, for one out of the game as its countdown ran out. From score.cpp.
void score_reset(int who);
// What a player made in this run, for the final result: its score, the credits it used and the prisoners it freed in the missions won. False with the
// score off. who is 0 or 1.
struct RunResult {
    std::uint32_t score, continues, prisoners;
};
bool run_result(int who, RunResult* result);
// The run is over, as its result has been written down: all of it back to 0.
void run_over();
// Which mode's table that score is for, by settings.ini's arcade.mode: CUSTOM's, 2, also once the player has gone back, loaded a state, used the test menu or changed of mode in the run.
// run_anew is for a run that starts from 0. From achievements.cpp, as what follows.
int score_table();
void run_anew();
// The achievements: one is got, by its name there, and what tells of them. In got, 0 is not yet, 1 silver and 2 gold. The one being told as it was got, and for how many frames, or -1.
struct Achievement {
    const char* name;
    const char* what;
    int points;
    const char* art;
    int picture;
    int got;
};
void achieved(const char* id);
int achievement_count();
Achievement achievement(int number);
int achievement_told(int* frame, int* frames);
// How much of it shows, by game.achievement_notice: 0 nothing, 1 its picture alone, 2 its words too.
int achievement_notice();
void test_menu_used();
void beaten_with_the_knife();
void soldier_beaten();
// The game has just been saved by itself: for how many frames so far of those it is told, or -1. From autosave.cpp.
int saved_by_itself(int* frames);
// What a feature keeps on the host and not in the game's memory: named from its install(), it goes with each saved state and comes back with it, as in a rewind. With keep, in a state of any
// session, so numbers alone. With keep_here only in one of this session, as what has pointers. From kept.cpp.
void keep_as(const char* name, bool here, std::function<void(std::vector<std::uint8_t>&)> save, std::function<void(const std::uint8_t*, std::size_t)> load);
template <class T> void keep_value(const char* name, bool here, T& value) {
    static_assert(std::is_trivially_copyable_v<T>);
    keep_as(name, here,
            [&value](std::vector<std::uint8_t>& out) {
                const auto* const from = reinterpret_cast<const std::uint8_t*>(&value);
                out.insert(out.end(), from, from + sizeof(T));
            },
            [&value](const std::uint8_t* data, std::size_t size) {
                if (size == sizeof(T)) std::copy(data, data + size, reinterpret_cast<std::uint8_t*>(&value));
            });
}
template <class T> void keep(const char* name, T& value) { keep_value(name, false, value); }
template <class T> void keep_here(const char* name, T& value) { keep_value(name, true, value); }
template <class T> void keep_here(const char* name, std::vector<T>& list) {
    static_assert(std::is_trivially_copyable_v<T>);
    keep_as(name, true,
            [&list](std::vector<std::uint8_t>& out) {
                const auto* const from = reinterpret_cast<const std::uint8_t*>(list.data());
                out.insert(out.end(), from, from + list.size() * sizeof(T));
            },
            [&list](const std::uint8_t* data, std::size_t size) {
                if (size % sizeof(T) != 0u) return;
                list.resize(size / sizeof(T));
                std::copy(data, data + size, reinterpret_cast<std::uint8_t*>(list.data()));
            });
}
// The rewind's button, by its name, and changing it. What is drawn over it, from interface.cpp, by how many seconds back it is of how many. And how many steps of the game have been shown,
// from view.cpp. See rewind.cpp.
std::string rewind_button(bool pad);
void set_rewind_button(bool pad, const std::string& name);
void draw_rewind(double back, double all);
unsigned steps_shown();
// What a player rides, as the tally's icons go, from 1: the tank, the red one, the black one, the walker and the plane, or 0. From score.cpp.
std::uint32_t ride_icon(int who);
// Where the best scores are kept: records.ini next to the save, or MSA_RECORDS. From mods.cpp.
std::string records_file();
// A number in the game's code, at one of the places that tools/reviewed.toml opens for it, changed by a feature other than the view, which has the
// hook: 1 and the new number, or 0. From arcade_difficulty.cpp.
int other_immediate(std::uint32_t pc, std::uint32_t original, std::uint32_t* value);
// An enemy made as a level's script makes one, by its type, at a place of the world, in no group. Only from a hook in the game's logic. Its actor, or 0. From test_rooms.cpp.
std::uint32_t spawn_enemy(std::uint32_t type, int x, int y);
// The record of a level's script that one being made comes from: the game's own, for one of a fight with something changed, whose script is a copy. From spawns.cpp.
std::uint32_t script_record(std::uint32_t record);
// Makes a soldier just spawned one on the look-out (type 0x0C), from lookouts.cpp, or one who takes cover behind the step ahead of him (type 0x17), from cover.cpp.
void look_out(std::uint32_t actor, bool right);
void take_cover(std::uint32_t actor, bool right);
// The picture of someone just made comes down from over the view to its place, with those of what it made. From entrances.cpp.
void comes_down_to_its_place(std::uint32_t actor);
// Which way in one gets into a part by that is not entered by one of the game's ways out, from 0. The part that loads next is that one. From cheats.cpp.
int way_by_hand(int mission, int part);
// Goes to a part of a mission as the test menu's Go to does, from the level being played. From cheats.cpp.
void go_to_part(int mission, int part);
// Which picture of his look a soldier on the look-out shows, from ahead to behind him, 0 to 4, or -1 if it is none. From lookouts.cpp.
int lookout_picture(std::uint32_t actor);
// What the game's map says about a point, with Y growing up: 0 if nothing is there. From view.cpp.
std::uint16_t map_flags_at(int x, int y);
// Whether its tile is something to lie or stand on, and not one of the ceilings, which often lie right over a floor, or of the walls only for enemies. How many rows of the tile the
// ground fills at that column, from its bottom: 8, or less on a slope, and for the upper tile of a steep one less than 0. And both: whether the
// point is in the ground.
bool map_holds(int x, int y);
int map_ground_in_tile(int x, int y);
bool map_solid(int x, int y);

// Where a row of the view falls in a background layer: its pixel of column x is at x + x_at_zero of row world_y, in the world's
// coordinates. If wrap_width is not 0, the layer repeats that many columns from wrap_left on. False if the view is not showing
// that layer. From view.cpp.
struct ViewLayerRow {
    std::uint32_t regions;
    int x_at_zero;
    int world_y;
    int wrap_left, wrap_width;
    int picture_top;  // The world's row at the top of the original picture, for view_repeated_row.
};
bool view_layer_row(int bg, int y, ViewLayerRow* row);
// While a frame between two of the game's steps is drawn (smooth_motion), how far the level moves in it, for what is drawn in the world by rows,
// as the explosions: 0 the rest of the time. From view.cpp.
void between_shift(int* dx, int* dy);
// The same for a picture that an actor's frame has in its place: how far that actor goes by its last move, or the level if it is not known. And for
// what a feature moves by itself, the part of the step, in 65536ths, 0 the rest of the time.
void between_actor(std::uint32_t actor, int* dx, int* dy);
std::uint32_t between_part();
// Past a layer's art, above the world or under what a column has, the view goes on with the row of cells the edge cut, if it was cut: which row of
// the layer it shows at that place, for art painted over the layer to go on the same way. False where it shows the layer's own row, or nothing.
bool view_repeated_row(int bg, int world_x, int world_y, int picture_top, int* source_y);
// How far down the art drawn by hand goes in a column of 16 pixels of a layer, in pixels, or 0 if it has none. From scenery.cpp.
int painted_bottom(std::uint32_t regions, int column);
// Whether art/scenery has something for this layer.
bool layer_painted(std::uint32_t regions);
// Whether art painted at a place of a layer, by the world's column and its row from the top, is of a way that is closed now: the cave's end of Mission 3 part 1. From water.cpp.
bool hides_painted(std::uint32_t regions, int x, int row);
// All of it, in the world's coordinates: by rows, 0x8000 and a color where it draws, 1 where it erases, 0 for nothing. False if it has none.
struct PaintedLayer {
    const std::uint16_t* pixels;
    int width, height, left, top;
};
bool painted_layer(std::uint32_t regions, PaintedLayer* layer);
// The arcade's sea behind the levels under water: a row of it, sea_width() pixels that go round sideways, for the far layer with these regions, the world's row at the
// canvas's top and the canvas's row. Null for any other, or with it off. From sea_art.cpp.
const std::uint16_t* sea_row(std::uint32_t regions, int canvas_top, int line);
int sea_width();
// Where a palette of a level is in the ROM, or 0. From palettes.cpp.
std::uint32_t level_palette(std::uint32_t level, std::uint32_t palette);
// A picture of the level at any place of the world, with what the view would show there: width by height pixels with 0x8000 set, from column left, and with y_of_first_row its first row, with Y growing up. From view.cpp.
void level_window(int left, int y_of_first_row, int width, int height, std::uint16_t* pixels);

using BeforeFn = void (*)(std::uint32_t pc);
// Returning false declines: the CPU changes are discarded and the next feature's replacement of the same function
// runs, in the order they were installed, or else the original code.
using ReplaceFn = bool (*)(std::uint32_t pc, ArmCpuState* cpu);

void before(std::uint32_t pc, BeforeFn fn);
// first: ahead of the replacements other features make of the same function, whenever they are installed.
void replace(const char* id, std::uint32_t pc, ReplaceFn fn, bool first = false);

// For a ReplaceFn: resume the caller, like the guest's own return, which also takes the call off the runtime's
// stack of calls. A caller that never returns, as the game's main step, would otherwise fill it, and the runtime aborts.
// test_rooms.cpp.
void room_wanted(int room);
// Which part of the game that room is in, and how wide.
struct RoomPlace {
    int mission, part, width;
};
RoomPlace room_place(int room);
int room_now();
const char* room_status();
int room_how_many();
void room_change_how_many(int change);
void room_clear();
// Whether a soldier of the players' is drawn fat just now, also as it swells and as it dies so. From fat.cpp.
bool drawn_fat(std::uint32_t actor);
// Whether a shot is one of theirs, which fat_weapons.cpp draws and most of which it moves too.
bool fat_shot(std::uint32_t actor);
// The big stone they throw touches the floor: its dust. False if it is a thin one's.
bool fat_stone_touches(std::uint32_t actor);
// While a soldier's laser goes they are lit by turns: which of the six pictures of a set just now, or -1, and that set.
int fat_lit(std::uint32_t soldier, const char** set);
// The screen white for a step, as the shotguns do, with the feature white_flash on, which is off as it comes. From weapon_fx.cpp.
void flash_white();
// foods.cpp. The points of a food that the GBA has not, or of what is to pick up and not to eat, by the item, or 0 for any other thing. Of a coin the first one's.
std::uint32_t food_points(std::uint32_t item);
bool is_no_food(std::uint32_t item);
bool is_gold_coin(std::uint32_t item);
bool are_diet_pills(std::uint32_t item);
// palette_slots.cpp.
std::uint32_t palette_failures();
// A slot is 0 to 15 for the game's, or from 16 for those added, so never cut it to 4 bits.
std::uint32_t palette_id(std::uint32_t slot);
// Where its 16 colors are, as the screen gets them.
std::uint32_t palette_colors(std::uint32_t slot);
std::uint32_t extra_palettes_in_use();
// view.cpp.
// With listed, what sprites_listed said as something was drawn, also those of that same depth that came after it.
int sprites_in_front(int depth, int listed = -1);
int sprites_listed();
// Lists a sprite of a depth that shows nothing, for a picture that goes in place of a frame of the game's: what is behind it, the game's or painted by
// another feature, as the blood of a soldier behind the player, counts it as in front. kind is what the drawer's stack has at +0x2C.
void list_unseen_part(std::uint32_t depth, std::uint32_t kind);
int sprites_in_step();
std::uint32_t sprites_left_out();
// video_blocks.cpp.
std::uint32_t blocks_in_use();
constexpr std::uint32_t kVehicleTileFirst = 0xC8u, kVehicleTileEnd = 0x190u;
// Tiles past the GBA's, which only the wide renderer can show, so only with the view on. The second soldier's: its frames, its parachute, its bullets, and its 3 iron lizards on the ground.
bool past_the_hardware();
constexpr std::uint32_t kSecondFramesTile = 0x1410u, kSecondParachuteTile = kSecondFramesTile + 0x30u, kSecondBulletsTile = kSecondParachuteTile + 0x4Cu, kSecondLizardTile = kSecondBulletsTile + 0x84u, kSecondTilesEnd = kSecondLizardTile + 0x60u;
// more_actors.cpp. All the actors by a number, the game's first, or -1 for one of neither.
constexpr std::uint32_t kExtraActors = 128u, kMostActors = 128u + kExtraActors;
int actor_number(std::uint32_t actor);
std::uint32_t actor_at(int number);
int actors_made();

inline void guest_return(ArmCpuState* cpu) {
    cpu->R[15] = cpu->R[14] & ~1u;
    runtime_call_should_return(cpu->R[15]);
}

std::uint8_t read8(std::uint32_t addr);
std::uint16_t read16(std::uint32_t addr);
std::uint32_t read32(std::uint32_t addr);
void write32(std::uint32_t addr, std::uint32_t value);

}  // namespace msa

#define MSA_FEATURE(ident, name, configure_fn, install_fn, frame_fn) \
    static const int ident##_registered = msa::register_feature({name, configure_fn, install_fn, frame_fn})
#define MSA_LIVE_FEATURE(ident, name, configure_fn, install_fn, frame_fn, changed_fn) \
    static const int ident##_registered = msa::register_feature({name, configure_fn, install_fn, frame_fn, changed_fn})
