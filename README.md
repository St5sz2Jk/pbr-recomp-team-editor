# Team editor for pbr-recomp

A mod for [pbr-recomp](https://github.com/St5sz2Jk/pbr-recomp), the PC port of Pokémon Battle Revolution. It puts your own teams into your Battle Passes or the Rental Passes: any Pokémon with its form, level, nature, ability, item, moves, IVs and EVs, shiny or not.

It contains no data of the game. You need pbr-recomp with your own disc.

## Install
1. Update pbr-recomp to the newest version and build it.
2. Download `team-editor.zip` from the [releases](https://github.com/St5sz2Jk/pbr-recomp-team-editor/releases) and unpack it into the folder `mods` of pbr-recomp, so that there is `mods/Team editor/mod.ini`.
3. Start the game, press F1, switch the mod on in the page Mods, and start the game again.

The download is for Linux (x86-64). Mods with program code can do whatever a program can, so only use those you trust. The whole source of this one is here.

## Use
Load your save, press F1 and open the page Teams. Choose a pass, switch your team on, and edit its Pokémon. "Battle Pass" (the default) or "Rental Pass" says where the team goes: team 1 into the first pass of that kind, and so on. Changes count from the next battle on.

- The lists have a search field. Moves and abilities show the Pokémon's own first; take away the check mark to see all.
- Pokémon with other forms have a list for them, for example Deoxys, Wormadam or Unown.
- Your saved passes stay as they are. The teams are in `teams.ini`, next to your settings, and the original Pokémon are put back before the game writes its save.

## Build
Build pbr-recomp first, then `bash build.sh PATH_TO_PBR_RECOMP`. It also installs the mod there. `teams.cpp` is the page of the menu, `team_builder.cpp` makes the Pokémon with the game's own functions. Both use only the C++ standard library and [Dear ImGui](https://github.com/ocornut/imgui) (MIT license), which is built in. Other systems need their own build, `code/windows-x86_64.dll` for example; nobody has made one yet.

Not affiliated with Nintendo, The Pokémon Company or Genius Sonority.
