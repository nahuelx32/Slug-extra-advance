# Changelog

Every change to the port, newest first: what changes for whoever plays, why, and how it was checked.
"Measured" means with no window, through `tools/` or a recorded state. "Played" means by a person in a
real window. How things work is in `CLAUDE.md`. The git history starts with the state described by the
2026-11-02 entries below, so what came before its first commit is only told here.

## Known problems

- Recordings: with the camera on, replaying from a middle segment fails at its first checkpoint, as this file and `CLAUDE.md` already say of some, and with the interface on also the last one, which matched without it (Mission 1, 3 segments, not looked into). Without `view`, `sprite_art` and `interface` all match.
- The tank in Mission 1 pops in at the right edge of the view. Its script places it just past the GBA's
  screen, on a ledge that ends 24 pixels further on. Moved along the ledge, it did not come in by itself.
- Some enemies placed by a script just past the GBA's screen still pop in at the sides of the view: where the ground
  does not go on out there, and types not measured yet. The list is in `CLAUDE.md`.
- Map cells changed by something other than the game's animated areas, such as destroyed walls, have not
  been checked in the margins.
- Each enemy's own rules still use the original screen, so one in the margin may wait before acting. In Mission 3, a warrior
  that retreats can wait half out of the view at its left edge until the player gets closer.
- Two players: around whoever the camera leaves out there are no enemies or objects, as the game only keeps them near the camera, and the shots it fires go away at once (measured in the climb of Mission 1). So it is safe there, and it cannot do much either. Enemies that were close to it when it was left out keep going, and do not look at it.
- Two players: where the way goes down, who drops ahead is the one left out, and if the other one does not follow within the 8 seconds, it is brought back up. Set by the player's choice below, and not met in play so far as they have said. `come_down` at 0 leaves it to its Start.
- Two players: on coming back from the side room of Mission 4 part 1, the second one lands on a ledge that the first one falls past, 224 rows above it, so the first one is left out until it comes up with its Start or the 8 seconds. In a part that starts with a scene (Mission 3 part 5) the second one walks on the same spot as the first one until the scene ends. Those two are measured, and left as they are. Who comes back during the air battle, after running out of lives, has no plane, and would wait at the bottom of the view until the battle ends: that one only from reading the code.
- An enemy that takes a hit flashes in one flat reddish brown, all of it, as the tank of Mission 2 part 0 and the enemy planes do. It comes with the game, with one player and all the features that touch pictures off (palette `039`, all its colors the same). It may be colored through `palettes.txt`, not tried. The dark circle and the white one at a missile's impact are something else: the first two frames of the normal explosion in the player's sheet of the Neo Geo, and they are not there with `sprite_art` off.
- Limits of the GBA that are left, read from the ROM and not reached in play so far: 64 targets at once in the hit grid, so past that one cannot be hit until another goes (`0x0805E6B2`), and 32 rotating sprites at once. Those added past the GBA's have their own ends: 256 actors, 160 blocks of tiles, 22 actors with vehicles' tiles, 1024 sprites in a step and 64 palettes.
- Played so far: all the missions and the Dungeon, through the test menu, with Walter and Tyra, up to "Sprites at the bottom of the view", the input lag, the grenades' explosions, the fire bomb and the recolored helicopter, tanks, swimmer and mine, which they approved, and the camera for two with its bubble, which they said works very well. The player has not said about the rest of what came after that.

## 2026-11-05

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
