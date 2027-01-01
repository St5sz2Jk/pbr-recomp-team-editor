// The page "Teams" of the menu: the player's own teams for the battle and rental passes, kept in teams.ini. See teams.h.
#include "teams.h"
#include "mod_api.h"
#include <imgui.h>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>
namespace {
const char* const kFile = "teams.ini";
struct Pass { bool on = false, made = false, rental = false; TeamMon mons[TEAM_SIZE] = {}; };
Pass sPasses[TEAM_PASSES];
bool sRead;
const char* const kStats[] = {"HP", "Attack", "Defense", "Speed", "Sp. Atk", "Sp. Def"};
#ifndef MORE_TYPES
#define MORE_TYPES
#endif
const char* const kTypes[] = {"Normal", "Fighting", "Flying", "Poison", "Ground", "Rock", "Bug", "Ghost", "Steel", "???", "Fire", "Water", "Grass", "Electric", "Psychic", "Ice", "Dragon", "Dark", MORE_TYPES};
const char* const kKinds[] = {"Physical", "Special", "Status"};
const char* type(int t) { return t >= 0 && t < (int)std::size(kTypes) ? kTypes[t] : "?"; }
const char* kFormat = " %d = species %d form %d level %d gender %d shiny %d nature %d ability %d item %d moves %d %d %d %d iv %d %d %d %d %d %d ev %d %d %d %d %d %d";
void read() {
  if (sRead) return;
  sRead = true;
  FILE* f = fopen(kFile, "r");
  if (!f) return;
  Pass* p = nullptr;
  for (char line[512]; fgets(line, sizeof(line), f);) {
    int n, on; TeamMon m{};
    if (sscanf(line, " [pass %d]", &n) == 1) { p = n >= 1 && n <= TEAM_PASSES ? &sPasses[n - 1] : nullptr; continue; }
    if (!p) continue;
    if (sscanf(line, " on = %d", &on) == 1) { p->on = on; continue; }
    if (strstr(line, "to = ")) { p->rental = strstr(line, "rental"); continue; }
    if (sscanf(line, kFormat, &n, &m.species, &m.form, &m.level, &m.gender, &m.shiny, &m.nature, &m.ability, &m.item, &m.moves[0], &m.moves[1], &m.moves[2], &m.moves[3],
          &m.iv[0], &m.iv[1], &m.iv[2], &m.iv[3], &m.iv[4], &m.iv[5], &m.ev[0], &m.ev[1], &m.ev[2], &m.ev[3], &m.ev[4], &m.ev[5]) == 25 && n >= 1 && n <= TEAM_SIZE) { p->mons[n - 1] = m; p->made = true; }
  }
  fclose(f);
}
std::string text(int what, int number) {
  char b[400]; if (!team_text(what, number, b, sizeof(b))) return "";
  std::string s = b;
  if (what == TEAM_NATURE) for (const char* end : {".", " nature"}) if (s.ends_with(end)) s.erase(s.size() - strlen(end)); // "Quiet nature."
  return s;
}
void write() {
  const std::string temporary = std::string(kFile) + ".new"; // the old file stays until the new one is complete
  FILE* f = fopen(temporary.c_str(), "w");
  if (!f) { fprintf(stderr, "%s could not be written\n", kFile); return; }
  fprintf(f, "# Own teams for the battle and rental passes. The page \"Teams\" of the menu (F1) writes this file. on = 0: the pass keeps the game's team.\n# to = battle: team 1 is in Battle Pass 1, and so on; to = rental: in the rental pass of that number\n");
  for (int i = 0; i < TEAM_PASSES; i++) {
    const Pass& p = sPasses[i];
    if (!p.made) continue;
    fprintf(f, "\n[pass %d]\non = %d\nto = %s\n", i + 1, p.on, p.rental ? "rental" : "battle");
    for (int k = 0; k < TEAM_SIZE; k++) {
      const TeamMon& m = p.mons[k];
      fprintf(f, "# %s\n", text(TEAM_SPECIES, m.species).c_str());
      fprintf(f, kFormat + 1, k + 1, m.species, m.form, m.level, m.gender, m.shiny, m.nature, m.ability, m.item, m.moves[0], m.moves[1], m.moves[2], m.moves[3],
        m.iv[0], m.iv[1], m.iv[2], m.iv[3], m.iv[4], m.iv[5], m.ev[0], m.ev[1], m.ev[2], m.ev[3], m.ev[4], m.ev[5]);
      fputc('\n', f);
    }
  }
  const bool good = !ferror(f);
  if (fclose(f) || !good || rename(temporary.c_str(), kFile)) fprintf(stderr, "%s could not be written\n", kFile);
}

struct Row { int number; std::string name; };
const std::vector<Row>& all(int what) { // the names by the alphabet, natures in the game's order
  static std::vector<Row> lists[TEAM_NATURE + 1];
  auto& l = lists[what];
  if (l.empty()) {
    for (int i = 0, n = team_count(what); i < n; i++) if (auto s = text(what, i); !s.empty()) l.push_back({i, s});
    if (what != TEAM_NATURE) std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.name < b.name; });
  }
  return l;
}
std::string name(int what, int number, const char* none) { auto s = text(what, number); return s.empty() ? none : s; }
bool contains(const std::string& s, const char* part) {
  const size_t n = strlen(part);
  return std::search(s.begin(), s.end(), part, part + n, [](char a, char b) { return tolower((unsigned char)a) == tolower((unsigned char)b); }) != s.end();
}
// A button that opens a list with a field to search in it. "first" says which rows come first, "about" what stands behind a name.
bool pick(const char* id, const std::string& label, int what, int& value, float width, float height, const char* none, const char* onlyFirst,
          const std::function<bool(int)>& first, const std::function<std::string(int)>& about) {
  static char find[64]; static bool some = true; static std::vector<const Row*> rows; static std::string shownFor; static size_t left;
  bool changed = false;
  ImGui::PushID(id);
  if (ImGui::Button((label + "###open").c_str(), {width, 0})) { find[0] = 0; some = true; shownFor.clear(); ImGui::OpenPopup("list"); }
  ImGui::SetNextWindowSize({height * 26, height * 17}); ImGui::SetNextWindowBgAlpha(1);
  if (ImGui::BeginPopup("list", ImGuiWindowFlags_NoMove)) {
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    ImGui::SetNextItemWidth(onlyFirst ? height * 9 : -1);
    ImGui::InputTextWithHint("##find", "Search", find, sizeof(find));
    if (onlyFirst) { ImGui::SameLine(); ImGui::Checkbox(onlyFirst, &some); }
    const std::string key = std::string(id) + "/" + find + "/" + (some ? "1" : "0") + std::to_string(value);
    if (key != shownFor) { // the list anew
      shownFor = key; rows.clear();
      std::vector<const Row*> later;
      for (const Row& r : all(what)) {
        if (find[0] && !contains(r.name, find) && !contains(about ? about(r.number) : "", find)) continue;
        if (!first || first(r.number)) rows.push_back(&r); else later.push_back(&r);
      }
      left = later.size();
      if (!onlyFirst || !some) rows.insert(rows.end(), later.begin(), later.end());
    }
    if (ImGui::BeginChild("rows")) {
      if (none && !find[0] && ImGui::Selectable(none, !value)) { changed = value != 0; value = 0; ImGui::CloseCurrentPopup(); }
      ImGuiListClipper clip; clip.Begin((int)rows.size());
      while (clip.Step()) for (int i = clip.DisplayStart; i < clip.DisplayEnd; i++) {
        const Row& r = *rows[i];
        ImGui::PushID(r.number);
        if (ImGui::Selectable("##row", r.number == value)) { changed = r.number != value; value = r.number; ImGui::CloseCurrentPopup(); }
        ImGui::SameLine(0, 0); ImGui::TextUnformatted(r.name.c_str());
        if (about) { ImGui::SameLine(height * 9); ImGui::TextDisabled("%s", about(r.number).c_str()); }
        ImGui::PopID();
      }
      if (rows.empty()) { if (onlyFirst && some && left) ImGui::TextDisabled("Nothing found. %d more without \"%s\".", (int)left, onlyFirst); else ImGui::TextDisabled("Nothing found."); }
    }
    ImGui::EndChild();
    ImGui::EndPopup();
  }
  ImGui::PopID();
  return changed;
}
void hint(const std::string& s, float height) {
  if (s.empty() || !ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) return;
  ImGui::BeginTooltip(); ImGui::PushTextWrapPos(height * 18); ImGui::TextUnformatted(s.c_str()); ImGui::PopTextWrapPos(); ImGui::EndTooltip();
}
std::string about_form(int n, int form) { TeamSpecies s; team_species(n, form, &s); if (!s.base[0]) return ""; std::string t = type(s.types[0]); if (s.types[1] != s.types[0]) t += std::string(", ") + type(s.types[1]); return t; }
std::string about_species(int n) { return about_form(n, 0); }
std::string about_move(int n) {
  TeamMove m; team_move(n, &m); char b[80];
  if (m.kind == 2) snprintf(b, sizeof(b), "%s, Status, %d PP", type(m.type), m.pp);
  else snprintf(b, sizeof(b), "%s, %s, %s%s, %d PP", type(m.type), m.kind == 1 ? kKinds[1] : kKinds[0], m.power > 1 ? "power " : "power varies", m.power > 1 ? std::to_string(m.power).c_str() : "", m.pp);
  return b;
}
constexpr int kOrder[] = {1, 2, 3, 4, 5}; // the stats that a nature can change, in its order
std::string about_nature(int n) { return n / 5 == n % 5 ? "no change" : std::string("+") + kStats[kOrder[n / 5]] + "  -" + kStats[kOrder[n % 5]]; }
int stat(const TeamMon& m, const TeamSpecies& s, int i) {
  if (s.base[i] == 1 && !i) return 1; // Shedinja
  int v = (2 * s.base[i] + m.iv[i] + m.ev[i] / 4) * m.level / 100;
  if (!i) return v + m.level + 10;
  v += 5;
  if (m.nature / 5 != m.nature % 5) v = v * (kOrder[m.nature / 5] == i ? 110 : kOrder[m.nature % 5] == i ? 90 : 100) / 100;
  return v;
}
void fit(TeamMon& m) { // after a new species or form: only what it can have
  TeamSpecies s; team_species(m.species, m.form, &s);
  m.ability = s.abilities[0];
  m.gender = s.female == 255 ? 2 : s.female == 254 ? 1 : s.female == 0 ? 0 : m.gender == 1 ? 1 : 0;
  std::vector<int> hits, other; // its best moves of different types, then any others
  const bool special = s.base[4] > s.base[1];
  for (const Row& r : all(TEAM_MOVE)) if (team_learns(m.species, m.form, r.number)) { TeamMove t; team_move(r.number, &t); (t.kind != 2 && t.power > 1 ? hits : other).push_back(r.number); }
  auto worth = [&](int n) { TeamMove t; team_move(n, &t); const bool own = t.type == s.types[0] || t.type == s.types[1]; return std::min(t.power, 120) * (t.accuracy ? t.accuracy : 100) * (own ? 3 : 2) * ((t.kind == 1) == special ? 3 : 2); };
  std::stable_sort(hits.begin(), hits.end(), [&](int a, int b) { return worth(a) > worth(b); });
  int count = 0; std::vector<int> types;
  std::fill(m.moves, m.moves + 4, 0);
  for (int n : hits) { TeamMove t; team_move(n, &t); if (count < 4 && std::find(types.begin(), types.end(), t.type) == types.end()) { m.moves[count++] = n; types.push_back(t.type); } }
  for (auto* l : {&hits, &other}) for (int n : *l) if (count < 4 && std::find(m.moves, m.moves + 4, n) == m.moves + 4) m.moves[count++] = n;
}
void keep(TeamMon& m) { // after a new form of other values: the moves that it still learns stay
  const TeamMon old = m; int count = 0;
  fit(m);
  for (int n : old.moves) if (n && team_learns(m.species, m.form, n)) count++;
  if (!count) return;
  std::fill(m.moves, m.moves + 4, 0); count = 0;
  for (int n : old.moves) if (n && team_learns(m.species, m.form, n)) m.moves[count++] = n;
}
// Type and power of Hidden Power, which come from the IVs, as the game works them out
std::string hidden_power(const TeamMon& m) {
  const int* iv = m.iv; // HP, attack, defense, speed, special attack, special defense, the order of the bits too
  int kind = 0, strong = 0;
  for (int i = 0; i < 6; i++) { kind |= (iv[i] & 1) << i; strong |= (iv[i] >> 1 & 1) << i; }
  kind = kind * 15 / 63; strong = strong * 40 / 63 + 30;
  kind += kind < 8 ? 1 : 2; // neither Normal nor ???
  return std::string(type(kind)) + "\npower " + std::to_string(strong);
}
// The fields of one Pokemon; returns whether something changed. named: its nickname, which goes with another species
bool edit(TeamMon& m, float height, char* named) {
  bool changed = false;
  TeamSpecies s; team_species(m.species, m.form, &s);
  const float field = height * 9.2f, column = height * 13.6f;
  auto caption = [&](const char* c) { ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted(c); ImGui::SameLine(height * 4); };
  auto second = [&](const char* c) { ImGui::SameLine(column); ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted(c); ImGui::SameLine(column + height * 3); };
  caption("Pok\u00e9mon");
  if (pick("species", name(TEAM_SPECIES, m.species, m.species ? "(not in the game)" : "-"), TEAM_SPECIES, m.species, field, height, nullptr, nullptr, {}, about_species)) { m.form = 0; fit(m); changed = true; if (named) *named = 0; }
  if (!m.species) return changed;
  second("Level"); ImGui::SetNextItemWidth(-1);
  if (ImGui::SliderInt("##level", &m.level, 1, 100, "%d", ImGuiSliderFlags_AlwaysClamp)) changed = true;
  caption("Ability");
  const int ability = m.ability ? m.ability : s.abilities[0]; // 0 = its first one
  if (pick("ability", name(TEAM_ABILITY, ability, "-"), TEAM_ABILITY, m.ability, field, height, nullptr, "Only its own", [&](int n) { return n && (n == s.abilities[0] || n == s.abilities[1]); }, {})) changed = true;
  hint(text(TEAM_ABILITY_ABOUT, ability), height);
  second("Item");
  if (pick("item", name(TEAM_ITEM, m.item, "-"), TEAM_ITEM, m.item, -1, height, "None", nullptr, {}, {})) changed = true;
  caption("Nature");
  if (pick("nature", name(TEAM_NATURE, m.nature, "-"), TEAM_NATURE, m.nature, field, height, nullptr, nullptr, {}, about_nature)) changed = true;
  hint(about_nature(m.nature), height);
  second("Gender");
  if (s.female == 0 || s.female >= 254) { ImGui::AlignTextToFramePadding(); ImGui::TextDisabled("%s", s.female == 255 ? "None" : s.female == 254 ? "Female" : "Male"); }
  else { int g = m.gender == 1; if (ImGui::RadioButton("Male", &g, 0)) { m.gender = 0; changed = true; } ImGui::SameLine(); if (ImGui::RadioButton("Female", &g, 1)) { m.gender = 1; changed = true; } }
  bool shiny = m.shiny;
  caption("Shiny"); if (ImGui::Checkbox("##shiny", &shiny)) { m.shiny = shiny; changed = true; }
  int forms[40]; char form[64];
  if (const int count = team_forms(m.species, forms, 40); count > 1) {
    team_form_text(m.species, m.form, form, sizeof(form)); second("Form"); ImGui::SetNextItemWidth(-1);
    if (ImGui::BeginCombo("##form", form)) {
      for (int i = 0; i < count; i++) {
        team_form_text(m.species, forms[i], form, sizeof(form));
        if (!ImGui::Selectable(form, m.form == forms[i]) || m.form == forms[i]) continue;
        TeamSpecies now; team_species(m.species, forms[i], &now);
        const bool other = memcmp(&now, &s, sizeof(s)); // of the same values: only the looks change
        m.form = forms[i]; if (other) keep(m);
        changed = true;
      }
      ImGui::EndCombo();
    }
  }
  ImGui::Separator();
  for (int i = 0; i < 4; i++) {
    char c[16]; snprintf(c, sizeof(c), "Move %d", i + 1);
    caption(c);
    int move = m.moves[i];
    if (pick(c, name(TEAM_MOVE, move, move ? "(not in the game)" : "-"), TEAM_MOVE, move, field, height, "None", "Only moves it learns", [&](int n) { return team_learns(m.species, m.form, n); }, about_move)) {
      for (int k = 0; k < 4; k++) if (k != i && move && m.moves[k] == move) m.moves[k] = m.moves[i]; // the two change places
      m.moves[i] = move; changed = true;
    }
    hint(text(TEAM_MOVE_ABOUT, m.moves[i]), height);
    if (m.moves[i]) { ImGui::SameLine(); ImGui::TextDisabled("%s", about_move(m.moves[i]).c_str()); }
  }
  ImGui::Separator();
  if (ImGui::BeginTable("stats", 5, ImGuiTableFlags_SizingFixedFit)) {
    const int used = m.ev[0] + m.ev[1] + m.ev[2] + m.ev[3] + m.ev[4] + m.ev[5];
    char points[48]; snprintf(points, sizeof(points), "EVs, %d left", 510 - used);
    ImGui::TableSetupColumn("", 0, height * 3.5f); ImGui::TableSetupColumn("Stat", 0, height * 2.2f); ImGui::TableSetupColumn(points, 0, height * 7); ImGui::TableSetupColumn("IVs", 0, height * 5.7f); ImGui::TableSetupColumn("Hidden Power", 0, height * 5.3f);
    ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
    for (int i = 0; i < 5; i++) {
      ImGui::TableNextColumn(); ImGui::TableHeader(ImGui::TableGetColumnName(i));
      if (i != 3) continue;
      ImGui::SameLine(height * 1.8f);
      if (ImGui::SmallButton("Max IVs")) { std::fill(m.iv, m.iv + 6, 31); changed = true; }
    }
    const std::string power = hidden_power(m); const size_t cut = std::min(power.find('\n'), power.size()); // with the IVs beside it
    for (int i = 0; i < 6; i++) {
      ImGui::PushID(i); ImGui::TableNextRow();
      ImGui::TableNextColumn(); ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted(kStats[i]);
      ImGui::TableNextColumn(); ImGui::Text("%d", stat(m, s, i));
      int ev = m.ev[i];
      ImGui::TableNextColumn(); ImGui::SetNextItemWidth(-1);
      if (ImGui::SliderInt("##ev", &ev, 0, 252, "%d", ImGuiSliderFlags_AlwaysClamp)) { m.ev[i] = std::min(ev, 510 - used + m.ev[i]); changed = true; }
      ImGui::TableNextColumn(); ImGui::SetNextItemWidth(-1);
      if (ImGui::SliderInt("##iv", &m.iv[i], 0, 31, "%d", ImGuiSliderFlags_AlwaysClamp)) changed = true;
      ImGui::TableNextColumn(); ImGui::AlignTextToFramePadding();
      if (i == 0) ImGui::TextUnformatted(power.substr(0, cut).c_str());
      if (i == 1 && cut < power.size()) ImGui::TextDisabled("%s", power.c_str() + cut + 1);
      ImGui::PopID();
    }
    ImGui::EndTable();
  }
  return changed;
}
}
int pc_own_team(int pass, int slot, TeamMon* mon) {
  read();
  if (pass < 0 || pass >= TEAM_PASSES || slot < 0 || slot >= TEAM_SIZE || !sPasses[pass].on || !sPasses[pass].made || !sPasses[pass].mons[slot].species) return 0;
  *mon = sPasses[pass].mons[slot];
  return 1;
}
int pc_team_rental(int pass) { read(); return pass >= 0 && pass < TEAM_PASSES && sPasses[pass].rental; }
static void teams_page(float height) {
  read();
  if (!team_ready()) { ImGui::TextWrapped("Here you can put your own teams into your battle passes or the rental passes. Load your save first, then open this page again."); return; }
  static int pass, slot;
  char label[48];
  auto pass_name = [&](int i) { snprintf(label, sizeof(label), "Team %d%s", i + 1, !sPasses[i].on ? " (off)" : ""); return label; };
  ImGui::SetNextItemWidth(height * 6);
  if (ImGui::BeginCombo("##pass", pass_name(pass), ImGuiComboFlags_HeightLarge)) {
    for (int i = 0; i < TEAM_PASSES; i++) if (ImGui::Selectable(pass_name(i), i == pass)) pass = i;
    ImGui::EndCombo();
  }
  Pass& p = sPasses[pass];
  static bool dirty[TEAM_PASSES];
  bool changed = false;
  ImGui::SameLine();
  if (ImGui::Checkbox("Use my own team", &p.on)) {
    if (p.on && !p.made) { for (int i = 0; i < TEAM_SIZE; i++) team_original(pass, i, &p.mons[i]); p.made = true; }
    changed = true;
  }
  char to[2][32]; for (int i = 0; i < 2; i++) snprintf(to[i], sizeof(to[i]), i ? "Rental Pass %d" : "Battle Pass %d", pass + 1);
  ImGui::SameLine(); ImGui::BeginDisabled(!p.on); ImGui::SetNextItemWidth(height * 8);
  if (ImGui::BeginCombo("##to", to[p.rental])) { for (int i = 0; i < 2; i++) if (ImGui::Selectable(to[i], p.rental == i) && p.rental != i) { p.rental = i; changed = true; } ImGui::EndCombo(); }
  ImGui::EndDisabled();
  if (p.rental && !team_owned(pass)) { ImGui::SameLine(); ImGui::TextDisabled("Not yours yet in the game"); }
  TeamMon shown[TEAM_SIZE];
  for (int i = 0; i < TEAM_SIZE; i++) if (p.on) shown[i] = p.mons[i]; else team_original(pass, i, &shown[i]);
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {height * 0.4f, height * 0.07f}); // closer rows: all of a Pokemon at once
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {height * 0.5f, height * 0.13f});
  ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, {height * 0.2f, height * 0.04f});
  const float tall = std::min(height * 19.3f, ImGui::GetIO().DisplaySize.y - height * 11.35f);
  if (ImGui::BeginChild("team", {height * 8.2f, tall})) {
    for (int i = 0; i < TEAM_SIZE; i++) {
      ImGui::PushID(i);
      const ImVec2 at = ImGui::GetCursorPos();
      if (ImGui::Selectable("##mon", i == slot, 0, {0, height * 2.3f})) slot = i;
      const ImVec2 next = ImGui::GetCursorPos();
      ImGui::SetCursorPos({at.x + height * 0.2f, at.y});
      ImGui::BeginGroup(); ImGui::TextUnformatted(name(TEAM_SPECIES, shown[i].species, shown[i].species ? "(not in the game)" : "-").c_str()); ImGui::TextDisabled("%s", about_form(shown[i].species, shown[i].form).c_str()); ImGui::EndGroup();
      ImGui::SetCursorPos(next); ImGui::Dummy({0, 0});
      ImGui::PopID();
    }
  }
  ImGui::EndChild();
  ImGui::SameLine();
  ImGui::BeginDisabled(!p.on);
  if (ImGui::BeginChild("mon", {0, tall})) {
    ImGui::PushID(pass * TEAM_SIZE + slot);
    TeamMon m = shown[slot];
    if (edit(m, height, nullptr)) changed = true;
    if (p.on) p.mons[slot] = m;
    ImGui::PopID();
  }
  ImGui::EndChild();
  ImGui::EndDisabled();
  ImGui::PopStyleVar(3);
  ImGui::TextDisabled(p.on ? "Changes count from the next battle on." : "The passes keep their own Pokemon. Switch on \"Use my own team\" to make a team; it starts with the one of the rental pass.");
  if (changed) dirty[pass] = true;
  if (!ImGui::IsAnyItemActive()) // not at each step of a slider
    for (int i = 0; i < TEAM_PASSES; i++) if (dirty[i]) { dirty[i] = false; team_apply(i); write(); }
}
// The storage of the save. The page shows a copy of the chosen Pokemon; it goes back into its box when the player lets go of a field.
static std::filesystem::path saves() {
  if (const char* e = getenv("SAVE_DIR")) return e;
#ifdef _WIN32
  const char* e = getenv("APPDATA"); return std::filesystem::path(e ? e : "") / "pbr-port/storage";
#elif defined(__APPLE__)
  const char* e = getenv("HOME"); return std::filesystem::path(e ? e : "") / "Library/Application Support/pbr-port/storage";
#else
  if (const char* e = getenv("XDG_DATA_HOME")) return std::filesystem::path(e) / "pbr-port/storage";
  const char* e = getenv("HOME"); return std::filesystem::path(e ? e : "") / ".local/share/pbr-port/storage";
#endif
}
static int sCopied; // 1: there is a copy of the save file from before the first change since the start, -1: it did not work
static void copy_save() {
  namespace fs = std::filesystem;
  if (sCopied) return;
  sCopied = -1;
  std::error_code e;
  const fs::path to = saves() / "before-box-changes";
  for (fs::recursive_directory_iterator i(saves() / "title", e), end; !e && i != end; i.increment(e)) {
    if (i->path().filename() != "PbrSaveData") continue;
    char when[40]; const time_t now = time(nullptr); strftime(when, sizeof(when), "PbrSaveData-%Y-%m-%d-%H%M%S", localtime(&now));
    fs::create_directories(to, e);
    if (fs::copy_file(i->path(), to / when, e)) sCopied = 1;
    break;
  }
  std::vector<fs::path> old; // the ten latest stay
  for (fs::directory_iterator i(to, e), end; !e && i != end; i.increment(e)) if (i->path().filename().string().starts_with("PbrSaveData-")) old.push_back(i->path());
  std::sort(old.begin(), old.end());
  for (size_t i = 0; i + 10 < old.size(); i++) fs::remove(old[i], e);
}
static void boxes_page(float height) {
  if (!team_ready() || !box_count()) { ImGui::TextWrapped("Here you can change the Pok\u00e9mon in the boxes of your save. Load your save first, then open this page again."); return; }
  static int box, place, key = -1; static TeamMon mon; static char nickname[48]; static bool dirty, back; static std::string note;
  auto box_label = [&](int i) { char b[96]; if (!box_name(i, b, sizeof(b))) snprintf(b, sizeof(b), "Box %d", i + 1); return std::string(b); };
  auto go = [&](int by) { box = (box + by + box_count()) % box_count(); };
  if (ImGui::ArrowButton("##before", ImGuiDir_Left)) go(-1);
  ImGui::SameLine(); ImGui::SetNextItemWidth(height * 6.5f);
  if (ImGui::BeginCombo("##box", box_label(box).c_str(), ImGuiComboFlags_HeightLarge)) {
    for (int i = 0; i < box_count(); i++) {
      int n = 0; TeamMon t; for (int k = 0; k < BOX_PLACES; k++) n += box_read(i, k, &t) != BOX_EMPTY;
      ImGui::PushID(i); if (ImGui::Selectable("##row", i == box)) box = i;
      ImGui::SameLine(0, 0); ImGui::TextUnformatted(box_label(i).c_str()); ImGui::SameLine(height * 5); ImGui::TextDisabled("%d", n); ImGui::PopID();
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine(); if (ImGui::ArrowButton("##next", ImGuiDir_Right)) go(1);
  auto put = [&] {
    if (dirty && mon.species) { copy_save(); if (box_write(key / BOX_PLACES, key % BOX_PLACES, &mon, nickname)) { back = true; note.clear(); } }
    dirty = false;
  };
  if (const int now = box * BOX_PLACES + place; now != key) { put(); key = now; }
  TeamMon in; const int what = box_read(box, place, &in);
  if (!dirty) { mon = in; box_nickname(box, place, nickname, sizeof(nickname)); }
  ImGui::SameLine(0, height);
  ImGui::BeginDisabled(what != BOX_MON);
  if (ImGui::Button("Remove")) { copy_save(); note = name(TEAM_SPECIES, in.species, "It") + " is out of the box."; box_remove(box, place); back = true; dirty = false; }
  ImGui::EndDisabled();
  ImGui::SameLine(); ImGui::BeginDisabled(!back);
  if (ImGui::Button("Undo")) { box_take_back(); back = false; dirty = false; note.clear(); }
  ImGui::EndDisabled();
  if (!note.empty()) { ImGui::SameLine(); ImGui::TextDisabled("%s", note.c_str()); }
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {height * 0.4f, height * 0.07f});
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {height * 0.5f, height * 0.13f});
  ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, {height * 0.2f, height * 0.04f});
  const float tall = std::min(height * 19.3f, ImGui::GetIO().DisplaySize.y - height * 11.35f);
  if (ImGui::BeginChild("box", {height * 8.2f, tall})) {
    for (int i = 0; i < BOX_PLACES; i++) {
      TeamMon t; const int is = box_read(box, i, &t);
      ImGui::PushID(i);
      if (ImGui::Selectable("##mon", i == place)) place = i;
      ImGui::SameLine(height * 0.2f); ImGui::TextDisabled("%d", i + 1); ImGui::SameLine(height * 1.4f);
      if (is == BOX_MON) { ImGui::TextUnformatted(name(TEAM_SPECIES, t.species, "?").c_str()); ImGui::SameLine(height * 6.2f); ImGui::TextDisabled("%d", t.level); }
      else ImGui::TextDisabled("%s", is == BOX_EMPTY ? "-" : is == BOX_EGG ? "Egg" : "(not in the game)");
      ImGui::PopID();
    }
  }
  ImGui::EndChild();
  ImGui::SameLine();
  if (ImGui::BeginChild("mon", {0, tall}) && box * BOX_PLACES + place == key) {
    ImGui::PushID(key);
    if (what == BOX_EGG) ImGui::TextWrapped("An egg. It stays as it is.");
    else if (what == BOX_STRANGE) ImGui::TextWrapped("This Pok\u00e9mon is not in the game as it is now, for example because a mod is off. It stays as it is.");
    else {
      if (!mon.species) {
        ImGui::TextDisabled("An empty place. Choose a species to put a new one here.");
        mon.level = 50; std::fill(mon.iv, mon.iv + 6, 31);
      }
      if (edit(mon, height, nickname)) dirty = true;
      if (what == BOX_MON) {
        ImGui::Separator();
        ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("Nickname"); ImGui::SameLine(height * 4); ImGui::SetNextItemWidth(height * 9.2f);
        if (ImGui::InputTextWithHint("##nickname", "None", nickname, sizeof(nickname))) dirty = true;
        char owner[48]; box_owner(box, place, owner, sizeof(owner));
        ImGui::SameLine(); ImGui::TextDisabled("Trainer: %s", owner);
      }
    }
    ImGui::PopID();
  }
  ImGui::EndChild();
  ImGui::PopStyleVar(3);
  ImGui::TextDisabled("%s", sCopied < 0 ? "No copy of the save file could be made. Changes stay once you save in the game." : "Changes stay once you save in the game. Copying boxes from a DS game replaces them all.");
  if (dirty && !ImGui::IsAnyItemActive()) put(); // not at each step of a slider
}
static void unlock_page(float height) {
  if (!team_ready()) { ImGui::TextWrapped("Here you can unlock things in the game. Load your save first, then open this page again."); return; }
  static const struct { int what; const char *label, *about; } kinds[] = {
    {UNLOCK_SHOP, "Get everything in the shop", "All clothes and gear, also those that are rewards. Costs nothing."},
    {UNLOCK_STORAGE, "Unlock storage and Custom Passes", "As if Pok\u00e9mon had been copied from a DS game."},
    {UNLOCK_COLOSSEUMS, "Unlock all colosseums", "Each counts as won once, so that you can choose the battle style."},
    {UNLOCK_TUTORIALS, "Skip the receptionist's tutorials", "The welcome and the first visit of each part of the menu."},
    {UNLOCK_ALL, "Unlock everything", "All of the above, and all Battle Passes and Rental Passes."}};
  static bool ending = true; static int asked = -1, done = -1; static bool worked;
  const float width = height * 14.5f;
  for (int i = 0; i < 5; i++) {
    ImGui::PushID(i);
    if (i == 4) ImGui::Separator();
    if (asked == i) {
      ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("Sure?");
      ImGui::SameLine(); if (ImGui::Button("Yes")) { copy_save(); worked = save_unlock(kinds[i].what, ending); done = i; asked = -1; }
      ImGui::SameLine(); if (ImGui::Button("No")) asked = -1;
    } else if (ImGui::Button(kinds[i].label, ImVec2(width, 0))) { asked = i; done = -1; }
    ImGui::SameLine(width + height * 0.9f + ImGui::GetStyle().WindowPadding.x); ImGui::AlignTextToFramePadding();
    if (done == i) ImGui::TextUnformatted(worked ? "Done." : "That did not work."); else ImGui::TextWrapped("%s", kinds[i].about);
    if (i == 2) { ImGui::Checkbox("Also what comes after the credits", &ending); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Some colosseums then have their later, harder battles in place of\nthe first ones, and the ending will not play."); }
    ImGui::PopID();
  }
  ImGui::Spacing();
  ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", sCopied < 0 ? "No copy of the save file could be made. Changes stay once you save in the game, and cannot be undone then." : "Changes stay once you save in the game. The save file is copied into the folder before-box-changes first.");
  ImGui::PopStyleColor();
}
static void unlock(const ModPage* p) {
  ImGui::SetAllocatorFunctions(p->alloc, p->free, p->user);
  ImGui::SetCurrentContext(static_cast<ImGuiContext*>(p->context));
  unlock_page(p->height);
}
static void boxes(const ModPage* p) {
  ImGui::SetAllocatorFunctions(p->alloc, p->free, p->user);
  ImGui::SetCurrentContext(static_cast<ImGuiContext*>(p->context));
  boxes_page(p->height);
}
static void page(const ModPage* p) {
  ImGui::SetAllocatorFunctions(p->alloc, p->free, p->user);
  ImGui::SetCurrentContext(static_cast<ImGuiContext*>(p->context));
  teams_page(p->height);
}
// Our copy of the menu toolkit never opens files
ImFileHandle ImFileOpen(const char*, const char*) { return nullptr; }
bool ImFileClose(ImFileHandle) { return false; }
ImU64 ImFileGetSize(ImFileHandle) { return 0; }
ImU64 ImFileRead(void*, ImU64, ImU64, ImFileHandle) { return 0; }
ImU64 ImFileWrite(const void*, ImU64, ImU64, ImFileHandle) { return 0; }
extern "C" __attribute__((visibility("default"))) int pbr_mod_start(const ModApi* api) {
  if (api->version != PBR_MOD_API) return 0;
  api->on_rental_team(team_made);
  api->on_passes(team_passes);
  api->add_page("Teams", page);
  api->add_page("Boxes", boxes);
  api->add_page("Unlock", unlock);
  return 1;
}
