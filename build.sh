#!/bin/sh
# Builds AppRecipes.DryRooms.asi and its test. The compilers of llvm-mingw must be in PATH.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-clang -O2 -Wall -Wextra -Werror -shared -static -s -o AppRecipes.DryRooms.asi dry_rooms.c
i686-w64-mingw32-clang -O1 -Wall -Wextra -Wno-unused-function -static -o test_dry_rooms.exe test_dry_rooms.c
