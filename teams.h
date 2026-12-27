// The player's own teams, each in a battle pass or a rental pass of the same number. The page "Teams" of the menu (teams.cpp) edits them and keeps them in
// teams.ini; team_builder.cpp makes Pokemon of them. Plain C types only: both sides use this file.
#pragma once
enum { TEAM_PASSES = 6, TEAM_SIZE = 6 };
enum TeamText { TEAM_SPECIES, TEAM_MOVE, TEAM_ABILITY, TEAM_ITEM, TEAM_NATURE, TEAM_MOVE_ABOUT, TEAM_ABILITY_ABOUT };
struct TeamMon {
  int species, form, level, gender, shiny, nature, ability, item; // gender: 0 male, 1 female, 2 none
  int moves[4];
  int iv[6], ev[6];                                               // HP, attack, defense, speed, special attack, special defense
};
struct TeamSpecies { int types[2], abilities[2], base[6], female; }; // female: how many of 255, 254 = all, 255 = no gender
struct TeamMove { int type, kind, power, accuracy, pp; };         // kind: 0 physical, 1 special, 2 status
enum { UNLOCK_SHOP = 1, UNLOCK_STORAGE = 2, UNLOCK_COLOSSEUMS = 4, UNLOCK_TUTORIALS = 8, UNLOCK_PASSES = 16, UNLOCK_ALL = 31 };
extern "C" {
// in teams.cpp
int pc_own_team(int pass, int slot, TeamMon* mon);  // 0 = the pass keeps the game's Pokemon
int pc_team_rental(int pass);                       // where the team goes: 1 = the rental pass, 0 = the battle pass
// in team_builder.cpp
int team_made(int pass, void* team);                 // the game calls it, see mod_api.h
int team_ready(void);                               // whether a save is loaded
int team_owned(int pass);                           // whether the player has got this pass yet
void team_original(int pass, int slot, TeamMon* mon);
void team_passes(int kind, void* records, int saveSlot); // the same for the battle passes
void team_apply(int pass);                          // puts the team into the pass
int team_count(int what);                           // of a TeamText: one more than the last number
int team_text(int what, int number, char* text, int size); // UTF-8; 0 = there is none, for example an egg
void team_species(int species, int form, TeamSpecies* info);
int team_forms(int species, int* forms, int most);  // the numbers of the forms to choose from, 0 first; returns how many
int team_form_text(int species, int form, char* text, int size); // UTF-8; 0 = it has no other forms
void team_move(int move, TeamMove* info);
int team_learns(int species, int form, int move);             // by itself, as an earlier evolution or from a machine
// The Pokemon storage of the save in play: boxes from 0 on with 30 places. A change is in the save file once the game saves.
enum { BOX_PLACES = 30 };
enum BoxPlace { BOX_EMPTY, BOX_MON, BOX_EGG, BOX_STRANGE };                  // strange: not to be read or not in this game, so it stays as it is
int box_count(void);
int box_name(int box, char* text, int size);                                 // UTF-8; 0 = it has none
int box_read(int box, int place, TeamMon* mon);                              // returns a BoxPlace; the moves stand at the front
int box_nickname(int box, int place, char* text, int size);                  // UTF-8; 0 = it has none
void box_owner(int box, int place, char* text, int size);                    // its original trainer
int box_write(int box, int place, const TeamMon* mon, const char* nickname); // what is the same stays; a new one if the place is empty. 0 = not possible
void box_remove(int box, int place);
int save_unlock(int what, int ending);                                       // what: UNLOCK_ values together. ending: also what comes after the credits, with the colosseums. 0 = not possible
int box_take_back(void);                                                     // the last change of a place; 0 = there is none
}
