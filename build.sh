#!/bin/bash
# build.sh [PORT]: builds the mod with the folder of pbr-recomp (default: ../pbr-recomp; build the game there first) and puts it into the
# mods folder of the game: for Linux, for Windows, or for both, whichever game is built there. MODS=folder:folder: other places for it
set -e; H=$(readlink -f "$(dirname "$0")"); P=$(readlink -f "${1:-$H/../pbr-recomp}")
GAME_FLAGS=$BUILDER PAGE_FLAGS=$PAGE bash "$P/tools/build-mod.sh" "$H" "Team editor" team_builder.cpp teams.cpp
