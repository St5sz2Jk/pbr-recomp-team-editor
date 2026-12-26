// The player's own teams for the battle and rental passes, see teams.h.
#include "teams.h"
#include ".unsorted/8015D390.hpp"
#include ".unsorted/800559D4.hpp"
#include ".unsorted/800E4234.hpp"
#include ".unsorted/8038F1CC.hpp"
#include ".unsorted/80249D38.hpp"
#include "ds/pokemon.hpp"
#include <string.h>

extern u16 lbl_8041A98C[25]; // names of the natures

static Unk80058EA0_1FC sOriginals[TEAM_PASSES][TEAM_SIZE];
static bool sKnown[TEAM_PASSES];
static const u32 kIVs[6] = {MON_DATA_HP_IV, MON_DATA_ATK_IV, MON_DATA_DEF_IV, MON_DATA_SPEED_IV, MON_DATA_SPATK_IV, MON_DATA_SPDEF_IV};
static const u32 kEVs[6] = {MON_DATA_HP_EV, MON_DATA_ATK_EV, MON_DATA_DEF_EV, MON_DATA_SPEED_EV, MON_DATA_SPATK_EV, MON_DATA_SPDEF_EV};

static u32 value(BoxPokemon *mon, u32 what) { return BoxPokemon_GetValue(mon, what, NULL); }

// The tables begin with the pointer to their data
template <typename T> static int rows(const T &table) {
    const DataTableHeader *data = *reinterpret_cast<DataTableHeader *const *>(&table);
    return data ? data->rowCount : 0;
}

#ifdef TEAMS_MORE // a header with more species and forms than the disc has
#include TEAMS_MORE
#else
#define ALL_SPECIES rows(lbl_8063CE34.speciesData)
#define MORE_FORMS(species, forms, most, count)
#endif
enum { AFTER_FORMS = 504 };

int team_count(int what) {
    switch (what) {
        case TEAM_SPECIES: return ALL_SPECIES;
        case TEAM_MOVE:
        case TEAM_MOVE_ABOUT: return rows(lbl_8063CE34.moveData);
        case TEAM_ABILITY:
        case TEAM_ABILITY_ABOUT: return rows(lbl_8063CE34._20);
        case TEAM_ITEM: return rows(lbl_8063CE34.itemData);
        case TEAM_NATURE: return 25;
    }
    return 0;
}

static bool isSpecies(int n) { return n > 0 && n < team_count(TEAM_SPECIES) && (n < SPECIES_EGG || n >= AFTER_FORMS); } // from 494 on: eggs and the forms of Deoxys and Wormadam

static int write(u32 id, char *text, int size);

int team_text(int what, int number, char *text, int size) {
    *text = 0;
    if (number < 0 || number >= team_count(what)) return 0;
    u32 id = 0;
    switch (what) {
        case TEAM_SPECIES: if (isSpecies(number)) id = lbl_8063CE34.speciesData.fn_80391F94(number); break;
        case TEAM_MOVE: if (number) id = lbl_8063CE34.moveData.fn_80392D40(number); break;
        case TEAM_MOVE_ABOUT: if (number) id = lbl_8063CE34.moveData.fn_80392DA8(number); break;
        case TEAM_ABILITY: if (number) id = lbl_8063CE34._20.fn_8039038C(number); break;
        case TEAM_ABILITY_ABOUT: if (number) id = lbl_8063CE34._20.fn_803903C0(number); break;
        case TEAM_ITEM: if (number && lbl_8063CE34.itemData.fn_8038FD78(number)) id = lbl_8063CE34.itemData.fn_803900EC(number); break; // only those that do something when held
        case TEAM_NATURE: id = lbl_8041A98C[number]; break;
    }
    return write(id, text, size);
}

