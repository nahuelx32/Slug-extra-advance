SLUG EXTRA ADVANCE (beta)
=========================

Metal Slug Advance on PC, with what the arcade games had. A project made by fans, not for profit. It does not bring the
game: it makes it on your PC out of the ROM and the BIOS that you dumped from your own cartridge and your own console.


HOW TO INSTALL IT

1. Extract the whole .zip to a folder. Do not open Setup.exe from inside the .zip.
2. Open Setup.exe and choose:
   - the ROM of Metal Slug Advance, the European version (.gba, or a .zip that has it);
   - the Game Boy Advance's BIOS (gba_bios.bin, 16 KB);
   - the folder to install it in;
   - the .zip files of the pictures and sounds and of the music, which come apart. They can be added later too.
3. Press Install. It takes from one to several minutes, by the PC, which you can go on using meanwhile.

Once it is done, the setup's folder can be deleted.


TO UPDATE IT

Download the new version of this setup, extract it and open it. It finds the game that is already there, with its ROM and
its BIOS, so there is nothing to choose: press Update. What was compiled the first time is used again, so it takes
seconds, unless the new version changed that part. Your saves, your settings and the add-ons stay. An add-on needs to be
downloaded again only if there is a new version of it.


TO REPORT A BUG

While you play, press F9 as you see something wrong, and press it again once it is over: the game asks what happened, and
the 10 seconds before are kept too. Then, in the launcher, "Report a bug" makes a small .zip out of it and shows it to
you. Keep it: it goes to the project's Discord, which is coming soon. If the game closes by itself, the launcher offers to
report that.

The .zip has the game at that moment, the buttons pressed, your settings, the game's log, and which Windows, screen,
graphics card, processors and memory the PC has. It has nothing of the ROM or the BIOS, and your user's name is taken out.
In the options, CONTROLS, Bug report, F9 can be changed, and a pad's button added.


IF WINDOWS SHOWS A WARNING

This program is not signed: a certificate costs money every year, and this is not sold. So Windows says "Windows
protected your PC". If you downloaded it from where its author puts it up, press "More info" and "Run anyway". If
somebody else gave it to you, better download it from there.


WHAT IT DOES, STEP BY STEP

1. It checks that the files of the folder "kit" are the original ones. If somebody changed one, it refuses to go on.
2. It reads your ROM and takes the game's code out of it, turned into C++.
3. It compiles that with the compiler in "kit\cc" (GCC, the one that thousands of free programs use).
4. It joins it with what the port adds, which comes already compiled in "kit\port".
5. It tries that the game starts, with nothing shown.
6. It copies the game to the folder you chose and deletes the folder it worked in.

It asks for no administrator's rights, sends nothing anywhere, leaves Windows' registry alone and leaves nothing
running. What comes out of your ROM stays on your PC: do not share it.


THE ADD-ONS

With nothing more, the game looks and sounds as on the Game Boy Advance. The pictures, the sounds and the music come
apart, in a .zip each. They are added from the game's window, with "Add a .zip…", or by leaving them beside Setup.exe
before installing. Only pictures, sounds and texts are taken, never programs.


TO REMOVE IT

Delete the folder where you installed it, and the shortcut on the desktop. Your saves are in the folder "saves".


LICENSES

They are in the folder "licenses", with the list of the programs that come with it and where the code of each one is.
Metal Slug belongs to SNK. This project has nothing to do with SNK or Nintendo.
