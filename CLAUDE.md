# Metal Slug Advance: PC port

Port of Metal Slug Advance (GBA) to PC with GBARecomp, with the goal of a better camera and two
players. Reply to the user in Spanish. Code, tools and config comments go in English.

## The ROM and BIOS

- `rom/MSA.gba`, the user's own dump: code `BSMP` (the `P` means Europe), revision 0, 8 MiB,
  SHA-1 `0719aee29b0da365e7ad52bb0ae9545bcd377152`. Every address here only fits this ROM.
- `bios/gba_bios.bin`, the user's own dump, SHA-1 `300c20df6731a33952ded8c436f7f186d25d3492`.
- Never share the ROM, the BIOS, `recomp/` or `recomp_cache/` (derived from them), or a build.
  `.gitignore` keeps them out.

## Build

No Visual Studio on this PC: `g++` and SDL2 come from MSYS2 (`C:\msys64\mingw64`), and CMake and
Ninja live in `tools/buildtools` (installed with `pip --target`, nothing system-wide). `gbarecomp/`
is the framework at `c1a5fda`, the same engine revision as the CLI in `tools/gbarecomp-cli-v0.4.1`,
with `patches/` applied (`git -C gbarecomp apply ../patches/*.patch` on a fresh clone).
`recomp/generated_bios` comes from the CLI's `_internal/gba_recompile-core.exe --bios`.

One command does everything and rebuilds only what changed:

```bash
python -I tools/build.py
```

Keep its parallel build low (4 jobs): the user works on this PC during builds. Generated code must
stay at `-O2`: its tail transfers only become jumps from there. If the user has the game open, linking fails with
"Permission denied". Renaming the running exe, as `build/MetalSlugAdvanceRecomp.running.exe`, lets the build go on without
touching their session, and the next time they start the game they get the new one.

A double click does not have `python` on this PC: 3.14 is installed, the PATH lists only folders of older ones that are gone, and these sessions add it on their own. So `play_320x224.cmd` asks for `py -3.14`, which is what the libraries in `.pylib` are built for. Try scripts with the PATH from the registry, `[Environment]::GetEnvironmentVariable('Path', 'User')` and `'Machine'`, not this session's. To try a copy of one, check that the game's line is gone before running it, or use `SDL_VIDEODRIVER=dummy`, as it would open a window on the player's screen.

Controls, chosen by the user, live in `keybinds.ini`. `[player1]` is the keyboard: WASD, K=A (jump), J=B (fire),
L=R (grenade), U=L, Enter=Start, Right Shift=Select, which opens the test menu in a level. `[gamepad]` is the controller, from
`patches/0003-gamepad-keybinds.patch`, as the framework's table was fixed; the user's pad is an Xbox 360 one. The
game reads the file from next to the exe at start. `build.py` and the `play` scripts copy it to `build/`, so changing
it needs no recompile. The options menu changes jump, fire and grenade in it as the game runs (see "The interface"). `menu_ok` and `menu_back`, in both sections, are OK and BACK in the menus, apart from those, and `menu_prev` and `menu_next` change the tabs of the options (`patches/0010-menu-tabs.patch`).

Pads (`patches/0005-late-input-and-all-pads.patch`). All the pads connected are open, and the one in use is the last one with a button
pressed or a stick past the threshold, so whichever the player picks up works, and if it goes the first of the rest takes over. It is one
at a time. `g_host_pad_name` has its name, which the test menu shows. A device SDL does not know as a controller is not opened, and the log gives its name and the GUID for a line in
`gamecontrollerdb.txt`, read from next to the exe at start in the format of the community's file. `build.py` and the `play` scripts copy that too, if it is in the root.
Measured with virtual pads with no window: use, change, unplug, none left, plug in again, and an arcade stick that does nothing without its line and works with it.

`settings.ini`, copied in the same way. `[features]` turns the features of `src/mods/` on and off with their names, `[window]` gives `fullscreen`
(0, 1 or 2) and `scale`, which `arguments_with_settings` turns into arguments ahead of the command line's, which win. What is missing stays on. `MSA_DISABLE`
turns features off on top of that, as `play.cmd` does for the original game, and `MSA_SETTINGS=path` reads another file, for tests. Lines it does not understand and
features it does not know go to the log. `[game]` has `auto_fire` and `button_icons`. The options menu also writes it (see "The interface"), so a test has to run with `MSA_SETTINGS` on a copy. It writes `keybinds.ini` too: with `MSA_SETTINGS` it writes none, and `MSA_KEYBINDS=path` says which file it may. To see a next start read what was written, use a copy of the exe with no `MSA_SETTINGS`, whose two files are the copies.

The framework's assist tools are active in our build: right trigger or key 2 is 4x speed, Tab is turbo. `[gamepad]` can move `rewind` and `fast_forward`, and a control given
to a game button stops being one of them. Rewind, on the left trigger or key 1, does nothing: it needs `opts.rewind_history_seconds`, which is 0, and the log says "rewind history is not ready yet".

To test bindings with no window or real keys, a temporary feature can set `SDL_GetKeyboardState()` entries from its
`frame()` and read `gbarecomp::active_bus()->io().host_keyinput()`, running with `SDL_VIDEODRIVER=dummy
SDL_AUDIODRIVER=dummy` and `--window --frames N`. For a pad, it can attach one with
`SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, SDL_CONTROLLER_BUTTON_MAX, 0)`. The host only reads the
first controller it finds, so hide real ones with `SDL_XINPUT_ENABLED=0 SDL_DIRECTINPUT_ENABLED=0 SDL_JOYSTICK_HIDAPI=0
SDL_JOYSTICK_RAWINPUT=0 SDL_JOYSTICK_WGI=0`. For a kind of pad, `SDL_JoystickAttachVirtualEx` takes a vendor and product, which `SDL_GameControllerGetType` goes by: 0x045E 0x028E an Xbox 360 pad, 0x054C 0x09CC a DualShock 4, 0x057E 0x2009 a Switch Pro. A key also needs an `SDL_PushEvent` of its `SDL_KEYDOWN`, for what goes by events. `--frames N --dump-png OUT` leaves a picture of that path, one per run.

## Documenting changes

The user wants every change documented. Each change that reaches the game gets an entry in `CHANGELOG.md`
in the same turn: what changes for whoever plays, why, and how it was checked, saying "measured" or
"played". Keep its "Known problems" current. Say so plainly when something only comes from reading the code.

This is a local git repository, branch `main`, with no remote. Commit only when the user asks, and never
push or publish unless they do. `.gitignore` must keep out everything derived from the game, including
states and recordings, so look at `git status` before any commit that adds files. Before publishing it needs
a README and a license decision: GBARecomp is PolyForm Noncommercial, and `patches/` derive from it.

## How to change the game

Never edit `recomp/generated`. Each game change is one file in `src/mods/`; `mods.h` documents the
API, and `MSA_DISABLE=name1,name2` turns features off at run time. What each kind of change costs:

| Change | Cost | Measured |
|---|---|---|
| A mod file in `src/mods/`, including new `before()` or `replace()` hooks on known functions | That file and a relink | 2.4 s |
| A new `[[mod_function_hook]]` or `[[thumb_alu_immediate_override]]` in `tools/reviewed.toml`, for a function outside the PUSH-LR list | One of 32 generated files | 23 s |
| A new `[[extra_func]]` (new code root) | All generated files | 3 min |
| A change to the framework | Whatever includes it | Varies |

Coverage misses can wait: the interpreter runs that code, so batch new `[[extra_func]]` entries.

- `msa::before(pc, fn)` works at the start of any generated block, with no declaration: `pc` must
  appear in `recomp/generated/symbol_map.cpp`. It sees and can change registers and memory, but the
  original code still runs. All hooks together cost under 5% speed.
- `msa::replace(id, pc, fn)` needs a guard, which every function in `game.toml` already has (5,074,
  those that start with `PUSH {.., LR}`). The framework allows 32 of these hooks at once
  (`kMaxFunctionHooks`), scanned linearly per guarded call.
- `gba::g_rom_read32_override` changes ROM data and literals in memory; `gba_ppu.h` has the `g_ws_*`
  drawing providers. `src/mods/mods.cpp` installs features after `run_game` clears those seams.
- Framework changes stay as diffs in `patches/`.

## Less input lag

`src/mods/lowlag.cpp`, feature `low_lag`. The game's step (read from the ROM, below) reads the buttons, waits for a vertical blank (V), shows the sprites of the last step and runs the logic. Then it waits for
the next V, builds the sprites of that logic, reads the buttons, waits again, shows them. So a button read after V1 is used after V2 and shows at V4.

With the feature, the same two Vs per step go like this: after V1, read the buttons, run the logic, build its sprites and show them, then wait for V2 and V3. It is done by replacing three functions, by their return address in the main step:
`0x08002FD0` (read) returns at once, `0x0800027C` (wait) returns at once when called at `0x08000412` and `0x0800042A` if the line is in the vertical blank, and `0x08006418` (the pause test, the only call between showing the sprites and the logic) runs the waits it needs, then the
read, then itself. A function is run in its place by leaving the call off the runtime's stack and giving it `0x080004F0|1`, that call, as its return, so the test runs again each time. Nothing of it stays on the runtime's stack of calls, which is what lets a recording or a state go on from inside those waits bit by bit. The host's stack keeps those few frames until the main step returns, at the end of each step.
It counts vertical blanks in the padding at `0x03000208` (`0x03000206` to `0x0300020F`: no reference in the ROM, and 0 in 67 states from all the missions), for saved states to hold it too.

- What does not fit waits for the next V as the game does: at `0x0800042A`, past line 216 it waits, so nothing is shown in the middle of a frame. Then it waits one less V afterwards. A logic that takes up to two frames still gives one step every two, and only over that it is late, as always.
- So it needs the faster CPU for the best result, and that went from 4 to 8 times for this. Measured over 1,800 steps in each of 10 parts, walking with `tools/rush.py`: at 8 times, 1,798 to 1,800 steps fit in the vertical blank. At 4 times it was 42% in the final battle and 83% in Mission 4 part 1, with the rest at 99%. The sprites were shown by line 225 at the latest, of 227, and in most steps the build ends by line 190. The game ends each walk in the same place, and a busy frame takes the same time: 147 frames per second against 150 in the final battle.
- With `overclock` off a step takes more than the vertical blank, so it mostly waits, and it still gives 600 steps in 1200 frames in all of the six scenes tried.
- Pauses and the other loop (`0x0200CEC4` not 0, as fades) stay as they are: nothing is played there, and they loop without ever returning from the main step, which would pile up those frames in the host's stack.
- `0x03000208` holds, by byte: vertical blanks, the one where the logic last started, the one of the last pause test, and flags.

On the host (`g_runtime_late_input`, same patch), the present hook read the controls and then waited for the time of the next frame, so they were up to a whole frame old when the game ran. It now waits first. Measured with `GBARECOMP_FRAME_PHASE` and no window: from reading the controls to
presenting went from about 16 ms, 10 of them waiting, to about 7 ms, with a frame taking 6 ms to run. In `tools/inputlag.py` frames, frame N shows N - 1 frames and 7 ms after the read, against N frames before: 7 to 24 ms now, 67 to 84 ms before, plus up to a frame for the next read, and what the screen takes.

The leftover of a cycle in the faster CPU (`g_cpu_spare_cycles`) is now dropped at the yield once per vertical blank and when restoring. It is not in a state, and it made a replay from a middle segment land on another instruction of the wait.

## Testing without disturbing the user

Do not open a window or send real keys without telling the user. Run it with no window and drive it
through the local debug port; `tools/dbg.py` documents its commands and saves screenshots:

```bash
GBARECOMP_SELFHEAL_RECOMPILE=0 GBARECOMP_COVERAGE_JSON=logs/coverage.json GBARECOMP_MISS_FRAG=logs/misses.toml.frag build/MetalSlugAdvanceRecomp.exe --config game.toml --tcp 19870
python -I tools/dbg.py 19870 logs/shots run:700 shot:title tap:START quit
```

Route to gameplay from a blank save: `run:820`, `tap:START`, `run:90`, `tap:START`, `run:120`, then
`tap:A` for the file, difficulty and soldier, the intro, then `tap:A` at Base Camp and at "Proceed?".
Base Camp ignores input for a while: `run:240` first, then `hold:DOWN:8 run:60` per step. Test with
`--save-path` so the user's `saves/` stays untouched. With `--tcp`, reloading was only tested after
`quit`; `runtime.cpp` also flushes periodically in windowed play, which was not tested.

`tools/walk.py` plays through a level keeping the player alive, `tools/actors.py` reports where actors
are born and die, `tools/jumpshift.py` measures how far the background moves in a jump, and
`tools/levelmap.py` prints a level's art from the ROM. When a change touches what counts as on screen, check
that boss fights still happen: an actor removed in the frame it is born shows up nowhere (see the tank).

Test rooms, `src/mods/test_rooms.cpp`, feature `test_rooms`: `MSA_WARP=room:N` or Go to in the test menu, where they come after the missions. Each is Mission 1 part 2, level 2, with what `0x0802E508` gets for a script made null, as the game has it for no script, and the zone's list at `[0x03004434]` replaced by one with a box as wide as the room, each step. What it keeps is at `0x0203FC00`. `spawn` does what `0x0802EE08` does for a record, with the rest of the record from the first of that type in the scripts of all the levels: a section has 8 bytes, its size at `+6`, then records of an opcode and a length. `drop_item` does what `0x08050E94` does, with the kind in `0x083E0B1C`, of which 1 to 9 are the weapons. The line of what is in use is drawn by `status_pixel` in `cheats.cpp`, in the provider of the menu. `card_asked` answers each tank's question about its cards in room 1. To try something at a limit, add it to `kThings` or `kEnemyKinds`. From a blank save, `MSA_WARP=room:2` reaches the room after Soldier Select, with the route below.

`MSA_WARP=mission:part` (or `play_320x224.cmd 3:0`) goes straight to any part of the game, the first time it loads a
level, which from a blank save is the boat scene, so the route only has to reach Soldier Select (see the list of levels
below). With that:
`tools/tour.py` plays the part and saves a contact sheet, `tools/scan.py` holds the camera on a grid to show the
whole level, and `tools/zones.py` lists its camera zones from the ROM. `dbg.Session` keeps one connection and sends
requests in batches, which is many times faster than `dbg.request`, at about 8 ms per request.

To see what the user saw: every windowed session leaves a `.replay.state` per segment, every 600 frames, in
`build/diagnostics/replays/`. `savestate_load` takes them directly, so a session is an index of the game
that `walk.py` could never reach. The view's position is not in a state and eases to its place, so
after loading a state with the same world size, run about 100 frames before judging the picture.

Reproducing a crash: every windowed session leaves segments in `build/diagnostics/replays/`.
`gbarecomp/tools/replay_diagnostic.py check` works, but its `replay` passes `--no-launcher`, which
this launcher-less host rejects, so run it directly, from the last segment for a quick result:

```bash
GBARECOMP_DIAGNOSTICS=0 GBARECOMP_SELFHEAL_RECOMPILE=0 GBARECOMP_DIAGNOSTICS_DUMP_FRAMES=A-B build/MetalSlugAdvanceRecomp.exe --replay-diagnostic "<segment .replay as a Windows path>" --rom rom/MSA.gba --bios bios/gba_bios.bin --save-path "<temp .sav>" --config game.toml --no-window
```

Frame dumps land beside the segment as `*-frame-N.replay.state`; load them with the TCP command
`savestate_load`. `GBARECOMP_FORCE_INTERP=1` runs everything in the reference interpreter, so stepping
the same state and buttons in both modes separates a codegen bug from a game or input problem.
The saved call stack starts at offset 0xF0 of a state file (u32 depth, then u32 return addresses).
`tests/crash_left_right/` holds the case below: a state, the last segment and the crash log.

The windowed path, which is how the game is played, is not the one `--tcp` runs: frames are presented in place, with no unwinding of the host's stack at each vertical blank.
Anything that touches calls has to be tried there too, with no window:
`SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy MSA_WARP=3:0 GBARECOMP_INPUT_REPLAY=<trace> build/MetalSlugAdvanceRecomp.exe --config game.toml --save-path <temp> --window --frames N --uncapped`.
A trace has lines `frame,0xKEYINPUT` (active low) after a `# gbarecomp-keyinput-v1`. `GBARECOMP_ASSIST_SCRIPT="2500:save1;3000:load1"` adds saves and loads, which land in `rom/MSA.stateN`, so
delete them after. `GBARECOMP_FRAME_PHASE=<csv>` gives the time of each phase of a frame, in real time without `--uncapped`. Such a run also leaves a recording: `--replay-diagnostic` from a middle segment (not the first ones, as a
blank save differs) says whether it reproduces bit by bit. From some segments it fails right at the start also with `low_lag` off, as at frame 3601 of that trace and in the final battle. Probably because the view's place is kept in the host, not in the state, and the limits where
the game hides sprite parts come from it (inferred, not tried). So try more than one segment, and the same one with the feature off.

Coverage grows from play: entries the static build missed are written to the miss fragment, and go
into `tools/reviewed.toml` after review. RAM entries need a `[[code_copy]]`, found with
`tools/find_code_copy.py`. Self-heal compilation fails here (`g_runtime_resume_pc` is missing from
the overlay header at this engine revision), so keep `GBARECOMP_SELFHEAL_RECOMPILE=0`; the
interpreter still runs that code.

## What is known about the ROM

- Compiled code is in the first ~0x79800 bytes. In that span 78-89% of BL pairs land on a
  `PUSH {.., LR}`; from 0xA0000 on the rate is about 0%, so the rest is data.
