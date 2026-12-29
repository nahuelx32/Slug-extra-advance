# Slug Extra Advance

*[En español](LEEME.md)*

**Metal Slug Advance** (Game Boy Advance, 2004) on Windows, with what the arcade games had. Beta 0.9.

A project made by fans, not for profit, with nothing to do with SNK or Nintendo. **Neither the game nor any part of its ROM is here**: the setup
makes the game on your PC out of the ROM and the BIOS that you dumped from your own cartridge and your own console.

## What it has

- The arcade's 320x224 in place of 240x160, with a camera of its own, up to the rate of your screen.
- Two players on one PC, with the second one joining at any moment.
- Four modes: ORIGINAL, as it was; ARCADE; MS6-MS7, with two weapons, Rush Blaster and each soldier's abilities; and CUSTOM, rule by rule.
- Content that the game had and never used: two levels under water, food for points, Hyakutaro and more.
- The Slug Mariner and the Slug Copter, the big weapons, and soldiers who get fat.
- A rewind, saving by itself, 43 achievements, high scores, screens for the 100 cards and the 100 prisoners, and controls to change.
- An editor of who comes out and where, in this repository (`editor.cmd`).

The arcade's sprites, sounds and the remastered music are add-ons that come apart. With none of them the game looks and sounds as on the GBA.

## To play

You need Windows 10 or 11 of 64 bits, the ROM of the **European** version (SHA-1 `0719aee29b0da365e7ad52bb0ae9545bcd377152`) and the GBA's BIOS
(SHA-1 `300c20df6731a33952ded8c436f7f186d25d3492`). Do not ask for them here.

1. Download `SlugExtraAdvance-Setup-0.9.0.zip` from the releases of this page, and the add-ons if you want them.
2. Extract it all to a folder, leave the add-ons' .zip files beside `Setup.exe`, and open it.
3. Choose your ROM and your BIOS, and press Install. It compiles the game on your PC, in one to several minutes.

An update finds the game that is there and takes seconds. Windows may warn that the program is not signed: `SHA256.txt`, in the release, says
whether what you downloaded is what was put up.

| | Keyboard | Xbox pad |
|---|---|---|
| Move | WASD | Pad or stick |
| Jump, fire, grenade | K, J, L | A, X, B |
| Change weapon | E | RB |
| Start | Enter or Escape | Start |

All of them can be changed in the options, CONTROLS.

## To report a bug

Press F9 as you see it and again once it is over, and write what happened. Then the launcher's `Report a bug` makes a small .zip with that moment,
with nothing of the ROM nor your name. Keep it: the project's Discord, where it goes, is **coming soon**.

## To build it

`CLAUDE.md` has how all of it works and how it is built, `CHANGELOG.md` each change and how it was checked, and `ROADMAP.md` what is left. In short,
`python -I tools/build.py`, with MSYS2's `g++` and SDL2, [GBARecomp](https://github.com/mstan/GBARecomp) at `c1a5fda` with the diffs of `patches/`
in `gbarecomp/`, and your ROM and BIOS in `rom/` and `bios/`. Some paths of the tools are still those of the PC it was made on, and the sheets
of sprites and the sounds that they read are not here.

## Credits and license

Metal Slug, its characters, art, music and sounds belong to SNK. [CREDITS.md](CREDITS.md) names whoever ripped or drew each sheet, the music's
authors and what was looked up: thank you all. The port is by **nahuelx32**, with the help of Claude, by Anthropic.

It runs on **GBARecomp**, by Matthew Stanley, under the
[PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0), and `patches/` are changes to it. The code of this
port is given under that same license: you can use it, change it and share it, but not for money. `src/third_party` has its own.