static int write(u32 id, char *text, int size) { // a sentence of the game as UTF-8
    *text = 0;
    const u16 *from = id ? fn_802502F4(id) : NULL;
    if (!from) return 0;
    char *to = text, *end = text + size - 4;
    for (; *from && to < end; from++) {
        u32 c = *from;
        if (c == 0xFFFF) { // a command
            c = *++from;
            if (c == 0xFFFF) break;
            if (c != 0xFFFE) continue;
            c = ' '; // a new line
        }
        const char *plain = c == 0x2019 ? "'" : c == 0x2642 ? " (M)" : c == 0x2640 ? " (F)" : NULL;
        if (plain) { while (*plain && to < end) *to++ = *plain++; }
        else if (c < 0x80) *to++ = c;
        else if (c < 0x800) { *to++ = 0xC0 | c >> 6; *to++ = 0x80 | (c & 63); }
        else { *to++ = 0xE0 | c >> 12; *to++ = 0x80 | (c >> 6 & 63); *to++ = 0x80 | (c & 63); }
    }
    *to = 0;
    return to > text;
}

extern "C" int snprintf(char *, unsigned long, const char *, ...);
static int formsOfDisc(int species) {
    const int n = species == SPECIES_UNOWN ? 28 : isSpecies(species) && species < rows(lbl_8063CE34._04) ? lbl_8063CE34._04.fn_80390950(species) : 1;
    return n < 1 || n > 28 ? 1 : n;
}
int team_forms(int species, int *forms, int most) {
    int count = 0;
    for (int i = 0, n = formsOfDisc(species); i < n && count < most; i++) forms[count++] = i;
    MORE_FORMS(species, forms, most, count)
    return count;
}
static bool hasForm(int species, int form) {
    int forms[40];
    for (int i = team_forms(species, forms, 40); i-- > 0;) if (forms[i] == form) return true;
    return false;
}
int team_form_text(int species, int form, char *text, int size) {
    static const char *const deoxys[] = {"Normal", "Attack", "Defense", "Speed"}, *const cloaks[] = {"Plant Cloak", "Sandy Cloak", "Trash Cloak"}, *const seas[] = {"West Sea", "East Sea"},
        *const sky[] = {"Overcast", "Sunshine"}, *const types[] = {"Normal", "Fighting", "Flying", "Poison", "Ground", "Rock", "Bug", "Ghost", "Steel", "???", "Fire", "Water", "Grass", "Electric", "Psychic", "Ice", "Dragon", "Dark"};
    int forms[40];
    if (team_forms(species, forms, 40) < 2) return 0;
    const char *name = form == 0 ? "Usual form" : NULL;
    if (form < 4 && species == SPECIES_DEOXYS) name = deoxys[form];
    else if (form < 3 && (species == SPECIES_BURMY || species == SPECIES_WORMADAM)) name = cloaks[form];
    else if (form < 2 && (species == SPECIES_SHELLOS || species == SPECIES_GASTRODON)) name = seas[form];
    else if (form < 2 && species == SPECIES_CHERRIM) name = sky[form];
    else if (form < 18 && species == SPECIES_ARCEUS) name = types[form];
    else if (species == SPECIES_UNOWN) { snprintf(text, size, "%c", form < 26 ? 'A' + form : form == 26 ? '!' : '?'); return 1; }
    if (!name) {
        const int row = Pokemon_GetFormNarcIndex(species, form);
        if (row != species && write(lbl_8063CE34.speciesData.fn_80391F94(row), text, size)) return 1;
        snprintf(text, size, "Form %d", form + 1);
        return 1;
    }
    snprintf(text, size, "%s", name);
    return 1;
}

void team_species(int species, int form, TeamSpecies *info) {
    memset(info, 0, sizeof(*info));
    Unk80391858 *row = isSpecies(species) ? lbl_8063CE34.speciesData.fn_80391858(Pokemon_GetFormNarcIndex(species, form)) : NULL;
    if (!row) return;
    for (int i = 0; i < 2; i++) { info->types[i] = row->types[i]; info->abilities[i] = row->abilities[i]; }
    const int base[6] = {row->baseHP, row->baseAttack, row->baseDefense, row->baseSpeed, row->baseSpAttack, row->baseSpDefense};
    memcpy(info->base, base, sizeof(base));
    info->female = row->genderRatio;
}

void team_move(int move, TeamMove *info) {
    memset(info, 0, sizeof(*info));
    Unk80392B04 *row = move > 0 && move < team_count(TEAM_MOVE) ? lbl_8063CE34.moveData.fn_80392B04(move) : NULL;
    if (!row) return;
    info->type = row->type; info->kind = row->moveClass; info->power = row->power; info->accuracy = row->accuracy; info->pp = row->pp;
}