- Save: 4 Kbit EEPROM (the runtime detected it from the game's requests; `EEPROM_V124` at 0x1DF650).
- Sound: m4a engine (inferred from its magic constant in the ROM). The entry at 0x03002740, copied
  from 0x0807137C, is probably its mixer and runs from IWRAM once per frame.
- Heavily callback-driven: about 3,000 ROM pointers land on function entries.
- Flow seen: logos, title, File Select, Difficulty, Soldier Select (Walter / Tyra), an intro on a
  boat, Base Camp (Mission, Card, Prisoner, Save, Quit), mission art, Mission 1 in the jungle.
  A save shows 5 stages, 100 cards and 100 prisoners.

Graphics (read from the ROM, and measured with `tools/sprites.py`, which draws them from the ROM alone). Nothing is compressed: the code calls no BIOS decompression, and tiles go straight from the ROM to video memory through the copy queue at `0x08000AD8`.

- A sprite frame: a byte with its number of parts, another byte, then six bytes per part (shape and size, flip bits, x and y as big-endian s16), then the 4-bit tiles of all the parts, one after the other. `0x08002894(frame, slot)` queues them to `0x06010000 + slot * 32`. `0x08001DD0` and `0x080022CC` draw a frame, with its
  palette slot in their second stack argument. Tables by shape and size: `0x083CCFB8` tiles, `0x083CD000` width, `0x083CD018` height. Frames in Mission 4 are around `0x086F0000` to `0x08790000`. How animations point to them was not researched: to list them, log `R0` at those two drawers in play.
- Palettes: 16 slots for sprites and 16 for backgrounds, with a copy of each at `0x03001CA8` and `0x03001EA8`, and the top bit of a slot's first color says to send it to the screen (`0x08003B64`, each step). A slot's record is at `0x030019C0`, 0x14 bytes each, with `+0xC` the palette's id. An id's top 7 bits choose a pointer in `0x083CD108` and the low 9 its place, 32 bytes each,
  1,409 in all, many with the same colors. Walter is `0x000`, Tyra `0x003`, soldiers `0x006` to `0x009` in green, yellow, blue and red. A state brings the copies with it, so a palette changed in the ROM shows only when the game loads it again: test from a new start, not from a state.
- Fades are the game's, in the palettes, not the hardware's. `0x08003C94(r, g, b, steps)` sets one, in levels from -31 to 31, and each step `0x08003630` adds it to red, green and blue of each color of the palettes whose byte at `0x03001C98` is set, keeping to 0 to 31. Its state is at `0x030020B0`: `+0`, `+2`, `+4` as it is now and `+6`, `+8`, `+0xA` where it goes, in 256ths of a level as s16, `+0xC`, `+0xE`, `+0x10` the step, `+0x12` the steps left. `0x08000304`, as in the pause, saves that state at `0x030020C8` and dims all but background palette 15, and `0x08000354` restores it. Going into a room and "You got a card" show it too.
- A level's palettes are in its tile sets, not in that table. `0x08000C98` gives their place to `0x08003EF8(slot, source)`, which keeps it at `0x03001C58`, and `0x08003630` copies from there at each fade. They start at slot 0, and slots 12 to 15 are common to all levels, from `0x08085A30` to `0x08085AD0`. Measured over 120 frames in four scenes, the sea of Mission 4 part 25 among them: no slot changes its source or its colors, so those scenes animate with tiles, not colors. Code around `0x08028E40`, `0x08067072` and `0x0806C48A` also calls `0x08003EF8`, which can change a palette during a level (not researched). 652 of the 746 level palettes are shared with other levels, as the same place in the ROM.
- Palette slots (read from the ROM, measured). `0x030019C0`, 16 of 0x14 bytes: `+0`, `+4` links, in a list by the id's low 4 bits from `0x03001B18`, or the free list at `[0x03001B14]`, `+8` the slot, `+0xA` users, `+0xC` id, 0xFFFF if none, `+0x11` flags, 0x80 to load its colors, 0x40 on its way out. `0x08003DBC` gives one to an actor, in `+0x2A` up to 4 of them and their count in `+0x2E`. With no free one it returns 0 and writes nothing, so the actor goes on with what it had. `0x08003EA8` takes the actor's off. A slot left with no users gets 0x40 in the next `0x08003630`, and in the one after that `0x08003D84` makes it free and its colors a flat green, `0x3E87`. So what changes its palette each step, as the actor in state `0x0802CD55` does among `04A`, `04B` and `04C`, holds up to 3. `src/mods/palette_slots.cpp` frees one of those at once when a request finds none free, and with none to free it gives one of 48 more, numbers from 16 on, in memory the game does not use: a word each for id and users, 32 bytes of colors, loaded from the ROM with the fade at each `0x08003B64`. `msa::palette_id` says the id of any, and `msa::palette_colors` where its colors are. A slot on the drawers' stack is a whole number then, and cut to 4 bits it names another palette: that was why the vulcan, filling the 16, kept the Neo Geo's explosions from coming out. Only those two functions and the sending of colors go by a slot's number, so nothing else notices. The renderer takes those colors by `g_ws_obj_extra_palettes`.
- Blocks of tiles (read from the ROM, measured). `0x0805B8F0(actor, 0, tiles)`, called at the start of 348 first states, finds in the mask at `0x03004880` free bits in a row, `(tiles >> 4) + 1`, or from `+0x12` of `0x083E1880 + type * 0x18` if tiles is 0, and keeps them in `actor+0x48`. There are 24, of 16 tiles each, from 0x27E. With none it returns not 0, and the state removes the actor at once, as `0x0803175C`. A plain soldier takes 2, an item 1. With a second argument it shares with its parent, and that goes on to the game's code. `src/mods/video_blocks.cpp` replaces it and `0x0805BA40`, which gives them back: 160 blocks, with bits at `0x0200E300`, the first 24 as before and the rest from tile 0x400, whose tiles are at `0x02010000` on. `actor+0x4C` with the top bit says it is one of these, so that a state from before goes on by the game's mask. `0x08000AD8`, which queues copies to video memory, sends those past `0x06018000` there.
- The hit flash of an enemy is its own frames with palette `039`, whose colors are all alike.
- Memory past the game's, all zero in 201 recorded states from `0x0200E2B0` up, so it goes in saved states: `0x0200E300` bits of blocks, `0x0200E3F8` actors made, `0x0200E400` and `0x0200E500` extra palettes, `0x0200EB00` owners of vehicles' tiles and `0x0200EB60` the tile each was for, `0x02010000` extra tiles up to `0x02033800`, which are tiles 0x400 up: blocks, then vehicles' from 0xC80, then the second one's from `msa::kSecondFramesTile` (its frames, its parachute, its bullets, its iron lizards), then 128 actors with their data up to `0x0203E000`, then `two_players.cpp` and `more_sounds.cpp`, and `test_rooms.cpp` at `0x0203FC00`.
- A vehicle's tiles (read from the ROM, measured). The game has fixed ones, written at `0x0801CD16` and the like: 0x140 and 0x170 the tank, 0xC8 its shells, 0x120 the plane, 0x15A its gun, 0x17A its jets. `actor_draws` in `video_blocks.cpp`, a `before` on `0x08011638`, gives an actor of vehicle code, from its gun at `0x0801B6AC` on, with one of those its own tiles, 88 each, 22 at once, past the blocks, and makes its frame load. It goes by the actor and the tile written, as an actor may draw more than one record, each from a tile it writes before it: the walker draws its arm from 0x168 and its body from 0x120 (measured). The draw (`0x08011638`) starts each record at `+0x44`, adds each frame's tiles for the next one of the same record, and loads a frame when it or the tile differs from what the record has at `+4` and `+0x16`. The largest frame measured is 64.
- Cards and vehicles (read from the ROM). `0x08007BB4(card)` says you have it and `0x08007BD8(card)` that it is on, two bits for each at `0x0200CD70`. A tank asks for 4 and 5 in `0x0801CB24`, for other frames and palettes, and for 6 at the start of a free one (`0x0801CC00`), which goes to `0x08020980`, the walker, kind 4 in `0x0807EEA0`. `0x08009A10` lets one free tank start in a mission (`0x03002294`). Cards 0x1F to 0x23 give it life, 0x26 and 0x27 change its speed and its shell.
- Actors. `src/mods/more_actors.cpp` adds to the free list at `0x02004890` as `0x080041E0` and `0x0800423C` ask, with their third argument as how many must be left free. `msa::actor_number` and `msa::actor_at` go over all of them. Nothing in the game goes by an actor's address.
- Sprites. `part_listed` in `view.cpp`, on `0x08002A80`, also keeps each part in a list of up to 1024, and keeps the game's from saying no at 128, as its drawer would give up the rest of the frame. `frame_being_drawn`, on the two drawers, takes aside a tile from 1024 on or a palette from 16 on, and leaves them 0 on the stack, so that what they add to it is only the part's own. `list_sorted` orders them as the game does, and `sprites_shown` gives them to `g_ws_objs` (`patches/0011-sprites-past-the-hardware.patch`), only in levels. The renderer takes them front to back, and past 128 they share keys, as those have room for 128. `sprite_art.cpp` asks `msa::sprites_in_front`. Hooks on replaced functions went from 32 to 64 in the same patch.
- `src/mods/palettes.cpp` changes them in the runtime's copy of the ROM in memory, from `palettes.txt`, on the first frame. There is no machine yet when features install: `gbarecomp::active_bus()` is null in `install()`. `tools/palettes_sheet.py` makes that file from the player's sheet. Colors go to the GBA's 5 bits by dropping the low ones, which gets back both how rips write them, with zeros below, and how `tools/levels.py` does, with their top bits repeated.
- Color profiles. The player's Photoshop works in Adobe RGB, and its files carry that profile. The game has none: it shows the numbers as they are. So all the tools read the numbers and leave the profile alone. Exported as they are, the sheet's left sprites have the ROM's colors exactly, in 5 bits. Converted to sRGB on export, which was on at first, they move (`4890C8` to `0091CB`), and every color looks too strong in the game. For the same reason, Photoshop can show a file stronger than the game does.
- What the entries are, seen by marking them in the game (`write_mem` on `0x03001CA8 + slot * 32`, with the top bit of its first color to send it). Walter's (`000`) 2 and 3 are the gun and 5 and 6 the clothes, with the same colors in the ROM. The soldiers' (`006` to `009`) 1 to 6 are the uniform, 7 to 10 the skin, and 11 and 12 the grenade. The ROM has the same colors under several ids: the green soldier is `006 00A 015 016 017 01B 041` and the one with a shield `00D 014 020 042 1AD 1B2`, of which `006`, `015` and `00D` were seen in play. It has no shield soldier in red, blue or yellow. `002` and `005` have Walter's and Tyra's colors from the player's sheet, and were not seen in play. `001` and `004` are theirs in gray, seen when hit.
- Who has which palette: an actor asks for one with `0x08003DBC(actor, id, flags)`, 431 calls in the ROM, which finds it or loads it in a free slot. Most have the id written next to them. Read from the ROM, 26 compute it: tables by character or vehicle, `6 + color` for soldiers (0 to 3 in the spawn records), `0x4A + 0, 1 or 2` for things that blink, and `0x0805BA78`, which takes it from a list that each actor type has (`0x083E1880 + type*0x18`, `+8`).
  Each painted object: the helicopter `01D`, types `4D` and `59`-`5B`, with its bombs; the boss tank `018`, type `4E`, with its shots; the swimmer `016`, types `09` and `0A`, generators that create the swimmers (`0x08052BC8`), which ask at `0x08052CAC`; every tank `006`, the soldiers' palette, at `0x0804C624`, though the lists of types `42`-`4C`, all with the tank's frames, say `017`; and the mine `04A`, with 18 other calls, at `0x0802CEFA`. `src/mods/own_palettes.cpp` goes by where the request returns to, and gives the tanks `017` and the mine `04D`. They have the same colors, and by that reading nothing else asks for them, so `palettes.txt` can change them alone. Of 16 slots, at most 12 were in use, in 266 recorded states. Also free by that reading, with the same colors: `01B 041` of the soldiers', and `01F` of the helicopter's.
  More palettes, logged in play with the frames drawn with them (`SPRITES` in `tools/palettes_from_art.py` has a picture of each): the player's tank `120`, red with card 4 `122`, dark with card 5 `127`, the walker `131` (`125`, `129` and `133` look like their blinks), the player's plane `12A` (`130` its blink), an enemy plane `01E`, another helicopter `01C`, the gray enemy tank with a cannon `01A` (types 4F 51 69 74 CB), the old blond prisoner `139` and those tied or in a cage `1A9`, a shirtless one with a machine gun `026` (type 75) and with swords `00F` (36 37 39), the warriors with feathers `011`, orange soldiers `021`, parachutes `00B` and `00C`, the items `054`, the cards `056`, bosses `13D` (type 76), `141` and `142` (77), `143` (78), `148` (79) and `1AC` (C9).
  The pictures in `art/sprites` show every color those objects use in their frames, except 3 pixels of the swimmer's entry 2, in 2 of its 34 frames. `tanque_jefe.png` lacks the boss's dark lines (entry 5, in most frames) and the color of its shots (entry 13), so `tanque_jefe_2.png` has them, and if both change an entry the last one stays. The sheet's mine looks the other way than the ROM's, and has holes where it is white.
- `tools/palettes_from_art.py --sprites art/sprites` writes sprites to paint, from the left side of the player's sheet, and a painted copy in `art/palettes`, with the same name and size, gives its palette's line, as a layer does. One picture changes all the frames of that palette, and entries it does not show stay.
- Text (read from the ROM, and the fonts drawn from it). `0x08029C00(?, x, y, palette, string)` writes on the HUD's layer, 26 places in the ROM. In the pause the string comes from `0x083CD100` by the language at `0x0200CCE0`: the first in half-width katakana, the second `Continue` and `Back to camp`. `0x08028B44` goes through a string: `0A` is a new row and `02 n` chooses font n. Fonts 0 and 1 are at `0x08085C70` and `0x08087C70`, 32 bytes for each of the 256 codes, 8 by 8, with capitals, small letters, digits and signs. Each new letter of a screen goes to a tile of its own from tile 0 on (seen: `DELTCOPY` in File Select). The HUD's other font, at `0x08086070`, has capitals, digits, signs and katakana only, loaded at tile 0x80 by `0x08028DF8` and written by `0x08028E84`. All three use entries of palette 15, white down to blue with a dark edge, as the arcade's `PUSH START`, whose letters are 15 rows tall against these 8. Fonts 4 to 6, at `0x0808DC70`, are 16 by 16 and are for Japanese: their Latin side has only digits, `%`, `-`, `?`, E, F, H, N, P, R, T and Y. Not researched: the big letters of MISSION START and COMPLETE, and the gold ones of BASE CAMP.
- The game's texts and the prisoners' names (read from the ROM, not tried in the game). `0x083CEC50` has two pointers to tables of strings, Japanese at `0x083CEC58` and English at `0x083CF2C4`, which `0x08028B44` goes by with the language at `0x0200CCE0`. A string starts with `02 00`, as it chooses font 0. The 100 prisoners' names are entries 301 to 400 of the English table, from `0x083CF778`: `PSG.ULFIUS`, `PVT.PETIPASE`, `FSG.RICHARD` and on to `GEN.ARTHUR`, knights of the round table and some names of the staff. Before them, `PRISONER A` to `I`, `ALL SAVED` and `ALL CARDS`, and before that the cards' names.
- Prisoners saved (read from the ROM). Two bits each from `0x0200CDB0`, as the cards' at `0x0200CD70`, read by `0x080076F8(n, bit, base)`: `0x08007BFC(n)` sets prisoner n's, and `0x08007B78(n)` says 0 if it is set already. Who calls `0x08007BFC`: `0x08059EB4`, the step of taking an item whose `data+0x14` is `0x22 + n` (it plays sound 0x48, and also sets bit n in `0x03004920`, a map of this level's, cleared by `0x0805B19C` at each load and read by nothing else), `0x08007F90`, which at a mission's end gives the prisoner of `0x0807D610[mission]` if the time at `0x0200CDE8` is within `0x0807D604[mission]`, and `0x08054420`. In the recorded states, the actors holding a number are type 0xB9 in `0x0805AB25`, the breakable objects, with `data+0x14` from 0x24 to 0x4E: so a named prisoner comes out of something broken (inferred, not seen). The tied soldiers of type 0xBF, which give items, have `data+6` 0, 1, 16 or 27 and no number; `0x0804FD2A` would give one a name if its `data+6` were `0x22 + n`, and none was.
- Score and prisoners, `src/mods/score.cpp`, feature `score`, which needs `view` and the sheet of letters (its `white` font, Font 1 White of `letras.png`, the timer's digits as `timer`, and `prisionero icono.png` halved as `prison`, all in `build/interface_art.bin`, read by `msa::art_picture`). It keeps all at `0x0200F000`, so states bring it: scores, continues counted, prisoners of this mission of each, their names (u16, a number of the 100 or 0x100 + a rookie), a byte for each actor freed, a bit for each of the 100 counted in the mission, and the tally. A prisoner is freed by its first hit, `0x0805DB08` with a target of type 0xBF in `0x0804F000` to `0x08051000` (measured: a tied one, `0x0804F641`), and its `data+6` is `0x22 + n` if it is one of the 100. Hits on anything else that is not a player or ridden give points, to `msa::is_seconds(attacker)`, with the knife by the class of the record at `0x0805D948`. Lists are lost on the dead bit's rising edge, and start anew at `0x080125B8` for the first one. The tally holds the level manager's state `0x08009501` at its last step, by writing its timer at `data+4` back to 2, until it is done, and dims with the game's fade (`0x030020B0`, as `0x08003C94` writes it).
- Backgrounds: `0x08000C98(record)` queues a level's tiles from `[record+4]` to the video memory, and the map's cells are read from the ROM as told under "Art at the edge of the map".

Levels (read from the ROM, at `0x08001008` and `0x08000C98`, and measured with `tools/levels.py`, which draws them from the ROM alone: the level layer it exports agrees with pictures of the game in 13 of 14 states, in 90 to 100% of the pixels, and the rest are sprites and the HUD, at the place the camera says). There is one level for each part, 102 in `0x0809CB04`, and which one a part uses is `u16(u32(u32(0x083CD2D0 + mission * 4) + 4) + part * 0x24 + 2)`. The tool's docstring has the format: layers, tile sets, regions, cells. No two layers share regions, so these name a layer.

- While playing, the layers are at `0x03002BB0`, 0x82C bytes each: `+0xC` id, `+0x10` regions, `+8`/`+0xA` position, `+0x81A`/`+0x81C` world's size, `+0x81E`/`+0x820` ratios. The game keeps in the GBA's 256-pixel maps only what its picture shows, writing cells as it scrolls with `0x08000CF8`. What is outside that picture, `view.cpp` reads from the ROM in `margin_tile`. A layer's ratio is `((width - 240) << 8) / (world width - 240)`, and the same with 160 for height (`0x08001008`), so a far layer ends where the world ends.
- `tools/levels.py art/levels` exports everything, and `art/` is ignored. Each layer is a picture in the world's coordinates: its first row is the world's row -64, as the new view can show 64 rows above the world, and its first column the world's column 0, or -32 or -16 in the 18 layers of rooms narrower than the view, which then go up to column 319. The maps of 19 layers go on past their world with other things, which the game does not show, so a layer of the world's size leaves out the rows past the world, and in those rooms the columns too. Past the top and bottom, and past a narrow room's sides, the picture is empty, although the game draws something there, by `margin_tile`: art on those places goes over that. `level_NN_reach.png` marks in orange what only the new view can reach by the camera's zones, an upper limit (`next_canvas_top` may stop before), and `levels.txt` lists it all. For changing colors, `level_palettes.txt` has all the levels' palettes in lines that `palettes.txt` takes, `level_NN_palettes.png` shows them, and `level_NN_layer_K_palettes.png` has the number of the palette on each cell. These pictures keep the ROM's colors, whatever `palettes.txt` says, as `tools/scenery.py` compares with them.
- `tools/palettes_from_art.py`, with `build.py` and `play_320x224.cmd` running it if `art/palettes` exists, turns a recolored copy of a layer there into lines of `palettes.txt`, marked in a comment and taken away the next time. It knows the palette and entry of each pixel from the map and the tiles, and gives each entry the color most of its pixels have. `level_NN_layer_K_check.png` shows the result, with what cannot be in magenta. To undo it, delete the picture and not the folder.

Art drawn by hand on a level, `src/mods/scenery.cpp` and `tools/scenery.py`. A picture in `art/scenery`, with the name and size of an export, gives what differs from the game's layer: `build.py` and `play_320x224.cmd` turn it into `build/scenery/<regions>.bin`, which the game reads at start and which holds a u16 for each pixel, 0x8000 and a color to draw, or 1 to erase.

- `g_ws_bg_paint_row` (`patches/0006-bg-paint-row.patch`) is called for each row of each layer in the wide renderer, ahead of its tiles, and `view_layer_row` says where that row falls in the world, by the same sums as `margin_tile` and `map_layer`. Where a row has something, it hides the layer's tiles there and draws with the layer's key, so far layers, sprites, fades and the like treat it as they treat tiles. With no files the hook is not installed.
- `painted_bottom` goes into `column_art_bottom`, so art drawn below what the ROM has lets the canvas go down there, which it otherwise would not (see `next_canvas_top`), up to the world's height. `kForestRegions` keeps its rule, so past the deep part of Mission 2 part 1 it does not go below row 176 in any case. Art past the world's bottom does not move the canvas: the player paints those rows as a margin and wants the camera as it is. Letting it go there took three lines in `next_canvas_top` and worked (tried in Mission 1 part 0: more ground, less sky), if that is ever wanted.
- Fades reach it: `palettes_sent`, at `0x08003B64`, takes the same sums as the palettes being sent, and the renderer applies them to what it draws.
- It is only a picture. Collision is in the chunk's flags at `+0x10`, untouched. Colors go through the GBA's 15 bits, as the renderer's do. Art does not follow what the game animates, as the sea and the torches, or `palettes.txt`, so painting on those stops them there.

Sprites drawn from pictures, `src/mods/sprite_art.cpp` and `tools/sprite_art.py`. So far the explosions, from the player's sheets of the Neo Geo's in `art/sprites`. `build.py` and `play_320x224.cmd` cut them into `build/sprite_art.bin`, which the game reads at start. With no sheets there is no file, and the hooks are not installed. A rule needs its sheet, or the game's frames are drawn.

- How a frame gets to the screen, read from the ROM. `0x080026DC(frame, x, y, ...)` draws them all, from `0x0801191A` and `0x080119E2` for actors, with the actor in r8, and from `0x08002848` for others. On the stack: `+4` the palette's slot, `+8` the tile in video memory, `+0xC` and `+0x10` the flips, `+0x14` and `+0x18` the scale, where 0x100 is its size, `+0x1C` not zero goes to the drawer that rotates (`0x080022CC`, or else `0x08001DD0`), `+0x20` the priority and `+0x28` the depth, from the actor's `+0x34`. It returns the frame's tiles, which `0x08002894` loads if they changed. The drawers list each part with `0x08002A80`, and parts go to OAM by depth, the greatest first. Seen in play: sprites of the world have priority 1 and depths of 0x8808 to 0x8834, the HUD priority 0 and 0xFFFF. x and y are from the camera (`0x0801185C`): the body's x less the camera's, and 160 less the body's y plus the camera's. `0x03002B00` counts the game's steps, 30 a second, and stops in the pause.
- Effects have the frames of table `0x086FBDC8` (here E and a number) and the animations of table `0x086F5640`, which `0x080115BC` starts. An animation is a list of commands, and `01 04 nn nn xx xx yy yy dd dd` shows frame n at an offset for a time, where 2 is one step at normal speed. `05 nn` comes first in explosions, and may be their sound (inferred).
- Which explosion is which, logged in 10 parts. The normal one, E3 E4 E5 E8 E10 E12, is 9 steps with palette `03B`, at scales 0x100, 0x140, 0x180 and 0x200, as the game wants it larger. An actor with first state `0x0802C679` makes it, and the mine makes one of those when it goes off (`0x0802D0E0`). The grenade's, E14 E17 E19 E22 E24, is 7 steps with palette `03B`, at 0x1C0 from a hand grenade (state `0x08017ED1`), and at 0x200 from the cannon of the player's tank (state `0x0801EB21`). With `03C` at 0x100 they are the fire bomb's (below). What the walks show ending in the normal one instead, B197 of the table `0x086F4E18`, is likely the soldiers' grenade (inferred). The point they are drawn at is the bottom of the frame, and they rise from it. E3 E4 E3 with palette `03E` is a flash of actor type `BA`, and E3 to E12 also come with `03E` in other parts, so the rules go by palette too.
- `tools/sprite_art.py` cuts the sheets by the empty columns of each row, with the rows and the width of the widest frame written in `SETS`, as some frames touch and some are loose pixels. A sheet does not say where each frame goes. For the normal explosions the height is the sheet's within a row, sideways it goes where it looks most like the one before if they are of a size, and each new row where it looks most like the row before. That is a guess, with nothing to check it against. `--preview OUT.png` draws them around the point of the explosion. `RULES` says which frames, palettes and least scale take each set, and if it matters the flip, the actor's states and that frames going back are not a new start. With no set those frames are not drawn at all. `SEQUENCES` says which frame goes on each step where it is not one each. Each frame of the sheet has at most 15 colors, 47 between them all, but nothing here counts on that.
- The grenades have their places measured, in `PLACES`. The player's GIF of the Neo Geo game shows frames 6 to 26 of the hand grenade's, each pixel for pixel like those of `explosiones.png` once mirrored, so each one's place and how many pictures it lasts are known. The column's left edge stays put, and it sits on the ground up to frame 14, and from there rises about a pixel a frame. The sheet's rows do not keep that: in its second row the tops soon stay level, while the true ones go on rising, and the frames' empty sides hid where they go. That and looking for the likeness made them wobble, up to 14 pixels sideways. The GIF gives the places and not the time: it is slowed, and it repeats and leaves out frames. The player stepped through the arcade: from its first frame the explosion lasts 58 to 60 pictures of the 60 a second, each frame for 2 of them, so each is one of the game's steps.
- The small set is the large one shrunk by the Neo Geo to 0.75 by 0.65. Frame n of the small one is frame n of the large one up to 6, and n + 1 after that. Shrunk at the right place, about 80% of the pixels of the fire are the same, so that gives the large one's places up to frame 20, and from there they go by the same sums, as smoke with its loose pixels gives no clear answer. The large set has 30 frames, one for each step of that second. The small one's sheet lacks 3 of them, the large one's 7, 28 and 29, so in `SEQUENCES` the frames next to those stay for them, and both go in step. The frames that the GIF does not show, at the start, go on the ground and centered.
- The player's `art/sprites/normal de mano.png` has the same frames as that set in `explosiones.png`, with other colors, as if Photoshop had converted them (`E88830` to `FF8922`, `382810` to `3B2305`). The GIF has those of `explosiones.png`, and the player chose those, so that file is not used.
- `sprite_art.cpp` replaces `0x080026DC` for those frames and returns 0, so the game neither lists nor loads them, and nothing else of it changes. The first of a run of them by an actor starts a blast, which plays by `0x03002B00` for as long as its frames last, whatever the game's actor does. While the actor goes on drawing them the blast goes where it draws them, as an actor of the flame shot moves. After that it stays at that point, and goes with the camera. At `0x080028E4`, when the step's sprites are done, it gets its place among them by depth, and at `0x08002B00` that goes to what is shown, as `view.cpp` does with Y. `g_ws_obj_paint_row` (`patches/0007-obj-paint-row.patch`) gives its rows to the wide renderer ahead of OAM's, with that place as the key. Fades go as in `scenery.cpp`. It needs `view`: with the wide renderer's Y provider not set, it declines and the game's frames are drawn.
- The fire bomb is bomb type 2 in the player's data (`+0x5E`, where 1 is the grenade), and the first hostage of Mission 2 part 1 gives 20. In flight it is B186 to B189 with palette `036`. It lands as 9 actors in state `0x08018381` along the ground, 16 pixels apart, from the middle out, a pair every 2 steps, where there is ground, each with the grenade's frames at 0x100 and palette `03C`. `art/sprites/firebomb.png` is that row of `explosiones.png`, and goes by that palette. Its places come from the sheet: no picture of the game to measure by.
- The flame shot is a dozen actors, read from a log of each way of firing. The first (states `0x0801B14D`, then `0x0801B285`) goes ahead for 13 steps with E3 and E4 in palette `031`. The others are in state `0x0801B545`, and all move on slowly as they play. The next is a big cloud: B22 to B31 and B39 to B54 sideways, B107 to B125 and B32 to B38 up or down. Then 8 draw at most one frame of the last series and go on with E5 E8 E10 E12 at 0x180 in palette `03D`, nothing else with that palette being seen. The last is another big cloud: B55 to B80 sideways, B81 to B106 up or down. Sideways the first big cloud has the flip of the way it goes; up and down have the same frames, with no vertical flip. So those frames are the "large explosions" that the first logs saw with palette `031`.
- The player's second `art/sprites/flameshoot.png` has those very frames: 105 of the 106 are in it pixel for pixel, all but E3. Drawing it would change nothing, so no rule uses it, and the game draws them. The first one was another thing: 36 frames, about 1.25 times as large, only sideways, with the round flash showing behind the cloud, so the whole shot in one. Saved as `art/sprites/flameshoot_grande.png` it goes in: `add_flame_sets` makes it mirrored for the flip and turned for up and down (down the same as up), the round flash goes on the first step, the first big cloud's actor is what it follows, and the rest of the shot is not drawn. Tried with no window only. `art/sprites/sin_usar` has it, rebuilt from a picture of its cut, with 1 pixel of difference in one frame.
- Not replaced yet. The rings with palette `02E` (frames 137 to 146 of the table `0x086F4E18`). The mine's set of the sheet, which is not cut: the game has no explosion of its own for the mine, so that one needs telling apart the actor made at `0x0802D0E0`.

Arcade rules, `src/mods/arcade.cpp`, with `arcade_life` in `settings.ini` and how many in `[arcade]` there. Its pictures are in `build/arcade_art.bin`, which `tools/sprite_art.py` makes from the player's sheets. Tools that walk the game, as `tools/rush.py`, need `MSA_DISABLE=arcade_life`: writing the life no longer keeps the player alive.

- How the player dies, read from the ROM and logged. `0x0805DB08(attacker, target, ?, ?, damage)`, with the damage on the stack at +4, takes the life at `+0xA8` and sets `+0xBC` bit 0x80. The player goes to state `0x08016C05`, which gives the pistol back, plays the voice and goes to `0x08016D55` on the ground, or to `0x08016D89` in the air, which lands on that one. `0x08016D55` counts data `+0x14` from 48 steps, and at the end writes 0xFF in data `+0xB`. One out of the view goes by `0x08016E18` to `0x08016E59` and `0x08016E85`, which writes the same and takes the actor away. A pit is state `0x08016BB9`, and then the same. That byte is all that ends a mission: the level manager's state, `0x08009318`, asks `0x0801229C`, which says yes if the player's actor is gone or the byte is not 0, and then it fades out (`0x080093A4`) to Mission Failed.
- One hit: before `0x0805DB08`, for the player, with damage and not safe (`+0xBC` bits 0x80 and 0x40), the life goes to 1, so the game goes on as for its last hit. A vehicle has its own life, in its own actor, and this leaves it alone.
- Coming back: `0x08016D54`, on its timer's last step, and `0x08016E84` are replaced. With lives left the byte is not written, and `revive` does what `0x080137EC` does at the start of a level, less the way in, which would walk the player in from somewhere else. Then the player drops from the sky, in the actor state `0x08016D55`, which this file replaces, for 14 steps with the frames of `animacion de reaparicion.png` (one a step, by eye, and the last, crouched, for the rest), with the game's own frames not drawn. `stand_up` then gives the blink, the bombs and `P1`, and goes to standing with `0x080142B0`. Calls from a hook that come back take `runtime_call_push_return` of an address that is nowhere, as `ws_sidecar.cpp` does. A second plain `runtime_dispatch` crashes: the first return took the state's call off the stack of calls, so the next one runs the caller's code inside it. The blink is the game's after a hit, data `+0x18` (a timer, from 48) and data `+0x4A` bit 4, here for 90 steps. `+0xBC` bit 0x40 stays on while it lasts (logged). Bombs go back to 10 of the normal kind.
- Where: each frame it keeps where the player stands, riding or not, if the body's parent (`+0x10`) is the map, `0x03004530` or `0x030044B0`, and not the air (`0x03004460`) or something that moves, and not below the pits' height. The player comes back there if the camera still has it, and if not on the floor nearest the middle of the screen that `map_flags_at` finds, with room for the player. In a part where the player has not stood on anything, as falling with the parachute, or with level flags 8 or 0x40 (`0x080138A8`, not met in a part), the part starts again as the test menu's Go to does, with the player waiting in `0x08013A11`, a state that only returns.
- Continue: with no lives left, `0x08006418` returns 0 as the pause does, so the logic stops and the picture dims, and the numbers go from 9 to 0, a second each, counted in `frame`: it ended by frame 602, looking every 10. Each one narrows around its middle for its last 10 frames, and the next widens for its first 10 (by eye), as the arcade's do, by the player's account. The player's `numeros.png` fits the 8 of their picture `hud continue.png` pixel by pixel, at 130,97 of 304 by 224, which gives its place, and has other colors in 5 of its entries: greens where the picture has blues (C0C8C0 for C8D8F8, A0A8A0 for A0B0D0, 809080 for 8098B0, 607068 for 688098, 405848 for 486078). The player chose the picture's, so `NUMBER_COLORS` in `tools/sprite_art.py` changes them, and their file stays as it is. A sixth green, 284030, in 9 pixels of the 2, the 5 and the 7, is not in the 8: its blue, 304860, goes up as the others do (inferred). Measured in a picture of the game: the 8 is the same as the arcade's in its 1683 pixels, and the title in its 1389, at 5 bits a channel. `CONTINUE?` and `PUSH START` are cut from that picture by their exact colors, with the black that touches them, and the title keeps the place it has there. Without it the tool writes its own letters. START is a continue: `lives` again, and back in place. It is taken on its frame, or the game's pause would see it too. When it runs out, or with no continues left, the byte is written and the game's Mission Failed comes. Lives and continues start anew at `0x080125B8`, where the game gives the player life and weapon, which is at new starts and not at changes of part, and at the next level load after Mission Failed.
- Lives, `1UP=n` in place of the word LIFE, as the arcade has them: those left after this one. Read from the ROM: `0x080297A8` loads the HUD's tiles and writes the panel with `0x08029558` and the map at `0x0808569D` to a buffer, `0x0200B3B0`, 64 bytes a row, which goes to VRAM when `0x0200C3B0` says so (`0x08028DE4`, `0x08028D9C`). The tiles are at `0x0600C000`: 0x30 to 0x39 the digits, from `0x0808B070` in the ROM, 0x68 to 0x6A LIFE, 0x6C to 0x6E ARMS, 0x5B to 0x5E BOMB or CANNON (`0x080295D0`). Nothing in the ROM loads 0x3A to 0x3F, which are empty in the first part of all six missions (measured). `show_lives`, once a frame from `0x08006418`, so only in a level, puts 5 tiles there and in row 0 from column 5: all by the HUD's own layer, so they go with the panel and dim and fade with it. The tiles of that row start with the panel's edge, so a letter of 8 rows loses the black under it, and the bar's edge takes its place. U, P and = are drawn in `arcade.cpp`, in the shapes of the player's picture `ejemplo de hud.png`, whose 1 and 2 have the shapes of the GBA's digits.
- The bar on foot is empty, as the value goes to 0 before `0x08029678` from `0x08012160`. Riding, it has the vehicle's life as always: `0x080295F4(value, riding)` draws it in palette 12, green, or 14, orange, as the arcade's in the player's picture.
- The fall, with the player's `muerte por proyectiles.png`, and `tyra muerte.png` for her, for either soldier (`g_falls`). Read from the ROM: in `0x08016C05` the player looks by the sign of `+0xB5`, against the way the hit throws them, and on the ground stays in place, with the frames of `0x0807ECF4`, while in the air goes off at 2 pixels a step and up at 0xA9800, with those of `0x0807ECF8`. The sheet is only for what is not a knife, on the ground, as the player asked: the game's own frames serve for a knife, and the game has its own for the air, which stay also on landing. For the rest `drawing`, first at `0x080026DC`, does not draw frames of that soldier in `0x08016D55`, and the sheet plays in their place, a frame every 2 steps, staying on the last for the rest of the game's 48 steps, 1.6 seconds. The player goes back 45 pixels in all (`kDeathSlide`, by eye), only in the picture, along what `map_flags_at` says is floor, stopping at a wall or a ledge.
- What hits (read from the ROM): `0x0805D948(attacker, target, record)` makes the hit and calls `0x0805DB08`, with the record in r2. A record is 0x18 bytes: s16 x, y, width and height of a box from the attacker, u16 class at `+8`, u8 kind at `+0xA`, which goes to the target's `+0xB4`, flags at `+0xB` and u16 damage at `+0xC`. The target's `+0xB5` gets the direction. The ROM has 340 of them, found by how they end, in classes 0 to 19. Class 2 is the knife (measured): the player's own is `0807F1B0`, and a soldier's is `083CBB54`, with a box in front of it, and before each comes a record of the same class and no damage (`0807F198`, `0809F7E4`). Also measured: the player's pistol is class 6 (`0807F420`) and the grenade 9 (`0807F360`), and what else hit the player in 12 parts was of classes 3, 4, 6 and 9. Of 23 records of class 2 for enemies, one is a small box around its actor (`083CBDE0`), and it was not seen: if it is something thrown, it gets the knife's death. `damage_coming` keeps whether it was a knife until `revive`: wiping that whenever the dead bit was off gave a knife the sheet, so that bit goes off at some point after the hit (not looked into).
- The mission's end (read from the ROM, and seen in a state of the player's where it overlapped): the level manager is the actor at `0x02000100`. It plays in `0x08009319`, and when bit 0 of `0x0300228D` is set (`0x080098D8`) goes by `0x08009404` to `0x08009461`, `0x08009499`, `0x08009501`, with the big letters, and `0x08009545`. No signs are added in those, as `IN` on a tank left free went over MISSION COMPLETE.
- Which sheet. `data+0` is 0 for Walter and 1 for Tyra (measured, by picking her), and `art_of` goes by that. `TYRA_SHEETS` in `tools/sprite_art.py` has her own, `tyra muerte.png` and `tyra animacion de reaparicion.png`, on an empty background, with 18 and 7 frames and her colors, which go as they are. For one that is not there it makes hers from Walter's, by finding each color in his palette and taking that entry of hers, from the ROM and `palettes.txt`, with his shapes.
- Vehicles, read from the ROM and logged. A tank: `0x0801CF65` free, `0x0801D0E9` and `0x0801D14D` getting in, `0x0801D1CD`, `0x0801D2E9` and others ridden. `0x0801E470` is a tank with no life, which it goes to after the hit's states `0x0801DFE5` and `0x0801E075`: a voice, then 96 steps in `0x0801E4C9`, where the jump button gets out, and it blows up, `0x0801E7A8`. That throws out whoever is in it, unhurt, and here that costs a life. Getting out on purpose, `0x0801E648`, leaves it rolling to blow up against something. The plane of Missions 4 and 5 is `0x0801F13D` free and `0x0801F8E5` with no life, and losing it is no death: in the air battle the player falls to the parachute's part. A third family of code has `0x08022CD9` with no life. No recording has any of it, so its free state is not known. `IN` goes over `kFreeVehicles`, each with how far ahead and how high, `OUT` over `kNoLifeStates`. The walker free is `0x08020A6D`. A plane's rider sits 12 ahead of its body and 15 over it (measured), its picture a child in `0x080204F1`.
- `cut_signs` in `tools/sprite_art.py` takes the cells of the player's sheets, between their white lines. They are drawn through `g_ws_obj_paint_row`, which now passes on to the next painter, in front of the world's sprites and behind the HUD, and the continue's in front of all. `P1` goes over the player on coming back. A frame of a sign lasts 2 steps, by eye: there is no measure from the arcade.

The interface, `src/mods/interface.cpp`, feature `interface` in `settings.ini`, which needs `view`. The game's menus in a new skin at 320x224, the pause, and the options menu. The game's logic stays: its menus go on as always, and what they show is read from its memory. Off, or with no `art/sprites/letras.png`, the game's own menus.

- The letters are the player's `letras.png`, a rip of the Neo Geo's fonts, doubled, with a green back in each cell, between magenta lines. `tools/sprite_art.py` makes `build/interface_art.bin` from it, with `FONTS` and `BORDER`: small 8 by 8, big 16 by 16 and tall 8 by 16, by their codes, and the 8 pieces of a window. Big and tall are those of `CONTINUE?` and `PUSH START`. It has more that is not used yet: the timer's digits, the HUD's labels and others.
- All is drawn in one picture of 320x224, given to `g_ws_obj_paint_row` a row at a time. Its key says where it goes among the game's layers, measured with a test picture on the title, File Select, Difficulty, Soldier Select, a level and the pause: 0 in front of all, 256 under the text of BG0 only, 512 under that and the frames, in place of the art at the back, 768 behind all. `msa::set_canvas_open` turns off `g_ws_pillarbox` in `view.cpp` on those screens, which is what leaves black around the original picture. Fades go as in `scenery.cpp`, but not in the pause, which dims with them.
- Which screen, by the state of the actor that runs it, measured on each one. Base Camp's after a mission is not the first of the pool, as from a new start, so all the pool is looked through. Title `0x08004D79`. File Select `0x08026800` to `0x08027400`, with `0x08026951` for Difficulty. Soldier Select `0x08024800` to `0x08025000`. Base Camp `0x08025300` to `0x08025500`. Mission Failed's menu `0x080058E5`, on an actor out of the pool, at `0x020047C0`. In a level the level manager is not free (`0x02000108`), and the game's pause has `0x0300220E`.
- Cursors, in that actor's data, found by what a key changes in memory and comes back with the other one: File Select `+8` (the 3 files, Option, Delete, Copy), Difficulty `+0x17`, Base Camp `+0xC`, Mission Failed `+0xE`. What opens beside Base Camp's list has an actor of its own: `0x08025CAD` the cards, `0x08025E25` a card open, `0x08025F15` the prisoners, `0x08026029` saving, `0x080261E5` quitting, `0x08025BC1` "Proceed?". In its data `+2` is the line of a list, and `+8` the answer of a question, 1 for YES. Soldier Select has `+0`, 1 for Walter and 2 for Tyra (not used). Cards are bits at `0x0200CD70` (`0x08007BB4`).
- What the menus say comes from their layers, BG0 and BG1, by the tile of each cell, as the game's fonts go to video memory as they are ("Text"). `read_layer` compares each tile with those of the fonts, in a table made on first use. The fonts have one picture for 0 and O, so it is a letter next to a letter. So File Select shows `Walter`, `CARD 000/100`, `STAGE 1/5` and all its questions, Base Camp all its names, with no reading of the save. A list has its number on a row of BG1, 3, 6, 9, 12 or 15, and its name on the next one.
- A card's own screen has its picture, arrows and ON and OFF from the game, at its place, through a hole in the window. Soldier Select keeps its faces and frames, with a new back, and Mission Failed its letters, with its two choices in a window over its own. The title has the new back behind its art, as its logo is part of that art: with the back over the art, only a dark copy of the logo is left.
- Buttons. A feature's `frame` reads them from the host, and has its own edges and repeats. While a menu of its own is open the game must get none: `0x08002FD0` is replaced by zeros in `0x03004448`, `0x0300444C` and `0x03004450`. That goes on after closing until no button but the directions is held, or the game would see it as new. The game sees a button before `frame` does (measured: `0x0300220E` was already set on the frame the press was first seen), so what opens the pause must not count for the pause.
- The pause. `0x08006498` draws its window and is replaced by nothing, clearing `0x03002217`, and the rest of the game's pause goes on: sound, dim, no logic. To end it, before `0x0800653C` it writes the cursor, `0x03002216`, 0 to go on or 1 back to camp, and bit A in `0x03004448`, so the game does it as if pressed. From then until no button but the directions is held the game gets none: with A still held it was new for the game, and the player jumped.
- The options. `g_rows` has each one, in tabs: a row of `Kind::Section` starts one, `g_section` is the one open and `open_section` goes to it, with L and R in `options_step`, and DOWN and UP go round inside it. `g_rows` is in the order of the tabs. What says NOW has `MSA_LIVE_FEATURE`, or a number read again by `msa::settings_version`. Those features install even if they start off, and their hooks ask a flag: `overclock`, `low_lag`, `cheats`, `better_sound`, `scenery`, `sprite_art`, `tank_steps`, `arcade_life`. Measured on changing them from the menu: the HUD's tiles with `arcade_life`, SOUNDBIAS going from `0x4200` to `0x200` with `better_sound`, the word at `0x03000208` stopping with `low_lag`, `Select` not opening the test menu with `cheats` off. 48 changes in 6 rounds with play between them on the windowed path, with no window, ended well. Lives and continues are read at each new mission, NEXT. RESTART: `view`, `palettes` and `own_palettes`, which change things on the first frame or when a palette is asked for, and the window's mode and size, which only go in as arguments.
- `msa::save_setting` changes that line in the file, and leaves the rest as it is. It writes the file the game read, and with no `MSA_SETTINGS` also the one in the folder above, as the `play` scripts copy that one over it at each start. So tests must have `MSA_SETTINGS` on a copy, or they change the player's settings.
- Auto fire (read from the ROM). `0x030019A8`, 1 for on. `0x080034F0` clears it at boot, and `0x080034FC` and `0x0800350C`, which read and write it, are only called from File Select's OPTION row, in `0x08026C6C`, the step of its rows, with LEFT and RIGHT. Nothing saves it. So `frame` writes it each frame from `[game] auto_fire`, and a `before` on `0x08026C6C` takes LEFT and RIGHT off that row. When it is on, the key function at `0x080030C4` makes fire, bit 0x10 of its words, new on each frame it is held (measured, holding it 180 frames at the start of Mission 1: 2 actors born with it off, 23 on). A on that row does nothing in the game, and `frame` opens the options, only in the list of files, `0x08026B55`.
- Buttons on screen. `tools/button_icons.py` draws them, 16 by 16, and `tools/sprite_art.py` writes its sheet once as `art/sprites/botones.png` and from then on reads that file, so it can be painted over. Its rows are Xbox, PlayStation and Switch, and its columns `a b x y lb rb lt rt l3 r3 start back dpad`, the names of `keybinds.ini`. `draw_key` draws a key with its name, in at most 5 letters. `draw_button(bit, x, y)` takes a button of the GBA and shows what is bound to it, and for A and B the menus' own OK and BACK, so a hint follows a change. `family_shown` goes by `g_host_pad_family`, 0 with no pad, 2 PlayStation, 3 Switch and 1 for the rest, from `SDL_GameControllerGetType`, and `g_host_pad_touched_last`, which a key clears and a pad sets (`patches/0008-controls-at-run-time.patch`). `[game] button_icons` can fix it. On a Switch pad SDL goes by the letters on its buttons, not by their places (read from SDL's header, no real pad tried), so `a` is the one with an A. B does nothing in File Select's list, Difficulty, Soldier Select and Base Camp's list (tried, or no test of it in their code), so those only say OK. The game names its buttons in only one question it still shows, at `0x080849A2`, `A Button : Delete` and `B Button : Cancel`, and `draw_file_select` turns those two lines into hints.
- Changing the controls, same patch. `CONTROLS` in `g_rows`, where `Kind::Control` has its bit in `low`. A sets `g_listening`, and `listen_step` waits for what opened it to be let go, then takes the first of `host_pad_down`, on the pad in use (a b x y lb rb lt rt l3 r3), or `host_key_down`, for 300 frames. `host_set_pad` and `host_set_key` change the host's tables. A key another button has swaps, and on a pad a button left with nothing takes what this one had. A control given to a button stops being the assist's, and comes back when it is free, from `assist_pad_asked`. Keys not taken: Escape, which quits, F1 to F12, the system's, the assist's, hotkeys with no modifier (Tab, F), and those of directions, Start and Select. `save_controls` writes only the lines that changed, with `msa::save_keybind`. `g_wait_release` then waits for all to be let go, as the button just pressed may be one of this menu by now. OK and BACK are apart from all that, with rows of their own, `Menu OK` and `Menu BACK`, by `host_set_menu_key` and `host_set_menu_pad`, which swap them if the other one has it. While `g_host_menu_controls` is on, `pump` takes the GBA's A and B from `menu_key` and `menu_pad`, K, J, a and b unless `keybinds.ini` says other with `menu_ok` and `menu_back`, and R and L give way if they share one. The game's menus read neither L nor R (read from the ROM). `frame` turns it on outside a level (`0x02000108` free) and in the pause. At each change what is held means another thing, so `g_until_released` and `g_wait_release` hold it from the game and from these menus until no button but the directions is held: B held on pausing, as a grenade, would close the pause, and on leaving it B, as BACK, would throw one (both measured, neither happens). The test menu stays out of this, as it needs L and R, and goes by what plays. With `--tcp` there is no host window, so these rows and the hints' buttons are empty there: test them on the windowed path.
- Not done: the map, the mission's start, "You got a card", the mission's end. They stay as the game has them, with black around. `tools/sprite_art.py` has no way yet for a picture of the player's own behind a menu: `plain_back` has what is there for now.

Collision (read from the ROM, and measured by logging each read at `0x0800A044`). The chunk's `+0x10` has a word for each 8-pixel tile, as `map_flags_at` in `view.cpp` reads it. `0x08000EC4` reads it, and only `0x0800A044` calls that. It works for a move, with its state at `0x03004590`: `+0`, `+4` the place in 16.16, `+8`, `+0xC` what is left of the move, `+0x1E` the word's low byte and `+0x28` the actor.

- The low byte is a shape. `0x083CD300` has a function for each of the 256, given the word and what is left of the move, which returns `0x58` for nothing. So a tile can be solid or not by the way the move goes. 00 and 04 are floors, solid unless going up steeply (`8*dy <= dx`), so one can jump through them from below. 02 is solid for going up or to the right (`8*dy + dx >= 0`), like a ceiling. CA and CB are walls. E8 and EC next to each other are a slope 16 wide and 8 tall going up to the right, and ED and E9 one going down, as in Mission 1 at x 240 and x 1184.
- The top two bits count unless they are over `0x03004514`, which was 2 for the player on foot, enemies and the tank, in all that was logged, so `0x8002` and the like are as solid for them as `0x0002`.
- The tank is type 0x77. It moves by three points, its center and a wheel 26.25 pixels to each side. The center's y is halfway between the wheels, and each step moves the rear wheel first, and the others only as far as it went.

The tank on the steps (`src/mods/tank_steps.cpp`, `tank_steps` in `settings.ini`). The steps of Mission 3 part 0, 24 pixels tall, could not be climbed with right held: at x 1376 and x 1648, of 192 jumps at each, from many places and with short and long presses, none went on. With everything off the tank takes the same path, frame by frame, so this comes with the game and not with the port. In 81 of those at the first step, the rear wheel stayed on top of a row of `0x8002` at y 48, which lies one row over the upper floors and goes on over the low floors, against a wall of `0x80CA` above it. Others left the tank leaning on the step, with its center against the wall. A second jump got through 24 times of 192 at the second step. Going left, the step at x 1472 is like them (none of 192), and the one at x 1248 is not (154 of 192, and a second jump always).

So for the tank alone, by its type at `+0x28`, the map changes when it is read, at the end of `0x08000EC4`: slopes up to the upper floor on those three, no walls under them or above them, and no strips from x 1336 on. Without the strips, a tank that an enemy holds back on the upper floor does not start to jump between y 48 and y 56. Measured: with right held and no jump it goes up all three and on, with y staying at 48 up there. Of 192 jumps at each, none stays stuck, and of those not past the step at the end of 90 frames, still on the slope or on the low floor, a second jump takes all of them past it. Someone on foot takes the same path with it on and off. It can jump on the upper floors now, and its picture can go over the platform above, as nothing there stops it.

Sound (read from the ROM; the numbers measured by logging `R0` at `0x08071FA8`). The engine is m4a. `0x08071FA8(number)` starts a song, from the table at `0x080A3798`: 151 entries of 8 bytes, a pointer and the player's number as u16 at `+4`. Player 0 is the music, numbers 1 to 17 (18 to 29 are empty), and players 2 to 5 are sound effects and voices.
`0x08072074` stops one, `0x080720DC` and `0x08072114` stop and resume all, as in the pause, and `0x08072140` looks like a fade (inferred from what they call). The players' table is `0x080A3750`. By part, from the table of levels at `+0x10`: Mission 1 is 7, Mission 2 is 9, Mission 3 is 5, Mission 4 is 11, Mission 5 is 3 (8 in some rooms, 1 in the final battle), the Dungeon is 2, bosses are 4, and 17 is in several short parts.

The limits of that engine, measured. `SoundInfo` is at `0x0200D600`, by the pointer at `0x03007FF0`, with `+6` maxChans at 12, the most it has room for, as its channels at `+0x50` end where the PCM ring starts, `+0x350`, a number written in `0x08071346`, `0x08072368` and `0x080725B8`. 13379 Hz, mono. `0x08071BF0` gives a note a voice: one that is free, or else one letting go, or of lower priority, or of equal priority on a track at a higher address. At `0x08071DD6` with r4 at 0 it had none. Music has priorities 0 and 1, effects 10 to 60, so a full engine takes from the music first. Over a minute of nonstop fire with the game as it comes, no note was ever left out, in 3 parts. What cuts sounds is `0x08072694(player, song)`: `+0xB` of all the players is 0, so it never looks at priorities, and a song on a busy player replaces what it had. `0x080A3750` has 6 players, 12 bytes each: a `MusicPlayerInfo`, its tracks, how many, with 9 tracks for player 0, music, and 2 for each of 2 to 5, effects. Player 1 has no songs. Player 2 is the weapons (songs 30, 31, 47, 48 and others: 31 lasts 61 frames, and the next shot cut it at 18), 3 and 4 explosions and voices (55 lasts 72 and was cut at 16 by the next one). A track that ended has let go of its voices, so a player that says it is busy, with a track waiting, may be silent: what counts is a voice in the chain of `+0x20` of a track, by `+0x34`.

`src/mods/more_sounds.cpp`, `more_sounds` in `settings.ini`. A `before` on `0x08072694` changes r0 to a free one of 12 extra players at `0x0203F000`, 0xE0 bytes each with 2 tracks, if the player asked for is still heard. A song asked for less than 8 vertical blanks after it was last asked for, and still heard, is a burst, and goes nowhere: r0 is `kNoPlayer`, memory with no ident, on which `0x08072694` returns at once. `kSongAsked` has a byte per song, so a burst lasts while it goes on. The plane's missile is why (`0x08020829`): song 56 and song 55, and then its 13 fragments (`0x0802CA20`, state `0x0802CAD1`) ask for 55 twice every 2 steps, for about 16 steps, which on the game's one player cut each other. EWRAM from `0x0200E2B0` up was all zero in 201 recorded states. `open_extras` does what `0x0807261C` does, by itself, also after loading a state from before they existed. `0x08072074` and `0x080720DC`, which stop a song or all, and `0x08072114`, which lets them go on, are followed by hooks, as those only know the table. A stopped extra's voices let go as at a song's end, so the engine turns off the sound chip's too. `+0xC` of `SoundInfo`, maxLines, 60 lines, is written as 0: the mixer leaves out its last voices past that.

`src/mods/sound.cpp` turns on the framework's enhanced mixer, `mp2k_shadow`, which only runs at 65536 Hz (`GbaAudio::mix_slot`), while the game never writes SOUNDBIAS, so it stays at 32768. It checks itself against the real mix and only then plays (`vf_.proven()`). The host opens one channel: `want.channels = 1` in `host_window.cpp`.

Player code, read from the ROM (names are mine):

- Actor: `[actor+8]` is its current state function; `[actor+0xCC]` points to the player data.
- `0x08014410` is a player state. It calls `0x080134A8`, which returns 2 when `data[0x4D]` is not 0
  or 1 and bit 3 of `data[0x4A]` is set; it then flips `actor[0x27]` bit 0 (probably facing), clears
  that bit, and the state calls `0x080143D0`, which sets an animation, stores `0x08014411` in
  `[actor+8]` and calls it right away through `_call_via_r1` at `0x08073778`.
- Pressing Left and Right together makes that pair recurse without end: the guest stack runs down
  through IWRAM (SP reached 0x03004460), memory corrupts, and the game lands in the BIOS boot code.
  The original game does it too, in the reference interpreter as well; a real D-pad just cannot
  produce the input. `patches/0001-block-opposite-dpad.patch` releases both directions, like mGBA.
- `0x08013390` reads the buttons once per frame (flag `data[0x4B]` bit 7, cached in `data[0x54]`). It
  loads `data[1]` into r0 and calls `0x080031F8`, which ignores r0 and returns `0x030019B0`, read as
  the button state. `data[1]` is the player's index: see "Two players".
- The player's actor is fixed at `0x020048A0`, not in the pool below; its life is at `+0xA8`
  (`0x02004948`, starts at 50, seen dropping by 10), and its body at `0x0200491C`.

Actors: a pool of 128, 0xD0 bytes each, at `0x02004AE0`. A free one has state `0x080040A9`. `+4` type, `+8`
state function, `+0xC`/`+0x10` previous and next in the list, `+0x14` parent, `+0x27` flip bits,
`+0xA4` body, `+0xCC` data (0x80 bytes per actor from `0x02000640`). A body has `+0x14`/`+0x18` x and y
as 16.16 and `+0x1C`/`+0x20` the previous ones. `0x080041E0` creates an actor and `0x08004334` removes one.

The game's main step, `0x080003F8` (read from the ROM; the timing measured with the log and tools named
here). If no vertical blank came since the last wait (`0x03000200` counts them), it waits for one with
`0x0800027C`. `0x08002FD0` reads the buttons (`0x04000130`). It waits again, copies sprites (`0x08000A74`)
and writes the scroll registers (`0x0800092C`), so the next frame shows the last step. Unless paused
(`0x08006418`, kept in `data+0xE`), it adds one to the step counter `0x03002B00` and runs the logic
(`0x08009EA4`, `0x080029B4`, `0x08004424`).

