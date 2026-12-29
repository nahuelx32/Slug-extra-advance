# Notes on the arcade

What the player gathered on 2026-12-23 from a wiki, for what a clip does not show, in our own words. The wiki is a machine translation, so check numbers against the
game. What was measured in a clip wins over this, and what is done says so.

## The stone (done, `src/mods/stone.cpp`)

- First in Metal Slug X, Mission 3. Taking it gives 10 bombs and turns all the ones carried into stones. Hits for 10, as a grenade, with a crunch, and up to two are out at once.
- Heavier than a grenade: goes less far and does not climb slopes. Thrown while going up in a jump it goes higher and further. Its bounces are only for show, with no hit.
- It has a very small splash, rarely seen. Ours has none.
- In X, but for Mission 4, an item of common grenades comes after the stretch with stones, to go back to them. In Mission 4 it is what the Sarubia leaves, before
  the boss, and goes away if it is not taken for a while. So: where we give stones, give grenades further on.

## Things for points

In the game since 2026-12-28, where the editor puts them (`src/mods/foods.cpp`, `score.cpp`). Points, by the player's captures of the wiki: gold coin 10, twice as much for each one taken quickly after
another, up to 5,120 and then 6,400; gems 100; letter 300; medal in its case 10; medal 500; teddy bear and doll 5,000; treasure chest 1,000; golden bat 30,000, touched, and killed too in Metal Slug 6; Armor
Piercer and Normal 1,000 taken on foot; a weapon 1,000 with 999 rounds; ammunition 1,000 with the pistol or 999 rounds; what is for a state one is not in, 1,000. How quick the coins have to be, and what the
poop gives, are in none of them.

## Food, and getting fat

In the game since 2026-12-23 (`src/mods/fat.cpp`), with their weapons, bombs and dust since 2026-12-24 (`src/mods/fat_weapons.cpp`), but for the pictures on the slugs. The diet pills are in since that day too.

Points, by the wiki: apple 100, barrel of apples 1000, banana 10 each or 100 a bunch, mushroom 1000, watermelon 300, set of fruit 1000 (10 once rotten), canned food 1000
(10 once spilt), carrot 100, cabbage 300, radish 300, dim sum 500, pear 100, meat 300, bread 200 (10 with mushrooms), whole chicken 1000, egg 10, spotted egg 0, diet
pills 1000. Some break or are lost on a long fall. Those that this game has, with their points, are in `CLAUDE.md`, "Food and its points".

- Every food has a value that adds to a count. Past some count the soldier gets fat. It goes down with time, and at zero they are thin again. More food while fat only
  makes it last longer. A jar of diet pills makes it zero at once, and thin it is only points. The values and the limit are not in the wiki.
- **The count, measured in the arcade** by the player's other project on 2026-12-23, by scripts, a tick being two pictures, 1/29.6 s:

  | | Metal Slug X (the one this port goes by) | Metal Slug 3 |
  |---|---|---|
  | Each food adds, all of those tried alike | 256 | 496 |
  | Fat as one eats and gets to | 1920 | 1920 |
  | Thin, the count | stays | down 1 a tick |
  | Fat, the count | down 1 a tick, thin at 0 | the same |
  | Foods it takes | 8, however long | 4 in 2 s, 5 in 19 s, 6 in 36 s, 7 in 52 s |
  | Lasts with no more | 2048 ticks, 69 s | 65 to 82 s |
  | Each food while fat | 8.7 s more | 16.8 s more |
  | The most | none found | none found |
  | A death, or a mission's end | thin, and 0 | the same |

  Where it is not let: in X, missions 1 and 2; in 3, mission 2, most of 3 and 5, and the start of 1. On Metal Slug 3's robot the count goes on down. Not measured there: spoiled food, the
  diet pills, and how much slower a fat one goes, which here is from the player's clip.
