# Mods on the Mac

How to add mods for Test Drive Unlimited 2 to the Mac version. You need no programming, only the Finder and TextEdit.

A mod never changes your game. You put its files in a folder of their own, and the game looks there first. Take the
files away and everything is as before. **Never copy mod files into the Steam folder.**

## Where the folder is

    ~/Library/Application Support/OpenTDU2/OpenTDU2/mods

The game makes the folder the first time it starts. To open it: in the Finder choose *Go > Go to Folder...*, paste the
line above and press Return. (The `Library` folder is normally hidden; this way you get there anyway.)

If you start the game with `-userdata <folder>`, the folder is `<folder>/mods` instead.

## Installing a mod

1. Download the mod and double-click the zip in the Finder. For `.rar` and `.7z` you need an unpacking app.
2. Look for a folder called `Euro` inside. Move the folder that **contains** `Euro` into `mods`.
3. Start the game again. Mods are only read when the game starts.

It should look like this:

    mods/
      My red Ferrari/
        Euro/Bnk/Vehicules/High/california.bnk

The mod may also lie directly in `mods` (`mods/Euro/Bnk/...`), and up to two folders deeper than in the example.
Upper and lower case do not matter.

**The mod is only a `.bnk` file, without folders?** Then you have to make the folders yourself. The mod's page usually
says where the file belongs. The most common places:

| What | Where |
|---|---|
| A car (body, textures) | `Euro/Bnk/Vehicules/High/` |
| A car's interior | `Euro/Bnk/Vehicules/Interiors/` |
| Rims | `Euro/Bnk/Vehicules/Rim/` |
| Engine sound | `Euro/Bnk/Sound/Vehicles/` |
| Car data: power, weight, top speed, prices | `Euro/Bnk/Database/db_data.cpr` |
| Texts in English | `Euro/Bnk/Database/db_us.cpr` |
| Menus and the driving display | `Euro/Bnk/FrontEnd/HiRes/` |

**Two mods with the same file:** only one of them can be used. The order is: files directly in `mods/Euro`, then the
mod folders by name (A before B), then the packages (see below). Many car mods bring their own `db_data.cpr`, which
holds the data of *all* cars, so two such mods cannot be used together in full.

## Switching a mod off

Move its folder out of `mods` and start the game again.

If you often switch, use *packages*: put the mod's folder in `mods/packages/`, and write its name on a line of its own
in `mods/enabled.txt`. Only packages named there are used; the first line wins when two have the same file. A `#`
first on a line switches that package off.

    My red Ferrari
    # Louder engines

In TextEdit, choose *Format > Make Plain Text* before you save, otherwise the file cannot be read.

To start the game once without any mods at all, add `-nomods` to the start command.

## Seeing in the log that a mod is used

The game writes `opentdu2.log` in the folder it was started from (the same lines are shown in the Terminal). Open it
and search for `Mod`:

| Line | Meaning |
|---|---|
| `Mods in '...': 1 file(s) replace one of the game's, 0 new` | The mod was found. |
| `Mod file '...' is new: the game has no file of that name` | Fine for new songs and the like. For a car or a texture the name or the folder is probably wrong. |
| `Mod overlay: '...' -> '...'` | The game has just read this file from the mod. |
| `Mod file '...' is not used: ...` | Something is wrong with the file; the reason follows. The game uses its own file instead. |
| `Bank '...' holds the model '458_italia', used as 'california'` | Fine: the mod shows another car in this car's place. |
| `Mod package '...' is not enabled` | Its name is not in `enabled.txt`. |

## Your own music

Radio songs need no mod. Make a folder in `Music/OpenTDU2` in your home folder; its name becomes the name of a radio
station and the music files in it (mp3, ogg, opus, flac, wav) its songs. A picture called `logo.png` is shown as the
station's logo.

## What does not work

- **Mods that change the program**: `.exe`, `.dll`, `.asi`, trainers and Cheat Engine tables (`.ct`). They patch the
  Windows program, and the Mac version is another program.
- **Installers** (`setup.exe`) and mod managers. If the installer only unpacks files, unpack it on a PC and copy the
  `Euro` folder over.
- **Save games from the original game.** The Mac version has its own.
- **Files from the Xbox 360 or PlayStation 3 version.**
- **Online mods.** The Mac version has no online play.
- **Changes to what is not rebuilt yet.** The mod's file is read, but a part of the game that is missing cannot show it.

The game should not crash on a mod file that is empty, cut off or cannot be read: it says so in the log and uses its own
file. (For music and radio songs there is no replacement: a broken one is silent.) But a file with only a few wrong
numbers in it is used, and can look strange. If something is wrong after installing a mod,
start once with `-nomods`; if that helps, take the mods out one at a time.