- So logic runs at 30 Hz. With everything in step, every second frame has no changed pixel at all:
  `tools/framechanges.py STATE FRAMES` must print 0 for even or for odd frames.
- While paused it loops back to reading the buttons, so it writes the registers every frame with no new
  step. Recorded moments with a frozen picture have a step counter that stands still. `0x0200CEC4`, the
  other flag tested there, is not the pause: it was 0 in all of them.
- A button takes 4 or 5 frames to change the picture in the game as it comes (`tools/inputlag.py`). It is read a
  frame before the logic that uses it, and the logic's result waits two vertical blanks to show. `lowlag.cpp` moves the waits, and it takes 1 or 2. See below.
- The game slows down when the logic takes over 2 frames, as in busy scenes of Mission 4: a step then takes 3. `overclock.cpp`
  sets `g_runtime_cpu_shift` (`patches/0004-faster-cpu.patch`), which charges the CPU and DMA an eighth of their cycles
  against the devices, in `runtime_tick` and `drain_dma_steal`. The screen, sound and timers keep their rate, and the logic
  still waits for the vertical blanks, so the game's speed does not change. It also makes late scroll writes (below) rare.
  Recordings replay with the same setting they were made with.

OAM use peaked at 44 of 128 in Mission 1.

The game keeps its developers' debug options in `0x03002AF8`, and still obeys them (read from the ROM; the three in the test menu measured). Its hidden
menu names them, in half-width katakana, with a table from line to bit (`0x08079C44` and `0x08079CC4`):