static const u16 kMachines[100] = { // TM01 to TM92, HM01 to HM08
    264, 337, 352, 347, 46, 92, 258, 339, 331, 237, 241, 269, 58, 59, 63, 113, 182, 240, 202, 219, 218, 76, 231, 85, 87, 89, 216, 91, 94, 247, 280, 104, 115, 351,
    53, 188, 201, 126, 317, 332, 259, 263, 290, 156, 213, 168, 211, 285, 289, 315, 355, 411, 412, 206, 362, 374, 451, 203, 406, 409, 261, 318, 373, 153, 421, 371,
    278, 416, 397, 148, 444, 419, 86, 360, 14, 446, 244, 445, 399, 157, 404, 214, 363, 398, 138, 447, 207, 365, 369, 164, 430, 433, 15, 19, 57, 70, 432, 249, 127, 431};

static int before(int species) { // the Pokemon it evolves from, or 0
    static u16 sBefore[2048];
    static bool sMade;
    if (!sMade) {
        sMade = true;
        for (int i = 1; i < team_count(TEAM_SPECIES) && i < 2048; i++) {
            if (!isSpecies(i)) continue;
            for (int k = 0; i < rows(lbl_8063CE34._14) && k < 7; k++) {
                int next = lbl_8063CE34._14.fn_8039229C(i, k);
                if (isSpecies(next) && next < 2048 && next != i) sBefore[next] = i;
            }
        }
    }
    return species < 2048 ? sBefore[species] : 0;
}

int team_learns(int species, int form, int move) {
    if (move <= 0) return 0;
    for (int steps = 0; isSpecies(species) && steps < 4; species = before(species), steps++) {
        const int number = Pokemon_GetFormNarcIndex(species, form);
        if (number < rows(lbl_8063CE34.levelUpMoveData)) {
            for (int i = 0; i < 20; i++) if (lbl_8063CE34.levelUpMoveData.fn_80392878(number, i) == move) return 1;
        }
        Unk80391858 *row = lbl_8063CE34.speciesData.fn_80391858(number);
        for (int i = 0; i < 100; i++) if (kMachines[i] == move && row->tmLearnsetMasks[i >> 5] >> (i & 31) & 1) return 1;
    }
    return 0;
}

int team_ready(void) { return lbl_8047D604._00 != NULL && sKnown[0]; }
int team_owned(int pass) { return lbl_8047D604._00 != NULL && value(lbl_8047D604._00[RECORD_GROUP_1 + pass]._1fc[0].boxMon(), MON_DATA_SPECIES) != SPECIES_NONE; }

void team_original(int pass, int slot, TeamMon *t) {
    BoxPokemon *mon = sOriginals[pass][slot].boxMon();
    memset(t, 0, sizeof(*t));
    t->species = value(mon, MON_DATA_SPECIES); t->form = value(mon, MON_DATA_FORM); t->level = value(mon, MON_DATA_LEVEL);
    t->gender = BoxPokemon_GetGender(mon); t->shiny = BoxPokemon_IsShiny(mon); t->nature = BoxPokemon_GetNature(mon);
    t->ability = value(mon, MON_DATA_ABILITY); t->item = value(mon, MON_DATA_HELD_ITEM);
    for (int i = 0; i < 4; i++) t->moves[i] = value(mon, MON_DATA_MOVE1 + i);
    for (int i = 0; i < 6; i++) { t->iv[i] = value(mon, kIVs[i]); t->ev[i] = value(mon, kEVs[i]); }
}

// The number that decides nature, gender, letter and colors. The same team always gets the same one.
static u32 personality(const TeamMon &t, u32 trainer, int female) {
    const u32 other = (trainer >> 16 ^ trainer) & 0xFFFF;
    u32 seed = t.species * 2654435761u ^ t.nature;
    u32 any = 0;
    for (u32 i = 0; i < 2000000; i++) {
        seed = seed * 1103515245 + 12345;
        const u32 low = seed >> 16;
        seed = seed * 1103515245 + 12345;
        const u32 high = t.shiny ? (low ^ other ^ (seed >> 16 & 7)) & 0xFFFF : seed >> 16;
        const u32 p = high << 16 | low;
        if (p % 25 != (u32)t.nature || ((high ^ low ^ other) < 8) != (t.shiny != 0)) continue;
        if (female > 0 && female < 254 && ((p & 0xFF) < (u32)female) != (t.gender == GENDER_FEMALE)) continue;
        if (t.species == SPECIES_UNOWN && Pokemon_GetUnownLetterOf(p) != t.form) { any = p; continue; }
        return p;
    }
    return any;
}

