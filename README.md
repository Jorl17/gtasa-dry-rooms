# Dry Rooms

No rain and no puddles inside rooms that are part of the map.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [SA Proper Shaders](https://www.patreon.com/djjr) 12-26 by Junior_Djjr and Jéssica Natália.
- [Open San Andreas (OSA)](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) 1.0.8.2, the build of 22 December 2026, or another mod with `[Indoor.Name]` sections.

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file into a new folder in `modloader`, for example `modloader/Dry Rooms/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the file again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## How it works

AppRecipes.DryRooms.asi 1.0.0: no rain and no puddles in rooms that are part of the map, in GTA San Andreas 1.0 US with Proper Shaders.

Open San Andreas knows its rooms and those of other mods from [Indoor.Name] sections, with a Box and sometimes a Rotation around the middle
of the box. While the player is in one, it switches off the rain of the game. Proper Shaders draws rain and puddles itself, everywhere except
in the map's zones without rain (attribute zones with the flag 8). A room has no such zone, so it rains there.

The game has space for LIMIT zones, too few for every room. So we take SLOTS places at the end of the list, and keep the closest rooms in
them. We look again when the camera has moved STEP metres. The zones have whole metres, so they reach up to about 1.5 m past a room.

## Build

`sh build.sh`, with the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686) in `PATH`.

Tests: `test_dry_rooms.c`. The comment at the top of each one says how to run it.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