| Bit | Label in the ROM | What it does |
|---|---|---|
| 7 | ﾑﾃｷ | Invincible: `0x08015490` keeps `actor+0xBC` bit 0x40 on, which `0x0805DB08` skips. Also for vehicles, `0x0801C36C`. It does not cover pits. |
| 11 | ﾑｾｲｹﾞﾝ POWｶﾞﾝ | The weapon's ammo does not go down: `0x080130CE`, `0x0801C2F2`. |
| 10 | ﾑｾｲｹﾞﾝ ｸﾞﾚﾈｰﾄﾞ | Grenades do not go down: `0x080129F4`, `0x08012A72`, `0x08016918`, `0x0801C2BA`. |
| 8 | Rﾎﾞﾀﾝ､ﾃｷ ｾﾞﾝﾒﾂ | "R button, all enemies die". `0x0805D7EE` writes 0xFF to `0x03004D98` when R is pressed, in the hit grid's code. In one test, with enemies in view, the actor count did not change more than with it off. |
| 0 | VIEW INFOMATION | Text on screen, from `0x0800051A`: enemies, time, player, level. Not tried. |
| 5, 6, 15 | VIEW ATTACK, BODY, PUSH RECT | Each box goes through `0x0805E98C(actor, box)`, from `0x0805E58A`, `0x0805E8E6` and `0x0805D764`, which draws four sprites of a corner, all alike. They work on the view, but are hard to read. |
| 3, 4 | VIEW GEO SCROLL A, B | Not researched. |
| 14 | "PAUSE" ﾋｮｳｼﾞOFF | Not researched. |
| 1 | | Read in the pause, `0x08006444`. Not researched. |