static void set(Pokemon *mon, u32 what, u32 number) { Pokemon_SetValue(mon, what, &number); }
static int within(int v, int least, int most) { return v < least ? least : v > most ? most : v; }

// Returns false if the game does not have this Pokemon
static bool build(BoxPokemon *to, BoxPokemon *original, const TeamMon &t) {
    if (!isSpecies(t.species)) return false;
    static Pokemon mon;
    TeamSpecies info;
    TeamMon use = t;
    use.form = hasForm(t.species, t.form) ? t.form : 0;
    team_species(t.species, use.form, &info);
    use.nature = within(t.nature, 0, 24);
    const u32 trainer = value(original, MON_DATA_OT_ID);
    Pokemon_InitWith(&mon, t.species, within(t.level, 1, 100), 31, TRUE, personality(use, trainer, info.female), 1, trainer);
    set(&mon, MON_DATA_FORM, use.form);
    set(&mon, MON_DATA_ABILITY, t.ability > 0 && t.ability < team_count(TEAM_ABILITY) ? t.ability : info.abilities[0]);
    int count = 0;
    bool weakIfLiked = false;
    for (int i = 0; i < 4; i++) Pokemon_SetMoveSlot(&mon, MOVE_NONE, i);
    for (int i = 0; i < 4; i++) {
        TeamMove move;
        team_move(t.moves[i], &move);
        if (!move.pp) continue; // none
        weakIfLiked |= t.moves[i] == MOVE_FRUSTRATION;
        Pokemon_SetMoveSlot(&mon, t.moves[i], count++);
    }
    if (!count) Pokemon_SetMoveSlot(&mon, 33, 0); // Tackle
    set(&mon, MON_DATA_FRIENDSHIP, weakIfLiked ? 0 : 255);
    set(&mon, MON_DATA_HELD_ITEM, t.item > 0 && t.item < team_count(TEAM_ITEM) ? t.item : 0);
    int left = MAX_EVS_ALL_STATS;
    for (int i = 0; i < 6; i++) {
        const int ev = within(t.ev[i], 0, left < 252 ? left : 252);
        left -= ev;
        set(&mon, kIVs[i], within(t.iv[i], 0, 31));
        set(&mon, kEVs[i], ev);
    }
    Pokemon_CalcLevelAndStats(&mon);
    static const u32 kept[] = {MON_DATA_EGG_LOCATION, MON_DATA_MET_LOCATION, MON_DATA_MET_GAME, MON_DATA_MET_YEAR, MON_DATA_MET_MONTH, MON_DATA_MET_DAY, MON_DATA_POKEBALL};
    for (u32 i = 0; i < sizeof(kept) / sizeof(*kept); i++) set(&mon, kept[i], value(original, kept[i]));
    u16 name[TRAINER_NAME_LEN + 1];
    BoxPokemon_GetValue(original, MON_DATA_OT_NAME, name);
    Pokemon_SetValue(&mon, MON_DATA_OT_NAME, name);
    BoxPokemon_Copy(&mon.box, to);
    return true;
}

static int fill(int pass, Unk80058EA0_1FC *team) {
    int changed = 0;
    for (int i = 0; i < TEAM_SIZE; i++) {
        TeamMon own;
        team[i] = sOriginals[pass][i];
        if (pc_team_rental(pass) && pc_own_team(pass, i, &own)) changed |= build(team[i].boxMon(), sOriginals[pass][i].boxMon(), own);
    }
    return changed;
}

// --- battle passes: the records 0 to 5 of a save. The Pokemon that we make have a mark; the player's own ones are kept here and go back
// into the copy that is written to the save file, so a save never has one of ours. ours: the player has not made this pass, we have ---
enum { MADE = 9, SAVES = 4 };
static struct { bool known, ours[TEAM_PASSES]; Unk80058EA0_1FC mons[TEAM_PASSES][TEAM_SIZE]; } sKept[SAVES];
static int sSave;
static void *sRecords; // of the save in play

