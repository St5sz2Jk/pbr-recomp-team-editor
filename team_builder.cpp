// The player's own teams for the battle and rental passes, see teams.h.
#include "teams.h"
#include ".unsorted/8015D390.hpp"
#include ".unsorted/800559D4.hpp"
#include ".unsorted/800E4234.hpp"
#include ".unsorted/8038F1CC.hpp"
#include ".unsorted/80249D38.hpp"
#include ".unsorted/80131CF0.hpp"
#include ".unsorted/80162784.hpp"
#include ".unsorted/80176EB4.hpp"
#include "ds/convert_save.hpp"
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
    const int written = write(id, text, size);
    if (char *rest = what == TEAM_NATURE ? strstr(text, "\u306a\u3000\u305b\u3044\u304b\u304f") : NULL) *rest = 0; // Japanese: only the word itself
    return written;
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

extern "C" int snprintf(char *, __SIZE_TYPE__, const char *, ...);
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
    const int number = isSpecies(species) ? Pokemon_GetFormNarcIndex(species, form) : 0;
    Unk80391858 *row = number ? lbl_8063CE34.speciesData.fn_80391858(number) : NULL;
    if (!row) return;
    for (int i = 0; i < 2; i++) { info->types[i] = row->types[i]; info->abilities[i] = i ? lbl_8063CE34.speciesData.fn_80391DB8(number) : lbl_8063CE34.speciesData.fn_80391D84(number); }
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