The first item of the root of that menu is at `0x080798D0`: DIP 1 and 2 (the two tables above), stage select, test stage, reset and others. Labels for sound test and color
bar are nearby. How the game opens it was not researched. The game also has leftovers on Select held, which is otherwise unused: `0x0805BCCE`, `0x0805BF5A`, `0x0805C394`, and Select + L in
the final boss's code at `0x0806E554`, which touches its life.

The test menu, `src/mods/cheats.cpp`. It replaces `0x08006418`, the pause, called once a frame in a level. Returning 0 is what the game's pause does, so
the logic stops and `0x08000304` dims the picture, and `0x08000354` restores it on the next nonzero. It reads the buttons from the game's own `0x03004448` (new)
and `0x03004450` (with repeats, which include the first press). It draws through `g_ws_ui_pixel_provider`, which gets coordinates of the original picture,
set only while there is something to draw. That needs the view: with no tilemap provider the menu does not open. The options live in the game's memory, so they go in save
states and last through rooms, and nothing else is kept but the last ground for pits. On closing with another weapon, it calls `0x08012BD8(player, weapon)` in
place of the pause. That is safe because the guest call is made as the main step's own: `runtime_dispatch` runs it, the guest's return unwinds to the hook, and R15 is
what the caller expects, with a yield handled as for any call. The function plays the voice and returns 1, so a step runs.

- A replaced function's return must take the call off the runtime's stack (`runtime_call_should_return`), as a guest's return does, and `msa::guest_return` now does it. An outer
  return cleans up for most, but `0x08006418` is called by the main step, which never returns, so each frame with the menu open left one call there. At 1,024 the runtime aborts:
  about 17 seconds. `savestate_save` writes the stack's depth at offset 0xF0 of the file, which is how this was measured.
- Hit boxes: `box_drawn` replaces `0x0805E98C`, so no sprites are used, and the return address tells the kind (`0x0805D799` push, `0x0805E90B` body, the rest attack). Each is drawn
  into `g_box_pixels` at the next sprite copy, `0x08000A74`, as that is when the picture of that step goes on screen, and the provider looks each pixel up.
- Go to: the level manager is the actor at `0x02000100`. Its data has what it loaded at `+6` and `+7`, and in its state `0x08009318` it loads what `0x0300228A` (mission) and `0x0300228B`
  (part) say, unless the part is 0xFF, once `0x08009944` says both players can leave. That is what the ways out do, through `0x08009734`. `0x0300228F` is which way in, and 0 is
  the first. `0x08009944` says no in some vehicles, as in the air battle, so the menu replaces it while it waits. The index 5 of the mission table is the Dungeon, a secret mission according to the player. Read from the ROM:
  `0x0802A09C` prints "DUNGEON" for any index over 4 and "MISSION n" for the rest, and the names at `0x083CF6AC` are WEIRD RUIN, PANDORA, TUTOR'S LOVE, CAVE MAZE, ANCIENT SOUL and DUNGEON.
  How the game opens it was not researched. It has 50 parts, named 6-01 to 6-50, "no title". Part 43 starts the player over a pit with way in 0, and part 13 sends the player to part 11
  by itself. Those two may only make sense entered from another room (inferred). Indexes 6 to 11 are left out: they have very few parts, and their first byte says they are of another kind (not researched).

Weapons (read from the ROM): `0x0807ED5C`, 16 bytes each, 19 of them: `+0` id, `+1` family, `+4`/`+6` ammo and more ammo, `+8` voice, `+0xA`/`+0xC` the same with a card
(`+0xE`, through `0x08007BB4`). The player's data is at `[0x020048A0 + 0xCC]` = `0x02000010`: `+0x5D` weapon, `+0x5F` grenades, `+0x62` ammo (s16, -1 is infinite, and at 0 `0x080154D4` goes back
to the pistol). The HUD keeps copies at `0x02004970`. Items give weapons through `0x080590EC` on, in the order 5, 2, 3, 4, 6, 13, 12, 15, 14. Fired one by one, those are: heavy machine gun, shotgun,
rocket launcher, flame shot, laser, iron lizard, enemy chaser, super grenade, drop shot. These names come from what each looks like, with 12 and 15 as the player named them after playing. The most shots in the air of each is `+2` of its line: 1 for the shotgun and the flame shot, 2 for rockets, the iron lizard and weapon 15, 3 for weapon 12 and the drop shot, and no limit for the machine gun and the laser. Weapons 1, 7 to 11 and 16 to 18 have no item, and fire plain bullets or nothing.

## Status

Runs natively. The user played it in a real window and it runs well; their one crash was the Left+Right
case above, fixed and checked by stepping the same state and buttons. Verified with no window: boot,
every menu above, Mission 1 movement, damage, the Mission Failed screen, and saving and reloading.
Tyra is only another picture of the player, as the user says after playing as Tyra.

## Arcade camera (in progress)

Goal set by the user: 320x224, the resolution of the arcade Metal Slug, built in parts.
`MegaManZeroRecomp/src/mmz_extended_view.cpp` is the reference: it runs the game's own background
streamers at shifted positions, caching maps for the margins, and hooks spawn and OBJ clipping.

Parts, all in `src/mods/view.cpp` (`play_320x224.cmd` shows it, `play.cmd` stays at 240x160):

1. Done: the 320x224 surface. `view_geometry` sets the margins.
2. Done: real background on all four sides, read straight from the level data, simpler than the
   Mega Man Zero method because this game's maps are random access. `patches/0002-native-view-top.patch`
   adds `g_ws_native_view_top`: the canvas stays inside the world and the original picture slides
   inside the canvas. Background (parallax) layers wrap sideways and reflect above their art. Screens
   whose world is narrower than 320 (menus, title, the boat intro at 256x176) get black margins.
3. Done: the HUD (BG0) anchored to the canvas corner in levels, off its edges as the player chose, in `[hud]` of `settings.ini`: `down` and `left` for all of it, and `panel_down` more for the panel, beside the soldier's picture, as `map_layer` goes pixel by pixel. That goes only for x from 24 and the first 3 rows of the map, while `0x0200B3B6` has the panel's corner, tile 0x64, so that nothing else on the layer is cut in two.
4. Done: sprites past the original edges. The clip limits of the frame drawers are widened with
   `[[thumb_alu_immediate_override]]`, and the renderer decodes coordinates with the X and Y providers.
   OAM's 8 bits of Y cannot say where a part is: the canvas and what sticks out of it pass 256 rows, so a part just above the
   view reads like one at its bottom, and a part 32 tall did show there. `sprite_y` takes each part's whole Y from a table kept
   aside, on the way the game takes the part: the two drawers have it in r4 at `0x0800222A` and `0x08002630`, for the part
   at r8 and at ip, in `0x03000C90` (8 bytes each). `0x08002A80` adds that part to the list at `0x03000D90` (12 bytes each, index in
   `0x03000C80`), `0x08002B30` leaves each one's sorted place at `+0xA`, `0x080028E4` copies it to the buffer at `0x03001590`, at
   `count - 1 - place`, and `0x08002B00` copies the buffer to OAM, once a step. Those are the only two callers of `0x08002A80`. The
   other way in, `0x08002A28`, is only the game's debug boxes, which `cheats.cpp` replaces. After loading a state the table is
   empty until the next step, and the Y is guessed for that frame.
5. Done: objects appear past the canvas and the player's shots fly up to its edge, because the generic
   on-screen tests below follow the canvas. Each enemy's own tests still use the original screen.
6. Done: the player's walls follow the canvas, staying 16 pixels from its edges (live, Mission 1: the
   tank's fight, the helicopter's, the level start, where x 16 still has ground). See `0x0800E7F4` below.
7. Done: the canvas stays still in a jump. See below.
8. Done: anything on the canvas can hit and be hit. See the hit grid below.
9. Done: animated areas of the map show in the margins. See the background engine below.

Known problems are listed in `CHANGELOG.md`, and what comes after the camera in `ROADMAP.md`. The user played
Missions 1 to 3 at 320x224; `tools/walk.py` cannot pass the climb at 384x1024, so use the states of those
sessions. Their recordings have a `.replay.state` every 600 frames, which also finds real targets and
scenes: list the actors of every state, instead of building a scene by moving them.

The game's levels (read from the ROM, each one entered with `MSA_WARP`). `0x08008E70(mission)` returns a mission,
from pointers at `0x083CD2D0` (0 to 5), `0x083CD2E8` (6 to 8) and `0x083CD2F4` (9 to 11): `+4` is its list of parts,
0x24 bytes each, ended by 0xFFFF, with `+2` a level number and `+4` a name left in by the developers. `0x08009090`
loads the one at `0x0300228A` (mission) and `0x0300228B` (part). The table of levels is at `0x0809CB04`, 0x24 bytes
each: a header (`+4` world width and height, `+0xC` the regions of its first layer), the script at `+8`, the camera
zones at `+0xC` and, it seems, the song at `+0x10`. Parts by mission, as width x height:

- 0, Mission 1: 2416x240, 1536x208, 496x176 (boss), 256x176, 256x176 (the boat scene), 384x1024 (climb, no far layer).
- 1, Mission 2: 2560x640, 1984x288, 512x176 (boss, 3 layers), 512x176 (a hidden room).
- 2, Mission 3: 1744x512, 1488x672, 512x192 (train boss), 384x176, 256x176, 512x176, 1472x496, 256x176, 256x176,
  2048x224 (waterfall and water).
