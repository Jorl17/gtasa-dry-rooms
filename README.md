# Dry Rooms

Stops the rain and the puddles inside rooms that are part of the map, such as the interiors of [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) and [Walk-in Rooms](https://github.com/Jorl17/gtasa-walk-in-rooms), when you play with [SA Proper Shaders](https://www.patreon.com/djjr).

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [SA Proper Shaders](https://www.patreon.com/djjr) 12-26 by Junior_Djjr and Jéssica Natália.
- [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) 1.0.8.2, the build of 22 December 2026. [Walk-in Rooms](https://github.com/Jorl17/gtasa-walk-in-rooms) are optional.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.DryRooms.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Dry Rooms`, and copy `AppRecipes.DryRooms.asi` into it. The folder must be directly in `modloader`. We look for the rooms in two files next to it, `modloader/OSA/OSAScripts.ini` and `modloader/App Recipes Walk-in Rooms/OSAAddon.ini`, so the folders of these mods must have exactly these names.
4. Start the game. Then open `AppRecipes.DryRooms.log`, which is in the same folder. A line that starts with `1.0.0 on` and ends with the number of rooms means that the add-on works. When the number is 0, the rooms were not found, see step 3.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## How it works

**The problem.** [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) switches off the rain of the game while the player is in one of these rooms. The rain and the puddles of [Proper Shaders](https://www.patreon.com/djjr) are drawn separately. They are left out only in the zones without rain on the map, and a room that a mod adds has no such zone.

**The fix.** We read the position of each room from the `[Indoor.]` sections of the two settings files and add zones without rain for the rooms. There is space for 1300 zones in the game, which is too few for all rooms. So we use 8 places at the end of the list for the rooms closest to the camera, and choose again when the camera has moved 4 metres. When the list of the map is already full, we change nothing, and it rains in the rooms.

The zones have whole metres, so they can be up to about 1.5 m larger than a room.

### Addresses in gta_sa.exe 1.0 US

We read, call or change these addresses:

| Address | Name in the source | What it is |
|---|---|---|
| `0x53E981` | `GAME_PROCESS_CALL` | in Idle: call CGame::Process |
| `0xB6F9CC` | `CAMERA` | the position of the camera |
| `0xC81F50` | `ZONES` | CCullZones::aAttributeZones, the zones of the map |
| `0xC87AC8` | `ZONE_COUNT` | the number of these zones |

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

The test looks up points inside and outside of several rooms. For this you need the settings file of your own [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) and the `OSAAddon.ini` of a package of [Walk-in Rooms](https://github.com/Jorl17/gtasa-walk-in-rooms). Neither file is in this repository:

    test_dry_rooms.exe <OSAScripts.ini> <OSAAddon.ini>

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
