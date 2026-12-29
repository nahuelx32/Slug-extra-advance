# Replacing sprites, batch by batch

How an enemy of the GBA gets the art the player brings, what was decided along the way, what is done and what is left. The details of each one, with
addresses, are in `CLAUDE.md`; who made each sheet, in `CREDITS.md`; what changed for whoever plays, in `CHANGELOG.md`.

The rule of all of it: **only the picture changes**. How an enemy moves, when it fires, what it hits, its life and how long each thing takes stay the
game's. A feature that changes more than that, as the Japanese soldiers that come by each, is one apart, with its own switch.

## What the player brings

- A sheet in `art/sprites`, PNG with a transparent back, or a flat one, at its own size and not scaled. Titles over the rows help a lot, and so does the
  word UNUSED where it applies: they are read first.
- If there is one, the GBA's rip of the same enemy or a video or GIF of the arcade, to compare. The GBA's own frames also come out of the ROM.
- Whose it is, for `CREDITS.md`, above all if the sheet asks for it.
- In the chat: whose colors it keeps (the sheet's, or those in `palettes.txt`), which death goes for which weapon if it is not the usual, and anything
  in the sheet that should not be used.

## What is decided already, for any new enemy

These are the player's words, or were proposed and played. They hold unless the player says other for one enemy.

- **Time.** Each frame of a death or of blood lasts 2 of the game's steps, a frame and a frozen one. A living enemy's animation lasts what the game's
  does, with the new frames spread over it.
- **Deaths by weapon**, as the game tells them apart (`msa::death_kind`):

| `DeathKind` | What killed it | Uniformed soldiers | Japanese soldiers and natives | Bats |
|---|---|---|---|---|
| 0 `Shot` | Pistol, machine gun, laser, the plane's gun | One of 5 falls at random, blood ahead of the chest | Fall, with blood | Falls, the game's |
| 1 `Knife` | Knife, and melee with a card | Bursts (`cuerpo a cuerpo en aire o tierra`), with blood from the chest | Fall with the jet, or (natives) comes apart | Comes apart |
| 2 `Pierced` | A tank's shell going through | Cut to pieces (`cuerpo a cuerpo solo en tierra`), with no more blood; in the air it bursts | Comes apart | Comes apart |
| 3 `Thrown` | Run over by a vehicle | Thrown back | Falls back, thrown | Comes apart |
| 4 `Blown` | Grenades, rockets, iron lizard, missiles | Burned through the air, and on landing | Comes apart | Comes apart |
| 5 `Burn` | Flame shot, fire bomb | Runs in flames, then falls | Runs in flames and falls, or (Japanese) burns to ashes | Burns, the game's |
| 6 `Vanish` | A tank's shell blowing up | Only the big blood | Comes apart | Comes apart |
| 7 `Blasted` | Shotgun | The same, with the big blood | Comes apart | Comes apart |

- **In the air** it plays the frames of falling, waits at the last of them, and has those on the ground only once it touches it.
- **Blood.** `sangre.png` is everyone's. A death whose frames have blood drawn keeps its own, and one with none gets the common one: the bullets' splash,
  or the jet, up and ahead out of the neck. It never shows twice.
- **Bodies** lie for 20 steps and blink for 12. What comes apart leaves none.
- **Screams**, in place of the game's cry and one at a time, by `msa::scream` (`sounds.ini`): by fire the fire one, by an explosion that one or the explosions', half and half, and any of four by all the rest. The Japanese
  soldiers and the natives keep the game's own for bullets and the knife, and the bats have none.
- **Facing.** It keeps the way it looked, and what throws it does so towards its back.
- **Colors.** With the player's palette, the pixels are kept as entries of it, so a later change of `palettes.txt` reaches them (soldiers, natives). If
  not, the sheet's own (Japanese soldiers, bats), and what the sheet lacks is the ROM's frame in the sheet's colors.
- **Off** it is the game's again at once, with a line in `settings.ini`.
- **Where its options go** (the player's rule of 2026-12-16). What only gives more frames to what the game already does: a row in the page of `Arcade sprites`, in VIDEO (since 2026-12-29). What is new, as a
  death or a move the GBA does not have, or changes how it plays: with the modes, on in ARCADE and MS6-MS7 and off in ORIGINAL (`kPresets` and
  `kRulesShown` in `interface.cpp`, and a row in GAMEPLAY). New deaths ask `msa::new_deaths()`, which is `Arcade deaths`, and have no option of their own.
  What an enemy does, or smoke and the like that the GBA lacks, asks `msa::arcade_enemies()`, which is `Arcade enemies`. One rule for each of those two,
  as the modes' screen is full at 13: one more needs it to scroll.

## What each one is called

The Metal Slug wiki's names, the player's wish of 2026-12-17, so that both sides mean the same one. The editor has them too, from `KINDS` in
`tools/spawns.py`. What tells two of one apart goes in brackets, as the wiki does: Rebel Soldier (Rifle), in Spanish `Soldado rebelde (rifle)`.

| Name | Types | What it was called here before |
|---|---|---|
| Rebel Soldier | 0x08 to 0x31 | Soldiers, by what they carry; 0x09 and 0x0A are Rebel Soldier (Bazooka, Floating) |
| Rebel Biker | 0x3D to 0x41 | Soldier on a motorbike |
| Japanese Soldier | 0x36 to 0x3A | The same |
| Native, Bat | 0x71 to 0x73, 0x32 to 0x35 and 0xD2 | Warriors with feathers, bats |
| Poison Maggot | 0xC6, 0xC7 | Maggots |
| Girida-O | 0x42 to 0x4A | Green tank; 0x45 has a mortar |
| Di-Cokka | 0x46, when marked | The same |
| M-15A Bradley | 0x4B | The missile launcher of the arcade, a new one. Not the Rocket Turret, which is the game's own |
| Mini-Sub 88 | 0x56 | The small submarine of the arcade, a new one |
| U25U | 0x57 | The large submarine of the arcade, a new one, in red, the tough one, and in gray |
| Melty Honey | 0x4F, 0x51 | Gray tank with a blade, a cannon and its crew |
| Sarubia | 0x4E | Tower tank, the tall one |
| Rocket Turret | 0x74 | Missile launcher |
| R-Shobu | 0x4D, 0x59 | Helicopter with bombs, and the one with missiles |
| Marksnell (MH-6S) | 0x55, 0x57 | Small helicopter, and five in a row behind a red one |
| Eaca-B | 0x3B, 0x3C | Blue plane |
| Balor | 0xC9 | What hangs in Mission 2's swamp |
| Allen Jr. | 0x75 | Allen |
| Squid, Sea Mine, Loose Rock | 0xCC, 0xCD, 0xB7 | Of the two waters. The last one has no name in the wiki: it is this port's |
| Formor, Emain Macha, Kaladgolg, Keesi III, Cabracan | 0x76 to 0x7A | The bosses of Missions 1 to 5: the tank, the two tanks, the train, the plane and the final one |

By their pictures beside the player's, from the wiki, but for the Eaca-B, the blue one of the pair it makes with the Flying Tara, which is from what a search
says of the wiki's pages, as it does not let a program read them. The Marksnell's is by its page of the Namu wiki: its sheet says Masknell, a common mistake, and so do the names of the files here.

## Done

| Enemy | Types | Sheet | Code and tool | Feature |
|---|---|---|---|---|
| Uniformed soldiers, only their deaths and blood | 0x0B to 0x31, all 0x0C as they die | `muertes soldado/`, `sangre.png` | `soldier_deaths` | `soldier_deaths` |
| Japanese soldiers | 0x36 to 0x3A | `soldado japones nuevo.png` | `japanese` | `japanese_art`, and `more_japanese` for the extra ones. Red those that blow up, green the extra ones |
| Natives with feathers | 0x71 to 0x73 | `nativos expandido.png` | `natives` | `native_art` |
| Bats | 0x32 to 0x35, 0xD2 | `murcielago nuevas.png` | `bats` | `bat_art` |
| Soldiers with a shield | 0x2D to 0x2F | `soldados/soldado escudo.png` | `shields` | `shield_art`, and `arcade_enemies` for what they do |
| Mortar soldier, his shell and smoke | 0x16 | `soldados/soldado mortar.png` | `mortar` | `mortar_art`, and `arcade_enemies` for the shell's trail |
| Rifle soldier | 0x17 to 0x19 | `soldados/soldado con rifle.png` | `rifles` | `rifle_art`, and `arcade_enemies` for his cheer and for those who take cover (`cover.cpp`) |
| Bazooka soldier, and the one on a parachute | 0x1A to 0x29 | `soldados/soldado bazooka.png`, and `soldado rpg salir del tanque.png` for the death at a window | `bazookas` | `bazooka_art`, and `arcade_enemies` for his laugh |
| Those four in yellow, blue and red, in 24 places | 0x16 to 0x31 | `paletas.png` | `soldier_colors` | `arcade_enemies` |
| Soldier on a motorbike, the bike he throws and its dust | 0x3D to 0x41 | `soldados/moto.png` | `bikers` | `biker_art` |
| Common soldier: nearly all he does, what he throws and two explosions | 0x0B to 0x15 | `soldados/standar 01.png`, `soldados/soldado watching.png`, `soldados/soldados arrojables y otros.png` | `soldiers` | `soldier_art` |
| Diver with a rocket, the rocket and his splash | 0x08 | `soldados/soldado buzo.png` | `divers` | `diver_art`, and `arcade_enemies` for the column of water |
| Soldier on a tube, in the water, and the smoke of his shot | 0x09, 0x0A | `soldados/soldado flotando.png` | `floaters` | `floater_art`, `soldier_deaths` for his death with blood, and `arcade_enemies` for the smoke |
| The Di-Cokka, its shells, and who comes out of it, an enemy that this game did not have | 0x46 | `vehiculos/Type 02 ''Di-Cokka''.png`, `soldados/soldado rpg salir del tanque.png` | `dicokka` | Only where `spawns.txt` puts it |
| The M-15A Bradley, its missiles, their fire and their smoke, an enemy that this game did not have | 0x4B, and 0x4C's first state for its missiles | `vehiculos/M-15A ''Bradley''.png`, `estela de humo.png` | `bradley` | Only where `spawns.txt` puts it |
| The Mini-Sub 88 with its torpedoes, and the U25U with its balls, two enemies that this game did not have | 0x56 and 0x57, 0x59 a torpedo | `vehiculos/Mini-Sub 88.png`, `vehiculos/U25U.png` | `subs` | Only where `spawns.txt` puts them |
| Melty Honey, its blade, the man at its cannon, its shell and the smoke | 0x4F to 0x54 | `vehiculos/Type 2B Melty Honey.png` | `meltyhoney` | `meltyhoney_art` |
| Girida-O, its turret, its ball and the flash | 0x43 to 0x45 | `vehiculos/Type 04 Girida-O.png` | `girida` | `girida_art` |
| Sarubia, its ball, its casing and the smoke of its cannon | 0x4E | `vehiculos/sarubia.png` | `sarubia` | `sarubia_art` |
| Eaca-B, its propeller and its missiles | 0x3B, 0x3C | `vehiculos/Flying Tara & Eaca-B.png` | `eacab` | `eacab_art` |
| Marksnell, the flames of its gun and its bullets, and the red one that leads a row | 0x55 to 0x58 | `vehiculos/MH-6J Masknell.png` | `masknell` | `masknell_art` |
| R-Shobu, its rotor, bombs and their smoke, and the launcher, the missiles and their fire of the one with them | 0x4D, 0x59 | `vehiculos/R-Shobu.png`, `estela de humo.png` | `rshobu` | `rshobu_art` |
| Old prisoners, Hyakutaro, with his kick, and Rumi, with their ropes, the trunk and his shot | 0x5C to 0x61, 0x64, 0x65 | `REHENES.png` | `prisoners` | `prisoner_art` |
| Allen Jr., all of him, and the officer of the first scene's boat | 0x75 | `ALLEN JR.png`, and `allen ataque cuerpo a cuerpo.png` for his hit with the gun in hand | `allen`, and `arcade_difficulty` for that hit | `allen_art`, and `arcade_difficulty` |
| Poison Maggots, but for their gas | 0xC6, 0xC7 | `29137.png` | `maggots` | `maggot_art` |
| Recruits walking, running, with the rifle and saluting | 0x66, 0x67, 0xBF to 0xC4 | `RECRUIT.png`, `prisionero recluta.png` | `recruits` | `recruit_art` |

Other art in place of the game's that is no enemy: explosions (`explosiones.png`, `paleta alternativa explosion.png`, `firebomb.png`), the flame shot's
clouds, the player's deaths and coming back, the items, the food (`items y objetos.png`, `foods`, `food_art`), the first boat and the ends of Mission 3's train. See `CLAUDE.md`, "Sprites drawn from pictures".

## Left, as the ROM has them

From `tools/enemy_frames.py --all`, which draws each one to `art/enemies/type_XX.png` and lists where it comes in `type_XX.txt`. Names are by their
looks, and some of those that fall in "Where" are asked for by a script and not seen in play.

| Set | What it is | Frames | Palette | Where |
|---|---|---|---|---|
| 0B | Plain soldier (types 0B to 15): coming out of a door, frames 00 to 05, only of this game. In the ROM and not seen in play: out of somewhere (92 to 96), from behind (28 to 37, 79 to 7F) and pointing (4C to 4F) | 4, and 30 or so | 006 to 009 | Mission 5 parts 13 and 21 |
| 2C | Bazooka soldier at a window: frames 00 to 1B of 1A, only of this game (the player's word, 2026-12-17). Only his death is done | 28 | 00A | Missions 4, 5 |
| 74 | Rocket Turret, the missile launcher | 4 | 022 | Missions 4, 5, Dungeon |
| C6 | The Poison Maggots' gas, frames 0 to 4 and 13 to 19: pink here and fire in `29137.png`, so it waits for the player to bring it (2026-12-23) | 12 | 1AA | Mission 3, Dungeon |
| CE | Gas out of the ground | 22 | 1B8 | Mission 3 |
| C9 | Balor, what hangs in Mission 2's swamp | 52 | 1AC | Mission 2 part 1 |
| CB | Cannon's shots | 7 | 1B3 | Mission 2 part 0 |
| 76 to 7A | The bosses of Missions 1 to 5: they stay, as they are only of this game and there is no arcade version (the player, 2026-12-22). The last three are also layers of the map | 69, 50, 83, 68, 127 | 13D, 141, 143, 148, 14B | Each one's |
| 66 | The recruits tied in all their ways, let go, in the cage and in the sack: only of this game, so they stay (the player, 2026-12-23) | 51 | 1A9 | Mission 1 |

The weapons' effects: the player's `art/sprites/fx.png`, 605 by 6950, Gussprint's sheet of every weapon's effects of the series, on green with titles, brought on
2026-12-21 to start replacing the game's with the arcade's, a weapon at a time (`tools/weapon_fx.py`, `src/mods/weapon_fx.cpp`, feature `weapon_art`). Done: the heavy
machine gun's bullet, at its 64 angles, and the slugs' gun's, blue, from `vehiculos/Metal Slug.png`; the rocket launcher's rocket, with its long flame and its trail of smoke; the shotgun's blast, the game's own frames in the sheet's "Original Palette"; the laser, in its four
colors; the enemy chaser's missile, whose other angles are made from the sheet's one; the iron lizard; the drop shot, the super grenade, the grenade and
the fire bomb at their angles, the ring of a capsule taken, the BOMB capsule and the crate that capsules come out of (not the blue
trunk, type 0x6A, which the sheet lacks). That is all of the soldier's: the tank's shell goes with the slugs, and the big weapons are in too (`big_weapons`, 2026-12-22). From its top: heavy machine gun, normal and big (the other angles are
those turned), rocket launcher, normal, big and "Nuke 'Em", the rockets' trail of smoke and their flames, flame shot (Metal Slug 1's, its pieces, the big one
and the "Hellish" one), laser, normal and big, and the X-ray and thunder ones, enemy chaser, iron lizard, drop shot and super grenade, each normal and big, the
Zantetsu sword, shotgun (a prototype, normal, big and "Nightmare"), dual machine gun, thunder cloud, mobile satellite, the bombs (stick grenade, fire bomb,
under water), armor piercer, and the capsules, normal and pulsing, with the crates and what plays on taking one. How the big weapons work, and
what the ROM had of them, is in `CLAUDE.md`, "The big weapons".

The player's slugs, one at a time, from `vehiculos` (`tools/slugs.py`, `src/mods/slugs.cpp`, feature `slug_art`): `Metal Slug.png`, the SV-001, `SVIII Black Hound.png`, the black tank,
`SVW001 Slug Gunner.png`, the walker, and `Slug Flyer.png`, the plane. Done, 2026-12-22: the SV-001, whole: its gun with its flash, the ends of its bullets, the cannon's flash, smoke and
shell, its dust, and its body on 19 lies of the ground (`tools/slug_bodies.py`); and the Black Hound, its body and its launcher
(`tools/black_hound.py`). Not used of its sheet: its gun, as the GBA's has only the launcher, the mortar's shells and their smoke, the cannon's three discs and its explosion, and the laser. And the Slug Gunner (`tools/slug_gunner.py`), whose pictures the game already had: its colors, its jump and its cannon's smoke. Not used of its sheet: the casings, a round smoke, a blue flash, a burst of sparks and a blast with a white arrow, as no clip says where they go. And the Slug Flyer (`tools/slug_flyer.py`), with its gun, its missile, its canopy and the parachute. Its bullets are the ovals under "UNUSED" in the Metal Slug's sheet, blue as in Metal Slug 3. Not used of its sheet: the gun thrown into the water and on the ground, and a spark. No sheet has the ejection seat. All four are done.

Tyra, from `aliados/tyra full.png`, in batches (`tools/tyra.py`, `src/mods/player_art.cpp`, feature `tyra_art`). Which row is which GBA frame is in `logs/hard/tymatch.json`, made from `logs/tyra/completa`.

| Batch | What | State |
|---|---|---|
| 1 | Her legs, and the pistol, the grenades, the knife and the reloading, on foot, in the air and crouched: sheet rows 77 to 2226 | Done, 2026-12-23 |
| 2 | The two-handed weapons, to the front, up, down, turning and crouched: rows 2822 to 5531 | Done, 2026-12-23 |
| 3 | What she does by herself after a while and the end of a mission: rows 108, 234, 2490, 2531, 2853 and 2896. The parachute has the jump's pictures, in both games. Not used: leaning out and kneeling, rows 557, 610, 3049 and 3102, and the cheer with no weapon, 6199, as no clip says when they go. Fio's picnic of the arcade is in neither sheet | Done, 2026-12-23 |
| 4 | Getting on and off the slugs: row 6116, and 28 and 88 of the right side; those with a helmet, 147 and 207, are not used. Her deaths are in `arcade.cpp` and `TYRA_DEATHS` of `tools/sprite_art.py` | Done, 2026-12-23 |
| 5 | Fat, on foot, from `aliados/tyra gorda.png` (`tools/fat.py`, `src/mods/fat.cpp`) | Done, 2026-12-23 |
| 6 | Under water: rows 6270 to 9882 (`tools/scuba.py`, `src/mods/scuba.cpp`). Not used: fishing, 6777 to 6868, and the second row of the helmet, 9904. Walter's is `aliados/walter agua.png` | Done, 2026-12-23 |
| 7 | What the game has no place for yet: the mummy. The Slug Mariner and the Slug Copter are done, and the squid (CC) and the mine (CD) of the two waters, with `sea_art.cpp` | With the content to be brought back, below |

To correct in Tyra's sheet, by the player, later (their mark of 2026-12-24, on how she sits as a mission ends; the game draws it as the sheet has it). Counting pictures from 1, from the left:

- Row 2490, sitting: she nods by pictures 9, 10, 11, 10, 9 again and again. In 10, at x 392, 10 pixels of her cheek have the color of the clothes, against 3 in 9 and 4 in 11, so the face blinks. That one is what shows the most. By eye, also the arm in front of her chest in 14 to 16, from x 534, which has pieces of the shirt's color in it.
- Row 2531, the V sign: in 1, at x 10, there is a small dark block next to her chest where Fio has nothing, and the hand on her knee looks apart from its arm.

The pictures have to stay where they are in the sheet, as `tools/tyra.py` cuts them at fixed places. With the sheet saved, the next start of the game makes them again.

Walter, from `aliados/walter full.png` (`tools/walter.py`, the same `player_art.cpp`, feature `walter_art`), with the player's clips of Marco of 2026-12-23: `unknown_2026.12.23-13.44.mp4` on foot, with the ten deaths, and `13.48.mp4` with the slugs. The tool's rows have the names of Tyra's.

| Batch | What | State |
|---|---|---|
| 1 | All he does alive on foot, with every weapon, by himself, at a mission's end and in and out of a slug: the left side, rows 264 to 4870, and row 833 of the right one | Done, 2026-12-23 |
| 2 | His other deaths: rows 6835 to 7145 of the left side, in `arcade.cpp` and `WALTER_DEATHS` of `tools/sprite_art.py`. Row 6835 is `muerte por proyectiles.png`. The katana's is the knife's, for Tyra too | Done, 2026-12-23 |
| 3 | On the slugs: rows 7 to 880 of the right side, the camel, the plane and the walker | Not looked into |
| 4 | Fat, on foot, the right side from about row 3060 on (`tools/fat.py`, `src/mods/fat.cpp`) | Done, 2026-12-23 |
| 5 | The mummy | With the content to be brought back, below. The player recorded it |

Not used: the coming in from above, row 0, whose place `animacion de reaparicion.png` has; the ends of a crouched shot and of a crouched grenade, rows 1593, 1669 and 4041, for which the GBA leaves no time; lying down, rows 1863, 1895 and 4218 to 4355; and the cheer with no weapon, 7221.

The player's clip of Fio in the arcade, of 2026-12-23, has where the pictures go and how long each lasts: see `MEASURED` in `tools/tyra.py`. What it does not say, the pictures between the GBA's go by likeness, which was up to 3 pixels off.

To be brought back, on the player's word of 2026-12-23, which takes the place of that of 2026-12-16: what the game has and never uses. The levels under water
and the soldiers when fat are done, and the submarine too, with `submarino.png` and the pilots of both full sheets, made of the plane and not of type 07. The pictures for the soldiers are in the full sheets of Walter and Tyra, which go in by batches, above. See `ROADMAP.md`.

Not found in any level's script, so they may be unused, or made by something else: a hut with soldiers (CA), a hanging lamp or camera (C8), and frames
among Allen's of a man with a red shirt, who is the officer of the first scene's boat, there in khaki by his palette, `026`, and done with Allen.

## How it is done

1. **Know the game's one.** `python -I tools/enemy_frames.py 0x71` for its frames, numbered, its animations, its palette and its parts. Two frames with
   one wait are drawn together, the first in front: that is how a native holds an axe.
2. **Match the sheet.** The same with `--sheet "art/sprites/X.png"`: which picture is which frame, by shape. Those at 0.97 or more are the GBA's own, as
   rips and edits start from the same art, and say where they go from the enemy's place. The rest go by those around them, or by likeness.
3. **The tool**, `tools/X.py`, after `tools/bats.py`, the shortest, or `tools/natives.py`, with a palette and things in the hand. It writes `build/X.bin`
   (`japanese.write`): the pictures, which ones go for each wait of each animation, and the sets that play by themselves. `--preview` draws each row on
   the enemy's place: look at it before building.
4. **Where it dies.** In its code, the start of the state that the dead bit (`+0xBC`, 0x80) leads to, best at a function's start, with the actor in r0.
   `tools/ana.py dis` from its first states, and what calls `0x0805E654`, its test for a hit, lead there.
5. **The feature**, `src/mods/X.cpp`, after `src/mods/bats.cpp`: `load_sheet`, `install_sheets`, an `actor_art` that answers for its types while their state
   is in their code, and a `before` on its death that picks one by `msa::death_kind` and calls `sheet_death` (`enemy_sheets.h`).
6. **The rest of it**: the tool in `tools/build.py` and `play_320x224.cmd`, a row in `g_rows` of `interface.cpp`, a line in `settings.ini`, `CREDITS.md`,
   `CHANGELOG.md`, a section in `CLAUDE.md`, and the tables here.

### When the sheet has moves that the game does not

As the soldier with a shield, whose sheet has him firing up and down. Before making them, look at his code for them: the game had all the states, with no
animations and a flag that nothing sets. What to look for is states that ask for animation 0 and functions that nobody calls (`tools/ana.py callers`).
What changes how an enemy acts goes with `msa::arcade_enemies()`.
A new animation goes in the ROM's copy, where it has nothing: `shields.cpp` has how.

### What went wrong before

- Rows with no frame of the GBA's, as a shield overhead: by likeness they slide, as the biggest thing in them moves. By the middle between the feet.
- A test that fails can leave its game open, and the next build cannot write the exe. Look at its command line before closing it: the player's has no `--tcp`.

- The places: by each frame's own middle a burning one shook, as the fire hides now one side and now the other. By the frame before it, it does not.
- Frames a column apart were cut as one: set `soldier_deaths.JOIN_GAP` to 0 for sheets packed that tight, and check the count of each row.
- A frame showing as the GBA's for an instant: its animation has a command of sound or the like before the wait, so a wait has more than one place.
  `natives.waits` gives them all. `MSA_NATIVES_LOG=1` and the like print what has no picture.
- The game's actor is still there after a death that comes apart, and showed again. `sheet_death_of` says so until it goes.
- A body 8 rows over the floor: the map has ceilings right over floors. `msa::map_solid` and not `map_flags_at`. And
  one that stayed in the air, by a wall that only holds enemies: it leaves those out too.
- Some soldiers die by states of their own, and the common blood missed them. Try every kind with `MSA_ROOM_ENEMY` and `MSA_DEATH_LOG=1`, and compare the
  deadly hits with the deaths that start.
- Colors: `0x4000` alone does not tell an entry of a palette, as a color with much blue has that bit too.
- What the GBA turns by itself, as a shell, has its angle in its animation's record, `+0x1F`. A sheet has it drawn at each: find which is which by turning the
  ROM's frame (`mortar.cpp`).
- A frame chosen by an angle and not by time, as where the bazooka soldier aims: its command is 09 and `natives.waits` gives nothing for it. `bazookas.py` has how.
- What the GBA turns by itself may turn around a point over its place, as the bomb that rolls: compare it with the game's on the floor, not only its shape.
- A soldier in several colors: one copy of the pictures for each palette, by the actor's slot (`msa::sheet_worn`). A palette that the ROM does not have: `soldier_colors.cpp`. Never draw from the sheet the copies come from, as
  its first use colors it. Try it from a state with something already thrown, and with each color: `MSA_ROOM_WORDS=0,0,0,0,0,n`, 0 to 3.
- Types share code and change as they run: a soldier of any type is 0x0C once dead, and then the type's own place counts down from 60 (states
  0x0805BB61 and 0x0805BB89), through every number under that. Go by the state too.
- To see one that only comes late in a fight: recorded states that have him (look for his states' words in the `.state` files), or a copy of `tools/rush.py` that leaves his type alone.
- Two pictures taking turns at every step: the last wait of an animation that does not go round is played again for as long as the state lasts, so it can only
  have one. For more, a set by the step (`divers.cpp`, waiting in the water).
- A sheet's frame with more water or blood around than the GBA's goes wrong by shape: by the pixels of the same color it has one clear place (`floaters.placed`).
- A soldier whose uniform the sheet has apart, over a picture in other colors: it goes where each of its colors falls on one color of the other, which only one
  place gives (`bikers.uniform_place`).
- A blink when hit, `actor+0x29`, shown by the GBA while it is 0 or more and odd: `bikers.cpp` has how. Most soldiers die of one hit and have none.
- What an enemy throws is often an actor of its same type, as the natives' torch. Leave its states out.
- The game may work out more than it draws: the R-Shobu has its tilt, one of seven, at data `+0x2B`, and one frame for all. Before spreading the sheet's
  frames over time, look in the enemy's data for what would choose them.
- The blink of a hit, all in one flat color: `msa::sheet_lit`.
- A shape that the GBA has at several angles and the sheet at one: if that one is the same shape, its colors give one for each entry of the GBA's palette, and
  the rest are the GBA's frames in those. `masknell.py`, the flames.
- Frames that the GBA lacks, as starting, stopping, a recoil or a shake, go by the clock over what the game does have it do, from when it began that, and
  give way to whatever comes next. `sarubia.cpp`, `tank_cel`, keeps that by actor in the host. Look first at how long each state lasts in a log.
- Those have no frame of the GBA to say where they go: a vehicle's tracks do, by their pixels on those of one that has its place, or by their shape if bent.
- Parts drawn at the same depth: the last one the game draws goes in front, which the painted pictures follow. Look at the whole enemy put together beside the GBA's, and at the sheet's own picture of it whole if it has one.
- A rip may have frames with a part cut off, as the Melty Honey's wreck: look at each one large before using it.
- An enemy the ROM does not have, from a clip of the arcade (the Bradley): find the sheet's frames in the clip's pictures, by pixels, with the clip brought to the arcade's size. That gives which frame is on each step, where the effects go from its middle, and the way of what it fires, step by step: copy that way as measured, as it was no curve of a throw.
- A set played by `msa::sheet_effect` shows from its second frame, on the step after it starts: put its first frame twice and start it a step sooner.
- Never draw from the sheet as it was read if a copy of it is made later, as the blink's: the copy made after its first use shows nothing. Draw from `msa::sheet_worn` of it.
- A hit takes the life in the step of what hit, not in the enemy's own: how hard it was is the life since its last step.
- What flies and lands goes by its middle in the game: one that is long, as a missile, has to end as its nose gets to the ground, and its own box is small, so what it does to who is next to it is a hit of its own as it lands.
- The game's move in the air (`0x0800FB98`) takes a fall off the speed up by itself, so what has to follow a measured way is put at each place of it, with no speed. And an effect the sheet lacks, as a puff of smoke: ask the player for its sheet before making one up, and say that it is missing when the work is handed over. To check it, the smoke can be counted in the clip by its colors, in columns ahead of what leaves it.
- What a picture goes by has to be the same thing in each of them: two with more and less fire around have their middles in other places.
- A sheet's colors a shade off the GBA's palette, as a white of F8F8F8 for F8F8E8: the frames that both have, pixel on pixel, say which entry each color is. `girida.py`, `LEARNT`.
- A row of a part at several angles may not start with the GBA's frame: the Girida-O's turret from behind is the third of its row. Match every frame of a row before taking the first.
- A title's letters reaching into the row under it, as the tail of a p: a line of a pixel or two beside the enemy for one frame. Count the title's color inside each row (`divers.py`).
- A sheet laid out on a grid says where its frames go: find it with those that are the GBA's, whose place is known, and each row may be moved by 8 or 16. `meltyhoney.py`, `place`.
- A test room whose enemy stands where the soldier comes in from never gives him the controls: start it with `MSA_ROOM_CROWD=0` and write how many at `0x0203FC0C` once he is in.
- A sheet in another enemy's colors may have the right one once, under REFERENCE: with the same shape, it says each color's. `eacab.py`, `blues`.
- With the feature on the game's record has no frame, as none is loaded. To compare with it off, leave the frame out and compare the whole state at each
  step: a log that only has the changes looks different without the game being so.
- The game may stop an animation, with 0 at `+0x1A` of its record: what goes round by the step has to stop too. `masknell.cpp`.
- The test room's line of what is in use covers what flies. In a level it is also faster: the editor's state, `build/editor/start.state`, and `EDGO` to the
  place (`CLAUDE.md`, "The editor") get there in two seconds, with `MSA_SPAWNS` for a kind that the level does not have.
- Looking through the scripts by their sections misses some levels: go over all the bytes, as `enemy_frames.py` does.

## Trying it, with no window

The test room with one kind of enemy, at a height over its floor, against weapon n of `0x0807ED5C` (0 pistol, 2 shotgun, 3 rockets, 4 flame shot, 5 machine
gun, 13 iron lizard). From a blank save, with a copy of the settings, and with MSYS2's libraries in the PATH:

```bash
export PATH="/c/msys64/mingw64/bin:$PATH"
MSA_WARP=room:3 MSA_ROOM_ENEMY=0xD2:14 MSA_ROOM_CROWD=3 MSA_ROOM_WEAPON=2 MSA_SETTINGS=<copy> MSA_RECORDS=<temp> GBARECOMP_DIAGNOSTICS=0 GBARECOMP_SELFHEAL_RECOMPILE=0 build/MetalSlugAdvanceRecomp.exe --config game.toml --save-path <temp .sav> --tcp 19870
python -I tools/dbg.py 19870 logs/shots run:820 tap:START run:90 tap:START run:120 tap:A run:60 tap:A run:60 tap:A run:60 tap:A run:400 tap:A run:60 shot:before hold:B:4 run:8 shot:a run:8 shot:b run:16 shot:c quit
```

Seen to work as it is, with a bat and the knife: whatever is within reach gets that. To fire at it instead, `hold:LEFT:16 hold:RIGHT:2` before
`hold:B:4`.

An enemy that does other things by its record's words, as the rifle soldier, who fires standing or on a knee: `MSA_ROOM_WORDS=0,1`.

Then, for each new enemy:

- [ ] Standing, moving and attacking, both ways, beside the game's with the feature off.
- [ ] A death by each kind of the table, on the ground and in the air, in pictures one after the other.
- [ ] Its shadow, the blood, and the scream in `MSA_SOUND_LOG=1`.
- [ ] Every part it is in, 6,000 frames of walking and firing at random on the windowed path (`SDL_VIDEODRIVER=dummy`), with no failure.
- [ ] Off from the options in the middle of a level, and on again.
- [ ] The player plays it. Until then the changelog says so.