- 3, Mission 4: 2448x256, 1328x1024, 2016x1088, 528x176 (airship boss, in a layer), 256x176, 976x816 (under water).
- 4, Mission 5, 26 parts, mostly 288x176 to 1248x256 rooms. Part 14 is 256x320 (a boss made of 3 layers), 15 is
  480x480, 16 is 2048x176 (the bridge), 22 is 512x256 (air battle: the sky loops), 23 is 352x2016 (parachute), 24
  is 3072x256 and 25 is 512x192.
- 5: over 40 small rooms named `6-01` and so on. How they are reached is not known yet.
- 6 and 7: the attract demos. 8: How to Play. 9 to 11: named development tests.

Camera zones (`tools/zones.py`). Each level has a list of them: a rectangle the player can be in, and the box the
game's camera stays in meanwhile. `0x08008BC0` looks the player up each step with `0x08000E4C(x, y)` and keeps the box
at `[0x03002274]`, read by `0x080088FC`. A camera lock from a script (`0x0802F6C4`) just swaps the list, at
`[0x03004434]`, for one at `0x03002648` with a zero-size box. So the ROM says what the GBA could ever show in each place,
and where its designers stopped the camera before running out of art:

- Sideways, the canvas shows no more than the zone if that is wider than the canvas (`canvas_left_for`). Mission 4's
  fortress is 2016 wide, but only its top floors go past 1680: without this, the view showed 40 pixels of nothing at
  the end of each corridor. This also moves walls, which are 16 pixels from the canvas, but they were already there on
  the GBA at those places. If the zone is narrower, as in every camera lock, the canvas is centered as before.
- The canvas's offset from the camera eases by `kLeftStep` per step in `frame()`, for when a zone changes. `logic_canvas`
  uses where it is going, with no easing, so the game's behavior depends only on the game's own state.
- Up and down, the same applies if the zone is at least 224 tall. If not, the art decides, as described below: most
  zones are shorter than the canvas, and the rows past them in Mission 1 hold art worth seeing.

Narrow rooms, 256 and 288 wide, are common in Mission 5. They draw at 320x224, centered, and reflect past their sides:
walls and floors go on with no seam. Their logic follows the canvas too: objects, shots, hits and the player's walls, which
are 16 pixels from the canvas as everywhere else (`move_inside_view`). The game's map reflects as well, in `map_read`, as
a hook on `0x08000EC4`, so that the player and anything placed out there have ground. In level 40, the final battle
(`kFinalBattleRegions`), it also skips the room's outermost columns: they are walls its whole height (flags `0x80CB` at x 0
and `0x80CA` at x 248), which the GBA's screen never got to. Measured there: the player walks from x -16 to x 272, and walks
off the ends of the platforms on both sides. No other room may skip them, see the stairs below. A layer can be narrower than its
room, as the back of the boss in Mission 5 part 14 is, so each one reflects at its own width. The boat scene stays at 240x160
(`kBoatSceneRegions`), as its open landscape shows the reflection, until `art/scenery` has something for one of its two layers (`stays_as_it_was`). Then it is a room like the others, and with the canvas up as far as it goes, 48 rows above the world, since its art has sky there and the world's bottom then falls on the canvas's: centered, its last rows repeated under the world, which showed. One room, Mission 5 part 8, has a zone that shows 8 pixels
more than its world says, so the view takes the larger of both.

Most of these rooms have walls of their own, in the map, that were already inside the GBA's reach, so these are the limits now.
The 288-wide rooms of Mission 5 have `0x80CA` and `0x00CA` at x 240 and 248, which stop the player at x 247 (measured in part 3), and
`0x81CB` at x 24, which the player walks through (high byte `0x81`: `0x0800A044` reads it as nothing if `0x030044F8` is set).

The final boss's lasers (read from the ROM) go by fixed places in its room, not by the screen. Those it scatters, every 16 steps of its blue
eye (`0x0806F80C` calls `0x0806FD10`, to state `0x0806FDF4`, then `0x0806FEA8`), bounce at x 16 and x 232, by negating their speed sideways. Those
it sweeps to both sides, if bit 2 of the boss's flags is set (`0x0806FAA8`, state `0x0806FB98`, then `0x0806FC4C`), go away past x -16 and x 256. They now do this at 8 pixels
inside the canvas and 16 past it. No hook can reach these tests, in the middle of a block, so `laser_bounce_test` and `laser_away_test` make
the position read as x 128 from the start of the block, and `laser_tested` puts it back at the start of the blocks they lead to. Measured
from a recorded state: x -28 to 283 for the first, where it was 13 to 234, and -48 to 303 for the second, where it was -16 to 255, this one by setting
that bit, as no recording was at hand with it on. No other side limit is built in the boss's code, from `0x0806E000` to `0x08070B00`. The
lasers still go away over y 240 and y 320, which the view does not show in the attacks with no platforms.

The way out of a room is an actor of type 0x70 (`0x0805AEAC`, read from the ROM), and it counts in a group, so `tools/rush.py` must
leave it alone. Its record has the level, the part, and a box from its position. When the player touches the box, `0x0805AF28`
takes the controls away (`0x080097E4` clears bit 0x10 of `0x0300228D`), `0x080032A4` walks the player to its x, and it
goes to that level (`0x08009734`) on touching a smaller box, or after 60 steps. A player lower than `0x08008C48(x)`, from
pairs at `[0x03002270]`, has fallen in a pit: state `0x08016BB9` waits for that bit and takes the life. So one who falls while
walking out waits forever. It happened on the stairs at the end of Mission 5 part 10, which go down to its way out at x 284, y 13,
when `map_x` read another column for the last one: seen, in a test, as the game standing still with the player gone. On the original
code, and now, the player walks down to x 285, y 9, and leaves.

Standing on something can read another map (read from the ROM): `0x0800A044` calls `0x08000EC4` if the actor's ground
(`0x03004590 + 0x20`) is `0x03004530` or `0x030044B0`, and otherwise `0x0800F908(ground, x, y)`, on a small map at `ground + 0x28`.
Those grounds are up to 8 bodies of 0x58 bytes at `0x030022B8`, added by `0x0800F58C(actor, dx, dy, shape)`, as the platforms of
the final battle do. Past the sides of that map, `0x0800F8B0` returns `0x58`, which seems to mean nothing there. These must
not reflect: an actor on one has its local position relative to it (seen: local x -10 on the body at x 88 read as x 78 in the world).

Floors also go on below the bottom of the world, if solid, as they do below art that ends earlier (`margin_tile`). This
removes a 24-row black band under every 176-tall level with no far layer. A layer the game moves on its own (`+0x822`
is not 0) whose map is wider than its world loops, as the sky of the air battle does, by adding to its position until
it jumps back by 256, so it counts as a far layer for drawing. The airship and the boss layers also have that offset,
but their maps are not wider than the world: those must not repeat. The picture must not follow a layer that loops: the
view took the 40-pixel swing of that sky for the camera, so `place_view` goes by the game's camera there (`picture_x`).

A layer can move with the camera sideways but slower up and down (`far_up_and_down`). Two do, of all parts: the back of the final battle
(ratio 0x100, 0x80, 256x240 in a world 320 tall) and the sky of the parachute room in Mission 5 part 23 (0x100, 0x2E, 352x496). The game's
position for it is for the original picture, so it slid on the canvas at each jump, by up to 7 rows in the final battle, and its rows could run
out: in that battle its map goes on with other pictures past row 240, after a blank row that showed as a black band at the bottom of the
view. `place_far_layers` now places it up and down as it does far layers, which depends only on the canvas, and leaves it alone sideways.
The back of the final battle does not move at all (`kFinalBattleBackRegions`), at the user's request. Measured on a jump, with the picture
of the back: 0 rows in all frames.

Vertical position of the canvas (`next_canvas_top`). The game's camera follows jumps: it rose 31 rows
in one, measured live. The canvas has 64 rows to spare, so it stays still and the original picture moves
inside it. It aims to keep the player's feet at canvas row 160, where they are when the game's camera has
settled, using the ground they last stood on, or lower in a fall; a jump changes nothing. It goes there on
its own: each step it tries to cover half the distance, its speed grows by at most 2 pixels per step and slows
down freely, so it starts and ends softly. It only moves with the picture when the picture would leave it.
This position is state kept by the mod, so it must not feed the game's logic: `logic_canvas` counts all 64
rows above and below the picture as on screen.

It only moves on frames that show a new step, detected by `0x0800092C` having seen `0x03002B00` change. The
`frame()` right after that hook is the one where the camera and the sprites change. Sprites on the canvas are
`world - canvas top`, and their world position changes only then, so a canvas moving every frame shakes them
by as much as it moved: 7 pixels each way in the fall into Mission 3. The hook on `0x080003F8` instead of this
one is a frame early, and shakes them just as much. The body's position changes one frame before it shows, so
do not measure this from body positions: use `tools/framechanges.py`.

A world is as tall as its tallest part, so the canvas also stays above the lowest art of the columns in
view (`column_art_bottom`). Mission 2's 1984x288 only reaches 288 in columns 42 to 67; the rest ends at 176
or 192, which left up to 48 empty rows. So the canvas can go above the top of the world, by up to 64 rows if
there is a far layer to show there. In part 1 of that mission, past x 976, the deep columns are still in view for a while, which left the platforms ahead hanging over 48
empty rows until they went out of view. That zone is the only one of the level whose box ends at row 176, so there `kForestRegions` takes that as the art's end, from when the player enters it.
The way back is free: the pit line is at row 280 up to x 1040, but the low ground stops at a wall at x 935. Print a level with `tools/levelmap.py <regions>`; the `[view]` lines of
the log give each layer's regions. The Mission 2 lists are `0x080982C0`, `0x080983E8`, `0x08098580`, `0x080984C0`.

Art at the edge of the map (`margin_tile`). Above the top of the world, and below the art of a column, the
last row of cells repeats if its art was cut by the edge. Above, it is enough that a pixel touches the
edge (`cell_edge_pixels`), since a shape drawn to end leaves that line empty: tree trunks go on. Below, the
whole line must be solid: ground goes on, while a net or logs do not, which matters while the canvas is
still moving towards its place. Below only applies if the art goes past the original picture, or it would
float under a gap the picture shows.

When the game writes its scroll registers: `0x0800092C`, called from `0x080003F8`, copies them from a shadow at
`0x03000210`, after the rest of its vertical blank work, so late. On the ledge at camera 440,8 in Mission 3, measured in a
jump, 58 of 65 writes came on lines 212 to 227 and 7 on lines 0 to 2, because a camera move brings in new rows of the
map. `frame()` runs when line 227 wraps to 0, and line 0 and all the rows around the picture are drawn 960 cycles later.
The picture is placed by `g_ws_native_view_top` and drawn with the live scroll, so a write after `frame()` moved all of it by what
the camera moved, for one frame (the user saw it; `tools/framechanges.py` shows it as a big change on an in-between frame).
So `scroll_part_written` runs on the blocks right after each write (`0x08000974`, `0x0800099A`, for each layer) and, if the line
is under 160, places the view again with the canvas where it is. `scroll_written`, on the return (`0x08000442`), moves the canvas
if the first line is not over, and otherwise leaves that for the next frame. `margin_tile` also reads the registers while
drawing (`g_io`), since the renderer takes the row inside each tile from them. Far layers' `shift_x/y` come from the last
placing.

Far layers (`place_far_layers`). The hardware scroll of a far layer comes from the game's camera. Added
to the picture's place in the canvas, it made the layer slide against the level: in a jump the level
moved 16 rows down and the far layer up to 8 rows up, in jerks. A far layer's place now depends only on
the canvas, drawn through `g_ws_bg_xy_provider` with `g_ws_bg_xy_provider_layers`. The game's formula,
at `0x08000B84`, is `camera * ratio / 256`, plus offsets the game can change (`+0x822` to `+0x828`). The
ratios are `(layer - screen) / (world - screen)`, so the layer's ends meet the world's: Mission 1's is
1088x176 in a 2416x240 world, for 99 and 51. A layer wider than the canvas uses that same formula with
320, or its art runs out and shows a seam at the ends of the level. A shorter one, as there in height,
uses the game's ratio as if the camera were centered in the canvas, and repeats. `tools/jumpshift.py`
measures this from screenshots: it must print 0 rows for both layers (also from
`logs/states/mission1_climb.state`, the start of the climb, which `walk.py` can make).

The game's camera (read from the ROM): `0x08008624(x, y, flags)` adds a point to follow, `0x080086B0` and
`0x0800879C` return how much to move in x and y to bring those points to the middle (`0x03002232`,
`0x03002234`), keeping them 44 pixels from the left, 196 from the right, 40 and 120 up from the bottom.
`0x08001A78` sets the layers with Y from the bottom, using the world's height in layer 0. `[actor+0x27]`
bit 7 is set while on the ground (live: all samples standing and walking, none in a jump).

What the game counts as on screen (read from the ROM, behavior checked live in Mission 1). World
coordinates for logic have **Y growing up**: `layer_y = world_height - 160 - camera_y`.

- `0x0800E7F4` applies an actor's velocity and keeps it inside a box from the camera, if `0x03004508` (x)
  and `0x030044E0` (y) are 0. The box is at `0x083CDB48`: 16, -16, 208, 168. These are the invisible
  walls. Only sideways limits changed. Inside a fight the player can now reach ground that the original
  never let them on: the walk in the tank's and the helicopter's fights showed nothing wrong.
- `0x0805B860(record)` decides if a map object appears: its spot must enter a box of 168x128 half-size
  around the middle of the screen, and not be inside one of 136x96. Objects used to be born 288 pixels
  right of the camera; the boxes now grow with the canvas, so they are born 328 right of it. Their
  position in the world is the same, they just exist earlier. Except those that count in a group, as a fight waits for
  them: they keep the original boxes. See how fights end, below.
- `0x08008D98(actor, box)` is the screen plus 32 pixels (160 callers): shots, debris, effects. Most
  remove the actor when it is outside.
- `0x08008CA8` is the screen plus 240 or 160 pixels, already wider than the canvas: left alone.
- `0x0805C1AC(actor)` is the screen plus 64 pixels, for actors not coming back. It also removes the
  actors that start boss fights: leaving it at the old size made the tank fight vanish, silently.
- `0x0802A75C` and `0x0802A708(actor, x, y)` are the player's shots.
- `0x0805D890(actor, &position, &size)` is the hit grid's box test. It is called by `0x0805E018(actor, attack)`,
  which tests attacks (158 callers), and `0x0805E654(actor)`, which registers a target. It rejected boxes
  outside x -32..287 and y 0..159 from the camera, so shots flew through what the canvas showed. It outputs
  `position = (column * 8) << 16 | row * 8` and `size = columns << 16 | rows`, as offsets into tables at
  `0x030049A0` and `0x03004B60` (swapped by `0x03004D9C`): 10 columns of 8-byte masks, then 5 rows at +0x50.
  Those sizes cannot change, so the replacement covers x -160..479 and y -96..223 with cells of 64 instead of
  32. The grid only chooses which boxes `0x0805DBE0` compares exactly, so this just compares a few more, and
  the speed bench did not change. `0x0805DB08` applies damage: `+0xA8` minus the damage, `+0xBC |= 0x80` when dead.
  A different grid, `0x0805EE40` and `0x0805EF10` with `0x03004DB0`, is read by enemy behavior, not by hits.
  How this was tested: type 0xB9 (state `0x0805AB25`) is a still breakable object that takes damage from any
  shot, and it can be held anywhere by writing its body, unlike a soldier, which goes into a falling state with
  no hurt box. Real ones over the old area, with the player moved under them, and one held below it with
  the tank firing down: only the new code hits. Held inside the old area, both do.
- State `0x0805C2E8` (object types 1 to 5 and 7) has its own limits, widened as immediates. State
  `0x0802F89C` has limits of 248 and 208 pixels, wide enough already.
- Not changed: `0x08007620`, an on-screen helper for some enemies, and about 200 reads of the camera
  with their own numbers, mostly enemy behavior. An enemy in the margin may wait for the old screen.

The level script (`[data+0xC]` of a script actor, Mission 1 at `0x083D3D18`): byte 0 opcode, byte 1
length. Opcode 8 is `0x0802EE08`, spawn: byte 3 flags, `+4` x and `+6` y as s16 in the world, `+8` type,
an index into the state table at `0x083D39C4`, then parameters copied to the new actor. A record that
locks the camera (type 0x6B, `0x0802F6C4`) starts a script when the camera is close, which spawns its
list with no box test. That is how the tank (type 0x4E, state `0x08057309`) appears, at world x 1020,
278 pixels right of the locked camera, with its body starting 39 pixels left of that. It shows at once in
the canvas. Moving it 40 pixels right breaks the fight: the ground drops at about x 1030, and the tank
gets stuck behind that step. So this stays until there is a better idea, such as easing the canvas
to the left during a lock.

How fights end (read from the ROM, and checked on the state of the place where the user got stuck). A lock's actor
(state `0x0802F7D8`) waits for `actor+0xBD`, which its script actor sets when the script ends, and then restores the zones.
The script (`0x0802EB10`, one record per opcode: 5 waits on an expression, 6 waits some frames, 8 spawns) usually waits on
a counter: opcode 5 with `83 00 99 A0` means `counter[3] == 0`. There are 12 counters at `0x030047D0`. `0x0802EE08` adds 1 to the
one in byte 2 of the record, whether it is a forced spawn or a map object, and keeps the group at `actor+0xC5`.
`0x0802E638(actor, group)` moves an actor to another group. So a map object in a group that appears before a lock counts for
that lock, and if it is past what the locked camera shows, nobody can kill it and the fight never ends. That is what
happened at camera 1604 in Mission 3 part 9, with a type 0x16 at x 1920: on the GBA it appears at camera + 288, after the
lock, but with the box of the canvas it appeared at camera + 328, before it. So `object_appears` leaves grouped records to the
original code, and `actor_far_away` removes grouped actors at the original limits, unless the canvas shows that place.
On entering a room, its first pass, a grouped record in the canvas and 8 pixels more appears at once, as that place is in reach and the actor stays, or it would come out of nowhere in plain view, as a mortar soldier did in Mission 1 part 5. That is 49 records in 42 of the 102 parts, the rest as on the GBA.
`tools/rush.py` looks for this kind of problem. Its way of finishing an enemy, which is not a real death, is out of
its group and into state `0x0802EC30`: setting `+0xA8` and `+0xBC` as `0x0805DB08` does is ignored by most enemies.