static void clearMade(Unk80058EA0 *records, int save) {
    for (int p = 0; p < TEAM_PASSES; p++) {
        bool made = false, real = false;
        for (int i = 0; i < TEAM_SIZE; i++) {
            Unk80058EA0_1FC *mon = &records[p]._1fc[i];
            if (mon->_8a_3_0 != MADE) {
                real |= mon->_8a_7;
                continue;
            }
            made = true;
            if (sKept[save].known) *mon = sKept[save].mons[p][i];
            else memset(mon, 0, sizeof(*mon));
        }
        if (made && !real && sKept[save].ours[p]) records[p]._545_4 = 0;
    }
}

static void fillBattlePass(int p) {
    Unk80058EA0 *record = &lbl_8047D604._00[p];
    bool any = false;
    for (int i = 0; i < TEAM_SIZE; i++) {
        TeamMon own;
        Unk80058EA0_1FC *mon = &record->_1fc[i];
        if (pc_team_rental(p) || !pc_own_team(p, i, &own)) continue;
        if (!build(mon->boxMon(), sOriginals[p][i].boxMon(), own)) continue;
        mon->_88 = -1;
        mon->_89 = -1;
        mon->_8a_7 = 1;
        mon->_8a_6 = mon->_8a_5 = mon->_8a_4 = 0;
        mon->_8a_3_0 = MADE;
        mon->_8b = 0;
        any = true;
    }
    if (any && !record->_545_4) { // the player has not made this pass yet: one with the trainer of the rental pass, who can be changed in the game
        const u8 current = lbl_8047D604._0c;
        fn_800E520C(p);
        fn_800E59D4(1, 0);
        fn_800E47C0(1);
        fn_800E5460(4, 1, p);
        fn_800E5460(5, 1, p);
        fn_800E520C(current);
        record->_000 = lbl_8047D604._00[RECORD_GROUP_1 + p]._000;
        sKept[sSave].ours[p] = true;
    }
}

void team_passes(int kind, void *records, int save) {
    Unk80058EA0 *passes = static_cast<Unk80058EA0 *>(records);
    if (save < 0 || save >= SAVES) return;
    clearMade(passes, save);
    if (kind != 0) return;
    for (int p = 0; p < TEAM_PASSES; p++) memcpy(sKept[save].mons[p], passes[p]._1fc, sizeof(sKept[save].mons[p]));
    memset(sKept[save].ours, 0, sizeof(sKept[save].ours));
    sKept[save].known = true;
    sSave = save;
    sRecords = records;
    for (int p = 0; p < TEAM_PASSES; p++) fillBattlePass(p);
}

void team_apply(int pass) {
    if (lbl_8047D604._00 && lbl_8047D604._00 != sRecords) team_passes(0, lbl_8047D604._00, fn_8015F748()); // a new game
    else if (lbl_8047D604._00) {
        for (int i = 0; i < TEAM_SIZE; i++) {
            Unk80058EA0_1FC *mon = &lbl_8047D604._00[pass]._1fc[i];
            if (mon->_8a_3_0 == MADE) *mon = sKept[sSave].mons[pass][i];
            else sKept[sSave].mons[pass][i] = *mon; // the player has put a real one there meanwhile
        }
        if (sKept[sSave].ours[pass]) { // it comes again below, if there is still a team for it
            lbl_8047D604._00[pass]._545_4 = 0;
            sKept[sSave].ours[pass] = false;
        }
        for (int i = 0; i < TEAM_SIZE; i++) if (lbl_8047D604._00[pass]._1fc[i]._8a_7) lbl_8047D604._00[pass]._545_4 = 1;
        fillBattlePass(pass);
    }
    if (sKnown[pass] && team_owned(pass)) fill(pass, lbl_8047D604._00[RECORD_GROUP_1 + pass]._1fc);
}

// The game has just made the team of a rental pass from its files
int team_made(int pass, void *made) {
    Unk80058EA0_1FC *team = static_cast<Unk80058EA0_1FC *>(made);
    if (pass < 0 || pass >= TEAM_PASSES) return 0;
    memcpy(sOriginals[pass], team, sizeof(sOriginals[pass]));
    sKnown[pass] = true;
    return fill(pass, team);
}
