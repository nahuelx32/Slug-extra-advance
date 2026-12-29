# Roadmap

What the player wants next, ordered from easiest to hardest. The order and the difficulty are estimates and
will change as each item is researched. What is marked as read, measured or available comes from the ROM,
a test or the framework's code. Each item says what is done.

Rules set by the player:

- The camera comes first: it has to be finished in every level before the rest.
- Many of these changes can be turned on and off, so the original experience stays available.
- The game keeps its 320x224 size at any window or screen resolution.

## Next steps

Where things stand on 2026-11-29, by what the player said that day. The rest of this file has the detail of each item.

Done and played: the camera, the settings file, pads, full screen, less input lag, arcade life and continues, lives and continues in the options, two players, the score with its tally (items 1 to 4, 6 to 8, 15 and 17), and since then the arcade's difficulty, with several whole games played on it and every boss tried with no bug found, the new interface on all its screens, MISSION COMPLETE in the middle of the screen, and the flame shot's clouds. Every song has a file, in stereo, with three volumes in the options (items 5 and 11).

The levels count as done for the player: those not painted look right, most of them, with the tiles the view adds around them. Their colors and their painting (items 9 and 16) go on only as the player has time, and are not in the list below.

What is left, in the player's order:

1. High scores, which end the arcade part (with item 17): done on 2026-12-09, measured and not played. After the final boss's tally the result and three letters for a place in the table, and Base Camp's RECORDS shows it (`CHANGELOG.md`). Leaving a mission for Base Camp starts the score from 0. The same after a game over with the arcade's rules, with no continue there, on to Base Camp, with the title's music and the player's blueprints behind (2026-12-09). Left, if the player wants it: both players writing at once.
2. Two players choosing soldiers (item 15): done on 2026-12-09, measured and not played. In Soldier Select the second one's Start brings it in with a cursor of its own, each with its sign, P1 or P2, over the face it is on; both go freely until one chooses, and that soldier is the other one's no more. Its Start after the first one has chosen, on the map or a mission's picture brings it in with the soldier the first one is not. The two always differ. Played whole with two, from start to end, with nothing odd (the player, 2026-12-28).
3. The mission's time (item 17): done on 2026-12-28, measured and not played. In the middle of the top, from 60 down; at 00, TIME OVER and a life, and it starts anew with each zone (`CHANGELOG.md`).
4. Smooth motion at the screen's own rate (item 12): done, and played at 180 Hz. What is left of it is in `CHANGELOG.md`, "Known problems".
5. Sprites of the Neo Geo (item 14), as the player brings the art: most of all the enemies' deaths by kind, as run over or burned by the flame shot. The uniformed soldiers' deaths and blood are done on 2026-12-09, measured and not played (`CHANGELOG.md`); the Japanese soldiers are done on 2026-12-16, whole, with more of them, and played; the natives and the bats on 2026-12-16, and played; the soldiers with a shield on 2026-12-16, and played; the mortar, rifle, bazooka and common soldiers on 2026-12-16, the last two measured and not played; other enemies as the player brings their art, by batches: `SPRITES.md` has the way, what is decided for all and the list of those left.
6. Sound effects one by one (items 5 and 11), as the player brings a file for each: 119 files in use on 2026-12-28, and `sounds.ini` lists the game's that have none.
5b. What the game has and never uses, brought back (the player's wish of 2026-12-23): the soldiers when fat are done that day, on foot and on a slug, measured and not played (`CHANGELOG.md`), and their own shots and bombs since 2026-12-24. The two levels under water, with their roads and swimming, and the Slug Mariner in them, are done that day too, measured and not played, and the Slug Copter in the last mission since 2026-12-24, with the diet pills, which are in the editor and in no level yet. Two enemies for those waters since that day, the Mini-Sub 88 and the U25U, are in the editor and in no level yet either. Rumi, Hyakutaro, who fights as in the arcade since 2026-12-29, Madoka and the walker's second jump since 2026-12-28, and that day too the R-Shobu with missiles, in two ways, and the Marksnells behind a red leader, in the editor and in no level yet. Next: the mummy, and then the soldiers' own pictures on the slugs, which are the last of their sheets. The maggots and the recruits are done, but for the maggots' gas, and Tyra's and Walter's sheets are in but for the slugs (`SPRITES.md`). What the player gathered from the wiki on the fat mode, the mummy (for Mission 3 alone, their word), the Slug Copter and the Slug Mariner is in `ARCADE_NOTES.md`.
5c. The rest of `items y objetos.png`, whose food is done (2026-12-23), and since 2026-12-28 the coin, the gems, the chest, the medals, the letter, the bear, the doll, the poop, the golden bat, the Armor Piercer and the Normal, in the editor and measured, not played. Left: medicine (but the diet pills, done), animals, the barrel of apples, and the crates and capsules with more frames. The player cut out of their picture of what they want the firecracker, the mushrooms, the briefcase, the underwear, the golf bag, the keys and the boots.
6b. Shadows under the sprites, as at noon (new, the player's wish of 2026-12-10): done that day, measured and not played (`CHANGELOG.md`).
7. An installer, last (the player's wish of 2026-11-18, nothing done): an exe or a bat where each one chooses their own dump of the ROM and of the BIOS, and the recompiling and the build go by themselves and end in the game as it is here. And apart from it, as a mod to download, what the player made for pictures and sound, so that each one does all of it within the law. What it has to bring or find is what `CLAUDE.md`, "Build", lists for this PC: the framework at its revision with `patches/`, the CLI's recompiler, `g++` and SDL2, CMake and Ninja, and Python with its libraries. It has to check the ROM's SHA-1 first, as every address here only fits this one. Nothing of the ROM or the BIOS, or made from them, can come with it. A reader of MP3 or Ogg in the exe goes with this, and the soundtrack is someone else's work.
   Since 2026-12-24 the pictures, sounds and music are made ready once, by `tools/prepare.py`, and then only what changed (`CHANGELOG.md`): the installer has to run it at its end, about 25 seconds, and nothing after that waits. For another PC it lacks: Pillow and numpy, which all the tools look for in a folder of this PC (`C:\proyectos\umvc3-docs\.pylib`) and have to come with the port or its Python, and an ffmpeg for whoever has a soundtrack. With what is ready the game needs no Python.
   Measured on 2026-12-13, to choose how (nothing built yet):
   - Making the game's code from the ROM takes the CLI 2.5 seconds (263 MB of C++ in 35 files); compiling those is about 3 minutes here at 4 jobs. The CLI is 29 MB, PolyForm Noncommercial like the framework, which lets it be given out for free.
   - The compiler from MSYS2 is about 250 MB unpacked (`lib/gcc` 195 MB, a part of `include`, 14 MB of tools), SDL2's library 4 MB. CMake and Ninja (112 MB) are not needed if the steps are a fixed list of `g++` calls. All that is not made from the ROM (the framework, the mods, SDL2) can be compiled here and given as libraries, so a player's PC only compiles the 35 files and the BIOS's, and links.
   - Without the recompiled code, in the framework's interpreter (`GBARECOMP_FORCE_INTERP=1`), 600 frames of Mission 1 ran in 4.0 seconds against 5.3, but none of the port's changes act there: the hooks live in the recompiled code (no shadow was made). A port with no compiling at all, as an emulator is, needs the interpreter to call the same hooks, the replacements and the numbers changed in instructions: work in the framework.
   - The art and sound tools read the ROM as they convert (`sprite_art`, `soldier_deaths`, `scenery`, `palettes_from_art`, `music` through `sprites.py` and `levels.py`), so their output can hold what comes from it: a mod has to bring the pictures and sounds as they are, and be converted on the player's PC.
   - Every address here is of the European ROM, `BSMP` rev 0: a dump of another region is not this game for the port.
   Decided by the player on 2026-12-13: the way is to compile on the player's PC (option A), with nothing of the game in what is given out. What it has to be:
   - A setup, an exe, that asks for the ROM and the BIOS and says it plainly: the European ROM. A ROM is told by its header, the game's code at `0xAC` (`BSMP` Europe, `BSME` the United States, `BSMJ` Japan) and its revision at `0xBC`, and then by its SHA-1: another region gets a message that says which one it is and that it is not compatible ("this is the US version, not compatible: the European one is needed"); the European code with another SHA-1, that the dump is not the expected one (bad or changed). The BIOS by its SHA-1.
   - The player writes or chooses the folder to install to (try it with spaces and accents in the path).
   - It makes the game's code with the CLI and compiles only what comes from the ROM and the BIOS, with a small compiler that comes with it, and a bar of progress: the rest comes already compiled.
   - It makes a shortcut on the desktop, and one in Steam as a game that is not Steam's (Steam keeps those in each user's `shortcuts.vdf`, which it only reads at start: Steam has to be closed while it is written).
   - A window of settings before the game starts, a launcher: window or full screen, size, mods on or off, and Play. That is enough.
   - The order, the player's word of 2026-12-29: first the ROM and the BIOS are read and all that comes from them is made, and only then it downloads the resources, a zip of pictures and sounds and another of music, which the player puts up under their own responsibility, and takes them into the game as mods. So the setup needs a place to download from, which it can be told, and to go on without them if there is no network or whoever installs does not want them.
   - Tried on 2026-12-29, from the ROM to the game with nothing installed, in a folder of its own and with a PATH of Windows alone (`logs/setup`: `mkkit.py` makes the kit, `make.py` does what the setup would, `equal.py` compares two builds):
     - The kit is 91 MB, 34 in a zip and 22 in an xz: `g++` with only what it reads (80 MB: `g++`, `cc1plus`, `as`, `ld`, 15 headers, 20 libraries), all of the port already compiled in one library of 7.6 MB, SDL2, and the recompiler alone (`gba_recompile-core.exe`, 0.6 MB and Microsoft's libraries), which needs nothing else of the CLI. The library has to go in whole (`--whole-archive`), or no feature is in the game.
     - The times here, 8 cores: 0.3 s for the list of functions, 2.2 for the code (byte by byte the one in `recomp/`), 99 s to compile its 37 files at `-O2` with 10 at once, or 49 with `-O1 -foptimize-sibling-calls` and 12 at once, 0.6 to link. That second way runs as fast (12.6 s for 3,560 frames either way), its jumps stay jumps, and both give the same memory and picture as our build after 600 steps at random from two states. Each file takes about 500 MB of memory as it compiles, so how many at once has to go by the memory too. A PC of 4 older cores should take some 3 minutes (a guess).
     - The kit has nothing of the ROM but tables that anyone has (CRC-32's, and numbers one after another; `leak.py` looks for stretches of 24 bytes), and no name or folder of this PC.
     - A folder with spaces, accents or an ñ compiles, and one in Japanese all but the link, as `ld` has no UTF-8: compile in a folder of plain letters and take the result where it goes. The game itself did not start in either, by a path that is not UTF-8: with a manifest that asks for that code page (`logs/setup/m`) it does, in both. Not in our build yet.
     - Done on 2026-12-29: the setup, which is the launcher too, in seven languages, and the .zip of pictures and sounds as an add-on (`CHANGELOG.md`; `CLAUDE.md`, "The setup"). `tools/release.py` makes both.
     - Reports of bugs, done on 2026-12-29: the launcher makes them and they are sent by hand. Left: the Discord channel, whose invitation goes in `kReportsAt` of `setup/report.h`; until then the launcher says that it is coming soon.
     - Left: the shortcut in Steam; downloading the add-ons by itself, once there is a place where they are (now they are chosen, or found beside Setup.exe); to try it on another PC, best one with nothing installed and one with an antivirus of its own. The music as an add-on, in Ogg at 65536 Hz and not at 44.1 kHz, so that nothing has to be converted as it plays, and updates that compile only what changed, were done the same day.
     - Decided by the player on 2026-12-29: the release has everything on as in their own configuration, with their colors and enemies, but the mode, which is ORIGINAL with a sign for the others in Base Camp.
   - The music's files are other people's work: `CREDITS.md` has to say which is which and whose. It does since 2026-12-29: six are by Toshikazu Tanaka (DEN-DEN), by the player's word, and the rest SNK's own.
   - The pictures and sounds go in a folder of mods, apart from the game: a mod is a folder or a zip with its pictures and sounds as they are, and a list of what it has, and is converted on the player's PC, as the tools read the ROM. Whoever does not want it does not get it.
   - The player's idea of 2026-12-29, after those two lines: what is given out is what the game reads and not the sheets. The game reads no sheet as it is now: the tools cut and place each one into a file of `build/`, `.bin`, and only that is needed to play. Some of those files have pictures of the game itself, from the ROM: the small maps and the prisoners' screen (`level_maps`, `prisoners_menu`), the flame shot's (`flame_shot`), a part of the weapons' (`weapon_fx`), the fat soldiers' (`fat_fx`), the slugs' (`slug_gunner` and others) and `sprite_art`'s. Decided by the player that same day, after hearing that: they go in the zip as they are, as rips of this port's, like the rest of the pictures there, which are the arcade's. So nothing is split, and the setup makes no pictures. What stays is that the program itself, the kit that compiles, has nothing of the game, and that the zip is apart, put up by the player. It also keeps to RetroGameZone's terms, which do not want its sheets archived elsewhere.
   - Sound to be decided before the release, so that the player can convert all the music and effects once: music in Ogg Vorbis (stereo, 44.1 kHz, quality 6 or so), with its loop's start and length in samples written in the file's tags (`LOOPSTART` and `LOOPLENGTH`, as many games' mods do), read in the game by a small decoder of public domain (`stb_vorbis`), with no ffmpeg and no 414 MB of PCM; effects in WAV of 16 bits, mono, at the loudness of the game's own (the screams' files were 8 times louder: a target to measure and give the player).

8. Two players online (asked about by the player on 2026-12-29, nothing decided or built). Measured that day, on two PCs' worth of the same game run here with no window:
   - Both playing at random from the same state, with the same buttons and the same options, the memory ends the same byte by byte, after 1,500 steps in Mission 1 and 3,000 in two parts of Mission 2, but for a word that has the PC's clock. With other options of picture and sound it does not, so both PCs need the same ones: the host's. `logs/tm/t.py`, `fuzz.py` and `same.py` do it.
   - So the simple way is that each PC runs the game and only the buttons travel, held for a few frames. It asks for a way to connect, the options and the save to be sent at the start, a check now and then that both are still the same, and what happens when one goes.
   - To guess the other one's buttons and go back when wrong, a state is 540 KB, loads in 0.1 ms and is saved in 1 ms through a file, and a frame runs in 2.6 ms with no window: enough. Lives, credits and bodies go in the state since 2026-12-29 (`msa::keep`), and the small effects still do not.
   - The framework has a network of its own, `GBARECOMP_NETPLAY`, experimental and off, for the cable between two GBAs, each with its cartridge, which is not this. Its transport, `external/recomp-net`, may serve (not tried).
   - With nothing built, a program that shares the screen and a pad, as Parsec or Steam's Remote Play Together, should do with the game as it is (not tried).

Left out by the player on 2026-11-29: a menu of the port's own at the start (item 13), as the game's menus in their new skin are that by now, and the mine's explosion from the sheet.

Done on 2026-11-29, measured and not played: the window's mode and size stay as they were left, by Alt+Return or by the options, where both change at once; and only the last 10 sessions' recordings are kept.

Tools for finding bugs, since 2026-11-08, not on the wishlist: rewind up to 60 seconds, part of the game since 2026-12-29, and marks, a key at the start and the end of a bug that leaves notes and saved states (`CLAUDE.md`, "Bug marks"). The player's first three marks were fixed from them alone (`game_fixes`: the stairs of Mission 5 part 10 and the holes of the Dungeon).

Small things left:

- The interface: "You got a card", the mission's end, and the title with its pieces moved, which stay as the game has them.
- Enemies that pop in at the sides of the view or wait for the GBA's screen (`CHANGELOG.md`, "Known problems"): the player has met no case of them to point at, at most one of those that come back.
- `IN` for the third family of vehicles, whose free state is not known, as no recording has it. A recording with one would tell.
- Recordings keep only the first player's buttons.
- Two real pads of the same kind at once have not been tried.
- If this is ever published: a README and a license decision (`CLAUDE.md`, "Documenting changes"). What comes from the ROM, the arcade's art and sounds and the rips stay out of git. `src/mods/arcade.cpp` has the shapes of U, P and = copied from the player's picture of the arcade, three letters of 8 by 8.

## First: finish the camera

Not on the wishlist, but everything waits for it. On 2026-11-03 the player went through the rooms with the test menu and found them in order, except for
sprites showing at the bottom of the view, fixed since. What is left: the known problems in `CHANGELOG.md`. Tyra is only another picture of the player, as the player says.

## Easy

### 1. Settings file with on/off switches

Done on 2026-11-03: `settings.ini` has one line per feature, and the window's mode and size. What comes next goes in it as it is added. Changing them inside the game is item 10.

### 2. Controller detection

Done on 2026-11-03: all the pads connected work, the one in use being the last one touched, with unplugging and plugging, the keyboard alongside, and a `gamecontrollerdb.txt` for the ones SDL does not know.
The buttons can be changed in `keybinds.ini`, and since 2026-11-06 from the options, for either player: jump, fire, grenade, self-destruct, Start and the menus' OK and BACK. Each player has its pad (`[devices]`), since the same day.

### 3. Full screen and choosing the resolution

Mostly there: Alt+Return, and windowed, borderless and exclusive modes in `host_window`, with the
picture scaled. `settings.ini` says how it starts since 2026-11-03. Done on 2026-11-29: the options' rows change the mode and the size at once, and what Alt+Return or the size's
hotkeys leave is written to `settings.ini`, so the next start is as the last one ended (`patches/0018-window-mode.patch`).

## Medium

### 4. Minimum input lag

Done on 2026-11-03 (`src/mods/lowlag.cpp`, "Less input lag" in `CLAUDE.md`): from 4 or 5 frames to 1 or 2 in the game, and about 9 ms less on the host, so 7 to 24 ms where it was 67 to 84, plus up to a frame for the next read and what the screen takes.
What is left is that the logic runs at 30 Hz, so a button can wait for the next step: only running the logic at 60 would change that (item 12). Played: the player says the difference is very clear, and that it feels smooth.

### 5. Better sound from the same music

There is no music chip as such: the GBA has two sample channels, which the game's engine (m4a, or MP2K) mixes in software into 8 bits, and four simple channels (squares, wave and noise).
Done on 2026-11-03, and on since then: `better_sound` in `settings.ini`. The framework's mixer renders the same notes and samples again without the 8-bit limit. It did not run
because it only works at 65536 Hz, and the game leaves the sound at its default, 32768. Measured with no window, over 67 s: 3,999 driver ticks, none stale, no going back to the real mix, and its own check lets it play 79% of the time.
Stereo, done on 2026-11-19 (`CLAUDE.md`, "Stereo"): the host has two channels, and with this mixer each of the engine's two mixes goes to its side. It turned out the game is mono on a GBA too, on headphones as well: it plays one of the two mixes on both sides, though its songs pan their voices. So this is more than the console gave, and mild: mostly the drums.

### 6. Arcade life: one hit kills, then respawn

Done on 2026-11-04, for the player to try: `arcade_life` in `settings.ini`, and `lives` in `[arcade]` there (`CLAUDE.md`, "Arcade rules"). The player falls with the arcade's animation and drops from the sky in place, on a floor, blinking, with `P1` overhead, and if there is no floor to go by, the part starts again. Lives show as `1UP=n` in place of the word LIFE, at the player's request, with the bar empty on foot, as the arcade's. Played and approved. A knife and a death in the air keep the game's own frames, at the player's request.

### 7. Continues

Done on 2026-11-04, played and approved: `continues` in `[arcade]`. A count from 9 with the player's big numbers, which turn as the arcade's, over the stopped game, and START. After that comes the game's own Mission Failed, whose continue starts the lives anew.

### 8. Selector of lives, difficulty and continues

Lives and continues are in the options menu since 2026-11-04. The game asks for difficulty in a new file, and that stays.

### 9. Better colors

Two different jobs:

- A color adjustment of the whole picture, in the last step of the renderer: easy, and a good first try.
- Replacing specific palettes: works since 2026-11-03, and what is left is art work, which can go little by little. `palettes` in `settings.ini` applies `palettes.txt` over the copy of the ROM in memory, off until
  the player tries it. All the palettes of sprites come from one table, by an id. Each has 15 colors plus the transparent one, and a color has 32 levels per channel. Sprites of the same id share them, and so does anything else that uses it.
  From the player's sheet in `paletas/` it has Walter, Tyra, the tribal, and the green, yellow, blue and red soldiers, and the green one with a shield. The helicopter, the tank, the boss tank, the swimmer and the mine go by a painted sprite each, from `art/sprites` to `art/palettes` (`CLAUDE.md`, "Who has which palette"), and wait for the player's colors. The sheet's third row for the green and red soldiers is left out too: those entries are the grenade, which is gray, and that row is orange. The player keeps it gray for now. Its shield soldiers in red, blue and yellow have no palette in the game. Colors are in RRGGBB by entry, so they can be edited by hand. Nothing here limits them to the sheet's.

The player wants to get close to the Neo Geo's colors, for enemies and for levels. Levels have palettes of their own, in their tile sets, and none of their 746 is in the table of ids. Measured from the ROM: each cell of 16 pixels takes one of the 16 palettes for backgrounds, of 15 colors each. A level loads 2 to 11 of them (9 in the middle one), its cells use 1 to 9 (4 in the middle one), and it has 19 to 88 different colors (63 in the middle one), of the 240 the hardware has room for. Ways to go, which can be used together:

- Levels from a rip with other colors: since 2026-11-11, `tools/palettes_from_rips.py` finds each level in a sheet of rooms by its drawing and takes each palette's colors from it (`CLAUDE.md`, "Levels"). Done for Mission 5 and the Dungeon with the player's rips of the beta: 92.8% of those levels' pixels have their color read from the rips, and the tool says which entries it could not read. A rip of Missions 1 to 4 would do the same for them.
- Levels, same art with other colors: works since 2026-11-03, with lines by level and palette in `palettes.txt`, from the list in `art/levels/level_palettes.txt`. Fades and animations keep working. Each color of the art still becomes one color, so it does not add shades. Most palettes are shared by several levels, and palettes of a level repeat colors: level 10's walls are in its palettes 0 and 1, so changing only 0 leaves a block around each torch. `tools/palettes_from_art.py` takes the colors from a recolored copy of a layer in `art/palettes`, so what is left is choosing them.
- Levels, any color at any pixel: `scenery` (item 16) has no palettes at all. A whole layer can be painted again, at about 1% of speed, and what the game animates can be left as it is, with the way above for its colors.
- Enemies: any 15 colors for each id work now. More shades than that means another way of drawing them: item 14.
- Past 32 levels per channel: it would take changing colors in the renderer (not researched). The Neo Geo's colors have 5 bits per channel and a shared bit for darker, as far as known about that hardware and not measured here, so 32 levels land within half a level of them.

The art itself is the GBA's, with fewer shades and more dithering than the Neo Geo's, and only painting changes that.

### 10. Own menu: information, switches, audio, resolution, controls

The player chose on 2026-11-04 a new skin over the game's menus, with their logic, in place of menus of its own: `CLAUDE.md`, "The interface". What follows is from before that. A menu drawn by the port, without touching the game's own screens. This covers "everything
configurable from the interface", and it grows with each feature. The framework has an optional interface
(`GBARECOMP_RUNTIME_UI`, with ImGui), which comes from a project that is not in our copy: check if it can be had,
or draw our own. Its in-game menu already has an "Enhanced audio" item, which is a good sign. `src/mods/cheats.cpp` already draws a
simple one for testing, with `g_ws_ui_pixel_provider` and its own font, inside the 320x224.

What there is to replace, seen in pictures from a new file: logos, title, File Select (3 files, Option, Delete, Copy), Difficulty (a window on it, Normal and Hard), Soldier Select, the scene on the boat, Base Camp (Mission, Card, Prisoner, Save, Quit, and "Proceed?"), the map, the mission's start, the pause (Continue, Back to camp), the mission's end and Mission Failed. Base Camp's Card and Prisoner, and File Select's Option, have not been opened yet. All are the GBA's 240x160 in the middle of the canvas.

Measured with a picture over the whole canvas, through `g_ws_obj_paint_row`, on the title, File Select, Difficulty, Soldier Select, a level and the pause. By its key it goes in front of everything (0), under the text of BG0 only (256), under that and the game's frames, in place of its background (512), or behind all that (768). So the same layers the game has can be left over a new picture. It stays inside the 240x160, as `view.cpp` turns on `g_ws_pillarbox` for those screens, which is what paints the black at the sides: a switch to change per screen, not tried. To read for each screen that keeps its logic: where it has its cursor.

The player left the Neo Geo's fonts in `art/sprites/letras.png`, with large letters for titles too, and those are the ones in use.

The player's idea, not decided: a screen at 1920x1080 with the game scaled inside it, and art or information in bars at the sides. Read from the code, it fits how the host works, as the window is already apart from the game's picture:

- The game stays 320x224 and the window copies it to a rectangle. At 1920x1080 today that is 1540x1078 at x 190, a scale of 4.81, which makes pixels uneven. A whole 4 times is 1280x896, with bars of 320 at the sides and 92 above and below. Whichever it is, that is a choice to offer.
- `opts.host_overlay` is a layer the port can draw on each frame in the window's real pixels, after the game's picture and in front of it: rectangles, lines, circles. So bars and a menu can be real 1080p, not 320x224.
- What it lacks: pictures and text. Text needs the interface above, and it has no way to draw an image, so it needs a small patch and something to read PNGs, such as stb_image (one public domain file, not in the project). The same is needed for items 14 and 16.
- Changing where the game's rectangle goes, as a menu with the game small in a corner, needs a small patch too (`compute_presentation_layout`).

### 11. Replacing music tracks, with a switch between original and new

Done on 2026-11-06, apart from this: the arcade's own sounds for the continue and the tally, from the player's files, mixed into the game's (`game_sounds`, `CLAUDE.md`, "The arcade's sounds"). That way of playing a file serves for replacing an effect too.

The player leaves the music for last, as the simplest. Sound effects come before it, little by little, as the game's bank repeats sounds: an effect's number and a file in its place. They go through the same function, with numbers over 17.

Started on 2026-12-18 with the player's recordings of the arcade: 62 of the game's effects have a file (`sounds.ini`, which lists the ones that still have none). Left: those, and the voices and sounds of the bosses.

The player has a SoundFont, `Metal_Slug.sf2`, on their desktop, read on 2026-11-04: 53 MB, from 2011, by Txai, with SynthFont Viena. 10 instruments and 361 samples at 44100 Hz: piano, 2 guitars, strings, choir, French horn, brass, orchestra hits, timpani and drums, with a sample named `ms1 march snare`. No effects and no voices, so it does not help with those. It does not look taken from the arcade's chip, with 44100 Hz and a sample for each note (inferred). It could serve the music: m4a songs are notes and instruments, so the game's notes could be played or rendered with these. Not tried. It is someone else's work: not to be shared with the project.

The way in is known (`CLAUDE.md`, "Sound"): all songs start through one function, `0x08071FA8`, with a number. The music is numbers 1 to 17, on one player, and the rest of the 151 are sound effects and voices on others. So replacing that function for the music, by the number and with
a file for it, leaves the sound effects as they are. Measured: it asks for 7 in Mission 1, 9 in Mission 2 and 11 in Mission 4, as the table of levels says. The level's number comes from the table, so each one can have its own by part.
Done on 2026-11-19 for the music (`CLAUDE.md`, "Music from files"): the player found a remastered soundtrack, 8 MP3s, and each plays in stereo in place of its song, following the game's pause, fades and starts, going round at a place the tool finds, with a switch and a volume in the options. Measured, not heard yet.
The same day the player brought 7 more: the title and File Select (song 0, which is drums), the final battle, Mission 5, the bosses, Mission 3, Mission Failed and the caves. Then the last three: the Dungeon, Mission Complete and the ending's song before the staff roll. Every song has a file now. A reader for MP3 or Ogg in the exe, such as stb_vorbis or minimp3 (one file each, not in the project), as the files are made with ffmpeg, which a player's PC does not have, and are 16 MB a minute. The soundtrack is someone else's work: not to be shared with the project, so a release needs its author's word or each player's own files.

## Hard

### 12. Real 60 frames per second

Measured: the screen already runs at a steady 60, but the logic at 30 (`tools/framechanges.py`), so half of the
frames repeat the one before. The game's own slowdowns are gone since 2026-11-02 (`src/mods/overclock.cpp`), so the 30
are steady too. Real motion at 60 means making up the frames in between:

- The camera, the far layers and every sprite all have to go together. Moving only the camera shook sprites by 7
  pixels each way in a fall, as this project measured in Mission 3.
- Each sprite on screen must be matched to its actor. Bodies keep their previous position (`+0x1C`, `+0x20`).
- Making up a frame between two steps adds lag, against item 4, unless it predicts the motion and is sometimes
  wrong. That choice is worth a switch.
- Running the logic itself at 60 does not look viable: speeds and timers are made for 30 (inferred).

The player's word on 2026-11-29, which settles those: the logic stays as it is, with the game's clock at 30, and frames are only added, at 60, 120, 144, 180 Hz or whatever the screen
has. What matters is that going from A to B looks smooth, for the camera, the soldiers and the rest: the animation itself can keep its 30 pictures a second, as a soldier that goes from
A to B in 10 pictures still shows those 10. So no new pictures are made up, only places between two steps.

Done as a test on 2026-12-09, off as it comes, for the player to try (`Smooth motion` in the options, `CHANGELOG.md`): the frame the game repeats is drawn again half a step further on, by the motion of the last step, with no more lag. The player did not want frames between two known steps, for the lag, and asked to try this one. The player liked it, but for the camera going up and down after a jump: the frame between now takes the camera's next move by its own rules (the canvas's glide and the game's camera, read from the ROM), measured with no frame between going past the next one, and played: the player says it is fixed.

Above 60, the first stage, on 2026-12-14 (`CHANGELOG.md`): with smooth motion on, each refresh of a faster screen gets its own picture, 6 a step at 180 Hz, by whole pixels of the 320x224 picture, and each frame of the game shows for an even number of refreshes. Measured with no window, not played. What is left is the second stage: moving by less than a game pixel, so that slow motion is smooth too (at 180 Hz a walk is half a game pixel a refresh, a pixel every second refresh), which needs the layers and the sprites put together at the window's size on the GPU, each at its own place between pixels, with the priorities, fades and everything the mods paint by rows moving there too.

How it was, measured on 2026-12-09 before that:

- The host presents one picture per GBA frame, 59.73 a second, paced by its own clock (`FramePacer`), with no vsync unless `GBARECOMP_VSYNC=1`, so on a screen of 144 Hz each picture stays 2 or 3 refreshes, unevenly. The logic makes a step every 2 of those frames: walking in Mission 1, the soldier goes 3 pixels a step, and the picture changes on one frame and is the same on the next.
- Each frame on the windowed path, in real time, walking in Mission 1: 4.8 ms to run the game and draw its lines (5.4 at the 90th), 0.4 ms to present, and 11.6 ms waiting, of 16.7. So there is room for more pictures between frames.
- The renderer can draw a whole picture at any moment (`GbaPpu::render`), and in levels its sprites come from view.cpp's own list (`g_ws_objs`), placed by view.cpp's providers, as are the layers (`g_ws_native_view_left` and `_top`, `g_ws_bg_xy_provider`): so a picture between two steps can be drawn by moving those, with the game's memory untouched.
- What is missing: which actor each sprite is, to move it by its own motion (the drawers have it in r8 when called from `0x0801191F` and `0x080119E7`, so a replacement of `0x080026DC` that declines can note it for `part_listed`), and the layers' motion, which view.cpp knows; the art drawn by rows (`g_ws_obj_paint_row`: explosions, signs, the HUD's) would need it too. A jump, as a new part or a soldier coming back, is not to be smoothed.
- The limit: the picture is 320x224 and the motions are whole pixels, 3 a step walking. At 60 a half step is 1.5 pixels, so in-between pictures go 1 and 2 pixels by turns. Above 60, each refresh would move under a pixel of the game's, which needs the layers and the sprites put together at the window's size with places between pixels, on the GPU, not in this renderer.
- Two ways to know where things are between steps: wait for the next step and go between the two (exact, a half step later, 16.7 ms more of lag at 60), or go on from the last motion (no more lag, a little wrong when something stops or turns, for one frame).

### 13. Replacing the game's own menus

Left out by the player on 2026-11-29: the game's own menus in their new skin (item 10) are the port's menu by now. What follows is kept for the record.

Base Camp, mission select and the rest are separate screens with their own logic and art, to be replaced one by
one. Item 10 covers most of the need, so this can be done only where it matters.

An idea of the player, not decided, as Metal Slug ports on Steam do: instead of replacing the screens one by one, an own menu at the start that calls the
original game for each option. For levels the door is known: the test menu's Go to asks the game for any mission and part (`CLAUDE.md`, the level manager).
To research for this: going around the title and Base Camp from the start, what a new game sets up (character, difficulty, the save), and coming back to the menu when a
mission ends or fails. If that works, this item shrinks a lot and joins item 10.

### 14. Better effects and sprites

Sprites in the ROM are not compressed, which makes this much easier than feared. Measured: `tools/sprites.py` draws them straight from the ROM, 216 frames of one walk through Mission 4 part 0, with soldiers, parachutes, explosions and logos. A frame is a list of parts
followed by its tiles (`CLAUDE.md`, "Graphics"). Two ways, which can go together:

- In the game's format, 15 colors and the same shapes: change the tiles in the copy of the ROM in memory, as the palettes do. No limit but those, and no new renderer work. To do: a tool from PNG back to tiles, and a way to go through all the frames (they are found by logging them in play, as the animation tables were not researched). Tiles written like this were not tried yet.
- With any colors and size: draw from a PNG in place of the GBA's tiles. Works since 2026-11-03 for the normal explosion and the grenade's, with the Neo Geo's from the player's sheet (`sprite_art` in `settings.ini`, and `CLAUDE.md`, "Sprites drawn from pictures"). The game's frames are not drawn at all, so nothing had to be traced, and the picture can last longer than they do without the game noticing. The grenades have their places from a GIF of the Neo Geo game, after the player saw them wobble, and their time from what the player measured in the arcade. The normal explosions have no such reference yet. The framework's internal resolution does not help: it says it adds no detail to sprites.
  The mine's explosion of the sheet is left out, by the player's word of 2026-11-29. What the player wants most from here on is each enemy's death by what killed it, as run over by a vehicle or burned by the flame shot, as the Neo Geo has them, with the art they bring. The flame shot stays the game's for now, by the player's choice, as the new sheet is that same art. The normal explosions look right to the player as they are. The rest goes little by little: enemies that today are only new palettes can have whole animations later. For other things the same way needs a line in `RULES` and the art, if one picture can stand for a run of the game's frames, as with anything that only has to play and end. What has to follow the game frame by frame, as a character, needs a picture for each frame, drawn where the game says: not tried. Hit boxes stay the game's in any case.

### 16. Filling parts of the scenery by hand

What the player wants for places that never existed for the new view, as the bottom of a platform or a wall that ends. The way in works (`CLAUDE.md`, "Art drawn by hand on a level"): `tools/levels.py` exports each layer of the 102 levels as a picture in the world's coordinates, and a copy painted in `art/scenery` changes that layer, with `scenery` in `settings.ini`. What is left is the painting, and what comes out of it:

- Rips the player already has may not line up with these pictures, or may have the layers together. To be seen with one of them. A tool can find where a rip fits, as the check against the game did.
- It is only a picture. New floors or walls need the collision map changed, which is known now (`CLAUDE.md`, "Collision"), and `tank_steps.cpp` shows how to change it for one kind of actor. Columns of that map can be shared, so it is changed when read, not in the copy of the ROM (inferred from its format, not measured).
- In the game's format, new map cells and tiles keep to the level's 16-color palettes and to the 64 KB for backgrounds of the GBA's video memory. With this picture there is no reason to try it, unless art has to follow the game's palettes or animated cells.

### 15. Two players: one Walter, the other Tyra, chosen before the level

It works since 2026-11-04: `two_players`, `CLAUDE.md`, "Two players". What it did not need was what looked hardest: the game's own code for a player runs for the second one, as all of it finds "the player" by those 79 literals, which change while the second one runs. It has its HUD, its lives, its weapon from part to part, takes items, rides vehicles, frees prisoners, and leaves by the ways out. Who runs out of lives stays out while the other plays, with the arcade's countdown in its place of the HUD and a heavy machine gun to come back on, and the mission only ends when both are gone. The player played the first of those. What is left:

- The camera when they get apart up and down: done on 2026-11-05, with the last two of these four ways together (`CLAUDE.md`, "Two players", and `CHANGELOG.md`). The player played it and said it works very well, and chose that the camera stays with the one who did not fall. What was talked over with the player that day, for the record:
  - Zoom out, the player's idea, with the picture at x3 so that going to x2 stays in whole pixels: 480x336 against 320x224. All that is sized to the canvas would have to grow: 34 places in `view.cpp` and the renderer, the HUD apart from the world, and the hit grid, which ends at y 223. Enemies appear by what the view shows, so to keep the game the same they would have to appear as far away also with no zoom. The art painted by hand goes as far as 320x224 reaches. It only gives 112 more rows, in levels 1024 and 2016 tall, so the other ways are needed anyway.
  - A wall, the player's other idea: as sideways, nobody leaves the view until the other one comes. The game has it up and down, off (`0x030045C8`, 0xFF, read by `0x0800FB00`, with the limits of `0x083CDB48`: 16 under the camera and 152 over it). Upwards it works by itself. Downwards it would be a floor in the air.
  - What was proposed: the camera goes by both while they fit, as `0x0800FA88` already can with `data+9`, and when they do not, by who moved last, and the one left out comes down from the sky beside it after a second or so, with no life lost, by `second_drops` and `revive`. It stops nobody and needs no floor in the air, and also serves who cannot get somewhere the other one got to.
  - A bubble, the player's next idea, with a picture of the kind Mario games have: a small window at the edge of the screen with the one left out and a bit of terrain around it, until they meet. It breaks nothing, as it only draws on top, and the terrain can be read anywhere, as `margin_tile` does. But it shows where that one is and does not bring them together, and the world around it is empty, as actors live near the camera. Measured in the climb of Mission 1, with no window: 0 actors around the one far up, 5 when the camera got there, and at most 1 new actor at a time while firing up there. It walks on the floors as usual (x 72 to 162). So it needs a way out, the drop above, if the way back depends on something that only lives near the camera. Its current frame is not in memory off the view (`+4` of its animation record stays at 0), so it has to come from its animation.
- The score and the prisoners freed on the HUD, as the arcade has them: item 17.
- The air battle and the parachute with two: done on 2026-11-05 (`CHANGELOG.md`), a plane for each, waiting for both, and if one loses its plane the other one jumps, as the player proposed. Measured with no window, not played. Winning the battle with two was not reached.
- Done since: a pad and a button map for each player in the options, the second one's soldier in the options (`two_players.soldier`, gone on 2026-12-09: the second one is always the soldier the first one is not), enemies that look at the second one too, the vehicle's bonus for each, and the rule for who lets its countdown run out (`CHANGELOG.md`, 2026-11-06).
- A choice of soldier before the level for both, on the game's own screen. The player's rule, on 2026-11-29: when one chooses a soldier the other one cannot take it, so the two are always different.
- Recordings with a second player, which keep only the first one's buttons.
- Two pads of the same kind at once have not been tried with real ones.
- The player has not played all of it with two yet.
- Size reference: Mega Man X4's co-op on PSXRecomp is about 10,000 lines of mod and 10,000 of tests.

### 17. Score and prisoners, as the arcade has them

Asked for by the player on 2026-11-05, for the arcade mode, with a description of the arcade's rules and two pictures of its mission's end. Done the same day (`CHANGELOG.md`, "Score and prisoners"), and on 2026-11-06 the tally with the arcade's times, sounds and pictures, and the vehicle's bonus for whoever rides as the boss dies. Left: seeing one of the game's 100 freed in play. Enemies that come back without end keep their points, by the player's word of 2026-11-29, as the arcade's do: what stops that there is the time. What they asked for then, in what is left:

- The time: done on 2026-12-28 (`CHANGELOG.md`, "The mission's time"), `src/mods/mission_time.cpp`. What it was: as the arcade has it in the middle of the top: it counts down, at 0 a life is lost, and it starts anew when a new zone is reached, so it is never a problem for who goes on. How to do it is to be researched: what a zone is here (the camera's zones, the locks, or the parts), and the time the game itself keeps at `0x0200CDE8`, which gives a prisoner at a mission's end (`CLAUDE.md`, "Prisoners saved"). The timer's digits are in the sheet of letters already, as `timer`. Measured in the player's clip of 2026-12-23: from 60, a number every 4.33 seconds, 256 pictures of the Neo Geo or 128 of the game's steps, orange and then red at 09, and at 00 TIME OVER, the soldier dies and comes back with 60.
- High scores: done on 2026-12-09. The player's word: after the final boss, before the ending, and on to the ending once the letters are written; the table in Base Camp, which the player calls the main menu, its rows coming one by one from the first. Leaving a mission and coming back loses the points.

What they asked for at first:

- Points for each player, which is why a vehicle is its rider's and what it fires is its rider's (done that day, `two_players.cpp`, `rider_of`). The arcade's rules, from what the player gave, summed up:
  - Each hit on an enemy: 100 for a gun or a weapon, splash included (rockets, enemy chaser, bombs, a slug's cannon). A melee hit 300, or 500 in the later games. A slug's own attacks and crushing with it, 100. Enemies that come back without end, and shots that can be destroyed, give nothing.
  - At the mission's end: the slug's bonus, by slug, if it is still alive, given as the boss blows up. Each prisoner 1,000, or 10,000 from the second on. With 10 or more freed by one player alone, 100,000 more; with two, 100,000 to whoever freed more.
  - A continue adds 1 to the score, up to 9, to tell a one-coin clear.
- Prisoners on the HUD: each one freed shows as a small figure in a row under that player's HUD, from 0 up to 14 figures (`art/sprites/prisionero icono.png`, also in the sheet of letters). Dying loses them, as in the arcade they are only counted at the mission's end.
- The mission's end: once the boss is beaten, the soldiers stay in their victory pose, the screen darkens and a window shows, for each player, RECAPTURED PRISONER, 1P, the count times 10,000 and the points, counting up one by one while each one's name goes into a list under it, which scrolls to show the last one, as many as there are (30 is fine). Holding fire makes it go faster. The player's pictures show it with 8 prisoners and 80,000.
- The names: found on 2026-11-05 (`CLAUDE.md`, "The game's texts and the prisoners' names"). 100 names in the English table of strings, entries 301 to 400, and the game marks prisoner n as saved with `0x08007BFC(n)`, when its item is taken, in the step of whoever took it. So a hook there knows who freed whom, and its name. The tied soldiers who give weapons have no number, so they have no name in the game.
- The score itself on the HUD, over the bar, as the arcade has it (the player's pictures).

What is known so far: what makes a hit is `0x0805D948` and `0x0805DB08`, with the attacker and the record of its class (`CLAUDE.md`, "What hits"), so who made the hit can be followed to a soldier by what made it. A prisoner is type 0xBF (`CLAUDE.md`, "Prisoners"). The mission's end is the level manager's states from `0x08009404` (`CLAUDE.md`, "The mission's end").

### 18. Metal Slug 6 and 7's system

Asked for by the player on 2026-12-15, as a game mode beside ARCADE, with a video of Metal Slug XX and a description of Metal Slug 6's rules.

- Two weapons carried, a button to change and the throw: done that day (`CHANGELOG.md`, "Two weapons at once"), and played.
- What each character can do: a first version done on 2026-12-15 (`CHANGELOG.md`), not played and not final: the player feels something is missing. In it Walter always has his hit, with no food needed. What follows was the first list.
  - Walter: 5 grenades a life with twice the damage, and "home cooking", two foods to take a hit. Weak: few grenades.
  - Tyra: 10 fire bombs a life, "no fear", half as much damage again up close, for the pistol only, and leaving a vehicle to blow up does twice the damage. Since the same day she also runs 15% faster and her knife's kills fill the gauge more, for who plays against the clock, as the player said. Weak: fire bombs do little to vehicles.
  - The vehicles stay the same for both, by the player's word. The red and black tanks and the walker, which came only by cards, are in the levels in the arcade modes since 2026-12-15 (`CHANGELOG.md`).
  - To settle: grenade boxes giving 5 and 10, the count of food kept on dying, two places beside the lives that fill, food for points only with the hit ready, and a second safe after it.
  - Known: fire bombs are bomb type 2 (`+0x5E` of the soldier's data) and the game has them. The food read in the levels' scripts, which may not be all: Mission 1 five (three of bread in part 0, two turkeys in part 5), Mission 2 none, Mission 3 one, Mission 4 six, Mission 5 two, the Dungeon none. So two before each boss needs food added.
- The gauge that multiplies points, Rush Blaster, and its coins: done the same day, not played yet.
- The rest of what the player gave, not asked for yet: a hit with the weapon by fire and grenade together. The big weapons' 1.5 times the damage is in, in MS6-MS7 only (`big_damage`, 2026-12-22).

### 19. More kinds of soldiers in more places

The player's idea of 2026-12-17, for later: now that the soldiers are more complete, put other kinds of them in places where the game has only common ones, so that it feels more varied. It goes with the modes, as `Arcade enemies`. What there is for it: `msa::spawn_enemy`, as `cover.cpp` places its rifle soldiers with a list of places, and a color for each (`CLAUDE.md`, "Soldiers of other colors"). To settle with the player: which, and where.

### 20. An editor for who comes out, and where

The player's idea of 2026-12-17, as Mario Maker. Done the same day: `editor.cmd`, see "The editor" in `CLAUDE.md`. It has 28 enemies, to add to the game's own, which it shows and does not touch, as the player asked. Left, when wanted:

- Items, prisoners, crates and vehicles to ride. Items need `test_rooms.cpp`'s `drop_item`, and the tied prisoners came out right in the test room (types 0x5C to 0x5E).
- Fights of the player's own, more waves in the game's, and moving, changing or taking out who comes in them: done on 2026-12-28, with a button that tries one. Not in the bosses' parts.
- Moving or taking out the game's own ones that are in no fight: done on 2026-12-24 for the two levels under water, and it would work for the rest the same way.
- New moves, variants and enemy vehicles are code each, and then one more line in `KINDS` of `tools/spawns.py`. The first new one is the Di-Cokka, of the same day (`CLAUDE.md`, "The Di-Cokka").

## Suggested order

The player's order, on 2026-11-04: lives and continues (6, 7), then the menu (10, with 8), sound effects little by little, and the music last. Scenery and Neo Geo sprites go on along the way, as the player has time. What follows was the first estimate.

Camera, then 1, 2 and 3 together, as a first release with the camera finished (done, with 4). Then 5, which is cheap and felt
at once; 6, 7, 10 and 8, which change how the game plays; 9 and 11 at any time, as they depend on nobody. Reading PNGs comes before 10's bars, 14 and 16, which share it, and 16 is the place to try it, as the player needs it for the view. Last,
12, 13 and 15, each one a project of its own.