Such forced spawns are why some enemies pop in inside the canvas: placed for a screen of 240x160, just past
its edge. Their list from replaying a whole session, by type and state, in Missions 1 to 3 (x and y from the
camera, where they are not obvious):

- From above, fixed: `place_object` raises them up to `kExtraRows`, by hooking `0x08009F20(body, parent, x, y)` where the
  spawner calls it (return address `0x0802EEFD`, r5 the new actor), when placed 150 or more over the camera and in view. A
  pure function of game state, by type, as measured over tours of Missions 1 to 5: 0x0C, 0x11, 0x5C and 0xBF fall
  (about 40 pixels in 30 frames), 0x28 are parachutists (27 in 30), and 0x72 (`0x08062C01`) are the warriors with feathers
  of Mission 3. Not 0x2C, 0x62 and 0x66, placed just as high but fixed. Rarer ones (0x0F, 0x10, 0x16, 0x1B, 0x1C, 0x29, 0x40, 0x45)
  were not measured. They stop short of anything in the game's map, or they would land on an upper floor out of
  reach: `0x08000EC4(?, x, y)` reads it, at 8-pixel tiles, from a table at chunk `+0x10` of the first layer. `map_flags_at` is
  the same read, and it matches: flags under the feet in 189 of 189 samples of the player on the ground, and in 16 of 1,015
  in the air.
- From the sides: `move_walker_out` starts forced spawns (`actor+0x51`) of the types in `walker_half_width` past the side
  of the canvas, when the script placed them past the side of the GBA's screen but in view. It only goes as far as the
  ground goes on within `kStepHeight` per map tile (`walkable_until`), by the game's map, and stays below the height they are placed
  at: in Mission 5 part 11 a ramp rises to the right, and soldiers moved up it were under it, fell out of the world and
  counted as dead. A tank only moves if it gets all the way out: Mission 1's is placed on a ledge (ground 78, 86, 78, then 38, per
  tile), and moved along it, it never came in. Each enemy's own rules can wait for the original screen, so `bring_back_walkers`
  puts one that has not come into view in `kWalkerPatience` frames back where the script placed it. That table is the one
  piece of game logic here that depends on state not in the game's memory. Last pass over 51 parts with `tools/rush.py` and a log of
  each forced spawn: 72 placed like this, 60 moved, 53 of those in view within 60 frames, and the rest tanks (0x43, 0x4E), at most
  123 frames, so `bring_back_walkers` did not act once. Left as they are: 0xD2
  (`0x08035445`), 0x5C (`0x0804F1F9`), 0x4D (`0x080355B5`) and others not measured. Not forced, on first pass: 0x62 and 0x83.
- The two rooms the user reported, both in Mission 5. Part 6: the first tank (type 0x44 at x 152) is a map object already
  there when the room starts, as on the GBA, and when it dies the script sends the second (0x43 at x 8, which is what looked
  like coming from nowhere) and a soldier from above (0x11). Part 9: the script waits for group 8, the shelf (0x8A at x 224), then
  sends 0x2D, 0x2D and 0x0C at x 269 to 274, through the door behind it.
- A warrior (0x71) retreats after attacking and waits in `0x08063069` until the player is within 47 pixels. In Mission 3 part 4
  that is at x -32, the edge of the canvas, so `tools/rush.py` counts all of a narrow room's canvas as reachable, or
  it reports that fight as a lock that never ends.

The game's background engine (read from the ROM; checked: recomputing the visible cells from the
level data matched the game's shadow maps, 704 of 704 entries in both layers):

- Layers at `0x03002BB0`, 0x82C bytes each, up to 3: `+8/+0xA` position after parallax, `+4/+6` the
  previous one, `+0xC` id (hardware BG minus one, or -1), `+0x10` region list, `+0x14` map base,
  `+0x16` char base, `+0x1A` the 0x800-byte shadow map, `+0x81A/+0x81C` world size,
  `+0x81E/+0x820` parallax ratio (0x100 moves with the camera), `+0x822..+0x828` offsets.
- A region is 12 bytes: `x0,y0,x1,y1` (s16, in 16x16 cells), then a chunk pointer; a null chunk ends
  the list. A chunk has `+4` width in cells, `+8` a table of four u16 tile entries per cell, `+0xC`
  the cells: u16, palette in the top 4 bits and cell number in the low 12.