- The change plays only on the ground: eaten in the air, it comes on landing. There are a few seconds with no harm during it and after it.
- Fat: a bit slower, lower jumps (not so in the player's clip of Fio: 57 pixels, as thin) and a larger box to be hit. The same damage. Rides slugs, with pictures of its own to get in and out, and comes out of them still fat.
- Little things: burps on eating, dust on landing, the belly shakes on shooting, out of breath after a long run, a donut and a handkerchief when left alone.
- Any death is the same one, the belly bursting.
- Close up it is a fork, and crouched a belt, the slowest of all. Bombs: a round one with a fuse; the fire bomb is a large lamp that burns the floor for some seconds;
  the stone is as large as the body. They are thrown a bit more slowly.
- Weapons, all in the same trumpet-shaped gun: pistol, another bullet and slow; heavy machine gun, round bullets that spread a lot up and down; rocket launcher, slow
  rockets that turn towards the enemy with a lot of inertia, two at once; flame shot, a ball of fire, wider and longer; shotgun, large and very long, the big one all
  across the screen; laser, wide and in a spiral; enemy chaser, turns better, faster and with a larger blast; drop shot, much larger with a larger splash; iron
  lizard, another thing altogether, yellow; super grenade, a bit larger.

## The grenade

- By the Namu wiki, on [grenades in games](https://en.namu.wiki/w/수류탄/창작물): 10 at a mission's start and after each life, and 10 more with a box, up to 99. It does 10, a pistol's bullet being 1, and its explosion another 10 up to Metal Slug X, machines too; from 3 on the explosion does a tenth to what is alive. From 2 on one has to be touched by the explosion itself, not by what is around it. Two at most in the air, so close up they come very fast.

## How much the vehicles take

In bullets of the pistol, which does 1 in the arcade and 10 here. The arcade's by the Namu wiki on 2026-12-29, [armored vehicles](https://en.namu.wiki/w/모덴군/기갑%20차량) and [air power](https://en.namu.wiki/w/모덴군/항공%20전력), at level 4 where it says so; ours in Normal and in Hard, from the ROM for those that the levels place (`logs/tm/lives2.py`), alone or with two.

| | Arcade | Ours, Normal | Ours, Hard |
|---|---|---|---|
| Girida-O | 30 to 40 | 35 | 45 |
| Di-Cokka | 30 to 50 | 52 | 67 |
| Melty Honey, its blade | 30 to 105 | 80 | 92 |
| Melty Honey, the tank | under 10 | 10 | 10 |
| Sarubia | 60 to 80 | 60, the GBA's 40 | 80, the GBA's 40 |
| Bradley | "low", no number | 35 | 45 |
| Marksnell | some 30 | 32 | 40 |
| R-Shobu | 30 to 60; 120 in Metal Slug 7's Hard, and the red one 200 at level 8 | 50 | 65 |
| Eaca-B | some 10 | 6 the one that stays, 9 the one that passes | 8 and 10 |

- Two were off and were changed that day, at the player's word: the Sarubia, half of there (`vehicle_lives.cpp`), and the Bradley, which had twice the Girida-O's.
- No number there for the motorbike (8 and 15 here) or the Rocket Turret.
- A grenade right on a Marksnell does the same to those next to it, in Metal Slug 2 and X, so two go at once.
- In Metal Slug 1 a grenade on the Melty Honey's blade broke the tank behind it, by the explosion; from 2 on it is not said.

## The bodies that stop bullets (the player's clip of 2026-12-29)

- By the Namu wiki, on the [Morden infantry](https://en.namu.wiki/w/모덴군/보병): soldiers have no life and any hit kills them, but from the later stages on one stays on his feet with white eyes and falls only after four or five shots, and covers those behind him from bullets and fire meanwhile. What goes through or blows up takes them all. The one on the [heavy machine gun](https://en.namu.wiki/w/헤비%20머신건(메탈슬러그%20시리즈)) says that its rate of fire is little held back by that.
- Measured in the player's clip of 2026-12-29, 60 pictures a second. With the pistol, a bullet every 8 pictures: four bodies stopped 4, 4, 4 and 0 after the one that killed them, and the next went through. With the machine gun, one every 4: 4 and 0 to the end; 2 or 3, 3 and 1 and then thrown onto the back; and three still standing as the burst ended, after 3, 3 and 2.
- So it goes by count, with four at most, and not by time. How many is partly by chance.
- While he stands he shows only the first six pictures of the first death, bent further for each bullet, two pictures of the clip each: 1 0 1 after the kill, then 2 1 0, 3 2 3 2 3, 4 3 2 4, and 5 4 3 2 1 before one of the deaths starts. With no more bullets he stands for some 12 pictures.
- Blood only with the first. The file of a bullet's hit is not to be found in the clip's sound at any of them, where the pistol's shot is at each.

## Mummy (for Mission 3 alone, the player's word)

- By the breath of a mummy or a bat's poison. Everything is slow: walking, the pistol, throwing. It jumps a bit higher, after a short wait, and also waits to crouch.
- Only the pistol, and no blow close up: any other weapon is lost as it changes. Now and then it throws its own head, which is a common grenade whatever the bombs are.
- It dies in a purple mist, and any common hit kills it. Holy water, found on the way, cures it.
- Poison on a mummy is its death, by its own pictures.

## R-Shobu with missiles, and the Marksnells in a row

Measured in the player's two clips of 2026-12-28, 304 by 224, in steps of two pictures.

- The R-Shobu keeps to one side of the view and looks at the other, on a round of 156 steps, whatever the soldier does. The launcher starts to come out on step 3, fires on 48 and 69, and goes back from 101. It drops no bombs, and did not leave in the 35 seconds of the clip.
- A missile leaves at 4 pixels a step and slows down as it drops to the soldier's height, by what looks like the GBA's own sums, and then goes up to 6. A puff of smoke every 3 steps, only while it goes straight. Its sound is a file of its own, `disparo helicoptero misil`, alike at 0.87 and 0.61 with the clip at its two launches, where the bombs' whistle was at 0.23.
- The Marksnells: five, the red one first, 15 steps apart, at 4 pixels a step, around two legs 29 rows apart, 134 steps a round. The red one alone fires, a ball straight down every 13 steps at 5 pixels a step.
- The red one took some 24 shots of the slug's gun. Dead, the others go 10 steps later and then every 9, for 10,000 more each: 10,000 to 50,000. Each one throws four pieces, seen only by a small explosion 14 steps after and another one 9 later.
- Those of the leg above are drawn behind those of the other one, from half way of each turn, and only the flash of the gun in front of all.
- By the Namu wiki, in the player's screenshots of 2026-12-28. The Marksnell, MH-6S, "Masknell" by mistake in many places, has some 30 of life. The chain gives 150,000, and there is none if another one was removed before, or if the leader dies too soon: best with the five out. Shot down it blows up in the air, or falls, and then its blast kills the soldiers it falls on. A grenade's splash hits those next to it as much.
- The R-Shobu, by the same: 30 to 60 of life. Most of them leave a letter of 300 points as they go. From Metal Slug 2's Mission 4 on it drops bombs for a while, then takes the launcher out and fires two missiles. Metal Slug 3's of the last mission only fires, and drops bombs only after a continue. Metal Slug X's Mission 3 has a red one, with 200 of life, nearly twice as fast, with six bombs at a time.
- A hit there lights them in light blue, by turns, where the GBA has one flat red.

## Slug Copter (SVH-03, Metal Slug 3's last mission)

- Its gun turns all the way around, with oval bullets, as the camel's. Its bombs fall a bit forward, not straight down, and look like the R-Shobu's.
- The rotor hurts: a parachutist who touches it dies, as by a blow close up, for 500 points. The player wants the soldiers on foot cut to pieces by it too, as by the knife.
- Measured in the player's two clips of 2026-12-24 (04.14 and 04.19), in steps of two pictures: 4.95 pixels a step, 3.5 each way at an angle. It leans at once, more after 8 or 9 steps, and goes back in 8. The rotor has 12 pictures, one a step. Five bullets a press, one every 2 steps, at 16 a step, the first one seen at 46 from the gun's middle, a size larger each step up to the sixth. A bomb goes ahead 7.6 a step and 15% less each one, and down 1, 1.5, 2, 2.8, 3.6 and then 4.9 and 0.28 more each step, whatever the copter's own speed.
- With L the pilot jumps out in a seat, the gun is left tumbling, and it goes ahead alone blinking red for about 16 steps before it blows up.
- Measured in the player's third clip of that day (11.32). Getting in: a ball of light and the copter lit by turns, three times, as the glass shuts, seven steps, and the rotor's sound two steps later. A hit: lit by turns for 44 steps. Lost: lit once, then redder in five shades with an orange one every third step; the seat leaves 14 steps before the end, up at about 14 a step and 0.75 less each one, some 130 pixels; white for two steps; the golden large explosion, and from the fifth step a row of 8 small ones to each side, one every two steps. After it the pilot flies on with a jetpack. Its bomb makes the normal small explosion.
- The Slug Flyer's end (the clip of 2026-12-22, 20.33), left to go off by itself, is much the same: the seat, held by the top of the view and let go of at about 18 steps; red at once, but for one step of every three, when a light goes through its own colors from the darkest to the lightest, four of them; white from the 17th step for two; the golden explosion, and with it two rows of small ones, one every two steps, one back in an arc and the other falling; and its gun tumbling.
- In the arcade another one comes if it is lost in the air battle. 300,000 points at a mission's end.

## Slug Mariner (SVX-17M, Metal Slug 3 and 5)

- Yellow above and red below. Its gun fires small ovals which sink in a curve as they go, more slowly than the heavy machine gun. Its bomb is a torpedo, between a rocket and an
  enemy chaser in how it turns.
- To get out it has to touch the ground or a rock, with jump. Coming up to the surface gets the soldier out of it.
- With two players there is one for each. 300,000 points at a mission's end.

## Under water: the Mini-Sub 88, the U25U and the sea mines (Metal Slug 3)

Measured in the player's three clips of 2026-12-24 (16.22 the mines, 16.24 and 16.25 the other two), in steps of two pictures.

- The mines: two or three bullets, and they follow whoever is near, by the player's word and the clip: about 40 pixels each time, with a rest in between.
- The Mini-Sub 88: 11 bullets of the Slug Mariner's gun or one torpedo. Three torpedoes a volley, 11 steps apart. It stays about 130 ahead, and goes past the player and turns around, 30 steps.
- The U25U: 37 bullets and three torpedoes. An attack every 119 steps, and every 74 near its end. Its first spread attack has five balls, and its first one over the player too; all the later ones have four. The player says four, always.
- The Mini-Sub's torpedoes climb some 33 pixels as they light and go straight from there, also with the player much higher.
- By the Namu wiki, "모덴군/해상 전력" (the player's notes of 2026-12-28). The U25U is in gray, the common one, which goes with grenades, and in red, which takes 4 or 5 torpedoes of the Slug Mariner in Normal. It sends 3 balls to where the player is, or 5 down in a row. It has an unused attack: the lower side of the hull opens and lets out sensor mines, or soldiers with mines. The Mini-Sub 88 goes with one or two torpedoes; its own follow a little, up and down, can be broken with some work, and miss who is close to it.
- The sensor mines of Metal Slug 5 take more to break, come in groups, and blow up by themselves after a while of following.
- The rock covers the ends of its hull. It lets go of a doll, an object, which the player does not want here.

## Rumi's things (Metal Slug X, the player's clip of 2026-12-27)

- From the first shot she lets go of one thing about every second, each another one: apple, bread, can. Emptied so, she salutes, and as she turns to run gives one more, an apple, from the height of her head.
- Touched, she falls, gets up and tosses one, a can the first time, before she salutes. The wiki of Metal Slug says that her pack drops several kinds of food when it is damaged.

## The count of prisoners (Metal Slug X)

From the player's video `sonidos/02.mp4`, 304 by 224, one player: the window of the count at 19,51, 130 by 155, a second player's 135 further on. A prisoner every 16 steps, and the corner's little prisoner takes about 8 of them to fly to the number. The names are thin, 8 rows apart, and the numbers yellow.

## The time, the continue and choosing a soldier (Metal Slug X)

Measured in the player's clips `unknown_2026.12.23-17.38` and `unknown_2026.12.28-13.41`, 60 pictures a second, two a step, on 304 by 224.

- The time: from 60, a number each 128 steps, 00 as long as the rest, then TIME OVER and the soldier dies. The 00 stays, yellow, for the 91 steps of TIME OVER, in which the soldier comes back, and then 60. It starts at 60 with whoever comes in, runs while anyone plays, and stands still with nobody. As the boss dies it stops, and stays there through the count of prisoners.
- Under 10 its colors go to a dark red and back in 32 steps: the green to nothing and the red to 5 parts in 6. A sound at the start of each. The digits are 16 by 16 at 136 and 152, row 8. TIME OVER is in the 16 by 16 letters, row 104, at 85, 100, 115, 132, 152, 169, 186 and 203.
- Choosing: with START, for a continue or to join, faces of 24 by 24, 26 apart, at row 8, with a tall number at the outer side, from 9, 32 steps each. The one pointed at is bright, the rest dark, one taken gray. At 0 the one pointed at comes.
- Jump on a continue: the next number at once and whole, which starts to narrow 36 pictures later and lasts 60.

## Hyakutaro (Metal Slug 2, the desert)

From the player's clip of 2026-12-28, 60 pictures a second, two a step, with the soldier on a camel and invincible, and from the wiki's page they sent.

- He gathers for 42 steps (4, then 2 for each of 7 pictures, 22 of two pictures by turns, 2) and lets go for 8, and 4 more until he starts again: 54 in all, over and over while there is anyone.
- The ball comes with the first picture of the flash, 72 ahead of his place and 20 over the ground, 16 a step, turning up to a 32nd of a turn a step, a large picture and a small one by turns, tilted as it goes. With someone within some 56 ahead there is no ball: it blows up there, and hits everyone in it.
- He goes for soldiers and tanks to either side, and throws up at the planes or what they drop when there is nobody else. The wiki: for hidden items too, and its damage is 1, enough for a soldier.
- The kick, at a soldier next to him, also at his back: 21 steps, the hit on 13 to 16, voice at its start. The wiki: a melee attack, with the knife's points.
- Out of 64 to 288 of the screen's 304 he walks 20 steps back into it, 4 a step, 3 steps a picture. He goes on with a throw while the soldier goes away.
- Hit by the ball a soldier bursts, three of five seen, or falls to pieces, two, and by the kick to pieces. Sounds: `hyakutaro` as he lets go and as he kicks, `impacto con iron lizar y rocket launcher` for the ball, and `muerte soldado 2` or `muerte soldado cuchillo` for who dies.
- With nobody around he looks from one side to the other: 15 steps, 3, 2, 2, 3, then 10, and back.
- The wiki: when the player dies he salutes and runs away, and 30,000 at the end.

## The Japanese soldiers (Metal Slug 3, Mission 3's cave)

From the player's two clips of 2026-12-28, 60 pictures a second, two a step.

- The bomb: 9 ahead and 27 up from the thrower's feet on its first step, a step after his clothes are up; 2.5 a step ahead and 2 up, and from there by the GBA's own sums. A picture of its 12 each step, in the air and on the ground, fewer as it slows down. A puff of dust where it lands, seen the step after, and another at the second landing if it fell from high up: its frames last 1, 1, 1, 2, 2, 2, 2 and then 3 steps. Sparks as the fuse goes by under it on the ground, a frame a step. It rolls at 2 to 2.5 a step, uphill it slows down by about 0.1 a step and blows up as it stops, and downhill it goes on. From leaving to going off, 40 to 45 steps.
- One throws a bomb every 104 steps. Three stand behind sandbags, all throwing.
- The sword: runs at 4.3 a step, stops 36 from the soldier, and goes round in 51 steps with one who does not die: 16 to cut, 14 to sheathe, 16 to draw and the rest standing with it.
- The red ones, in red clothes and with a red edge on the sword, are the same soldier in other colors: the player's sheet has one with its 16 colors at the bottom, under REFERENCE. They stand on guard, or fall from above in rows of 4 to 7, land on their hands, and get up. They are the kamikazes: killed, they fold up, light a fuse with a flame and smoke over it, and blow up in blue, where the green ones fall on their backs and stay. On the GBA all of them are kamikazes, and green; the port has those in red since the same day.
