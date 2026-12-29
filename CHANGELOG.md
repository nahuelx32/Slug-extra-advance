# Changelog

Every change to the port, newest first: what changes for whoever plays, why, and how it was checked.
"Measured" means with no window, through `tools/` or a recorded state. "Played" means by a person in a
real window. How things work is in `CLAUDE.md`. The git history starts with the state described by the
2026-11-02 entries below, so what came before its first commit is only told here.

## Known problems

- Tyra at the end of a mission, sitting: her cheek blinks between skin and the color of her clothes as she nods, from the player's mark of 2026-12-24. It is in her sheet, `aliados/tyra full.png`, and not in how it is drawn: the game shows each of those pictures as it is in the sheet, all their pixels the same (measured), and nothing breaks in the pictures between two steps. The player will correct the sheet later. What to look at is in `SPRITES.md`.
- Recordings and reports of bugs keep the first player's buttons alone: played again, one of two players has the second one standing still. Their saved states have both (seen on 2026-12-29, in the player's game of two).
- Recordings: with the camera on, replaying from a middle segment fails at its first checkpoint, as this file and `CLAUDE.md` already say of some, and with the interface on also the last one, which matched without it (Mission 1, 3 segments, not looked into). Without `view`, `sprite_art` and `interface` all match.
- A few enemies are still seen from one step to the next: the helicopters that a fight brings show their first 17 pixels at once, at the side, and Allen comes in 38 rows into the view at the top, as he jumps. The bats of the hole in Mission 3
  part 1, the divers, and the soldiers at windows and behind doors come out in the middle of the view, as in the game.
- Who a fight brings comes in with its picture alone: for the first steps, up to 24, its body is already in its place, so a shot at that place hits it before it is seen there.
- Map cells changed by something other than the game's animated areas, such as destroyed walls, have not
  been checked in the margins.
- Each enemy's own rules still use the original screen, so one in the margin may wait before acting. The natives do not any more, with `Arcade enemies` on.
- Two players: around whoever the camera leaves out there are no enemies or objects, as the game only keeps them near the camera, and the shots it fires go away at once (measured in the climb of Mission 1). So it is safe there, and it cannot do much either. Enemies that were close to it when it was left out keep going, and do not look at it.
- Two players: where the way goes down, who drops ahead is the one left out, and if the other one does not follow within the 8 seconds, it is brought back up. Set by the player's choice below, and not met in play so far as they have said. `come_down` at 0 leaves it to its Start.
- Two players: on coming back from the side room of Mission 4 part 1, the second one lands on a ledge that the first one falls past, 224 rows above it, so the first one is left out until it comes up with its Start or the 8 seconds. In a part that starts with a scene (Mission 3 part 5) the second one walks on the same spot as the first one until the scene ends. Those two are measured, and left as they are. Who comes back during the air battle, after running out of lives, has no plane, and would wait at the bottom of the view until the battle ends: that one only from reading the code.
- An enemy that takes a hit flashes in one flat reddish brown, all of it, as the tank of Mission 2 part 0 and the enemy planes do. It comes with the game, with one player and all the features that touch pictures off (palette `039`, all its colors the same). It may be colored through `palettes.txt`, not tried. The dark circle and the white one at a missile's impact are something else: the first two frames of the normal explosion in the player's sheet of the Neo Geo, and they are not there with `sprite_art` off.
- Limits of the GBA that are left, read from the ROM and not reached in play so far: 64 targets at once in the hit grid, so past that one cannot be hit until another goes (`0x0805E6B2`), and 32 rotating sprites at once. Those added past the GBA's have their own ends: 256 actors, 160 blocks of tiles, 22 actors with vehicles' tiles, 1024 sprites in a step and 64 palettes.
- The final result: with two players the second one writes after the first one, not at the same time as the arcade.
- Shadows: they fall on the floor of the game's map, which is nearly always the floor drawn, but not where grass or a rail drawn in front hides the feet, or where the map's floor is not where the picture's is. Where a floor of the map is thin, as a plank, the shadow goes only as deep as it. A shadow ends where the floor drops more than 4 rows, and goes on level in front of a wall or of a step up. The steepest slopes, two rows up for each column, are a few tiles in a few levels, and were not seen. A shadow also darkens a sprite behind its caster that is in its place, as a soldier standing behind another's shadow. A vehicle's shell or anything else that can be hit casts one too.
- Music volume over 100 in the options can crackle with the files that already reach the top, as the Dungeon's, the bosses' and the final battle's: nothing keeps the louder sound within its limits (only from reading the code).
- The bodies that stop bullets: how many each one has stopped is not in a saved state, so after loading one or a rewind to that moment, one that was shaking starts again from the first.
- Japanese soldiers: the dust and the sparks of their bomb are not in a saved state, so they are gone after loading one or a rewind. The sword one lets go of as he dies is still the GBA's picture. The other one that comes by each stands up to 52 pixels from it, where there is floor, or 8 if there is none, and one left behind and come back to does not bring another.
- Soldiers with a shield: their shadow is that of the standing one, also with the shield up or low. The one of Mission 3 part 9 that comes walking by itself (type 0x2F) has only the pictures, not the new moves.
- The Girida-O: what its hull and turret are doing is kept out of saved states, so right after loading one or a rewind its tracks may skip a picture, and one loaded as it breaks shows broken at once.
- The Bradley: its missiles stop every shot of the soldier's, also grenades and rockets, which blow up on one, and whether the enemy chaser goes after them or the knife comes out next to one was not tried. On a ground that moves, with two players, and with the soldier on another floor than its own, it was not tried: it fires as if he were on its floor. It does not go up or down a step of more than 14 rows. The fire and the smoke it makes are not in saved states, so they are gone after loading one or a rewind.
- The big flame shot: fired up, its clouds after the first two, and fired down, those after the first, are hidden in the player's clip, so where they go is made from a shot ahead. The white of the big shotgun and
  the end of its smoke are not in saved states, so they are gone after loading one or a rewind.
- The slugs: the smoke of the cannon, the dust and the bursts of the bullets are not in saved states, so they are gone after loading one or a rewind, and a shell in the air then starts white again.
- The Slug Gunner: how far its legs have turned in a jump is not in a saved state, so after loading one or a rewind they start again from straight down. With `Slug effects` off its second jump has no flame.
- Under water: the turn, the kick and the helmet of a dead one are not in a saved state, so they start again after loading one or a rewind. Nor are the submarine's tilt, its bubbles and how far the scene at the shore is.
- The submarine: with two players, one who stays still in theirs keeps the other one from going on, as with the tanks.
- The Mini-Sub 88 and the U25U: the bubbles, the balls' tails and the pieces as they break are not in a saved state, so they are gone after loading one or a rewind. They are for the two levels under water: out of the water they would float in the air, and it was not tried.
- The R-Shobu with missiles and the row of Marksnells: the fire of a launch and the smoke behind a missile are not in a saved state, so they are gone after loading one or a rewind. As part of a wave of a fight they were not tried.
- The Slug Copter and the end of the Slug Flyer: how the copter leans, its glass, how red either one is, the gun left behind and the explosions around the last one are not in a saved state, so they start again or are gone after loading one or a rewind, and its lost gun is gone. As the plane, it can go half out of the view at the sides.
- Fat soldiers: what they do by themselves is not in a saved state, so it starts again after loading one, as does the smoke behind their rockets. With two players, only one of two lasers fired at once shows its beam, as with thin soldiers: the game has one for everyone.
- The Di-Cokka: on a ground that moves, as a platform, and with two players, it was not tried. It does not go up or down a step of more than 14 rows: it stops and fires from there.
- Natives: the torch in the air is the GBA's, as the sheet's has no more than that one. Their deaths have the same limits as the soldiers', below, and the blood of some, as of the Japanese soldiers', goes with `Soldier deaths` on.
- Soldiers' deaths: a dead soldier's picture only comes back with a rewind, or a state saved since the game was started: one from another day leaves out the bodies that were lying there. A body runs, flies and lands by the map's floors only, so one that dies on a moving platform falls through it. Only uniformed soldiers, the Japanese ones and the natives: other enemies die as in the game.
- Smooth motion, a test: an actor that stops or turns in a step shows half a step past where it ends, for one frame, and so does the camera when the soldier lands or jumps at that very step (1 pixel, once in 199 frames between in a climb). On a screen faster than 60 Hz that goes up to five sixths of a step at 180 Hz, for the last pictures before the next frame of the game: the player saw a sudden move now and then on jumping with the camera moving, in some scenes, and does not count it much (2026-12-14). The bubble stays still in the frames between.
- Smooth motion above 60 Hz: the pictures between the game's frames move by whole pixels of the 320x224 picture, so a soldier walking at 3 pixels a step goes half a pixel a refresh at 180 Hz, which shows as a pixel every second refresh. Moving by less than a game pixel would need the picture put together on the GPU at the window's size (`ROADMAP.md`, item 12). About one frame in a hundred is not ready for its refresh, as the game took longer than usual, and shows a refresh late (measured with no window); and with the screen's own clock read from Windows' compositor, a full screen that is exclusive (mode 2) goes by the rate alone, which was not tried.
- Played so far: all the missions but the Dungeon from start to end with one player, on 2026-11-08, with everything up to the rewind and the bug marks, and nothing found but the stop at the stairs of Mission 5 part 10, fixed since. Before that, all the missions and the Dungeon, through the test menu, with Walter and Tyra, up to "Sprites at the bottom of the view", the input lag, the grenades' explosions, the fire bomb and the recolored helicopter, tanks, swimmer and mine, which they approved, and the camera for two with its bubble, which they said works very well. On 2026-11-29 the player said of what came after that: several whole games with the arcade's difficulty, every boss tried with no bug found, the new interface on all its screens with nothing odd, MISSION COMPLETE in the middle, and the flame shot's clouds, all in order. Not played: what the 2026-11-29 entries add. A whole game with two players was played a few days before 2026-12-28, with nothing odd, by what the player said that day.

## 2026-12-29

### Ready to be put up

`README.md` and `LEEME.md` say what the port is, what it needs and how it is installed, and `LICENSE` gives its code under the PolyForm Noncommercial License, as GBARecomp, whose changes are in `patches/`. `tools/release.py` also writes `SHA256.txt`, with the sum of each .zip, as they will be downloaded from other places for now. Looked for in all the history, before it is public: no ROM, BIOS, picture, sound or saved state, and no address of anybody's mail.

### DEEP WATER has the submarine's picture

The achievement for finding a road under water had the plane's icon, as the player saw. Now it has the submarine's, which its own sheet has in a corner, of the size of the other vehicles'. Measured: got in a level under water, by the path of a window, with its picture in the notice. The package of the setup has it.

### Reports of bugs, for whoever plays

2026-12-29, the player's design: the marks they have used all along, for everybody, sent by Discord once there is a channel.

- In a game just installed no button of a pad marks a bug, as a stick is pressed without meaning to: only F9. Whoever wants a button gives it one in CONTROLS, `Bug report`, and the same button again takes it off. The marks of attacks, F10, are off there. The player's own settings stay as they were.
- The note that is written as a mark ends stays as it is, and now also shows with no add-ons, in the game's own letters. The sign then says to see the launcher, and shows in the menus with black around them too.
- The launcher has `Report a bug`: what was marked, with its date and note, a box to write more, and a button that makes a .zip and shows it in its folder, to be sent by hand. If the last game closed by itself, it says so and offers to report that. Nothing is sent by the program.
- A report has the saved states of the mark, the buttons pressed, the settings, the game's log if it is that game's, and which Windows, screen, graphics card, processors and memory there are. It has nothing of the ROM or the BIOS: where a state has a piece of them it says which place, so it only opens with the ROM. The user's name and folders are taken out.
- Until there is a Discord, its button says that it is coming soon, and the report made says to keep the file, in the seven languages, by the player's word.
- `tools/report.py REPORT.zip` opens one here, as a mark of our own.
- Measured, with no window: a mark of the player's of 9 MB made a report of 180 KB in under a second, and one in a level 540 KB, its 17 states and saves came out byte by byte the same, and none of the ROM's stretches of 24 bytes nor any name of this PC is in it; the same with a game stopped by force; the launcher's page in the seven languages; the whole way with the setup's own files, from the mark to its state loaded here; marking and writing the note in the title and in a level with no add-ons; giving a pad's button to it and taking it off. Not tried: sending one from another PC.

### The first scene's soldiers no longer fall from the sky

2026-12-29, the player's word, as it is the first thing of the game that anybody sees.

- In the boat's scene, three of the soldiers who land with the player came in by the left from high in the air, one after the other. The game makes them 40 rows over the boat and lets them drop, 16 pixels out of the GBA's picture, where nobody saw it. Now they walk in along the boat's deck, from out of the view.
- Only their picture is moved: the game has them where it always had, on every step (measured, the scene step by step against the version before).
- Measured in pictures too, with no window. Not played yet.

### What a game just installed is like, and a sign for the modes

- It comes with all there is to see and hear on, as the player has it: smooth motion at each screen's own rate, full screen, and the player's own colors and enemies of the editor. The mode is ORIGINAL, the GBA's rules. The flashes of the whole screen stay off, for who is sensitive to light.
- In Base Camp, until the modes have been opened once, a light goes over MODES now and then, slow and never a flash, and a sign beside it says `ARCADE MODES IN HERE!`. Opening them, from there or from the options, takes it away for good (`modes_seen` in `settings.ini`). A game that is not just installed has none.
- Measured with no window: the light, the sign, that it goes as the modes open and does not come back, and the sign in an installed game with those settings. Not played yet.

### The music as an add-on

- `remastered-music.zip`, 43 MB, has the soundtrack for whoever installs the game. The game now reads Ogg Vorbis files too, with their loop in their tags, and plays them with no other program. Here, with the files of before, 414 MB, nothing changes.
- Measured: the 19 songs last the very same samples as the ones here, going back to the loop's start lands on the exact sample in 200 tries on each, and in the game the sound is in step with ours over 68 seconds, with a loop gone round several times. A frame takes the same time. Not heard by anybody yet.

### Updates in seconds, and a clearer setup

- An update no longer compiles the game again: what was compiled stays in the game's folder, 34 MB, and only what a new version changed is compiled. 4 seconds with nothing changed and 14 with one of its 37 files, against 50. The new setup finds the game that is there, with its ROM and BIOS, so there is nothing to choose.
- Its first page has a fourth step, for the pictures, sounds and music, several at once, and says what is missed without them.
- The launcher says what each number is, as the player asked: `Window size` is only the window's, by whole times 320 by 224, the arcade's picture; with full screen it says the screen's own resolution, which is what it fills.
- Exclusive full screen took the display's mode nearest to the window's size, a low one, and now keeps the screen's own (`patches/0033-exclusive-at-the-screens-resolution.patch`). This is from reading SDL's code: it needs a real screen, and was not tried on one.
- Measured, with no window: installing with both add-ons, updating with nothing changed, with a new version, with a file damaged and with one changed, the saves, settings and add-ons staying each time; all its pages in the seven languages. Two games of 6,000 frames of random buttons, one with ORIGINAL's rules, ended well. Not played yet.

### A setup that makes the game on each one's PC, and the port has a name

- The port is called **Slug Extra Advance**, the player's name for it: on the game's window, in its credits and in all that is given out. The game's own title screen is the ROM's, as it was.
- `Setup.exe` asks for the ROM and the BIOS, says plainly what is wrong with one that is not right (another game, another region, changed, incomplete, a DS's BIOS), and for a folder. Then it takes the game's code out of the ROM, compiles it with a small compiler
  that comes with it, joins it with this port, tries that it starts and only then puts it in the folder. A .zip with the ROM in it is good too, and so is dragging the files. It is in English, Spanish, Portuguese, French, Italian, German and Japanese, by the language of
  Windows, with a list to change it (`setup/texts.txt`; nobody else has read the translations).
- For it to be trusted: it asks for no administrator's rights, sends nothing anywhere, writes nothing in the registry, shows each step as it does it, refuses to go on if one of its files was changed, and takes no add-on with a program inside. It is not signed, so Windows
  warns the first time: `README.txt` and `LEEME.txt` say so.
- Where it is installed the same program is the launcher: PLAY, window or full screen, the window's size, and the add-ons, on or off. The pictures and sounds are an add-on, a .zip apart that goes in `mods/`. Without it the game has its own menus and is played by the GBA's
  rules, as the arcade's need those pictures.
- The game starts from a folder with accents, an ñ or Japanese letters. It did not, by the way Windows gave it the path.
- Measured, with no window shown: a whole installation takes 50 to 60 seconds here, or about two minutes compiling only 4 files at once, as a PC with 4 processors would (110 seconds of it are the compiling), and what is given out is 34.9 MB, or 93 extracted, and 120 installed; the pictures and sounds are 34.7 MB more. The game it makes gives the same memory and picture as ours in 600
  steps at random. Tried too: a folder with an ñ, a setup in a folder in Japanese with a user's folder with an ñ, updating with the saves and settings kept, the game open meanwhile, cancelling, a file missing or changed, a folder with no rights, and .zip files made to
  write where they should not. Nothing is left running or behind in any. Windows Defender finds nothing in the .zip, the setup or the game it makes. Played: installed by the player on their PC on 2026-12-29, with no add-on, and it works. Not seen on another PC yet, nor played with the add-on from there.

### A sound that had ended came back at a pause

2026-12-29, the player's bug mark: back at the camp from the final boss, its beam went on sounding.

- The beam had ended before the pause. A pause stops all the sounds and then lets them go on, and one that goes round and had been stopped went on with the rest, for good: a boss's beam and its charge, and the engine of the tanks, which came back also by pausing and playing on. Now what has ended stays so. On the game's own sound players it is the game's fault too, and it is fixed there as well.
- Out of a level by the pause or by Mission Failed, and as a boss dies, none of those sounds is left on, also with one really on at that moment.
- Measured with no window, with a list of what sounds at each step, against the version before: from the mark, the beam over, paused and back to the camp, where it went on and does not now; with the beam on, paused and played on, it goes on until its end, and a second pause does not bring it back; with it on, out by the pause, by Mission Failed and with the boss killed; the laser of the soldier's on, out by the pause and to another part.
- Played by the player the same day: "todo perfecto".

### Allen's gun is no capsule as it is taken

2026-12-29, the player's bug mark: taking the gun that Allen leaves, the H of the capsule showed for an instant.

- The gun itself turns light blue as it is taken, as the capsules do, and the ring opens over it.
- Measured in pictures, step by step, against the version before.
- Played by the player the same day: "todo perfecto".

### Fewer options, and one for all the sprites

2026-12-29, the player's wish: options that nobody would turn off took a place for nothing.

- `Arcade sprites`, the first row of VIDEO, is one option for what had 30: Walter and Tyra, soldiers, vehicles, prisoners, Allen Jr., weapons, explosions, the slugs, the food and the sea. LEFT and RIGHT turn all of it on or off at once, and OK opens a page, `ADVANCED`, with each one by itself, for who wants the GBA's in some. The row says `SOME` with only some of them on, and then the sides turn all on. It has the same lines in `settings.ini` as before, so what each one had stays.
- The camera, `Arcade camera`, and `Tank and mine colors` are no options now: they are always on, as nearly all the rest goes by them. A line `view` or `own_palettes` in an older `settings.ini` does nothing. `play.cmd` still starts the original game at 240 by 160.
- `HUD down`, `HUD panel down` and `HUD left` are out of the options. The HUD stays where it was, and `[hud]` of `settings.ini` still says where.
- New, `Achievement notice` in VIDEO: `FULL`, as until now, `ICON`, its picture alone in the corner, with its sound, or `OFF`, nothing on the screen and no sound. They count the same in all three, and are in the list as always.
- Measured with no window, in pictures: the tab and the page with buttons and with the mouse, from Base Camp and from the pause, in a large and a small window; the 30 changed at once and back, also in the middle of Mission 1, with about 1.5 milliseconds more in the frame of the change; an older file with `view = 0`, which starts with the camera; and an achievement got with each of the three.
- In the player's game of the same day.

### A mission won is saved by itself

2026-12-29, the player's wish, so that not much is lost.

- As a mission is won, right after its cards are given, the game saves in the file in use, as with SAVE, with no question and no wait, and a small `GAME SAVED` shows in the top right corner for two and a half seconds. In all the modes, and in the Dungeon and after the end of the game too. SAVE in Base Camp is still there for the rest, as who is chosen or cards turned on and off.
- Measured with no window: winning a mission with nobody saving, in ARCADE and ORIGINAL Mission 1, Mission 5 and the Dungeon, left the stage, the cards and the three prisoners freed in the file; that file chosen in File Select says STAGE 2/5, HARD, 1 card and 3 prisoners, and goes on to Base Camp. The sign in pictures.
- Not played yet.

### The rewind, made anew

2026-12-29, the player's wish: that the music does not stick, smoother and better to look at, as it may stay as part of the game.

- Held, the button (1, or the left trigger) goes back through what was seen, picture by picture at the game's own pace, and quicker the longer it is held, up to a minute. Let go, the game goes on from that very picture. It was a jump of a second, seven times a second.
- The music goes on under it, lower, with no cut or jump. The other sounds are quiet meanwhile.
- Over the picture, thin still lines, and at the bottom a bar with how far back it is. Nothing blinks.
- Lives, credits, the continue's count, the bodies on the ground, the explosions, the points in the air and the place of the view come back too: before, a life lost before going back stayed lost.
- It goes as far as the start of the mission, also over a change of part, and does nothing in the pause or in the menus.
- `Rewind` in GAMEPLAY turns it off, and in CONTROLS its key and its button can be changed, to one that no other control has. `rewind_key` and `rewind_pad`, in `[game]` of `settings.ini`. The `rewind` line of `keybinds.ini` does nothing now.
- Measured with no window: the last picture seen going back is the first one of the game after it, pixel by pixel; and with the same buttons after it, the fights of Mission 3's and Mission 4's bosses went on with 0 pixels of difference from the first time. In a scene with a tank, 4 to 420 pixels differ for a while. The music's place in the file, looked for in the sound, goes on through two rewinds. In real time as on a screen of 180 Hz the sound never ran dry. A death gone back over gives the life back, and so does the continue's screen. 10 random games with 14 to 19 rewinds each, one and two players, bosses among them, ended well. With a key, a trigger, other buttons and none. Over a change of part and of mission. A whole minute takes 163 MB at most in that scene, and 279 MB the whole game.
- Not played yet.

### Whose work is in the game

2026-12-29, the player's wish: all the credits in a place of their own.

- `Credits`, the last row of the options' SYSTEM: SNK, GBARecomp and SDL, RetroAchievements, who ripped or edited each sheet, the music, and the wikis looked up. They go up by themselves, and UP and DOWN or the wheel go quicker or back.
- They are read from `credits.txt`, so a line there is all it takes. `CREDITS.md` has the same with the files.
- From the tags of the music's files: ten of the songs are SNK's own, by Takushi Hiyamuta, of Metal Slug, 2 and 3. By the player's word, the same day: Menu, Character Select, Stage 1, 2, 4 and the unused one are by Toshikazu Tanaka (DEN-DEN), and Stage 5, End Title and Staff Roll SNK's.
- By the player's word too: the bats are Yossho's, and the soldiers on foot, their deaths and the mortar The Mad Soldier's, with The Huntress, who made the newer sheet over theirs, as its banner says. The blood is Kevin Huff's, as far as the player remembers, the mine with an eye Magma Dragoon's, and the squid Noise Factory's and SNK's, with no name of who ripped it. The letters of all the menus were ripped by Mr. Beacon00, whose sheet asks for credit and was not named until now. Walter's full sheet is by Tarma H. Roving, and Walter under water, coming back from the sky and as the pilot of the Slug Mariner and the Slug Copter by nahuelx32: the vehicles themselves are Gussprint's and The Huntress's rips. The explosions, the final count's old prisoner, the continue's numbers and the signs are Gussprint's, and the coin Magma Dragoon's. The maps of the game's beta that the levels' colors were taken from are Ragey's. The vehicles' icons of the final count are The Huntress's, and the arcade's panel is from RetroGameZone, whose page does not say who ripped it. Whose the missiles' trail of smoke is stays unknown, and the screen says so.
- `THIS PORT`, the first part, the player's wish: nahuelx32, for the port, the levels made larger, their colors, the menus' design and pictures, sprites of Tyra and Walter and the arcade's sounds, how it was made, one to one with the arcade games, and Claude, for the help to make it and to bring back what the game never used.
- Measured with no window, in pictures.
- Not played yet.

### Cards and prisoners count in the arcade's modes too

2026-12-29, the player's wish.

- In ARCADE and MS6-MS7 the game's cards are found again and kept in the file, with the game's own box of `You got a card`. They still give nothing in the levels: no ammo, power, armor nor other tanks. What had a card gives it until you have it, and from then on the food or the weapon that `spawns.txt` puts there. The first time each of the game's own foods is eaten gives its card too, and so do a mission's end by its time and what has been done, as on the GBA. In ORIGINAL a place whose card you have is empty, as always.
- The rule `Without cards` is called `Cards do nothing` now.
- Prisoners rescued in those modes already went to the file as the mission was won, and still do: they are in Base Camp's PRISONER. As with the cards, those of a mission that is not won are lost, and the file is only written with SAVE, as in the game.
- The box is in the middle of the screen, in a level wherever the camera is, and between two missions. It was at the left, where the canvas's corner put it, and a first version of the same day went up and down with the camera.
- Measured with no window: the box at the same place, 91 to 228 of 320 and 99 to 124 of 224, in four levels with the camera at other places and between Missions 1 and 2. And the same hidden place of Mission 1 in the four cases, ARCADE and ORIGINAL with and without its card: the card, the melon of `spawns.txt`, the card, and nothing. In ARCADE, with that card taken and three prisoners set as rescued, all four were in the file after winning.
- Not played yet.

### A table of high scores for each mode

2026-12-29, the player's wish, so that no score is made with easier rules than the ones beside it.

- RECORDS has four, ARCADE, MS6-MS7, ORIGINAL and CUSTOM, and L and R, the sides or the mouse go from one to another. It opens on the mode in use. The final result says which one a score is for.
- A game counts for the mode it was played in. It goes to CUSTOM's if the mode changed on the way, if you went back with the rewind or loaded a state, if the test menu was used, or if the same mission was won twice in it, which would make a score of any size.
- The scores there were from before go to CUSTOM's, as nobody can say with which rules they were made. In `saves/records.ini` each table has its name over it, so a line can be moved by hand.
- Measured with no window: the same game over with 600,000 points in ARCADE and in MS6-MS7 after loading a state: the first one's went to ARCADE's table and the second one's to CUSTOM's, with the old scores under it.
- Not played yet.

### Achievements

2026-12-29, the player's wish: a system like that of RetroAchievements.

- 43 of them, 605 points. The first 23 are those that RetroAchievements has for this game, with their names and points, from the list that the player gave: the five missions, the five in Hard, card 004 and a mission with it, Allen, the Dungeon, the hidden area of Mission 1, each boss in its time, 999 soldiers, the 100 prisoners and the 100 cards. The other 20 are this port's: the end with no continue, a mission with no life lost, all of the Dungeon, prisoners and cards on the way, the six kinds of Slug, the roads under water, Rumi and Hyakutaro, getting fat, coins, the knife, scores and two players. They are the last page of RECORDS, with what each one asks for.
- As there, each comes in two ways: gold in any mode, CUSTOM too, and silver after the rewind, a loaded state or the test menu, the player's word. A silver one can be got again in gold. In the test rooms there are none.
- As one is got a notice comes in at the bottom right corner, out of the way of the game and only as wide as its name, with a sound, which is `achievement` in `sounds.ini`. At a mission's end only one comes before the prisoners are counted, and the rest wait for the next mission or Base Camp.
- Those of prisoners and cards go by the file, so who has them already gets them on reaching Base Camp.
- They are kept in `saves/achievements.ini`, with how many soldiers have been killed in all the games.
- Measured with no window: all 43, some by doing it, as a knife's kill or a card taken, and most by writing the number that they go by, as 100 prisoners in the file; the list and the notice in pictures, at 1536 by 1024, 1920 by 1080 and a small window; three random games of some 1,200 steps, one and two players, which ended well.
- Not played yet.

### The white flashes are off unless you ask for them, and the small shotgun has its own

- The whole screen does not turn white any more as it comes: `White flashes` in VIDEO, off, turns that on. It was `Big shotgun flash`, on. It is one option for all of them: both shotguns, the fat soldiers' too, and the Slug Flyer or the Slug Copter as it blows up.
- With it on, the small shotgun also flashes as it fires, for one step, as the big one.
- Why: in two of the player's clips the arcade's small shotgun does it. They asked for it, and for both to be off, as such flashes can harm who is sensitive to light. For the same reason it stays off if the line is missing from `settings.ini`, where the other features are on.
- Measured, with no window: one step of white with each shotgun with it on, and none with it off or with no line; and turned on from the menu, which saves it. Not played yet.

### The big shotgun's blast is clean and comes out of the gun

- Its last pictures had some white and yellow dots away from the smoke, in every direction, which the player marked firing up. They belong to the red blast that lies right under that row in `fx.png`: the two share those colors, and the row was cut a few pixels too far down. The orange sparks around the blast are its own and stay.
- Fired up it starts 10 pixels nearer to the gun, where a gap could be seen, and down 5 nearer and 3 ahead, and there it goes behind the soldier's boots and not over them.
- The smoke goes on ahead as it ends, up to 32 pixels further than it did, in every direction.
- Why: the GBA has no blast for this gun, so its pictures had been put where the small one's go. In the arcade each has its own place, and up and down the first ones are 1 to 5% shorter.
- Measured in the player's clip of 2026-12-22, each of the pictures looked for in it: aside 92 to 100% of their pixels are the same at the places they have now, up and down 77 to 97%. The down shot's distance from the body is partly by eye, as the soldier's pose in the clip is not the same as ours on each step. The small shotgun was compared in two other clips and starts where it should, so it stays as it was.
- Seen with no window: the player's own mark played again with their buttons, up, down looking to both sides, and aside; two random games of 3,500 frames with that gun ended well. Not played yet.

### Each Marksnell of a row sounds as its points come

- With the red leader beaten, each helicopter that blows up after it plays the sound of taking something for points, once for each number, over its explosion. Asked by the player.
- Measured, with no window: a row of five, five numbers from 10,000 to 50,000 and five sounds, each on the step of its number. Not played yet.

### The Sarubia takes as much as in the arcade, and the Bradley less

- The Sarubia, the tall tank with a cannon, has 600 of life in Normal and 800 in Hard, 60 and 80 bullets of the pistol, where it had 400 in both. With `Arcade enemies` off it has the game's 400.
- The Bradley has as much as the Girida-O, 350 and 450, where it had twice that, 700 and 900, a number of this port's own.
- Why: the player asked to compare our vehicles with the Namu wiki's numbers and to change the two that were off. It gives the Sarubia some 60 to 80 at level 4, and says that the Bradley has little, with no number, so the Girida-O's is this port's choice. The others were near: the table is in `ARCADE_NOTES.md`.
- Measured, with no window: in the test room the pistol finds a Sarubia with 600 in Normal, 800 in Hard and 400 with the rule off, and a Bradley with 350 and 450; both break with the machine gun and grenades, in Normal and in Hard. The Girida-O and the Di-Cokka have what they had. Not played yet.

### The explosion of a grenade hits machines too

- A grenade does its damage twice to a tank, a helicopter or a boss: 100 as it touches it, as before, and 100 more with its explosion a step later. One that goes off on the ground next to a tank now hurts it, where it did nothing. So a grenade is worth twice as much on all the bosses but Allen, who is a man.
- To soldiers and the like nothing changes: the explosion does them 1, which is what kills them.
- Why: in the arcade the hit and the explosion are two (the player's word, and the Namu wiki's: 10 and 10, where a pistol's bullet does 1, and a tenth of the second to what is alive from Metal Slug 3 on). The GBA has the first one and that tenth, and nothing for machines.
- The explosion hits each machine once, on the part that the grenade touched or else the nearest one. So the Melty Honey's blade, which is there to stop grenades (the player's word), covers its tank also from one that goes off on the ground in front of it, and one that gets over it or behind still reaches the tank. It gives the points of a hit. With the abilities on, Walter's does twice as much, as his grenades do. It goes with `Arcade enemies`, so not in ORIGINAL. The fire bomb, the stone and the rockets stay as they were.
- Measured, with no window: a Girida-O with 350 of life took 100 and 100 from each grenade and went on the second one, where each took 100 before, as it still does with `Arcade enemies` off; the train of Mission 3 and the Melty Honey took both. Around the Melty Honey, looking either way, 12 explosions placed by hand: with the first version one on the ground up to 50 in front of the tank broke it through its blade, and now those only take 100 from the blade, while those on top, over it and behind break the tank. All the bosses' parts that can be hit are of metal, by what their states say, but Mission 2's, the plane and the final boss were not hit by a grenade in the tests. Two random games, one with two players, ended well. Not played yet.

### The bodies of the dead stop some bullets before they fall

- As in the arcade, a soldier that a bullet kills does not fall at once: he shakes on his feet for a moment, and the bullets that reach him then end on him, each one bending him further and starting the moment again. He stops four at most, five with the one that killed him, and the next ones go through. Now and then one stops none. With the machine gun or a slug's gun he may be thrown before that, the way the bullets go: onto his back, or on his face with his helmet flying if they came from behind.
- For soldiers on foot, natives and Japanese soldiers, by the pistol, the heavy machine gun, the big one and the guns of the slugs. What goes through or blows up, as the shotgun, the laser and the rockets, takes them all as before. So with a crowd the first one covers those behind him for as long as he shakes. It goes with the modes' `Arcade enemies`, so not in ORIGINAL.
- Those bullets give no points and draw no blood again, and are silent: the arcade's sound of a bullet on a body is not to be heard in the clip.
- Why: the player saw it in the arcade. The first shot always kills; what stops the rest is the body, by count and not by time. Measured in their clip of 2026-12-29, picture by picture (`ARCADE_NOTES.md`), and the Namu wiki says the same: four or five shots before he falls.
- The Japanese soldiers in red do not do it, as they fall on their lit bomb. The sheets of the natives and the Japanese soldiers have no shaking of their own, so they shake with the first pictures of their fall, three each, with their feet put on the ground.
- Measured, with no window: a soldier under the pistol beside the clip's, step by step, with the same pictures, the same four bullets stopped and the next one through. Of 45 bodies under the machine guns and the tank's, 16 were thrown, 3 of 8 in the clip. The same with a native, a Japanese soldier of Mission 2, and the gun of Mission 2's tank. None stopped by a body with the shotgun, the laser or with `Arcade enemies` off. Four random games of 5,000 frames, one with two players and one as Tyra, ended well. Not played yet.

### Saving takes no time

- Saving in Base Camp, or on going back to the saved games, and copying or deleting a file, are over at once, and the music goes on through them. The game stood still for 54 frames, almost a second, and the music faded out and in again.
- Why: before writing, the game faded the music out and waited for it, 48 frames, and then waited for the cartridge's chip a fixed time for each of the file's 12 blocks, ready or not. Here the chip is always ready.
- Measured, with no window: with it, no two frames in a row stood still while saving; copying and deleting never stood still for over 6. The file written is the same as the slow way's, byte by byte, for saving, saving on going back, copying and deleting. The music's level does not drop, where it went down to nothing. Not played yet.

### The mouse in all the menus

- The player asked for it. The arrow goes to what is chosen, a click is OK, the right button is BACK and the wheel is up and down. It works in the title, the saved games, the difficulty, Soldier Select, Base Camp and what it opens, the missions' map, the options, MODES, the cards, the prisoners, the pause, its map, and Mission Failed.
- In the options a click on a tab opens it, on a number it goes down at its left half and up at its right one, and on either button of a control it waits for the new one. In the cards the wheel moves the rows, and in the prisoners' large map holding the left button drags it. Where there is nothing to choose, as in the title and before a mission, a click anywhere goes on.
- The arrow is seen in the menus while the mouse is the last thing touched, and in play only for a second and a half after it moves: it does nothing there. The buttons written at the bottom of each menu can be clicked too.
- Rows that scroll, in the options, stay where they are while the one chosen is in view. They used to have it always at the bottom.
- Measured, with no window and a mouse made up by a test: each of those screens, moving to what there is and clicking on it. Not tried: the letters of the final result, but for their buttons at the bottom, which are the same as everywhere. Not played yet.

### Escape pauses, and a second button for each control

- Escape closed the game at once, also in the middle of a mission. Now it pauses in play and closes the pause, and in the menus it is BACK. It never closes the game by itself.
- Each control has room for a second key and a second button of the pad, for either player, side by side in `CONTROLS`: LEFT and RIGHT go from one to the other. The second one pressed again takes it off, and one that is all another control has is not taken from it, which the help says. Up, down, left and right are in there too now, for a key.
- With two players, a second key of the first one's gives way to the second player if it is one of theirs, as the arrows. Escape is only for `Start` and `Menu BACK`, where it can be taken off or changed.
- In `keybinds.ini` they are lines with a 2 after the name, as `start2 = Escape`, and a pad's go in the same line, as `r = b l3`.
- Measured, with no window: setting them, swapping, taking them off, a denied one, the defaults, what each writes in the file, reading it back at the next start, jumping and walking with them alone and with two players, and Escape in play, in the menus and with the original game's own. With no pad but one made up by the test. Not played yet.

### BACK in Base Camp, and QUIT in the saved games

- Base Camp's QUIT went back to the logos, as if the game started again. In its place is BACK, which goes to the saved games. It asks first, and then whether to save, as QUIT did, with its words changed. The menus' BACK button does the same from anywhere in that list.
- QUIT is now beside DELETE and COPY in the saved games, and closes the game. It asks "Close the game?", with NO chosen. BACK there, and in the title, asks the same.
- Measured, with no window: going back with and without saving, loading the file again and on to Soldier Select, with the music of each; and QUIT with YES, which ended the game, and with NO. Not played yet.

### Walter's shots no longer jump

- The player saw his pictures jump as he fired the pistol, next to Tyra's. The ones that the GBA does not have were 3 pixels lower than the rest: they were placed by one of the GBA's whose gun is drawn 3 rows shorter than the arcade's.
- Corrected for the pistol, the weapons of both hands, the shots down and the knife: 36 pictures in all, by the arcade's own places. Two of them, of the heavy machine gun going up and down, show in none of the game's animations.
- Measured, with no window: the pistol beside Tyra's, step by step, the shotgun and the heavy machine gun, this one also upwards, step by step, and each picture's body against the one before. Not played yet.
- Tyra had two of her own off in the same way, 3 pixels to a side, those same two of the heavy machine gun, which are corrected too. As they show in none of the game's animations, nothing changes for whoever plays. Measured by her body against the picture before, and her sweeps up and down run beside Walter's.
- Seen on the way, and left as it is: as her gun comes back down from firing up, Tyra goes high, low, high and low again, where Walter goes down at once. The GBA's own animations have it so for each.

### Hyakutaro fights as in the arcade

- From the player, who tried him: he moved well enough but his attacks did not work, and brought a clip of Metal Slug 2 with 75 seconds of him, and what the wiki says of him.
- What was wrong: the ROM has his code but never uses it, and it was left half done. What he threw came out of his back and not his hands, 10 steps after the light it comes with. And he threw at whatever takes a hit, nearest or not: with soldiers in front of him he turned round and threw at a hidden item up in the leaves.
- Now he goes for the nearest enemy in the view, vehicles, bosses and the bombs that helicopters drop too, and with no enemy for what holds something: a hidden place, a crate or a trunk, as in the arcade, if what he throws can get there, and up to 24 times at the same one.
- The throw is the arcade's, step by step: he gathers for 42 steps and lets go with the flash, every 54, where he did it every 28. The ball flies as it did, which was already the arcade's to the pixel, but is drawn turned to where it goes. The flash hits whoever is right in front of him, several at once.
- New: his kick, a turn with the leg up, at a soldier next to him on either side. The ROM has its hit, which nothing asked for, and the player's sheet its 12 pictures, which were not used.
- Soldiers burst or are cut to pieces by what he throws, by chance, and by his kick always the second, as in the clip, with the screams that go with each. The points are for the player who freed him: 100 a hit, and 500 for the kick, as the knife's. The explosion has the arcade's sound, the rocket launcher's in the player's files, and he says his "hoy!" as he throws and as he kicks.
- He looks around while there is nobody, walks with the arcade's 12 pictures at its pace, and stays from 64 to 288 pixels of the left side of what the view shows, which is the arcade's rule: the game had it for its own smaller picture. Where a wall keeps him from getting there he stays and fights, where he walked against it without end, as in Mission 3 part 4, where the player put him.
- As in the arcade, and as the game had it: he takes no damage, and when the player who freed him dies he salutes and runs away.
- Measured, with no window: his pictures and the ball beside the clip's, at the same places; in the forest, against tanks, a Bradley, an R-Shobu with missiles, the boss of Mission 1 and the natives of Mission 3 part 4; freed by the second player, with the points for them; a state saved and loaded as he gathers; and a throw at 180 Hz, picture by picture. In the player's other two places, Mission 2 part 1 and Mission 5 part 5, he was not freed from where he hangs or hides: only others put nearby. Not played yet.
- In the arcade he is drawn in front of what the player rides. Here he goes behind the soldier, as the other prisoners.

### The editor says which levels the player changed

- Asked by the player, who had to open them one by one. Each part's number has a blue mark with how many changes of theirs it has, and each mission's button one with how many of its parts have any. The full words come out with the mouse over them.
- There was a small dot for this, on nearly every part: it counted also what comes with the port, the food in place of cards and the soldiers on the look-out or behind a step. Now only what the player put, changed or took out counts, compared with `tools/editor/came_with.txt`, which has those 60.
- Tried in a copy of the editor with the player's file: the marks are right for the 30 parts that have changes, and change at once on adding something and on undoing it. An editor that is open has to be closed and opened again to have them.

## 2026-12-28

### The shotgun and the tank have one scream alone

- Asked by the player, who heard other screams as they killed soldiers with the shotgun. All deaths but those by fire and explosions had one of four at random. Now the shotgun, big and small, has only `muerte soldado 2 (por tanque, shotgun, etc)`, and so have a slug that runs into a soldier, the shell of its cannon that goes through one, and the Slug Copter's rotor.
- Bullets and blows, the knife's too, go on with any of the four, by the player's word, as in the arcade: in their clip of the helicopter a soldier shot down screams with that very number 2. Fire has its own and explosions one of two, half and half, as before.
- It is the line `death heavy` of `sounds.ini`, so another choice needs no build.
- Measured, with no window, by the log of each death with its scream: 50 by the two shotguns on four kinds of soldier, 3 by the tank and 12 by the rotor, all with that one; 21 by the machine gun, with all four; and 7 by the knife, with three of the four. Not played yet.

### The R-Shobu's launcher with no gap, and the sound of its explosions

- From two of the player's bug marks, both with the R-Shobu with bombs and missiles.
- With its launcher out and its nose up, as it goes off to a side, one could see through between the body and the launcher's arm. It had the launcher of the level one, for any tilt, until it fired. Now it is the one of each tilt, and as high as that body is, also as it comes out and goes back. One more tilt was a pixel low, also as it fired.
- On a screen of more than 60 pictures a second, the launcher, as it comes out, and the rotor now move with the helicopter also in the pictures in between.
- Its bombs went off with the sound of the Mini-Sub's torpedo. Both had the same number inside the game, and the submarines, which came later, took it. They have the player's `sonido de impacto de bomba de helicoptero` again, and the torpedo has a number of its own.
- Looking into it, the usual R-Shobu had that sound partly by chance too: some of its explosions could come with another one. Now all that is the R-Shobu's always has it: the bombs, the missiles, for which the arcade has that very sound in the player's clip, and its own explosions as it falls. For those last ones the clip has another sound, which is none of the player's files.
- Measured, with no window: both marks played again with the player's buttons, the opening and the shots at 180 Hz picture by picture, the three R-Shobus dropping, firing and being lost with each sound written down, and the Mini-Sub's torpedo, which keeps its own. Not played yet.

### The U25U in gray and with mines, and the Mini-Sub's torpedoes

- From the player's two notes, of the Namu wiki's page on Morden's sea forces.
- The U25U has its two models: the red one, as it was, and the gray one, the common one, with a third of its life. It breaks with two of the Slug Mariner's missiles or three grenades, where the red one takes five missiles. The gray one throws five balls in a row or three over the soldier, by the wiki, and the red one goes on with four, as in the player's clip.
- What the arcade has drawn and never uses: the door low on its side opens and lets a sea mine out, every other attack, up to two mines at a time from each. It is a choice for each U25U in the editor, `Compuerta del costado`, off as it comes, so the ones already placed are as they were. The sheet has the door in all its positions, with its bubbles. When it opens and where the bubbles go are by eye, as nobody has seen it in play.
- The Mini-Sub 88's torpedoes go up or down about 33 pixels to the side where the soldier is and then straight ahead, however far up or down that one is. They went all the way to the soldier's height. Measured in the player's clip of 2026-12-24, in the seven of its torpedoes that go up: from 28 to 36.
- They can be shot down, with three bullets, which is not easy at their size and speed. And they hurt nobody for their first second, so close to the sub one is safe, as the wiki says and as the clip shows them going by. Neither they nor those mines give coins, as there is no end to them.
- Left out: the wiki also says that the door could let out soldiers with mines, of whom there is no sheet.
- Measured, with no window, in both waters: each model broken with missiles, the mines coming out to either side, torpedoes with the soldier far above, close and next to the sub, some shot down, a state saved and loaded with the door open, and two players; and the editor's page on copies of the player's files. Not played yet.

### Fights in the editor: new ones, and the game's changed

- For whoever uses the editor: `Pelea nueva` puts a fight of one's own anywhere in a level. The camera is held there, enemies come in as many waves as one wants, each once the last one is over, and at the end there can be a prize, as a prisoner, a crate or a hidden place. The sign drags the whole fight.
- The game's own fights can be changed too: anyone in them can be moved, taken out or changed for one of the player's, more waves and a prize can be added, and a button leaves it all as in the game.
- `Probar si termina` plays the fight by itself, without opening the game, and says how long it takes, or in which wave it stops and for whom it waits, or whom of the player's nobody could get to.
- Where it cannot be done: no new fights in the parts of the bosses and in the air battle, whose camera is already taken, though the air battle's own fight can be changed. Bosses, and things such as doors and ways out, stay as they are. Up to 8 fights of one's own in a part, and 14 waves in each.
- Why: asked by the player. The game's scripts are not touched in the ROM: with `Arcade enemies` off, as in ORIGINAL, each fight is the game's.
- Who comes in by a side now does so only if one can walk from there to its place, and if not, falls from above. In one room, Mission 3 part 5, there is a narrow hole at the edge of the view, and a soldier in it kept the fight waiting. One in such a hole is brought back.
- Two players: a fight could be late to start with one of them near each side of the view, as the camera waited for them to come closer. It now goes to its place whoever is where. This is for the game's fights too.
- Measured, with no window: the 37 fights of the game with waves, as they are, and with two waves and a prize more, some taken out and some moved, all of them end; a fight of three waves in each part of the missions and the Dungeon, water and narrow rooms too, but for the two shores, where the scene of the submarine takes the soldier away, and the air battle; two fights at one place, one of ours over one of the game's; saved and loaded in the middle; the file changed as it was played; the 37 with two players; prizes changed and moved; and the editor's page on copies of the player's files. Not played yet.

### The rooms of the Dungeon that were skipped

- From the player's mark in the Dungeon, where going into a room dropped the soldier into the void, and all the other rooms looked at after it.
- That room, part 43, has a way in under its floor that no door of the game leads to, and Go to in the test menu used it. It now comes in by the one that works. Go to, and `Jugar desde acá` in the editor, also went on to another room at once in about 25 parts, as the soldier was for a moment at the place it had in the part before.
- Walking, three rooms were skipped: from part 32 to 39, from 26 to 20 and from 20 to 26 of the Dungeon one went on to the next room without seeing it, as the way out by which one came in was already there, sooner than on the GBA, by the wider view. Ways out appear as near as on the GBA now.
- Measured, with no window: Go to into the 102 parts, and the 148 ways out of the game, each taken. Some 26 of those could not be, as their fights were not over. Not played yet.

### The bat over a dead soldier

- From the player's mark in Mission 3 part 0: bats close to a soldier who has just died shook in one place, as they go on hitting. Now they fly around over the body until the soldier comes back. Measured from the mark, with no window. Not played yet.
- The mark of a sound stuck in Mission 2's boss room, from before the last changes: the tanks' engine now starts and stops with them there. It was most likely the two songs that shared a file, corrected in the entry about the sounds.

### Rumi and Madoka give different things

- For whoever plays: each thing that Rumi or Madoka of the editor lets go of is another one, at random, and none comes again until all have. Before, they gave the one thing chosen every time. As they leave they also give one more by hand: getting up, if they were touched, or after their salute, if shots emptied them.
- For the editor: what they carry is now as many things as one marks, up to 16, and they begin with bananas, canned food, bread and apples. The sign over them shows up to four. A place written before with one thing goes on giving that one alone.
- Why: the player saw that they repeated, and both the GBA's Rumi and the arcade's do not: the one of Mission 5's bridge takes canned food, bread or bananas at random (read from the ROM), and in the player's clip of Metal Slug X she lets go of an apple, a loaf, a can and an apple. That clip also has the last one by hand, both ways. The ROM has a function for it that nothing calls (read from the ROM), and what the editor's page said of her, that she gave the last one when touched, was wrong.
- The last one by hand goes with the arcade's rules, for the game's own Rumi too. In ORIGINAL she is as she was, but for the pictures.
- Measured, with no window: both of them shot until empty, touched with no shot and after one, turned back by a wall, with 1, 4 and 16 things to give, with the big weapons off, and saved and loaded in the middle; the game's own Rumi in the test room, one by hand each; the 30,000 still counted; and the editor's page on copies of the player's files. Not played yet.

### The title says its name

- Asked by the player, with a sound of theirs, `metal slug titulo`: a voice says "Metal Slug" a tenth of a second after the letters of the title land, over the end of their hit. It is there each time the title comes, also past the logos with Start, and with the menus' animations off. `title voice` in `sounds.ini`.
- Measured, with the window hidden: when each sound starts, in those four cases, and that the voice is in what the game plays. Nobody has heard it in the game yet.

### The R-Shobus leave a letter

- Asked by the player, as most of the arcade's do (the Namu wiki). Any R-Shobu, the usual one of the levels and the two with missiles, leaves the letter of 300 points where it blows up, always inside the view. Over nothing, as in Mission 5's air battle, it lets go of it as it starts to fall, and the letter has to be caught with the plane.
- The GBA had this half done: the game's code leaves an item as one goes down, but only if it is 431 rows over the camera, which never happens. So the one of Mission 2 part 1, at 1851, had canned food that nobody ever got. Now it gives it, and the rest, which have nothing written, give the letter.
- It is one of the arcade's rules for enemies, so with `Arcade enemies` off they leave nothing, as on the GBA.
- Measured, with no window: the letter in the test room, taken for 300 points, also after saving and loading as the helicopter falls; in the air battle; one placed in Mission 2 part 1; and the canned food with that one's own record, in the test room, as in its level it comes with a fight that the test did not get to. Not played yet.

### The R-Shobu with missiles, and the Marksnells behind their red leader

- Asked by the player, with two clips of the arcade, and corrected the same day by what the Namu wiki says of both. They are in the game's code, and no level has them. They are in the editor and in the test rooms, and none of the levels has one yet.
- The R-Shobu with missiles comes in two ways, apart in the editor as the player wants them. `R-Shobu (bombas y misiles)` is Metal Slug 2's: it drops its bombs over the soldier, twice, and then goes to a side, takes its launcher out and fires two missiles. `R-Shobu (solo misiles, para el aire)` is that of
  the clip, from Metal Slug 3's last mission: it stays at its side of the view and does not go by where the soldier is, with two missiles every 5.2 seconds and no bombs. With the soldier behind it, it crosses to the other side, which is this port's choice: in the clip nobody gets there.
- A missile drops to the soldier's height and goes straight ahead, and five shots of the machine gun break it. Its sound is the player's `disparo helicoptero misil`, the very one of the clip.
- The Marksnells are five, the red one first, round and round at the top of the view: those of the row above always go behind the others, as if going around. Only the first one fires, straight down and without stop. Killing the red one blows up the other four, one after the other, for 10,000, 20,000, 30,000 points
  and on, 150,000 in all, to whoever killed it. As in the arcade, there is no chain if any other one was killed before, or if the red one dies before the five are out: it falls as any other, and the next one goes first and fires.
- They keep whole under the top of the view also where that is lower, as in Mission 5's air battle.
- What the game had half done. The row stops the game for good as the first one blows up, in a loop with no way out, so nobody can have seen it work. The missile is drawn as a tank and blows up by its own hit. Its kick throws the helicopter so far out of the view that it is gone. The leader has no colors of its own.
- How each one flies, when it fires, the way of the launcher and the time of each explosion are measured in the clips, and the pictures are from the player's sheets, the leader by the squares that the sheet has for it. There is no clip of the one with bombs and missiles: when it does each thing is the game's own, and its two missiles are as far apart as the other one's.
- Not there: the small white puff behind the launcher as it fires, which is in no sheet, and the bits that fall from the Marksnells.
- The name is Marksnell, as the player found, and not Masknell, as its sheet has it. It is changed in the options, in the editor and in the documents.
- Measured, with no window, in the test room, in Mission 1 part 0, in Mission 5's air battle from the plane and in a room narrower than the view: the launch beside the clip picture by picture, the row's round and shots against it, who goes in front at each turn, the chain with all, with another one killed before and with the red one killed as it comes in, saving and loading in the middle, the second player
  killing the leader and getting the points, the missile hitting and being shot, the helicopter lost with its launcher out, with the arcade's pictures off, at 180 Hz, and that one placed and beaten does not come back. The U25U, whose number the row shares, and the usual two helicopters go on as before. Not played yet.

### The natives' voices, and one that the game never used

- From three more files of the player's. As they die, one of two at random, also when something strong kills them, where they had the rebel soldiers' screams, but for fire, which has one for everyone. The second of those is also the cry of the ones who come in screaming.
- As they throw the torch they cry out. The game has that very cry in the ROM, song 107, and by the reading nothing in it asks for it, so it was never heard.
- All three are the game's own recordings, by their waves: 96, 97 and 107.
- Measured in the log of the sounds, with no window, in the test room: the three kinds of native, killed by the machine gun, a rocket, the shotgun and the flame shot, throwing and screaming. Nobody has heard them in the game yet.

### The kamikazes, in the arcade's red

- Asked by the player: in the arcade the Japanese soldiers in red are the kamikazes, and the GBA has them all in green. Now those who light their fuse as they are killed are red from the start, and those in green fall and that is all, so one can tell who is going to blow up.
- The red ones are the levels' own, in Mission 2 part 1 and the Dungeon, and those placed with the editor, which has them in red too. The green ones are the other one that comes by each, with `More Japanese`. With that off they are all red, as they all blow up.
- The colors are the ones that the player's sheet has at its bottom, by the red soldier. The sheet agrees: its row KAMIKAZE starts in those very colors, and goes brighter from there. Here they turned from green to red at once as they lit the fuse. Their bombs keep their color. It goes with `Japanese soldiers`, in VIDEO: with that off, the GBA's pictures, all in green.
- Measured, with no window, in pictures: both kinds in Mission 2 part 1, a red one blowing up beside a green one that falls on its back, killed by the machine gun, the shotgun, a rocket and fire, saving and loading in the middle, and the feature off. In the player's clip the red ones do the same. Not played yet.

### Sounds: seventeen more of the arcade's

- From the player's new files, each compared, by its wave and its spectrum, with the game's own sounds, so that each goes where the GBA has the same one. The slugs: each shot of the machine gun, the tank crouching and getting up, the jump, the landing, and the hatch as one is in. The GBA has that last one for the tank and the walker, and here also for the plane, the helicopter and the submarine. The walker sounded as if it jumped again on landing, and now it lands.
- The Japanese soldiers: three cries as they die, one of them at random, also when something strong kills them, where they had the rebel soldiers', but for fire, which has one for everyone. And the blast of the kamikazes, which had the rocket's.
- The bosses: the cannon of the tanks of Missions 1 and 2, the train's cannon as it charges and its beam, which go on for as long as the game's and are also what the final boss asks for (by the code: it did not fire it in the test), that one's hatches, its platforms as they settle, and the shots of its minions. The file for the cannon says boss 2, and boss 1 has it as well, as for the game it is one sound.
- The count of a mission has `puntaje alto al tener slug o rehen especial` before `your great`.
- Two that the player named were already so, by the game's own numbers: the bouncing bullet in the machine guns of Mission 3's train and in the rays of the final boss as they bounce, and the enemy's pistol in the bullets of Mission 4's plane.
- Fixed: since this same day the engine of the tanks started again at every picture, as two of the game's sounds share its file and each one stopped the other's. In a fight with Mission 2's tanks it started 330 times in 30 seconds, and now 4 in 20, one each time they drive.
- What still has the game's own sound is listed in `sounds.ini`.
- Measured in the log of the sounds, with no window: the five bosses' fights, the tank, the walker, the plane and the helicopter from getting in to blowing up, and the Japanese soldiers. The submarine's hatch only from reading the code, as it is the plane's. Nobody has heard them in the game yet.

### The Japanese soldiers' bomb, as in the arcade

- Whose it was: the game's own. The GBA's bomb leaves, falls, bounces, rolls and blows up by the arcade's own numbers, and the port never changed that. The port's was its picture, and three things of it were wrong.
- It was drawn 7 pixels too low, so it left from the soldier's belly and rolled half sunk in the ground. Now it is where the game's own picture is, and the ball no longer goes up and down a pixel or two as it turns.
- It turns as in the arcade, a picture of its twelve each step and slower as it stops, where it took half as long again and more. Thrown to the right it turns to the right: it was turning backwards.
- It leaves his clothes 4 steps later, with the picture the arcade has there.
- It leaves a puff of dust where it comes down, and sparks each time its fuse goes by under it on the ground. Both were in the player's sheet, under the bomb, and were not used.
- Checked against the player's two clips of Metal Slug 3 of today: each picture of the bomb found in them, at 0.95 or more of its pixels, for four throws, on the flat, uphill and downhill. Measured with no window: the first 18 steps of ours are the arcade's within a pixel, uphill it slows down and blows up as it stops in both, and the dust and the sparks are in their places of the clip. Also to both sides, on a slope, with two players, in Mission 2 part 1 itself, and saving and loading with one in the air. Not played yet.
- The soldiers' ways, from the long clip: they are the arcade's too, with nothing to change. The one with the sword runs at 4.3 pixels a step there and 3.9 here, stops as near, and goes round draw, cut and sheathe in 51 steps there and 45 here; a bomb comes every 104 steps there and every 92 to 98 here.

### Choosing a soldier on coming back by a continue

- Asked by the player, with a clip of the arcade: with START on a continue, the faces of Walter and Tyra come at the top, in that player's corner, with a number that counts from 9 to 0 in about 10 seconds. Left and right point at one, and jump, fire or START choose it. At 0 the one pointed at comes.
- Always, also with one player. With two, who the other one is playing with is gray and cannot be taken, so there is nothing to choose, but the faces are there. If both ran out of lives, both can choose, and as they are never the same one, a side press by either swaps them. The game stands still until the first one comes; with somebody playing, it goes on.
- A second player who joins in the middle of a part has it too, as in the arcade.
- If the mission is won, or the part ends, while somebody chooses, they come in with the next one as the one pointed at.
- With both dying of their last life one after the other, the big continue comes for both, and either of them can take it first.
- It goes with `Soldier Select` of GAME MODE: on in ARCADE and MS6-MS7, off in ORIGINAL.
- The faces and the numbers are the arcade's, from the player's `hud.gif`, and Walter's and Tyra's own from the game's panel in the same frames. Two of the player's sounds go with it, `selector` for moving and `okey` for choosing.
- Measured, with no window, in pictures and step by step: alone, changing both ways, by each button and letting it run out; with two, one choosing while the other plays, both at once with a swap, the second one joining, one dying while the other chooses; the boss dying and the part changing meanwhile; saving, loading and pausing meanwhile; a fat soldier; the part after it, with each one as chosen; `Score` off. And six games with buttons at random, three of them of 6,500 pictures on the windowed path and three with two players and deaths, with no error. Not played yet.

### Jump goes on to the next number of a continue

- Asked by the player: on the big continue and on the corner's, each press of jump goes to the next number at once, as in the arcade, and at 0 it ends. The number it goes to lasts a second, by the player's clip.
- Measured with no window, in both. Not played yet.

### The mission's time

- Asked by the player: at the middle of the top, from 60 down, a number about every 4.3 seconds. Under 10 it goes from yellow to red and back once a second, with `sonido de poco tiempo`. After 00 comes TIME OVER, whoever is playing dies, also in a slug, which stays there, and it starts at 60 again.
- It goes back to 60 with each death, each part and each mission, and stops as the boss dies, with its number there until the next mission.
- It also goes back to 60 as a fight that holds the camera ends. That is this port's addition, so that it does not run out on who goes on: it is 4 minutes and 20 seconds for each stretch.
- It stands still in the pause, on the big continue and while nobody plays. With `INVINCIBLE` of the test menu it starts again and nobody dies, and there is none in the test rooms.
- `Time limit`, a new rule of GAME MODE: on in ARCADE and MS6-MS7, off in ORIGINAL.
- The numbers are those of `hud.gif`, and the times, the colors and the places are measured in the player's two clips.
- Measured with no window: at 0 on foot, with two, in a tank, in the walker, in the plane of the air battle, swimming and in the submarine; the boss of Mission 1 dying, with the number still up to Mission 2's 60; a part, a death and a fight that ends; with `Score` off, where it goes under the game's panel. Not played yet.

### Sounds: a boss's engine, and the last loose ones

- The engine of Mission 1's boss has the arcade's sound, `sarubia movimiento`, the same recording, found by comparing their waves. The rays that the final boss's blue eye scatters are alike too, to `lanzar bolas de luz`, but the player wants that one for the water's submarine alone, so those keep the game's.
- The prisoners' bonus at the end of a mission plays `sonido puntos final` of `con_nombre`, the same sound as the loose file it had.
- None of the files loose in `sonidos` is used any more: the player recorded the last two again in `con_nombre`, `continue bucle`, a number of the continue, and `recoleccion de prisionero`, each prisoner counted at a mission's end. `sounds.ini` lists what still has the game's own sound, now with what each one is.
- Measured: which song each boss asks for and which file plays, in the game with no window. Not heard by anyone yet.

### The pause is a low bar, and the map a screen of its own

- Asked by the player: the pause of this same day covered most of the picture, and on going on in the middle of a fight they could not see where they were. Now it is a bar at the bottom, under where anyone stands, with `CONTINUE`, `MAP`, `OPTIONS` and `BASE CAMP` in a row, chosen with left and right, or up and down. The rest of the picture is the game, darker, all the time that the pause is there and as it leaves, which it does downwards in an eighth of a second.
- With a soldier so low that the bar would cover them, as on the bottom under water, it comes from above and stays under the lives and the weapon.
- `MAP` opens what the pause had at its right, now with all the screen for it: mission and part, the map of all the part as large as it goes with a mark for each player, the mission's prisoners and what each button does. BACK goes back to the pause, and Start right to the game.
- `BASE CAMP` still asks before leaving, `STAY` or `LEAVE`, in the bar itself.
- Two new pictures made once of the player's own, theirs to paint over: `art/sprites/pause bar.png`, see-through where the game shows, and `art/sprites/map menu.png`, the wall of `cards.png` with MAP on its plate. `pause menu.png`, the one of before, is still there and nothing uses it.
- Measured, with the window hidden, in pictures at 2560 by 1440, 1920 by 1080, 1280 by 720 and 640 by 448: the bar as it comes and goes, at the bottom and at the top with the soldier on the bottom of Mission 4 part 6; the map of a long part, of a tall one, of one as tall as it is wide and of two of the Dungeon, with its 25 prisoners; opening and closing it, and going on from it with Start held; the options and back; the question and on to Base Camp; two players; with the animations off; without the pictures, and with no window of the port, where it is the plain window. And four games of 900 pictures with buttons at random, opening and closing all of it, with no error. Not played yet.

### Things of the arcade to pick up for points, in the editor

- Asked by the player, with the arcade's points from their captures of the wiki: gold coin, blue, red and yellow gem (100 each), treasure chest (1,000), medal in its case (10), letter (300), teddy bear and doll (5,000 each), medal (500) and poop. In the editor they are in "What it gives" of the crates, trunks, hidden places, prisoners, Rumi and Madoka, one or up to 8 of them. They are in no level until placed. None of them makes a soldier fatter.
- The coin is worth 10, and each one taken within two seconds of the last one twice as much, up to 5,120, and from there 6,400 each. Each player has their own count. The two seconds are this port's choice, as the captures only say "quickly", and so are the poop's 10 points, which they do not give.
- The GBA had the coin, the three gems and the chest whole, with their pictures and even the coin's list of points, in no level and with no points: here they have the arcade's pictures, twice as many. Coins and gems bounce and roll down a slope, by the game's own moves. The other six are new.
- What is of no use to who takes it gives the arcade's 1,000 points now, as the game was to and never did: a weapon with 999 rounds, ammunition with the pistol in hand, bombs with no room for more, and gasoline or shells for the cannon on foot.
- In the test room of vehicles all of it is on the stairs at the end, over the food, and the two shells below are at their foot.
- Measured with no window: each one lying, taken and its points; a row of twelve coins, from 10 to 6,400; three to eight at once out of a crate, a trunk, a hidden place and a prisoner; with the second player; a state saved and loaded with some on the ground; and random play for 1,400 steps in two games by the port and 7,000 frames in two by the windowed path. The 1,000 points: on foot with each kind of shell, gasoline, ammunition with the pistol and with 999 rounds, a weapon with 999 and bombs with 99. Not played yet.

### The Armor Piercer and the Normal, for the slugs' cannon

- Asked by the player: `Armor Piercer` and `Normal`, in the editor with the rest of what is given. With the first one the cannon of the tanks and the Slug Gunner fires straight ahead, and with the second one in the curve it had. Each brings 10 shells, up to 99, and what is loaded stays until the other one is taken, also in the next part.
- Both were in the GBA, in no level. The straight shot was only a card's there, `0x27`, and the Normal had no picture of its own and showed a letter H: now it has the arcade's.
- Measured with no window: with the tank, with the Slug Gunner and with the second player in a tank, the shell's place on each step, straight with one and in a curve with the other; and the kind and the count after a change of part. The plane and the copter take none of them, by the game's own rule: read, not tried. Not played yet.

### The golden bat

- Asked by the player: `Golden Bat`, among the others in the editor, to place it with the bats of Mission 3. It flies at the soldiers as the others and hurts nobody. Who touches it, on foot or riding, gets 30,000 and it is gone. It can be shot, and falls in gold. Then it is worth what any bat is, but with Rush Blaster on, where it gives the 30,000 too, as in Metal Slug 6. It comes once each time the part starts.
- A shot near any of the bats that follow a soldier gave 100 points with the bat unharmed: they have a box around them that only tells them of shots. It gives nothing now.
- Measured with no window: touched by the first player, by the second one and from a tank, shot with Rush Blaster on and off, killed by fire, and going away and back after touching it. Not played yet.

### Madoka Aikawa

- Asked by the player: Rumi's sister, in the editor, with the colors that the sheet of the prisoners has for her. She walks, falls and drops things as Rumi, what she gives is chosen in the same way, and the end of the mission has her picture and her 30,000 for each time she was met.
- Measured with no window: next to Rumi, with who touched each one, and the count at the end with three of them for one player and one for each of two. Not played yet.

### The turning back of the scores no longer goes out of the game's picture

- Seen by the player: in HIGH SCORES, and in the final result, the two drawings that turn behind went out at both sides, over the picture around the game's. They are two faces of a cube, and seen by its edge it is wider than the game's picture, by 33 pixels at each side. What goes past the picture was only cut while a menu was putting itself together. Now it is always cut, in every menu.
- Measured, with the window hidden at 2560 by 1440: at six moments of the turn in HIGH SCORES and two in the final result, the sides are the player's picture, pixel for pixel, where before the drawings covered it. The cards, the options, the modes, the prisoners and the pause have lost nothing. Not played yet.

### A new pause

- Asked by the player, as the pause was a plain window next to the other menus. Now two frames of metal come in from the sides and meet with sparks, a plate with PAUSE lands over them, and the game is seen around, darker. It closes the same way in an eighth of a second, with the game already going on.
- At the left, `CONTINUE`, `OPTIONS` and `BASE CAMP` on Base Camp's own buttons, with a line on what each does. `BASE CAMP` now asks first, `STAY` or `LEAVE`, as leaving loses the score and the prisoners freed in the mission and it was one press away from `Continue`.
- At the right, where one is: mission and part, all of the part as a small map with a mark for each player on it, the mission's prisoners as the corner's icon, lit those found, with a light on them those freed in this very mission and dark the rest, and what each button does, as they are set now and for the pad or the keyboard, whichever was touched last.
- Its picture, `art/sprites/pause menu.png`, is made once from the player's own: the frames and the bricks of `game mode.png`, the plate of `cards.png` and its letters from `prisoners menu.png` and `cards.png`, with a U made of an O and an N. It is 640 by 448, see-through where the game shows, and theirs to paint over.
- With `Menu animations` off it is there at once. With no window of the port, as in the tests by its port, it stays the window of before, with the question.
- Measured, with the window hidden, in pictures at 2560 by 1440, 1920 by 1080 and 640 by 448: as it comes, as the options open over it, as it asks, as it goes and back to Base Camp; a wide part, a tall one, one of the Dungeon and one under water; with keys, with a pad, without two weapons, with two players and with the animations off; going on by CONTINUE, by BACK and by Start, with the soldier not jumping while the button is still held; and three games of 1,600 pictures opening and closing it at random, with no error. Played by the player the same day, who liked it.

### The bombs under water are others

- Asked by the player: on going in the water whatever bombs one carries, grenades, fire bombs or stones, are put aside, and what there is to throw are the water's, with a number of their own. On coming out one's own are there again, the same kind and as many. Before, the grenades and the fire bombs flew as the water's and were spent from the same number, and the stones were stones there too.
- The first time in a mission there are as many as a life starts with, 10, or 5 for Walter with the soldiers' abilities, and on going back in as many as were left. Any bombs found there, `BOMB`, `FIRE`, a stone or a crate, are more of them. Dying there starts both anew, as anywhere.
- Each player has their own, and a saved state brings them.
- Measured in the log and in pictures: 10 fire bombs in, 5 of the water's, three thrown, 10 fire bombs out, and in again with 2; the same with stones; with two players, each with their own; after dying there; and after loading a state saved there. Played by the player the same day, who liked it.

### A larger test room for vehicles and weapons, and one under water

- For whoever tests: `WEAPONS AND VEHICLES`, in Go to of the test menu, is now in Mission 1 part 1, three times as wide as before and flat, asked by the player for room to choose. From where one comes in: the nine weapons, the grenades, the fire bombs and the stones; on the terrace, up the stairs with a jump, the five big weapons and the jar of diet pills; the normal tank, the red one, the Black Hound, the Slug Gunner, the Slug Flyer and, new there, the Slug Copter, about 110 pixels apart; and at the far end, where nobody has to go by, eight foods, what it takes to get fat.
- The weapons hang in the air at the height of a jump: walking under them takes nothing, and a jump takes only the one jumped at. Before they lay 8 pixels apart, and one took them all. What is taken, or lost, comes back 5 seconds later.
- `ENEMIES AT ONCE` is in that room's menu too, at 0 to begin with, to have something to shoot at.
- `UNDER WATER` is a new room, in the first of the two levels under water, for the submarine, which only goes there: two of them, one for each player, and all the weapons in the water around.
- They have the same things in every game mode. What a mode leaves out, as the big weapons or the Slug Gunner's second jump in ORIGINAL, does not work there either.
- Measured, with no window, in pictures: each vehicle and the submarine got in, fired from and left; a weapon, a big one and the stones taken one at a time; a weapon, the jar and a tank back after those 5 seconds; the stairs; the eight foods, each eaten once, and fat with the eighth, and thin with the jar; two players in both rooms; going from one room to another and to a mission; and five games of 5,000 to 9,000 pictures with buttons at random, with no error. Played by the player the same day, who said that it is much better for testing everything.

### The Slug Gunner fires with the heavy machine gun's sound

- Asked by the player, only for this vehicle: its gun sounds as the heavy machine gun in place of the GBA's sound for all the vehicles. Once for all the bullets of a press, and again every half a second while it goes on.
- It is what the arcade has: that very file is in the player's clip of Metal Slug 5, 25 times, each 0.47 seconds after the last while they fire. In `sounds.ini` it is `walker fires`, and it goes with `arcade_sounds`.
- Measured in the log of the sounds: one for a press, one every 14 steps firing without a stop, and the red tank with its own as before. Played by the player the same day, in the new room.

## 2026-12-27

### The Slug Gunner's second jump, with its flame

- For whoever plays: in the walker, keep the jump button held and at the top of the jump a flame comes out of its back and takes it up again, as in the arcade. It goes 134 pixels up in place of 59. Letting go of the button ends the push at once, so how high it goes is up to you: with a third of the push, 93. One a jump: its feet have to touch the ground for the next one. It works going ahead, back and straight up, with the cannon fired in the air, and for either player's walker.
- Why: the player asked for it, with a clip of Metal Slug 5.
- The game had it all along: its code has a second jump for the walker, whole, with its own sound, that nothing ever asks for (read from the ROM). Its numbers are the arcade's, step by step, in the three jumps of the clip, and its sound is the one heard there. What was missing is who starts it, which is now the button still held on the last step that it would rise, and the flame's picture. In the clip the jumps end against the top of the screen, so the full height comes from those numbers and was not seen in the arcade.
- The flame is the sheet's, three pictures by turns. The sheet only has it straight; leaning, as the walker goes ahead, it is cut from the clip into `art/sprites/vehiculos/slug gunner llama.png`, which can be painted over.
- Its legs in the air are now the arcade's in every step, also in a common jump: the game works out which picture goes with each moment and gets the sum wrong twice. Until now I had them by eye.
- The jump goes with the arcade's tanks (`arcade_tanks`), so ORIGINAL has not got it. The flame and the legs go with `Slug effects`: with that off it still jumps, with no flame.
- Measured, with no window: the height, with the button held, let go at three moments and with the cannon; both players; saved and loaded in the middle of the push; the flame and the legs beside the clip's; the same on the way a window goes, at 180 pictures a second. Played on 2026-12-28 by the player, who said that it works very well.

### Rumi and Hyakutaro in the editor, with their 30,000

- For whoever plays: Rumi and Hyakutaro are worth 30,000 each at the mission's end, with the vehicle's jingle, their picture in the window and YOUR GREAT, after the vehicle's and before the prisoners'. They are not counted as prisoners, but each has an icon in the corner until the count. Rumi's is for touching her with something left on her back: shot until she is empty she only salutes, and there is no bonus. Hyakutaro's is for freeing him. Shots at Rumi give no points.
- Dying loses them, as it does the prisoners. That is what I take from the arcade having their icon in the same row; the player's page does not say it.
- For the editor: both are in the list, `Rumi Aikawa` and `Hyakutaro Ichimonji`. Rumi walks the way she looks and what she gives is chosen, 3 of it to begin with. Hyakutaro is a tied prisoner until he is free, and then stays and fights with his balls of light. Any old prisoner, hanging, on a post or in a hidden place, the game's own too, can also be him, by choosing him in what they give. Neither was put in any level: Rumi is where she was, on the bridge of Mission 5.
- Why: the player's wish, as the game has both whole and only one of them in one place.
- Measured, with no window: both placed on the ground, hanging, in a hidden place and in place of what a prisoner of the game gives; touched, shot and freed; the end of a mission with either one, with both, with a vehicle, with prisoners and with two players; lost by dying; the editor's page, on copies of the player's files. Not played yet.

### Rumi walks as in the arcade

- She went by leaps, the player's mark on the bridge. The arcade moves her by leaps too, each with a foot that stays where it is, but by twice as many: the game has every second picture and moves her by two at once, up to 12 pixels. On top of that the pictures between two steps (`Smooth motion`) went on past each leap and came back.
- Now her 16 pictures go one by one, each when and where the player's clip of Metal Slug X has it, with what she carries and without, and nothing is added between two of her leaps. Where she is for the game, and how fast she goes, is as before: her picture is up to 7 pixels ahead of it.
- Measured from the mark itself at 180 pictures a second: each picture stays in one place of the level, and the places are those of the clip. Not played yet.

### The soldiers of the bridge of Mission 5 no longer come in walking on air

- In part 17, the fight that stops the camera halfway sends its soldiers from the right, where the bridge has a gap that the GBA never showed. The player's mark. The view now stops there where the bridge ends, 22 pixels further to the left than it was, so they come in on the wood. The fight is the same.
- Measured from the mark: the view ends at the bridge's last column, and the soldiers come in walking on it. Of all the fights of the game it is the only one whose soldiers came in over a gap (looked for in all the levels). Not played yet.

### Only who beats the boss does the victory pose

- With two players both saluted at the mission's end. Now only the one whose shot killed the boss does, and the other one stays standing, with what each one does by themselves when nothing happens, as Walter drinking or Tyra stretching, asked by the player. If the one who killed it is dead or out of the game by then, the other one salutes, only from the code. I found no trace of this having been done before.
- Measured with the bosses of Missions 2 and 4, killed by the first one and by the second one, with the other one's gestures seen through the count of prisoners, and with one player, who salutes as always. Those of Missions 1, 3 and 5 go by the same code and were not killed in the test. Not played yet.

### The prisoners have a screen of their own

Base Camp's PRISONER opens the player's own screen, with the back that they drew, `prisoners menu.png`, in place of the game's list of names.

- For whoever plays: a tab for each mission and the Dungeon, with how many are saved, changed with L and R. At the left everybody of that mission, each with a portrait: the old ones in the nine poses of the cards, the recruits in eight of theirs, with the same white outline and the cards' camouflage behind. Under them the chosen one's name, rank and number. At the right the very place where they are, tied, on their post or hanging, and under it the whole part with a dot for each one saved there. With A that map fills the screen: the directions move it and L and R go to the next one saved in that part. Those not saved yet are dark, with no name and the place covered, and only say which mission and part to look in. It puts itself together and leaves as the other menus.
- Why: the player asked for it, "un visor tipo editor de mapa", and chose this from a drawing of it.
- The game's list comes back if `build/prisoners_menu.bin` is not there. The saved game is only read.
- Checked, measured and not played: all of the 100 places drawn and looked at one by one, from the levels' own records; the screen in windows of 2560x1440, 1920x1080, 1280x896, 960x672 and 640x448 and with no window; every step of coming in, changing of mission, the large map and leaving; levels taller than wide, and those who hang; five games of 1,700 to 2,200 frames with buttons at random, with no error; a picture takes 0.4 ms on average and 4 at most. OPTION and CARD as before.
- Found on the way, read from the ROM and seen in the test room: Rumi is only on the bridge of Mission 5, part 17, near its end, once the soldiers there are gone, and Hyakutaro is whole in the game, following and throwing his ball at the enemies, but no prisoner of any level is him. What came of that is above.

Not played yet.

### A button of one's own for the bug marks, and two options less

- CONTROLS has `Bug report`, asked by the player: which key and which button of the pad mark a bug, F9 and R3 as it comes. It takes any that nothing else uses, F9 to F12 among them; on one that something has, it sounds the no and goes on waiting. If it is the one of the attacks' marks, the two swap. If jump, fire or any other takes the button of a mark, the mark goes to one that is free, or to none if the pad has no other left. `Default controls` gives both back.
  With the button on L1 or R1, going from tab to tab in the options marks nothing. It is saved in `settings.ini`, in `[debug]`, and changes at once.
- `Tank on the steps` and `Game fixes` are out of GAMEPLAY, by the player's word: without them there are places that cannot be got past, so they are always on. Their lines are out of `settings.ini` too.
- `Two players` is no longer called a test.
- Measured, with the window hidden and a keyboard and a pad made for the test: a new key and a new button taken, and refused when in use; swapped with the attacks'; the mark that gives way to jump; the defaults back; a mark opened and closed with the new button, and none while the options wait for one or change tabs. Three games of 2,000 pictures with keys, buttons and the cursor at random over those rows ended well. Not played yet.

### The menus' plates are heard, and Start goes past the logos

- The three sounds the player left for the menus that put themselves together. `al impactar la transicion` as the first plates of a screen meet, once for each screen: File Select, Base Camp, Soldier Select, the map, a mission's picture, the options, GAME MODE, CARDS and HIGH SCORES. `al despedir la transision` as one goes away. `impacto del titulo` only in the title, as the player asked, as its metal lands with the flash. In HIGH SCORES and File Select, which have no two plates that meet, it is their title that lands.
- They go with `Menu animations`: with that off, none is heard. In `sounds.ini` they are `title hits`, `menu hits` and `menu leaves`, and `[volumes]` there makes any of them louder or quieter.
- Start, during the logos at the start, goes to the title, asked by the player. The game has this in its versions for other regions, by its code, and not in the European one. The title begins to come in a third of a second later, in place of up to nine and a half.
- Measured, with the window hidden: Start pressed at 20 moments of the logos, from the second picture of the game to the last fade, reaches the title each time, whole and with its music, and a second Start goes on to File Select. In the log, each screen has one sound as it comes and one as it goes, also with the options and GAME MODE opened from the pause. In the game's sound as recorded, the plates are at 2,050 against 840 to 2,300 of what else is heard then, under the voice that says the mission, at 2,600, and the title at 2,900; the highest peak is 9,086 of 32,767. Random buttons from the first picture in each of four games left it standing. Played by the player on 2026-12-27, who found all of it very good.

### The menus put themselves together

- Every menu now comes in piece by piece where it used to be there from one picture to the next, asked by the player, who liked how the cards moved. What is a plate in the pictures comes as a heavy plate: it slides in, hits the next one with a line of light and some sparks, the picture shakes a little, and then what is written comes in, row after row.
  - The title: its letters, their outline and `ADVANCE` come one after another and end in a flash, and a light crosses them now and then.
  - File Select, Base Camp, Soldier Select, the map, a mission's picture and Mission Failed, each its own way: Base Camp's wall closes from both sides and its buttons come one by one, each soldier comes from their side and the stamp falls on the one chosen, and the map's frame closes around it.
  - The options, GAME MODE, CARDS and HIGH SCORES come over the screen that was there, and on closing go away and leave it behind them. The cards are dealt one by one, and fall as the screen closes.
  - Also the smaller things: the band over the row chosen glides to the next one, the tabs slide, a value jumps as it changes, the rules of GAME MODE turn over on pointing at another mode, and the pause opens and closes.
- The buttons work from the first picture of a menu that opens, so nobody has to wait for it. The four screens of this port's take none for the 11 pictures, 0.18 seconds, that they take to close. The menus of the game itself leave during its own fade, which lasts what it did.
- `Menu animations`, in VIDEO, turns them off, and then all is as before.
- They are drawn over the game's picture at the window's resolution, so they move smoothly, and the pixel art is not touched. Without the player's pictures of a menu, only what it says moves.
- The options, GAME MODE, HIGH SCORES and the pause have the sounds of the game's menus as one moves, chooses and goes back. Most of that was silent.
- Fixed on the way: closing PRISONER in Base Camp showed its names out of place for two pictures. It was there before, also with the animations off.
- Measured, on the video card with its window hidden: each menu coming and going, picture by picture, at 960 by 672, with one player and with two in Soldier Select, and the options and Soldier Select also at 320 by 224. At 2560 by 1440, the player's screen, Base Camp is the same pixel by pixel when its pieces end in their places; at 1920 by 1080, where one of the game's pixels is not a whole number of the screen's, 1% of the screen changes at its edges in that one picture. Showing a picture takes 0.25 to 0.5 ms, and 3.2 at most, under a fifth of a picture's time. 2,200 pictures of random buttons in each of ten games, one of them without the player's pictures and one at 2560 by 1440, left it standing. The sounds were read in the log. Played by the player on 2026-12-27, who called it spectacular.

### The rules are all in GAME MODE, and GAMEPLAY has only the rest

- GAMEPLAY had 19 rows that the game's mode sets, which could not be changed there but in CUSTOM. They are gone from there, asked by the player, and its 7 rows left all do something. The first one, `Game mode`, says which one is on and opens GAME MODE, also from the pause of a level. BACK returns to the options.
- In GAME MODE, choosing `CUSTOM` goes into its rules: UP and DOWN go from one to the next, LEFT, RIGHT or OK change it, with what it does written under, and BACK returns to the modes. In `ORIGINAL` only the difficulty can be changed, as before, and `ARCADE` and `MS6-MS7` stay as they are.
- `Lives` and `Credits` have a line each, the two of the big weapons are one, `OFF`, `ON` or `X1.5`, and `Water paths`, which was only in the options, is there. A thin line parts the rules by what they are about.
- What was set stays: the names in `settings.ini` are the same.
- Measured, in the same way: pictures of both screens at 320 by 224, 960 by 672, 1920 by 1080 and 2560 by 1440; what is written in a copy of `settings.ini` after changing rules that are on or off, the lives and the difficulty of ORIGINAL, and after going from CUSTOM to another mode and back; and the way from GAMEPLAY and back, in Base Camp and in the pause. The player tried it with the menus above and found nothing wrong.

### Menus drawn at the screen's own resolution

- The small cards of the new screen keep all their pixels, and so does one as it comes to the front, turns over or stands there at any size. The player saw them lose pixels and go out of shape as they shrank, and asked for the game to use 1080p, 2K or 4K with the pixel art as it is. The game's picture is 320 by 224, where a card at half its size has room for a quarter of its pixels; now those are drawn over it at the window's own size, where on a screen of 1440 rows each of the canvas's pixels is 6 wide. Their names can be read in the rows. Nothing is smoothed or redrawn, and it goes by the window by itself, with nothing to set.
- The player's three new pictures, of 640 by 448, twice what a back had: OPTIONS and CARDS again, with a title that takes less, and GAME MODE, which had none. They show whole, in all their colors and not the GBA's.
- CARDS: the rows go up into the room that the title leaves, with cards 14% larger, and the one chosen is larger too. How many are found is under them. What a card says can take four lines, where 13 of the 100 lost their end after the third.
- OPTION, also from the pause, and MODES have room between their rows, asked by the player after seeing the cards. Their letters are the same ones at about three quarters of their size, and the one chosen has a band of light behind it. The options show seven rows, one more. In MODES the 16 rules, which touched one another and the frame, have room between them, and every other one has a faint band that leads from its name to what it is.
- The blueprints that turn behind HIGH SCORES and the final result keep all their lines as they get narrow.
- In a window under three times the game's picture, 960 by 672, the letters stay at their size, as smaller ones would smudge there, with six options and smaller cards.
- Only what those screens draw. In a level, what the game turns or makes larger, as explosions and shells, still is at the game's resolution.
- With a change that waits for a restart, the help of that option is no longer cut in the middle of a phrase.
- Measured, on the video card with its window hidden: pictures of the three screens in windows of 640 by 448, 960 by 672, 1920 by 1080, 2560 by 1440 and 3840 by 2160, not each one in all of them; the cards gliding, coming to the front and turning over; the options from the pause of a level; all three without the player's pictures; HIGH SCORES and the final result. Each tab of the options, a button being changed and going back to the level were seen before the new pictures, with the same code for the rows. A frame takes what it took: showing it goes from 0.24 ms to between 0.33 and 0.39, and the first time each screen opens takes 12 to 15 ms, under a frame. 240 random buttons in the cards and the modes left it standing. The player saw the cards before the new pictures and called them perfect; the rest is not played yet.

### The cards have a screen of their own

- CARD, in Base Camp, opens the player's new screen, `cards.png`, over all of it, as the options do, in place of the game's list of names, five at a time in half of the screen. The player asked for a place to look at the cards, as games have for their collectibles.
- All 100 are there with their pictures, in rows of five that glide as one goes down, with how many are found. The one chosen shows bigger at the right, with its name, what it says and whether it is on. Those not found are an empty card with a question mark and their number. L and R go three rows at a time.
- OK brings a card to the front, at twice its size, and LEFT and RIGHT turn it over to the next one found, with a light that goes over it now and then. There OK turns on and off the ones the game lets one turn, as before: `STEALTH`, `TYPE-R` and the like, eleven in all, and of the three that change the tank only one at a time.
- With a mode in which the cards do nothing, as ARCADE, those that would do something say `NOT IN USE`, and cannot be turned on or off there. Nothing changes in how cards are found: ARCADE and MS6-MS7 still give none.
- The pictures are the game's own, read from the ROM. The words are the game's too, with its spelling.
- Fixed on the way: closing MODES or RECORDS with BACK made the game's "no" sound, as its list, behind, got that same button.
- Measured, with no window: in Base Camp from a copy of the player's file, which has all 100, and from one with 67, by the buttons of the keyboard, an Xbox pad and a PlayStation one. Turning on `BLACK HOUND` and then `TYPE-R` leaves the bits of the file as the game's code, read from the ROM, would: only the last one on. 650 random buttons in each of four games left it standing and no card gained or lost. Opening it the first time takes 4 ms, and then a frame takes what Base Camp's does. The sound of closing was heard in the log with the cards' screen before the fix, and with none of the three after it. Not played yet.

## 2026-12-26

### Tyra raises her gun with no fire at its end

- Looking up with any weapon of both hands, Tyra showed the flash of a shot for a moment with nobody firing, from the player's two marks. The first picture of raising the gun, which all those weapons share, was the wrong one of her sheet: the heavy machine gun's shot on its way up in place of the same pose with no fire.
- It was the only one: each picture of hers and of Walter's, in all their animations, was compared with the frame of the game it stands for, looking for fire where the game has none.
- Measured, with no window: the player's two marks again, with their buttons, had the flash for a step before and have none now. Tyra with the pistol and 13 other weapons, both Walters and fat Tyra raise theirs with none, and the heavy machine gun fired on its way up still has its own. Not played yet.

### No slow motion after changing the game's mode, nor after any stall

- Changing the mode, or any option, no longer slows the game down, from the player's mark. Two things added up. Each rule of a mode was written to `settings.ini` by itself, in its two copies: about 50 times in one frame, which stopped the picture for up to a tenth of a second. And on a screen faster than 90 Hz, each of the 32 frames after a slow one waited as long as that one had taken, so the game went in slow motion for over a second.
- The second one was there in any part of the game, not only in the menus: whatever made one frame slow, as Windows doing something else, was followed by that second of slow motion. Now only that frame is late.
- Also, where showing a picture takes longer than a refresh of the screen, as with the PC very busy, the game stayed at 45 frames a second and never caught up. Now it does.
- The options are saved in the background, all that changed at once, and what is left is written before the game closes.
- Measured, with no window, at 180 Hz: the player's four changes of mode, by the buttons of their session, lost 1.8 seconds before and nothing now, and nothing either at 60 and 144 Hz. With one frame made 90 ms slow on purpose, 1.34 seconds lost before and 0.09 now. With four games at once at 1920 by 1080, 1.6 seconds lost in about 6 before and 0.2 now. The files saved are the same, byte for byte, also closing the game right after a change. 20 seconds of the player's Mission 1 go as evenly as before. Not played yet.

### The soldiers' hand grenade has its own sound as it goes off

- The player's new file, `impacto granada soldado.wav`, plays as a soldier's hand grenade goes off, in place of the one it shared with the shells and missiles of the enemies. The mines, the rolling bomb and the rockets of the soldiers, the bazooka's and the mortar's keep that one. It is `soldier grenade hits` in `sounds.ini`.
- It is a little quieter than the shells', as the two files are between them.
- Measured in the test room: the 25 grenades of one run and the 7 of another had it, and none of the others. How it sounds was not listened to.

## 2026-12-24

### The Sarubia's engine stops as it brakes

- The sound of the Sarubia's tracks is cut as soon as it starts to brake, to turn or to die, from the player's mark. Before, it went on for about 3 seconds more, with the tank standing still.
- It came with the game: the tanks' engine is one sound of 4.8 seconds, which the Girida-O and the Melty Honey stop as they brake and the Sarubia never does. With two tanks on their way, it goes on until the last one stops.
- It is one of the `Game fixes` of the options, so it is there with the arcade's sounds and with the game's own.
- Measured, with no window, on the player's mark: the engine ends one step after the tank starts to brake, where it went on for 100 steps more. Also with one that dies on its way, with two at once, and with the fix off, which is as before. Not played yet.

### Marine Diver plays in the two levels under water

- The player's file, `04. Marine Diver.mp3`, Metal Slug 3's music for its own way under the sea, plays in the two levels under water, Mission 3 part 6 and Mission 4 part 5. The game has there the song of its caves, which goes on playing in the caves, and at the shore of Mission 4.
- That shore and the water have the same song of the game's, which goes on from one to the other, so there the caves' music goes out in half a second as the picture goes dark, and Marine Diver starts as the water comes in.
- It goes round by itself, every 70.7 seconds, at a place where the file is the same sample for sample, and plays at 42%, as nearly all the others. It is song 18 of `music.ini`: with no file there, the caves' plays, as before.
- Measured, with no window: going into the water of both missions and out of it, a pause, and a state saved and loaded in the water. In the sound that comes out, what plays is the file, at its 42%, with no jump as one goes out and the other comes in. Not played yet.

### Enemies come in from outside of the view, also on the way back

- The player saw some of the game's own enemies come out of nowhere in the view, more so when going back over a part. Flying a soldier over the 43 parts of the five missions that have anything in them, right and back and up and down, and noting how much of each one is in the view
  the first time it is drawn, 12 pixels or more came out at once 642 times (measured). There were two causes:
  - Nearly all that the levels have on the map counts in a group, mostly for the level's script to know if it is still there. Those kept the GBA's limits for appearing, 8 pixels past the side of the wide view, less than half of a soldier. And where the view is held by the end of a zone, as on
    the way back, that was up to 70 pixels inside of it. They kept them for one fight, in Mission 3 part 9, that waits for a mortar soldier who would be out of reach. Going over all the fights in the ROM, that is the only one.
  - What each fight brings is placed just past the GBA's picture: tanks, planes, helicopters, natives, prisoners.
- Now those of the map appear 40 pixels past the view, and by the floor they stand on when the view comes down, and that mortar soldier alone keeps a shorter limit. What a fight brings and cannot start further out comes in from the side it was on, by its picture: the first tank of Mission 1 rolls in, the blue
  planes fly in, the natives of the ruins drop in. Prisoners come from above, as others do in the game.
- After it, 113 times, and 97 of those are not that: divers out of the water, soldiers at a window or behind a door, bats out of their hole, falling pieces. The rest are a few pixels over the 12, or the flight's own leaps. Of 718 that were seen before, 8 were not: a gate that is open by a rule of this port, and enemies that the flight itself took away.
- An enemy may start to move a little sooner than before, as it is there some 32 pixels sooner.
- Checked with no window: all the fights of the missions end, flying through them, walking, or with the player's plane in the air battle, and Allen's from one of the player's own moments; with two players in four parts; saving in the middle of the tank's coming in and going on is the same, step by step, as loading that
  and going on; and in the path of a real window, where walking into Mission 1 each one shows its first 1 to 3 pixels. It takes the same time to run. In the Dungeon's 50 parts, only 2 came out by 12 pixels or more, 12 and 18, and none got lost. Not played yet.

### Two players: bosses and enemies go for both, and each keeps to the one it chose

- The player felt that the second one was left alone, and that enemies seemed not to know whom to go for. Both were true, and measured. The game was written for two and left half done:
  - The two tanks of Mission 2, the train and the plane look up where both soldiers are, and then go by the first one alone, even with it out of the game. With the two of them at the ends of the train, all three beams measured fell on the first one.
  - Common enemies asked again and again who was nearer. With two about as far, they turned from one to the other: in the room of Mission 1's boss a common soldier changed its mind on 566 of some 1,050 steps, and in the plane's room on 2,669 of 3,274.
  - Some chose one at random to fire at, and then turned to the nearer one.
  - Enemies went on shooting at the first one as it lay dead, with the second one alive beside it, and not the other way around.
  - Of what this port added, the shells of Mission 1's tank at the soldier and the final boss's rounds of balls only looked at the first one.
- Now each enemy has one that it goes for and keeps to it, in all it does:
  - The nearer one as it starts, where being on another floor counts as being far. With both about as near, the one with fewer enemies on it.
  - It changes at once for one who gets right next to it with its own far away, after a moment for one much nearer, and after 4 seconds to even them out. And at once when its own dies, goes out or is left out of the view.
  - A boss goes for each one by turns, after 2.5 seconds at least, and changes as it goes from one thing to another, so not while it aims. Allen goes by the rule of the common ones, as his is a fight of knives.
- With one player nothing changes: the memory of the game is the same bit by bit with this on and off, after 400 steps against the train and in Mission 1 part 1.
- Measured with no window, holding the two soldiers apart, before and after with the same start: the train's beam goes 2, 1, 2, 1. The first boss's tank looked at the first one on 802 steps and at the second one on 14, and now on 331 and 258. Common soldiers changed their mind on 2,669 steps in the plane's room and now on 12. One of the two dying, the second one of them only, a state saved and loaded, and the water's mines too. Not played: whether it feels right is for the player to say.

### The player's marks of the evening

- Mission 4's boss: its two guns no longer go on past the middle as they close in. They end firing straight down, with the gap between them to stand in, as there was no way to be safe from shots across. They still fire twice as often as in the game. This takes back a part of the entry on that boss below, which came from misreading an earlier mark. In `arcade_difficulty.ini`, `closing_further = 0`.
- Coins under water: the submarine and who swims reach them further down and to the sides, as they float where the hull does not get to.
- The submarine on the surface, at the shore after the water of Mission 3: it sits 16 pixels lower, with its foam inside the water.
- The submarine no longer gets stuck in the corner of Mission 4 part 5. Resting on the rock below the water's limit, the push down each step undid the way to a side. This goes for all that moves by the rock drawn.
- The bomb under water keeps its own picture until it explodes. For a step it was the common grenade.
- The red tank with its own card and its own speed in the original game's mode: it was so already. With `Mode` in ORIGINAL it is red only with its card, has the game's speeds and its gun goes the game's way. The mark was made in CUSTOM, which goes by the row `Arcade tanks`.
- Measured with no window from the marks' own states, but for the feel of each. Both roads under water go from end to end, swimming and in the submarine. Not played.

### A real way out to the submarine in Mission 3 part 1

- The low cave of Mission 3 part 1, which leads to the shore with the submarine, ended in a wall, and one left by walking into it. The player painted it open, going on to the right, and now it is so: the floor, the ceiling and the camera go on for as far as the picture does, some 200 pixels, and the way out is at its end, off the side of the screen as the others. Whoever comes back from the shore walks in by there.
- The picture is painted with the game's own colors, and that level has the player's: what is new in it takes the same change, so it matches. This goes for any level painted on what the tools export.
- With `Water paths` off, as in the original game's mode, the wall is there again, drawn and solid.
- Measured with no window: walking out, alone and with two players, coming back, jumping and firing there, a state saved and loaded, one from before the change, and the roads off. The rest of the level's map is the same tile by tile, and the other nine painted levels come out the same byte by byte. Not played.

### Natives who attack, and the water's own enemies in the editor

- The natives of Mission 3 and the Dungeon are no longer so easy to leave behind, the player's bug mark of a ledge full of them. With `Arcade enemies`:
  - They attack from anywhere the view shows. The game only let them inside the GBA's picture, so the ones at the sides of the wider view stood there with their arms down for good. One that waits half out of the view comes in.
  - One with an axe runs at the soldier when its time comes, and strikes from near. Before, it struck the air from 55 pixels away and then waited for up to five seconds. If it cannot get there in two seconds it stops and tries again soon.
  - One on a ledge over the soldier goes to its end and drops, after one to two and a half seconds, if there is ground to land on. Before, it hopped on the spot over whoever stood under it. None goes into a pit.
  - One that hops and gets nowhere, against a wall, stops and attacks.
  - Their life, their torches, how they guard in the air and how they die are as they were. With `Arcade enemies` off they do exactly what the game has them do.
- In the editor, the game's own mines, squids and loose rocks of the two levels under water (Mission 3 part 6 and Mission 4 part 5) can be dragged somewhere else, or taken out with `Sacarlo`, the Delete key or a right click, and `Dejarlo como en el juego` puts one back. One that was moved has a blue mark, and one taken out is seen faint with a cross. With the game open from the editor it moves there at once. Undo and redo work as for the player's own.
- The rest of the game's own enemies stay as they are, as the player asked: they share their counts with the fights, so one put next to a fight could keep it from ever ending.
- Measured with no window. The natives: the moment of the mark and eleven more places of Mission 3 and the Dungeon, with a soldier standing still; the three fights that have natives, to their end, with none left where it cannot be reached; two players; a state saved and loaded, the same step by step; `Arcade enemies` off, the same step by step as without the change; and the windowed path. The editor: its page with the mouse on copies of the files, and in the game each kind moved, taken out, put back while it was open, a moved rock broken that stays broken on coming back, both levels, and nothing moved with `Arcade enemies` off. Not played.

### Two enemies for the roads under water, the Mini-Sub 88 and the U25U, and sea mines as the arcade's

- Two submarines of Metal Slug 3 that this game did not have, with their own pictures and the player's sounds, made from three clips of the arcade that the player recorded. No level has them yet: they are in the editor, `Del agua`, to be placed where the player wants. They come with `Arcade enemies`.
- The Mini-Sub 88 stays some 130 pixels ahead of the soldier, going up and down with them, and lets go of three torpedoes one after the other. Each one sinks for a second, goes up or down once to the height the soldier is at, and then ahead, faster and faster. After a volley or two it goes past the soldier and turns around. It takes 110 of damage: 11 bullets of the pistol or of the Slug Mariner's gun, or one torpedo.
- The U25U is the large one, slow. It opens the hatch behind its bow and throws four balls, in one of two ways: spread in a row, waiting, and then all of them up or all of them down at once, to where the soldier is; or one by one over the soldier, each stopping there before it goes. It takes 900, turns red as it is hit, attacks more often once it has under 60% of that left, and breaks in two. In the clip its first attack of each kind has five balls and the rest four; here they are always four, as the player described it.
- The U25U is solid, the player's word: nobody goes through it, swimming or in the Slug Mariner, from any side. It stops at who is in its way and goes somewhere else, so it neither runs over nor drags anyone. Where it fills the way, as in the well of Mission 4 and near the end of Mission 3's water, it has to be broken to go on; where there is room over or under it, one can still go by. The Mini-Sub 88, which goes past the soldier by itself, is not. Measured with no window at the places where the player has put them: from both sides, from above and from below, looking both ways, with the Slug Mariner, with two players, with a state saved and loaded, and going by once it is broken. Not played.
- Sea mines: with `Arcade enemies` a mine goes after whoever is within 170 pixels, again and again, about 40 pixels each time, and two bullets of the pistol are enough, where the game's took ten, made five short moves and blew up by itself. They go along the rock as it is drawn: the game's map stopped them, or blew them up, against walls that nobody sees.
- Fixed with it: a mine going right or up never finished stopping, in the game too, so it stayed there for good.
- Sounds, all the player's: the torpedo as it leaves and as it hits, the Mini-Sub as it breaks, the balls, and the U25U as it splits and as its halves blow up. The Slug Mariner has one of its own, now and then, as it sets off or turns back. Two of them, the torpedo's launch and the end of the U25U, could not be heard apart in the clip, so they are where their names say.
- The doll that the U25U lets go of in the arcade is left out, at the player's word.
- Measured with no window: their ways, their attacks and their ends beside the clip, step by step; hits by a swimmer's bullets and by the Slug Mariner's gun and torpedoes until both broke; a soldier hit and killed; two players; three Mini-Subs at once, which keep apart; a state saved and loaded in the middle of each; the windowed path; and both placed with the editor. With `Arcade enemies` off the mines are the game's. Not played.

### The editor: how many a thing gives, and only what is really there

- What a prisoner, a hidden place or a crate gives can come in any number up to 8, of the player's own and of the game's: `Cuántos da`. A hidden place of the game's has that number of its own, 1 in all of them but the bananas of Mission 3 part 0, which are 3, and the map shows it, `×3`, on whatever is put in their place too. A hidden prisoner comes out so many times, each with its own.
- The Melty Honey that the map showed at the start of Mission 2 is in the game, but it only comes for who goes back there with two fights won, so nobody saw it. The map says so over it, and its panel has a button to play right there with those two won. The other one of its kind, the way out of Mission 3 part 9, says it too.
- The Sarubia, the Melty Honey and the soldier in a corner of Mission 4 part 1 are gone from the map: they are what is left in the ROM of a fight that nothing starts. The Dungeon's part 49 also showed crates of the game's demos.
- Measured with no window: each kind of giver broken or freed in the game, with 2 to 8 of what it gives, counted on the floor; the tank there with two fights won and not with none or one, also walking back to it from where the second one ends. Not played.

### The game starts at once: the pictures and the sounds are only made ready when they change

- `play_320x224.cmd` took 33 seconds before opening the game, as each time it ran the 47 tools that turn the pictures, the sounds and the music into what the game reads, one after the other. Now `tools/prepare.py` looks at what changed and runs only that: with nothing new it is 0.2 seconds, and the game itself opens in 0.9.
- Working on the art is as before: save a picture, a sound or a line of `palettes.txt`, start the game, and it is there. A sheet of one enemy takes 1 to 3 seconds. It says what it makes and for which file.
- The first time, as someone with their own ROM will have it, it makes everything once, four things at a time: about 25 seconds, and 61 with the 18 songs of the soundtrack. Closing the window in the middle loses nothing of what was done. With no Python on the PC the game starts with what is ready.
- `prepare_all.cmd` makes everything again, for when something looks wrong. `tools/build.py` and the editor go by the same tool: a build with nothing new takes 0.8 seconds, where it took 57.
- Four of the tools are quicker by themselves: the common soldier's from 5.6 seconds to 1.9, the Black Hound's from 27 to 7 with others beside it.
- Measured: the 88 files it makes are the same, byte by byte, as before all this. Tried too: a file saved with nothing new, one changed, one that was not there, one that was made and is gone, a tool changed, a tool that fails, the first time cut in the middle, and the start script with the PATH of a double click, with no Python, and with no Python and nothing ready. Played: the player started it that day and found the difference plain.

### Mission 4's boss: a pass with nowhere to stand, faster shots, a closing attack that crosses the middle, and a missile that explodes

- With the arcade's difficulty, all that its guns fire flies 25% faster, and the attack that aims one gun at the soldier fires seven shots each time, 8 steps apart, where it fired four, 12 apart. The player asked for at least 1.2 times as fast and 1.5 times as many. The sweep from side to side has two shots between each two volleys, where it had one.
- In its second half its two guns close in from the sides. They ended firing straight down, with nothing in the 144 pixels between them, which is where one stood. Now they go on past the middle, one across the other, for two aims more, and fire twice as often. (Taken back the same day, the crossing alone: see "The player's marks of the evening".) The left one's ends at about x 243, just past where CREDITS starts (x 232), and the right one's at 154.
- Its flight from one side of the room to the other, the player's mark "de punta a punta". Both guns fired at once, 47 pixels from one column of bullets to the next, and as the guns are three of those apart the second one's columns fell on the first one's: whoever stood between two was safe for all of the pass. Now each gun fires every 32 pixels, the second one halfway between the first one's, so one falls every 16.
- And it goes on further: each gun fires up to a tenth of the screen from the end, where both stopped as the first one was a fifth from it. Flying to the right the last column is at x 271 to 287 of 320, where it was at 239 to 273. What is left is the corner, against the side. All of it is in `arcade_difficulty.ini`, `[boss4]`: `pass_every` takes the place of `pass_faster`, and `pass_free`.
- The missile it drops blows up with the largest explosion where it breaks, in place of only coming apart. It is a picture: what hurts is what hurt before (from reading the code).
- Measured with no window, from the player's three marks with their own buttons: seven shots 8 steps apart, up to 19 bullets in the air as it closes in, the guns back to straight down before the missile, and the explosion in pictures. With the arcade's difficulty off the attacks go as before.
- Measured too: the pass in both directions, column by column, and a soldier standing still at six places of it: hit at the five in the way, and not at the one in the corner. With the game's own rhythm, one of the two places tried was left alone.

### The count of prisoners stays inside its window

- The window, the prisoner, the numbers and the names go where Metal Slug X has them, measured pixel by pixel in the player's video (`sonidos/02.mp4`). Its `x10000` went over the window's side. The numbers are yellow and the names thinner, as there, and each prisoner of the corner flies to the number as it is counted.
- With one player the window is at the left, as in the video, and no longer in the middle. The gauge under it goes away meanwhile. With two, the credits go in one line under the windows, as in two they touched them.
- Measured with no window, in pictures: one player next to the video, and two with 14 prisoners each.

### Under water: the rock blinks and explodes, and its creatures are in the editor

- The loose rocks blink red as they are shot, as a vehicle does, and break with an explosion, in place of going away at once. They are the water's blue explosions, until there is a sheet of rocks breaking.
- The level editor has a group of its own for the water: the squid, the sea mine and the loose rock, by the wiki's names. They come from nearer than the rest, as the game takes them away 208 pixels to a side. The game's own rocks of Mission 3 are on the map too.
- A mine placed inside the rock blows up at once, which is the game's rule.
- Checked with no window: the rock hit and broken in pictures, the page of the editor in a browser on copies of the files, and the three of them placed by hand, coming, beaten and broken.
- Fixed, the player's bug mark: pressing buttons as the submarine comes up moved it 2 pixels to a side and 7 up for a step. Measured from the mark, with the same buttons: it stays in its place.

### A helicopter seen from the front no longer shakes

- The player's bug mark in Mission 3. It is so in the GBA's game too: over the soldier it hovers by less than a pixel, so its picture went one up and down every four steps. The pictures between steps, at 180 Hz, made it two. Now it stays at its pixel until it is clearly past it, and nothing that moves a single pixel and stops is moved ahead between steps.
- Measured with no window at 180 Hz, 330 pictures in a row from the mark: it does not move at all, where with the game's own pictures it goes up and down a pixel every 20 or so.

### Smaller ones

- Mission 5 starts with the voice that says it is the final mission, the player's `final mision start.wav`. Measured by the sounds asked for at its briefing.
- `1UP=2` has the dark shadow under it, as the ammo and the bombs.
- Mission 2's boss: the soldier who jumped around on the tank, which this port had added, is out (`grenadier = 0`, `[boss2]` of `arcade_difficulty.ini`). Measured over the first 11 seconds of the fight from the player's mark, with it on and off: with it on he comes in from above, and with it off nobody does.
- Checked besides: five random games of 5,000 frames each in Missions 2, 3 and 4 on the windowed path, with no window, end well.

### The Slug Flyer leaves its pilot in the ejection seat and ends as in Metal Slug 3

- Throwing the plane at the enemy with L, or losing it, sends its pilot straight up in the seat, as the Slug Copter does: the player's word, and their clip of 2026-12-22 (20.33) has it. Getting out on the ground is as it was, and so is the submarine. It goes with `Arcade enemies`, as the smoke and the canopy of that moment.
- Then it goes red, in place of the GBA's flat red blink, but for one step of every three, when it is itself with a light on one of its colors, from the darkest to the lightest and over again. The screen turns white for two steps, and it blows up in the large golden explosion, with two rows of eleven small ones: one goes back in an arc and the other falls. With no life left it does the same as it falls, and the seat leaves 14 steps before the end, with the canopy.
- Left to go off by itself, its gun stays behind and tumbles in the air, where the GBA only takes it away: up, slower and slower, and then down. The Slug Copter's goes the same way now, as its fall was by eye.
- The seat stops at the top of the view, as in that clip, and now it also sinks from there and lets go of its pilot 13 steps later, where it stayed against the edge until its time was over. That is the copter's too.
- Measured in the clip, picture by picture: the seat rises about 12 pixels a step, stops at the top, sinks 13 in the next 10 and is gone at about 18. Here it leaves at 14 a step, the copter's, and is gone 13 steps after it stops.
- Measured too: the way of the gun over 52 steps, within half a pixel, and which of its pictures on each one, the plane's nine colors and its dark one on each step, one by one, the white and the place of each small explosion. The last six of the row that falls are past the clip's edge, so they go on as the ones before. The large one starts a step later than in the clip.
- By choice, as that clip only has the plane left to go off: one with no life left has the same colors, and its seat leaves when the copter's does.
- Checked with no window: L in the plane and in the copter, both lost with no life left and the plane left before its end with the jump button, with Walter and with Tyra, two players leaving at once, each in a different one, with the way on by parachute, a state saved and loaded in the seat, the submarine and `Arcade enemies` off, which are as before, `Slug effects` off, where the plane keeps the GBA's flat red but has the rest, and four random games of 7,000 and 8,000 frames. L in the plane over the bridge was not tried. Not played.

### The Slug Copter gets in, is hit and is lost as in Metal Slug 3, and its rotor cuts soldiers to pieces

- Getting in it, a ball of light comes out in its middle, by turns with the whole copter lit, as its glass shuts and its rotor starts, in seven steps. A hit has it lit by turns, and safe, for 44 steps. With no life left it stops going ahead, sinks and gets redder and redder, with a brighter orange one step of every three, until the pilot goes straight up in an ejection seat, the screen turns white for two steps, and it blows up in a large golden explosion with a row of eight small ones to each side. Left to go off with L it ends the same way. All of that is measured in the player's clip of 2026-12-24 (11.32).
- The seat is the one in the player's full sheets of Walter and of Tyra, alone in its row under SLUG FLYER, which the player pointed out: it is the clip's, and goes at its place. The light is cut from the clip into `art/sprites/vehiculos/slug copter del video.png`, to be painted over. From the seat they fall and go on as they did.
- Its bomb always goes off in the normal small explosion, as in the clip, also on a vehicle, where it had the fire bomb's large one. It hurts the same.
- New: flying over an enemy soldier kills him as the knife does. On the ground he is cut to pieces, with the big blood, and in the air, as on a parachute, he bursts. It is 500 points each. On foot it is in the part after the air battle, where the copter gets to, and the parachutists are also in the battle itself. It is not only the rotor but all of it that kills: on a same floor the rotor goes over a soldier's head, so with the rotor alone one had to fly under the ground to reach him. A shield does not save who carries it. Prisoners are set free by the rotor, as by any blow, and vehicles are not hurt.
- Setting an old prisoner free with a shot or a blow gave 100 or 500 points, and a recruit none. Now neither does: a prisoner counts as it thanks you, as it was meant from the start. Seen with the rotor.
- The player's new sounds, for all the slugs: `slug recibe golpe` for a hit, `sonido cuando esta por explotar un slug o se lo tira` while one that is lost or left goes off, until it blows up, and `sonido al entrar a un slug` as one gets in, where the game has the sound of its jump. And `helicoptero despegue` as the copter's rotor starts.
- The copter's bomb falls with the sound of the R-Shobu's, once. It lands with the sound of the slug's cannon as it hits, `sonido cañon slug impacto`, by the player's word, in a line of its own in `sounds.ini`, `copter bomb hits`. Only the sound: the explosion is the normal small one.
- `OUT` over a copter that nobody is in is gone. An explosion that was playing as the picture went dark started again: it no longer does, for any explosion.
- The two white steps are left out with `Big shotgun flash` off in the options.
- By choice, not measured: the place of the sound of getting in, as it was not found in the clip, and how long the copter flies on with no life, which is the game's. Not done: in the arcade the pilot goes on flying with a jetpack after it.
- Measured with no window, in pictures beside the clip's: getting in, a hit, losing it and L, with Walter and with Tyra; soldiers run over on the ground, up to 3 in a pass, with a knife, a rifle, a bazooka and a shield, up and in front, one on a parachute, three kinds of prisoner and a Bradley; two players, each in one, to the air battle, and the copter lost there with the way on by parachute; the sounds of the tank, the walker, the plane and the submarine; saving and loading in the middle of the end; the option off; and four random games of 8,000 and 9,000 frames. Not played.

### The Slug Copter in the last mission, next to the plane

- On the bridge of Mission 5 there is now a Slug Copter next to the plane, also with one player, and whoever comes gets on the one they like. With two players each one has a different one, in place of the second plane there was. Whoever goes on in one has it in the air battle, and the other one the plane. If it is lost, the parachute and the way back to the bridge are as they were, and both are there again. It goes with `Tanks by mission` in the options, as it is a rule of the arcade modes: with that off the bridge is as before.
- It flies as in the player's two clips of Metal Slug 3: 4.95 pixels a step and less at an angle, leaning at once to where it goes and more a little later, 25 leanings in all, and going up and down a little when still. Its glass opens and shuts as someone gets in, and Walter or Tyra is seen inside, by the player's sheets of both.
- Its gun turns all the way around and gives five bullets a press, one every two steps, which grow and turn as they go. Its bomb comes out from under it, a bit ahead, and falls faster and faster. It goes off as the rocket launcher's, and hurts as the plane's missile, 200, both the player's word. The panel says BOMB and not MISSILE.
- With L it goes off by itself, blinking, and blows up as the plane does, and its gun is left tumbling in the air.
- Sounds: the player's `caida de bomba de helicoptero ni bien sale` as a bomb leaves, which is in the clip at its four drops, and the rocket launcher's hit as it lands. No sound of the rotor was found in the clip, so it has none.
- By eye or by choice, not measured: the box where it can be hit, how its lost gun falls, and how fast the rotor goes standing still. Planes are not hurt by its rotor. What it does to soldiers, the seat and the sound of its bomb's hit came later that day, above.
- An older mistake seen with it: whatever touched an Eaca-B gave 100 points more, or 500 with a blow, for a box around it that only tells it that someone fires at it. It no longer does.
- Measured with no window: getting on each one, alone and with two players, the way to the air battle and back to the bridge after the parachute, with Walter and with Tyra, the gun all around, the bomb on a plane, being hit, L, a state saved and loaded with a bomb in the air, the option off, and random games there. Not played.

### The jar of diet pills

- Whoever takes one while fat is thin again at once, and riding a slug gets off thin. Thin, it takes away what they had eaten so far. It gives 1,000 points, as the player's wiki says, and the life of a turkey where life counts. Its pictures are the arcade's, from the player's sheet of items.
- It is in no level yet: it is in the editor's list of what prisoners, hidden places and crates have, as `Frasco de dieta`. Where to put it is the player's to decide.
- With `Fat soldiers` off it is only points.
- Measured with no window in a test room, taken fat and thin. Taken on a slug, only by reading the code. Not played.

### A note on each mark, typed as it is closed

- Closing a bug's mark (F9 or R3) or an attack's (F10 or L3) stops the game right there and opens a box that asks what happens. What is typed goes to the end of that mark's `mark.txt`. ENTER, or START or A on a pad, saves it, and ESC, or B, goes on with no note. The player asked for it, so as not to have to remember what each of several marks was for.
- The whole game stands still while it is open, so nothing is recorded or taken from the rewind, and no key does anything else, ESC and F1 to F9 among them. The key that closes it is not taken by the game either. Accents, `ñ`, `¿` and `¡` show and are saved. `[debug] mark_note = 0` turns it off.
- Measured with no window, with the keys sent by a test: a note with accents and the backspace saved, another left out with ESC, F5 and Enter doing nothing in the game, and a picture of the box. Not played.

### Sounds: the fat drop shot, the stone and the butt of Tyra's gun

- The fat soldiers' drop shot makes the thin ones' sound at each bounce. It had none.
- The stone says "stone" as it is taken, where the game's voice for grenades was heard, and hits with the player's `golpe con culata y golpe con piedra`, on someone or on the first floor it touches. The same one is for the butt of Tyra's gun, her second blow up close.
- A bomb under water goes off with the rocket's and the iron lizard's, which is what is heard in the player's clip (found in it seven times, 0.72 to 0.89 alike).
- Measured with no window: the log of the sounds of each, in the test rooms. Not played.

### Under water: the vulcan by threes, the swimmers' bomb and blue explosions

By the player's two clips of Metal Slug 3 of this day.

- **The submarine's vulcan**: three bullets a press, one every four steps, each first seen as it leaves the fire at the gun, at 13 pixels a step, slowing down and sinking as they go. It fired seven, and slower. It also no longer fires while the scene at the shore plays, where the button only skips it: its bullets went through the cave's air (found in the player's mark of 03:42, which had no word of what it was for).
- **The swimmers' bomb**: a can that leaves from the tank at their back, with a jet of water, goes up and ahead, turns over and sinks, and goes off on whatever it touches. It was the grenade of dry land. A fire bomb, Tyra's first ones, is this same one there. Under a ceiling, which the clip has none of, it stops going up and sinks.
- **Explosions under water** end in blue and not in smoke: every color of the arcade's changes step by step, measured in four of the clip's. For the bomb, the mines, the torpedo and anything else that blows up there.
- Neither the can nor its jet is in the player's sheets, so both are cut from the clip: the top of two of the can's eleven pictures was off the screen and is finished by hand.
- Measured with no window: the three bullets within a pixel of the clip's sideways and a few in height; the bomb with Walter and Tyra to both sides, against a wall, under a ceiling and on a mine; pictures of it all. Not played.

### Fat iron lizards that fall, tired

- They were already in: one in eight at each round of their steps trips, lies there for a second and goes off, as in the clip (5 of 36 there). Counted now with no window: 10 of 54 shots in the test room, and 3 of 10 in Mission 1. In play most hit someone before.

### Under water: hits, loose rocks and the submarine

Found while testing this day's changes, not by playing.

- A swimmer who took a hit and lived was thrown by the game with nothing to stop them, went through the rock and fell out of the world. Now they stay where they were, blinking.
- The two loose rocks of Mission 3's water are solid from all sides, for who swims too, who went through them. They have to be broken. The first one is on the way, and any shot ahead hits it. The second one closes the cave at the bottom, which is off the way to the exit: it takes the submarine's gun aimed down at it, or two grenades from who swims, whose shots go over it. Once broken they stay so: the game put a whole one there again each time its place came back into view, which would shut the cave behind whoever is in it. The submarine also stops at the edge of the first one, where it went halfway into it.
- Whoever swam along a rock next to an empty submarine could be taken in again without pressing down.
- The water around a submarine that has come up went flat for a third of a second.
- Measured with no window: both roads from start to end, swimming and in the submarine, Mission 3's also firing at the rock; from the player's own mark by the second rock, breaking it, going to the end of the cave and back out; a hit while swimming; getting out and swimming away. Not played.

### The submarine: a passage, staying where it is left, and its scene

- The passage under the fallen branch of Mission 3's water road (the player's mark, at x 1040): the submarine did not fit by one or two pixels. Its edge gives way there by up to 5 pixels, less and less over 36, and it goes through, both ways.
- Whoever gets out of it with down and jump leaves it still, at that very place, where it sank to the bottom until now, out of reach (the player's mark). One brought from the part before was not known as a submarine once empty, which was the reason.
- Getting back in under water takes being next to it, all around its hatch, and going down. Down has to be let go after getting out, or it took them in again at once.
- The scene at the shore: a press of jump or fire while the soldier was still walking to it cut the scene short, and the submarine went under without them (the player's mark). Now they only skip it once everyone is in and the hatch is shut.
- Measured with no window: from the marks' own states, going down, right and back through the passage; the empty hull at the same place for 100 steps, and getting in again; and the whole scene with jump held from its start. Not played.

### The soldier's bubbles under water are whole

- The bubbles of breathing were cut wrong: the sheet's row has 14 pictures, 19 pixels apart, and it was read as 15, 18 apart, so each one had a piece of the next (the player's word). Measured in a picture of all of them.

### Food placed inside a pillar comes out on top of it

- What a hidden place gives inside a pillar of rock fell through the floor, as those are hollow in the game's map: walls and a top, with nothing in the middle (the player's mark, in Mission 1 part 0). An item with no floor under it, and one within 96 pixels over it, comes out on that one.
- Measured with no window: going to each of the 79 places with something changed or added, breaking it and following what falls: all of the 76 reached lie on a floor. The three not reached are the prizes of fights. Not played.

### The fat soldiers' weapons and bombs

Until now they fired what the thin ones do. Now each weapon, its big one and each bomb is the arcade's for them, by the player's clip of Metal Slug X and their sheets, for Walter and Tyra.

- **Pistol and machine guns**: round bullets that grow as they go, the big one's oval. They leave from the trumpet's mouth, with its fire, also as the machine gun turns up and down.
- **Shotguns**: a red cloud with a white flash of the whole screen, the normal one's too, as in the clip. `Big shotgun flash` in the options turns both off.
- **Rocket launchers**: a round rocket that leaves slowly and wags its tail, with a chain of puffs behind it. How it wags is by chance, as in the arcade.
- **Enemy chaser**: a round one, that goes after enemies as it did.
- **Lasers**: a wave that shakes, and a ring and sparks where it reaches the floor when fired down. The soldier goes light and dark by turns while it lasts.
- **Flame shots**: a ball of fire ahead of the flames, ahead, up and down.
- **Iron lizard**: a ball that unfolds as it lands and walks. Sometimes it stops to look around, and sometimes it trips and blows up where it lies.
- **Drop shot**: a big ball, flatter as it bounces, that blows up at its fourth touch.
- **Super grenade**: a shell with a long flame.
- **Bombs**: a round one with a fuse, that bounces once and blows up; a lamp, whose fire is nine flames wide and lasts two seconds; and a big stone.
- **The dust as they land**, and the fire at the gun in Metal Slug X's colors, where it had other games'.
- What they hit, how much it hurts and how many can be in the air is as before: the hits are the game's own. The rocket, the iron lizard, the drop shot and the super grenade fly another way than the thin ones', so they do not reach the same places at the same time.
- The thin one's stone bounces as measured in this clip: each time as fast as it came down.
- What no sheet has was cut from the clip: the pistol's bullet, the big stone, the enemy chaser at an angle, one step of the iron lizard, and the landing dust. They are in `art/sprites/gordo` and `art/sprites`, to be changed for better ones. The lamp's fire is the player's `explosiones completo.png`.
- Against a wall a shot ends there: the arcade's guns reach further ahead than the GBA's, so with the soldier up against one they started past it at first. The iron lizard blows up at whatever stops it.
- They cast a shadow now, as the thin ones do.
- After loading a state or a rewind, the flames, the lamp's fire and the shotguns' clouds go on from where they were.
- A guess, as the clip does not show it: all of it to the left, which is the mirror.
- Measured with no window: each weapon and bomb beside the clip's pictures, ahead, up, crouched and down; against walls, on slopes of up to 45 degrees, with enemies of many kinds, with Walter and Tyra and with two players; saved and loaded in the middle of each shot; and over 60 random games of 4,000 to 6,000 frames, which all ended well. The rocket fired at a flat floor from the test room: none of 43 dived into it, where a few did at first. The time a frame takes did not change. Not played.

### The big rocket launcher fires on

- The big rocket launcher fired two rockets and then no more, with thin soldiers too: the game counted them as the normal one's and never took them off those in the air. Found while testing the fat ones'. Measured: with each weapon, the count comes back to none.

### The fat soldiers' walk

- Their speed is the arcade's, and it was: 2.5 pixels a step where the thin ones go at 3. Their legs were not: a round took 25 steps, with some pictures still for four of them, so they seemed to slide. Now it is a picture a step, a round in 13, as in the player's clip, also while firing, and the belly goes with the legs.
- Measured in pictures next to the clip's, with Walter and Tyra, walking, firing the pistol and the machine gun, ahead and up. Not played.

## 2026-12-23

### Food where the cards were

- The 56 places of the five missions that had a card have food now, so that there is enough to get fat: 6 in Mission 1, 10 in Mission 2, 15 in Mission 3, 11 in Mission 4 and 14 in Mission 5. They are hidden places, prisoners and crates, all the game's own, where they always were. With the food the game had already, each mission has from 13 to 25, on all its ways.
- The fifteen kinds take turns. They are lines of `spawns.txt`, so the editor shows each one and can change it, and the player's own places in that file are as they were, the turkey they had put in one of the 56 among them.
- With `Without cards` off, as in ORIGINAL, those places have their cards again, also for the ones changed by hand. The editor shows them as they are written.
- The Dungeon is as it was, as taking the card is what wins there.
- Why: the player's wish, as the cards left those places empty.
- Measured with no window: going to each of the 56 with the editor's own way in, breaking it or freeing who is there. In 52 the food written came out. One more, a prisoner of Mission 3 part 3, was seen to get theirs and not to give it, as the test ended before. The other three, one in Mission 1 part 0 and two in Mission 5 parts 4 and 8, are the prize of a fight and were not reached: they go through the same code. Prisoners tied to something were freed by the test and not by a shot. With the cards on, Mission 1's side room had its cards. Not played.

### No cards at all without cards

- With `Without cards` on, as in ARCADE and MS6-MS7, the game gives no card, and its box of "You got a card", which waits for a button, never comes. With it off, as in ORIGINAL, all is as in the game.
  - Food: each of the game's five gave one the first time it was eaten. Its points, its life and its count towards fat stay.
  - Hidden places, crates and trunks that had a card are not there, prisoners who had one say thank you and give nothing, and so does Allen, but where there is food now, above. The game does all that by itself for a card one already has.
  - Nor what is done: a mission in a short time, a mission won, the ending.
- In the Dungeon taking the card is what wins, so it still lies there, and taking it still wins. It only gives no card.
- The cards that a file has already are kept, and still show in Base Camp.
- With the other ways of the missions closed (`Open paths` off), the six cards that open them are still given, or those ways could never open.
- Fixed with it: a hidden place, crate or trunk of the game's that the editor gave another thing did not come if the file already had the card it had before. It always comes now.
- Why: the player's wish, first for the food and then for all of them. Food giving cards was not new, and shows more now that there is food to place.
- Measured with no window, with the option on and off: all five foods and a card lying in the test room; the hidden place of Mission 1's side room, there with it off, gone with it on, and there with it on once the editor gives it a turkey; a tied prisoner of Mission 3 as it thanks; a card taken as in the Dungeon, which wins the mission both ways; Mission 1 won, on to Mission 2 with no box, where the option off gives one; and a card that opens a way, given only with the ways closed. Allen and the ending only by reading the code: they go through the same places. Not played.

### The submarine, after the player's first dive

From their marks and what they said of it.

- **One can get out of it anywhere there is a floor under it.** On a slope it slid off and never counted as standing, so down and jump did nothing. Now any floor within a few pixels will do, however steep.
- **It touches the rocks.** The game's map there was made for something 48 wide and 40 tall and kept it 24 to 48 pixels from what is seen, and whoever swims too. Both go by the drawing of the level now, and slide along slopes and over small steps. Its periscope can go into a ceiling, or it would not fit where the game lets it through.
- **Its gun aims all around**, where the plane's only goes 45 degrees up and down, **and fires a bullet every 5 steps**, as in the player's clip, where it was one every 2. The plane of Mission 5 is as it was.
- **Out of the water it comes up to the surface**, in both missions: its hatch opens, whoever is in it leaps to the ground, it shuts and stays there afloat. Nobody gets on it again. Whoever arrives swimming comes out as before.
- **The water around it no longer shakes** as it goes under. It was drawn with the submarine, and the pictures between two steps moved it with it. It stays where it is now, and its waves break once.
- **The turn of who swims goes on to its end.** It stopped at the picture seen from ahead and jumped to the side, 17 pixels off.
- **Loading a state saved under water no longer hangs the game** in one just opened. It was found while looking at the marks.
- What the player took for food that does not make fat: in the state of their mark five turkeys had been eaten and counted, and it takes eight. Three more were hidden there, not found yet. Nothing was changed.
- By eye: the times of coming up to the surface, and where they land. The arcade has no such scene.
- Checked, measured and not played: with no window, getting out on the slope of the player's mark; aiming to the four sides and the time between bullets; both waters whole in the submarine, the first one swimming too; the ways out to the surface, the first one with two players; the way in by the real door, whole and left out; the turns step by step; and random games with two players, with no crash. The water was only seen step by step, not in the pictures between two steps, which is where it shook.

### The sea, its squid and its mines as the arcade's

From the player's new sheets, with their word that this is the palette to use.

- **Behind the two waters there is Metal Slug 5's sea**, with the light of the surface moving, and all of it goes by from the surface to the bottom as one goes down. The rocks, and the one that breaks, take the colors of that sheet. The shapes of the level are the game's, as that sheet has other rocks. `Arcade sea` in the options (`sea_back`).
- **The squid moves with twice the pictures**, and comes apart as it dies with all of them. The mine has the arcade's colors: its eight pictures are the game's, pixel by pixel. `Squid and mines` (`sea_enemies`).
- By eye: how fast the light moves. The sheet has its eight pictures and not their time.
- Checked, measured and not played: the squid's and the mine's pictures against the game's by their shape, all the same; both waters swimming and in the submarine, with two players, with it on and off.

### The way to the pier, over the hole

- The player asked if the ways to the water can be reached as one plays. **Both can, on foot from the start of each part**, and it was walked with no window: in Mission 3 by the low cave, and in Mission 4 by the bottom road, with its own soldiers, boxes and prisoners, which starts over a hole with a steel column behind.
- **That jump was nearly impossible**: the game lets one over it only from the last 3 pixels of the floor. With `water_paths` on, the floor goes on to the end of its picture and the column's corner is a slope, so there are about 30. With it off it is as the game has it.
- Both roads go on into the original game: the shore and the pier have ways back to those parts, and the waters go to the train and to part 2 of Mission 4, all of them in the game already.

### Fat, on a slug

- **Whoever gets on a slug fat gets on, rides it and gets off as always, thin**, and swells again as soon as they are on the ground, with the same time in which nothing hurts them. The player's word. The count of what was eaten stands still meanwhile. Checked with the red tank in the test room, measured and not played; the submarine and the others go by the same.

### The submarine

The player's wish: the Slug Mariner, in the two waters, waiting from the start in the rooms where one jumps in.

- **At both shores it waits afloat, hatch open, one for each player.** Those rooms have nothing else, so there it is a scene, as the player asked: the soldiers walk to the edge, leap in, the hatch shuts and it goes under, and the water starts with them driving. About four seconds, and fire or jump leaves it out, still arriving in the submarine. One can no longer walk back from the shore.
- **Under water it is one more slug**, made of the game's plane, as the player said it should be: it hovers, and only on a floor, with down held and jump, does the hatch open to get out. Jump while going down does nothing. One gets back in from above. With L it goes off by itself, flashing, its gun tumbles up where it was, and it blows up at the edge of the view or on what it touches.
- **Its gun's shots go slowly and sink, and its torpedo** is let go, floats, sinks a little and then its engine takes it away. The player said it goes nearly as the rocket launcher's rocket: it is that same code of the game, which here has the times of the clip, where it stays longer before it speeds up, and then does so more. It leaves one large explosion, where the plane's missile leaves a row of them.
- **With no life left it says OUT**, and jump gets one out in time. Who stays in it loses a life, and comes back swimming in the same place. There is no other submarine then. A second player who joins in the water comes swimming.
- At the end of both roads one gets out by oneself, and in Mission 4 the leap out of the pool stays.
- Pictures: the hull at 29 tilts, the hatch, the gun, the torpedo and the bubbles are Gussprint's sheet, and Walter and Tyra at the glass are the player's own sheets. By eye: the leap to the hatch and the waves at the shores, which are no scene of the arcade's.
- It goes with the two roads (`water_paths`). Without `submarino.png` the old way stays, swimming.
- **More functions of the game can be changed at once**, 128 and not 64: with the submarine the limit had been passed, and seven of the last ones were left out with no more than a line in the log. That was only in builds of this evening, none of them committed.
- Checked, measured and not played: with no window, both roads whole in the submarine, from the door of Mission 3 to its train and from the shore of Mission 4 to part 2, there also with two players; firing, torpedoes, landing, getting out and in again, going off by itself, blown up with someone in it and with them out in time, for either player; the scene left out; the roads off; a state saved and loaded; the plane of Mission 5 as it was; and three games with random buttons, with no crash.

### The two roads under water, and swimming

The player's wish: the game has two whole levels under water that it never uses, and they are to be played, with the ways to them where they were meant to be.

- **Two new roads, beside the usual ones, which stay.** In Mission 3, at the end of the low cave of part 1 (the wall on the right, under the natives), a way out leads to a cave with a shore, into its water, a level with mines that have an eye, a rock to shoot down and a lower branch, and by another cave to the train. In Mission 4, a dark opening behind a fence, on the ledge with a prisoner of part 1, leads to a wooden pier, into its water, with mines and two giant squids, up a well, and out by the pool at the start of part 2. `Water paths` in the options (`water_paths` in `settings.ini`), a rule of the modes: on in ARCADE and MS6-MS7, off in ORIGINAL.
- **Where they are comes from the game.** Its levels already had the ways on from each one, and in both parts 1 the place where a soldier comes back from there, past a wall that closes what was the passage. The doors go at those two places. That the doors were right there is worked out from that and from the picture, and not written anywhere in the game.
- **Walter and Tyra swim**, which the GBA cannot do: there they walked on the bottom and could not get out. With the pictures of the player's sheets and what was measured in their clip of Metal Slug 3: up to 4 pixels a step to a side and 3 up or down, coasting to a stop, five lies of the body, legs that kick, a turn seen from ahead, bubbles, and what they do left alone. They stay where they are with nothing pressed. All weapons fire, only ahead, as in the arcade, with grenades and fork or knife as on land. Jump does nothing there.
- **They die as in the arcade**, thrown back and hanging in the water while the helmet comes off, sinks and rolls on the ground, and come back from above with it on, in the same place.
- Out of the well, a leap from the pool to the quay. The game has that way in and not the leap: with everything of this port off, whoever comes in by there falls in the water and dies.
- Not from the clip, so by eye: how long throwing a grenade lasts, how often bubbles come out, and where the pictures that it does not show go, which are placed by their likeness to those it does.
- The camera goes with whoever swims, up and down. With two players, the bubble of the one out of the view shows them diving.
- Under water nobody is seen fat, but the count goes on. The mines and squids are the game's.
- Checked, measured and not played: with no window, both roads from the doors to the train and to part 2, swimming all the way, Walter by one and Tyra by the other; pistol, machine gun, shotgun, grenades and knives; dying by a mine; two players, both dying and coming back; a state saved and loaded; the roads off and swimming off; and three games with random buttons under water, with no crash.

### Getting fat

- **Eat too much and the soldier swells**, as in Metal Slug 2 to 5, Walter and Tyra, each with the pictures of the player's sheets. The player's wish: the food was there, and it lacked the hidden count of what was eaten. Nothing on the screen shows that count. `Getting fat` in the options (`fat_mode` in `settings.ini`), a rule of the modes: on in ARCADE, off in ORIGINAL and in MS6-MS7, as those two games do not have it, and in CUSTOM as each one wants.
- **The count is Metal Slug X's**, which the player's other project measured in the arcade: every food adds the same, 256, and at 1920, with the eighth food, one swells, however long that took, as it does not go down while thin. Fat it goes down one a step, so with no more food it is over in 2048 steps, 69 seconds, and each food gives 8.5 more, with no limit. A death or a new mission starts it from nothing, and a change of part keeps it. What has gone bad adds nothing, which is this port's. Metal Slug X does not let anyone swell in its first two missions, and here it goes in all. The first version of that day had numbers of this port's own, by the size of the food. Measured: at 1919 not, at 1920 yes, and thin again 2049 steps after.
- As the game comes, the missions' prisoners, crates and hidden places have 7 foods in Mission 1, 3 in the second, 5 in the third, 10 in the fourth, 11 in the fifth and 7 in the Dungeon (read from the scripts), so without adding any in the editor only the last two missions have the eight.
- As they swell the announcer says `oh big`, the player's file, on the first picture of it, as in their clip of the arcade (found in its sound twice, at 6.48 and 17.43 seconds). Going back has no voice there, nor here. `swells` of `sounds.ini`. Measured: once for each time, and none going back.
- Swelling, and going back, plays on foot and on the ground only: 0.6 seconds with no controls, and nothing hurts them then nor for three seconds after.
- **Fat**: 2.5 pixels a step in place of 3 on foot, 3.75 in place of 4 in the air, and 8 pixels wider to be hit. A fork close up and a belt crouched, the trumpet-shaped gun for every weapon, burps on eating, a handkerchief and a donut when left alone, the donut at a mission's end, and any death is the belly bursting. The damage is the same.
- **The jump is as high as the thin one's**: the wiki says lower, but in the player's clip it is 57 pixels in 26 steps, as thin.
- Measured in the clip of Fio picture by picture: the speeds, the times of each movement and where each picture goes. Walter's go by the same places.
- Not done yet: the fat's own shots and bombs (round bullets, slow rockets, the lamp and the large stone): the weapons fire what they fire thin. Getting on a slug, and riding one, they are seen thin, and come out fat. The dust on landing is not in the sheets.
- Checked, measured and not played: with no window, both soldiers standing, walking, crawling, jumping, turning, up, down, with grenades, fork, belt and each weapon; swelling by real food; going back; dying on the ground, in the air and by a soldier's hits; two players, both fat and only one, each with its own speed and box; in and out of a slug; a change of part and the parachute; a state saved while swelling; the feature off; and four random games of 7,000 frames on the windowed path, kept fat, with no failure. The tests found that a change of part took the fat away, and it is fixed.
- In Base Camp's MODES the list of rules has one more line, and both boxes start 4 rows higher.

### Food, with the arcade's pictures, and ten more to place

The player's wish: from their sheet `art/sprites/items y objetos.png`, for now only the food.

- For whoever plays: the turkey, the canned food, the bread and the fish have all of the arcade's frames, twice what the GBA has, also as the can spills and the bread grows its mushroom, and the bananas turn as they fall. `Food` in VIDEO, `food_art`, has the game's back.
- Ten that this game does not have: apple, carrot, one banana, pear, cabbage, radish, watermelon, meat, fruit and dim sum. They turn as they fall; the watermelon breaks open on landing, the cabbage sits down, the radish digs into the ground and the dim sum comes down in a pile. The fruit goes bad, with its flies, as the canned food does. **None is in the missions yet**: they are in the editor's list, for the player to say where, and come with the arcade's modes as the rest of what is placed there.
- Points, by the wiki the player gave: apple, carrot and pear 100, one banana 10, cabbage, radish, watermelon and meat 300, dim sum 500, fruit 1,000, and 10 once bad. By the same table **bread goes from 500 to 200**. The fish is not in it and stays at 500.
- Life, with the arcade's rules off: as a turkey, and the fruit as canned food. A new one gives no card.
- Not done, from the same table: an apple or a radish lost on a long fall, and the bananas that scatter. The rest of the sheet, as medals, gems, medicine, animals and the barrel of apples, is for later.

Measured, with no window, in the test room: all fifteen on the floor and taken, each with its points; the can, the bread and the fruit going bad; the watermelon and the dim sum out of hidden places, falling and landing; the five of the game with the option on and off; and in Mission 1, an apple from a hidden place and dim sum from a prisoner. Not played.

### The editor: hidden places, prisoners and crates, and what the game's own give

The player's wish, to choose by hand where the stones and the big weapons come from.

- For whoever edits: a new group, `Prisioneros y escondites`, with a hidden place, one with an old prisoner or a recruit in it, both kinds of prisoner tied, hanging and at a post, the crate and the trunk. Each one gives what is chosen in the panel: any weapon, the big ones, stones, grenades, fire bombs, supplies or food.
- What the game's own prisoners, hidden places and crates give can be changed too: a click on one, then on the thing, and `Dejarlo como en el juego` puts it back. A sign over each says what it has. A dashed empty one is a card, which gives nothing in the modes with no cards, so those are the best to use.
- Changes and new ones come with the arcade's modes, as the enemies placed there. The game's own files are not touched.
- A hidden place is not seen in the game: it goes over something of the picture that looks as if it breaks, at the height of a shot. What is left unopened comes back with the view, and what is opened does not.
- Fixed with it: taking a card counted as one more prisoner saved, with the wrong name in the list at the mission's end. Prisoners now go by their own number.

Measured, with no window: the six prisoners, the three hidden places and a crate, each giving what was put in it, in the test room; in Mission 1, some of the game's own changed and new ones, prisoners counted once each, one taken out of the file with the game going, with two players, and after loading a state; nothing changed with `arcade_enemies` off. The editor in a browser, on copies: adding, choosing, undoing, saving and starting the game. Not played.

### The stone, a new bomb

The player's wish, from their clip of Metal Slug 3: a bomb called stone, with as much damage as the common one, that does not blow up.

- For whoever plays: its item is a rock with an S, and from then on the grenade button throws stones, as many as a box of grenades gives, until another box of bombs is taken or the soldier dies. It flies as the grenade, and hits one enemy for as much. On the first floor it touches it raises dust, hurts nobody any more, blinks, and bounces three times, lower each time, as in the clip. The panel still says BOMB, as in the arcade. Soldiers it kills fall as from a blow, with no fire or blood. Inside a vehicle the item gives grenades, and its cannon stays as it was.
- **Nothing in the missions gives it yet**: where it goes is for the player to say. For now it is in the test room of vehicles, at the left.
- The pictures of the stone and its dust are taken from the clip, as no sheet has them: `art/sprites/piedra.png`, which can be painted over. The capsule is `fx.png`'s, and the sound the player's `stone.wav`, on who it hits or on the first floor it touches.
- Not in the clip, so this port's choice: that it bounces back, harmless, off whoever it hits and off walls, and when the sound plays. Its first two or three bounces last a step longer than the arcade's.
- With it, a soldier's death that the game takes longer over than the picture does no longer starts again where the game had thrown him.

Measured, with no window: thrown standing, running, jumping and crouched, both ways, on flat ground, on slopes and against walls; on soldiers, one of whom died twice before the fix above; the item with both soldiers; the tank's cannon with stones in hand; the second player's; the same flight, number by number, after loading a state in the middle of it; and three random games of 4,500 frames in the test room, which ended well, with only three stones between them. Not tried: taking the item inside a vehicle (by reading the code it is the game's own box of grenades), over a pit, on a moving platform, or with the card that makes grenades stronger. Not played yet.

### The knife's jet of blood on Walter and Tyra, and the katana kills as the knife

- For whoever plays: cut down by a knife, the jet the soldiers have comes out of Walter's and Tyra's neck too. It is the arcade's: in the clips it is there in white, censored, and it is the third row of `sangre.png`, picture by picture, at the same place and pace for both. It goes with `Soldier deaths` on.
- Tyra's death with the katana through her neck is out, as the Japanese soldiers do not throw theirs. Their sword now kills either soldier as the knife does, with the jet. Its pictures stay in `tyra full.png`.

Measured: the jet beside the clip; the knife's death of each, from both sides; and a Japanese soldier's real katana on Walter. On Tyra the katana was not tried, by reading the code it is the same path. Not played yet.

### Walter's deaths by what kills him, and both soldiers thrown back as far as in the arcade

The second batch of Walter, from the last rows of `aliados/walter full.png`, measured picture by picture in the player's clip of Marco. Until now he slid back along the floor when shot, and had the GBA's few pictures for the rest.

- For whoever plays: shot on the ground, he flies back over 50 pixels, falls on his neck and rolls over; a knife has him kneel and fall forward, with 15 pictures; what explodes or burns wraps him in fire, throws him back and burns down on the floor; the beam of Mission 3's boss and the final boss's rays show his bones, lift him 120 pixels and let him fall smoking; and any hit in the air has him fall on his back, which is the GBA's own death with more pictures. The body then lies blinking and the next one drops, so he takes 3 to 4.5 seconds to come back, as Tyra.
- **Tyra too**: shot or burned she now goes 35 pixels further back, and 73 electrocuted. In the clips the camera goes along with whoever dies, which was not seen when hers were measured, so she went nearly straight up.
- A wall, a ledge or the side of the view stops them, for either soldier.
- The Japanese soldiers' sword kills him as the knife. His sheet has no smoke for the electric one, so that is the one of Tyra's sheet, which is no one's. His cries are the game's.
- By eye: only how long each picture of his death in the air lasts until he lands, which goes by the GBA's own times. The rest is the clip's.

Measured: the four deaths of the clip beside the game's, step by step, in the same place and picture. With no window: each death on the ground and in the air; shot from the other side, and electrocuted next to the edge of the view; as the second player, Walter shot and Tyra burned; Tyra's three that changed; the real hits of a knife, a bazooka's rocket and the train's beam; the last life, whose Continue waits for the body; the part changed while he lies dead; and six random games of 3,000 to 5,200 frames. Not tried: next to a wall in a level, a ledge, the final boss's rays on Walter, and on a moving platform, where he should stay in his place, by reading the code. Not played yet.

### Walter with all of the arcade's frames

After Tyra, the player asked for Walter the same way, from their sheet of him, `aliados/walter full.png`, which has all of Marco's animations of the arcade, by batches. As the sheet has the same rows as hers and the GBA's own pictures in it, this first one has all he does alive. His other deaths came next, above.

- For whoever plays: Walter runs, jumps, crouches, crawls, shoots every weapon in every direction, reloads, throws grenades and uses the knife with about twice the pictures, in the order and at the pace of Marco's.
- Standing still for a while he drinks from his canteen, dozes off with a bubble at his nose, wipes his forehead or bites something, and with a gun in both hands he also uses the radio, which the GBA never shows. Any button ends it. Neither he nor Tyra does the same one twice in a row now.
- With a mission won he has his thumb up from the start until the picture fades, as Marco, or his gun upright at his side if he holds it with both hands. The GBA's Walter salutes.
- Getting into a slug he goes down in a burst of fire, and out of it he tumbles in 12 pictures, where the GBA turns one.
- The fire of his pistol and of his machine gun has the arcade's orange and white, as hers. In his sheet it is in the brown of his skin, and the burst of the slugs in the blue of his vest: those colors were measured in the player's clip.
- `Walter` in VIDEO of the options, `walter_art` in `settings.ini`, turns it off as it plays. Only pictures: nothing he does or takes changes. His death cries are the game's.

By eye, as the clip has no such thing: how long he takes to wipe his forehead and to bite, how often he does any of it, and where some of the pictures between the GBA's go, which is by their likeness to the ones at their sides. What lights up in light blue as he takes a weapon is his gun only in the pictures that the GBA has, as the sheet draws the gun in the colors of his clothes.

Measured: all the GBA's frames that are in the sheet, some 250, fit it at 0.86 or more by their shape. With no window, step by step beside the same run with the GBA's pictures: walking, both jumps, shots to the front, up, down and crouched with the pistol, the machine gun, the shotgun and the rocket launcher, grenades, the knife from ahead and behind, getting in and out of a tank, 800 steps standing with the pistol and with the machine gun, the end of a mission with each, and Walter and Tyra together. Four random games of 3,500 frames, in the test room, Mission 1, Mission 3 and Mission 5, ended well. Not played yet.

### Tyra's trousers are whole, with no mark of Fio's shorts or knee pads

The player still saw Fio's shorts and knee pads in many pictures, as if she wore long trousers over them, and in the tumble her head at the wrong end. It is `aliados/tyra full.png` again, so whatever is made from it changes too.

- For whoever plays: plain trousers from the waist to the boots, with the light going along the leg and no dark line where the shorts ended or around the knee, as the GBA's own Tyra has them. Where she has those very legs on the GBA, they are those. 517 pictures, the deaths' and the water's among them, one of which still had Fio's bare legs. The outline, the line between the legs and the boots are as they were.
- The tumble ends with her head at the right again, where Fio's hair is.
- The tumble and the sword's death hold their place as they play. What was drawn on their pictures moved them, 8 pixels to the left at the fifth of the tumble and 3 or 4 from the 13th of the sword's, as the game's tool placed them by their likeness. They go at fixed places of the sheet now, worked out from Fio's own (`TYRA_DEATHS` in `tools/sprite_art.py`), so painting on them no longer moves them.
- Three pictures of the crouched knife and one of the crouched blow with a two-handed weapon are a pixel over, where Fio's go.
- Checked, measured and not played: nothing else changed in the sheet, and no picture of a death leaves its cell. Where Fio's leg is the same from one picture to the next so is hers, but in 209 places of 14,571, where it was 260, so the new trousers do not tremble. In the game with no window, in pictures step by step: the six deaths on the ground, standing, running, crouched, crawling, aiming up and jumping with the pistol and with the machine gun, and firing the pistol, standing and crouched.

### Tyra sneezes, sits down when she wins, and tumbles out of the slugs

Batches 3 and 4 of her sheet, the last ones for the game as it is, from the player's three clips of that day. The one of Fio has all of this but two gestures.

- Standing still: after 2.5 to 5.5 seconds with nobody at the controls she sneezes or wipes the sweat off her brow, and with a two-handed weapon she wipes it or leaves the weapon standing and folds her arms. Any button ends it at once. The GBA has gestures of its own, drinking and reading, and never plays them: nothing in the ROM asks for them, and 1,200 steps standing still showed none.
- A mission won: she sits down on the ground, breathes and waits while the prisoners are counted, and once the count is over she makes the V sign until the picture goes dark, in place of the GBA's salute. For that the count's window now goes and the light comes back 3.4 seconds before the fade out, as in the arcade. That wait is for Walter too, who still salutes.
- Slugs: she gets in with the arcade's six pictures, one a step, with its white and orange glow, where the GBA has three. Getting out she goes around in twelve pictures, where the GBA turns one, forwards from the plane and backwards from the rest, as in the clip. It also shows as she falls without a parachute.
- By eye, as no clip has them: how long the sweat and the folded arms last, and how often each gesture comes. In the clips it was from half a second to four. Left out: Fio's picnic, which is in neither sheet. On the parachute both games use the jump's pictures, which were in already.
- All of it is only pictures, for the second player's Tyra too, and goes with `Tyra` in the options.
- Measured, not played, with no window: 800 steps standing still with the pistol and with the machine gun, four gestures each, and one cut short by walking; the end of a mission with no prisoners, with seven, with two players and in Mission 5; in and out of the tank with the pistol and with the machine gun, and of the plane; Walter's end as it was; and four random games of 3,500 frames, one with two players, that ended well.

### Tyra's deaths with nothing left of Fio's, and the sword's is now the katana's

The player saw that several of her deaths were half done, with Fio still to be recognized in them, and wanted the sword's to be the Japanese soldiers' katana. Only the sheet changes, `aliados/tyra full.png`.

- For whoever plays: cut down by a Japanese soldier, she has his katana through her neck, as `soldado japones nuevo.png` has it, in place of the arcade's broad sword. In the knife's, the tumble and the electric one she has her own head in every picture, the GBA's where it has one from that side, and plain trousers, and the charred body has her red hair and dark legs. Drowning, which the game does not have yet, is done too, with her short hair in place of Fio's long one. 108 pictures in all, 6 of them the mummy's violet fire over the same body.
- At rest, standing and crouched, with the pistol and with the machine gun, two locks of her hair move a pixel with her breath, the nape's and then the one by the cheek: 2 to 5 pixels in each of 22 pictures. The player found it a little too still, and wanted no more than that.
- In the tumble she no longer goes 7 pixels ahead all at once as she lands. The game's tool places those pictures by their likeness, and the old ones, half redrawn, misled it.
- Checked, measured and not played: only those 130 pictures changed in the whole sheet, each one inside its cell, with the floor of each death where it was, and the 423 pictures that `tools/tyra.py` takes all in their places. In the game with no window, in pictures step by step: the knife's, the sword's, the tumble, the fire's and the electric one, and her at rest with both weapons, standing and crouched, where each lock moves once a breath.

### Tyra's pictures hold still, with nothing left of Fio's knee pads

The player saw her move and did not like four animations: standing with the machine gun, whose hair moved a lot, and breathing and walking crouched, with the pistol and with the machine gun. Also a mouth that came and went, pixels that trembled, and Fio's knee pads, still there in some frames. `aliados/tyra full.png` has all of that drawn anew, so whatever is made from it does too.

- For whoever plays: at rest and going about crouched her head is one drawing that goes with her, her sleeve only moves with her shoulder, and her trousers are plain. The pink light on the knee and the pixel at the mouth are in the GBA's own Tyra too, so the new pictures differ from hers there on purpose.
- In all of the sheet: the same head wherever Fio's is the same, in 118 frames; no pads and no skin on the trousers; and the guns are the arcade's pixel by pixel, as five seen from behind had dark spots and some under water had hair over them. Her hair still flies as she runs, in the jump ahead and in the knife's blows, as it is drawn that way.
- Three pictures of the crouched knife were a pixel too far to the left, misled by the old pixels, and are in their place now. Two of drawing the pistol crouched have theirs written in `tools/tyra.py`, or they would have moved a pixel.
- Measured, not played: the places that change in her from one picture to the next where Fio's drawing stays the same went from 2,532 to 1,204 in the whole sheet, most of what is left being hair in those jumps and blows. Standing with the machine gun, 76 pixels change at each picture, where it was 118 and Fio has 88. The sheet has its size, its frames in their places and no new color, and the game's tool takes the same pictures from it.

### Tyra: her deaths by what kills her, the blow with the butt, and the weapons of both hands

- **Her deaths**, from the block DEATHS of the player's sheet, each for what they said: a knife on the ground; any hit in the air, which is also a second common death on the ground, by chance; the Japanese soldiers' sword; fire, for what explodes or burns, going up in it and burning down on the floor to a charred body; and electricity, for the beam of Mission 3's boss and the final boss's rays, with the smoke after it. In the air the GBA's own frames were shown before. For the first and the second player, with the arcade's lives on. Walter's are as they were.
  - They go as in the arcade, step by step, measured in the player's clip of Fio's ten deaths of 2026-12-23 (`src/mods/player_deaths.h`): shot, she flies 60 pixels up and falls on her neck, where she slid back along the floor before; fire lifts her 48 and burns on for 28 steps on the floor; electrocuted she goes up 120, comes down smoking and falls as from a knife. Then the body lies blinking for 32 steps, and only then the next one drops.
  - So Tyra takes longer to come back, as in the arcade: 3 to 4.5 seconds from the hit, where it was 1.6. Under a low top of the view she goes up less. The drop from the sky was right as it was, 14 steps.
  - Not in the clip, so by eye: the pace of the sword's, and the second common death, which goes along the first one's path. Walter's falls were other pictures and waited for a clip of Marco: above.
  - The sheet is cut at fixed places (`TYRA_DEATHS` in `tools/sprite_art.py`), so painting it again over the same frames is all it takes.
- **The blow with the butt of her gun** draws no blood and bursts nobody: the soldier falls as in the player's `culatazo.png`, one way hit from the front and another, with his helmet flying off, hit from behind. She has two blows, which take turns, and the one with the shovel still bleeds. The natives and the Japanese soldiers fall with no blood either, with the falls they had, and the bats as from a shot.
- **The weapons of both hands**, the second batch of her sheet: standing, running, jumping, up, down, crouched, the shots of each weapon, the grenade and the two blows. Until now they were the GBA's, with its red fire, which is why the sheet's yellow one was not seen but with the pistol. Where each picture goes and in what order are the arcade's, from another clip of the player's of the same day: the recoil of the shotgun and the rocket launcher, and the shovel's and the butt's blows, also with the pistol, whose last picture was out of its place. The butt's takes the same 20 steps in both games. What she does by herself after a while, on a parachute and getting on the slugs is still the GBA's.
- **Walter's and Tyra's cries as they die** are the game's own again, as the player asked: songs 39 and 40 have no file in `sounds.ini`.
- **Fixed: Tyra left stretched**, as she drops from the sky, for the rest of a part (the player's bug mark). It came of changing the part, with the test menu's Go to, in the half second before her death ended: she started coming back in the old part and the new one took her in the middle. In normal play it takes a part that ends while one is dead, as may happen with two players when the other one walks out; not seen there. Now that death costs its life and she comes in with the new part, and with no lives left the continue no longer comes over the fade. A death cut short by a change of part also costs its life now, where it was free and left the life bar at 0.
- Checked, measured and not played: the bug made again with Go to 58, 66, 74 and 82 frames after a death, before and after; each death forced on the ground and in the air, in pictures, and the real hits of a knife, a sword, a bazooka's rocket, the train's beam and a ray of the final boss; 24 blows on soldiers from both sides; the machine gun, the shotgun and the rocket launcher fired ahead, up, crouched and down; each new picture beside the GBA's frame it takes the place of; and four random games of 3,000 frames, one with two players. Not tried: the wide ray of the final boss, whose record was read from the ROM, the other weapons, and the butt on natives, Japanese soldiers and bats. After the clips: each death again on the ground and in the air, pictures of all of it, for the first and the second player; the change of part 66 and 150 frames after a death; the last life, whose Continue comes once the body is gone; Walter's as it was; and three random games of 3,000 frames.

### Tyra with all of the arcade's frames, first batch: her legs, the pistol, the grenades and the knife

Tyra is drawn from the player's full sheet, `aliados/tyra full.png`, Fio's arcade animations made into hers. It goes in batches, so that each one can be looked at. This one has 101 of the 288 frames that her animations show on the GBA, and 196 pictures in their place.

- For whoever plays: running has 12 pictures in place of 6, the arms go up and down again in a jump, the pistol comes back down after each shot, to the front, up and crouched, and the grenade, the reloading, the knife and going about crouched have the ones in between too. The fire of the pistol is orange and white as in the arcade, where the GBA has it red.
- Not yet: the big weapons in her hands, vehicles, the parachute, deaths, and what she does by herself after a while. Those are the GBA's as before, in the same colors, so they go together with the new ones, as the machine gun with the new legs.
- The player saw the shot move a little, and recorded Fio in the arcade to compare. The third picture of the shot to the front was 3 pixels too far back, and the fourth of the crouched one 3 too far ahead, as those the GBA has no frame for were placed by how much they look like the ones next to them. Each of Fio's pictures was found in that clip and hers go where those go: those two, the last one of the shot upwards, one of the run's legs, all of aiming and firing down in the air, and most of the jump ahead, by 1 to 5 pixels.
- The shot's pictures go at the arcade's pace, the first three a step each and then two, as far as the GBA's shot lasts, 13 steps against the arcade's 18, with its end quicker.
- In a jump straight up her arms rise as she goes up, are up at the top and come down with her. It was the other way round, a guess, as the sheet has them in the opposite order. The jump ahead and stopping after a run or a fall go by the clip too.
- Only pictures: what she does, how fast and what she hits are the same. `Tyra` in the options' VIDEO, on as it comes (`tyra_art` in `settings.ini`). For the first and the second player.
- What an enemy leaves as it dies stays behind the player's soldier, as it was. The same goes now for the slugs' pictures, whose place among the sprites was not kept either, by reading the code: a test room with tanks looks right, and blood over one was not looked for.
- Checked, measured and not played: the same buttons with it on and off, 360 steps of standing, running, firing, looking up, crouching, throwing and three jumps, with the player in the same places all along and each picture on the GBA's; the two knife attacks, on foot and crouched, the reloading and others, made to play one by one; taking a weapon, whose light blue is the same; Tyra as the second player; boarding a tank; and four random games of 5,000 frames as her, in Mission 1 part 0, Mission 3 parts 0 and 1 and a test room, which ended well. After the clip: each picture on screen was found again in the game, step by step, in shots to the front, up, down in the air and crouched, a jump straight up and one ahead, and the soldier's place is the same through each shot, where the third picture was 3 pixels off before. Three random games of 3,000 frames ended well. The knife, the reloading, the standing grenade and drawing the pistol are not in the part of the clip looked at, its first 23 seconds, so those between the GBA's frames are still placed by likeness.

### The poison maggots and the recruits with the arcade's pictures

- The maggots of Mission 3 and the Dungeon, from `29137.png`: crawling, falling, rolling, in a pile, rising, burst and stepped on, with the frames between the GBA's, and pictures of their own for a slope and for each eighth of a turn as they roll, where the GBA turns one. Their gas is still the GBA's, until the player brings it. A pile in front of a native is now drawn in front of them, as in the game's own order.
- The young prisoners of Mission 1, from `RECRUIT.png` and `prisionero recluta.png`: walking, running, with the rifle and saluting. The sheets have no more, and what is only of this game, tied, let go, caged and in the sack, stays the GBA's, at the player's word.
- `Maggots` and `Recruits` in the options' VIDEO, on as they come (`maggot_art` and `recruit_art`). Only pictures.
- Checked, measured and not played: from the player's saved states, the same frames with them on and off, for each thing they do, the slopes and the rolling both ways among them; and in the random games above.

### The old prisoners and Allen Jr. with the arcade's pictures

The old prisoners, with Hyakutaro and Rumi among them, and Allen Jr., the boss of Mission 5 part 15, are drawn from the sheets that the player brought, `REHENES.png` and `ALLEN JR.png`.

- For whoever plays: the same moves with the arcade's colors and more pictures between the GBA's: tied, hanging and on the trunk, let go, walking, giving what they have, saluting and running off, with the ropes, the trunk and Hyakutaro's shot. That one is blue and larger than the GBA's, 26 by 18 against 12 by 6, and takes the sheet's two sizes by turns, one a step (that rhythm is a guess, as the sheet has the two and no clip was at hand). What it hits is the same as before. Allen has all of his: the laugh, the gun, the jumps, losing it, the knife and the death.
- The officer of the first scene's boat is in Allen's sheet too, with his khaki shirt, so he goes with `Allen Jr.`.
- The young prisoners of Mission 1 have pictures of their own and stay as they were, for now.
- Only pictures. Two rows in the options' VIDEO, `Old prisoners` and `Allen Jr.`, on as they come (`prisoner_art` and `allen_art` in `settings.ini`).
- Checked, measured and not played: from the player's saved states, 12 stretches of 2 to 7 seconds, the boat's among them, new and old side by side at the same frames; one prisoner made to play 20 of the 34 animations, and Allen 20 of his 36, all in the GBA's place; the ball at three angles; Allen losing his gun and dying; his hit with the gun in his hands, which goes on with its own sheet; and three random games of 5,000 frames, in Mission 5 parts 15 and 16 and Mission 2 part 0, which ended well. No picture was missing in any of them. The arrival of Rumi in her own part was not reached: hers was seen by making another prisoner play it.

- ARCADE is always in Hard, and MS6-MS7 too, as it is ARCADE with more, at the player's word. So enemies attack more often, and the bosses have the lives that `arcade_difficulty.ini` gives for Hard. In
  CUSTOM and ORIGINAL it is still chosen, and what was chosen there comes back on leaving ARCADE. In those two modes a new file's Difficulty stays on HARD and says so, and the row of the options says it is the mode's.
- The other ways of the missions are open from the start, without the six cards that open them, at the player's word: in Mission 1 the door to the training camp, in Mission 3 the ruins' steps, the false wall in them
  that hides a passage, the cave's two doors and its poison gas, which is gone, and in Base Camp the Dungeon, which still waits for Mission 5 to be won. `Open paths` in GAMEPLAY, a new rule: on in ARCADE and MS6-MS7, off in
  ORIGINAL, and CUSTOM chooses, on as it comes. The cards themselves are still found and kept, and the list of cards does not change.
- Base Camp's MODES shows both, with lives and credits in one line for the room.
  Measured with no window: the four modes one after another, with the difficulty in the game's memory and in the settings each time; a new file in ARCADE with NORMAL asked for; and each way with the rule on and off: the
  three doors taken to their rooms, the passage walked from both sides, the steps, the gas, and the Dungeon entered from Base Camp's list. Not played yet.

## 2026-12-22

- The big weapons as in the player's clip of the arcade, one by one. The flame shot is another one: a dark red disc, a tongue of fire and eight clouds that grow, rise and go out, 39 steps in all, with each picture and
  place read from the clip, ahead, up and down. The shotgun has the colors of the first games, turns the whole screen white for a thirtieth of a second as it fires, as the arcade does, and its smoke stays longer.
  That white is an option of its own, `Big shotgun flash` in VIDEO, on as it comes: at the player's word, as a flash can bother. Without it the blast shows from its first picture (seen both ways in the test room).
  The rocket leaves a puff every 16 pixels and not one over another. The machine gun's bullets end in the arcade's orange splash. The laser goes out as the thin one, fading.
  And a fault of the game's own, in both lasers: as the beam ended it came back whole for a thirtieth of a second. Not with `Weapon effects` on.
  Measured in the test room, in pictures beside the clip: the five ahead, and the flame, the shotgun and the laser also up and down; the second player's shotgun and flame; and six random games of 7,000 frames, one with
  `Weapon effects` off, that ended well. Not played yet.
- The yellow slug is quick and jumps high, by the player's word and clip: 4 pixels a step for 3, and a jump of 67 for 38, up and down in 20 steps. With `Arcade tanks` on, so in ARCADE and MS6-MS7, and
  ORIGINAL keeps the game's. The normal one is not changed: its speed, 2.6, and its jump, 38, are already the ones in the clip. Measured in Missions 1 and 2, the second one on its slopes and jumping both ways, and in two
  random games of 7,000 frames. Not played yet.
- The big weapons, at the player's word: the heavy machine gun, the shotgun, the rocket launcher, the flame shot and the laser of the large letters. The game had them half made:
  their ammo, their voices and their capsules were there, but the capsules gave the pistol. Now each fires what its normal one does, larger: the shotgun reaches 120
  pixels for 88, the laser's hit is twice as tall and the flame shot goes a little further. By the player's word they hurt as the normal ones in the mode ARCADE, and half as much again
  in MS6-MS7, as in Metal Slug 6 (the Namu wiki): the shotgun 300 for 200, a rocket 45 for 30, a bullet 15 for 10 and the laser 12 for 8, and the flame shot the same in both, as there. The pictures are the player's sheet's, `fx.png`. The shotgun's, the rocket's
  and the laser's hits were in the ROM, made for them and never used. Six places of the missions give one in place of what they had: H near the top of Mission 1's climb and in
  Mission 5 part 11, R from a prisoner of Mission 2 part 0, F in the crate of Mission 3 part 1, which had a drop shot, and S and L in Mission 4 part 1. The test menu gives them too,
  and they work with two weapons, thrown, and for the second player. `Big weapons` in the options, a new rule of the modes: ARCADE and MS6-MS7 have it, ORIGINAL has not. `Big weapon power`, another, is the damage, for CUSTOM to choose, and is on there as it comes.
  Measured: each one's damage on a tank with that on and off, and the machine gun's in ARCADE and MS6-MS7, each capsule taken, both players firing at once, five of the six places seen with theirs (not Mission 2's, whose prisoner did
  not come out by just moving the soldier there), the five normal weapons the same step by step with it on and off, and eleven random games of 5,000 to 7,000 frames that ended well. Not played yet. How the flame's clouds
  go was made from the normal one's, with no clip of the big one to measure (measured since, above).

### The Slug Flyer's shots and smoke, as in Metal Slug 3

From the player's clip of the arcade's, who said the plane's bullets were not those. They were not: this corrects the entry below.

- Its bullets are small blue ovals that turn as they fly. They are in the Metal Slug's sheet, under "UNUSED" and in orange, and the game's own small balls are the same ones, smaller.
- The fire of its gun is blue. Its sheet has it in orange, which is what the plane had since this morning.
- Its missile drops with its nose down, comes up and levels out, with its flame from the start, and leaves puffs of gray smoke, the player's `estela de humo.png`. The streaks of smoke that it left are of the launch, and now stay under the plane and go with it.
- On throwing the plane at the enemy a cloud comes out of the cockpit, and the canopy flies up and back with light edges. These and the smoke go with `Arcade enemies`, as the game shows none of them.
- Only pictures. The game's missile lights in half the arcade's time, so its tilts go at twice the speed.
- How it was checked, with no window. Measured in the clip, picture by picture: the ovals and their turn, 67.5 degrees a step, the missile's tilts, 0.89 to 0.98 of their pixels, and the places of the launch's smoke, up to all of them. The cloud's and the canopy's places are the ROM's and by eye over the clip. In pictures next to the clip's: firing, a missile, and leaving the plane. The same two tests with the option on and off have every actor alike on each step. Not done: the seat that the arcade's soldier leaves on, which is in no sheet. Not played.

### The Slug Flyer, with the arcade's pictures

- The plane of Mission 5 is the Slug Flyer, and is now drawn from the player's sheet of it, `art/sprites/vehiculos/Slug Flyer.png`. The game's pictures of its body are the sheet's, but with the two darkest colors in one black: they are two again, so its shadows are back.
- Its gun is its own, a ball with a barrel at 32 angles, where the game has the tank's, and its fire is orange, where the game's is blue. Its bullets are the other slugs' blue ones, where the game has small balls.
- Its missile drops with its nose down and levels out as it lights, with two small flames first, where the game has one picture of it. With `Arcade enemies` it leaves smoke behind, and on throwing the plane at the enemy, with L, the canopy flies off. The game has some pictures of both and shows none.
- The parachute one comes down on after losing it has the arcade's colors, darker and with more shades.
- Only the pictures change, with the same option, `Slug effects`, `slug_art`, and the bullets with `Weapon effects`. With this the four slugs are done.
- By eye, with no clip of the arcade to measure: when the missile shows each tilt, how often it leaves smoke, and the way the canopy goes. That its bullets are the blue ones is also a choice, by what the player said of the slugs', as its sheet has none.
- How it was checked, with no window. Measured: the 40 pictures of the body, the 11 of the gun as it flies off and the 21 of the parachute fall on the game's pixel for pixel, 0.98 or more, and the only colors that change in the body are the dark ones; the same tests with the option on and off, flying, firing and throwing the plane, have every actor alike on each of 431 steps. In pictures: flying each way, the gun ahead and down, the missile, the plane thrown and the parachute. Two random games of 4,500 frames, in the air battle and on the bridge, ended well. Not tried: the second player's plane. Not played.

### The Slug Gunner, with the arcade's colors, its jump and its cannon's smoke

- The walker, which Mission 3 has and Mission 5 at times, is the SVW-001 Slug Gunner of Metal Slug 5. The game already had its pictures from there: nearly all of its 269 frames are those of the player's sheet, `art/sprites/vehiculos/SVW001 Slug Gunner.png`, pixel for pixel. So what changes is little.
- Its pistons and rods are gray, as in the arcade, where the game has them in brass.
- In a jump its legs move: they fold as it goes up and reach for the ground as it comes down. The game has those pictures and never shows them, by a slip of its own: it works out which one to show and then writes the old one over it, so it goes with its legs still.
- Its cannon's smoke has its tail, which the game cut off, and its machine gun's bullets are orange, as the sheet has them, and not the blue ones of the other slugs. The cannon's flash and hot shell were already the SV-001's, and are the same in this sheet.
- Only the pictures change, with the same option, `Slug effects`, `slug_art`, and the bullets with `Weapon effects`.
- Left out: the casings that fall as it fires, which the sheet has and the game does not show, as there was nothing to see where and when they fall. Which picture of the legs goes with which moment of the jump is a guess, from the sheet's order and how fast it goes up or down, with no clip of the arcade to measure.
- How it was checked, with no window. Measured: each frame looked for in the whole sheet, and each cloud of the smoke placed where the game's falls on it, 0.98 or more alike in all but the first flash; standing, walking, firing and turning, the walker differs from the game's only in those three colors, but for about a hundred pixels in 30 pictures; the same three tests with the option on and off have every actor alike on each step, but for which frame the game has loaded. In pictures: walking, turning, the machine gun ahead and up, the cannon on the ground, low and in the air, jumping, standing low and with a second player. Three random games of 4,500 frames with it ended well. Not tried: its end, and the second player riding one. Not played.

### Three marks of the player's: the tall tank's end, the cannon in the stump and the soldiers at a window

- The tall tank, the Sarubia, broke with two animations one after the other, which are two different ends of the sheet. Now it has one of the two, by chance.
- The cannon in the tree stump of Mission 2 fires as the Di-Cokka, as the player asked: its shell always, and with `Arcade enemies` also the charge before the shot, the flash and the smoke. When it fires, how fast its shell goes and what it does are the same.
- A soldier with a bazooka at a window, hit by a rocket, the iron lizard, a grenade or anything else that blows up, leaps out in flames and falls to the floor. By the flame shot or the fire bomb he burns as he falls and runs, as the soldiers do in the air. By bullets, the shotgun, the knife or a tank's shell he still hangs over the sill.
- A shot that ended could bleed, if it took the place of a dead soldier of a window in the game's list. Seen in the log, and corrected.
- How it was checked. Measured from the player's three marks, with their own buttons, in pictures: both ends of the tank, each by itself; the stump's cannon with its four pictures; and the window with the rocket, the flame shot up, the machine gun, the shotgun and the knife. The iron lizard, the grenades and the fire bomb go by the same rule and were not tried one by one, and the blood of the shots was not looked at again. Not played.

### The Black Hound, with the arcade's pictures

- The black tank, which Mission 4 has and Mission 5 at times, is the SV-III Black Hound of Metal Slug 5, and is now drawn from the player's sheet of it, `art/sprites/vehiculos/SVIII Black Hound.png`. It has its volume back: the browns of its wheels and its darkest grays, which the game draws all in one black.
- On a slope it has a clean picture at each of 19 angles, as the SV-001, where the game turns its flat one by itself. The sheet has it on flat ground alone, so all of those are the flat ones turned. A jump has its four shapes.
- Its launcher is the arcade's tube, whole, at each of 32 angles, where the game shows part of it, turned by itself. A shot has five of the arcade's pictures of fire, which light all the tube, where the game has three.
- What the SV-001 got it has too, as on the GBA they are the same: the cannon's flash, smoke and shell, at the slope's angle, and the dust. Its missiles are the enemy chaser's, as they were.
- 103 of its frames are the sheet's. For the other 77, as those of a hit, the sheet has no picture: they are the game's own, with those colors put back.
- Only the pictures change, with the same option, `Slug effects`, `slug_art`. The walker and the plane are still the game's.
- How it was checked. Measured: each of the 103 falls on the game's frame pixel for pixel, but for its colors and for one, B8, that takes the sheet's other picture of the tracks in a jump. The colors put back, tried on 26 of the sheet's pictures with those left out of what it learns from, are right in 99.6% of the pixels. In pictures, with no window: getting in and out, standing, driving, a jump, standing low, the cannon, the launcher ahead, up, back and between, up and down the log of Mission 2, a hit, the red blink and the end, and the second player's. The same tests with the option on and off have every actor alike on each step, 2,324 lines of them. Three random games of 4,500 frames on the windowed path ended well. The SV-001's picture is the same as before, pixel for pixel. Not played.

### The Metal Slug's body, with the arcade's pictures, slopes and all

- The SV-001 on a slope is drawn with pictures made for it, at 19 angles, from 45 degrees down to 45 up. The game turns its one flat picture by itself, which breaks its thin lines and leaves jagged edges. On flat ground the two have nearly the same pictures, so there little changes.
- What the game lacks and the arcade has: a jump has its four shapes, with the wheels hanging more at the top, where the game stops at the second; standing low, the cannon is out, where the game hides it; and getting in and out, the hatch closes, folds as a fan and is shut in five pictures, where the game has three.
- The cannon's flash and smoke go at the slope's angle too, with the sheet's own pictures for a gentle slope and a steep one, up and down.
- The red tank, the second player's blue one, the blink on being hit and the red one before it blows up keep their colors, and what `palettes.txt` changes of the tank reaches it.
- Only the pictures change, with the same option, `Slug effects`, `slug_art`. The black tank has its own entry, above, and the walker and the plane are still the game's.
- Which are not the sheet's own: it has standing, standing low and getting in at every angle, and all the rest, driving, jumping, firing or being hit, only flat and at about 14 and 45 degrees. For the angles between, those are its nearest picture turned a little, in a larger size first so that its lines stay whole. On the steepest slope so are landing and being hit, as the sheet has another number of pictures there.
- How it was checked. Measured: the game's frames of the tank are the sheet's, pixel for pixel, but for the low ones and their cannon and two of the hatch, which gives each one's place; of the sheet's 889 pictures on a slope, 484 fall exactly where the flat one turned says and nearly all the rest within a pixel, so the tank does not tremble as the angle changes; and the angle used here is the game's own in 3,689 samples of driving, falling and jumping. The jump's shapes and the hatch's times were found in the player's new clip of the arcade, step by step. In pictures, with no window: up and down the log of Mission 2, off its ledges, a jump, the cannon on a slope, the gun, getting in and out, a hit, the tank lost and the second player's. The same test with the option on and off, twice, has every actor alike on each of 170 steps. Four random games of 4,500 frames on the windowed path ended well, and one took 33.7 seconds with it and 33.8 without. Not played.

### The Metal Slug's gun, cannon and dust, with the arcade's pictures

- The first of the slugs, the SV-001, and first what it does: its body has an entry of its own, below. From The Huntress's sheet of it, `art/sprites/vehiculos/Metal Slug.png`, and the player's clip of the arcade.
- Its gun is drawn at each of its 32 angles, where the game turns one picture by itself with jagged edges, and its flash has the arcade's four pictures, a ball, a leaf, a thin one and a last streak, with a picture of nothing between the leaf and the thin one, where the game has two. A shot takes the same five steps on the GBA and in the arcade, so each bullet leaves with the same picture of the flash as there. Losing the tank, the gun flies off with the arcade's pictures. The red tank's gun, the second player's and the blink on being hit keep their own colors, and what `palettes.txt` changes of the tank reaches it.
- Its bullets burst with the arcade's 10 pictures where they end, on the ground, against a wall, under a ceiling and on whoever they hit. The game has 5 and 4.
- The cannon's flash and smoke have their 16 pictures, a step each, with the tail of the smoke, which the game cut off, in the arcade's colors. The game shows 10. The smoke stays where it came out. In the air, the flash with no smoke is the arcade's too.
- The shell leaves the cannon white and cools as it goes, through yellow, orange and red to dark, one of 10 pictures, and points where it goes at each of 32 angles. The game's is always cold. It is not seen in its first step, as in the clip, where it comes out of the flash's second picture. Its explosion starts at once with the tall flames, without the 6 small pictures that a grenade's starts with, as in the clip on both of its hits.
- Driving on the ground, dust rises behind its tracks, a cloud every now and then, that stays where it rose. The game has none, so this one goes with the game modes, with `Arcade enemies`. In the clip a cloud follows another after 4 to 17 steps, with no rule found, so here it is at random.
- Only the pictures change: where the bullets and the shell go, what they hit and how hard is the game's. All the vehicles' bullets have those bursts, and the plane's gun, which on the GBA is the tank's own, has these pictures. The walker's gun and cannon are still the game's, until its own sheet.
- `Slug effects` in the options' VIDEO, `slug_art` in `settings.ini`, turns it off at once.
- How it was checked, with no window. Measured in the clip: each frame of the dust was found in it, most with 90% of their pixels or more, which gave where each goes and that it stays still, the shell's angle and heat on each step, and the explosion's first frame. The game's pictures next to the clip's for the cannon, the flash and the dust. The same test with the feature on and off, twice: every actor at the same place, speed and state on each step. Walls were looked at with the soldier's bullets, which end by the same code, in a closed room; the burst under a ceiling was not seen. Eight random games of 9,000 frames on the windowed path, among the tanks and in levels, ended well. Not played.

## 2026-12-21

### The M-15A Bradley, the arcade's missile launcher, an enemy that this game did not have

- A new enemy for the editor, in its list of vehicles as "M-15A Bradley" (`bradley` in `spawns.txt`): it comes only where you put it, as the Di-Cokka. The player asked for it with a clip of the arcade, which is what all of it was taken from.
- What it does, as in the clip. It stands for a while, then drives: back a stretch after a volley, and the next time closer to the soldier, up to about 130 pixels from him. It sets its launcher up or down, which takes it a second, gets ready for another second with fire at its back, crouching and dark, and lets go of six missiles, one every 18 steps, each from the next of its four tubes. With the launcher up they go over in a curve and take 38 steps to land; with it down they go low and fast and land in 19. Both land about 150 pixels ahead of it. With the soldier nearer than 126 pixels it fires low, and if not the other way than the last time. With the soldier behind it, it turns around.
- A missile blows up close over the ground, on a soldier, or on a wall, and hurts whoever is next to where it lands. Each leaves a trail of smoke, a puff every two steps: each puff plays its 16 frames from when it is left, a frame a step, going up a little, so the trail thins out from its far end, one puff after the other.
- It has twice the life of the Girida-O, 700 in Normal (as much as it since 2026-12-29). Hit, it blinks as every enemy here, and a strong hit, 30 or more, rocks it. Beaten, it comes apart in 20 frames under an explosion, lies as a wreck for a second and blows up. Getting ready it has the player's recording of it, `sonid lanza misil` (`bradley charges` in `sounds.ini`), stopped if it is beaten then. Its launch is the enemy bazooka's sound, which is the one the clip has there (found in its sound at each launch), its missiles land with the enemies' shells' sound, its engine is the tanks', and its wreck's sound is the Girida-O's.
- Its pictures are Gussprint's sheet, `art/sprites/vehiculos/M-15A ''Bradley''.png`: standing, driving and stopping with the launcher up and down, raising it, firing, coming apart, the fire of a launch and the missile. The missile coming down steeper than the sheet has it is the same picture turned over, which the clip shows is what the arcade does. The trail's puffs are not in that sheet: they are the player's `art/sprites/estela de humo.png`, 16 frames, brought after trying it. Turning around is from the sheet's frames of the Bradley of Metal Slug 4.
- How it was checked. Measured against the clip, 60 pictures a second: the sheet's frames were found in each picture of it, 97% of their pixels the same, which gave what the tank shows on each step, where each frame of fire goes, which tube each missile leaves from, and each missile's place step by step. Then the game's pictures next to the clip's, with no window: the launch up and the launch low have the same frame of fire and the same missile at the same place on each step, and the missile lands on the same step. Also measured: it turns, raises and lowers, backs off and comes closer, with one and with two of them at once, looking left and right; machine gun, rockets and the shotgun break it; a missile takes 20 of the game's life, or the life in the arcade's rules; in Mission 1 from a copy of `spawns.txt`; the editor's icon; and the Di-Cokka beside it as before. Four games of 9,000 frames of random buttons on the path the game is played on, in Mission 1 and in the test room, with one and two of them, ended well, with 53 volleys, 11 wrecks and 12 turns between them, and one more with a Di-Cokka. Its sounds are from the log, not heard.
- After the player tried it, the same day: the smoke of a missile looked the same all along and went all at once (the player's word: in the arcade each puff plays as it comes out, so they end one by one). It was the launch's cloud made small, speckled from the start, as the sheet has no smoke for the trail; the player then brought the arcade's, `estela de humo.png`. Its frames were found in the clip with 95% of their pixels, one on each step, the puff going up a row every two or three steps, and a new puff every two steps (13 pixels apart where the missile goes at 6.7). Measured: the smoke by columns ahead of the tank is the same in the clip and in the game at four moments of a low volley, in how far it reaches and in how much there is. The missile is now put at each place of its way and not moved by a speed, as the game's move in the air took a fall of its own off it: it blows up on the same step as in the clip both ways, where it was up to two steps off. And the sound of getting ready, which the player brought. Six more games of random buttons ended well.

### The heavy machine gun's bullets, with the arcade's pictures

- The first of the weapons' effects from the player's `art/sprites/fx.png`, Gussprint's sheet of every weapon's effects. The heavy machine gun's bullet is drawn with the arcade's picture for the angle it flies at, one for each 64th of a turn, in the arcade's colors. The game has only the one flying to the right, which is the arcade's pixel for pixel in brighter colors, and turns it by itself, with jagged edges at any other angle: firing up, down, and sweeping from one to the other.
- The slugs' gun, which on the GBA fires that very bullet, has the arcade's own for it: the same shapes in blue, from the player's sheet of the Metal Slug (`art/sprites/vehiculos/Metal Slug.png`, The Huntress's, "PROJECTILES", "MS2"), as the player asked. Its flash at the muzzle was blue already. Without that sheet it has the machine gun's.
- Where the bullets go, how many and what they hit is the game's: only the picture changes. The muzzle's flash is part of the soldier's own frames and stays, as does the spark where a bullet ends, which the sheet does not have for this weapon. The sheet's yellow ovals are not used: they are the bullets of the fat soldier and of the big machine gun, which this game does not have.
- `Weapon effects` in the options' VIDEO, `weapon_art` in `settings.ini`, turns it off at once.
- How it was checked, with no window. In pictures, the same test with the feature on and off, side by side: bullets ahead, up, down from a jump, and at each angle of the sweep are at the same places, pointing where they fly, with the head first. The tank's gun, fired from a tank in the test room, has the blue ones, pointing where they fly, and the soldier's stay orange. Five random games of 9,000 frames on the windowed path, three with the machine gun (about 195 bursts each) and two among the vehicles, ended well. The walker's and the plane's guns were not looked at. Not played.

### The rocket launcher's rocket, with the arcade's flame and its trail of smoke

- The second of the weapons' effects from `art/sprites/fx.png`. The rocket is drawn with the arcade's pictures: the same rocket, which the game has pixel for pixel, with the arcade's flame, long and short by turns, about 18 pixels longer than the one the game cut it to, and in the arcade's colors. Fired up or down it is that picture turned a quarter, with clean edges, where the game turns its frame by itself. It is at the same place as the game's in all four directions.
- It leaves a trail of smoke, as in the arcade, which this game does not have: a puff every two steps from when its engine lights, each playing the sheet's 16 frames, a frame a step, behind the soldier and the enemies. As smoke the GBA lacks, it goes with the modes' rule `Arcade enemies`, as the mortars' shells: off in ORIGINAL.
- Not changed: the blast of smoke at the launcher, which is not in the sheet, and the explosion, which already was the arcade's. The round rockets under them in the sheet are the fat soldier's, and the big and "Nuke 'Em" ones are for the big weapons, later.
- The trail's pace is the one measured for the Bradley's missiles in the player's clip of the arcade, which have this very smoke. There is no clip of the rocket launcher to measure its own.
- How it was checked, with no window. The tool compares each of the sheet's 8 pictures with the game's frame: the rocket's body is 99 to 100% the same, at the same place. In pictures, with the feature off and on: ahead, to the left, up and down the rocket's body is on the same rows and columns. With `Arcade enemies` off the rocket has the new flame and no smoke. Four random games of 9,000 frames on the windowed path, three with the rocket launcher (about 160 rockets each), ended well. Not played.

### The shotgun's blast, in the first games' colors

- The third of the weapons' effects. The game's blast already is the arcade's: its 13 frames are the sheet's "SHOTGUN SFX Normal" pixel for pixel, and the 13 for a shot up the same ones turned. What differs is the palette: the game has the one the sheet calls "MS5 Palette", gray smoke and a pale fire, and the sheet gives next to it the "Original Palette", of the games before it: dark brown smoke and a deeper orange. The player saw both and chose this one. The blast is now drawn in the original one, each of the game's 15 colors changed for the one at its place in the sheet's swatch.
- Only the colors change: the same frames, on the same steps and at the same places. With `Weapon effects` off it is the gray one again.
- How it was checked, with no window. The tool finds each of the game's 13 frames in the sheet, 99.8 to 100% of their pixels, and pairs the game's 15 colors with the swatch's one to one. In pictures of the same test with the feature off and on, over 58 steps of shots ahead, up, down from a jump and to the left: what the blast changes on screen is the same pixels in both, on every step. Four random games of 9,000 frames on the windowed path, two with the shotgun (about 120 shots each), one with rockets and one with the machine gun, ended well. Not played.
- A mistake of the same day, found with this and fixed before anyone played it: the rocket showed each frame of its animation a step late, as the frame was read from the wrong place of its record.

### The laser, the enemy chaser and the iron lizard, with the arcade's pictures

- The next three of the weapons' effects from `art/sprites/fx.png`, asked for together by the player.
- The laser goes round four colors, red, green, blue and yellow, one a step, where the game has the first three. All of it is in the color of that step, ball, beam and what fades of them, where the game mixed two as it fades, and in the sheet's colors, whose blue is a purer one. What it does to who it hits is in the beam's color and plays the sheet's 6 pictures, light and dark by turns, where the game has 3, always blue. Its shapes and its places are the game's, which were the arcade's already.
- The enemy chaser's missile has its flame whole, where the game cuts it, and clean edges at every angle. The sheet has it only flying to the right, so its 64 angles are made here from those two pictures: they are not the arcade's own. It leaves the rockets' trail of smoke, which goes with `Arcade enemies` as the rocket's.
- The iron lizard sinks on its wheels as it lands, comes up, lights its engine in a burst of blue fire with drops, and runs with a long flame, where the game has two pictures of it running with a stub of flame. And it leans with the ground, up or down, gently or steeply, where the game keeps it level on any slope. It lands, runs and hits as before: the landing is over in 2 steps, and the engine in 4 more, as the game has it running at once.
- The rocket, the missile and the lizard now come out from behind the flash at the muzzle, as in the game. Since the rocket of this same day they were drawn over it.
- Left out: the big laser, the X-ray one and the thunder shot, the big missile, and the bombs with legs, the fat soldier's.
- How it was checked, with no window. The laser's ball and beam fall on the game's very pixels on every step compared, 17 ahead and 8 up; as it fades going up it has one pixel more every 16, which the GBA loses as it turns the picture. The lizard's four pictures thrown up are the game's, 95 to 100% of their pixels, and with `Weapon effects` off what is on screen is the game's, 0 pixels apart over 58 steps. In pictures: the three weapons ahead, up and down, the laser to the left, the lizard on a steep ramp of Mission 4, on one going down of Mission 5 and on Mission 1's first, where it leans with each. Four random games of 9,000 frames on the windowed path, three with these weapons (238 bursts of the laser, 178 missiles, 50 lizards) and one among the vehicles, ended well. Not tried: the lizard on a steep slope going down, and any of them with the second player. Not played.

### The last weapons with the arcade's pictures: drop shot, super grenade, the bombs, the BOMB capsule and the crate

- With these, all of the soldier's weapons have what `art/sprites/fx.png` gives for them.
- The drop shot has the arcade's darker grays: its four shapes already were the arcade's, pixel for pixel. The super grenade has its flame whole, 13 columns longer.
- The grenade and the fire bomb are drawn at each angle as they turn, the grenade 32 to a turn and the fire bomb 16, each with its flame trailing its own way, where the game turns one picture, or four, by itself.
- Taking a capsule, of a weapon, a bomb or ammo, opens a ring of light where it was, 6 pictures, which this game does not have, so it goes with `Arcade enemies`. Food and the rest have none.
- The BOMB capsule gets the light that goes over it once a second, as the player's own pictures have on the others. It was the only one with no picture of theirs, and one of theirs would win over it. This one goes with the pictures of the explosions and items and not with `Weapon effects`.
- The crate that capsules come out of has the arcade's colors and all of its pictures, 11 where the game has 7: the player pointed out that the game has it, in fewer colors. It breaks in the same time, and gives its capsule on the same step. The other container of this game, a blue trunk, is not in the sheet and stays as it was.
- Left out: the big ones, the fat soldier's round bombs, the bomb for under water, which the game does not use, and the tank's shell, which comes with the slugs.
- How it was checked, with no window. The drop shot covers the same pixels as the game's on 30 steps out of 30. The two bombs, side by side with the game's as they fly: the same place and the same angle. In pictures: the super grenade ahead, up and down, and the ring as a capsule falls on the soldier. How long the ring lasts, a step a picture, is by eye. The crate, broken with the feature off and on, side by side: the same place and the same steps, and the game's first three pictures are the sheet's pixel for pixel. Six random games of 9,000 frames on the windowed path, with the drop shot, the super grenade, falling capsules, crates and Missions 1 and 2, ended well. Not played.

### The Bradley's missiles stop the soldier's shots, and the iron lizard's explosions are blue

- A missile of the Bradley in the air is now a small barrier, as an enemy's shield: what the soldier fires ends on it, with the bullet's spark and its sound, and the missile goes on to where it was going. Nothing brings it down, and hitting it gives no points and fills nothing of the Rush Blaster's gauge. The player asked for it with a clip of the arcade, where the bullets fired up end on the missiles, which fly on, and the score stays as it was until the tank itself is hit. Before, the shots went through them.
- The iron lizard's explosions are blue, as in the arcade: the same pictures as the normal explosion, each color changed for the arcade's blue. On a vehicle, the large one, which since 2026-12-18 was the fire bomb's orange one; on anything else, the small one, where the game drew its own small frames, already in blue, and now the sheet's, as the rockets' have. Rockets keep theirs, orange, small and large. The player asked for it with a second clip.
- The colors are from that clip: the large explosion's frames were found in its pictures, three explosions, and each of the sheet's 15 colors got the one that most of its pixels have there, about 30,000 pixels in all. The flash's dark disc is that blue-gray too, and its white one stays white, as in the clip.
- How it was checked, with no window. Measured: the soldier under the missiles' curve, firing up, 12 bullets ended on missiles with their sound, the missiles landed on the same steps of their flight, 37 and 38, as in the same test with nobody firing, and the score stayed at 0; firing ahead at the tank from under them gave the tank's points as before. In pictures: the iron lizard on a Bradley, large and blue; on soldiers, small and blue; a rocket on a Bradley, orange as before. Four random games of 9,000 frames against a Bradley on the windowed path, with the machine gun, the iron lizard, rockets and the enemy chaser, ended well. Not played.

### The weapons against the player's clips of the arcade: the grenade, the smoke, taking a weapon, and the super grenade's sounds

- The grenade had a magenta line over it at one of its angles (the player's two marks). It was a box of the sheet's back that reaches down into the grenade's row, cut with it. No picture of the sheet takes that color now.
- The rocket's smoke goes on with no gaps, as in the arcade: a puff each step, where it was one every two and at full speed they came apart. The enemy chaser's stays as it was, with gaps, as the clip has it.
- A capsule goes light blue as it is taken, and the ring opens over it a step later, not at once. Taking a weapon, the soldier goes light blue too, for a step, again two steps later, and then the gun alone. For bombs and ammo the soldier does not, as in the clip. The soldier's and the ring go with `Arcade enemies` and `Weapon effects`; the capsule's is one more of the items' pictures.
- The super grenade has the sounds of the tank's cannon, as the player asked: `disparo de salida cañon slug` as it is fired, where it had the shotgun's, and `disparo de impacto cañon slug` as it hits, where it had the rocket's. They are `super grenade leaves` and `super grenade hits` in `sounds.ini`.
- Not changed: the pistol's bullet that blows up at the tip of the ramp of Mission 1 part 0 (the player's mark). It is the game's own: the same moment, with the player's buttons, gives the same burst on the same step with the port's pictures off and with most of its features off, as the bullet meets the ramp just under its edge. The arcade has the same burst for a bullet on the ground.
- Seen in the clips and the same here: the laser's colors, one each step, the shotgun's blast, the super grenade's missile, and the slug's blue bullets. The slug's flash at the muzzle, its bullets' flames on the ground and its cannon's explosion are left for when the slugs are done.
- How it was checked, with no window. Both marks of the grenade played again with the player's buttons: 90 pictures and no magenta in any. The rocket, the capsules of a weapon and of bombs, in pictures step by step next to the clips, whose light blue was measured pixel by pixel. The super grenade against a soldier and against a tank, with the log of what sounds: the two new files each time. Four random games of 9,000 frames ended well. The light blue was seen with Walter only, not with Tyra or two players. Not played.

### The flame shot up and down as the arcade's, and the end of the one ahead

- Fired down from a jump, the fire goes down and stays there, over the ground, thinning out behind, as in the arcade. Until now it turned and rose over the soldier. It starts below the gun with the dark red flash alone, which then goes ahead of the fire for about a third of a second.
- Fired up, it starts some 16 pixels further over the gun, with the flash ahead of it, and is over sooner.
- Ahead, the last clouds go out quicker: the shot is over in 24 steps, 0.8 seconds, where it took 28. That tail had been guessed, as the first video ended before it.
- The clouds for up and down were the wrong ones of the game's two rows, changed for one another.
- Why: the player's clip of the arcade, with the three shots. Until now up and down had been worked out from the one ahead.
- Damage, reach and rate of fire are the game's, as before.
- Measured: each cloud was found in the clip by its pixels, with its frame and place on each step, 0.8 to 0.97 of them the same while in sight. Put one over the other step by step, the three shots look the same. Up, all but the first two clouds are hidden in the clip by its top and its panel, so those are placed to look like what shows of them. Also seen to the left, ducking and against the first pillar of Mission 1, and eight random games of 9,000 frames ended well. Not tried with two players, or with Tyra.

### Shadows next to a wall

- Standing against a wall or a pillar, a soldier's shadow stays whole. It was cut where the wall starts, which left a few columns of it under the soldier (the player's mark, at the first pillar of Mission 1). At the edge of a ledge or a pit it still ends.
- Measured: the mark played again with the player's buttons, in pictures: the shadow is whole under the soldier and the gun, in front of the pillar, and jumping over the pillar it still ends at its edges.

## 2026-12-20

### More of the arcade's sounds: the rockets' family, what the enemies fire, the tanks' wreck and the diver

- The rocket launcher, the iron lizard and the enemy chaser have the same sound as they leave and the same as they hit, as in the arcade. The iron lizard now has the rocket launcher's shot as it leaves, with its own squeal, which it had alone, and the enemy chaser the rockets' hit, where it had the GBA's large explosion.
- What the enemies fire has the player's new recording as it lands: the ball of the Girida-O and the Sarubia, the Melty Honey's shell, the Rocket Turret's and the bazooka's missiles, the mortar's shell and the soldiers' rockets and grenades. A vehicle blowing up, and the fire bomb on one, keep the GBA's large explosion, which still has no file.
- The Girida-O and the Di-Cokka have their own sound as they break.
- The diver has three: coming out of the water, throwing his rocket and going back under. The GBA had only a splash for the first, and that same splash, in the arcade's recording, is now for whatever else falls in the water.
- All of it goes with `Arcade sounds`, in AUDIO.
- The tanks have the arcade's engine as they drive, `sarubia movimiento`: the Girida-O, the Sarubia, the Melty Honey and the Di-Cokka, which share that sound in the game. It goes round for as long as the game's own does, and ends with it as the tank stops. The file was in the folder where the player records, not yet in the project's, and was copied from there. By its sound it is the same recording as the GBA's (0.98 alike), which a boss uses too, under another number, left as it is.
- Why: the player's five new files and their word of 2026-12-20.
- Measured: each weapon fired in the test room with the sounds' log (five iron lizards, five shots; three enemy chasers blown up, three hits), each enemy that fires with what its shot and its own wreck ask for, and the diver in the player's recording of the bridge: out, the throw 82 frames later, and under 18 after that. The engine: a Girida-O and a Sarubia in the test room, where the file starts two frames after each start of driving and ends as each stops, four and three times in 900 frames. Which explosion is a shot's and which a wreck's goes by whether what made it is gone, measured on eight kinds of enemy. Four runs of 9,000 frames with random buttons ended well, with 139 shots landing, 97 enemy chasers, 25 iron lizards and 14 wrecks. Nothing of it heard by ear: the levels are those of the GBA's sounds they take the place of. Not played yet.

### A soldier killed on the way out no longer shows up dead in the next part

- A soldier killed just before going through a way out died a second time as the picture went dark, and that second death went on in the next part: his body lay for a second at the same place of the screen, in a room he was never in.
- The cause: the game asks for the next part's load as the picture starts to go dark, 16 steps before the part changes, and the port forgot the deaths right there. The soldier was still dying, so a new death started for him, a plain fall, whatever had killed him, and nothing forgot that one. Deaths are now forgotten when the new part comes in, so one that is going on is seen to its end as the picture goes dark.
- The same for every enemy that dies with a sheet's pictures: natives, Japanese soldiers, bats, divers and the rest.
- Why: two of the player's bug marks of 2026-12-20, in Mission 5: a soldier knifed beside his motorbike in part 10, lying in part 21, and one shot at the end of part 15.
- Measured: both marks played on with the player's buttons. In the first, the log had two deaths start for the one soldier, 20 steps apart, the second at the very step of the load's request, and his body in the next part for 28 steps; now it has one, and nothing of him in the next part. In the second, the body stays as the picture goes dark and is gone in the next part. Three runs of 9,000 frames with random buttons ended well, in Mission 5 part 10, Mission 3 part 0 and Mission 2 part 1. Not played yet.

### A black line over the diver as he comes out of the water

- For his first step out of the water a short black line showed over him, to his side. It was the tail of the letter p of "Jumping", the title over that row in the sheet, which reaches three pixels into the row.
- The titles' black, which no picture of his has, is left out of the pictures. Nothing else of the file changes: three pixels.
- Why: the player's bug mark of 2026-12-20, on the bridge of Mission 5.
- Measured: the mark played on with the player's buttons, enlarged step by step, with the line and without. Not played yet.

### The Eaca-B's missiles burn at any angle

- The flame of a plane's missile flickers in three pictures whichever way it points. Until now it only did flying level: at an angle it was one picture, so it looked like a rocket with its fire frozen.
- The sheet has three flames for the level missile and one for each of the other ten angles. Each angle now has the level one's first two, turned to it, behind its own body, and its own as the third.
- In a first version the missile pointing up at an angle looked wrong on two of its three pictures (the player's second mark): its fins reach further back at an angle, and the cut between body and flame took part of them off, a few dark pixels of the level missile's tail came along with its flame, and the flame sat a pixel or two to one side of the missile's middle line. The fins are kept whole now, only the fire is taken, and it goes on the middle line of each body.
- Why: the player's two bug marks of 2026-12-20, in the air battle.
- Measured: both marks' states played on, the second with the player's buttons, in pictures enlarged step by step: the missiles at an angle change their flame at each step, with the same body in all three. In the file, the three pictures of each of the eleven angles have the same outline, pixel for pixel in count. Two runs of 9,000 frames with random buttons ended well, in the air battle and on the bridge, before the second fix, which only changes the pictures' file. Played by the player after the first fix, who found it right but for that one missile; the second fix is not played yet.

### The Girida-O with all the arcade's frames

- The green tank has all the arcade's pictures. Its tracks go round in ten in place of three as it drives, one a step. It lifts its nose as it starts and stops with five of the sheet's eight, up and down again, in place of two.
- As it fires, its hull sinks and comes up again in six steps, and its turret rocks back and returns, where the GBA's did not move at all. The flash of its cannon is the sheet's two discs, and its ball cools from white to red in eleven pictures and then turns dark, where the GBA's had five and then blinked.
- Its turret is shaken for six steps by a strong hit: grenades, rockets, the iron lizard, the shotgun and a vehicle's shell or body. Bullets, fire and the knife do not shake it. At each of the five angles it turns through.
- It breaks in eighteen pictures in place of eight, one a step, the last three under its explosion.
- Its colors are the GBA's own for it, those of `palettes.txt`: the pictures that the sheet and the GBA share are the same pixel by pixel, but for the orange light on its turret, which the GBA did not have.
- When it moves, turns its turret, aims and fires, its life, its ball's path, the red blink of a hit, its turret flying off and its explosions are the game's.
- A row in VIDEO, `Girida-O`, turns it off at once. The editor's picture of it is the new one.
- Not used: the sheet's rows of it tilted up and down a hill and coming over one, as this game's tanks stay on flat ground (the two next to stairs in Mission 1 part 1 never left it in the tests), the turret turning by its front, as the GBA turns it by its back, its second palette, and what the sheet marks as unused.
- Why: the player's batch of vehicles, the last enemy of it. The sheet is The Huntress's rip.
- Measured: the three kinds that the levels have (0x43, 0x44, 0x45) in the test room, each of its parts logged at each step, in pictures beside the GBA's with the row off: driving, starting, stopping, the turn, two shots, hits by the machine gun, the shotgun, a grenade and rockets, and its death. On the steps where both show the same picture, only the turret's light differs. Four runs of 9,000 frames with random buttons ended well, in Mission 1 part 1, Mission 5 part 24 and the test room against rockets and the machine gun: 146 balls fired, 104 shakes, no frame left to the GBA's. A Di-Cokka beside one in Mission 1 is as it was. Not tried: turning the row off and on in the middle of a level, which is the same code as the other vehicles'. Not played yet.

## 2026-12-18

### Rockets and iron lizards blow up large on a vehicle

- The rocket launcher and the iron lizard, as they hit a vehicle, make the same large explosion as the fire bomb on one: tanks, helicopters, planes, the motorbike and the bosses. On a soldier, a wall or the floor they blow up small, as before.
- Both have the sound that the player recorded for them, whatever they hit, in place of the GBA's large explosion's.
- What they hit and how much it takes are the game's: only the picture and the sound change. It goes with `Arcade explosions`, in VIDEO, and the sound with `Arcade sounds`, in AUDIO.
- Why: the player's wish of 2026-12-18.
- Measured: each one fired at a Girida-O, the rocket also at a Melty Honey, and both at a soldier with a shield, in pictures beside the fire bomb's on the same tank. What counts as a vehicle is the game's own rule for the fire bomb, and by the ROM all its vehicles and bosses are made of that. Six runs of 9,000 frames with random buttons ended well, three in Missions 2, 4 and 5, where no rocket came up, and three with the rocket launcher and the iron lizard in hand against tanks and helicopters, with 148 of them blowing up. Not played yet.

### The knife bursts them again, and the tank's shell and the shotgun cut them to pieces

- A soldier killed with the knife bursts, also in the air. The other death, where he is cut to pieces, is for very strong blows: the shell of the tank's cannon and the shotgun. In the air those two burst him, as that one is only drawn for the ground.
- The change of earlier this day, under "The arcade's sounds in place of the GBA's", had the two the other way around.
- Two pictures drawn at the same depth go one over the other as the game has it, the last one drawn in front. It was the other way around, which the Melty Honey showed: its cannon was drawn over its blade, as if it had two, and its blade vanished behind the blast that breaks it.
- With over 16 enemies drawn from the sheets at once, the rest would not have been drawn. There is room for 128 now. Only from reading the code, not seen.
- Why: the player's word of 2026-12-18, with two bug marks and a picture of how the tank goes together.
- Measured: 60 soldiers killed with the knife and 112 with the shotgun, each with its own. The helicopters, the Eaca-B, the Sarubia, the soldiers with a shield, the Japanese ones and the motorbike looked at in pictures. The Di-Cokka's soldier came out over its turret with the new order, and is behind it again, as he was. Three runs of 9,000 frames with random buttons ended well. Played by the player, who found it right.

### The Melty Honey with all the arcade's frames, in Metal Slug 2's dark colors

- The tank with a blade, the blade and the man at its cannon have all the arcade's pictures: it leans back as it starts and dips as it stops, its tracks go round in eight pictures in place of four, its cannon goes up in five in place of three and recoils in five in place of two, and it shakes in four in place of two. The man loads it in fifteen, covers himself in thirteen, and stands up or falls over the edge with the arcade's.
- It breaks in nine pictures in place of five, and its blade in ten in place of five. The sheet has six more of the tank, with the lower half of its tracks cut off, which are left out: in a first version it seemed to float as it died.
- Its shell points where it goes, at seventeen angles to each side, with the arcade's flame, where the GBA turns one picture of it. The smoke of its cannon has sixteen pictures in place of nine.
- Its colors are Metal Slug 2's dark ones, the last of the four in the sheet. The man keeps the green soldiers', those of `palettes.txt`.
- When it moves, aims and fires, its life, its blade's, its shell, the red blink of a hit and its explosions are the game's.
- A row in VIDEO, `Melty Honey`, turns it off at once. The editor's picture of it is the new one.
- The shell stays where it goes as its flame turns from short to long. In a first version it jumped up to 8 pixels back and forth on each step, as part of the flame was taken for its body.
- Not used: the two things that the sheet itself marks as unused, another smoke and shells with no flame. Its shot while driving, which it marks too, stands in for the GBA's low shot, which was not seen to happen.
- Why: the player's wish of 2026-12-18, with the sheet and the colors to use.
- Measured: in the test room and in Mission 1 with the new pictures on and off, driving, firing, hit by rockets and by a machine gun, with its blade broken and shot down: the tank, its blade, the man and the shells are in the same place and state at every step. Five runs of 9,000 frames with random buttons, in parts of Missions 2, 4 and 5 and the Dungeon that have it, ended well, and in three of them it came to fire. The player's two bug marks of it, in Mission 1 part 5, played again with their buttons: the shell goes straight and the tank breaks whole, with its blade in front. Played by the player, who found it perfect after those fixes.

### The arcade's sounds in place of the GBA's

- The sounds that the player recorded from the arcade play in place of the game's: every weapon, the knife, bullets that hit and bounce, the grenade's, the rockets' and the tank cannon's explosions, the tank's jump, its alarm as it is about to blow up, the motorbike, the Eaca-B going by, the enemies' pistols and bazookas, the Sarubia's cannon, the prisoners, what items say, the voice of the missions and the menus. 62 of the game's sounds in all.
- Soldiers scream as in the arcade. Any of four screams, whatever kills, with all of them in use all the time. By fire always the fire one. By an explosion, a grenade or a rocket, one of two, half and half: the explosions' own or the fire one. The three screams from before are gone, and so is the game's own voice. The soldiers on a tube, at a window and in the Di-Cokka's hatch, who died in silence, scream too.
- The deaths by the knife, the tank's cannon and the shotgun changed too: see "The knife bursts them again", above.
- What the GBA has no sound for: the helicopters as they fly, the R-Shobu's bombs as they fall and the knife on a shield.
- Allen keeps the game's voice, as the one here is Allen Jr., with the same lines but higher. A first version also had the tank's brakes and the soldiers' cheer, which are out by the player's word.
- Each one is as loud as the game's sound whose place it takes, so nothing of the balance set before moves.
- `sounds.ini` says which file goes with each sound, one or several at random, and how loud each file is. It also has the list of the game's sounds that have no file yet, which stay the GBA's.
- A row in AUDIO, `Arcade sounds`, turns all of it off at once and gives the GBA's back.
- Coins, food, the vehicle's count and `Your great!` at a mission's end have the player's new recordings, cleaner than the ones before.
- Why: the player's wish of 2026-12-18, with their recordings.
- Measured: which file is which of the game's sounds by comparing them with the samples in the ROM, and not by their names. Each sound played alone in an empty room, the GBA's and the arcade's, to set how loud they go. The same buttons with the GBA's sounds and with the arcade's, in six parts, 3,600 frames each: every actor, shot and place the same at each step. Ten runs of 9,000 frames with random buttons, in Missions 1 to 5 and the Dungeon, ended well, with no sound over its limit. 280 soldiers hit by the tank's cannon or run over, 60 by the knife, 81 by grenades and 72 by fire, with the screams said here. Played by the player, who found the knife and others great, but for what was taken out since.

### The Sarubia with all the arcade's frames

- The tall tank jolts as it starts and as it stops, its tracks go round in six pictures in place of three, it turns in eleven in place of five, loads in seven, and recoils for most of a second after each shot, lit up by it.
- Its cannon lets out the arcade's smoke, in 16 pictures in place of nine. It comes with the sound of the shot, as does the light on the tank. The game has both 8 steps later, about a quarter of a second, as the ball comes out. The ball still comes out when it did, out of the smoke.
- Grenades, rockets, the shotgun and a vehicle's shell shake it, if it is standing. It breaks in six pictures in place of one, the last ones with its top coming off.
- Its ball and its casing are the arcade's too, the casing at sixteen angles in place of turned by the GBA.
- When it moves, fires and turns, its life, its ball, the red blink of a hit and its explosions are the game's. Its colors are those of `palettes.txt`.
- A row in VIDEO, `Sarubia`, turns it off at once. The editor's picture of it is the new one.
- Not used: the pieces it breaks in, which this game does not throw.
- Why: the player's wish of 2026-12-18, to go on through the vehicles that the game has.
- Measured: placed in Mission 1 with the new pictures on and off, step by step: firing, turning, starting again, hit by grenades and shot down, with the tank, its balls and casings in the same place and state at every step. Three runs of 9,000 frames with random buttons, in parts of Missions 1, 2 and 5 that have it, ended well. How long the jolts, the recoil, the shake and the wreck last is by eye. Not played yet.

### The Eaca-B banks as it flies

- The blue plane of Mission 5 shows its top as it dives and its belly as it climbs, in nine pictures, with its missile and without, where it was always level. Its propeller has nine pictures in place of three, and it takes another missile in eight in place of three.
- Its missiles point where they go, at eleven angles, where they were always level too. The one that a plane passing by lets go of drops its nose as it falls.
- How it flies, when it fires, where its missiles go and what they hit, its life and the red blink of a hit are the game's. Its colors are those of `palettes.txt`, which are the sheet's, with three shades more that the GBA's palette has no room for.
- A row in VIDEO, `Eaca-B`, turns it off at once. The editor's picture of it is the new one, and there the one that passes by is called `de paso` and not `bombas`, as what it lets go of is a missile.
- The sheet also has its loops, its bombs and the pieces it breaks in. This game never does any of the three, so they are not used.
- Why: the player's wish of 2026-12-18, to go on through the vehicles that the game has.
- Measured: the same battle with the new pictures on and off, step by step, in the air battle, on the bridge and placed in Mission 1: every plane and missile is in the same place and state at every step. Four runs with random buttons, 9,000 frames each, in the two parts of Mission 5 that have it, ended well. How fast the propeller goes, a picture a step, and how fast the plane banks, one every two steps, are by eye. Not played yet.

### The Masknell with the arcade's rotor and shots

- The small helicopter's rotor goes round in the arcade's six pictures, at each of its eight poses, where it had three. The flames of its gun are the arcade's yellow in place of red, at the same angles, and its bullets are the arcade's two balls by turns.
- How it flies, turns and fires, its life, the red blink of a hit and how it falls are the game's, with the rotor stopped as it falls, as the game has it. The helicopter itself was already the arcade's: the sheet's is the same one, pixel by pixel in its shape, with a few more shades.
- A row in VIDEO, `Masknell`, turns it off at once. The editor's picture of it is the new one.
- The sheet also has another one, with guns on its sides, and the colors of a "ringleader". This game has neither in any level, so they are not used.
- Why: the player's wish of 2026-12-18, to go on through the vehicles that the game has.
- Measured: placed in Mission 1 and flown, hit and shot down, step by step beside the same with the new pictures off: the same places and the same fall. Six runs of 9,000 frames with random buttons, in parts of Missions 1, 2, 4 and 5 that have it, ended well. How fast the rotor goes, a picture a step, is by eye. Not played yet.

### The R-Shobu tilts as it flies

- The helicopter with bombs, the first of the vehicles, has the arcade's pictures: it lowers its nose as it goes forward and raises it as it backs, in seven positions where it had one, with its rotor at each of them, in five pictures where it had three. Its bombs swing as they fall, and the smoke under it as it lets one go has eight pictures in place of five.
- How it flies, what it drops, its life and its place are the game's, as are the red blink of a hit and how it blows up. Its colors are still those of `palettes.txt`.
- A row in VIDEO, `R-Shobu`, turns it off at once. The editor's picture of it is the new one.
- Why: the player's wish of 2026-12-18, to go through the vehicles' sheets from the smallest up, as with the soldiers.
- Measured: in Mission 1's own fight, step by step beside the same one with the new pictures off, in the same places. Hit, shot down, and a kind that turns around, which no level has. Runs of 9,000 frames with random buttons in its three levels of Missions 1 and 2 ended well. How fast the bombs swing is by eye. Not played yet.

### The Di-Cokka moves a little and fires, and does not hurt the Slug by touching it

- It drove at you for as long as you were near, one stretch after another. Now it always goes by turns: it moves a little, stops, aims and fires, and again, also with you right in front of it. While it moves it still runs over whoever is on foot in its way, so crouching next to it is not safe for long.
- Running into the Slug, or anything else you ride, took life from it as if it had been shot, 20 of 50. Touching it does nothing now. Its shells still hurt it.
- Why: the player's word of 2026-12-18, with a bug mark in Mission 1 part 1.
- Measured: on the player's mark, where the Slug went from 30 of life to 10 as the Di-Cokka touched it. Now, standing still and driving into it, its life only goes down with the shells. Crouching on foot at 50, 75 and 100 pixels from its middle, it ran him over as it moved, at 100 on its second turn, and in between it fired each time. Two runs of 9,000 frames with random buttons ended well, with 26 of those turns. The player found the change right.

### Enemies of your own in the game's fights

- An enemy placed in the editor can come in one of the game's fights, those where the camera stays until everyone is dead. Each wave of a fight is there to choose: yours comes with it, and the wave is not over until it dies. `Cuándo sale` has `En la pelea`, with the number of the wave, and a click on a fight's sign on the map shows its waves, who comes in each one, the game's and yours, and a button to add one there.
- It comes in by the nearest side, by the one you say or from above. One that does not move, as the mortar soldier, or is doing something, as keeping a look-out, is there from before. With several, one after the other, the wave waits for all of them. With no end, they keep coming until the rest of the wave is dead, and it does not wait for those.
- One that cannot get into the view goes to its place after 6 seconds, and after 14 the fight stops waiting for it, so that no fight can go on for ever.
- A Di-Cokka in a fight counts until who comes out of it is dead too.
- `Jugar desde acá` at the second fight of a part started no fight, as each one only comes once those before it are over: they count as over now for one who starts there. And in some small rooms of Mission 5 it took you back to the part before, as for an instant you were still where you had been, which was on the way out there.
- Two changes in the editor within the same second left the game, if it was open, with only the first one.
- The bosses' rooms and the rooms with no fight of the game's have none to choose: there, one placed as always comes as you arrive.
- Why: the player's wish of 2026-12-18. As the rest of what the editor places, it goes with the modes: off in the original game.
- Measured: the 37 fights there are with waves, with three soldiers in each wave one after the other, all the enemies hit by the game's own code, to the end of each fight; in Mission 5 part 9 that end is the game's, a piece of furniture to break. The 28 kinds in a fight, each one waited for until it died. Loading a state in the middle of a wave, and with the rule off, where the fight goes as the original's. The editor's page on copies of the files, with `spawns.txt` the same before and after. Four runs of 9,000 frames with random buttons, with enemies in fights, ended well. Not played yet.

## 2026-12-17

### The editor's enemies have the wiki's names

- The enemies in the editor are called as in the Metal Slug wiki: Girida-O, Melty Honey, Sarubia, R-Shobu, Masknell, Eaca-B, Rocket Turret, Poison Maggot, and the soldiers as `Soldado rebelde (rifle)`. Both the ones to put and the game's own, which are called the same now.
- What is already placed stays as it was: `spawns.txt` goes by words of its own, which do not change.
- Why: the player's wish of 2026-12-17, with the wiki's pictures, so that both sides mean the same enemy. The whole list, with the bosses, is in `SPRITES.md`.
- Measured: each one's picture beside the wiki's, and the editor's page on copies of the files, where every name fits. The Masknell and the Eaca-B are by what a search says of the wiki, which does not let a program read its pages.

### The editor's enemies are there as a room opens, and a tank pays once

- An enemy placed in the editor in view of where a room starts came out of nowhere once the room had finished fading in, while the game's own had been there all along. They are there from the dark now.
- The blade of the Melty Honey, the gray tank, stays for a moment after it is broken, and each shot at it then counted as another kill: in MAX that was a rain of coins, and points too in any case. Whatever is beaten counts once now. It still pays twice, for its blade and for itself, as they break one after the other.
- Why: the player's two bug marks of 2026-12-17, in Mission 1 part 5.
- Measured: on the player's marks, frame by frame, with the same buttons. The tank shows from the first step of the fade, coming into the room and with the editor's `Jugar desde acá`. Shooting the same tank, 10 kills became 2, and the coins they left went from 14 to 4 with the soldier's beside it. Two runs of 9,000 frames with random buttons ended well. Not played yet.

### The Di-Cokka runs you over, and its shots leave no shadow

- Crouching right next to it, or near its front, was safe, as its shells go over you. Now it drives at you and runs you over: one hit with the arcade's lives, as the dash of Mission 1's tank. It keeps going while you are in front of it, and after a stop it comes again. Further away it fires, as before.
- Its shells, the soldier's rocket and the tube he throws had a shadow on the ground, of the whole tank, which ran along under them. The game's own tanks' shells have none, so these have none now. The soldier in the hatch had the same one, under the tank's.
- The soldier's rocket goes as fast as the bazooka soldiers' rockets, a third faster than before.
- Why: the player's word of 2026-12-17, after playing the Di-Cokka.
- Measured, in the test room: crouching at 38, 50, 75 and 100 pixels from its middle it reached and hit him every time, with Walter's hit kept by his ability first and then the death, and with no ability the death at once, whether the test held him in place or let him go. The rocket at 4.5 pixels a step, the same as the bazooka's, measured next to it. No shadow from its shots, the tube or the soldier in the shadows' log, and the tank's own as before. Four runs of 9,000 frames with random buttons in Mission 1 part 1, with the player's own tank there, ended well. Played by the player, who found all of it right.

### Soldiers in the air no longer shake

- A rifle soldier jumping down at you went back and forth between two frames for all of his jump. He holds the last one now until he lands. The same goes for every enemy drawn from a sheet, whose last frames could do that whenever the game left him waiting at the end of an animation.
- The jump itself, and the way he rolls back, are the game's own: with the new frames off he does the same, step by step.
- Why: the player's bug mark of 2026-12-17, in Mission 1 part 0.
- Measured: the player's mark, before and after, in pictures. Four runs of 9,000 frames with random buttons ended well. Not played yet.

### The Di-Cokka, a new enemy

- The arcade's tank, which this game does not have. It drives at you a little at a time, stops, raises its gun, which glows, and fires two shells one behind the other. They go straight ahead at the height of a head: standing up you take them, and crouching they pass over you. With you behind it, it turns around. A strong hit shakes it. Hit, it blinks in red and sounds of metal, as the game's own tanks.
- Broken, its hatch opens and a soldier comes out: one with nothing, who leaps high at you, or one with an RPG-2, who fires a slow rocket that bends after you, throws the tube away and leaps off behind the tank. Either one goes on as a soldier with grenades. He can be killed in the hatch, where he stays hanging. Then the hatch shuts and the wreck blows up.
- It comes out only where you put it: it is the 28th enemy of the editor, with who comes out of it (at random, a soldier, one with the rocket, nobody) and the color of his uniform.
- It takes half as much again as the green tank, 525 of life in Normal. That is a choice of this port, to be changed if it feels long or short. The shells and the rocket are one hit each, as everything with the arcade's lives.
- Why: the player's wish of 2026-12-17, with the sheet `Type 02 ''Di-Cokka''.png`, by Gussprint, and three clips of the arcade, and to use at last `soldado rpg salir del tanque.png`, by The Mad Soldier. Both ask for credit (`CREDITS.md`).
- There was no code of it in the ROM to bring back, as the player hoped: its unused kinds of tank are all the green one or the gray one. What it does was written new, over an unused green tank that stands still, which gives it the hits, the blinks and the death of a tank.
- Measured: how long each thing lasts, how far it goes and how high the soldier leaps, from the clips, picture by picture. Next to them in pictures, in the test room and in Mission 1 part 1: driving, firing, turning, breaking, each of the soldiers in three colors, one killed in the hatch, the shells on one who stands and over one who crouches. Eight runs of 9,000 frames with random buttons ended well, 41 tanks broken in all. Played by the player, who missed the blink and the sound of a hit: those were measured next to the green tank's, the same three flashes on the same steps, and song 48 on each shot that hits.

### An editor for enemies

- `editor.cmd`, with a double click, opens a map of each level in the browser, with the game's own enemies where they come out, drawn as they are in the game. Those cannot be touched. A list at the left has 27 enemies to drag onto the level with the mouse: they settle on the floor, and can be moved, copied and erased, with undo. Each one has a color, the way it looks, what it is doing (alert, chatting, on the look-out, behind cover, lying down), how it comes in (there already, by a side, or from above if it has no wheels), how many come one after the other or with no end, the wait between them, and whether it waits for another of them to die.
- `Jugar desde acá` starts the game in a window, right where the flag is, and what is changed in the map changes there as it is played. The map shows where the player and each enemy are. It has a save of its own, so the player's is not touched. Told in Spanish or English, by the browser.
- They come in ARCADE and MS6-MS7, with `Arcade enemies`, and always in a game that the editor started. The nine soldiers on the look-out and behind cover from before are now in that same list, `spawns.txt`, to be moved or erased too.
- Why: the player's wish of 2026-12-17, something as Mario Maker, to see where they come out and add more without touching the game's own.
- Measured: the 27 kinds placed alone, in pictures; coming again, waiting for another, by both sides and from above; in the browser, placing, moving, linking and playing from the flag, with the game running with no window; the 102 levels open. Four runs of 9,000 frames with random buttons and some 30 enemies in a part ended well. Not tried: the game's window coming over the browser, as no window was opened. Not played yet.

### Soldiers on the look-out

- With `Arcade enemies`, so in ARCADE and MS6-MS7, five ledges have one more soldier (in `spawns.txt` since the editor), who looks around with a hand over his eyes, ahead and behind him. When he sees you, or a shot goes by, he takes fright and then fights as any other. He has to have been in the view for a second, so you see him first. Two in the climb of Mission 1 (part 5), and one each on the big log of Mission 2 (part 0), on a rock in the water of Mission 3 (part 9) and at the top of the stairs of Mission 4 (part 1). Parts count from 0.
- Why: the player's wish of 2026-12-17, with `soldado watching.png`, which the game has in its ROM and does not seem to use. The steps on a slope of that sheet stay unseen, also by the player's word.
- Measured: each place by pictures, from the look to the fright and the fight, but that the last one on the climb and the one in the water were seen to wake only before a last change of how near you have to be. With `Arcade enemies` off there are none. Four runs of 9,000 frames on the windowed path with random buttons ended well. Not played yet.

### The soldier on a motorbike, with the arcade's bike

- With `moto.png`: riding at you on one wheel he has 3 frames in place of one, and 4 to jump off in place of 2; the soldier in the air has 8 in place of 5, the dust of the wheel 8 in place of 4, and the bike that he throws at you is drawn at each angle where the GBA turns one picture. The bike has its own colors, brown with a leather bag, and the soldier stays green: the sheet has his uniform apart, and the two go together. Hit, it blinks in the red of the arcade on the steps the GBA makes it one flat orange. `Bikers` in VIDEO, `biker_art`.
- He comes in Mission 5 parts 12 and 20 and the Dungeon's part 7. How he rides in from afar, speeds up and stops is in too, though no level has it.
- The common soldier's look with a hand over his eyes, 5 frames, and his steps up and down a slope, 6 each, from `soldado watching.png`, in place of the game's own. But nothing seems to ask for them: no code that was read gives a common soldier those animations, and they never came up in the test runs. The look has its own soldiers now (above), and the steps are not seen.
- Not used: the sidecars, the rider with a rocket on his back and pulling up, which the GBA has nothing for.
- The bazooka soldier at a window and the one who comes out of a door are only of this game, by the player's word, so they stay as they are.
- Why: the sheets the player found for what was missing. By The Huntress and The Mad Soldier, who ask for credit (`CREDITS.md`).
- Measured: next to the game's own pictures, step by step, in the Dungeon's part 7 and the test room, to both sides: each thing is where the GBA has it. The blink by writing the count of a hit. Four runs of 9,000 frames on the windowed path with random buttons ended well. Not played yet.

### The common soldier moves as in the arcade

- With `standar 01.png`: he runs and runs away with 12 frames where the GBA has 6, jumps with 7 and leaps with 10 where it has 2 and 3, stands, chats and crouches with 4 where it has 2 or 3, takes fright with 11, and attacks with the knife with 12 on the ground and 12 in the air, where it has 4 and 6. Also stopping, shuffling, taking cover and the two quick turns. With the sheet of his throws, nearly all he does is the arcade's now, in his four colors. Same option, `Soldiers`.
- Soldiers of other kinds who go on as a common one, as with the shield lost, have it too.
- Not used, as the GBA has no move for them: 12 frames of sneaking, and 12 of turning around, as its turn lasts two steps. Nor the three that the sheet calls unused.
- Still the GBA's: coming out of a door (Mission 5 parts 13 and 21).
- The natives no longer shake between two pictures in a long fall, the same fault as the diver's.
- Why: the player's last sheet of soldiers.
- Measured: 20 runs of 9,000 frames on the windowed path with random buttons, in 20 parts, all ended well: of his 51 animations 29 came up, and of those only the deaths, which have sheets of their own, and the door were the GBA's, and none shakes. Four colors of three kinds of soldier, 400 steps each, with no pixel of another's uniform. Not played yet.

### The soldier on a tube dies and fires as in the arcade

- With `soldado flotando.png`: 11 frames to go under the water and to come out where the GBA has 7, and the rest with the arcade's water around him, in the colors of the player's palette. On the water and firing he has as many frames as before, as the GBA kept all of those. `Floaters` in VIDEO, `floater_art`.
- New, with `Arcade deaths`: his death is the same one with the blood that the GBA took out, all its 12 frames at 2 steps each in place of 9 at one, and a column of water behind it. The common blood no longer goes over it.
- New, with `Arcade enemies`: the flash and the smoke of his shot, 17 frames, at the end of the bazooka. Both are on in ARCADE and MS6-MS7 and off in ORIGINAL.
- The sheet calls unused two of its rows. The GBA does use three of their frames, for the shot that goes ahead and not up, so those go in, and the rest do not.
- He comes in Mission 3 part 9, once, and Mission 4 part 0, twice. However he is killed he dies the same way, as his sheet has one death.
- Why: the last of the player's sheets of soldiers, by Grey_Wolf_Leader, who asks for credit (`CREDITS.md`).
- Measured: in pictures, both in those two parts: floating, the shot up and the one ahead, going under, and his death, also with `Arcade deaths` and then `Floaters` off. Three runs of 9,000 frames on the windowed path with random buttons ended well. Not played yet.

### The diver comes out of the water as in the arcade

- With `soldado buzo.png`: 4 frames waiting in the water where the GBA keeps him still, one more as he comes out and one as he takes the rocket from his back, 9 to fall when shot in place of 4, the lit rocket in 4, orange and blue by turns, and the rocket he lets go of drawn at 8 angles, which the GBA makes by turning one. Shot over a floor he stays lying for a moment and blinks, as the other soldiers, where the game took him away at once. `Divers` in VIDEO, `diver_art`.
- New, with `Arcade enemies`, so on in ARCADE and MS6-MS7 and off in ORIGINAL: the column of water as he comes out, and another as he falls back in, which covers him. Before, he went on down in plain view over the water.
- Shadows no longer fall on water that is a floor for the game, nor on the air beside a ledge, where they were small dark squares next to the platforms of Mission 3 part 9.
- He comes in Mission 2 part 1, Mission 3 part 9, Mission 4 part 0 and Mission 5 part 16. However he is killed he falls the same way, as his sheet has one death; the blood is by the weapon.
- Why: the next of the player's sheets, by Random Rebel Soldier, who asks for credit (`CREDITS.md`).
- Measured: in pictures in the first three of those parts, two of them from the player's recordings, coming out, throwing and falling back in, shot over a floor in two, and with `Arcade enemies` and then `Divers` off. In Mission 5 part 16 only that he comes out and throws. Four runs of 9,000 frames on the windowed path with random buttons ended well. Played on 2026-12-17: all in order but how he waits, below.
- Fixed the same day, from the player's mark: waiting in the water he shook between two pictures at every step. The GBA plays a wait of two steps again and again there, and it had two pictures; now his four go round, a step of water up and down each time. Measured from that mark over 40 steps: each stays 4 steps, one row apart at most. No other soldier does that in 12 runs of random play and each kind in the test room. Played the same day.

### Bazooka, shield, mortar and rifle soldiers in yellow, blue and red

- With the colors of the player's `paletas.png`, in 24 places where the game already has common soldiers of that color: Mission 3 part 9, the waterfall (9: shields and mortars in blue, a shield in red, two mortars in yellow), Mission 4 part 2 (a shield in yellow), Mission 5 parts 4 (the two at the windows, blue), 5 (all five, red) and 9 (both shields, blue), and the Dungeon's parts 10 (three bazookas, yellow), 11 (a shield, blue) and 16 (a bazooka, yellow). The rest stay green.
- They are the ones the game puts there and do the same: only the color is new. The yellow ones' shield is the color of sand, as in the picture. They keep their color dying, and on losing the shield.
- The game has them only in green, so this goes with `Arcade enemies`: on in ARCADE and MS6-MS7, off in ORIGINAL. Those already on screen keep theirs on changing it.
- In the test rooms each of these that comes has the next color.
- Why: asked for by the player, also for more kinds of soldiers in more places later on (`ROADMAP.md`).
- Measured: each kind in each color in the test room, firing at them, with no pixel of another color's uniform, and in pictures all those places but the shield of Mission 4 part 2, where the test did not get to. With `Arcade enemies` off they are green, and with the sheets off the game's own frames have the color too. Four runs of 9,000 frames on the windowed path with random buttons ended well. Not played yet.

## 2026-12-16

### The soldiers in yellow, blue and red keep their colors

- They turned green as they threw something, got up or lay down, and went back to theirs after it. It happened once anything of theirs was in the air, as a grenade: that put the green one's colors into the pictures the rest are made from.
- The grenade in their hand has the colors of the player's `paletas.png`: gray for the yellow one, orange for the blue and the red. The green one's stays as the sheet has it. The same goes for the game's own frames, by `palettes.txt`.
- Why: the player's marks of 2026-12-16.
- Measured: the mark of Mission 5 part 8 played again, where the two in red stay red, and 150 steps of each color throwing in the test room, none with a pixel of another's uniform. Not played yet.

### The common soldier throws as in the arcade

- With `soldados arrojables y otros.png`: 16 frames to throw a grenade on his feet, 15 from the ground, 10 for the bomb that rolls, 16 for the pencil rocket and 12 to lay a mine, where the GBA has 5 to 10 in each, and more to throw himself down and to get up. He keeps the color he has in the game: green, yellow, blue or red.
- What he throws too. The grenade tumbles, with its fuse, in its three colors. The rocket sways, its fire flickers, and it points up or down as it goes. The bomb rolls drawn at each angle. The mine spins as it falls, like a coin, until it lies, and opens before it goes off: its 42 frames are just the steps that the game gives it.
- His grenade blows up in the arcade's small ball of fire, and the mine in its pillar, in place of the normal explosion of both. What they hit, how much and when is as before. The rocket and the bomb, whose explosion is not in the sheet, keep the one they had.
- What the sheet does not have of him, as walking and running, stays the game's.
- `Soldiers`, in VIDEO, turns it on and off. They move and throw as before, step by step the same with it on and off.
- Why: the player's sheets, one at a time.
- Measured: each throw in the test room beside the game's own, and 16 parts of 6,000 frames with no failure. Crawling and throwing from the ground were only seen by forcing them in a test. Not played yet.

### The bazooka soldiers with the arcade's animations

- With Gussprint's sheet, `soldado bazooka.png`, for those on the ground and those who come down on a parachute: 12 frames to run in place of 6, 6 to walk in place of 3, and more to stop, to jump, to kneel and breathe on a knee, and to come out from behind something. Where he aims there were already as many as in the arcade.
- His shot ends in the arcade's smoke, a flash and a dark cloud that breaks up, in place of the big explosion. What it hits and how much is as before.
- The parachute goes all the way around, nine frames where the GBA went back and forth between five, in the arcade's colors, and folds in 17 as he lands. The bazooka that flies off as he dies is drawn at each angle.
- He laughs when nobody is left, with `Arcade enemies`.
- `Bazooka soldiers`, in VIDEO, turns the pictures on and off. He moves, fires and dies as before, step by step the same with it on and off.
- Those who fire from a window keep the game's frames, as those are of this game alone, with the new smoke. But they die with seven frames where the game has three of those same seven, from another sheet, `soldado rpg salir del tanque.png`: they throw their head back, fall over the sill and hang from it, and blink before they go, as the other dead do. Seen by the player, who brought it.
- The sheet's "extra" is not used, by the player's word.
- Why: the player's sheets, one at a time.
- Measured: in the test room, beside the game's own, and 16 parts of 6,000 frames with no failure. Not played yet.

### Rifle soldiers who take cover

- With `Arcade enemies`, one more soldier with a rifle in four places with a step to hide behind: the beams on the floor before the way out of Mission 5 part 1, and rocks of the Dungeon's parts 8, 10 and 20, as the test menu's Go to counts them. He sits with his back to it, gets up, fires over it, and loads sitting down again.
- While you fire at him he stays down, 3 seconds at most, and bullets go over him, also crouched. He can be hit as he fires, from above, from behind, or with a grenade. If you get past him he gets up and is as any other.
- The game has that soldier half done, and no level uses him: he never fires, and turns the wrong way. This uses how he sits, loads and gets up.
- Why: the player's word, "si ves algún lugar así podemos agregarlo". None in Mission 3 part 0, which has only natives, nor over the high beams, where one does not normally get, both by the player's word.
- Measured: each place in pictures, and those parts played at random for 6,000 frames with no failure. Played on 2026-12-16.

### The soldiers with a rifle with the arcade's animations

- With Gussprint's sheet, `soldado con rifle.png`: 12 frames to run in place of 6, 7 to turn in place of 2, two to stop, the whole way down to a knee, and the bolt worked after each shot, with the shell flying off. When he loads he puts the rounds in, hits the butt and works the bolt: 21 frames, where the GBA went back and forth between a few.
- The fire of his shot is the arcade's, twice as large, with a ring of smoke of five frames. The rifle that flies off as he dies is drawn at each angle.
- He cheers with the rifle overhead when nobody is left, until somebody comes back. That is new, so it goes with `Arcade enemies`.
- `Rifle soldiers`, in VIDEO, turns the pictures on and off. He moves, fires and dies as before, step by step the same with it on and off.
- The game also has one that runs to a low step, sits with his back to it while he is fired at, loads there and comes out to shoot. No level uses him. His frames are in, and were only seen by forcing him in a test.
- Why: the player's sheets, one at a time.
- Measured: in the test room, standing, on a knee and both ways, beside the game's own, and 12 parts of 6,000 frames with no failure. Not played yet.

### Coins and dead enemies that stayed in the air

- In Mission 3 the coins of Rush Blaster lay in the air, 88 over the ground, on a ceiling that is not seen: it only stops who goes up from under it. They now fall to the real floor, also on slopes. 18 levels have such ceilings.
- An enemy killed in the air next to one of the walls that only hold enemies stayed up there. Nearly all levels have those walls, up to the ceiling, and the fall took them for a floor. It held for all the deaths from sheets, soldiers' too, and for shadows.
- A native guards himself from bullets and blades from ahead while he jumps, as the game has it, so they do not kill him. But each of those shots counted as a kill, with its points and, at MAX, its coins: that was the rain of them. What a guard stops now gives nothing, and the same for what stops on a shield held up or low. He still dies by what comes from behind, by explosions and fire, or once he has landed.
- Why: the player's mark.
- Measured: the mark played again with the player's buttons, where the coins fall and the native counts once; and one killed at 50 over the ground against that wall falls and lies on it. Not played yet.

### The soldier with a mortar with the arcade's animations

- With the frames of `soldado mortar.png`: four to breathe in place of three, fourteen to fire in place of ten, with the shell raised over the tube before it goes in, and four to turn, the last one from ahead, in place of two. The ring of smoke at the mouth has eight frames in place of five and its own colors.
- The shell, and the tube that flies off as he dies, are drawn at each angle. The GBA turned one picture of each, and its points broke.
- The shell leaves a trail of smoke, as in the arcade, behind soldiers and explosions. How close its puffs are is by eye.
- `Mortar soldiers`, in VIDEO, turns the pictures on and off. The trail is new, so by the player's rule it goes with the modes: `Shield tactics` is now `Arcade enemies`, for this and for what the soldier with a shield does, on in ARCADE and MS6-MS7 and off in ORIGINAL. One for all of them, as the modes' screen has no room for a rule by each enemy. In `settings.ini` its line is `arcade_enemies`, where it was `shield_moves`.
- He moves, fires and dies as before, step by step the same with it on and off. His deaths and blood are those of all the soldiers.
- Why: the player's sheets, one at a time.
- Measured: in the test room, both ways, beside the game's own, and 18 parts of 6,000 frames with no failure. Not played yet.

### Blood that came again where a soldier had died

- A soldier's blood showed up to three more times, in the two seconds after his body was gone, in the same place.
- Why: the player's two marks. The blood for soldiers at a window and in the water, added today, knew them by their type, and the game counts the last 60 steps of any dead soldier in the place where his type was: on its way down it went by those three numbers.
- Measured: the marks played again with the player's buttons had 5 of those in one stretch, and now none. A window's soldier and the swimmers still bleed, once each. Not played yet.

### The soldier with a shield follows your jumps, and dies with his gun out

- With `Shield tactics`: from the moment you jump near him he tilts the shield towards you, goes on turning it with you, overhead as you pass, and around to the other side as you come down, and he turns at once to whoever is behind him. He does so also if he was running, stopping or going back.
- With the gun out, ahead, up or down, nothing covers him, and a shot kills him. Firing ahead, the game's own shield still stopped the shots from where it was no longer drawn.
- Why: two of the player's marks, and the player's word on how he is in the arcade, a defensive and very cautious soldier.
- Measured: the player's mark of the gun, played again with its buttons, now ends with him dead, and a jump over him each way in pictures. Not played yet.

### Blood, one more death and the right colors of the light burn

- Soldiers at a window and those in the water now bleed, as they have deaths of their own, which the sheets do not draw. All 18 kinds of soldiers were tried one by one to find which ones did not.
- A fifth death by the pistol, the machine gun and the laser: he falls forward on his face (`extra para pistola, heavy machingan y vulkan.png`).
- The soldiers burned by grenades, rockets and the iron lizard had the light of the fire in the wrong colors, 13 to 16 of each 100 of their points, and those of the flame shot some. A color with much blue was taken for one of the uniform's. The player's new sheet of it, `granadas, rocket launcher, iron lizard 2.png`, has the same frames as the two there were, which were right.
- Why: two of the player's marks and the player's word.
- Measured in pictures. Not played yet.

### Where each option goes

- The player's rule: what only has more frames for what the game does is in VIDEO, and what is new or changes how it plays goes with the modes, on in ARCADE and MS6-MS7 and off in ORIGINAL.
- So `Soldier deaths` is now `Arcade deaths`, in GAMEPLAY, and the modes set it. The natives' and the bats' new deaths go with it: without it they die as in the game, with the new frames. The laugh of the soldier with a shield goes with `Shield tactics`. `Natives`, `Bats`, `Shield soldiers`, `Japanese soldiers` and `Arcade flame shot` stay in VIDEO.

### The soldiers with a shield, with the arcade's animations and what they do with it

- What plays, with `Shield soldiers` in VIDEO, on as it comes: the soldiers with a shield of Missions 3 to 5 and the Dungeon have the arcade's frames, about twice as many, to stand, walk, turn, take a hit, fire and cut with the machete, with the gun's fire and the shield that spins off in 8 frames.
- With `Shield tactics` in GAMEPLAY, on in ARCADE and MS6-MS7, and off in ORIGINAL:
  - With you over them they raise the shield, cover themselves for a moment and fire up. You can stand on the shield, and they hold it with both hands and do not fire. With you under them, on a thin floor, they lower it and fire down through the floor.
  - Covered, the shield stops what comes from its side. While they fire they have it aside, and nothing covers them.
  - They laugh when you die.
  - They all walk towards you. In the GBA only four in the whole game do, and the rest stay where they come. They do not leave their floor, and they jump up steps of up to 48 rows.
- Why: the player's sheet, Gussprint's, which has those frames, and the player's word on when each one goes. The game had nearly all of it: the states to raise and lower the shield, the shield to stand on, and the shots up and down, left without animations and never turned on. The jump, the walking of all of them and the moment they cover themselves are this port's.
- Colors: those of line `00D` of `palettes.txt`, as the sheet has those very fifteen.
- Measured: each row's frames against the GBA's, 1.00 alike in nearly all that it has. In pictures, in the test room: the shield up and low, the shots both ways, standing on it, shots against it, and the machete. In Mission 5 one jumps a step of 48. 14 parts of 6,000 frames with no failure. Played on 2026-12-16, and what the player found is above.

### The bats, smoother and with one more death

- What plays, with `Bats` in VIDEO, on as it comes: the bats of Mission 3 beat their wings with 12 frames in place of 6, in the sheet's colors. By the knife, the shotgun, grenades, rockets and whatever else hits hard they come apart in the air, which is new. Shot, they fall and flutter on the ground as before.
- Burned, they have the game's own death in flames. It was there already: the game uses it for the flame shot and the fire bomb, and nothing else. How they fly and what they hit are the game's.
- Why: the player's new sheet, `murcielago nuevas.png`.
- Measured: 15 of the sheet's frames are the GBA's own with other colors, at 0.99 alike or more, which gives their places and what color goes for each of theirs. In the test room, in pictures: the pistol, the machine gun, the shotgun, the flame shot, the rocket launcher and the iron lizard, and the knife in Mission 3. Played on 2026-12-16, and the player said all is in order.

### The dead fall to the real ground

- A native killed in the air stays in the frames of his fall until he touches the ground, and only then has those on the ground. Before, he played all of it in the air. The same for a Japanese soldier, who in the air now always falls onto his back.
- The bodies of soldiers, natives and Japanese soldiers could end 8 rows over the floor, as they took for a floor the ceilings that the map has right over many of them, and over a slope by up to 8 rows. They now lie on the ground itself.
- Why: the player saw the first one. The second one showed in trying it.
- Measured: the native's and the Japanese soldier's falls from 90 rows up, in pictures, with a build made for that alone. Played on 2026-12-16, and the player said all is in order.

### Shadows on the slopes of the caves

- On the steep slopes of Mission 3's caves a shadow was cut in half, with a straight edge, and in teeth. It now goes whole along the slope.
- Why: the player's mark. Three causes: the caves' slopes are one tile thick and the shadow only went as deep as that; a sloped ceiling over them was taken for the floor; and a wall that ends over the ground took the shadow off under it.
- The ground of a slope now comes from its tile's shape, read from the ROM, in place of a line drawn through several. Measured: it is where a soldier's feet were in 28 of 29 places of the player's recordings. The mark was played again with its own buttons, in pictures each 8 frames, and three older marks of shadows look right. 12 parts of 6,000 frames with no failure. Played on 2026-12-16, and the player said all is in order.

### The natives, with more animations and deaths

- What plays, with `Natives` in VIDEO, on as it comes: the natives with feathers of Mission 3 and the Dungeon have about twice the frames, 12 to run in place of 6, also with the axe, 14 for the axe's blow in place of 8, and more to jump, land, throw the torch and laugh. They now turn around, where the GBA flips them at once. How they act, what they hit and how long each thing takes are the game's.
- Their deaths: shot, they fall back and lie there, with the soldiers' blood; by the knife, half of them that way with the jet from the neck, and half come apart; by the shotgun, grenades, rockets and shells they come apart; a vehicle throws them back; and fire sends them running in flames until they fall and leave a burned body. By fire and by heavy weapons they have the player's screams, as the soldiers.
- They keep the player's colors, line `011` of `palettes.txt`: the sheet is stored by its entries, so changing that line changes them.
- Why: the player's wish, with Yossho's expanded sheet, who asks for credit: `CREDITS.md`, new, has who made each sheet.
- Measured: 50 of the sheet's frames are the GBA's own, found by their shapes, 0.97 to 1 alike, and that gives the places of the rest. With no window, in pictures: standing, running, jumping, landing, the torch, the turn, and the deaths by bullets, knife, shotgun and fire; rockets only in the log, and a vehicle's hit not tried. Off, they are the game's again. 6,000 frames of walking and firing at random in 15 parts, Mission 3's four and eleven of the Dungeon, on the path the game is played on, with no failure. Played on 2026-12-16, and the player said all is in order.

### The soldiers' blood for the Japanese soldiers too

- Of the two ways they fall by bullets or the knife, the one onto their back had no blood. It now has the soldiers': the splash of a bullet, or the jet from the neck. The others keep the blood drawn in their own sheet. It goes with `Soldier deaths` on.
- Why: the player's choice, on being told that the blood was not the same for all.
- Measured in pictures, a kill by each, and 6,000 frames in four parts of the Dungeon with no failure. Played on 2026-12-16, and the player said all is in order.

### The knife's jet of blood comes out of the neck

- The strong jet of one of the knife's two deaths came out from under the soldier's chest. It now comes out of the neck, up and ahead, as from a cut.
- Why: the player's picture of how it should be. In it the third frame of the jet is there in all its pixels, which gives its place.
- Measured in the test room, in pictures. Played on 2026-12-16, and the player said all is in order.

### The flame shot as the arcade's

- What plays, with `Arcade flame shot` in VIDEO, on as it comes: a tongue of fire comes out of the gun, behind a dark red flash, and turns into one cloud that runs along the ground, goes further, rises and is gone in under a second. Before, the flash was orange, the fire started away from the gun and higher, with no tongue, stayed nearer and took 1.4 seconds to go.
- Its damage, where it hits and how often it fires are the game's, as before. The fire now shows up to about 15 pixels past where the game's shot gets to.
- Why: the player's video of the arcade's. The GBA has the arcade's nine clouds, born on the same steps, but the tongue is its last one and not its first, seven of them are drawn as something else, and some only showed at the end.
- Measured: each cloud of the video was found by its pixels, with its frame and its place on each step, and together they are nearly all of the fire in it. Put side by side with no window, step by step, ours is the same. Also to the left, up, ducking, on enemies in the forest, and 3,600 frames of firing on the path the game is played on, at 180 Hz. Up and down have no video: those go by the same numbers, with the ROM's frames for them. Played on 2026-12-16, and the player said it is very good.

### The Japanese soldiers as in the arcade, and more of them that do not blow up

- What plays, with `Japanese soldiers` in VIDEO, on as it comes: the soldiers with a sword and bombs of Mission 2's forest and the Dungeon have the arcade's animations, whole: standing, shuffling, running, turning, drawing and putting away the sword, the slash, jumping, falling with its ring of dust, going on all fours and throwing bombs, which turn with the light of their fuse. The GBA kept one of every two or three frames.
- The one that blows himself up goes from red to a white yellow as the fuse burns, with the arcade's column of smoke, and his explosion is blue and as large as the arcade's.
- A bomb now leaves his hands when he lifts his clothes, half a second later than before, as the sheet's picture of it shows. Who is killed before that does not throw it.
- New deaths: two for bullets and the knife, one of them with blood; coming apart, for the shotgun, grenades, rockets and shells; flying back, for a vehicle that hits him; and two for fire, running about until he falls, or burning where he stands down to ashes. The player's screams go with the strong ones and with fire.
- With `More Japanese` in GAMEPLAY, which ARCADE and MS6-MS7 turn on and ORIGINAL off: by each one that the levels have comes another, with the other weapon, that dies without blowing himself up. The level's own blow themselves up only when bullets, the laser or the knife kill them: strong weapons and fire kill them at once.
- A dead soldier that looks to the right has his shadow the right way around. It was mirrored.
- Why: the player's two sheets, `soldado japones original.png` and `soldado japones nuevo.png`, and their wish to have back what the GBA lost. One more by each, only where they already were, and no fuse for strong weapons, are the player's choices.
- Measured with no window: 90 of the GBA's 96 frames are the arcade's, found by their shapes, so each goes at its exact place, and the game's timing stays as it was but for the bomb. In pictures, the animations, the deaths, the fuse and the blue explosion, in a room of the Dungeon and in the forest from the player's recorded moment. The explosion is the large grenade's of the player's other sheet, pixel by pixel in other colors, so it has all its 30 frames. Twelve parts of the Dungeon walked, jumping and firing, for 6,000 frames each on the path the game is played on, with no crash. Played on 2026-12-16, and the player said it is very good, with the difficulty as it should be.

### BOMB gives grenades and FIRE fire bombs, to Tyra and to Walter

- What plays, with the soldiers' abilities on: the item that says `BOMB` gives Tyra 10 grenades, and what she carries becomes grenades with them, as the game does for anyone. `FIRE` and the crate of bombs give her 10 fire bombs, and turn what she carries into fire bombs. She still starts each life with 10 fire bombs.
- Walter gets 5 fire bombs from `FIRE`, and what he carries becomes fire bombs with them, until he takes `BOMB` or starts another life, with his 5 grenades. The crate gives him 5 more of what he has.
- Why: the player's wish. Any item of bombs gave her fire bombs and him grenades.
- Measured with no window, in the test room, with the type and the count read as she walked over them: from 10 fire bombs, `BOMB` gives 20 grenades and a second one 30; with grenades in hand, `FIRE` gives 20 fire bombs and so does the crate; a box of ammo changes neither; and after dying with grenades she has 10 fire bombs. Walter, from 5 grenades: `FIRE` gives 10 fire bombs and a second one 15, `BOMB` gives 10 grenades also from fire bombs, the crate 5 more of either, and after dying with fire bombs he has 5 grenades. Played on 2026-12-16, and the player said it is very good.

### The fire bomb's explosion on a vehicle in its own colors

- What plays: a fire bomb that hits a vehicle makes the large explosion with light brown smoke and paler fire, where the one put in on 2026-12-15 had the dark smoke of the rest. All the other explosions stay as they were.
- Why: the player found that this one has a palette of its own, and left its sheet, `art/sprites/paleta alternativa explosion.png`. Without that file it has the normal colors.
- Measured with no window: the sheet is the large explosion of `explosiones.png` pixel by pixel, each of its 16 colors changed for another, and its 28 frames go to the same places. From the player's mark in Mission 2 part 1, with their buttons, each fire bomb on the vehicle shows it, and the small explosions around it keep the normal colors. Not played.

## 2026-12-15

### The far background no longer shakes as the camera moves, and the fire bomb's explosion on vehicles

- What plays, with a frame rate other than ORIGINAL: as the camera moved, the background far behind, as the trees of Mission 1, went a pixel ahead and back again every few steps. Now it only goes the way the camera does. The signs over vehicles and soldiers, `IN`, `OUT`, `P1` and `P2`, and a soldier falling or dropping back in, go with them in every picture too, where they went only with the game's steps and shook against what they are over.
- A fire bomb that hits a vehicle makes the large explosion of the Neo Geo's sheet. It made the game's old one, at twice its size.
- With many things on screen at once, as the test room with its vehicles and weapons, steps of the game came now 1 frame apart and now 3, which shook the whole picture. The CPU goes from 8 to 16 times the GBA's, so they stay 2 apart. The game's speed is the same.
- Why: the player's two bug marks, in the test room of vehicles and in Mission 2 part 1. A picture between two steps took each far layer on by a part of its last move, but those layers move a pixel only every few steps, so it went past the next step's place. Now each goes where the camera of that very picture puts it. It was in every level with a far background, not only in that room.
- Measured with no window, from the marks with the player's buttons, as on a screen of 180 Hz: walking right in the test room, the background went back 5 times in 158 pictures before and none now, and forward at even intervals. In two of the player's sessions played again from their buttons (Missions 1 and 2 among others), no far layer left the space between its two steps in 2,426 moves; by the old sums it would have in 644 of 3,060. The signs moved apart from the ground in 45 of 88 pictures before and in 2 of 109 now, both likely the sign's own animation. The test room's 201 steps are all 2 frames apart, where 19 of 49 were not as the weapons came back. The CPU at 16 times takes the PC as long as before: 86 seconds against 88 for a session of 5 minutes. The explosion, in pictures. Not played.

### The music at half, the added sounds 23% quieter, and the game's own sounds always as loud

- What plays: all the music is at half of what it was, 42% of its files and the Dungeon's at 22%. The sounds added from the arcade, coins, screams, food, prisoners and the tally's, are 23% quieter, and the countdown's voice and `your great`, the two loudest, come down more, to the level of the game's explosions.
- The game's own shots, explosions and voices now sound as loud in every run. In some runs they came out at less than half of the GBA's level and in others at all of it, so no balance with the rest could hold. They stay at the quieter level, the one most runs had. The few the sound chip plays, which did not go down with the others, such as the menu's cursor, are now about half as loud as they were, as they are to the rest on the GBA.
- Why: the player found the music too loud still, and the added sounds about 30% louder than the game's own. The better mixer checks its level against the game's mix, the mean of two channels, but this game only uses one, so it read half, and took itself down to 0.465 of what it should be (`patches/0025-mono-mixer-level.patch`).
- Measured with no window: each of the game's effects and each added sound played alone and recorded. Of the player's last sessions, four played again from their buttons: three had the game's sounds at 0.46 and one at their full level before, and after the first fix one still changed its level, so the mixer now keeps it once it has proven itself. Mission 1's music is in the recording at 0.420 of its file. Not played.

### MODES in Base Camp, a screen of its own for the game's modes

- What plays: Base Camp has MODES, between SAVE and OPTION. Its screen has the four modes, ARCADE, MS6-MS7, ORIGINAL and CUSTOM, the one in use marked NOW, and beside them the ten rules as the one pointed at has them, before choosing it. The choice is at once, and CUSTOM keeps the player's own rules. The options no longer have `Game mode`: GAMEPLAY is where CUSTOM's rules change, and with another mode its rows say so.
- The mode can only change in Base Camp now, and not in the middle of a mission.
- Why: the player's wish, beside the cards and the records.
- Measured with no window, with buttons from a recorded moment of Base Camp: the eight rows, choosing ARCADE and going back to CUSTOM with its 10 credits as they were. Not played.

### The red tank, the black one and the walker in the levels, and two of each with two players

- What plays, with `Tanks by mission` in GAMEPLAY, which ARCADE and MS6-MS7 turn on and ORIGINAL off:
  - Each mission's tank, where it always was, is now the normal one in Mission 1, the red one in 2, the walker in 3, the black one in 4, and the red or the black one by chance in 5, the same for all of that mission. These three only came with cards, which those modes leave out.
  - The red one's gun goes where one aims, as the normal one's. In the game it goes the other way.
  - With two players there are two tanks side by side, the second one bluer, and it keeps that color in the next parts. If the second player joins later, the second tank comes if where the first one was is still near.
  - The game's limit of one free tank a mission is gone, so going back into a part brings its tank again.
- Why: the player's wish and their choice for each mission. They differ in more than looks: the red one is faster, 3.0 pixels a step against 2.6, the black one fires missiles in place of its gun, and the walker is slower, jumps half as high again and has more life.
- Measured with no window: both tanks in each of the five parts, in pictures; the red one's gun to the right, to the left, up and up to the right; in Mission 1 both players in theirs, firing, and the same tanks and colors in the next part. The walker went through Mission 3's cave as far as the fight at x 1624 of 2048, over all its wider gaps, where the test could not finish that fight; what is left has lower steps than its jump and one gap of 16 pixels. Not played.

### Walter and Tyra each with their own abilities, and no cards in ARCADE and MS6-MS7

- What plays, with `Soldier abilities` in GAMEPLAY, which the game mode MS6-MS7 turns on:
  - Walter takes one hit in each life without dying, on foot. It is the game's own hit, the one its life bar has: he is thrown back with its animation and voice, and is safe for about a second and a half, blinking. The pistol comes to his hand, and the other weapons stay in their slots. The bar by his score is full while he has that hit. A pit still kills him. He starts each life with 5 grenades, a box of them gives 5, and they do twice the damage.
  - Tyra has fire bombs in place of grenades, 10 a life and 10 a box. Her knife hurts vehicles. Her knife always, and her pistol within 56 pixels, do half as much damage again, and a tank she gets out of to let it blow up does twice as much. She runs 15% faster, and jumps that much further, and a kill with her knife fills the gauge of Rush Blaster as a grenade does, 22% against the 8% of anyone else's.
  - Any bombs found are of the soldier's own kind.
- With `Without cards`, which ARCADE and MS6-MS7 turn on and ORIGINAL off, the cards give nothing in the levels: not twice the ammo, more power, armor, or the red and black tanks and the walker. They are still found, kept and shown in Base Camp.
- Why: the player's wish, from a first list of theirs that is not final. With the cards out of the way, what some of them gave can be a soldier's own, as the knife against vehicles is.
- Also: what enemies' hits do to other enemies gave the player points in more cases than the fire of Mission 2's second tank. Now only the players' own hits count.
- Measured with no window: from a recorded state of Mission 2's boss, Walter took a hit, went through the game's states for it, in pictures, and was safe for 49 steps with the laser still in its slot, and the next one killed him, while Tyra died of the first; the bombs at a life's start and a box's, each kind; a grenade of 200 in place of 100, the knife's 45 for 30 and the pistol's 15 for 10 only up close; and with all the cards written in a file, the heavy machine gun gave 100 shots, and 200 with `Without cards` off. Tyra goes at 3.45 pixels a step on the ground where Walter goes at 3.0, and at 4.55 against 3.95 in a jump. Her tank left to blow up was only read in the code. Not played.

### Rush Blaster, the gauge of Metal Slug 6 and 7, with its coins, and their corner of the screen

- What plays:
  - Hits fill a gauge of four bars at the bottom, quicker with grenades, explosions and strong weapons. Each bar full doubles what a kill is worth: x2, x4, x8, and with the four MAX, 16 times. A hit that does not kill gives what it always did, and so does what is broken in the scenery, though both fill the gauge.
  - At MAX the bars flash and empty in 5 seconds. Whoever dies then shows `x16` and leaves coins, 2 with the gauge full and up to 5 as it runs out. They are taken on foot and in any vehicle: in a tank they were not at first, by 2 pixels, which the player marked. A coin gives 10, and each one taken within a second and a half of the one before twice as much: 20, 40 and on to 5,120, and 6,400 from the eleventh on.
  - Not hitting anything, the gauge goes down slowly, about 45 seconds from top to bottom. Dying empties it, and so does a new mission. With two players each one has its own.
  - The corner is those games': one prisoner and how many (`x02`) in place of a row of them, the bars over it, the multiplier beside them, and then the weapons' box, down to the last row. The second player's is the same, at the right. The credits go to the right corner, or between the two boxes with two players. It is so with either of `Two weapons` and `Rush Blaster` on; with both off the corner is as it was.
  - In the options: `Rush Blaster` in GAMEPLAY, and the game mode MS6-MS7 turns it on. ARCADE and ORIGINAL turn it off.
- Why: the player's wish, with their video of Metal Slug XX, pictures with two players, their `moneda.png` and the rules they sent.
- From the video, measured at each of its 60 pictures a second by reading its score and the bars: 100 points a kill by the multiplier, 100 a hit, what a grenade, a rocket and a pistol fill, how fast it empties, the coins' worth, where each thing is, its colors and how it flashes. From the player's notes: the coins' 6,400, and the scenery and death.
- A coin and food sound as they are taken, with the player's `metal_slug_coin.wav`, each one cutting the one before, as they asked. It plays at 35 percent, as its file is four times as loud as the arcade's other sounds.
- This port's choices: how much each weapon that the video does not show fills, by which of those it is like; how soon the next coin has to be taken (28 pictures did in the video and 116 did not); and how long a coin stays, 10 seconds.
- Also: what enemies do to each other or to their own things gives nobody points. The fire that Mission 2's second tank makes on the floor gave the player 100 a time.
- Measured with no window:
  - In pictures, the corner beside the video's: the bars, the text and the box are at the same places, and the text has the same colors.
  - In 76 stretches of 10 seconds of the player's recorded games, each one from an empty gauge, 7 reached MAX, most of them against bosses and the helicopter.
  - From the player's mark, the tank takes the coins it runs over, three of them in two seconds, where it took none.
  - In Mission 1 from a recorded state: a kill at MAX with its coins, thirteen coins in a row and one after a rest, coins resting on both floors of a ledge and on the soldiers' floor in the room of Mission 2's boss, two players with a gauge each, and a death.
  - Not played.

### Two weapons at once, changed with a button and thrown, as in Metal Slug 6 and 7

- What plays:
  - The soldier carries up to two weapons besides the pistol. A new button, RB on a pad and E on the keyboard, goes from the first to the second, to the pistol and round again, on foot, each weapon with the ammo it had.
  - A weapon picked up goes to the first slot and the one that was there to the second. With both full it takes the place of the one in hand, or of the oldest if the pistol is in hand. One of a kind already carried adds its ammo, as in the game.
  - When a weapon has no more ammo its slot empties and the pistol comes to the hand, as the game does. Dying loses both, and a new mission starts with none. They stay from one part of a mission to the next.
  - The button that gets out of a vehicle, which did nothing on foot (Y on the player's pad, U on the keyboard), throws the weapon in hand: with the grenade's throw its box leaves the hand, flies in an arc and lies where it falls, with the ammo it had. Anyone can take it back, so a player can pass a weapon to the other one. It uses no grenade, works with none left, and goes no further than the sides of the view.
  - A box at the bottom shows both, from the player's sheet, at the size it has in the video: lit the one in hand, dark the other, and both dark with the pistol or in a vehicle. It is solid for a second and a half after each change and then half see-through. A weapon with its card, which has twice the ammo, shows the sheet's large letter. With two players each one has a box.
  - In the options: `Two weapons` in GAMEPLAY, `Switch weapon` in CONTROLS, and a game mode more, MS6-MS7, which is ARCADE with this. ARCADE and ORIGINAL turn it off.
- Why: the player's wish, with a video of Metal Slug XX and the rules of Metal Slug 6. There the throw only works with all the ammo: the player asked for it with what is left. What the characters can do is for later, as the player has ideas for it, and so is the rest of those games' system (`ROADMAP.md`, item 18).
- This port's choices, not in what the player gave: the throw is on one button and not on two at once, as one was free; and the pistol, and not the other weapon, comes to the hand after a throw or when one runs out.
- After playing it the player found that only going to the pistol made a sound, as the game has it, and now every change makes it; and that a thrown weapon did not go by `Frame rate`, as nothing drawn from the player's pictures in an actor's place did: those go now by their actor's move, and coins by theirs. Measured: thrown at 60 pictures a second, the box moves in every one of 33, by 1 to 3 pixels across, where it moved in every second one.
- From the video, measured: the box's place by the corner, which weapon goes where, the second and a half and the half second it fades in.
- Measured with no window:
  - In Mission 1 from a recorded state: ammo fired and kept through changes, a rocket launcher and a machine gun fired to the end, a third weapon with one of the two and with the pistol in hand, one of a kind carried, and throws standing, ducking, in a jump, to the left, up and with no grenades.
  - A thrown one lands about 100 pixels ahead on a floor at the same height and gives back exactly its ammo, alone or added to another of its kind. In the boss room of Mission 2 it falls to the soldiers' floor, and at both sides it stays in the view.
  - Through a change of part, a death, the pause and a saved state, and with two players: changing, throwing, one taking the other's, dying and a change of part.
  - The button on the path the game is played on, from the keyboard and from a virtual pad, and a recording of 5,198 frames with it, replayed the same bit by bit.
- Played by the player on 2026-12-15, who says it works very well.

### All the music 15% quieter, and the Dungeon's more

- What plays: every song's file is at 85% of what it was, under the options' Music volume, and the Dungeon's goes from 60% to 45%, a quarter less. They are the lines of `[volumes]` in `music.ini`.
- Why: the player's word, after playing: the Dungeon's was still loud against the others.
- Checked in the game's log, which says each song's volume as it starts. How much each one is heard was measured for the 60%, and not again. Not played.

### Melee hits give 500 points, and food the arcade's

- What plays:
  - Each hit of the knife, or of whatever the soldier has in hand for it, gives 500 points. It was meant to since the score came, and gave 100.
  - Food gives points as it is taken: the arcade's, 100 for the bananas, 500 for bread or fish, and 1,000 for canned food or a turkey. With two players, to whoever takes it. It still gives life with the arcade's rules off.
  - Food gone bad gives 10: bread left on the floor for about 4 seconds grows a mushroom, and canned food spills. The player remembered the mushroom. In the game both take a little life, which with the arcade's rules does nothing.
  - The number shows as in the arcade: its digits are thrown up one after the other from between the soldier and the food, come down in a line by the head, yellow and red by turns, and after a second the number goes up quicker and quicker, until it goes.
  - The stones of the arcade, which the game has among its items, would give 100 each. They do nothing in the game, and were not found in what could be read of its levels.
- Why: the player's wish. Under the arcade's rules food did nothing, as one hit kills whatever the life. The points are the arcade's, from the list they sent. At first they went from 100 to 500.
- Why the knife gave 100: a hit was the knife's by its class, 2, but the player's knife has records of three classes, and the one in their games is of class 6, as bullets are. Now it goes by the records themselves, as the soldiers' deaths do.
- Measured with no window:
  - In 14 stretches of the player's recorded games, the 12 hits of the knife, all of that record, give 500 each. Bullets, grenades and running over with a vehicle give 100, as before.
  - The number, against the player's video of Metal Slug X, at each step of the game's 30 a second: the digits' way up and down and their rest are the same to the pixel, and its way out within one. Its digits are those of the player's sheet of letters, which are the video's.
  - In the test room, bread and canned food left on the floor changed and gave 10 each, and with almost no life and the arcade's rules on, two mushrooms left the soldier alive, standing and jumping.
  - In the test room, each of the five foods gave its points, and with two players six turkeys taken by the second one gave it 3,000, with the first one's score as it was.
  - Not played.

### No shadows on the sky of Mission 5's air battle

- What plays: in the air battle of Mission 5 the planes and who rides them no longer lay a shadow on the air. Elsewhere a shadow could lie 8 rows over the floor, behind the body, or in mid-air under someone jumping, as in Mission 4 part 2: now it is on the floor, at the feet.
- Why: the player's bug mark. The game's map has tiles that are ceilings, solid only from below, and the shadows took them for floors. The air battle has nothing else: a row of them over the whole level, which keeps the plane from going higher. In other rooms a row of them lies right over a floor.
- Measured with no window, with the player's recorded buttons, 273 to 295 steps in each of 34 stretches of 32 parts, against the version before: in the air battle all 734 shadows are gone, and no other part lost one; they moved down in 9 stretches, and in pictures of four of those they are at the feet, where they were behind the body, or on the floor. Not played.

### The Dungeon's music is 40% quieter

- What plays: the Dungeon's music, at 60% of what it was, as loud as Mission 1's. `[volumes]` in `music.ini` has how loud each file plays, in percent, under the options' Music volume, and any other song can have a line. The game reads it at its start.
- Also: changing a volume does not make the 18 files again, which takes a minute; only a song whose file or loop changed is made again.
- Why: the player's word, and the measure agrees: that file is at -11.9 LUFS, with Mission 1's, 2's and 4's between -16.4 and -18.2. At 60% it is at -16.3.
- Measured in dumps of the player's sessions with only the music on, against the version before: the Dungeon's is the same sound at 0.600 of its level, and Mission 1's is the same as it was. Not played.

## 2026-12-14

### Frame rate in the options, in place of Smooth motion

- What plays: VIDEO in the options has `Frame rate` where `Smooth motion` was. ORIGINAL is the game as it comes, each of its steps shown twice (smooth motion off). 60 draws the frame the game repeats half a step on, as smooth motion did on any screen. Above that, the rates the screen shows evenly, up to its own: on the player's 180 Hz screen ORIGINAL, 60 and 180; on one of 240 Hz ORIGINAL, 60, 120 and 240; on one of 144 Hz ORIGINAL, 60 and 144. It changes at once. It is kept as `smooth_motion` in `[features]` and `frame_rate` in `[window]` of `settings.ini`; with no `frame_rate`, the screen's own rate.
- Why: the player's wish, with the rates that the screen shows evenly and one row in place of two, as they chose. A rate such as 120 on a screen of 180 Hz would show a picture for one refresh and the next for two, unevenly.
- Measured with no window, on the windowed path in real time, with the player's session of 2026-12-14 in Mission 1: at 180 Hz, 60 drew no pictures between frames, only the half step, and 180 one each refresh, at sixths of a step; on a screen said to be 240 Hz, 120 drew one every second refresh, at quarters, and with no line one each refresh, at eighths; ORIGINAL none. Driving the menu with buttons from that state: the row went 240, ORIGINAL, 60, 120 on a screen said to be 240 Hz, turning smooth motion off and on, and wrote `frame_rate = 120`; changed from 180 to 60 in the pause and back to the game, the pictures went from six a step to two. Not played.

### Smooth motion at the screen's rate: 120, 144, 180 Hz

- What plays: with `Smooth motion` on, on a screen faster than 60 Hz, every refresh of the screen gets a picture of its own, with everything a part of the step further on by when it shows. At 180 Hz a step of the game is 6 pictures, at a sixth of a step each, where it was 2; at 144 Hz 4 or 5, and at 120 Hz 4. The game's logic is the same, at 30 steps a second, and so is its speed. At 60 Hz nothing changes. With `Smooth motion` off, nothing changes either.
- Also: each frame of the game now shows for the same number of refreshes, 3 at 180 Hz, and 4 once every 74 frames, as the GBA's 59.73 frames a second fall behind the screen's 60. Before, a frame went to the screen as soon as it was ready, so on a fast screen they showed for 3 refreshes and sometimes 2 or 4, unevenly. A frame that is ready early waits for its refresh, so a button can take up to one refresh more to show, 5.6 ms at 180 Hz, and never more than that.
- Why: the player's wish, from the roadmap (item 12), and their screen is 2560x1440 at 180 Hz.
- How: the host reads when the screen refreshes from Windows' compositor, plans the refresh each frame of the game shows at, and between two frames draws the picture anew for each refresh in between (`patches/0023-presents-at-the-screens-rate.patch`). A picture drawn anew took 3.6 ms, too long for two of them between two frames at 180 Hz: its rows now go to 4 threads, and the renderer asks the view for the margins' map once a tile and not once a pixel, which was most of that time. Now 1.5 to 1.9 ms. That also made the game's own frames quicker to draw: 4.4 to 4.8 ms a frame, from 6.
- Measured with no window, on the windowed path, in real time, with the player's session of 2026-12-09 23:26 (Mission 1, walking and shooting), in 600 frames:
  - With the screen's own clock, 180 Hz: 592 frames shown for 3 refreshes, 7 for 4, 1 a refresh late, and 1,078 pictures between. Each step's six pictures at sixths of it: a move of 3 pixels a step goes 0 1 1 2 2 3, half a pixel a refresh.
  - Said to be 144 Hz: frames of 2 and 3 refreshes, 354 and 245, as 144 / 59.73 is 2.41. Said to be 120 Hz: 594 of 2 refreshes and 5 of 3. Said to be 60 Hz: the same as before, a half step in the frame the game repeats.
  - The pictures drawn by rows on 4 threads are the same, pixel for pixel, as drawn on one, in 5,000 pictures of five segments of four of the player's sessions.
  - 1,260 frames take the same time with the pictures between as without, 22.2 and 22.0 seconds, so the game's speed does not change.
- Measured in the player's own game, on their screen at 180 Hz in borderless full screen, all of Mission 1 and into Mission 2 (about 4 minutes), with the host's logs on:
  - In the levels, 1,199 to 1,208 pictures between every 600 frames, two in each frame of the game; frames of 3 refreshes and 4 once in 74, as by the clocks; 1 to 8 frames in 600 a refresh late, 4 most often. The game ran at its speed, with no sound lost.
  - Each picture took 0.7 to 1 ms to draw and 0.25 ms to present on their PC, and a frame of the game 3.4 to 4.4 ms to run (half of them).
  - Of the last 16,384 presents, 93 seconds: 97.4% came one refresh after the one before. The 276 that came closer than half a refresh each followed one that came late in its refresh, the two together two refreshes apart, so each in a refresh of its own. The longer gaps are the menus and the change of mission, where nothing is drawn between frames. The compositor's own count of refreshes does not help here: in a borderless full screen it counted about 240 a second.
- Played: the player says it looks smooth. At most a sudden move when jumping with the camera moving, now and then in some scenes, which the player does not think worth more. Likely the camera's next move guessed wrong at the end of a step, which at 180 Hz shows for up to five sixths of it (from reading the code, not looked into).

## 2026-12-13

### A game mode: ARCADE, ORIGINAL or CUSTOM

- What plays: the first row of the options' GAMEPLAY is `Game mode`. ARCADE puts all the arcade's rules at once: one hit kills, 3 lives, 3 credits, the harder bosses and Soldier Select before each map. ORIGINAL puts the GBA's: the life bar, and the bosses as they come. CUSTOM leaves each of those five rows to the player. In ARCADE or ORIGINAL those rows show the mode's values, gray, with MODE in place of NOW or NEXT, and do not change; the help says to choose CUSTOM for that. What the player had in CUSTOM is kept apart, in `[custom]` of `settings.ini`, and comes back on choosing CUSTOM again. Only the rules: explosions, deaths, music, sounds, shadows and the rest stay in VIDEO and AUDIO, as they will be mods. Difficulty (Normal or Hard), the tank on the steps, the game's fixes and two players are not part of it.
- `mode` in `[arcade]` of `settings.ini`: 0 ARCADE, 1 ORIGINAL, 2 CUSTOM. With no line it is CUSTOM, so a file from before keeps what it had; the one that comes with the game says ARCADE, which are its values already. A file that says ARCADE or ORIGINAL with other rules, as by a hand, gets the mode's at the start.
- Why: the player's wish, so that nobody has to set the arcade's rules one by one, with a CUSTOM for whoever wants to.
- Measured with no window, on the windowed path, driving the menu with buttons from a state of the player's Mission 1 (pause, Options, GAMEPLAY): ARCADE wrote the five rules (credits from 10 to 3) and kept the player's in `[custom]`; ARCADE, ORIGINAL, CUSTOM brought the 10 credits back; ORIGINAL turned the arcade's rules off at once; a file with ARCADE, 10 credits and the arcade's difficulty off had both put right after a run. In pictures, the rows with MODE and the help. Not played.

## 2026-12-10

### Shadows on the ground under soldiers, enemies and vehicles

- Fixed after the player's two bug marks, at corners and ledges:
  - Mission 4's rocks over the sea: grey squares in the sky beside them. The game's map makes the rocks wider than their picture, and the shadow darkened the sky there. Now it only darkens the level's own layer, and sprites behind its caster, never the far layers or the sky.
  - Mission 1's first slope and the wooden wall beside it: the shadow broke into steps of 8 rows on the slope, and a piece went up on top of the wall. The map only says where a slope is, by tiles of 8, so the ground now goes in a straight line along each slope, from the flat floor before it to the one after it, which is exactly Mission 1's. And from the middle out to each side, the shadow ends where the ground stops going on: at a step, an edge, a wall or a pit.
  - Measured by replaying both marks on the windowed path with no window, with the shadows' pixels marked against the same replay without them: on the rocks, the shadows lie only on the rock, and over the sea there is none; on the slope, the shadow goes along it; at the top, nothing over the wall; jumping down, on the ground below. The test room, a platform of the final battle and Mission 2's tank are as before. 1,000 frames of Mission 1 take 7.1 to 7.5 seconds with shadows and 7.4 to 7.6 without, which is the PC's own noise. Not played.
- What plays: everything the game lets you hit, the soldiers, enemies, vehicles, bosses' pieces, prisoners and boxes, and the soldiers' bodies, has a shadow on the ground under it, as the sun at noon: its own picture of that moment, squashed to a quarter of its height and turned over, so that it starts at the feet. It stays on the floor whatever the height: in a jump, falling, or under a helicopter. It darkens what is under it, about to half its light, so it looks right on any ground. On a slope or a step each column of it lies on its own floor, and on the final battle's platforms, which are sprites, on them. Shots, explosions, effects and the HUD have none, and neither does what the view does not show.
- Only how it looks changes: nothing feeds the game. `Shadows` in the options (VIDEO), or `shadows = 0` in `[features]` of `settings.ini`, leaves them out. It needs the camera, `view`.
- Why: the player's wish, with my recommendations, which they took: see-through, the picture squashed and not an oval, also for what flies, and a switch of its own.
- How: the frames each actor draws are kept as the game draws them, and laid on the floor under it, found in the game's map column by column, or on a ground that moves. A small change to the renderer (`patches/0022-shade-row.patch`) darkens what is seen there when it is behind what casts the shadow, so the caster, what is in front of it and the HUD stay as they are.
- Measured with no window: soldiers and the jumping player in the test room, with the shadow touching the feet (it started a row under them, and was moved); the player's session of 23:26 on the windowed path (the player jumping, a tied prisoner, a mortar soldier, a soldier thrown onto the watchtower); the player's mark of Mission 2 with smooth motion on, the tank with its shadow, the same in the frames between; and Tyra on a platform of the final battle. A prisoner hanging 183 rows over the view laid a shadow with nothing over it: only what the view shows casts one now. 1,200 frames take 6.51 seconds with shadows and 6.47 without. Not played.

## 2026-12-09

### Enemy soldiers die with the player's pictures, by what killed them, and bleed

- Fifth round, from the player's game, on 2026-12-10:
  - The shotgun now makes a soldier come apart in the big blood, with the knife's sheet in which it does, at the player's wish: it threw it off as a vehicle does. A vehicle still throws it, with no blood.
  - Soldiers on parachutes shot with the shotgun died as by bullets, with no big blood (the player's bug mark). Shot upwards, the shotgun hits with another of its nine records, of another class, which was not known: all nine are the shotgun now.
  - Measured by replaying the player's mark on the windowed path with no window: the four soldiers on parachutes come apart in the big blood, with the heavy scream; and in the test room, two soldiers shot sideways the same, with nothing of them left after. Not played.
- Fourth round, from the player's game:
  - Each frame of a death and of its blood now shows for two of the game's steps, a frame and a frozen one, as the game's own animations do. They went by at twice the speed, and some seemed not to last at all.
  - The knife's death in which the soldier comes apart in blood now goes as its last frame ends. Its last frame stayed on the ground as a body would, with nothing left to lie there.
  - The screams are as loud as the game's own voice that they replace. Their files are about 8 times as loud as the game's sounds, so even with the effects' volume down they stood out; they followed the effects' and the master's volumes already, and still do.
  - Measured with no window: in the test room, a knifed soldier's frames and blood each in two pictures of the game's steps, and nothing of it left after its end; a shot one lying, blinking and gone after; and in the player's session (segment 4, its three knife deaths), the game's voice at 1517 at its loudest and the three screams at 1514 to 1585. Not played yet.
- Third round, the player's screams, each in place of the game's own voice of that death, by what killed the soldier:
  - `grito fuego` for the flame shot and the fire bomb, and now also for the burned soldier of grenades, rockets, the iron lizard and the rest of the explosions.
  - `scream artilleria pesada` for a soldier that a tank's shell goes through, that a vehicle hits, that the shotgun throws, or that the shell's blast leaves nothing of.
  - `scream 01` for bullets and the knife, at random: one death in two has it, and the other keeps the game's voice.
  - One scream at a time, whichever it is: a new one stops the last. A death that comes back after loading a state or a rewind keeps the game's voice, and with a sound file missing, or `game_sounds` off, its deaths have the game's voice.
  - Measured with no window in the test rooms, logging each sound: 4 soldiers of the heavy machine gun, 1 with `scream 01` and 3 with the game's voice; the shotgun with the heavy one; a grenade and a rocket with the fire one; riding the tank, 87 soldiers through by the shell, hit by the tank or in the shell's blast, all with the heavy one and none with the game's voice. Not played yet.
- Second round, from the player's picture of how the bullets' blood should look and what they saw:
  - The bullets' blood now sprays ahead of the soldier, from its chest, and no longer sits on its body. `sangre.png` has that row the other way than the soldiers' sheets, so it is turned. Its place was measured in the player's picture: with the soldier's frame at its place, the blood's first frame fits it in all its 168 pixels.
  - The burned soldier of grenades, rockets and the like is now centered on where the soldier was, each frame by the middle of its body, leaving the fire out. Before, it sat 3 to 5 pixels to the soldier's front, and moved from frame to frame. It and the flame shot's burned soldier also keep their own colors now: some were by chance colors of the green uniform, which a blue or red soldier would have changed.
  - `grito fuego`, the player's sound, plays when the flame shot or the fire bomb burns a soldier. One at a time, as the player asked: a new one cuts the last, so six soldiers burned at once are one scream, not six. The game's own voice of that death is left out, at the player's word, so the scream is all that is heard; every other death keeps the game's voice. Without the sound file, or with `game_sounds` off, the game's voice stays.
  - Measured with no window: a soldier shot in the test room bleeds ahead of itself, one hit by a grenade flies and lands centered, and in the player's session of 23:26 (segment 8, on the windowed path) each of the four soldiers burned started the scream, in the test room three burned in one frame gave one. Not played yet.
- Fixed after the player's first game with it, who saw no knife death and at most a speck of blood:
  - Knife: most of the game's knife hits were taken for bullets. The knife has twelve records of its hit, by card and by blow, and only one of them was the class measured in the test room; the player's game killed with one of class 6, the bullets' class. All twelve are the knife now, by the record.
  - Blood: it was drawn behind the soldier's body, which hid nearly all of it. It goes in front now.
  - Measured by replaying the player's session of 23:26 on the windowed path with no window: in segment 4 the three soldiers killed with the knife now die with the knife's sheets, and the second and third rows of blood show in full; a soldier shot in the test room shows the first row in front of it. The other weapons of that session (machine gun, shotgun, grenades, rockets, flame shot, some with cards) died as they should. Not played yet.

- Every enemy soldier in uniform (with a rifle, a knife, a shield, a bazooka or a mortar, in green, yellow, blue, red or orange) now dies with the player's sheets in `art/sprites/muertes soldado`, and bleeds with `art/sprites/sangre.png`, in place of the game's four frames of falling. By what killed it, as the player decided before it was started:
  - Pistol, heavy machine gun, the tank's and the plane's guns, and the laser: one of the four ways of falling, at random, and the first row of blood at the chest, once.
  - Knife: on the ground one of the two sheets at random, in the air always the one for the air, each with its own row of blood (the second with the first sheet, the third with the second).
  - A shell of the tank's cannon that goes through a soldier: the knife's sheets, with no blood of its own.
  - The explosion of the tank's shell: the soldier is gone, and only the big blood is seen.
  - Grenades, rockets, the iron lizard, the enemy chaser, the super grenade, the drop shot and the plane's and the walker's missiles: thrown up burning, and on landing the second part of that sheet.
  - Hit by a vehicle, and the shotgun: thrown back, and the shotgun with the big blood.
  - Flame shot and the fire bomb: runs ahead burning for about a second, then burns down to ashes where it stopped.
- The sheets are the green soldier's, and each soldier dies in its own colors, those of its palette as it died. A soldier keeps the way it faced, and those that fly go towards its back. The bodies lie a little longer than the game's, about two thirds of a second, and blink before they go.
- Only how they look changes: the game's soldier dies and goes as before, and this goes on by itself, with its own fall, flight and run along the floor. `Soldier deaths` in the options (VIDEO), or `soldier_deaths = 0` in `[features]` of `settings.ini`, leaves the game's own.
- Why: the player's sheets and blood, and their wish to see each death by what killed it, as the Neo Geo has them.
- Measured with no window, in the test rooms, one weapon at a time, from the record of each hit: the class of each weapon's hits (bullets 6, the laser 15, the knife 2, the flame shot and the fire bomb 7, the shotgun 10, grenades, rockets, the iron lizard, the enemy chaser and the drop shot 5 and 9, the super grenade's own hit 12, a vehicle's body 4), and the tank's cannon by its records, in its code and seen killing (62 soldiers went through by its shell, one by its explosion, 25 hit by the tank). In pictures, one soldier at a time: each kind of death, the blood, a soldier made red that died in red, and the way each one faces. Replaying the player's mark of Mission 2, where a soldier is hit by the tank, on the windowed path: it flies off and lies on the ground. Not played.

### Smooth motion, a test, off as it comes

- The game's logic makes a step every two frames, and the second frame shows the same picture again, so everything moves 30 times a second. With `Smooth motion` on (options, VIDEO, or `smooth_motion = 1` in `[features]`), that second frame is drawn anew with everything half a step further on, by how it moved in the last step: each actor's sprites by its own move, the layers of the level by theirs, and the explosions with the level. So the picture moves 60 times a second. Only in levels.
- No more lag: the first frame of each step is the game's own, as before, pixel for pixel, and the buttons go to the game as before. Nothing is blended or made up: the same pictures of the game, at whole pixels, so a walk of 3 pixels a step goes 2 and then 1.
- What it gets wrong: something that stops or turns in that step shows half a step past where it ends, for that one frame. A move of more than 24 pixels in a step, as a new part or a soldier coming back, is not moved. The HUD and what is drawn on the canvas stay where they are; the signs over the soldiers and the bubble of two players do not move in that frame.
- Why: the player asked to try it, keeping the game's logic at its own steps, and to keep it if it looks good.
- Measured on the windowed path with no window, in Mission 1 from the state of its start: walking right, off, the ground moves 3 or 4 pixels on one frame and none on the next; on, 1 or 2 pixels on every frame, and the far back 1 or 0 on every frame. Standing, the game's frames are the same pixel for pixel with it on and off, and the frame between differs only where an enemy walks. Drawing that frame takes 3.0 ms in real time (3.2 at the 90th, 4.9 at most), of the 9.5 ms the frame waits. Played: the player says it looks and plays very well, but for jumps where the camera goes up or down, as landing on a higher place.
- The camera going up and down, fixed after the player played it. The frame between took the camera on as far as it had just moved, so where the camera slows down to stop, as after landing on a higher floor, it went past where the next step put it and came back: the picture jumped up and down by a pixel or two. Now it takes the camera's next move by the camera's own rules: the canvas's glide up and down as the view makes it (where it goes, how fast it speeds up and slows down, and where the picture holds it), and the game's camera, read from the ROM, which moves up and down half of what it lacks each step, and sideways by a speed that goes half the way to an eighth of what it lacks. Up and down, half a move is rounded towards 0, as a move of 1 pixel is often the last one, of the camera stopping or the top of a jump. Sideways the rounding stays, as it keeps a walk even.
- Measured with no window, for a minute each, invincible: climbing the tower of Mission 1, jumping left and right, and walking and jumping through Mission 1 part 0. The frames between that went past the next frame of the game: up and down 0 and 0, where the earlier way gave 125 and 20, sideways 0 and 0, where it gave 10 and 11; in pictures of 300 frames of each, none either way. The climb again, run the same with it off and on: the game's frames, 201 of them, the same pixel for pixel, and of the 199 frames between, one goes 1 pixel the wrong way, on the step the soldier lands. Walking, the ground still goes 1 and 2 pixels by turns. Played: the player says it is fixed.
- A line of one pixel at the top of the GBA's picture, fixed, from the player's bug mark in the forest of Mission 2 part 0 (riding the tank, the camera going up): in some frames between, a row of the ground showed across the trees, at the picture's top row or the two under it. The frame between moves a layer by moving its scroll, and the renderer took what is inside the GBA's picture from the game's own map, which only has what the game's picture needs: moved a few pixels, the edge row was one the game had not written yet, and still held the ground of an older place. Now the renderer knows how far each layer was moved, and takes what lies past the game's map from the level's data in the ROM, as it does for the view's margins (`patches/0021-frames-between-margins.patch`).
- Measured with no window, replaying the mark's own recording from its state: the four frames between with a line (at rows 15, 16, 21 and 23 of the canvas, under the HUD) have none now, and only those rows of those four frames changed; the game's frames, 111 of them, are the same pixel for pixel as with it off. In the climb of Mission 1, 4 frames between of 199 change, in single pixels at the edge of the picture. Not played.

### Two players choose their soldiers in Soldier Select

- With two players on, in Soldier Select the second player comes in with its Start, and from then on has a cursor of its own: the player's own signs, P1 and P2, as over the soldiers' heads in play, go over the middle of the face each one is on, with their arrows down to the top of its frame, as the player marked on a picture, side by side when both are on one face, and each face looks chosen, pointed at or gray by either of them. Both move freely, the second one with left and right and A to take its soldier and B to take it back, until one chooses: then that soldier is the other one's no more, and the first one's cursor stays on the one left.
- If the first one has chosen already, the second one's Start brings it in with the other soldier. So does its Start on the map of the missions and on a mission's picture, where the top says 2P PRESS START, blinking, and 2P READY once it is in, and it comes in at the mission's start. In Soldier Select, PRESS START is at the bottom while it is out.
- The two soldiers always differ: the second one is the soldier the first one is not. The option `Second soldier` and the line `two_players.soldier` of `settings.ini` are gone.
- In those screens each player has its own controls, as in play (`[devices]` of `keybinds.ini`), where before the menus took any pad as the first one's and the second one had none (`patches/0019-second-player-in-menus.patch`).
- Why: the player asked for both to choose, the soldier one takes locked for the other, a way to tell the cursors apart, and the second one's Start on the map too.
- Measured with no window, by the debug port, from a blank save with the second one's buttons from the word tools use for it: the second one in by Start, both cursors on Walter, the second one takes him, the first one's left does nothing and it takes Tyra, and in play the first one is Tyra and the second one Walter; the first one takes Walter and the second one's Start then gives it Tyra, stamped as chosen; and alone to the map, where the second one's Start makes 2P READY and it comes in with the soldier the first one is not. Not played, and the host's change for the controls only read and built: no real keys or pads were tried there.

### The game over waits for its music, and the result's back turns as a cube

- After a game over with the arcade's rules, its picture now stays until its music has ended, the game's song and the player's file, and half a second more, before the result comes: about 9.5 seconds from the picture's start, where it was about 4. At most 20 seconds in its menu.
- Behind the result and its letters, the player's two blueprints, the tank from the front and from its side, are the faces of a cube that turns to the left, as the arcade's: the face going away narrows to the left as the next comes in at the right, a face every 2.2 seconds, as long as it takes one to go by in the player's video of the arcade, at an even speed and with nothing else on it. The records' list in Base Camp turns the same way, from its first face each time it opens, as the player asked after seeing it.
- Why: the player asked for the game over to last until its music ends, and for the back to turn as the arcade's does while the letters are written.
- Measured on the windowed path with no window, in real time, through its observe port, from a level with the byte that ends a mission: the picture from 1.2 seconds, its menu at 4.4, the game's song 14 over at 10.2, and the result with song 0 at 10.7; pictures of the back every 0.4 seconds, from the front face through the turn to the side one. The list's back in pictures as it opens, turning. Not played.

### High scores after a game over, the title's music, and the player's blueprints behind them

- With the arcade's rules there is no continue at Mission Failed: its picture shows for a moment with no choices, then the result with its initials, as after the ending, under the title GAME OVER, and then Base Camp. The game's own Back to camp is chosen for the player, and the card the game gives on going back comes as always.
- While the result is up the title's music plays, song 0, from the player's file as the rest. On the ending's side its song starts after it, as before.
- CONTINUE in the result is now the credits each one used in the whole run, with no limit: before it was the count the score keeps for its points, which stops at 9. The prisoners are those of all the missions won, and the score the run's.
- The player's `art/pantalla de creditos.png`, their two blueprints, is behind the result and the records: the canvas takes it from 8, 22, so the left one is whole and the right one starts at the right side, as the arcade's screen has them. The tool now also looks in `art/` for the menus' backs, and can take a window of a larger picture.
- With the game's own rules nothing changes there: Mission Failed keeps its two choices, and a game over starts the score from 0 at once.
- Why: the player left that picture and said which music goes there, and asked for the name after a game over too, with no continue in the arcade's mode, and for the count to be the credits used.
- Measured with no window, by the debug port: from a level with 654,321, 3 credits used and 7 prisoners, the byte that ends a mission: Mission Failed with song 14, a second after its menu the result with song 0, ZZZ written and put first, its menu taking Back to camp, and on to Base Camp with all at 0. From the final battle's tally, the result with song 0 two frames after the ending's dark frame, and song 15 as the ending starts. The back in pictures. Not played.

### High scores: the final result with initials, and RECORDS in Base Camp

- After the final boss's tally, before the ending, a screen of its own, as the arcade has it: its title a letter at a time, then each one's result, the continues taken, the prisoners freed in the missions won and the score, the first two numbers running before they stop. If the score makes the table, its place shows, as 8TH, and three letters are written: left and right (or up and down) choose one, OK takes it, BACK goes back one, Start ends there. 30 seconds for it, and the time runs out with the letter chosen. A second before that, OK takes the lines to the letters at once. Then a second to see it, a fade, and the ending as before.
- With two players, the second one's column is beside the first one's, and each writes in turn, as in the menus any pad is the first one's.
- The table: the ten best, best first, kept in `saves/records.ini` next to the save, a line each, the score and the letters. Before anyone makes one it has the two soldiers from 500,000 down.
- Base Camp has a RECORDS row, between OPTION and QUIT: the table, its rows coming one by one from the first, and the place last written blinking in yellow. OK shows them all at once, and then OK or BACK goes back. The buttons are a little closer together, for seven.
- Leaving a mission and going back to Base Camp, by the pause or by Mission Failed, starts the score from 0, with the continues and prisoners. After a mission won it goes on, as when the game's own rules go through Base Camp. Once the result is written the run is over and starts from 0 too.
- Behind both screens the map's picture, darker. A picture of the player's, `art/sprites/records.png`, 320 by 224, would take its place.
- Why: the player asked for the arcade's screen at the end, to write initials, and a place in the main menu to see the table, to end the arcade part.
- Measured with no window, from the state of the player's final battle's tally (score 171,702, 2 continues), by the debug port: the result in pictures, CLA written with a B in the middle and put eighth, `records.ini` written, the scores at 0 as the ending starts, Start to Base Camp, the RECORDS row and its list coming in with CLA in yellow, and back. On the windowed path with no window, from the same state: the screen with the pad's hints, and the time running out with A. From a level by the pause's Back to camp: 12,345 at 0 at Base Camp, and kept with the run's flag of a mission won. Not played. The prisoners show 0 from that state, as its mission was won before it was saved: in a run they add up at each mission won.

## 2026-11-29

### The window stays as you left it

- Alt+Return's choice is remembered: the game writes the window's mode to `settings.ini` when it changes, so the next start is as the last one ended. Before, each start went back to what the file said, and the hotkey had to be pressed again.
- In the options, SYSTEM's `Window mode` and `Window size` change at once, where they waited for the next start. A size chosen in full screen is taken when it is a window again.
- Alt+Return goes back to the last full screen mode the window had, so with exclusive chosen in the options it is exclusive again, and not borderless.
- Why: the player asked for the choice to be remembered and to be in the options.
- Measured with no window, on a copy of the settings: the hotkey from a window leaves `fullscreen = 1`, and twice leaves 0; started in exclusive, once leaves 0 and twice 2. Through the options, by a recording of buttons from Base Camp: borderless at once (the window's picture is the display's 1024 by 768), size 4 chosen there, back to a window, and the window's picture is 1280 by 896 with `fullscreen = 0` and `scale = 4` in the file. Not played: a real display's change of mode was not tried.

### Only the last 10 sessions' recordings are kept

- Each session in a window leaves a recording in `build/diagnostics/replays`, and nothing took old ones away: 250 sessions and 6.5 GB by now. At each start the game keeps the newest 10 and takes the rest away, in the background. `[debug] keep_sessions` in `settings.ini` says how many, and 0 keeps them all.
- The first start after this takes away about 6 GB, so the folder may take a moment to shrink.
- Bug and attack marks are apart, in their own folders, and stay until the player deletes them. A mark's own states are in its folder, but the segment of the recording it names goes with its session.
- Tests with no window are not counted among the 10, and never clean the player's folder.
- Why: the player asked for the last 10 to stay and the oldest to go.
- Measured with no window on a folder of made-up sessions, 22 of them with tests and another exe's among them: the 10 newest of the player's stay, with the tests between them, the 7 older go, and a file that is not a recording stays. The player's own folder was not touched by it: it will be at their next start.

## 2026-11-20

### The flame shot's clouds, no longer made of blocks

- Behind its first cloud, a flame shot leaves seven more and then a last one. The game only gave the first and the last a flame of their own: the seven were the normal explosion's pictures, drawn one and a half times as large by the GBA, which makes each pixel a block, in front of the good flame. Now each of the seven plays the last cloud's own pictures, at their own size: the lower rows of the player's `flameshoot.png`, which are the game's, drawn from the ROM. To a side, mirrored for the left, and up or down.
- Each plays its 25 pictures to the end, a step each: it goes with its cloud while the game has it, half a second or so, and ends where the game took it away, so a flame lasts a little longer than it did, and rises as the last cloud does.
- Only the picture changes: what the flame hits, and for how long, is as it was.
- Why: the player marked the flame shot and pointed at the rows of their sheet that are for the clouds behind.
- Measured with no window, from the state of the player's mark, a shot to the right, to the left and up, in pictures of each frame: no blocks in any, the clouds in the flame's colors, to the left on the left of the soldier, and up in a column. Each actor of a shot was followed by its address to know when it comes and goes. Not played, and a shot down not tried: it has the rule of a shot up.

### Three volumes: master, music and effects

- The options' AUDIO has three volumes, in percent, each changing at once and going by fives: `Master volume`, for all that sounds; `Music volume`, which was there for the music from files and now is for the game's own music too, when a song has no file or `Music from files` is off; and `Effects volume`, for shots, explosions, voices and the arcade's sounds.
- Master and effects go from 0 to 100. Music goes to 200, but over 100 only the music from files gets louder: the game's own sound has no room over what it is.
- The `Credits` row goes by ones again: since it went up to 99 it had been going by fives, as a volume does.
- Why: the player asked for a master volume and one for each kind of sound.
- Measured with no window, on the path the game is played on, from dumps of the sound in Mission 1 part 0. The effects alone, firing: a level of 1,237 at 100, 603 at 50, and silence at 0. The game's own music alone: 1,974 at 100 and 1,015 at 50. All of it at half the master: the same as half of it at full, sample by sample. With the effects at 0 and a file playing, the file is in the dump exactly and nothing else is. After loading a state, the effects at 50 are as loud as before it. Not heard by anyone, and the options' rows not tried: they are rows like the music's.

## 2026-11-19

### Painted levels keep their colors past the map's edges

- Where the view shows more than a level has, above its top and under its ground, a level painted by the player now goes on in the painted colors. Until now those rows were in the game's own: the view makes them by repeating the last row of the map, and it repeated the game's tiles, not what was painted over them. It showed in Mission 2 part 1, which is painted whole, as a band of other colors along the top of the trees and along the bottom of the ground.
- What the player paints in those rows themselves is kept as it is: only where the picture has nothing does it take what it has in the row that is repeated.
- Why: the player saw the change of color in two places of Mission 2, and guessed its cause.
- Measured with no window, in pictures from four states of the player's game in Mission 2 part 1 and two in part 0, before and after: in the three where the view goes past the map (32 rows over it in two, 32 under it in one) those rows changed, 817, 1,674 and 7,195 pixels, and nothing else did; in the other three nothing changed. Seen in the pictures: the trunks go on to the top in the painted colors, and the ground to the bottom. Not played.
- Not done: the rooms narrower than the view, which it mirrors past their sides, would need the same sideways if one is painted and shows it.

### A backdrop around the game in full screen

- Where the window is wider or taller than the game's picture, as in full screen on a wide display, the player's picture `art/fondo.jpg` is drawn behind it, where it was a flat dark blue, and the game's picture has a frame around it. The picture is made as large as it takes to cover the window, keeping its middle.
- The game covers the middle of it. On a display of 1920 by 1080 the game is 1540 wide, so what shows is 190 columns at each side: with this picture, its sky and its sea, and not the soldiers in the middle. A picture made for those two strips would show whole.
- In the options, VIDEO, `Backdrop` turns it on and off at once. In `settings.ini`, `[window] backdrop_dim` makes it darker, in percent, and `backdrop_frame = 0` leaves the frame out.
- Why: the player asked for it, so that full screen is not black at the sides.
- Measured with no window, from what the window itself draws (`GBARECOMP_PRESENT_DUMP`, new, with `GBARECOMP_WINDOW_SIZE` for a window of 1920 by 1080): File Select and a level with the picture at both sides and the frame, the same at half its light with `backdrop_dim = 50`, and on a display of 1024 by 768 the picture in the strips over and under the game. Not seen on the player's display, and the options' row not tried.

### Credits at the bottom of the screen

- With the arcade's rules, the credits left are written at the bottom left as it is played, `CREDITS 3`, as the arcade has them, and at the bottom right too when a second player can join, in the colors of the score's digits, white down to blue. A credit is a continue: each one taken is one less, and both players take from the same ones. With no limit it says `FREE PLAY`. The prisoners' icons go one row up, over them.
- The credits last a whole game, as the player chose: a mission starts with the ones the last one left. They start anew when a file is chosen, with the game's own continue after Mission Failed, and when their number is changed in the options. Lives are still anew at each mission. Until now the continues were anew at each mission too.
- In the options, GAMEPLAY, `Continues` is now `Credits`, and goes up to 99 where it stopped at 9. It is the same setting, `[arcade] continues`.
- Why: the player asked for the credits to be chosen in the options and shown under the game, with a picture of the arcade, then for them to last the game, and for the score's colors.
- Measured with no window. In pictures of a level: `CREDITS 20` at both sides with the setting at 20, `FREE PLAY` with it at -1, only the left one with two players off, and the letters' rows in the colors of the score's digits. With 20 credits and one life, in Mission 3's boss: the soldier killed, the continue taken with Start, 19 left; the mission won and the next one started, which the log says starts with 19. Not tried: the options' row, and a new file or Mission Failed giving them anew, which are read from the code.
- A state or a rewind does not bring a credit back: they are counted outside the game's memory, as the lives are.

### Mission 3's boss: the train's ends, and the laser's ending up to the top

- The train has its two ends. The game's train is three cars, and it only ever had the middle one and half of each of the others, as the GBA's screen never showed more: the wider view showed where they were cut. The player drew the missing halves (`boss 3 extendido solo lo nuevo.png`), and they are drawn past each end of the game's train, 68 pixels at the left and 71 at the right, as part of its layer: behind the sprites, fading with it, and moving with it.
- The ends' wheels turn with the others. As the train moves the game draws its wheels turning over the still ones, two pictures that alternate every 2 steps. The player's picture has the second one for the new ends too, under the train, and each is shown on the same steps as the game's.
- The train bent, as the boss dies, keeps the same ends: they join it with no seam.
- The laser's ending reaches the top of the view. As the laser goes out it breaks up into wisps, which the game drew up to where the GBA's screen ended, 56 rows under the view's top, so the laser seemed to be cut there. Two more pieces go over them, as the player proposed, by mirrors: the first is the last of the game's upside down, starting where that one ends, and the second the same one again over it.
- Why: the player asked, with the pictures and a mark of the attack.
- Measured with no window, from the states of the player's mark. Placed over a picture of the game, the player's whole train is the same pixel for pixel at its new end, and differs only where the cannon and the turrets are in front of it. The left end's wheels are the still ones in 100% of their pixels on the frames the game shows its first picture, and the other ones in 100% on the frames it shows its second, over 24 frames of the train moving, and the right end's the same, over 78 frames in a longer run. The boss killed in a test (its last hit written in memory): the bent train has the ends. The laser's ending, in pictures every 2 frames: the wisps go on to the top with no step where the pieces join. Played by the player the same day, who says it works.
- One step of it is as the game has it: between the laser and the wisps the game draws only the lowest part of the laser, 32 rows short of the top, for a thirtieth of a second.

### The ending and the staff roll in the map's frame

- After the final boss, the ending's pictures and the staff roll are shown through the same frame as the map of the missions, over the same back. Until now they were the game's small picture with black all around it.
- The frame fades in and out with the game's picture, as the map's does.
- Why: the player got to the ending and asked for the map's frame there.
- Measured with no window, in pictures, from the states of the player's own game: two of the ending and two of the roll have the frame and the back; from the final battle's tally the game goes on into the ending with the frame fading in with it, and Start there fades it out and goes to Base Camp. The player's game also settles what was only read from the code: the ending plays song 15, and the roll song 16.

### The last three songs from the player's files

- Every song of the game now has a file. The three that were left: the Dungeon (`Assault Theme`), Mission Complete (`Carry Out`) and the ending's song before the staff roll (`End Title`, a WAV the player cut).
- The Dungeon's goes round every 242 seconds, which is two of the game's rounds: of a file of 266 seconds, that is nearly all of it before its fade. The other two play once, as the game's do. Mission Complete's file is 8.3 seconds against the game's 10.6, and the ending's 17.8 against 21.7, so each ends a little before the game's own would, and then nothing sounds until the next song.
- The Dungeon's and the ending's were measured against the game's songs, by the notes that sound, and each is clearly its song. Mission Complete's goes by its name, Stage Clear: 8 seconds are too few for that measure to tell.
- The ending's song was noted before as 12 seconds: it is 21.7, measured.
- `build/music` is 414 MB for the 18.
- Why: the player brought the three that were missing.
- Measured with no window, on the path the game is played on, from the dump of the sound: each in place of another song. Mission Complete's and the ending's, in Mission 1 part 0, are exact from their first second to their end (alike 1.000), and then the music is silent. The Dungeon's, in Base Camp for five minutes, is exact, and after its join it is where the round puts it, DUNGEON. Not heard by anyone, and not tried in their own scenes: the Dungeon, a mission's end and the game's ending. That the Dungeon's parts and a mission's end ask for those songs is read from the ROM; that song 15 is the ending's is inferred from the code, not seen.

### Seven more songs from the player's files

- Seven more of the game's songs play from the player's files: the title and File Select (`file select and tittle screen`), Mission 3 (`mision 3`), Mission 5 (`Stage 5 tense music`), every boss (`boss battle music`), the final battle (`Final Attack`), the caves and the other short parts with that song, as Mission 1 part 3 (`cuevas`), and Mission Failed (`Gravestone`). With the first eight that is 15 of the game's 18 songs. Left with the game's own: the Dungeon, Mission Complete's 10 seconds, and a song of 12 seconds that is probably the ending's.
- Where each sounds is the player's word, and it agrees with the game: the ROM has a song for each part, and the same comparison by notes as before puts each file on that song. The title's cannot be compared so: the game's music there is one track of drums, with no notes. The first notes took it for silence, as it is seven times quieter than the other songs. The player said it was there, and it is.
- These files go round too, another way. The first eight repeat their round sample for sample. These are alike from one pass to the next but not the same, as a recording is, so the tool looks for the lag at which the file is most like itself, goes round the first time it can, far from the fade at the end, and mixes the last 80 ms into what comes before the round's start. Rounds found: the title 31.9 seconds, the final battle 87.2, Mission 5 71.8, the bosses 46.6, the caves 78.8, Mission 3 179.7, which is two of the game's rounds, as its first and third passes are the ones most alike.
- A song the game plays once has a file that plays once: Mission Failed's and the staff roll's. Before, the staff roll's file started again while the game's song was still going, and Mission Failed's file, a little shorter than the game's, started again a frame before the end and was cut. The tool reads from the ROM which songs go round, and looks for no round in the others: the staff roll's file is like itself every 7.4 seconds, which it would have taken for one.
- A file no longer dips for a frame as its song starts.
- `build/music` is 345 MB for the 15, with what is past each round's end left out.
- Why: the player brought the files, and said where each one sounds.
- Measured with no window, on the path the game is played on, from the dump of the sound: the title's file from the title on and through File Select, exact (alike 1.000, nothing left once it is taken away) and at the round's start after 46 seconds; each of the others in place of the song of Mission 1 part 0, exact from its first second, and where the round puts it after the join (the final battle's at 14.77 seconds of the file, Mission 5's at 11.82, the bosses' at 31.94, the caves' at 14.86, and Mission 3's, played in Base Camp for its three minutes, at 29.43); Mission Failed's in its own scene, reached by leaving Mission 1 alone until it failed: Mission 1's file fades, the new one plays its 9 seconds exactly, and then nothing sounds. The player's volume, 70, is the gain measured in all of them. Not heard by anyone: a join made by mixing is not sample for sample, and only an ear says if it shows. Not tried in their own scenes: the bosses, the final battle, Missions 3 and 5 and the caves, whose songs the tests started in another part; that each of those parts asks for that song is read from the ROM.

### Stereo sound, and the music from the player's remastered soundtrack

- The sound comes out in stereo. Until now the port had one channel, the same on both sides.
- Music from files. The player brought a remastered soundtrack, `Metal Slug Advance OST`, 8 MP3s in stereo, and each plays in place of the game's song it is: Base Camp (Menu), Soldier Select (Character Select), Missions 1, 2 and 4 (Stage 1, 2 and 4), the rooms of Mission 5 that have their own song (Stage 5), the staff roll, and a song the game seems not to use (Unused). Which is which was measured, not taken from the names: each of the game's 17 songs was recorded and compared with each file by the notes that sound. `music.ini` has the list, and a new file is a new line there. A song with no file is the game's own, as before: Mission 3, Mission 5's main one, the Dungeon, the bosses, the final battle, Mission Failed and three short ones.
- A file goes round with no cut. The soundtrack's files play their round twice and fade out, and the two passes are the same sample for sample, so the tool finds the place by itself and the game goes back from there, before the fade: Base Camp's round is 66 seconds, Mission 1's 54.86, Mission 2's 70.4, Mission 4's 53.33. The staff roll's file does not repeat, so it plays once, and again if the game's song is still going.
- It follows the game. The game's own song still plays, silent, and the file does what the game does with that song: it stops in the pause and goes on from the same place, fades when the game fades it, and starts again when the game starts it. A saved state or a rewind takes the file back to where it was.
- The game's own sound has some stereo too, with `Cleaner sound` on. The game's songs pan their instruments, the drums most of all, and its sound engine makes a left and a right mix, but the game only ever played one of them on both sides, so on a GBA a pan just made an instrument louder or quieter. Now each mix goes to its side. It is mild: the two sides are 99% alike in the menus' and the levels' songs.
- In the options, AUDIO has three more rows, all changing at once: `Stereo`, `Music from files` and `Music volume`, in percent, by fives. As the files come they are about as loud as the game's own music was (measured: 3,000 against 3,200), so it starts at 100.
- The files are made by `tools/music.py`, which `build.py` and `play_320x224.cmd` run, only when a file is new: `build/music`, 228 MB. It reads the MP3s with ffmpeg, which is not part of the project: Stremio's on this PC. Without it, the game keeps its own music. The soundtrack is someone else's work and stays out of git.
- Why: the player asked to try stereo with the soundtrack they found.
- Measured with no window, on the path the game is played on, from a dump of the sound as it is made (`GBARECOMP_AUDIO_DUMP`, new): in Soldier Select, the boat's scene, Base Camp and Mission 1 the file is in the dump exactly (alike 1.000) and what is left once it is taken away is 1 part in 3,000 where nothing else sounds, so the game's own song is silent; past a round's end Base Camp's file is at the round's start to the sample; in the pause the dump is silence and the file goes on from its place after it; after loading a state saved 500 frames before, the file is where it was then; with `Cleaner sound` off it plays too. The two sides differ only with `Stereo` on. A recording made with all of it on replays bit by bit from the same segment as one made without it. The options' rows were changed with no window, in pictures. Not heard by anyone: `logs/audio/musica_estereo_2026-11-19.wav` has 70 seconds of it, from Soldier Select to the start of Mission 1. The staff roll's file, played in a test room in place of that room's song, got to its end at 101.6 seconds and started again. Not tried: turning the music off and on in the middle of a song, by ear, and the game's own staff roll, which no test got to.

## 2026-11-18

### The options on the player's picture of their screen

- The options menu is drawn on the player's `option menu.png`: it has the title on a plate, a bar of five cells for the tabs and a box for the rows, so the menu's own title and window are gone and each thing goes in its place. A tab's name is in the middle of its cell, the one open in yellow as before, with the buttons that change tabs at the sides of the title's plate. The rows and their help are inside the box, and the buttons' hints on the band under it.
- The box holds six rows where the window held eight, so a tab with more scrolls sooner, as it already did. Their marks, `^` and `v`, have a column of their own past the rows' tags, where a tag as long as RESTART used to be under them.
- From the pause it is the same screen. Without the picture, the options as they were.
- The player's newer `menu fondo.png` and `solider select.png` go in with the same build, with no change to the code.
- Measured with no window: pictures of the five tabs, of a tab scrolled to its end, of a row waiting for a restart, and of the options from the pause; and the windowed path from a trace of buttons, with pictures of two tabs with a pad's buttons shown, ending well in Mission 1. Not played. `logs/menus/opciones_2026-11-18.png` has the pictures.

### Base Camp: the player's title, in the middle of the top, and the panel inside their frame

- The game's title, BASE over CAMP at the top left, was exported to `art/menus/base camp titulo.png` for the player, who drew it again as both words in a row, in other colors: `art/sprites/base camp titulo.png`, 133 by 17. It goes in the middle of the top of the screen, in the dark band the player's new back has over its frame.
- That back, `menu principal.png`, now has a frame around the machinery, from row 38 to row 189. The buttons were already inside it. The panel of the cards, the prisoners and the questions was taller than it and would have covered the title, so it now takes the frame's top, right side and bottom: 152 rows where it had 190. Its lists have their rows 22 apart, where they were 28, and a card open has its name, its picture and its three lines closer together.
- Without the player's title, the game's own at its place, as before.
- Measured with no window: pictures of Base Camp's list, the cards with the cursor on the first and the third, a card open, the prisoners, and the questions of saving, quitting and proceeding; and the windowed path from a trace of buttons, with a picture at Base Camp, ending well in Mission 1. Not played. `logs/menus/base_camp_2026-11-18.png` has the pictures.

### Soldier Select and Mission Failed: the player's pictures of the whole screen

- Soldier Select is the player's `solider select.png`, all of the screen and in front of everything of the game's, with the faces of their `personajes estado de seleccion.png` behind its two holes: in gray the soldier the cursor is not on, in color the one it is on, and smiling once chosen. The faces are the game's own, 88 by 104, with colors a little changed, and they go behind the hole and the shadow the picture has around it, where they fit to the pixel. The game's red stamp still comes down on the face chosen, over the frame as the game has it, which is this change's own choice, as is the button's hint between the two names. It is the same screen when it comes before the map, with arcade rules.
- Mission Failed is the player's `game over.png`, all of the screen, from the moment the game's letters would start to come until it fades out: no letters and no frame of the game's are shown, as the picture has its own. Its two choices, Continue and Back to camp, are written over the dark top of the picture, with no window, which is this change's own choice of a place that covers none of the drawing.
- Without those pictures both screens are as they were. One thing fixed in that: Mission Failed had the map's back while its letters came and File Select's once its choices showed.
- Measured with no window: pictures of Soldier Select coming in, with the cursor on each soldier, each one chosen with the stamp, and fading out, from a new file and before the map; of Mission Failed from the level's fade through its choices, the cursor moved, and out by each choice (Continue starts the mission again, Back to camp leaves); a tour of all the other menus, as before; and the windowed path from a trace of buttons, with a picture of Soldier Select at rest and with Walter chosen, ending well in Mission 1. Mission Failed was not tried on the windowed path. Not played. `logs/menus/soldier_y_game_over_2026-11-18.png` has the pictures.

### The menus' backs: one of the player's for each screen

- The player made a back of the canvas's size, 320 by 224, for each screen, and said which is which: `titulo.png` behind the title, `menu fondo.png` behind File Select and the options, `para el mapa.png` behind the map of the missions, and `menu principal.png`, now of that size too, behind Base Camp, whole, with no band and no scaling. For what the player did not name, this change's own choice: Soldier Select and Mission Failed have File Select's, and a mission's picture, which comes right after the map, the map's. Their first one, the gradient, stays in `art/sprites` and goes wherever one of these is missing.
- Measured with no window: pictures of the title, File Select, Difficulty, Soldier Select, the map, a mission's picture, Base Camp with its cards, a card and its prisoners, and the options, each with its back; and the windowed path, from a trace of buttons through all of them and into Mission 1, ending well. Not played. `logs/menus/menus_2026-11-18b.png` has the pictures.

### The rest of the boat in the first scene

- The boat that brings the soldiers to the beach ends 8 pixels past the GBA's left edge, as nothing more of it was ever seen there, and the wider view showed where it is cut, with the soldiers at its back standing on the sea. The player drew the rest of it, in two pictures in `art/sprites`: `intro barca.png`, the hull, which goes in front of the soldiers, and `intro barca fondo.png`, the far rail, which goes behind them. Each goes with the boat's own sprite of that side, at its depth, and moves with it as the boat comes in and rocks.
- Where they go was found from the ROM: drawn beside the boat's two frames, the hull, its rail and its red line go on with no seam, and the colors of the columns that meet agree best at that row.
- Measured with no window: pictures of the scene from the boat coming in to the soldiers jumping out, with the boat whole to the left edge of the view and the soldiers between its rail and its hull; and the same scene on the windowed path, ending well. Not played. With `sprite_art` off, or without the pictures, the boat is as it was.
- For finding such things: `MSA_DRAW_LOG=1` logs each frame an actor draws, once for each of its states, with where, its palette, its tiles and its depth.

### The menus: the player's backs, the logos' white to the edges, options in Base Camp, and a difficulty that stays

- The player's two pictures, of the Neo Geo's, are behind the menus (`art/sprites`, cut by `tools/sprite_art.py` into `interface_art.bin`). `menu de stages y de antes de menu principal.png`, a gradient, is behind the title, File Select, Soldier Select, the map of the missions, a mission's picture, Mission Failed and the options, in place of the plain one made by the code. `menu principal.png`, the machinery the game has behind its own menus, is behind Base Camp. Both are 304 wide and the canvas is 320: the last 8 columns of each side go on mirrored. The machinery is 136 rows tall of the canvas's 224: first it was a band across the middle, and the player, on seeing it, asked for it at 1.5 times its size, with its sides out of the picture, which is how it is: 204 rows, with 10 of the gradient over and under it.
- Base Camp's panel, for the cards, the prisoners and the questions, had a darker copy of the game's back in it, which is how the GBA showed one thing through another. Now it is what is behind it seen through black, as the player asked: 5 parts in 16 of each color.
- The logos at the start: around the game's picture the canvas has the logos' own backdrop, white under Ignition's and SNK Playmore's, where it was black, and it fades with them.
- Base Camp has the options: OPTION, between SAVE and QUIT. The game knows nothing of it: its cursor waits on the row before or after. Its buttons are 22 apart where they were 30, to fit six.
- The difficulty is chosen once and stays: `Difficulty` in the options is now a setting, `difficulty` in `[game]` of `settings.ini`, and from then on every file plays with it, whatever it was saved with, until it is changed. A new file's question writes it too. It can be changed in File Select's options now, where it said BY FILE. With no such line, as the file comes, each file has its own, as before.
- The options have the gradient behind them, also from the pause, with a darker strip under the help's small letters, which the gradient's light end made hard to read.
- Measured with no window. Pictures of each screen from a blank save: the logos white to the edges and through their fade, the gradient behind the title, File Select, Difficulty, Soldier Select, the map and the mission's picture, Base Camp with the band and its panel over it with the cards, a card, the prisoners and the questions. Base Camp's list by its cursor: from SAVE down to OPTION with the game's cursor still 3, the options open with A and close with BACK on OPTION, down to QUIT (4), down to MISSION (0), up to QUIT, up to OPTION with the game's still 4, up to SAVE (3). The difficulty: a new file's question wrote `difficulty = 0` in the test's copy of the settings, HARD in the options from Base Camp wrote 1 with the byte 1 and the rank 8 at once, and a start with that line and a state saved in Normal had the byte 1 and the rank 8 five frames on, and in a level. The windowed path, with no window, from a trace of buttons: logos, File Select, Base Camp, the options from it with the difficulty changed, the map and into Mission 1, ending well, with the line written. Not played. `logs/menus/menus_2026-11-18.png` has the pictures.

### The arcade's difficulty: each boss's life in points, for Normal and for Hard

- The player's report after playing: so many times the game's life is too much the longer that life is, and most of all in Hard, where some bosses felt extremely hard, while Allen's, twice 700, is right. So each boss now has its own life in points, one number for Normal and one for Hard (`life_normal` and `life_hard` in each boss's section of `arcade_difficulty.ini`), in place of `life`, a factor. Allen's stays as it is, and the final boss's minions'.
- The numbers as they come were a proposal, which the player approved on seeing them, before playing: 900 to 2000 points added to each in Normal, 3200 to the final one, and a little more than that in Hard, where a factor added most to the longest lives and to Hard.

  | Boss | The game's | Until now | Now |
  |---|---|---|---|
  | Mission 1, the tank | 3600, 5400 in Hard | 6120, 9180 | 5400, 7500 |
  | Mission 2, each tank | 2080, 2496 | 3536, 4243 | 3000, 3600 |
  | Mission 3, the train | 3600, 4320 | 6120, 7344 | 5400, 6500 |
  | Mission 4, the plane | 6000, 7200 | 10200, 12240 | 8000, 9500 |
  | The final one | 4800, 7200 | 12000, 18000 | 8000, 11000 |

- Where a boss changes at a part of its life, that part is still the same share of it: the last third for Mission 1's, the train's and the final one's, the last half for the plane's. A `life` line left in a boss's section is no longer read, and the log says so.
- Measured with no window, from a blank save to each of the five bosses, in Normal and in Hard: each one's life as it is made is the file's number, all ten, and the second half's flag goes on between 5 points over and 5 under that share (1800 and 2500 for Mission 1's, 1800 and 2167 for the train, 2667 and 3667 for the final one). Not measured: the plane's second half, which the game only looks at when it is hit, and the second tank's life, written as the first one dies; both go by the same sum as the ones measured. A start on the windowed path, with no window, reads the file's ten numbers, and with the file as it was before, with `life`, the same ten and that note. Not played.

## 2026-11-13

### The arcade's difficulty: the second tank fires in volleys of three

- From the player's two marks: the second tank of Mission 2's boss laid its row of fire with shells that went up to different heights, from two places, and came down out of order, so it read as shells thrown at random; and after the row's four shots, its next ones were the game's lone shells, straight up and down by the cannon, in the middle of the room.
- Now each shot of its cannon is a volley of three shells (`row_volley`) that leave from the same place, rise to the same height (`row_high`, 200 pixels over the floor, inside the picture) and come down on the same step on three stretches of the floor side by side. The volleys go along the floor from the side the tank comes from, and after four of them (`row_shots`) the next ones come back from the other side, in place of the lone shells. `row_free` is gone: a row is its volleys.
- The pause from one shot to the next is a quarter longer (`row_pause`, in percent): at rest, where the game waits 13 to 20 steps at random, and crossing the room, where it was a shot every 12 steps and is now one every 15. The rest between two attacks is as it was.
- Measured from the marks' states, with no window: before, the shells of one shot rose to y 189 to 291, the highest out of the picture, from places 16 pixels apart, and landed up to 22 frames apart, not in the row's order; now every volley is three shells from one place, all to y 213, landing on the same frame at three stretches in a row (32, 64, 96; 128, 160, 192; and so on), with the fifth and sixth volleys coming back from the far side. Shots at rest 20, 20, 20, 24 and 16 steps apart, where the game's waits of 6, 8, 8, 11 and 9 became 9, 12, 12, 16 and 13; crossing, 15 steps apart where they were 12. Seen in pictures. The windowed path's test from that state ends well. Not played.

## 2026-11-12

### Dying in the final battle no longer starts it again

- Fixed, the player's bug mark: a death on the platforms of the final battle sent the soldier into the room again from the top, with the boss's life back to full. Under the arcade's rules a soldier comes back on the last floor of the map it stood on, or on one the view has. In that room one comes in falling onto the platforms, which are not the map but things of their own to stand on, and the room's only floor is under them, out of view for most of the fight: with no floor to go by, the part started again, as it does where there is nowhere to stand.
- Now a soldier that last stood on one of those comes back on it, as far along it as it was, if the view still has it, and with no floor of the map in view, on the one nearest the middle of the view. For either soldier.
- Measured from the mark's states, in which the boss's life goes from 17880 back to 18000 and the soldier is at the room's top again: killed on a platform, the soldier comes back on it at the same place, 143,74, standing on it, with the part and the fight going on; killed on the room's floor, it comes back there as before. The windowed path's test from that state, with nobody at the controls: two deaths on the platform, back on it both times, and then the continue. Not played, and not tried with two players.

### The arcade's difficulty: Allen, in Mission 5

- From the player's four marks and what the player asked for, with `arcade_difficulty` on and its numbers in `[allen]` of `arcade_difficulty.ini`.
- Twice his life, in each of his two fights, with the gun and with the knife: 1400 where it was 700, and 2200 in Hard where it was 1100 (`life`).
- With the gun in his hands he also hits whoever comes close, as he only did with the knife, drawn with the player's sheet `art/sprites/allen ataque cuerpo a cuerpo.png`, 12 frames, one a step (`hit_with_gun`). The game's hit came on the second step of the knife's swing: with the sheet it comes with its swing, on the seventh, so there is a moment to get away. It needs `sprite_art` on, or he only fires, as before.
- When he loses the gun it stays on the floor in front of him, drawn with `art/sprites/arma tirada.png`: a heavy machine gun, 200 shots, for whoever walks over it, for 30 seconds, blinking at the end as any item (`gun`, `gun_seconds`).
- He laughs when he kills a soldier, as he does when he comes in, once he is on his feet (`laugh`). With the gun it is the laugh and the words of his entrance, and with the knife his shorter one, with the same laugh.
- Fixed, the player's bug mark: at that laugh, with the gun, he was seen up in the air and coming down to where he stood. The animation of his entrance starts with him coming in from above, eight frames drawn from 84 rows up down to his place, and the laugh after a kill played all of it. His body never moved: it was only the picture. A laugh after a kill now starts at the laugh itself. Measured from the mark's state: the laugh's sound on the first frame of the state, where it came 20 frames later, and him on the floor in every picture of it; his entrance and his laugh with the knife are as they were. Not played.
- With the knife he goes for a soldier that stays in one place for a second, firing or not (`still`, `chase`): he walks to it, without turning away from its fire or jumping about, leaps at it along a floor (`leap_from`, `leap_to`), leaps up to it, up to two floors at once (`leap_up`), and uses the knife in the air if he gets there. It lasts until he swings, or 8 seconds. In the game a soldier standing on a floor above him was never gone for: measured from the player's mark with the switch off, no swing in 300 frames.
- Found on the way: in the game, each swing of his knife takes 25 of his own life, with every feature off too, as its hit finds himself. With `arcade_difficulty` on it no longer does (`knife_costs_him = 1` puts it back), or he would lose it faster now that he swings more.
- For this, `sprite_art` can draw a picture a feature gives in place of what an actor draws (`msa::actor_art`), and its hooks are there with no sheets too.
- Measured from the marks' states, in Hard, with no window: 2200 of life as he is made again with the knife; with the gun and the player beside him, the knife's state with the sheet's frames, in the place of his own picture to the pixel (the same box, 78 by 45), the player dead by a knife's hit and his life the same; the gun on the floor 24 pixels ahead of him, and weapon 5 with 200 shots on walking over it; with the knife and the player still two floors up, after 60 frames he comes down, leaps from the ground to that floor, swings in the air and the player is dead, 110 frames after the mark, and then he laughs; still on the ground, a leap along the floor and a swing in the air; on the top floor, a leap up from the floor below. With the switch off: no hit with the gun, 1100 of life, no gun left, nothing gone for. The windowed path's test from two of the marks' states, with the player standing still, ends well, with the player killed by the knife in both. Seen in pictures. Not played.
- In the player's sheet he has no shirt, and in the game he has a white one, so the difference shows while he hits with the gun.

### The beep of the train's beam no longer stays on

- Fixed, the player's bug mark: at Mission 3's boss a beep went on and never ended, also after the boss was gone. It is the sound of its beam, which loops until the game ends it. With `more_sounds`, a sound that would cut another goes to a player of its own, and the game's order to end one goes to the player it belongs to: this only followed the last sound sent from each of the game's players, so when another sound came on that player before the beam was over, the beam's end found nothing to stop. It was not the kill: in the recording it was already stuck 17 seconds before the boss died. Now the game's order ends that very sound, wherever it went. The same went for the other five sounds that the game ends this way: the other bosses' and a vehicle's.
- And a boss killed with such a sound on never gets to end it: in the game the next sound on its player took its place. Now a boss's end ends the bosses' four, and a level's load all six.
- Measured from the mark's state, which has the beep already stuck: it ends at the end of the next beam, and in the three beams after that the sound comes with each and ends with it, where it was heard without a break for the 900 frames. With the mission won in the middle of a beam, it ends 2 frames later, as it does in the game with the feature off. The windowed path's test at that boss ends well. Not played.

### MISSION COMPLETE in the middle of the screen

- As the player asked: the big letters of MISSION COMPLETE, at every boss, are in the middle of the 320x224 screen. The game places them on its own picture, 240 by 160, and that picture is wherever the camera leaves it on the wider screen: to a side at the ends of a room, and near the bottom. So they were up to 22 pixels to a side, at Mission 3's boss, and 20 rows low. FINAL MISSION COMPLETE, of three lines, too. It needs `score` and `view`, as the letters' place in front of everything does.
- Measured, by the box of what the letters change in a picture, with the mission won by the game's own flag at each boss: their middle at 160.5, 112 at Mission 2's, 159, 112 at Mission 4's and 156, 110.5 at Mission 1's (from a blank save, past its card), of 160, 112, where Mission 4's was at 157, 132. Seen in pictures at Mission 3's, which was at 185, and the final one's. The letters of MISSION START, on the picture before a mission, are where they were. On the windowed path, with no window: the letters there in a picture, and the game going on to the tally and after it. Not played.

### The arcade's difficulty: the final boss, and more life for all the bosses

- The final boss, from the player's two marks and what the player asked for, with `arcade_difficulty` on and its numbers in `[boss5]` of `arcade_difficulty.ini`.
- Its minions: it let two out, one after the other. Now three, each with twice its life (`minions`, `minion_life`). Once it is hurt it lets them out for twice as long, while under two were alive: now up to four alive at once, two more (`minions_hurt_more`), all with twice the life. The game has tiles for two minions and two of their shots, by which of two each is, so with more of them each one, and each shot, gets tiles of its own.
- Its balls: the game lets them out one at a time. Near the end of that it now fires rounds: five balls in a row to one side, each further out than the last, so that they go down over that half of the room and back up, and then five to the other side, four rounds in all, two to each side, the first one to the side the soldier is on (`ball_rounds`, `ball_round`, `ball_gap`, `ball_rest`, `ball_reach`). Then its last balls, as before.
- Its rays that bounce go a quarter faster once it is hurt (`rays_hurt_faster`).
- Life: the bosses of Missions 2, 3 and 4 have 1.7 times the game's, as Mission 1's already had, and the final one 2.5 times (`life` in each boss's section). Where a boss changes at a part of its life, the train's second half, the plane's and the final one's being hurt, that part is multiplied too, so it comes at the same share of the fight.
- Measured from the marks' states, with the soldier safe, in Hard: three minions with a life of 240 where there were two with 120, and four alive at once when hurt; four rounds of five balls, 8 frames apart, with speeds sideways of 1.35 to 6.74 pixels a step, to the left, right, left and right, 120 frames from one round to the next, and the game's last balls after them; rays at 7.5 pixels a step where they were at 6. From a blank save, as each boss comes: Mission 2's 4243 (2496), Mission 3's 7344 (4320) in Hard and 6120 in Normal, with its second half under 2448 and 2040, Mission 4's 12240 (7200), and the final one's 18000 in Hard and 12000 in Normal, hurt under 6000 and 4000. The plane's second half is only looked at when it is hit, so that one comes from reading its code. Seen in pictures. The windowed path's test ends well. Not played.

### The arcade's difficulty: Mission 4's boss

- Mission 4's boss, the plane, from the player's four marks, with `arcade_difficulty` on and its numbers in `[boss4]` of `arcade_difficulty.ini`.
- Its two guns sweeping from side to side fired a volley at each aim, every 27 steps, which landed about 59 pixels from each other. Now each gun fires again between two volleys, at the aim in between, so the shots land half as far apart (`sweep_between`, up to 3 between each two).
- One gun at a time, aimed at the soldier: it fired twice each time, now four times (`aimed_shots`).
- The soldiers from its hatch: it let one out while under four were alive, eight times. Now two more of both: six alive at once, ten times (`soldiers_more`).
- Its pass from the sky, in its second half, crossing the room as it fires down: it flew at a height that showed all of it, and came lower over the soldier. Now it flies 72 rows higher, with only its lower half in view, and stays there (`pass_up`, only with the wider screen). It fires twice as often (`pass_faster`), and stops over the last fifth of the screen, at the side it flies to (`pass_free`), so the corner opposite to where it comes in is the place to be.
- Measured from the marks' states, with the soldier safe, in Hard: the sweep gave 43 bullets where it gave 23, those between at speeds between the two aims' (1.2 and 3.0 sideways, where the aims have 0, 2.4 and 3.6); the aimed gun 16 where it was 8; the hatch six soldiers at once and a seventh when one was gone, where it was four; the pass at heights of 214 to 230 where it was 107 to 152, a volley every 12 frames where it was every 26, and its last one within 7 pixels of the line in four passes, three to the right and one to the left. With the feature off, all four as the game has them. Seen in pictures. The windowed path's test ends well. Not played.

### The arcade's difficulty: Mission 3's boss

- Mission 3's boss, the train, from the player's three marks, with `arcade_difficulty` on and its numbers in `[boss3]` of `arcade_difficulty.ini`.
- Its two turrets, whose shots come up through the soldier's floor, are half as fast again: they fire every 12 steps where it was every 19, and each shot comes up in 5 steps where it took 7 (`shots_faster`, a percent).
- Its mines: a launcher fired three, one at a time, which landed close together near it. Now two at a time, six in all, and they land spread over all the floor that the screen shows, 52 pixels apart (`mines_each`, `mines_from`, `mines_to`). A mine that landed out of the GBA's picture blew up there, which is now out of the wider one.
- Its beam, as the player asked, goes nearly to the walls. The train went from x 120 to x 264, and its beam hits a soldier up to 31 pixels from its cannon, while the soldier can stand from 40 to 344 with the wider screen: for 49 pixels by each wall the soldier was out of its reach. The player first asked for none, and after seeing it for a small place to stay alive in the corners: now 10 pixels by each wall (`beam_margin`), so the train goes from 81 to 302, only with the wider screen. At those ends the last car of the train shows its end, which the GBA's picture never had in it.
- Measured from the marks' states, with the soldier safe: a turret fired every 24 frames where it was 38; six mines came down at x 70, 122, 174, 226, 278 and 330, where there were three within 56 of each other; with the soldier not safe and held in place, the beam fired with the cannon at 81 and at 302 and did not hit one at 42 or 48, or at 334, 336 or 342, and hit one at 50 and at 332, where with the feature off the cannon stopped at 120 and 264. Seen in pictures. The windowed path's test ends well. Not played.

### Dying at Mission 2's boss no longer starts the fight again

- Fixed, the player's bug mark: with arcade rules, a death at Mission 2's boss, by a life or a continue, started the part again, with the tanks as new, where the soldier should come back in place. Not the rewind: the soldier comes back only on a floor of the map with room for one above it, and in that room the map has a second floor 32 rows over the soldier's, the one the tanks stand on, which a soldier goes through. It was taken for a ceiling too low, so no place of that room would do, and with nowhere to stand the part starts again, as it does under water. Now what a soldier goes through is not counted (tiles whose high byte is 0x81, as the game has it).
- Measured from the mark's state, killing the soldier where it stood: back at 219,16 with the fight going on, where it was the part again from x 25. Other rooms with such tiles, if there are any, get the same. Not played.

### The floor burns for half as long with the second tank

- As the player asked after playing it: with the second tank's row of shells the screen filled with fire and there was no way not to die. Now a stretch of floor burns for 40 steps with the second tank, where the game has 80 (`fire_steps` in `[boss2]` of `arcade_difficulty.ini`). The game's fire burns the soldier until 32 steps are left and then only goes out, so at 40 it burns for 8 steps: the number is the player's to tune, from 33 to 80. The first tank's fire is as it was.
- Measured from the player's recording of the second tank: 82 frames from catching fire to out, in 25 stretches, where it is 160 with the feature off. Seen in pictures: a few fires at once, not a wall of them. The windowed path's test ends well. Not played.

### The arcade's difficulty: Mission 2's boss

- Mission 2's boss, the two tanks, from the player's two marks, with `arcade_difficulty` on and its numbers in `[boss2]` of `arcade_difficulty.ini`.
- The first tank's cannon fired 3 shells, one for each of its three aims: 140 to its left, under it and 140 to its right. Now each aim fires two, 6 in all, landing 150, 100 and 50 to each side, with none under the cannon, which is the place to stand. A soldier that throws grenades stands on the tank too, by the cannon, beside the one with the bazooka, and another comes 10 seconds after it dies.
- The second tank fires as it crosses the room: the game had 3 shells behind it and one as it stops. Now those four shots lay a row of fire along the floor, a shell for each of its stretches, one beside the other, from the side the tank comes from: 11 of the room's 14 stretches, and the last 3, a fifth of the room, where the tank stops, stay free. And every 10 seconds a soldier of those whose shot rolls along the floor comes in, from one side of the screen and then the other, up to two at once.
- A shell was a child of its tank and moved with it as it flew, so it landed further on when the tank was moving. With the feature on a shell flies on its own, and lands where it was aimed.
- Measured from the marks' states, with the soldier safe and still. First tank: shells landed at -149, -100, -50 and +49 from the cannon, to the pixel but one, and the last two as aimed in the world while the tank moved; the soldier with grenades was born on the tank at once, stood at its height and went with it. Second tank: 11 shells in a row, at x 32, 64 and so on to 352, each setting its own stretch on fire, with 384 to 448 free, and a soldier from the right at 10 seconds and one from the left at 20. With the feature off, the same state gives the game's 3 shells, at -140, 0 and +133. Seen in pictures. The windowed path's test ends well.
- Not played: how hard it is now is for the player to say. Not seen: the first tank's death with the soldier with grenades on it, which is to go with the tank, and the second tank going left, which lays the row from the right.

## 2026-11-11

### Soldier Select before the map, with arcade rules

- New, as the player asked: with arcade rules on, Soldier Select comes each time between Base Camp's "Proceed?" and the map of the missions, to choose Walter or Tyra for what follows. The game only had it for a new file. Not between one mission and the next, which go on with the same soldier, and not with arcade rules off. `Soldier Select` in the options, GAMEPLAY, or `[arcade] soldier_select`, turns it off alone.
- Measured with no window, on a copy of the player's save: Base Camp, Soldier Select, the map, the mission's picture and the level, in that order; with Tyra chosen the soldier's byte went from 0 to 1, and with Walter the level starts with Walter (seen in pictures); back from the map with B and in again, Soldier Select comes again. With arcade rules off, and with the setting at 0, Base Camp goes to the map as before. The windowed path's test ends well. Not played.
- It starts on Walter each time, whoever played last, as the game's does.

### The arcade's difficulty: Mission 1's boss

- New, `arcade_difficulty` (`settings.ini`, and `Arcade difficulty` in the options, GAMEPLAY): attacks changed as the player asks, each from a mark of the player's. Its numbers are in a file of their own, `arcade_difficulty.ini`, which the game reads again when it changes, so a number can be tried as the game runs. Off, every attack is the game's own.
- Mission 1's boss, the tank, from the player's three marks. Its gun fired 4 single bullets, a second and more apart. Now it fires two bursts of three, then two shells of its cannon at where the soldier is, then two bursts of three again; from afar, one burst. Its cannon fired 3 shells. Now 6, one right after the other, each landing at another distance, from far to near. And each time it jumps, in its second half, two soldiers of Mission 1 come in, one from each side of the screen, up to four at once: one that throws grenades from where it comes in, one that runs at the soldier with a knife, or one that walks in and fires, at random. Not with the jump it comes into the room with.
- Its life, as the player asked: 1.7 times the game's (`life` in the file), so 6120 where it was 3600, and 9180 in Hard where it was 5400. Its second half, the one with the jumps, started under a third of its life, and still does: under 2040, or 3060 in Hard.
- Measured from the marks' states, with the soldier safe and still. The gun: bullets 12 frames apart in a burst, bursts 48 apart, the two shells 40 apart, 12 bullets in all where there were 4, and the shells land on the soldier (seen in pictures). The cannon: 6 shells, 46 frames apart, where there were 3, 54 apart. The jump: two soldiers at each, at the two edges of the view, and no more once four are there. With the feature off, the same states give the game's own: single bullets and 3 shells. A change to the file as the game ran, from 2 shells to 4, was taken at the next attack. The life, from a new start to the fight, in Normal and in Hard: 6120 and 9180 as it comes in, its second half at 2035 and not at 2045, at 3055 and not at 3065, and no soldiers 300 frames after it jumps in. The windowed path's test ends well.
- Not played: how hard it is now is for the player to say, and every number is in the file. Not seen: the tank's death with soldiers still there, who stay.

### Difficulty in the options, and marks for attacks

- New, as the player asked: `Difficulty` in the options, GAMEPLAY, NORMAL or HARD, for the file in play. The game only asked for it when a file was made. Read from the ROM: it is one byte of the file, and from it the game makes one number at each mission's start, a rank of 3 or 8, which is all that enemies and bosses go by, for how often and how fast they attack. Nothing else reads it: no cards, prisoners or stages depend on it, so changing it in the middle of a game breaks nothing. The row writes that byte, and the rank at once, so it changes from that moment, and the game keeps it in the file the next time it saves. In File Select, with no file in play, it says BY FILE and does not change.
- Measured with no window, in Mission 1 from the pause: the byte went 0, 1, 0, 1 and the rank 3, 8, 3, 8 with the row, and in File Select the byte stayed. Not played, and how the game feels after a change was not measured.
- New: marks for attacks, for the arcade's difficulty that the player plans. F10 or L3 (`[debug] attack_key`, `attack_pad`) opens one and the next press closes it, as F9 and R3 do for bugs, with the same states and `mark.txt`, in `build/diagnostics/attacks`, and a sign that says ATTACK. Measured with no window, with a key and a virtual pad: F10 opened one and L3 closed it, 18 states, and R3 still marked a bug, in its own folder.

### The soldier does not come back inside after the Dungeon's end

- Fixed, the player's bug mark in the Dungeon's last room: after falling down its hole, which wins the mission, the soldier was standing inside the room again as the points were counted. The mark's states show why: the tally holds the mission's end for seconds, the soldier went on falling all that time, and at 2000 rows under the world, which is where those shafts have their pit since 2026-11-09, the fall was a pit, so the arcade's lives brought the soldier back on the last floor. On the GBA the mission ended before any of that.
- Now who falls down one of those shafts stays 600 rows under the world, out of the view (`game_fixes.cpp`, `hold_under`, each frame, for both players).
- Measured from the mark's state: the soldier stays at y -600, falling, through the whole tally, and Base Camp comes, where in the mark it stood at 158,112 four seconds after the fall. Seen in pictures. The windowed path's test ends well. Not played.

### The menus are made of the game's own art, for the new size

- As the player asked: File Select and Base Camp, with its cards, its prisoners and its questions, are no longer plain letters in a window. They are the game's own pieces, its title, its buttons, its rows, its panel, its bars and its cursors, at other places, for a picture 80 wider and 64 taller. The back is still the plain one, until the player's own.
- Base Camp: its title and five buttons at the left, 30 apart where they were 24, and its panel as large as the rest of the screen leaves, 203 by 190 where it was 134 by 154, with its picture inside twice as large. The cards and the prisoners are written larger in it, with the game's own arrow and box around the one chosen, as wide as the panel, and BACK and NEXT, or YES and NO, at its bottom corners. A card has its picture, its arrows and its ON and OFF in the middle.
- File Select: its rows reach both sides of the screen, with what each holds in the middle, and DELETE and COPY at the bottom. Difficulty has a box around NORMAL or HARD, as the game's. OPTION's row, which had the game's one option, says what the options have, as its A opens them.
- The map of the missions, as the player asked, has a frame around it, that of Base Camp's panel, on the same back as the title. So do a mission's picture as it starts and Mission Failed, whose two choices are in a box with that frame too.
- A menu on its way out stays as it is while the screen fades, where Base Camp showed another back for those frames.
- Seen in pictures with no window, on a copy of the player's save: every screen of File Select (a file, a new one, Difficulty, OPTION, delete and copy with their questions), of Base Camp (cards, a card, prisoners, save, saved, quit, Proceed), the map, a mission's start and Mission Failed, and frame by frame from Base Camp to the map and to a mission, and into Mission Failed. The windowed path's test ends well. Not played. Not seen: "You got a card" and the mission's end, which stay as they were, and the buttons' pictures in the hints, which need a window.

### The final boss is not cut at its top, and the train's beam reaches the top

- Fixed, the player's two bug marks at the final boss: in its two attacks with no platforms it came down so low that the top of its art showed cut by a straight line, 20 to 30 rows under the top of the view. It is a layer whose art ends there, as the GBA's picture never showed it. Read from the ROM: it comes down to y 56 and wanders 8 around it. Now, as the player proposed, it comes down to y 88, where the cut is over the view. Measured from the mark's states: it stays at y 82 to 93 where it was at 49 to 62, and goes back up to 152 as before. Seen in pictures: no cut.
- And, also as the player proposed, to make up for it being further away: the rays that bounce, in the first of those attacks, are half as many again. Measured: 3 every 32 steps, where they were 2.
- Fixed, the player's bug mark at Mission 3's boss, the train: its beam ended in a straight cut 32 rows under the top of the view. Read from the ROM: it is two pieces one over the other, each a sprite drawn twice as tall, which is the most the GBA can, up to the top of its picture. Now a third piece goes over them, and what the beam hits is 40 rows taller, with it. Seen in pictures from the mark's state: it reaches the top of the view. The taller hit was read back from memory, not tried with a soldier in it.
- All in `game_fixes`, which the options turn off: the boss comes down to y 50 again with it off (measured). The windowed path's test ends well. Not played.

### The gunner's bullets reach the edge, and the final boss's balls reach the floor

- Fixed, the player's bug marks in Mission 5 part 15: the bullets of the gunner there went away in plain view, 252 pixels from the camera, so nothing reached who stood at the right edge of the view, up to 280 and more. They have a test of their own for that, by the GBA's screen (`0x080553F8`: over 255 from the camera). Now they go away 16 pixels past the view's edge (`view.cpp`, `gunner_bullet_test`). Measured from the mark's state: gone at x 268 in the world before and at 333 now, with the view ending at 320, and the same as before with `view` off.
- The final boss, as the player asked, after marking it: from the floor of its room its eye could be hit with nothing to fear, as the balls it lets out in a curve only came down to about the middle of the room. On the GBA nobody stayed on the floor, as the boss was off the picture from there and could not be hit. Read from the ROM: a ball every 20 steps, 16 of them, each one down at up to 45 degrees to either side, at 6 pixels a step, or 8 in Hard, slowed until it turns back up. Now each ball comes down as far as the floor, they spread sideways as in Hard, and there are twice as many in the same time (`game_fixes.cpp`, `game_fixes`, which the options turn off).
- Measured from the mark's state, over a whole attack, with the player standing still and safe: 32 balls in 682 frames against 16 or 17 in 672, the lowest at y 39 against y 93, with the floor at y 24, and the player on the floor is hit (seen in pictures of it). The windowed path's test ends well. Not played: how hard it is now is for the player to say, and the numbers are at the top of that file (`kBallLowest`, and the two hooks that double them).

### The beta's colors for Mission 5 and the Dungeon

- The levels of Mission 5 and the Dungeon, 76 of them, have the colors of the game's beta, taken from the player's two rips of it (`art/dungeon.png` and `art/mision 5.png`, sheets with the rooms on a flat background). `tools/palettes_from_rips.py` does it by itself and wrote 88 lines in `palettes.txt`, marked `# from a rip`, ahead of the player's own, which win. The rest of that file is as it was (compared).
- How (`CLAUDE.md`, "Levels"): nothing says which room of a sheet is which level, so each layer is looked for by its drawing alone, where a pixel differs from its neighbor, which does not depend on colors. The place is the one where most tiles of 8 by 8 have one color for each of the game's entries and one entry for each color, and only those tiles vote, so what the beta has drawn another way gives nothing. Levels share palettes, so their votes go together. What that leaves is looked for again cell by cell, of 16 by 16, anywhere in the sheets.
- Measured: 62 of the 82 layers found. Of the 870 palette entries those levels draw with, 757 have their color from the rips, 92.8% of the levels' pixels; where both ways give a color to the same entry, 558 of them, they give the same one, with none different. 49 more, 5.1%, are not in the rips and take what the same color of the game got in another palette of those levels, as the wall behind an object has the object's palette. 11, 0.2%, have few votes. 36, 0.9%, are moved as the nearest color that was measured. 17, 1.0%, stay as the game has them, with nothing near to go by.
- What the beta has drawn another way, so its colors could not be read: the back wall of the green caves of the Dungeon (the floor, the lights and the girders are the same, and the wall shares their colors), the tower of the parachute's part, the bridge (Mission 5 part 16), whose colors stay the game's, and the world map of the room with the screens, which is a grid in the beta: its continents stay green.
- Three wrong results met on the way, and what keeps them out: a level that agreed by its edges with a place of the other sheet, with none of its colors (so the colors choose the place, of 32 candidates); the caves' wall taking a light color from 3 pixels of each room that fit by chance (so an entry's votes must be 5% of its pixels in the layers found); and the continents taking the dark of the beta's grid, as a flat tile fits any flat place (so a tile of one entry only votes next to one of more that fits).
- Checked in pictures of each layer, before, after and the rip's place, in `art/rips_check`, and in the game with no window: 3 parts of the Dungeon and 3 of Mission 5, against the same with `palettes` off. Not played. Lines that say `not in it` or `by few` are the ones to look at: taking a line out gives that palette's entries back to the game.

## 2026-11-09

### The holes of the Dungeon fall out of the view

- Fixed, the player's two bug marks in the Dungeon: going down a hole, the player landed on nothing at the bottom of the view, walked a moment and stood still while the next part loaded, and at the end of the Dungeon (part 29) posed for the mission's end on nothing. Those places were under the GBA's picture, which the taller view now shows. Read from the ROM: six parts (3, 5, 7, 16, 32 and 41) have a way out at the bottom of a shaft, in the world's last row, where the shaft has a floor of its own, and part 29 ends the mission by its level's own step (`0x08001C68`) when the player is under the GBA's picture. Now, as the player asked, the way out is lower: in those shafts the floor of the last row is gone, the way out goes 80 rows under the world with a box that reaches far under it, there is no pit there, and part 29 ends the mission once the player is that low. The player falls out of the bottom of the view and the next part comes, as on the GBA (`src/mods/game_fixes.cpp`, `game_fixes`).
- Measured from the marks' states. Part 32, walking into the hole as the player did: the head is at the bottom edge at y -30, nothing shows from y -52, and the part changes at y -383, after the way out walks the player back over it while it falls. Parts 3, 5, 7, 16, 32 and 41, dropped into each shaft by the test: each goes to its next part, as with the fix off, 16 frames later, at y -98 or lower. Part 29: the mission ends at y -90 and its end goes on to Base Camp, as with the fix off (sooner, as the player no longer stands posing).
- A soldier falling in a shaft drifts sideways under the world, where nothing stops it: holding left it went 30 pixels past the floor's end, into a pit, and died. So no pit, and the way out's box, reach 100 pixels further to each side. Two players were not tried here.
- Played by the player afterwards, who said it works.

## 2026-11-08

### No stop at the foot of the stairs of Mission 5 part 10

- Fixed, the player's first bug mark: at the way out down the stairs at the end of Mission 5 part 10, the player stood still about 1.5 seconds before the next part. It comes with the game, frame by frame the same with all the features off (measured): the walk to the way out goes back and forth past x 284, 3 pixels a step, because on the stairs the game cannot tell it went past, and the box the feet must reach to leave starts 4 rows above the foot of the stairs, so it only left by its timer, 60 steps after the touch. Now that box starts 8 rows lower, in that part alone (`src/mods/game_fixes.cpp`, `game_fixes` in `settings.ini` and in the options' GAMEPLAY tab, where it changes at once).
- Measured from the mark's states, holding right as the player did: the next part comes at step 7214, as the player reaches the foot of the stairs, against 7260 before, and it is the same part, Mission 5 part 21, with the player standing at its way in. With one player only: a second one leaves by its own way, as before.

### Rewind, and marking bugs

- Rewind works now: 1 on the keyboard or the left trigger goes a second back, and held it goes on back, up to 60 seconds (`[debug] rewind_seconds` in `settings.ini`, up to 255). The framework had it, but kept no history, so it only said "rewind history is not ready yet". It keeps a state every 20 frames, about 100 MB for 60 seconds at 550 KB a state (worked out, not measured), and that costs about 1 ms each time: 4,000 frames as fast as they go took 16.1 s against 15.9 s with it off (measured twice).
- Held, each step came 280 ms after the last, as after a rewind or a load the game waited the most it can, 16 frames: the count of frames since the last one shown went negative (`patches/0014-rewind-and-state-dumps.patch`, measured with `GBARECOMP_FRAME_PHASE`, 264 ms in the pacer). Now it is a step every 150 ms after the first 400, with the game running between them: about 6 seconds back for each second held, 12.7 seconds in 2.2 (measured). Letting go stops it (measured). Loading a state with F-keys had the same wait. The arcade's sounds now stop on a rewind too, as on a load.
- Marking bugs, `src/mods/bug_marks.cpp`, `bug_marks` in `settings.ini`: F9, or R3 on any pad (`[debug] bug_key` and `bug_pad`), where a bug starts, and again where it ends. Each mark is a folder in `build/diagnostics/bugs`, with `mark.txt` (the time, frame, step, mission, part, camera, where each soldier is and its state, and the recording's segment at each press) and saved states: one a second from 10 seconds before the start up to the end, from the rewind's history, and one at each press. A sign at the bottom says `BUG n` with a red dot while it is open, and `BUG n SAVED` for 3 seconds. Measured with no window on the windowed path, with a key and a virtual pad: two marks, 23 and 11 states, the states load at the frame and place `mark.txt` says, and a mark after a rewind takes the states of the rewound game. A mark longer than 60 seconds keeps the states before the start and at the end, and between those only the last 60 seconds.

## 2026-11-06

### The laser's sound that never ended

- Fixed, the player's report: after firing the laser (L) in Mission 2, its sound went on for good, also after leaving the part. Its sound, song 85, loops while it fires, and the game ends it by fading out the player that song belongs to, player 5 (`0x08002F88`, `0x08072140`). When player 5 was busy, `more_sounds` had sent the laser to an extra player, so the fade went to player 5 and the extra went on. Now `more_sounds` keeps, for each of the game's players, where its last song went, and what the game fades out on that player stops there too.
- Measured from the player's recording (its last segment, the laser stuck on extra player 0 with player 5 on song 71): with the laser's flags set as when its fire ends, the game faded player 5, and the extra one stopped within 5 frames.

### Self-destruct and Start in the controls

- The options' CONTROLS have two more rows, for each player: Self-destruct, the GBA's L, which gets out of a vehicle and sends it on to blow up, and Start, to pause, join and continue. So a second player on the keyboard can choose the key it joins with, as the player asked. On a pad, Start can also go on its START or BACK (`host_player_pad_down_for_start`, `patches/0013-start-on-a-pad.patch`). They save to `keybinds.ini` as the others, `l` and `start`, and the defaults put Start back on Return, Right Ctrl and the pad's START.
- Measured on the windowed path with no window, with two virtual pads: for player 2, Self-destruct went from `;` to Keypad 4 and Start from Right Ctrl to Keypad 0, saved in `[player2]`, Start on pad 2's BACK, saved in `[gamepad2]`, and with the pause closed, Keypad 0 made the second player join.

### Mission 2's boss, and enemies that only looked at the first player

- Fixed, the player's report: as Mission 2's boss (the TWINS tank) was beaten, in both its phases, a column of the same piece showed over its turret, up to the top of the view. The boss is drawn in background layers, which the game moves on its own, and as it falls it moves them down. Over the world the view repeats a layer's top row of cells, so that tree trunks go on, and that row was the turret's. That repeat is no longer done for layers the game moves on its own. Measured from the player's recording, with the boss's life lowered and the tank firing: the column was there before and is not now, in both phases.
- Fixed, from the player's feeling that enemies did not pay much attention to the second player: 109 places in enemies' code choose whom to look at through the game's own helpers for more than one player, and those only ever answered for the first one. The mask of players there (`0x08006F94`) had only its bit, and asking for player 1 (`0x08004454`) gave the first one too. They answer for both now. And the game's choice of the nearer one (`0x08007120`) left without writing whom it chose when the first one was the nearer, which with one player never happened: it always writes now. Measured in the player's recording of Mission 2's boss, over 10 seconds: before, 104 and 138 choices, all the first one; now 131 and 69, and 277 and 23, the first and the second one. Soldiers already looked at the nearer one, by another way.

### Two players: who lets its countdown run out leaves the game

- With two players, whoever runs out of lives and lets its countdown end without Start, or has no continue left, is out of the game, as the player asked: its score goes to 0, its corner says PRESS START, and the game goes on as one player's. Only its Start brings it in again, anew, from 0, as the first time, and that takes no continue. Before, the second one came back by itself at the next mission with its score, and the first one at every new mission. At a new mission, one still counting down without having pressed Start is out of the game too. The first one alone still gets the whole screen's continue and the game's Mission Failed.
- Measured with no window, in test room 3 with one life each: the second one died, CONTINUE? counted down, then PRESS START with its score from 22,222 to 0, and its Start brought it in with 0. The same for the first one with the second one playing: 11,111 to 0, PRESS START blinking, and its Start brought it back with its continues untouched. The rule at a new mission is only from reading the code. Limiting continues, or making them endless, in the options and the arcade rules, is for later, as the player said: as it is, one out of continues can come in anew for free.

### The items from the player's pictures

- The items are drawn from the player's pictures in `art/items/renovados`, in place of the game's: the weapons' letters H, R, S, F, L, I, C, G and D as single pictures, and the grenades' box, the ammo, the gas, FIRE and A.P. as strips of frames. Those stay on their first frame and once a second play the rest, 2 steps a frame, and the box, the ammo and the gas show their last frame as they are taken, as the player asked. The game's item goes on as always: only its picture changes. Each goes with the bottom and the middle of what the game's frame shows, and blinks when the game makes it blink, as it is only drawn on the steps the game draws its frame.
- Measured in test room 1, with those kinds of items added for the test and taken out after: all drawn, the shine once a second, and the ammo's pale frame on taking it, for its 3 steps. Kind 18 of the table showed the ammo in one run and BOMB in another, so which picture an item kind draws seems to depend on the player (not looked into): the pictures go by the frame, whatever kind draws it.

### Straight to the next mission, PLEASE WAIT, and the vehicle's icon in its place

- With arcade rules (`arcade_life`), after Missions 1 to 4 the game goes straight to the next one's briefing (its art and MISSION n START), and not to Base Camp, as the player asked. What the game does before stays: the next stage unlocked, and its box of the card earned, which waits for a button. Mission 5 goes to the ending as before, and the Dungeon to Base Camp. Measured in the test room, with two players: after the tally and the card's box, Mission 2's briefing came and Mission 2 started.
- A Start to come in while the game waits, from when a boss dies until the next part plays, says PLEASE WAIT where PRESS START was, and that one comes in with the next part's way in, or when the game plays again, in place of dropping in at once, which could make bugs over the mission's end. The game takes the controls as a boss dies (bit 0x10 of `0x0300228D`), and the level manager stops playing for MISSION COMPLETE. A continue is taken on that Start. Measured for the second one: Start during MISSION COMPLETE, PLEASE WAIT, and it came in by Mission 2's way in beside the first one. For the first one out of lives, the same, only from reading the code.
- The vehicle's bonus is for each one alive and riding when the boss dies, whoever killed it, as the player asked: both can have it. Measured for one, in the player's state of Mission 1's boss; for two, only from reading the code.
- The vehicle's icon goes under the total, at the left, over the line, as in the player's video of the arcade (`sonidos/02.mp4`, 7 to 13 seconds): it comes in as a flat light silhouette for an instant, then in its colors, and narrows to its middle for the last half second before its bonus is added. The count and the total go up a few pixels to make room, as the player's icons are taller than the arcade's. Measured in pictures of that state.

### The tally as the player asked, and MISSION COMPLETE in front

- The vehicle's bonus goes to whoever fired the shot that killed the boss from a vehicle, as the player asked: the player saw no "your great" after killing Mission 1's boss from the tank, because the game takes everyone out of what they ride as the boss dies, seconds before MISSION COMPLETE, where the first version looked. Measured from the player's own state of that fight (segment 22): the vulcan's bullet kills the boss through `0x0805DB08` while still riding, 2 frames later the boss calls `0x08009884`, which takes the controls and walks the soldier out (`0x080097E4`, `0x08012780`), and `0x08009404` comes 4 seconds later on foot. Now each killing hit is kept with who made it, from which vehicle and its life bar, and what it was when the boss ends is what the tally uses. Run from that state with the boss's life lowered: the tank's bullet killed it, and the tally gave 400,000 with the jingle, the tank's icon and "your great".
- The bonus is 10,000 for each part of the vehicle's life bar, 400,000 when full, from the player's picture of the arcade with two players (one of them got 320,000). Inferred from that picture: no measure of the arcade's rule.
- During the jingle the vehicle's icon shows in the window, from the player's `iconos vehiculos.png`: normal tank, red (card 4), black (card 5), walker or plane, by the vehicle's code and the cards on. It goes where the prisoner's picture is, as it is larger than the arcade's, which shows a small one under the total.
- The prisoner of the window is the one just counted, the old blond one (`prisionero viejo.png`) for the game's 100 with names and the rookie (`prisionero recluta.png`) for the rest, playing their thanks fast on each count, a picture a step, and staying on the last one, saluting.
- The windows have no back: the dimmed game shows through, as the arcade's. With two, they go side by side as the player's picture of the arcade has them, 130 wide at 28 and 163 of the 320; alone, centered as before.
- MISSION COMPLETE goes in front of everything. Its letters are actors that the game draws with priority 1 and depths from 0, so enemies, vehicles and the soldier went over them (seen in the test room, and fixed there in pictures). Now they are drawn with priority 0 and depths from 0xFF00, in their order.

### The arcade's sounds: the continue and the tally

- The continue counts down with the arcade's sound on each number, and its numbers last 1.7 seconds, as the arcade's, not 1: measured in the player's video, the numbers change every 1.70 seconds, each one narrowing for about 0.45 of them and the next widening for as many, and the sound starts as each comes. The countdown in the corner, with two players, goes at the same pace, and so does the time the gun lies there. Taking a continue stops the sound.
- The tally at a mission's end goes as the arcade's in that video: a prisoner every 0.52 seconds, each with its sound, the saluting prisoner of the player's sheet in the window's corner, the `x10000` gone half a second after the last one, and the total with its bonuses and GREAT! under it, blinking.
- New: a bonus of 400,000 for who is riding a vehicle when the mission is won, as when the boss dies under the tank's fire, as the player asked. Its jingle half a second after the count, then 2.4 seconds later its bonus with GREAT! and the voice, then 3.1 seconds later the prisoners' bonus of 100,000, as before, with its sound. Those times and the 400,000 are those of the video, where 12 prisoners and the vehicle make 620,000.
- The sounds are the player's, in `sonidos/`, which git leaves out as they come from the arcade: `tools/sounds.py`, in `build.py` and `play_320x224.cmd`, turns them into `build/sounds.bin`, and `game_sounds.cpp` mixes them into the game's own sound by the framework's mixer for mods. `game_sounds` in `[features]`, and `[sound] arcade_volume` for how loud, both new lines of `settings.ini`. Fast forward leaves them out, as it does the game's sound.
- Measured, not played. The video: where each sound starts, by matching the files against its sound, and the number's change frame by frame. The game, with no window: in test room 1, riding the tank, 12 prisoners and the mission won, the sounds came every 32 frames, then at 30, 144 and 186 frames after, and the score went 120,000, 520,000, 620,000, with GREAT! blinking; on foot with 3, only their sounds and no bonus. On the windowed path with the sound written to a file: each of the five sounds, played alone, is in it as it is in its file (correlation 0.995 to 1.000, the same loudness), and a death with one life gave the ten numbers 102 frames apart, each with its sound, and then Mission Failed. With two players the vehicle's bonus goes to each by its own vehicle, only from reading the code.

### The items' pictures, to paint over

- Nothing changes in the game. `tools/items_export.py` draws from the ROM every frame of the items, cards and food, 134 of them, to `art/items` (one picture each at its size, `sheet.png` with all of them at twice the size, and `items.txt` with each frame's address, palette, size and offset from the point the game draws it at), so the player can paint replacements. Measured: the frames are those of three tables of pointers that items were logged drawing from, and the pictures came out whole, with the palettes those items were seen with (054 the boxes and letters, 056 the cards, 050 the food). The first 9 of the cards' table look like pictures of the cards' screen, and may have other colors in the game.

## 2026-11-05

### Coming back only on a floor

- Fixed, the player's report: the first player came back and fell for good, near the end of a game in the caves of Mission 3 part 1. The place to come back to was where it last stood, or the other one's, or the nearest floor, but nothing made sure there was floor there: the other one could be in the air, and a remembered place could be on the edge of one. Now, whatever the place, the soldier comes back on a floor of the map under it, or under the nearest columns, 4 pixels apart up to 112 to either side: a row with nothing over a row with something, room for a soldier, over the pits' height and in view (`on_a_floor` in `arcade.cpp`). Where the other one is in the air, the same under it, and with no floor in view there, from the sky with a parachute over it. With no floor at all in view, the part starts again, as before. The second one comes back by the same function.
- Measured from the player's recording, the first one killed once in each of 24 segments, each in a run of its own: all came back on a floor and stood there 300 frames later. In 3 the place chosen had no floor and now goes to the nearest one: 1068,112 to 1004,80, 538,392 to 538,328, and 815,192 to 791,192, this last one the end of that game, where they fell.

### The arcade's HUD

- New, the player's request, after their picture of the arcade: in levels the HUD is the arcade's, in place of the game's panel with the soldier's picture and its frame. For each player, from the left for the first one and from the right for the second one: the score, in the arcade's digits white to blue, over the bar of the vehicle's life, `1UP=n` under it, and a box with ARMS and the bombs' word, BOMB, CANNON or MISSILE, over the ammo, or the infinity, and the bombs. The score's digits, the box and its words are the arcade's, from the player's `hud.gif`, a rip of its letters, cut by `tools/sprite_art.py`. The bar, the lives, the ammo, the infinity and the bombs are the game's own, the cells of its panel as it draws them, at the arcade's places: the player tried the arcade's for those too, and chose these, as they keep the HUD in balance, and the arcade's bar was black when empty. Places are measured from the player's picture, 304 wide, centered in the 320 of the canvas, and `[hud] left` and `down` move them. The values are the game's own, as its HUD had them. With the second one in, its HUD is this one too. The arcade's timer is left out: the game has none.
- With the first one out, its sign takes the place of its HUD as before.
- Measured in pictures from two recordings with two players: on foot in Mission 1 (800 and 1400 points, 88 and 13 ammo, 18 and 0 bombs, 1UP=2 and 2UP=2), and in test room 1 with the first one in the tank (CANNON, infinity, 10) and the second one in the plane (MISSILE, infinity, 10), with the bars full, and again with the game's cells: the bar's frame on foot, orange riding. Not played.

### Prisoners count when they say thank you

- Fixed, the player's report: prisoners counted when shot free, and some were not counted, as one that gives a weapon and not a card. Every prisoner does the same once free: it walks to a soldier, salutes and says "thank you", and gives that soldier its item. Read from the ROM: `0x0805054C` asks `0x08050C9C` whether it touches a soldier, keeps which one at `data+0x2D`, and goes to the state `0x0804FBF5`, the salute, before the item (`0x0804FE18`). Now each prisoner counts once on entering that state, for the soldier it thanks, whatever it gives. Being shot counts for nothing.
- Measured from a recording of the player's in Mission 1, a prisoner already free near the soldier: after its salute the count is 1, with a rookie's name, and its figure is at the bottom. Not seen with two players: the soldier comes from the game's own check, which with two answers for either (`two_players.cpp`).

### Controls for each player

- New, the player's request: the options' CONTROLS has a row `Player`, PLAYER 1 or PLAYER 2, and the rows of jump, fire and grenade are that player's, on its keys and on its pad. So the second player's controls change in the menu too, and its pad has a map of its own, `[gamepad2]` in `keybinds.ini`, which starts as the first one's. The menus' OK and BACK stay the first player's, and say so on the second one's page. Default controls puts back those of the player shown.
- New, the player's choice: `Plays with`, for each player, AUTO, KEYBOARD, PAD 1 or PAD 2, by the order the pads were connected in, in `[devices]` of `keybinds.ini`. AUTO is as it was: alone, any pad; with two, the second pad is player 2's, or the only one, and player 1 has the keyboard. KEYBOARD is no pad. Each player's keys always work. In the menus the first player has any pad, whatever it chose, so a menu can always be left. The help of that row says who plays with what just now, with the names of the pads, and how many are connected.
- The list of a tab scrolls when it has more rows than fit, with marks at its side.
- In the engine, `patches/0012-controls-for-each-player.patch`.
- Measured on the windowed path with no window, with two virtual pads, an Xbox and a DualShock 4, in Mission 1 with two players: as it comes, pad 1's A is player 1's and pad 2's player 2's; with player 1 on PAD 2 and player 2 on PAD 1 they cross; the second one's jump moved to Y works on its pad and leaves the first one's map alone; with player 1 on KEYBOARD its pad does nothing; back on AUTO, as at first. And in pictures, the options with both pages, the second one's keys and PlayStation icons, `Plays with` saying `P1: KEYS AND PAD 1 TEST XBOX. P2: KEYS AND PAD 2 TEST DUALSHOCK 4. 2 pads connected.`, and with KEYBOARD, `P2: KEYS ONLY`. Not tried with real pads.

### Two players: iron lizards that went away

- Fixed, the player's report: with both players firing the iron lizard, the third one on the ground went away. Each soldier may have 2 at once, which is the game's rule (`+2` of its line in the table of weapons, `0x0807ED5C`) and stays. But the lizards on the ground have 3 places, taken in turn (`0x030025D0`), with who has each at `0x030025D8`, and a lizard whose place another one took ends at once (`0x080194E9`, `0x080197E4` and others). Made for one soldier, 3 were never needed. Now the second one has 3 places of its own, and their tiles apart, as each place has its own tiles at 0xC0 and on. So each player has their 2, 4 in all. With the view off they share them as before, as the GBA's video memory has no room for more.
- Measured from their recording in test room 1, two lizards by each one, the second one's just after the first one's: without this, the first one's first lizard ended on the step the second one's second was born, by the check of its place; with it, none ends that way, and they end as they hit something.
- To make room, the vehicles' own tiles went from 24 actors at once to 22. 11 were the most used in room 1 with all the vehicles and two players.

### The test menu: two weapons' names

- Fixed, the player's report: in the test menu's list of weapons, the enemy chaser and the super grenade had each other's names (weapons 12 and 15). Read from the code: only the names changed.

### Two players: the second one's rockets ran out of shots

- Fixed, the player's report from their recording of Mission 1: the second one stopped firing, and only had the knife. It had the rocket launcher with 13 rockets. A soldier's data counts its shots in the air (`+0x5B`) against its weapon's most (`+0x5C`, 2 for rockets), and does not fire at the most (`0x0801341E`). A shot that ends takes one off "the player's" (`0x08013140`, from 22 places), and the second one's shots, with the code of the player's own, ran as the first one's. So the second one's count only went up, and after its second rocket it fired no more. Now what the second one fired runs as its own, and so does the plane's missile (`0x080206D5`).
- Measured from their recording: with the count put back to 0, the second one fires its 13 rockets two at a time, the count back to 0 after each, and then the pistol. In test room 1, at the player's request, the second one with each weapon it could take (shotgun, flame shot, laser, enemy chaser, super grenade, iron lizard, drop shot), 5 rounds each: all go on firing until their ammo runs out, and the first one alone shows the same counts in the air with the same weapons, as some shots last over a second. And from a recorded state with the second one in the plane, its missile went off in each of 6 rounds of a second apart.

### Score and prisoners, as the arcade has them

- New, the player's request: `score`, on as it comes, in `src/mods/score.cpp`. The game's own goes on as it was: which prisoners it keeps as saved, for Base Camp and its cards, is not touched, also when one dies.
  - Points for each player, under their HUD's panel, right of the soldier's picture: 100 for each hit on something that is not a player or what one rides, 500 for a knife. What fired it is counted for whoever it is, so a vehicle's shots are its rider's. A continue adds 1, up to 9. A game over (Mission Failed) starts them again.
  - Each prisoner freed is a figure in a row at the bottom of the view, from the left for the first one and from the right for the second one, up to 14, with `prisionero icono.png` at half its size, 8 by 8, as the arcade's are. Dying loses them, as in the arcade.
  - At the mission's end, when MISSION COMPLETE has been up for its 160 steps, the picture dims and a window for each player shows RECAPTURED PRISONER, how many by 10,000, the points, and the names one by one as they count, the last 7 in view. Holding fire makes it go faster. Then a bonus of 100,000 for 10 or more by one alone, or with two for whoever freed more, and the game goes on to its fade out. The points go to the score as they count.
  - Names: one of the game's 100 if the prisoner has its number, from the ROM's English table, written as the arcade does (`PSG. Ulfius`), and for the tied soldiers who give weapons, who have none, one of 24 American rookies (`PVT. Smith`, `PVT. Johnson`...), in turn.
- Choices of mine, for the player to say: every prisoner is worth 10,000, as the arcade's picture shows (8 by 10,000 is 80,000), and not 1,000 for the first one as the text says. No slug bonus yet. The score's place and the row's are mine, as the HUD here is not the arcade's.
- Measured with no window, in pictures. One player, from a recorded state of Mission 1: a tied soldier shot is counted and named, 600 points from shooting soldiers, the figure at the bottom, and with MISSION COMPLETE forced the window counts 01 by 10,000, `PVT. Smith`, the score goes to 10,600, and the game fades out after it. Two players in test room 3: 3,600 points for the second one by its own shots, under its HUD, and two windows at the end.
- Not seen in play: one of the game's 100 freed. In 1,099 recorded states no tied soldier had a number, as the player's save has many of them saved already (the game clears the number of one saved before, but only after it is freed, so it is read in time). A crate with a number in its record (`0x0805AB25`) gave a weapon, not a prisoner, so where the numbered ones are is still to be seen. The game's own mark of a prisoner as saved (`0x08007BFC`) is also counted, for whoever takes its item, and the same number never twice in a mission.