- `0x08000CF8` draws cells into the shadow, `0x080018D0` is `set_camera(x, y)` (stores it at
  `0x03000858`, computes each layer's position, streams new rows and columns, queues the upload),
  and `0x08001A78` is the same with Y measured from the bottom, called from `0x08008C00`.
- World sizes seen: title and menus 240x160, boat intro 256x176, Mission 1 2416x240 (BG1 cells
  x 0..150, y 6..14; BG2 cells x 0..67, y 0..10, parallax ratio 99/51).
- Animated areas: up to 16 of 0x20 bytes at `0x03000860`, their count at `0x03000A60`. `+0` layer index,
  `+2/+4/+6/+8` x0, y0, x1, y1 in cells, `+0xC` script position, `+0x10` pointer to the current frame's source x and
  y as big-endian u16, `+0x18` script start. `0x080013DC` adds one (callers `0x0800188E`, `0x0806216A`), `0x08001428`
  steps them, and `0x080014A8` copies only cells the original picture can show, through `0x08001258`. A frame
  names other cells in the same chunk: the source is `(y - region.y0 + dy) * width + (x - region.x0 + dx)`, with
  `dx = source_x - x0`, `dy = source_y - y0`. Later areas win. The script moves on with the logic, a frame before the map
  on screen shows it, so `scroll_written` keeps a copy of each frame's pointer. `level_tile` applies this, since it reads the
  level data and not the game's shadow map. Mission 3's waterfall has 5: water at cells x 0..127, y 10..13, and
  falls of 4 by 7 cells at x 4, 12, 36 and 120.

Mission 1 video setup, read live: mode 0, DISPCNT 0x1740 (BG0, BG1, BG2, OBJ, 1D sprites). BG0 is
the HUD (map base 28, priority 0); BG1 the level (map base 30, priority 1); BG2 the far background
(map base 31, priority 2). All three are 256x256.

`tools/ana.py` disassembles the ROM and finds literal uses and callers. `logs/states/` holds saved
states to skip the route; load them with the TCP command `savestate_load`.

Two players, a test: `src/mods/two_players.cpp`, `two_players` in `settings.ini`, off as it comes, and `patches/0009-second-player-input.patch`. Tools that drive it go by the word at `0x0203E014`, buttons held for the second one, as `--tcp` has no second control. What it keeps is from `0x0203E000`, in memory that a state brings: its actor, whether it is wanted, its keys and actions, its lives, what it carries, its vehicle's record at `+0x40`, and from `+0x80` who is out (below).

- The game was written for more than one (read from the ROM). A controller actor at `0x020002B0`, state `0x0801209D`, started by `0x08012058`, has its index in `data+0`, 0, and "its" player in `data+4`. Its state `0x080120B5` starts the player's actor with state `0x08013799` and passes it its soldier, `data+0`, from `0x0200CD68`, and that index, `data+1`, which goes to `0x080031F8` for its buttons. `0x08009944` asks `0x08012694` for players 0 and 1. But `0x08012694` and the like, which take an index, ignore it and load `0x020048A0`, in 79 places, and only one is made.
- So "the player" changes as things run. `0x080043B0` is the loop over the actors, with the current one at `0x02000630`, and a `before` on `0x080043BA` decides who runs. `g_rom_read32_override` then makes the literals `0x020048A0` and `0x030019B0` say the second one's while its actor runs. Generated code reads literals through the bus, so that is enough, and all the game's code for a player works on it. `0x03004730`, its vehicle's record, goes the same way, in 30 places. A vehicle and its children say who rides it. Otherwise, for an actor of the pool whose state is in `0x08012000` to `0x0801BC00`, the player's own, they say the first one. In `0x0801BC00` to `0x08024000`, vehicles, one that nobody rides says whoever is on foot. Otherwise whichever is nearer, so enemies look at it, or the one alive. Fixed actors, as the level manager, see the first one.
- It joins as a copy: `new_second` takes an actor from the free list at `0x02004890`, as `0x080041E0` does, a child of the first one and right after it in the list, so it goes with it at a change of part and runs after the vehicles (see below), and copies the first one, moving what points inside the actor or its data. Not the word at `+0xC8`: `+0xCA` is how many bytes of data `0x080040C0` clears on leaving, and the first one's are 0xF0 against the pool's 0x80. Copied, that actor of the pool went on clearing over the next one's data, and a null at `data+0x10`, called by `0x08015358` each step, took the game to address 0, the BIOS, which looks like the game restarting by itself. Then in that context `0x080125B8` gives it its life and weapon. `join`, with the game going, gives it `0x08012B84`, `0x08012B60`, `0x080136DC` and `0x08012B2C`, as `arcade.cpp`'s `stand_up`, its gun, and `0x080142B0` stands it up, ahead of where the first one looks (`beside_first`), as behind it may be the way out it has just come in by. At a part's start it comes in as below. A reference of its own on the palette, by `0x08003DBC`. `0x08013778` is what sets a soldier's frames, from `0x083CE0E4`: changing `data+0` and that is all that makes it Tyra.
- Coming in at a part's start (read from the ROM, measured). `0x08012640` puts a soldier in state `0x08013799`, which removes its children, the second one among them, and `0x080137C9` waits for `0x080098F0` and calls `0x080137EC(actor)`. That has `0x08009B48` place it at the way in, whose list is `+0x14` of the level's entry, with `0x030022A6` its index in `[0x030022A8]` (`0x08009AFC`): 16 bytes each, x, y, a kind and how far back to walk from. Then by kind: 1 and 2, nearly all of them, go back by `+0xC` and walk to `data+0x56` by the script `0x08013B19` at `0x030019B8`, with no controls until then; 0 and 5 are in place; 13 comes from above on a parachute, `0x08013D78`, with camera flags 0 up and down until it opens, near the bottom of the picture (`0x08016F05`); 12 the same with another depth; 15 and 16 are scenes (`0x08013CCC`, with a director at `0x030022AC`); and `0x08013BF4` brings what it rode, from `0x03004490`. `second_way_in`, a `before` on `0x080137EC` for the first one, makes the second one and runs that same function in its context first, then puts the script back as it was, for the first one's to set. `way_placed`, on `0x08009C26`, where r5 and r3 have the place, moves it, as `choose_way_place` says: 24 ahead in the walk if there is the same floor, or 16 or 8, or else in the first one's place, or 48 rows under with a plane. Never behind, as a way out may lie just behind a way in: in Mission 4 part 4 its box ends at x 50, and the first one walks to x 50 and stops at x 52. While the script runs a way out does nothing (`0x0805AEC2`), and as soon as it ends, anyone in its box leaves. The way in reads how far back to start through the bus, so `literal_read` can give it less: the first one may start on the far side of a wall, as at the doors of the Dungeon, which are only walls from one side (`0x81CB`), or down a slope, and the second one's start, 24 further in, could be inside the wall, where there is no floor to stop it, as `0x080100B8` settles it right there. There is one script for both: `buttons_update` runs it for the second one, and on arriving it would clear it for both, so it goes back unless the first one is out or dead, and the first one's arrival ends it. The second one is not asked again (`kKeptWalkEnded`): it would walk it back to the exact place, and into that box. `0x080137EC` clears the tile for `0x08013778`, so `way_in_has_frames`, at `0x0801380E`, puts the second one's back. The actor loop goes on to the second one right after the first one, in the same step, when a vehicle just made has not run to say it is ridden (`0x0801BC88` would get it off), so its state waits one step in `kKeptStateAfterWayIn`. In a scene part it waits, and `come_in_if_it_can` brings it beside the first one when that one stands, with no blink by `kKeptNoBlink`. Every way in was tried by Go to with no window, in pictures, but the scenes: a list of them from the ROM, `+0x14` of each level's entry, and a part changed by writing `0x0300228A` and `0x0300228F`, is an easy test to repeat, and the only one that found the problems above. Some that the game has for coming back into a part (Mission 1 part 1 way 1, Mission 3 part 1 ways 1 and 2, the Dungeon's part 34 way 1) stop at a wall before their place by Go to, and the script never ends, with one player too.
- The plane of Mission 5 (read from the ROM, measured from the player's recordings). The parts go round: 25, the bridge; 22, the air battle; 23, the parachute, if the plane is lost; 24, and 25 again. Only three levels have a step of their own, `+0x20` of their entry, called with 1 to start and 2 each step, with their state byte at `0x03000A78`, and only for the first one. Level 51, part 25, `0x08001AA8`: when `0x0801C630(0)` says it rides, the script `0x08001AA5` holds right, `0x030045CC` takes the side walls away, and past x 0x13F `0x08009734(0x30, 0)`. Level 48, part 22, `0x08001B20`: when it no longer rides, `0x080097E4`, `0x030045C8` takes away the walls up and down, and with the camera over it, `0x08009734(0x31, 0)`. Falling in a pit there only waits (`0x08016BB9`), as the controls are off, with no life lost. Level 81, a room of the Dungeon, the same by the camera, not touched.
  `asks_if_rides` replaces `0x0801C630` for those two calls. On the bridge it says yes when everyone in the game rides, so whoever got on first hovers, and in the battle while anyone does. `air_battle_step` makes who still rides press L, which is the plane's way out, `0x0801F6A4` from `0x0801F375` and `0x0801F471`: for the first one in `0x03004448` and `0x0300444C`, before `0x0800315C`, and for the second one in its keys. Only if both have flown. `leaves_by_where_it_is`, on `0x08001AF8` and `0x08001C38`, copies the second one's place to the first one's body if that one is out, as those read it. The level's script at `0x083DB784` makes the plane (type 6, state `0x0801F031`, at 180,99, group 8), and if that group is empty makes it again. `planes_step` does the same with no group, at x 100, when `kKeptPlane` is gone. The lock at x 248 (type 0x6B) makes a way out to the air battle, which nobody can walk to as the bridge ends at x 232, but a plane can fly to. `way_out_step` replaces `0x0805AEAC` by nothing on the bridge with two.
  On foot in the air battle a soldier never ends its walk in, or lands, and it stands still for good, in the game too. Only the test menu's Go to and `MSA_WARP` take anyone there with no plane, so `cheats.cpp` gives one, by `0x0800969C(0, 2)` before the way in.
  What it rides goes to the next part by `0x08009628` into `0x03004490`, which is the only place for it: `literal_read` makes it `kKeptCarries` for the second one, and `buttons_update` calls that each step while the level plays. `both_have_planes` gives the other one's record in the battle to who has none. A carried vehicle starts in `0x0801CEF1`, `0x0801EF95` or `0x080208E1`, with its soldier's index in `data+0` from `0x0801C628`, which `sees_second` goes by until it seats it. A free one looks at whoever is on foot, or the one riding would be the nearer one and keep the other one from getting on.
  Tiles: the plane has 0x120, its gun 0x15A, its jets 0x17A (written each time they draw), and a parachute 0x120. In the parts of the plane, the frames of the normal explosion at 0x190 to 0x1EF (see below) are not drawn but for those `sprite_art.cpp` replaces, and those with palettes `03D` and `03E`, so `actor_draws`, a `before` on `0x08011638`, where `+0x44` counts, adds 0x70 for `kKeptPlane` and its children, and for the second one's parachute. `vehicle_is_for`, on `0x0801C628`, says which one that is in the battle. The picture of who rides is a child of the vehicle, in states from `0x080203B9` for the plane, and always writes tile 0, as do `0x0801ECC8` and `0x0801EE58` for the tank and `0x08023EB4`, `0x08023F74` and `0x08023FFC` for the third kind, so the same hook gives it the second one's. A tank has 0x140 and 0xC8, with no others for a second one.
  Who dies on a parachute with no floor in view comes back at the other one's place, and `stand_up` ends in `0x08013D78` in place of standing (`g_by_parachute`). Otherwise it would fall to the bottom. It has its y flag off until it opens, as a way in has, and takes about 90 rows to slow down.
- Tiles: `+0x44` of an actor is where its frames load. The first player's is 0, and they take less than 0x30. Enemies take blocks from 0x27E on, by a mask at `0x03004880`. The second one has 0x210, over frames of the grenade's explosion that `sprite_art.cpp` draws in their place. With that feature off, or its sheets missing, those show broken with two players. What is at each tile, from a look through recorded states (`read_oam`) and read from the ROM: 0 to 0x2F the first one; 0x40 to 0x74 common to all (`0x0801755C(0x40)`); 0x75 to 0x9F free in levels; 0xA0 up the bullets below; 0x120 to 0x18F a vehicle; 0x190 to 0x1EF the normal explosion, 0x1F0 to 0x25F the grenade's, 0x260 to 0x26B a last one (`0x08017A0C(0x190)`); 0x26C up `0x0802C1E8`; enemies from 0x27E.
- Bullets (read from the ROM, measured). There is one slot for what the player fires, at `0x030025A8`: `+0` the flash's actor, `+4` its size, `+6` the id loaded, `+8` a loader, -1 for none, `+0xC` its tile. With the view on, all of the second one's are in tiles past the GBA's, and all the talk below of what fits is for the view off (`msa::past_the_hardware`). `0x08012B2C(actor)` asks for the weapon's, on foot, by `0x080175F8(0xA0, weapon)`, and `0x080177D4(0xA0, kind)` for a vehicle's, id `kind + 0x13`, from `0x0801CE78`, `0x0801D120`, `0x0801FD9E` and `0x08024742`. `0x080172F0`, from `0x08009602`, runs the loader once a step. A bullet (`0x08018665`, then `0x080186A4`, 22 places) whose `data+0xE` is not the id loaded turns into a spark and dies, and a missile (`0x080206D5`) by its `data+0x28`, so whoever asked last left the other one with a gun that fires nothing. So the second one has a slot of its own, `kKeptBank`, with its records (`0x03004680`, `0x030046E0`, `0x03004700`, `0x03004720`, 12 bytes each) at `kKeptBankRecords`, and `literal_read` gives those addresses while `g_bank_second`. That goes with the second one's actor, what it made (`kKeptOwners`, kept for each actor at `0x080041E0`, by the free list's head) and the code of soldiers and vehicles in its step. The iron lizards on the ground have 3 places, the turn at `0x030025D0` and who has each at `0x030025D8`, and one ends when its place is another one's: `literal_read` gives the second one's lizards places of their own at `kKeptLizardTurn`, and `actor_draws` their tiles at `msa::kSecondLizardTile`, only with the view on. What the second one fired, with a state in the player's code or the plane's missile's, also runs with the literals as the second one's (`sees_second`): a shot's end takes one off "the player's" shots in the air, `data+0x5B` by `0x08013140`, which `0x0801341E` keeps under the weapon's most, `data+0x5C`. A vehicle that someone rides, and its gun, go by their rider whatever made them (`rider_of`), and their byte there says so: what is made while nothing in particular runs, as the test rooms' vehicles, may be marked as the second one's. Its tiles start at 0x75 (`kBankSmallTile`), or 0x190 for a rocket or a laser (`kBankBigTile`), 0x5B and 0x80 tiles, as what is free holds only 0x2B. The plane's take 0x82 from 0xA0, which nowhere else holds, so both planes share the first one's slot (`kKeptBankShared`). That ends at 0x122, over the first tiles of a plane at 0x120: loading it broke the tail of a free plane, which only loads its frames when they change, so `actor_draws` makes a free one load them again on the step of a load (`g_bullets_just_loaded`). A state from before that has the plane's bullets in the first one's slot and nothing shared, so to test the second one's plane, board it with this code.
- `msa::floor_top(x, y, &top)` rises from a place up to 16 rows to where the map says nothing. A floor only stops what comes from above, so feet below its top go through. `place_for`, `beside_first`, `join` and `come_in_if_it_can` go by it: the other one's height on a slope is under the floor a few pixels to the side.
- Buttons: `0x0800315C` makes the first one's actions from the buttons, each step, by the masks at `0x083CD040`, into `0x030019B0`: `+0` new, `+2` held, `+4` a mask for the next time, which `0x080031EC` clears. A `before` on it does the same for the second one, at `0x0203E00C`, from `g_host_keyinput2`, releasing opposite directions as patch 0001 does.
- The camera (read from the ROM). `0x08008624(x, y, flags)` keeps a box of the points it follows, as offsets from the camera: x at `0x0300222A` and `0x0300222E`, y at `0x0300222C` and `0x03002230`, with the high byte of flags for x and the low one for y. `0x0800FA88`, in the player's moves (`0x0800F9E0`), adds a soldier on the axes where its `data+8` and `data+9` are not 0, and `0x0800FA6A` what it rides, always. `0x08012640` clears them, the game's ways in write 0xFF, and `0x08016E32`, on dying out of the view, 0. Nothing gives that back but a way in, so `stand_up` does, or the camera stood still after a pit, with one player too. The second one's come from its way in as the first one's, and `join` sets them when it comes in another way. With nobody adding a point the camera stands still. `0x080086B0` goes to the middle sideways, with a dead zone. `0x0800879C` does up and down, but wants the lowest point over 40 from the bottom of the picture and the highest under 120, so with them over 80 apart it does not move at all. So `camera_up_and_down`, before it, makes them one point at their middle while both count. `camera_point`, before `0x08008624`, takes flags away from who is left out and what it rides, and from either one lying dead with the other one playing.
- What the view has with two (`msa::followed_soldiers`, one or both). `next_canvas_top` goes by the ground of the lower one, as for one, and higher if the feet of the other one would be under 48 rows from the top (`kUpperFeetRow`), by `msa::soldier_ground`, the ground each one last stood on, or lower in a fall, so that a jump does not count. That fits two up to 160 rows apart, `msa::kRowsInOneView`, with the game's camera at their middle: measured at 144 in the climb of Mission 1, floors at x 72 being y 48, 192, 240, 304, 400, 448 and on.
- Zones. `0x08008BC0`, in the level manager's step, looks up the zone by the literal player's body with `0x08000E4C`, unless `0x080126FC` says that one has bit 0x10 of `data+0x4B`, not in play, which only that and `0x08012694` read. With the first one out or left out the literal says the second one for that part of it (`zones_looked`, and `zones_seen` on `0x08008BEC`). `join` clears the bit, as its copy of the first one, just come in, had it and the lookup was skipped. With both in the view `zones_seen` also looks up both with `zone_at`, which is `0x08000E4C` as a read, and if they differ writes the box around both at `0x0203E0C4` and points `0x03002274` to it, so the camera can go where either zone lets it, and `seen_in_zone` in `view.cpp` goes by that too.
- Who is left out, `apart_step`, each step in `buttons_update`, with both playing (neither out, dead or dropping). Its words are from `0x0203E0A4`: who (0, 1 or 2), steps with no getting closer, the closest it has been, then the ground of each, the step that changed and which are known, and at `0x0203E0CC` whether it is on its way down just now. Over 160 rows or 288 columns, it is the lower one, the player's choice after playing it: who climbs keeps the camera, and who falls does not take it, also on landing. Sideways the walls keep that from happening. To be together again takes 16 less of both. The one left out has no walls (`msa::left_out_moves`, in `move_inside_view`). `sees_second` and `player_by_index` say it is not there, for enemies, prisoners and ways out, but the first one still takes items, by the return address `0x08059538`, as the second one does by its own box.
- Coming down. With its Start, or `two_players.come_down` seconds (default 8, 0 is never) with no getting closer: `comes_down`. Not while it rides or falls. When a way out's walk starts (`0x030019B8`) too, as a first one left walking somewhere could fall in a pit, and then the game waits for it forever. Ways out are all in rooms 176 tall (scanned in the scripts), so this was only tried by holding the other one up in a test. The first one's Start is in `pause_step` (`msa::first_asks_to_come_down`), the second one's in `apart_step`, with `g_host_two_players` at 1 while it is left out so that it does not pause. The first one goes as in `first_comes_back`, with no touching lives or the gun (`msa::first_comes_down`), and the second one by `second_drops`, with `g_keeps_what_it_has` so that `stand_up` leaves its bombs: a weapon is only taken by the death state. `place_for` goes by its own last floor if the view has it and it is within 160 rows of the other one, or beside the other one, also after a death.
- It leaves by `before` on `0x080040C0`, which every actor goes through on leaving. When its `data+0xB` says its death is over, `0x080042BC` takes it away, with a life less under the arcade's rules, or none left and it waits for its Start, and it joins again. One out of the view, as in a pit, only gets that mark at `0x08016E84` (`dying_out_of_view`): the game's code there takes the actor away, and it would come back with no life lost. It does not join in a part with level flags 0x48, as `0x080138A8` has them, though no part was met with them.
- Who runs out of lives, under the arcade's rules (read from the ROM, measured). The game has its own way of a player not being in the game, from before it starts (`0x08012640`): state `0x08013A11`, only a return, and bit 0x10 of `data+0x4B`, with which `0x08012694` says it can leave. So `hide_first` leaves the first one so, with the dead bit on, at the moment `death_over` would end the mission, if `msa::second_plays()`. It does not draw, move or count for hits. Its actor stays and its `data+0xB` stays 0, which is all that ends a mission. `player_by_index` says it is not there, for enemies, prisoners and `0x08059524`, and `first_box_kept`, on `0x080095F2`, also takes away its box for items while it drops from the sky, when its `+0xAC` is 0. `0x0300449C` is not touched: `0x0800903C` remakes it from the actor, and the mission's end asks for it. A change of part starts it again (`0x08012640`, `0x08013799`, `0x080137C9`, `0x080137EC`), and `first_out_step` lets it make the game's way in, not drawn and safe, until it stands, or for 120 steps, and hides it again, so that the second one comes in beside it.
- The signs: `build_sign`, in `g_sign`, 88 by 16, at `hud.left` from each side and `hud.down`, through `g_ws_obj_paint_row`. `CONTINUE? n` for its 300 steps, then `PRESS START`, blinking, as for who has not joined, or `GAME OVER`, in the tall letters (`msa::tall_letter`, which reads the sheet with the interface off too). The first one's HUD is the game's, left in its memory, and `map_layer` leaves out 144 by 24 of it. None over the mission's end, or under the whole screen's continue. Its Start is `pause_step`'s: `0x03004448` with Start, if the second one is not holding its own, which `g_host_two_players` at 2 adds to the first one's and pauses. It is not the first one's while the game is paused, as it closes that. The second one's is in `buttons_update`, and in `frame` under the whole screen's continue, when the logic does not run. `msa::take_continue` for both.
- The gun, `msa::drop_gun`: an item of kind 1 (the table at `0x083E0B1C`, `0x080590ED`, weapon 5), as a prisoner leaves one at `0x08050E94`: `0x080041E0(0x020001D0, 0x0805878D, 0x10)`, and in its data `+0` kind, `+2` steps to live (0 is 600), `+8` how it moves (0: falling), `+0xC` 0xFFFF for no group. The body by hand, as `0x08006DA8`, with the parent `0x03004460`, and `0x08009F4C`. 0x020004E0 back means no room. It lies in `0x0805A501`, and `0x080594AC` counts its steps, then bit 8 of `+0xBC` for 36 more, blinking, and removes it. Far out of view `0x0805938C` removes it, by `0x08008D80`, whose limit was not read (it was seen still lying about 50 pixels off the canvas, by the sums of the camera). It is the player's choice that whoever touches it takes it. So there is one per death, and a word for each soldier keeps what became of it, kept up each step by `msa::gun_step`: its actor, `kGunTaken` if seen in `0x0805A59D`, where the game keeps a taken item for 3 steps (`0x0805A580`), or 0 if it went by itself or with the view. Who comes back by Start during its countdown lands on it if it lies in view. If it was taken, there is no other. If it is 0, a new one lands with it, in another word (`kKeptLanding`, `kKeptFirstLanding`), and `item_looked` keeps only that one for who comes back, as it lands beside the other one, who would take it first with that one still in the air and its box off. Where it falls: `place_of_death`, where the soldier lies if on a floor in view, or `place_for`: its last floor in view, the other one's beside it, ahead of where that one looks, or the floor nearest the middle of the screen. `in_view` goes by the canvas, and for where someone comes back, 16 pixels in from its sides, as its walls are.
- Coming back: `first_comes_back` puts the first one back in `0x08016D55` with its timer at 1 and `g_revive_now`, so `revive` runs in the state's own step as for a life. `second_drops` is the same for the second one, and `dying_on_ground` and `drawing` go by which one is entering. `stand_up` takes the soldier, and in its own step the literals are that one's. By Start the blink is 45 steps, and 90 for a life.
- Items (read from the ROM, measured). All of them step through `0x08059400`, from 8 places, and `0x080593A4(item, flags)` there says if the player touches them, with the box at `0x03004870`, which `0x08059524` keeps of the first one each step. That is `0x080128A8(index, &actor, &box)`, the box of what it rides or `[actor+0xAC]+0xC`, plus the body. `0x0805905C`, which nothing calls, says 1 or 2 with a second box at `0x03004878`, never written, so that place is for this: `keep_box` writes it, with 0x8000 for none. `item_looked`, on the block after the call, `0x08059474`, looks again with that literal changed. Then `0x080592CC(index, kind)` gives it, from a table at `0x083E0B1C`, 16 bytes each: `+4` a function, `+0xC` life for food, by `0x08013004`. Those take an index and ignore it (it even comes as 4), and go by the literal, so whoever touched it is made "the player" for the rest of that actor's step.
- Prisoners and some enemies ask `0x08006FB4(index, &actor)` for both, in 29 places, and `0x08006FEC(actor, &index)` if an actor is a player, in 13. Both only answered for one, and are replaced. A prisoner, type 0xBF: tied `0x0804F641`, shot `0x0804F66D`, then walking until `0x0805054C` calls `0x08050C9C(self, box, &who, &x)`, then `0x0804FBF5` on to `0x08050605`, dropping a type 0x62 at `0x0804FDF1`.
- Vehicles. The record, at `0x03004730`: `+0` the low half of the actor ridden, `+2`, `+4` the seat, `+8`, `+0xC` its body's actor and box, `+0x1C` a stamp of the step, `+0x28` a flag. `0x0801BF70` gets on through `0x0801BE54`, which calls `0x0801278C`: the rider has to be in the air and coming down, with `0x08009964()` true. `0x0801BC88(index)`, at `0x08015374` in the player's common `0x08015358`, wants `+0x1C` to be `0x03002B00`, or it gets off, so the rider has to run after its vehicle in the same step: that is why it is a child of the first one, which runs last. The picture of a soldier getting in is a child of the vehicle: `0x0801D0A4` makes it with state `0x0801EE4D`, and `0x08020CC0` has another kind with `0x08023FF1`. Both write 0 in their `+0x44`, as the rider's frames were always at tile 0, so they went over the first one's, which only reloads when its frame changes, and looked half drawn until it moved. `actor_draws` gives it the second one's (see the plane). A vehicle's gun is a child of it too (`0x0801B6AC`, then `0x0801B855`, which reads `0x0801C504` and `0x080031F8`), with its code among the player's, so `sees_second` goes by who rides the parent first of all. `tank_blows` in `arcade.cpp` looks at both riders, and the second one gets the first one's end when thrown out (`0x08015281`): life 0, state `0x08016C05`.
- Ways out and the mission's end. A way out's actor sees the nearer one, and `0x080032A4(index, x)` sets the script at `0x030019B8`, `0x08003369`: that function gives the buttons of "the player", and `buttons_update` calls it in the second one's context too. `0x080097E4` and `0x08009404` call `0x08012D4C`, which makes "the player" safe and takes its controls, and `0x08012D84` gives them back, so `for_both` calls those for the second one too.
- What it carries. No state of the game keeps a weapon: it is in the data of the actor, `+0x5D` weapon, `+0x5E` bomb type, `+0x5F` bombs, `+0x62` ammo, and the first one's actor and data are fixed and not cleared between parts. Only `0x080125B8` starts them anew, at a new mission. The second one's are in the pool, cleared before it leaves through a way out, so they are copied each step while the level plays (`kManagerPlays`), and `join` puts them back. A `before` on `0x080125B8`, for the first one, forgets them and gives its lives anew.
- Its HUD, cell by cell as `0x080297A8` writes the first one's from the maps at `0x080856CD` and `0x0808569D`, with the tiles from video memory, into 144 by 24 pixels through `g_ws_obj_paint_row`, in front of all. From the row of a map, 64 bytes each from `0x0200B3B0`: 0 to 2 the picture (9 tiles from `0x0808B870` or `0x0808BA70`, colors `0x08085A70` or `0x08085A90`), then in row 0 the corner, 5 to 9 `2UP=n`, or LIFE at 5 to 7, 11 to 13 ARMS, 14 to 17 the bomb's word (`0x0807EB9C[type]`, source `0x08085C70 + 0x5800 + code * 0x80`, `0x080295D0`). In row 1, 5 to 9 the bar, as `0x080295F4`, palette 14 in a vehicle and 12 on foot, tiles by `0x083CF930` and from the left; 11 to 13 ammo (`0x080296EC`), 15 and 16 bombs (`0x0802975C`). What it shows is asked each step in its context: `0x08012948` riding, `0x08012900` life, `0x080128D4` ammo, `0x080129A0` bombs. It starts 7 pixels from the right edge, as the first one's from the left, counting what is drawn: the panel's last column is empty.
- The bubble, `src/mods/bubble.cpp`, `bubble` in `settings.ini` and the options, which needs `view`. For anyone playing and out of the view for 8 frames, with the second one in, in play and not paused. Only a picture: nothing feeds the game. Its frames come from `0x08011638(actor, record)`, which goes through the animation and calls `0x080026DC` whether in view or not. `frame_drawn`, a `replace` of that which always declines, keeps those from `0x0801191F` and `0x080119E7` with r8 the soldier, what it rides, or a child of that. Their places go from the first one of each step, as a soldier's upper half is a second record, `data+0x1C`, drawn at `0x080157DE` with its body moved for the call (18 rows up when standing, and depth + 1). So the body does not say. Off the view `+4` of the record stays at 0, as `0x08002894` is not called, but the frames come straight from the ROM, drawn as `0x08001DD0` places them (`draw_frame`), by depth with the first ones in front. The ground is `msa::level_window` in `view.cpp`: for each layer, back to front by priority, `layer_entry`, the part of `margin_tile` that says what a layer has at a place, and `0x03001EA8` for the colors. A far layer goes as for a canvas around that place, with what the game adds to it, and art drawn by hand by `msa::painted_layer`. 53 pixels across, with the feet at row 42, the sign on top by `msa::soldier_sign`, on the edge of the view that it is past, under the HUD. Rebuilt at each step. Fades as in `scenery.cpp`.
- `P2` over the second one's head, `player 2 en la cabeza.png`, as `P1` and at the same places: `g_sign_until` in `arcade.cpp`.
- On the host: in play, the second pad is the second one's, or the only pad, and then the first player has only the keyboard. In menus all is as with one. `g_host_two_players` at 2 lets its Start pause, from when the one that made it join is let go.

`MegaManX4Recomp` is the reference for co-op. `ROADMAP.md` has the user's list of
improvements, ordered from easiest to hardest, with what is known of each.