// The number that decides nature, gender, letter and colors. The same team always gets the same one; salt: for others of the same kind
static u32 personality(const TeamMon &t, u32 trainer, int female, u32 salt) {
    const u32 other = (trainer >> 16 ^ trainer) & 0xFFFF;
    u32 seed = t.species * 2654435761u ^ t.nature ^ salt * 0x9E3779B1u;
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
static bool build(BoxPokemon *to, BoxPokemon *original, const TeamMon &t, u32 salt = 0) {
    char known[64];
    if (!team_text(TEAM_SPECIES, t.species, known, sizeof(known))) return false;
    static Pokemon mon;
    TeamSpecies info;
    TeamMon use = t;
    use.form = hasForm(t.species, t.form) ? t.form : 0;
    team_species(t.species, use.form, &info);
    use.nature = within(t.nature, 0, 24);
    const u32 trainer = value(original, MON_DATA_OT_ID);
    Pokemon_InitWith(&mon, t.species, within(t.level, 1, 100), 31, TRUE, personality(use, trainer, info.female, salt), 1, trainer);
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

// --- the storage ---
static u32 sCount; // of the Pokemon made for the boxes, so that no two are the same
static struct { Unk8015F6E0 *save; int box, place; Unk80058EA0_1FC_00 mon; } sBefore; // the last change
static Unk8015F6E0 *save() { return lbl_8047D604._00 ? fn_8015F6E0() : NULL; }
static BoxPokemon *boxMon(int box, int place) {
    return save() && box >= 0 && box < MAX_PC_BOXES && place >= 0 && place < BOX_PLACES ? save()->_005f8[box * BOX_PLACES + place].boxMon() : NULL;
}
static void set(BoxPokemon *mon, u32 what, u32 number) { BoxPokemon_SetValue(mon, what, &number); }

static int dsText(const u16 *from, char *text, int size) { // a text with the characters of the DS as UTF-8
    u16 wide[64];
    fn_80177080(wide, from, 64);
    char *to = text, *end = text + size - 4;
    for (int i = 0; i < 64 && wide[i] && wide[i] != 0xFFFF && to < end; i++) {
        const u32 c = wide[i];
        if (c < 0x80) *to++ = c;
        else if (c < 0x800) { *to++ = 0xC0 | c >> 6; *to++ = 0x80 | (c & 63); }
        else { *to++ = 0xE0 | c >> 12; *to++ = 0x80 | (c >> 6 & 63); *to++ = 0x80 | (c & 63); }
    }
    *to = 0;
    return to > text;
}
static void toDs(const u16 *wide, u16 *to, int length) { // at most length characters, and the end
    u16 part[32];
    int n = 0;
    for (; n < length && wide[n] && wide[n] != 0xFFFF; n++) part[n] = wide[n];
    part[n] = 0;
    fn_80176EB4(to, part, length + 1);
}

int box_count(void) { return save() ? MAX_PC_BOXES : 0; }
int box_name(int box, char *text, int size) {
    *text = 0;
    if (!save() || box < 0 || box >= MAX_PC_BOXES) return 0;
    const u16 *name = save()->_582f4[box]; // this one is in Unicode already
    char *to = text;
    for (int i = 0; i < PC_BOX_NAME_LEN && name[i] && name[i] != 0xFFFF && to < text + size - 4; i++) {
        const u32 c = name[i];
        if (c < 0x80) *to++ = c;
        else if (c < 0x800) { *to++ = 0xC0 | c >> 6; *to++ = 0x80 | (c & 63); }
        else { *to++ = 0xE0 | c >> 12; *to++ = 0x80 | (c >> 6 & 63); *to++ = 0x80 | (c & 63); }
    }
    *to = 0;
    return to > text;
}

static void readMon(BoxPokemon *mon, TeamMon *t) {
    memset(t, 0, sizeof(*t));
    t->species = value(mon, MON_DATA_SPECIES); t->form = value(mon, MON_DATA_FORM); t->level = value(mon, MON_DATA_LEVEL);
    if (t->species == SPECIES_UNOWN) t->form = Pokemon_GetUnownLetterOf(value(mon, MON_DATA_PERSONALITY));
    t->gender = BoxPokemon_GetGender(mon); t->shiny = BoxPokemon_IsShiny(mon) != 0; t->nature = BoxPokemon_GetNature(mon);
    t->ability = value(mon, MON_DATA_ABILITY); t->item = value(mon, MON_DATA_HELD_ITEM);
    for (int i = 0, n = 0; i < 4; i++) if (const int move = value(mon, MON_DATA_MOVE1 + i)) t->moves[n++] = move;
    for (int i = 0; i < 6; i++) { t->iv[i] = value(mon, kIVs[i]); t->ev[i] = value(mon, kEVs[i]); }
}

static bool isEmpty(const BoxPokemon *mon) {
    const u8 *b = reinterpret_cast<const u8 *>(mon);
    for (u32 i = 0; i < sizeof(Unk80058EA0_1FC_00); i++) if (b[i]) return false;
    return true;
}
int box_read(int box, int place, TeamMon *t) {
    BoxPokemon *mon = boxMon(box, place);
    memset(t, 0, sizeof(*t));
    if (!mon || isEmpty(mon)) return BOX_EMPTY;
    const int species = value(mon, MON_DATA_SPECIES);
    if (value(mon, MON_DATA_CHECKSUM_FAILED)) return BOX_STRANGE;
    if (!species) return BOX_EMPTY;
    if (value(mon, MON_DATA_SANITY_IS_EGG)) return BOX_EGG;
    if (!isSpecies(species)) return BOX_STRANGE;
    readMon(mon, t);
    return BOX_MON;
}

int box_nickname(int box, int place, char *text, int size) {
    BoxPokemon *mon = boxMon(box, place);
    *text = 0;
    if (!mon || !value(mon, MON_DATA_SPECIES) || !value(mon, MON_DATA_HAS_NICKNAME)) return 0;
    u16 name[32];
    BoxPokemon_GetValue(mon, MON_DATA_NICKNAME, name);
    return dsText(name, text, size);
}
void box_owner(int box, int place, char *text, int size) {
    BoxPokemon *mon = boxMon(box, place);
    *text = 0;
    if (!mon || !value(mon, MON_DATA_SPECIES)) return;
    u16 name[32];
    BoxPokemon_GetValue(mon, MON_DATA_OT_NAME, name);
    dsText(name, text, size);
}

static void setNickname(BoxPokemon *mon, const char *text) { // empty: the name of the species
    u16 wide[MON_NAME_LEN + 1], name[MON_NAME_LEN + 2];
    int n = 0;
    for (const u8 *c = reinterpret_cast<const u8 *>(text); *c && n < MON_NAME_LEN;) {
        u32 u = *c++;
        if (u >= 0xE0 && c[0] && c[1]) { u = (u & 15) << 12 | (c[0] & 63) << 6 | (c[1] & 63); c += 2; }
        else if (u >= 0xC0 && c[0]) { u = (u & 31) << 6 | (c[0] & 63); c++; }
        wide[n++] = u;
    }
    wide[n] = 0;
    if (!n) { fn_80057450(mon); set(mon, MON_DATA_HAS_NICKNAME, 0); return; }
    toDs(wide, name, MON_NAME_LEN);
    BoxPokemon_SetValue(mon, MON_DATA_NICKNAME, name);
    set(mon, MON_DATA_HAS_NICKNAME, 1);
}

// A battle pass has a copy of its Pokemon: give it the changed one too. now = NULL: it is in no box any more
static void changePasses(int box, int place, BoxPokemon *before, BoxPokemon *now) {
    const u32 number = value(before, MON_DATA_PERSONALITY), trainer = value(before, MON_DATA_OT_ID);
    for (int k = 0; k < 2 * TEAM_PASSES * TEAM_SIZE; k++) {
        const int p = k / TEAM_SIZE % TEAM_PASSES, i = k % TEAM_SIZE;
        if (k >= TEAM_PASSES * TEAM_SIZE && !sKept[sSave].known) break;
        Unk80058EA0_1FC *mon = k < TEAM_PASSES * TEAM_SIZE ? &lbl_8047D604._00[p]._1fc[i] : &sKept[sSave].mons[p][i];
        if (mon->_8a_3_0 == MADE || !mon->_8a_7 || mon->_88 != box + 1 || mon->_89 != place) continue;
        if (value(mon->boxMon(), MON_DATA_PERSONALITY) != number || value(mon->boxMon(), MON_DATA_OT_ID) != trainer) continue;
        if (now) BoxPokemon_Copy(now, mon->boxMon());
        else mon->_88 = mon->_89 = -1;
    }
}

enum { LINKED_TRAINER = 9, LINKED_GAME = 0x19B }; // variables of the save: the trainer of the DS game that the storage is from. 0 = none, then the game does not open the boxes
static u32 linked() { // the number of that trainer; if there is none, the player becomes it
    u32 id = fn_80162A90(LINKED_TRAINER);
    if (!id) {
        const u16 *own = save()->_00010._00;
        id = 2166136261u;
        for (int i = 0; i < 16 && own[i]; i++) id = (id ^ own[i]) * 16777619u;
        if (!id) id = 1;
        fn_80162940(LINKED_TRAINER, id, TRUE);
        if (!fn_80162A90(LINKED_GAME)) fn_80162940(LINKED_GAME, 1, TRUE);
        for (int i = 0; i < MAX_PC_BOXES; i++) { // the DS game would have named them
            char text[16];
            if (save()->_582f4[i][0]) continue;
            snprintf(text, sizeof(text), "BOX %d", i + 1);
            for (int k = 0; k < 16 && (k == 0 || text[k - 1]); k++) save()->_582f4[i][k] = text[k];
        }
        if (!save()->_585c4[0]) for (int i = 0; i < TRAINER_NAME_LEN; i++) save()->_585c4[i] = own[i];
    }
    return id;
}
static void owner(BoxPokemon *mon) { // the trainer of a new one: the player
    u16 name[TRAINER_NAME_LEN + 2];
    const u32 id = linked();
    const u16 *own = save()->_585c4[0] ? save()->_585c4 : save()->_00010._00;
    toDs(own, name, TRAINER_NAME_LEN);
    set(mon, MON_DATA_OT_ID, id);
    if (own[0]) BoxPokemon_SetValue(mon, MON_DATA_OT_NAME, name);
}

static void sameAs(BoxPokemon *to, BoxPokemon *from) { // after building one anew: what the page does not show
    static const u8 parts[][2] = {{MON_DATA_FRIENDSHIP, MON_DATA_FRIENDSHIP}, {MON_DATA_MARKINGS, MON_DATA_LANGUAGE}, {MON_DATA_COOL, MON_DATA_UNUSED_RIBBON_53},
        {MON_DATA_COOL_RIBBON, MON_DATA_FATEFUL_ENCOUNTER}, {MON_DATA_MET_GAME, MON_DATA_UNUSED_RIBBON_142}, {MON_DATA_EGG_YEAR, MON_DATA_MET_TERRAIN}};
    for (u32 k = 0; k < sizeof(parts) / sizeof(*parts); k++) for (u32 what = parts[k][0]; what <= parts[k][1]; what++) set(to, what, value(from, what));
    for (int i = 0; i < 4; i++) for (int k = 0; k < 4; k++) {
        const u32 move = value(to, MON_DATA_MOVE1 + i);
        if (move && value(from, MON_DATA_MOVE1 + k) == move) set(to, MON_DATA_MOVE1_PP_UPS + i, value(from, MON_DATA_MOVE1_PP_UPS + k));
    }
    fn_8005732C(to); // all PP, as after a copy from a DS game
}

int box_write(int box, int place, const TeamMon *t, const char *nickname) {
    BoxPokemon *mon = boxMon(box, place);
    TeamMon old;
    if (!mon || !isSpecies(t->species)) return 0;
    const int what = box_read(box, place, &old);
    if (what != BOX_MON && what != BOX_EMPTY) return 0;
    Unk80058EA0_1FC_00 now;
    TeamSpecies info;
    team_species(t->species, t->form, &info);
    const bool unown = t->species == SPECIES_UNOWN;
    bool anew = what == BOX_EMPTY || t->species != old.species || t->nature != old.nature || (t->shiny != 0) != (old.shiny != 0) || (unown && t->form != old.form);
    if (info.female > 0 && info.female < 254 && t->gender != old.gender) anew = true;
    if (anew) {
        BoxPokemon *from = mon;
        Unk80058EA0_1FC_00 trainer;
        if (what == BOX_EMPTY) {
            if (!sKnown[0]) return 0;
            trainer = sOriginals[0][0]._00;
            owner(trainer.boxMon());
            from = trainer.boxMon();
        }
        if (!build(now.boxMon(), from, *t, (box * BOX_PLACES + place + 1) * 1024 + ++sCount)) return 0;
        if (what == BOX_MON) sameAs(now.boxMon(), mon);
    } else {
        now = *reinterpret_cast<Unk80058EA0_1FC_00 *>(mon);
        BoxPokemon *to = now.boxMon();
        if (t->form != old.form && !unown) set(to, MON_DATA_FORM, hasForm(t->species, t->form) ? t->form : 0);
        if (t->level != old.level) set(to, MON_DATA_EXPERIENCE, Pokemon_GetSpeciesBaseExpAt(t->species, within(t->level, 1, 100)));
        if (t->ability != old.ability) set(to, MON_DATA_ABILITY, t->ability > 0 && t->ability < team_count(TEAM_ABILITY) ? t->ability : info.abilities[0]);
        if (t->item != old.item) set(to, MON_DATA_HELD_ITEM, t->item > 0 && t->item < team_count(TEAM_ITEM) ? t->item : 0);
        for (int i = 0; i < 6; i++) if (t->iv[i] != old.iv[i]) set(to, kIVs[i], within(t->iv[i], 0, 31));
        int sum = 0;
        for (int i = 0; i < 6; i++) sum += within(t->ev[i], 0, 255);
        for (int i = 0; i < 6; i++) if (t->ev[i] != old.ev[i] && (sum <= MAX_EVS_ALL_STATS || t->ev[i] < old.ev[i])) set(to, kEVs[i], within(t->ev[i], 0, 255));
        if (memcmp(t->moves, old.moves, sizeof(old.moves)) != 0) {
            int moves[4] = {0, 0, 0, 0}, count = 0;
            for (int i = 0; i < 4; i++) {
                TeamMove move;
                team_move(t->moves[i], &move);
                if (move.pp) moves[count++] = t->moves[i];
            }
            if (!count) moves[0] = 33; // Tackle
            for (int i = 0; i < 4; i++) if ((int)value(to, MON_DATA_MOVE1 + i) != moves[i]) BoxPokemon_SetMoveSlot(to, moves[i], i);
        }
    }
    char name[64];
    const bool named = what == BOX_MON && box_nickname(box, place, name, sizeof(name));
    if (nickname && *nickname && (anew || !named || strcmp(name, nickname) != 0)) setNickname(now.boxMon(), nickname);
    else if ((!nickname || !*nickname) && (named || anew)) setNickname(now.boxMon(), "");
    sBefore.save = save(); sBefore.box = box; sBefore.place = place; sBefore.mon = *reinterpret_cast<Unk80058EA0_1FC_00 *>(mon);
    if (what == BOX_MON) changePasses(box, place, mon, now.boxMon());
    *reinterpret_cast<Unk80058EA0_1FC_00 *>(mon) = now;
    return 1;
}

void box_remove(int box, int place) {
    TeamMon t;
    if (box_read(box, place, &t) != BOX_MON) return;
    BoxPokemon *mon = boxMon(box, place);
    sBefore.save = save(); sBefore.box = box; sBefore.place = place; sBefore.mon = *reinterpret_cast<Unk80058EA0_1FC_00 *>(mon);
    changePasses(box, place, mon, NULL);
    memset(mon, 0, sizeof(Unk80058EA0_1FC_00));
}

int box_take_back(void) {
    BoxPokemon *mon = sBefore.save && sBefore.save == save() ? boxMon(sBefore.box, sBefore.place) : NULL;
    if (!mon) return 0;
    if (!isEmpty(mon) && !isEmpty(sBefore.mon.boxMon())) changePasses(sBefore.box, sBefore.place, mon, sBefore.mon.boxMon());
    *reinterpret_cast<Unk80058EA0_1FC_00 *>(mon) = sBefore.mon;
    sBefore.save = NULL;
    return 1;
}

// What the game gives for its battles, sells or tells, with the functions that it uses itself
#define AT_LEAST(variable, number) if (fn_80162A90(variable) < (number)) fn_80162940(variable, number, TRUE)
static void unlockShop() {
    for (int i = 1; i <= 16; i++) fn_80136604(i);        // the clothes that are rewards
    for (int i = 0x20D; i <= 0x248; i++) AT_LEAST(i, 1); // what the shop has to offer
    fn_80137448();
    for (int column = 0; column < 10; column++) {
        for (int i = 0, count = fn_800E8AA0(column); i < count; i++) fn_800E9330(column, i); // as if bought
    }
}
static void unlockColosseums(bool ending) {
    for (int i = 0x2D; i <= 0x36; i++) AT_LEAST(i, 1);   // the colosseums
    for (int i = 0x24B; i <= 0x250; i++) AT_LEAST(i, 2); // the news that they opened
    static const u8 levels[][2] = {{0x43, 1}, {0x45, 1}, {0x47, 1}, {0x4A, 2}, {0x4E, 2}, {0x4C, 2}, {0x50, 2}}; // where these begin
    for (int i = 0; i < 7; i++) AT_LEAST(levels[i][0], levels[i][1]);
    for (int i = 0x19; i <= 0x21; i++) AT_LEAST(i, 1);   // a first win in each: most have their second battle style only then
    if (ending) {
        AT_LEAST(0x39, 1);
        AT_LEAST(0x249, 7); // the sets won in Stargazer Colosseum; one more than these can be chosen, and there are eight
    }
}
static void skipTutorials() {
    AT_LEAST(7, 3);                                      // the welcome of a first visit
    for (int i = 0x17E; i <= 0x185; i++) AT_LEAST(i, 1); // the explanation of each part of the main menu, and the greeting of the second visit
    AT_LEAST(0x51, 1);                                   // that of the first Custom Pass
    AT_LEAST(0x27E, 1);                                  // and that of the Nintendo WFC
}
int save_unlock(int what, int ending) {
    if (!team_ready()) return 0;
    if (what & UNLOCK_SHOP) unlockShop();
    if (what & UNLOCK_STORAGE) linked();
    if (what & UNLOCK_COLOSSEUMS) unlockColosseums(ending != 0);
    if (what & UNLOCK_TUTORIALS) skipTutorials();
    if (what & UNLOCK_PASSES) for (int i = 1; i <= 0x36; i++) fn_801371A8(i); // it leaves alone those in use
    return 1;
}
