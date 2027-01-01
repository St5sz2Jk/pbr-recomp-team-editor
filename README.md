# Team editor for pbr-recomp

A mod for [pbr-recomp](https://github.com/St5sz2Jk/pbr-recomp), the PC port of Pokémon Battle Revolution. It puts your own teams into your Battle Passes or the Rental Passes: any Pokémon with its form, level, nature, ability, item, moves, IVs and EVs, shiny or not. It also edits the Pokémon in the boxes of your save.

It contains no data of the game. You need pbr-recomp with your own disc.

## Install
1. Update pbr-recomp to the newest version and build it.
2. Download `team-editor.zip` from the [releases](https://github.com/St5sz2Jk/pbr-recomp-team-editor/releases) and unpack it into the folder `mods` of pbr-recomp, so that there is `mods/Team editor/mod.ini`.
3. Start the game, press F1, switch the mod on in the page Mods, and start the game again.

The download is for Linux and Windows (x86-64). Mods with program code can do whatever a program can, so only use those you trust. The whole source of this one is here.

## Use
### Teams
Load your save, press F1 and open the page Teams. Choose a pass, switch your team on, and edit its Pokémon. "Battle Pass" (the default) or "Rental Pass" says where the team goes: team 1 into the first pass of that kind, and so on. Changes count from the next battle on.

- The lists have a search field. Moves and abilities show the Pokémon's own first; take away the check mark to see all.
- Pokémon with other forms have a list for them, for example Deoxys, Wormadam or Unown.
- "Max IVs" above the IVs sets all six to 31, here and in the boxes.
- Beside the IVs stands which type and power Hidden Power has with them.
- With the Japanese version of the game, all names are in Japanese.
- Your saved passes stay as they are. The teams are in `teams.ini`, next to your settings, and the original Pokémon are put back before the game writes its save.

### Boxes
The page Boxes shows the 18 boxes of the Pokémon storage of your save. Change a Pokémon, put a new one into an empty place, give it a nickname, or remove it. Undo takes back the last change.

- This page changes your save, unlike the page Teams. A change stays once you save in the game; leave without saving and it is gone.
- Before the first change of each session, the save file is copied into the folder `before-box-changes` in your saves (`work/run/saves`). The ten latest copies are kept.
- What you do not change stays as it is, byte for byte, with ribbons, trainer and where it was met. Eggs stay as they are.
- The game opens the storage and the Custom Passes only after Pokémon were copied from a DS game. If your save never had that, the first new Pokémon marks it as linked, with your trainer's name.
- Copying Pokémon from a DS game later replaces all the boxes.

### Unlock
Each button asks first, copies the save file as for the boxes, and changes your save once you save in the game:

- **Get everything in the shop**: all clothes and gear, also those that are rewards.
- **Unlock storage and Custom Passes**: as if Pokémon had been copied from a DS game.
- **Unlock all colosseums**: every colosseum counts as won once, because most let you choose the battle style only then. A check mark says whether that includes what comes after the credits: some colosseums then have their later, harder battles in place of the first ones, and the ending will not play.
- **Skip the receptionist's tutorials**: the welcome and the explanations of the main menu.
- **Unlock everything**: all of these, and all Battle Passes and Rental Passes.

Other records and most titles still have to be earned.

## Build
Build pbr-recomp first, then `bash build.sh PATH_TO_PBR_RECOMP`. It also installs the mod there. `teams.cpp` is the page of the menu, `team_builder.cpp` makes the Pokémon with the game's own functions. Both use only the C++ standard library and [Dear ImGui](https://github.com/ocornut/imgui) (MIT license), which is built in. The mod is built for Linux, for Windows, or for both at once, whichever pbr-recomp is built in that folder.

Not affiliated with Nintendo, The Pokémon Company or Genius Sonority.
