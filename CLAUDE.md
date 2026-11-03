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

Controls, chosen by the user, live in `keybinds.ini`. `[player1]` is the keyboard: WASD, K=A (jump), J=B (fire),
L=R (grenade), U=L, Enter=Start, Right Shift=Select, which opens the test menu in a level. `[gamepad]` is the controller, from
`patches/0003-gamepad-keybinds.patch`, as the framework's table was fixed; the user's pad is an Xbox 360 one. The
game reads the file from next to the exe at start. `build.py` and the `play` scripts copy it to `build/`, so changing
it needs no recompile.

Pads (`patches/0005-late-input-and-all-pads.patch`). All the pads connected are open, and the one in use is the last one with a button
pressed or a stick past the threshold, so whichever the player picks up works, and if it goes the first of the rest takes over. It is one
at a time. `g_host_pad_name` has its name, which the test menu shows. A device SDL does not know as a controller is not opened, and the log gives its name and the GUID for a line in
`gamecontrollerdb.txt`, read from next to the exe at start in the format of the community's file. `build.py` and the `play` scripts copy that too, if it is in the root.
Measured with virtual pads with no window: use, change, unplug, none left, plug in again, and an arcade stick that does nothing without its line and works with it.

`settings.ini`, copied in the same way. `[features]` turns the features of `src/mods/` on and off with their names, `[window]` gives `fullscreen`
(0, 1 or 2) and `scale`, which `arguments_with_settings` turns into arguments ahead of the command line's, which win. What is missing stays on. `MSA_DISABLE`
turns features off on top of that, as `play.cmd` does for the original game, and `MSA_SETTINGS=path` reads another file, for tests. Lines it does not understand and
features it does not know go to the log.

The framework's assist tools are active in our build: right trigger or key 2 is 4x speed, Tab is turbo. `[gamepad]` can move `rewind` and `fast_forward`, and a control given
to a game button stops being one of them. Rewind, on the left trigger or key 1, does nothing: it needs `opts.rewind_history_seconds`, which is 0, and the log says "rewind history is not ready yet".

To test bindings with no window or real keys, a temporary feature can set `SDL_GetKeyboardState()` entries from its
`frame()` and read `gbarecomp::active_bus()->io().host_keyinput()`, running with `SDL_VIDEODRIVER=dummy
SDL_AUDIODRIVER=dummy` and `--window --frames N`. For a pad, it can attach one with
`SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, SDL_CONTROLLER_BUTTON_MAX, 0)`. The host only reads the
first controller it finds, so hide real ones with `SDL_XINPUT_ENABLED=0 SDL_DIRECTINPUT_ENABLED=0 SDL_JOYSTICK_HIDAPI=0
SDL_JOYSTICK_RAWINPUT=0 SDL_JOYSTICK_WGI=0`.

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
  the button state. Lead for two players, not confirmed: `data[1]` may be a controller index.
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
rocket launcher, flame shot, laser, iron lizard, an exploding rocket taken for the super grenade, enemy chaser, drop shot. These names come from what each looks like (`inferred`). Weapons 1, 7 to 11 and 16 to 18 have no item, and fire plain bullets or nothing.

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
3. Done: the HUD (BG0) anchored to the canvas corner in levels.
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
(`kBoatSceneRegions`): its open landscape shows the reflection. One room, Mission 5 part 8, has a zone that shows 8 pixels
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

Not started: two players. `MegaManX4Recomp` is the reference for co-op. `ROADMAP.md` has the user's list of
improvements, ordered from easiest to hardest, with what is known of each.
