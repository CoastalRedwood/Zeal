#include "item_display.h"
#include "mouseover_display.h"

#include <algorithm>
#include <array>
#include <format>
#include <fstream>
#include <regex>
#include <vector>

#include "callbacks.h"
#include "commands.h"
#include "game_addresses.h"
#include "game_functions.h"
#include "hook_wrapper.h"
#include "labels.h"
#include "string_util.h"
#include "spell_focus_preview.h"
#include "ui_skin.h"
#include "zeal.h"
#undef max
#undef min

// Creates an ItemDisplayWnd and fixes up the child/sibling relationships that Create() leaves
// misconfigured. Note: Create() also reassigns the global Zeal::Game::Windows->ItemWnd to the new
// window, so the last window created ends up being the game's hold-right-click window.
Zeal::GameUI::ItemDisplayWnd *ItemDisplay::create_display_window() {
  Zeal::GameUI::ItemDisplayWnd *new_wnd = Zeal::GameUI::ItemDisplayWnd::Create(0);
  if (!new_wnd) return nullptr;
  // new_wnd->SetupCustomVTable();  // Re-enable this and the deleter if custom vtables are required.

  // For an unclear reason the constructor above is not configuring the window relationships
  // correctly, which causes the ItemDescription window to pop above the IconBtn when clicked.
  new_wnd->HasChildren = true;  // Both flags seem to need to be set even if only one is true.
  new_wnd->HasSiblings = true;
  new_wnd->FirstChildWnd = new_wnd->ItemDescription;
  new_wnd->ItemDescription->NextSiblingWnd = new_wnd->IconBtn;
  new_wnd->ItemDescription->HasChildren = true;
  new_wnd->ItemDescription->HasSiblings = true;
  new_wnd->IconBtn->HasChildren = true;
  new_wnd->IconBtn->HasSiblings = true;
  return new_wnd;
}

void ItemDisplay::InitUI() {
  if (!windows.empty() || mouseover_window)
    Zeal::Game::print_chat("Warning: InitUI and CleanUI out of sync in ItemDisplay");

  windows.clear();

  // Dedicated mouseover tooltip window, created before the pool so that the loop below leaves the
  // game's ItemWnd pointer on a normal pool window (Create() reassigns it) - preserving the default
  // hold-right-click behavior. Sized dynamically, so no ini storage.
  mouseover_window = create_display_window();
  if (mouseover_window) mouseover_window->EnableINIStorage = 0;

  for (int i = 0; i < max_item_displays; i++) {
    Zeal::GameUI::ItemDisplayWnd *new_wnd = create_display_window();
    if (!new_wnd) {
      Zeal::Game::print_chat("Error: Memory allocation failed in ItemDisplay");
      break;
    }
    windows.push_back(new_wnd);

    // Set up independent ini settings for these new windows and reload using the new name.
    new_wnd->EnableINIStorage = 0x19;  // Magic value to use the INIStorageName.
    new_wnd->INIStorageName.Set(std::format("ZealItemDisplay{}", i));
    auto vtable = static_cast<Zeal::GameUI::ItemDisplayVTable *>(new_wnd->vtbl);
    auto load_ini =
        reinterpret_cast<void(__fastcall *)(Zeal::GameUI::ItemDisplayWnd *, int unused)>(vtable->LoadIniInfo);
    load_ini(new_wnd, 0);
  }

  // Initial geometry only; resized on first display.
  if (mouseover_window && !windows.empty()) mouseover_window->Location = windows.back()->Location;

  mouseover_init_ui();
}

// Returns a window to display the item or spell (use nullptr) in.
Zeal::GameUI::ItemDisplayWnd *ItemDisplay::get_available_window(Zeal::GameStructures::GAMEITEMINFOBASE *item) {
  if (item) {
    /*check if the item is already being displayed*/
    for (auto &w : windows) {
      if (w->IsVisible && w->ItemValid && w->Item.ID == item->ID) return w;
    }
  }

  for (auto &w : windows) {
    if (!w->IsVisible) return w;
  }
  return windows.empty() ? nullptr : windows.back();
}

bool ItemDisplay::close_latest_window() {
  // We don't keep track of the latest, so just close starting from the end of the list.
  for (auto rit = windows.rbegin(); rit != windows.rend(); ++rit) {
    Zeal::GameUI::ItemDisplayWnd *wnd = *rit;
    if (wnd->IsVisible) {
      wnd->Deactivate();
      return true;
    }
  }
  return false;
}

static bool IsFixedLevelSpell(WORD spell_id) { return (spell_id >= 1252 && spell_id <= 1266) || spell_id == 3999; }

static int GetEffectiveCastingLevelBonus() {
  if (!Zeal::Game::get_char_info()) return 0;
  // Note: Currently, Jam Fest gives bonus to all spells, mirring here
  int jam_fest_rank = Zeal::Game::get_char_info()->GetAbility(94);
  return jam_fest_rank > 0 ? (jam_fest_rank * 2 - 1) : 0;
}

static int GetCastingLevel(Zeal::GameStructures::GAMECHARINFO *char_info, Zeal::GameStructures::SPELL *spell,
                           Zeal::GameStructures::GAMEITEMINFO *item = nullptr) {
  if (item && item->Type == 0 && item->Common.CastingLevel > 0) {
    if (item->Common.Skill == Zeal::GameEnums::ItemTypePotion) {
      // Only potions with specific spell IDs use the item's casting level, the rest use caster's level
      if (IsFixedLevelSpell(spell->ID)) {
        return item->Common.CastingLevel;
      }
    }
    if (item->Common.IsStackableEx == Zeal::GameEnums::ItemEffectWorn) {
      return item->Common.CastingLevel;
    }
  }
  return char_info->Level + GetEffectiveCastingLevelBonus();
}

static short CalculateEffectAtLevel(std::string &value_str, Zeal::GameStructures::SPELL *spell, BYTE casting_level,
                                    BYTE effect_index, int bardmodifier = 10) {
  Zeal::GameStructures::GAMECHARINFO *char_info = Zeal::Game::get_char_info();
  if (!char_info) return 0;
  BYTE effect = spell->Attrib[effect_index];
  short value = spell->CalculateAffectChange(char_info, casting_level, effect_index);
  if (bardmodifier > 10 && spell->IsInstrumentModdableSpellEffect(effect)) {
    value = value * bardmodifier / 10;
  }
  switch (effect) {
    case 1:  // Armor Class
      if (value >= 0 && char_info->is_cloth_caster())
        value /= 3;  // Buff on cloth caster, show cloth AC amount
      else
        value /= 4;  // Debuff, show regular AC amount
      value_str = std::format("{}", std::abs(value));
      break;
    case 3:  // Movement Speed
      value_str = std::format("{}%", std::abs(value));
      break;
    case 11:  // Attack Speed
      if (value > 100)
        value -= 100;  // Increase by X%
      else if (value > 0)
        value = 100 - value;  // Decrease by X%
      value_str = std::format("{}%", std::abs(value));
      break;
    case 21:  // Stun
      value_str = std::format("({} seconds)", value * 1.0f / 1000.0f);
      break;
    case 118:  // Amplification
      value *= 10;
      value_str = std::format("{}%", value);
      break;
    case 119:  // Haste V3
      value_str = std::format("{}%", value);
      break;
    default:
      value_str = std::format("{}", std::abs(value));
      break;
  }
  return value;
}

static int GetMaxBardModifier() {
  if (!Zeal::Game::get_char_info()) return 36;
  return 36 + Zeal::Game::get_char_info()->GetAbility(192);  // Ayonae's Tutelage
}

static std::string CopperToAll(unsigned long long copper) {
  unsigned long long platinum = copper / 1000;
  unsigned long long gold = (copper % 1000) / 100;
  unsigned long long silver = (copper % 100) / 10;
  unsigned long long remainingCopper = copper % 10;

  std::ostringstream result;
  result << platinum << "p " << gold << "g " << silver << "s " << remainingCopper << "c";

  return result.str();
}

static std::string GetSpellClassLevels(const Zeal::GameStructures::_GAMEITEMINFO &item, const std::string &original) {
  if (item.Type != 0 || item.Common.Skill != 0x14) return original;

  const auto *spell_mgr = Zeal::Game::get_spell_mgr();
  int spell_id = item.Common.SpellIdEx;
  if (spell_id < 1 || spell_id >= GAME_NUM_SPELLS || !spell_mgr) return original;

  const auto *spell = spell_mgr->Spells[spell_id];
  if (!spell) return original;

  // Cycle through the classes adding levels.
  std::string result("Class: ");
  for (int i = Zeal::GameEnums::ClassTypes::Warrior; i <= Zeal::GameEnums::ClassTypes::Beastlord; ++i) {
    unsigned int class_bit = 1 << (i - 1);
    if ((item.Common.Classes & class_bit) == 0) continue;
    int class_level = spell->ClassLevel[i];
    auto class_name = Zeal::Game::class_name_short(i);
    result += std::format(" {} ({})", class_name, class_level);
  }

  return result;
}

static void ApplyRestictionHighlight(Zeal::GameStructures::_GAMEITEMINFO *item, std::string &s) {
  // Highlights the section in green/red based on if the player passes the restriction

  std::string lineSearchString;

  if (s.starts_with("Class: "))
    lineSearchString = Zeal::Game::class_name_short(Zeal::Game::get_char_info()->Class);
  else if (s.starts_with("Race: "))
    lineSearchString = Zeal::Game::race_name_short(Zeal::Game::get_char_info()->Race);
  else if (s.starts_with("Deity: "))
    lineSearchString = Zeal::Game::deity_name(Zeal::Game::get_char_info()->Deity);
  else return;

  // Add the closing color tag before the ':'
  s = s.insert(s.find(":"), "</c>");

  std::string highlight_color;

  if (s.find(lineSearchString) != std::string::npos ||
      s.find("ALL") != std::string::npos) {
    highlight_color = "#00FF00";
  } else {
    highlight_color = "#FF4040";
  }

  // Add the starting color tag
  s = std::format("<c \"{}\">", highlight_color) + s;
}

static void ApplySpellInfo(Zeal::GameStructures::_GAMEITEMINFO *item, std::string &s) {
  if (item->Type == 0 && item->Common.Skill != Zeal::GameEnums::ItemTypeSpell && item->Common.IsStackable > 1 &&
      item->Common.IsStackable < 5) {
    // Items with Clicky/Proc/Worn Spells
    if (item->Common.IsStackableEx >= Zeal::GameEnums::ItemEffectCombatProc &&
        item->Common.IsStackableEx <= Zeal::GameEnums::ItemEffectCanEquipClick && item->Common.SpellIdEx > 0 &&
        item->Common.SpellIdEx < 4000) {
      int effect_level_req = Zeal::Game::get_effect_required_level(item);

      if (item->Common.IsStackableEx == Zeal::GameEnums::ItemEffectCombatProc &&
          s.find(" (Combat)") != std::string::npos) {
        // Combat Effect: Spell Name (Level 10)
        s = std::string("Combat ") + s.substr(0, s.find(" (Combat)"));
        if (effect_level_req > 1) {
          s += std::format(" (Level {})", effect_level_req);
        }
      } else if (item->Common.IsStackableEx == Zeal::GameEnums::ItemEffectWorn &&
                 s.find("Effect: Haste (Worn)") != std::string::npos) {
        s = std::format("Effect: Haste: +{}%", item->Common.CastingLevel + 1);
      } else if (item->Common.IsStackableEx == Zeal::GameEnums::ItemEffectClick &&
                 s.find("Casting Time:") != std::string::npos) {
        if (effect_level_req > 1) {
          std::string effect_level_str = std::string("Level: ") + std::to_string(effect_level_req) + std::string(". ");
          s = s.insert(s.find("Casting Time:"), effect_level_str);
        }
      } else if (item->Common.IsStackableEx == Zeal::GameEnums::ItemEffectMustEquipClick &&
                 s.find("(Must Equip") != std::string::npos) {
        if (effect_level_req > 1) {
          std::string effect_level_str = std::string("Level: ") + std::to_string(effect_level_req) + std::string(". ");
          s = s.insert(s.find("(Must Equip") + 1, effect_level_str);
        }
      } else if (item->Common.IsStackableEx == Zeal::GameEnums::ItemEffectCanEquipClick &&
                 s.find("Casting Time:") != std::string::npos) {
        if (effect_level_req > 1) {
          std::string effect_level_str = std::string("Level: ") + std::to_string(effect_level_req) + std::string(". ");
          s = s.insert(s.find("Casting Time:"), effect_level_str);
        }
        s = s.insert(s.find("Casting Time:"), "Can Equip. ");
      }
    }
  }
  if (item->Type == 0 && item->Common.Skill == 0x14 && s.starts_with("Class: ")) {
    s = GetSpellClassLevels(*item, s);
  }
}

static void ApplyInstrumentModifiers(Zeal::GameStructures::_GAMEITEMINFO *item, std::string &s) {
  if (item->Type == 0 && item->Common.BardType != 0 && item->Common.BardValue > 10 && s.ends_with("Instruments") ||
      s.ends_with("Instrument Types")) {
    int modifier = (item->Common.BardValue - 10) * 10;  // 18 = +80%, 24 = +140%
    // s += (std::string(": ") + std::to_string(modifier) + std::string("%"));
    s += std::format(": {}%", modifier);
  }
}

static void ApplyWeaponRatio(Zeal::GameStructures::_GAMEITEMINFO *item, std::string &s) {
  if (item->Common.Damage <= 0 || item->Common.AttackDelay <= 0) return;

  // First handle bane lines to avoid collisions with the generic DMG search.
  if (s.starts_with("Bane DMG: ")) {
    float ratio = (item->Common.Damage + item->Common.BaneDmgAmount) / (float)(item->Common.AttackDelay);
    s += std::format(" ({:.3f})", ratio);
    return;
  }

  size_t pos = s.find("DMG: ");
  if (pos != std::string::npos) {
    pos = s.find(" ", pos + strlen("DMG: "));  // Find next space (if any) after dmg.
    pos = (pos == std::string::npos) ? s.length() : pos;
    float ratio = (float)item->Common.Damage / (float)item->Common.AttackDelay;
    s = s.insert(pos, std::format(" ({:.3f})", ratio));
  }
}

// Cache of all items displayed so we can access them later if needed.
void ItemDisplay::add_to_cache(const Zeal::GameStructures::GAMEITEMINFO *item) {
  // GAMEITEMINFO is a union of different structs with type 0 (common) the largest, so
  // we only cache the common type to ensure the copy below is valid.
  if (item && item->Type == 0) item_cache[item->ID] = *item;
}

void ItemDisplay::handle_set_item(const Zeal::GameStructures::GAMEITEMINFO *item) {
  if (!item) return;
  for (const auto &callback : set_item_callbacks) callback(item);
}

const Zeal::GameStructures::GAMEITEMINFO *ItemDisplay::get_cached_item(int item_id) const {
  auto it = item_cache.find(item_id);
  if (it != item_cache.end()) return &(it->second);
  return nullptr;
}

static void append_effect_description(std::string &line, Zeal::GameStructures::SPELL *spell, BYTE caster_level,
                                      BYTE effect_index) {
  Zeal::GameStructures::GAMECHARINFO *char_info = Zeal::Game::get_char_info();
  if (!char_info) return;

  BYTE min_level;
  BYTE max_level;
  const BYTE highest_casting_level = 65 + GetEffectiveCastingLevelBonus();

  if (IsFixedLevelSpell(spell->ID)) {
    min_level = caster_level;
    max_level = caster_level;
  } else {
    // Find the earliest castable level for the spell (if it has one)
    min_level = 0xFF;
    for (int i = Zeal::GameEnums::ClassTypes::Warrior; i <= Zeal::GameEnums::ClassTypes::Beastlord; i++) {
      if (spell->ClassLevel[i] > 0 && spell->ClassLevel[i] < min_level) min_level = spell->ClassLevel[i];
    }
    if (min_level == 0xFF) min_level = 1;

    // Determine when spell starts scaling
    short value = spell->CalculateAffectChange(char_info, min_level, effect_index);
    for (int lvl = min_level + 1; lvl <= highest_casting_level; lvl++) {
      if (spell->CalculateAffectChange(char_info, lvl, effect_index) == value)
        min_level = lvl;
      else
        break;
    }

    // Determine when spell stops scaling
    value = spell->CalculateAffectChange(char_info, min_level, effect_index);
    max_level = min_level;
    for (int lvl = min_level + 1; lvl <= highest_casting_level; lvl++) {
      short test_value = spell->CalculateAffectChange(char_info, lvl, effect_index);
      if (test_value != value) {
        max_level = lvl;
        value = test_value;
      }
    }
  }

  std::string min_effect_str;
  CalculateEffectAtLevel(min_effect_str, spell, min_level, effect_index);

  if (max_level == min_level) {
    line += min_effect_str;
  } else {
    std::string max_effect_str;
    CalculateEffectAtLevel(max_effect_str, spell, max_level, effect_index);
    line += std::format("{} (L{}) to {} (L{})", min_effect_str.c_str(), min_level, max_effect_str.c_str(), max_level);
  }
}

// Fixes missing effects
static void fix_effect_line(std::string &line, Zeal::GameStructures::SPELL *spell, BYTE caster_level,
                            BYTE effect_index) {
  BYTE effect = spell->Attrib[effect_index];
  BYTE display_index = effect_index + 1;
  switch (effect) {
    case 1:  // Armor class (simplify descriptions to clarify calc effect)
      if (spell->Base[effect_index] < 0) {
        line = std::format("  {}: Decrease AC by ", display_index);
      } else {
        if (Zeal::Game::get_char_info() && Zeal::Game::get_char_info()->is_cloth_caster()) {
          line = std::format("  {}: Increase AC for Cloth Casters by ", display_index);
        } else {
          line = std::format("  {}: Increase AC by ", display_index);
        }
      }
      append_effect_description(line, spell, caster_level, effect_index);
      break;
    case 11:  // Attack Speed (wrong on some spells, particular items with haste spell 998).
      if (spell->Base[effect_index] < 100 || (spell->Max[effect_index] > 0 && spell->Max[effect_index] < 100))
        line = std::format("  {}: Decrease Attack Speed by ", display_index);
      else
        line = std::format("  {}: Increase Attack Speed by ", display_index);
      append_effect_description(line, spell, caster_level, effect_index);
      break;
  }
}

// Help the mathematically challenged by calculating the spell effect value and
// the durations at the casting level and appending it to the string.
static void add_value_at_level(std::string &line, Zeal::GameStructures::SPELL *spell, int level, int bardmodifier = 10,
                               bool is_buff = false) {
  if (!spell || level <= 0) return;
  Zeal::GameStructures::GAMECHARINFO *char_info = Zeal::Game::get_char_info();
  if (!char_info) return;

  bool is_effect = line.starts_with("  ");
  bool is_duration = line.starts_with("Duration:");
  bool is_detrimental = spell->SpellType == 0;
  if (!is_effect && !is_duration) return;

  if (is_duration) {
    short ticks = spell->CalculateSpellDuration(char_info, level);
    if (!is_buff && Zeal::SpellFocusPreview::show_level_duration(line, ticks))
      line += std::format("<c \"#c0c000\"> [{} ticks @ L{}]</c>", ticks, level);  // In yellow.
    return;
  }

  std::smatch effect_index_match;
  static const char *effect_index_pattern_str = "(\\d+):.*";
  static const std::regex effect_index_pattern(effect_index_pattern_str);
  if (std::regex_search(line, effect_index_match, effect_index_pattern)) {
    int effect_index = std::stoi(effect_index_match.str(1)) - 1;
    if (effect_index >= 0 && effect_index <= 11) {
      fix_effect_line(line, spell, level, effect_index);
      bool has_level_range = line.find("(L") != std::string::npos;
      BYTE effect = spell->Attrib[effect_index];
      std::string value1;
      std::string value2;
      if (is_buff) {
        if (!is_detrimental && (has_level_range || spell->IsInstrumentModdableSpellEffect(effect))) {
          CalculateEffectAtLevel(value1, spell, level, effect_index, bardmodifier);
          line += std::format("<c \"#c0c000\"> [{}]</c>", value1.c_str());  // In yellow.
        }
      } else if (spell->IsInstrumentModdableSpellEffect(effect)) {
        CalculateEffectAtLevel(value1, spell, level, effect_index, 10);
        CalculateEffectAtLevel(value2, spell, level, effect_index, GetMaxBardModifier());
        if (has_level_range)
          line += std::format("<c \"#c0c000\"> [{}-{} @ L{}]</c>", value1.c_str(), value2.c_str(),
                              level);  // In yellow.
        else
          line += std::format("<c \"#c0c000\"> [{}-{}]</c>", value1.c_str(), value2.c_str());  // In yellow.
      } else if (has_level_range) {
        CalculateEffectAtLevel(value1, spell, level, effect_index);
        line += std::format("<c \"#c0c000\"> [{} @ L{}]</c>", value1.c_str(), level);  // In yellow.
      }
    }
  }
}

static std::string get_spell_info(int spell_id) {
  // Could add a memory cache, but the file access seems quick enough.
  std::filesystem::path full_filename =
      UISkin::get_zeal_resources_path() / std::filesystem::path("spell_info") / std::filesystem::path("spell_info.txt");
  std::ifstream spell_file;
  spell_file.open(full_filename.c_str());
  if (spell_file.fail()) return "";

  // Scan through file skipping all lines then get the relevant one.
  for (int i = 0; i < spell_id; ++i) {
    spell_file.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    if (spell_file.eof()) return "";
  }
  std::string info;
  if (!std::getline(spell_file, info)) return "";  // Failed to read or no data for this spell id.

  return info;
}

// Appends item focus effects to the item display text if enabled, the item has an effect,
// and the info is available.
static void append_item_focus_info(Zeal::GameUI::ItemDisplayWnd *wnd, Zeal::GameStructures::_GAMEITEMINFO *item) {
  if (!ZealService::get_instance()->item_displays->setting_enhanced_spell_info.get() || !wnd ||
      !wnd->DisplayText.Data || !item || item->Type != 0 || !Zeal::Game::get_self())
    return;

  int focus_spell_id = item ? item->Common.FocusSpellId : 0;
  if (focus_spell_id < 1 || focus_spell_id >= GAME_NUM_SPELLS) return;  // Not a valid focus effect spell ID.

  std::string focus_name = (Zeal::Game::get_spell_mgr() && Zeal::Game::get_spell_mgr()->Spells[focus_spell_id] &&
                            Zeal::Game::get_spell_mgr()->Spells[focus_spell_id]->Name)
                               ? Zeal::Game::get_spell_mgr()->Spells[focus_spell_id]->Name
                               : "";

  if (focus_name.empty()) return;  // Valid focus effects will have names.

  std::string description = get_spell_info(focus_spell_id);
  if (description.empty()) return;  // Failed to read or empty info.

  const std::string stml_line_break = "<BR>";
  std::string label = std::format("<c \"#ff7eff\">{}:</c>", focus_name);  // In pink/purple.
  label = stml_line_break + label + stml_line_break;
  wnd->DisplayText.Append(label.c_str());

  auto lines = Zeal::String::split_text(description, "^");
  for (auto &line : lines) {
    // Hack way to filter for effects based on their lines having a starting space or two.
    const char *prefix = line.starts_with("  ") ? "&nbsp;&nbsp;" : line.starts_with(" 1") ? "&nbsp;" : nullptr;
    if (prefix) {
      line = std::string(prefix) + line + stml_line_break;
      wnd->DisplayText.Append(line.c_str());
    }
  }
  return;
}

namespace FocusPreview = Zeal::SpellFocusPreview;
static FocusPreview::Spell ReadPreviewSpell(const Zeal::GameStructures::SPELL &spell);

static std::string FormatPreviewDuration(int ticks) {
  std::string time;
  if (ticks >= 600) time += std::format("{}h", ticks / 600);
  if ((ticks % 600) >= 10) time += std::format("{}m", (ticks % 600) / 10);
  if (ticks % 10 != 0 || time.empty()) time += std::format("{}s", (ticks % 10) * 6);
  return std::format("{} ticks / {}", ticks, time);
}

// Appends item effects (proc, worn, click, spell scroll) to the item display text
// if enabled and the info is available.
static void append_item_effect_info(Zeal::GameUI::ItemDisplayWnd *wnd, Zeal::GameStructures::_GAMEITEMINFO *item) {
  if (!ZealService::get_instance()->item_displays->setting_enhanced_spell_info.get() || !wnd ||
      !wnd->DisplayText.Data || !item || item->Type != 0 || !Zeal::Game::get_self())
    return;

  Zeal::GameStructures::GAMECHARINFO *char_info = Zeal::Game::get_char_info();
  if (!char_info) return;
  int spell_id = item->Common.SpellIdEx;
  if (spell_id < 1 || spell_id >= GAME_NUM_SPELLS) return;
  Zeal::GameStructures::SPELL *spell =
      Zeal::Game::get_spell_mgr() ? Zeal::Game::get_spell_mgr()->Spells[spell_id] : nullptr;
  if (!spell) return;

  // Items have abbreviated info appended to the display window.
  bool is_spell_scroll = (item && item->Common.Skill == Zeal::GameEnums::ItemTypeSpell);
  bool is_proc_effect = (item && item->Common.Skill != Zeal::GameEnums::ItemTypeSpell &&
                         item->Common.IsStackableEx == Zeal::GameEnums::ItemEffectCombatProc);
  bool is_worn_effect = (item && item->Common.Skill != Zeal::GameEnums::ItemTypeSpell &&
                         item->Common.IsStackableEx == Zeal::GameEnums::ItemEffectWorn);
  bool is_click_effect = (item && item->Common.Skill != Zeal::GameEnums::ItemTypeSpell &&
                          (item->Common.IsStackableEx == Zeal::GameEnums::ItemEffectClick ||
                           item->Common.IsStackableEx == Zeal::GameEnums::ItemEffectMustEquipClick ||
                           item->Common.IsStackableEx == Zeal::GameEnums::ItemEffectExpendable ||
                           item->Common.IsStackableEx == Zeal::GameEnums::ItemEffectCanEquipClick));
  if (!(is_spell_scroll || is_proc_effect || is_worn_effect || is_click_effect))
    return;  // Not an item with a displayable spell effect.

  std::string description = get_spell_info(spell_id);
  if (description.empty()) return;  // Failed to read or no data for this spell id.

  bool detrimental = spell->SpellType == 0;

  const std::string stml_line_break = "<BR>";
  wnd->DisplayText.Append(stml_line_break.c_str());  // Add a line break.

  int level = GetCastingLevel(char_info, spell, item);
  if (!is_spell_scroll)
    wnd->DisplayText.Append(std::format("Effect casting level: {}{}", level, stml_line_break).c_str());

  auto *display = ZealService::get_instance()->item_displays.get();
  int illusion_ticks = 0;
  if (is_click_effect && display->setting_spell_focus_preview.get() &&
      spell->DurationType > 0 && spell->DurationType < 200 && level > 0 && level <= 255) {
    auto preview = ReadPreviewSpell(*spell);
    if (FocusPreview::is_self_illusion(preview)) {
      preview.ticks = spell->CalculateSpellDuration(char_info, static_cast<BYTE>(level));
      FocusPreview::Modifiers modifiers;
      modifiers.reinforcement = char_info->GetAbility(21);
      modifiers.reinforcement_mastery = char_info->GetAbility(113);
      modifiers.illusion_persistence = char_info->GetAbility(55) > 0;
      const int adjusted = FocusPreview::click_illusion_duration(preview, modifiers);
      if (adjusted > 0 && adjusted != preview.ticks) illusion_ticks = adjusted;
    }
  }

  auto lines = Zeal::String::split_text(description, "^");
  for (auto &line : lines) {
    if (line.starts_with("Skill:") || line.starts_with("Mana Cost:") || line.starts_with("Classes:") || line.empty())
      continue;  // Skip redundant lines already in the base display.
    if ((is_click_effect || is_proc_effect || is_worn_effect) && line.starts_with("Cast Time:"))
      continue;  // Skip, shown already for clicks and n/a for worn.
    if ((is_proc_effect || is_worn_effect) && line.starts_with("Range:"))
      continue;  // Skip, range is ignored for procs and worn effects.
    if (!is_spell_scroll && line.starts_with("Recast Time:")) continue;  // Recast doesn't matter for item effects.
    if (line.starts_with("Resist:") && !detrimental) continue;           // Skip resists if not a detrimental spell.
    if (is_worn_effect && (line.starts_with("Target:") || line.starts_with("Duration:")))
      continue;  // Skip, these are also ignored for worn effects.

    add_value_at_level(line, spell, level);
    if (illusion_ticks > 0 && line.starts_with("Duration:")) {
      const auto rgb = FocusPreview::valid_rgb_or_default(display->setting_spell_focus_color.get());
      line += std::format(" <c \"#{:06X}\">({}, before focus)</c>", rgb, FormatPreviewDuration(illusion_ticks));
    }
    if (line.starts_with("  "))
      line = "&nbsp;&nbsp;" + line + stml_line_break;  // Indent effects for items.
    else if (line.starts_with(" 1"))
      line = "&nbsp;" + line + stml_line_break;  // Indent effects 10+ for items.
    else
      line += stml_line_break;
    wnd->DisplayText.Append(line.c_str());
  }

  return;
}

static FocusPreview::Spell ReadPreviewSpell(const Zeal::GameStructures::SPELL &spell) {
  FocusPreview::Spell result;
  result.id = spell.ID;
  result.resist = spell.Resist;
  result.target = spell.TargetType;
  result.type = spell.SpellType;
  result.cast_ms = spell.CastTime;
  result.base_duration = static_cast<int>(spell.DurationValue1);
  result.has_duration = spell.DurationType != 0; // IsBuffSpell: formula can give ticks even with cap 0.
  result.bard_song = spell.IsBardSong();
  if (spell.Name) {
    std::string_view name(spell.Name);
    result.name = name;
    result.special_summon = name == "Manifest Elements" || name == "Call of the Hero";
  }
  for (int i = 0; i < FocusPreview::kEffects; ++i) {
    result.effect[i] = spell.Attrib[i];
    result.base[i] = spell.Base[i];
    int formula = spell.Calc[i];
    result.formula[i] = formula;
    if (formula == 107 || formula == 108 || formula == 120 || formula == 122) result.splurt = true;
  }
  for (int i = 0; i < FocusPreview::kEffects; ++i)
    result.level_decay[i] = FocusPreview::verified_level_decay(result, i);
  return result;
}

static FocusPreview::Selections ReadGearFocus(Zeal::GameStructures::GAMECHARINFO *character,
                                               const FocusPreview::Spell &spell) {
  FocusPreview::Selections selections{};
  auto *spells = Zeal::Game::get_spell_mgr();
  if (!character || !spells) return selections;
  for (int i = 0; i < GAME_NUM_INVENTORY_SLOTS; ++i) {
    if (i == Zeal::GameEnums::EquipSlot::Ammo) continue;
    auto *item = character->InventoryItem[i];
    if (!item || item->Type != 0) continue;
    int id = item->Common.FocusSpellId;
    if (id <= 0 || id >= GAME_NUM_SPELLS || !spells->Spells[id]) continue;
    const auto focus = ReadPreviewSpell(*spells->Spells[id]);
    FocusPreview::consider(selections, spell, focus);
  }
  return selections;
}

// AA client IDs are eqmacid, not server skill_id. Verified against the
// Project Quarm 2026-10-25 database altadv_vars and aa_effects tables.
static FocusPreview::Modifiers ReadSpellModifiers(Zeal::GameStructures::GAMECHARINFO *character,
                                                 const Zeal::GameStructures::SPELL &source,
                                                 const FocusPreview::Spell &spell) {
  FocusPreview::Modifiers m;
  m.gear = ReadGearFocus(character, spell);
  using namespace Zeal::GameEnums;
  int skill = -1;
  switch (source.Skill) {
    case SkillAbjuration: skill = SkillSpecializeAbjure; break;
    case SkillAlteration: skill = SkillSpecializeAlteration; break;
    case SkillConjuration: skill = SkillSpecializeConjuration; break;
    case SkillDivination: skill = SkillSpecializeDivination; break;
    case SkillEvocation: skill = SkillSpecializeEvocation; break;
  }
  if (skill >= 0 && skill < GAME_NUM_SKILLS && character->Skills[skill] <= 252)
    m.spec = character->Skills[skill];
  m.caster_class = character->Class;
  m.caster_level = character->Level;
  m.mastery = character->GetAbility(20);
  m.deftness = character->GetAbility(27);
  m.quick_evac = character->GetAbility(42);
  m.quick_damage = character->GetAbility(44);
  m.quick_buff = character->GetAbility(48);
  m.quick_summon = character->GetAbility(223);
  m.fury = character->GetAbility(23);
  m.reinforcement = character->GetAbility(21);
  m.reinforcement_mastery = character->GetAbility(113);
  // Oct 25 DB: Permanent Illusion, server AA 158, eqmacid 55, SPA 238.
  m.illusion_persistence = character->GetAbility(55) > 0;
  m.healing_adept = character->GetAbility(18);
  m.advanced_healing_adept = character->GetAbility(146);
  m.fury_mastery = character->GetAbility(114);
  m.fury_magic = character->GetAbility(215);
  m.fury_magic_mastery = character->GetAbility(216);
  m.healing_gift = character->GetAbility(19);
  m.advanced_healing_gift = character->GetAbility(147);
  if (m.caster_class == ClassTypes::Wizard) {
    auto *labels = ZealService::get_instance()->labels_hook.get();
    std::string value;
    if (labels) {
      labels->GetLabel(10, value);
      m.caster_int = FocusPreview::read_stat(value);
      value.clear();
      labels->GetLabel(7, value);
      m.caster_dex = FocusPreview::read_stat(value);
    }
  }
  auto *spells = Zeal::Game::get_spell_mgr();
  int count = character->GetMaxBuffs();
  if (!spells || count < 1 || count > 30) {
    for (auto &f : m.buffs) {
      f.unresolved = true;
      f.unresolved_names.emplace_back("Active buff data unavailable");
    }
    return m;
  }
  for (int slot = 0; slot < count; ++slot) {
    auto *buff = character->GetBuff(static_cast<WORD>(slot));
    if (!buff || !buff->BuffType || buff->SpellId < 1 || buff->SpellId >= GAME_NUM_SPELLS) continue;
    auto *effect = spells->Spells[buff->SpellId];
    if (!effect) continue;
    if (effect->Name && std::string_view(effect->Name) == "Epoch Conviction") m.epoch_conviction = true;
    FocusPreview::consider_buff(m.buffs, spell, ReadPreviewSpell(*effect));
  }
  return m;
}

static std::string FormatFocusBounds(FocusPreview::Bounds bounds) {
  if (bounds.low == bounds.high) return std::format("{}", bounds.low);
  return std::format("{}-{}", bounds.low, bounds.high);
}

// The adjustment is a caster-side preview. Never display it for existing
// buffs (which may have been cast by another character), item clicks or procs.
static void AppendFocusPreview(std::string &line, Zeal::GameStructures::SPELL *spell,
                               Zeal::GameStructures::GAMECHARINFO *character,
                               const FocusPreview::Spell &preview, const FocusPreview::Modifiers &focus,
                               int rgb, bool &shown) {
  std::string value;
  const int mana = FocusPreview::specialized_cost(spell->Mana, focus.spec, focus.mastery);
  const int cast = FocusPreview::combined_cast(preview, focus);
  const int range = focus.total(FocusPreview::Range);
  const int duration = FocusPreview::combined_duration(preview, focus);
  if (line.starts_with("Mana Cost:") && spell->Mana > 0) {
    if (focus.unresolved(FocusPreview::Mana)) {
      // Show the independently known specialization/AA result, not a guessed
      // final cost when a potentially applicable focus is unresolved.
      if (mana != spell->Mana) value = std::format("specialization/AA only: {}", mana);
    } else if (mana != spell->Mana || focus.total(FocusPreview::Mana) > 0) {
      value = FormatFocusBounds(FocusPreview::combined_mana(spell->Mana, focus));
    }
  } else if (line.starts_with("Cast Time:") && spell->CastTime > 0 && !focus.unresolved(FocusPreview::Haste) && cast != preview.cast_ms) {
    value = std::format("{:.2f}s", cast / 1000.0);
  } else if (line.starts_with("Range:") && spell->Range > 0 && range > 0 && !focus.unresolved(FocusPreview::Range) && preview.target != 6) {
    value = std::format("{:.1f}", FocusPreview::range(spell->Range, range));
  } else if (line.starts_with("Duration:") && FocusPreview::supports_duration_preview(preview) &&
             duration != preview.ticks && !focus.unresolved(FocusPreview::Duration) &&
             spell->DurationType > 0 && spell->DurationType < 200) {
    value = FormatPreviewDuration(duration);
    if (FocusPreview::is_self_illusion(preview)) value += ", self cast";
    else if (FocusPreview::has_effect(preview, 58) && focus.illusion_persistence) value += ", other target";
  } else {
    const int index = FocusPreview::effect_index(line);
    // Normal CurrentHP only. Percent heals, complete heals, HP once,
    // splurt damage and HoT healing need separate server rules.
    if (index >= 0 && spell->Attrib[index] == FocusPreview::kCurrentHP && !preview.splurt) {
      int hp = spell->CalculateAffectChange(character, static_cast<BYTE>(character->Level), static_cast<BYTE>(index));
      if (hp < 0 && preview.type == 0 && preview.target != 6 && !focus.unresolved(FocusPreview::Damage) && focus.total(FocusPreview::Damage) > 0) {
        value = FormatFocusBounds(FocusPreview::combined_power(-hp, FocusPreview::Damage, focus));
        if (preview.has_duration) value += "/tick";
      } else if (hp > 0 && preview.type != 0 && !preview.has_duration && !focus.unresolved(FocusPreview::Heal) &&
                 (focus.total(FocusPreview::Heal) > 0 || FocusPreview::heal_aa(preview, focus) > 0)) {
        value = FormatFocusBounds(FocusPreview::combined_power(hp, FocusPreview::Heal, focus, FocusPreview::heal_aa(preview, focus)));
      }
    }
  }
  if (!value.empty()) {
    line += std::format(" <c \"#{:06X}\">({})</c>", FocusPreview::valid_rgb_or_default(rgb), value);
    shown = true;
  }
}

// If enabled and the info is available, replace all of the text in the spell
// display box with information from the spell_info.txt file.
static bool UpdateSetSpellTextEnhanced(Zeal::GameUI::ItemDisplayWnd *wnd, int spell_id, bool buff = false) {
  if (!ZealService::get_instance()->item_displays->setting_enhanced_spell_info.get() || !wnd ||
      !wnd->DisplayText.Data || !Zeal::Game::get_self())
    return false;

  Zeal::GameStructures::GAMECHARINFO *char_info = Zeal::Game::get_char_info();
  if (!char_info) return false;
  if (spell_id < 1 || spell_id >= GAME_NUM_SPELLS) return false;
  if (!Zeal::Game::get_spell_mgr()) return false;
  Zeal::GameStructures::SPELL *spell = Zeal::Game::get_spell_mgr()->Spells[spell_id];
  if (!spell) return false;

  bool is_detrimental = spell->SpellType == 0;
  int level = GetCastingLevel(char_info, spell);
  int bardmodifier = 10;

  if (buff && !is_detrimental) {
    int max_buffs = char_info->GetMaxBuffs();
    for (int i = 0; i < max_buffs; i++) {
      Zeal::GameStructures::_GAMEBUFFINFO *buff = char_info->GetBuff(i);
      if (buff && buff->SpellId == spell_id) {
        level = buff->CasterLevel;
        bardmodifier = buff->Modifier;
        break;
      }
    }
  }

  std::string description = get_spell_info(spell_id);
  if (description.empty()) return false;  // Failed to read or no data for this spell id.

  const std::string stml_line_break = "<BR>";
  wnd->DisplayText.Set("");  // Replace the SetSpell text entirely with the blob.

  auto lines = Zeal::String::split_text(description, "^");
  auto *display = ZealService::get_instance()->item_displays.get();
  bool gear_preview = !buff && display->setting_spell_focus_preview.get() &&
                      char_info->Class >= 1 && char_info->Class <= 15;
  FocusPreview::Spell preview{};
  FocusPreview::Modifiers focus{};
  bool focus_shown = false;
  if (gear_preview) {
    preview = ReadPreviewSpell(*spell);
    preview.level = spell->ClassLevel[char_info->Class];
    gear_preview = preview.level > 0 && preview.level <= char_info->Level && !preview.bard_song;
    if (gear_preview) {
      preview.ticks = spell->CalculateSpellDuration(char_info, static_cast<BYTE>(char_info->Level));
      focus = ReadSpellModifiers(char_info, *spell, preview);
    }
  }
  for (auto &line : lines) {
    if (line.starts_with("Resist:") && !is_detrimental) continue;  // Skip resists if not a detrimental spell.

    add_value_at_level(line, spell, level, bardmodifier, buff);
    if (gear_preview)
      AppendFocusPreview(line, spell, char_info, preview, focus, display->setting_spell_focus_color.get(), focus_shown);
    line += stml_line_break;
    wnd->DisplayText.Append(line.c_str());
  }
  bool periodic_shown = false;
  if (gear_preview && preview.has_duration && preview.ticks > 0 &&
      spell->DurationType > 0 && spell->DurationType < 200 && !preview.splurt) {
    std::array<int, FocusPreview::kEffects> hp{};
    for (int i = 0; i < FocusPreview::kEffects; ++i) {
      if (preview.effect[i] != FocusPreview::kCurrentHP &&
          preview.effect[i] != FocusPreview::kHealOverTime) continue;
      hp[i] = spell->CalculateAffectChange(char_info, static_cast<BYTE>(char_info->Level),
                                           static_cast<BYTE>(i));
    }
    const auto totals = FocusPreview::periodic_totals(preview, focus, hp);
    const auto rgb = FocusPreview::valid_rgb_or_default(display->setting_spell_focus_color.get());
    auto append_total = [&](const FocusPreview::PeriodicTotal &total, const char *label) {
      if (total.base <= 0) return;
      std::string line = std::format("{}: {}", label, total.base);
      if (total.changed()) {
        const auto value = total.low == total.high ? std::format("{}", total.low) :
                                                   std::format("{}-{}", total.low, total.high);
        line += std::format(" <c \"#{:06X}\">({})</c>", rgb, value);
      } else if (!total.focused_known) {
        line += " (adjusted total unavailable)";
      }
      wnd->DisplayText.Append((line + "<BR>").c_str());
      periodic_shown = true;
      focus_shown = true;
    };
    append_total(totals.damage, totals.damage.periodic_only ? "Total Damage (DoT only)" : "Total Damage");
    append_total(totals.healing, totals.healing.periodic_only ? "Total Healing (HoT only)" : "Total Healing");
  }
  if (gear_preview) {
    auto kind = FocusPreview::crit_kind(preview);
    // These special AA attacks have server-specific handling outside this preview.
    if (spell->Name && (std::string_view(spell->Name) == "Manaburn" ||
                        std::string_view(spell->Name) == "Lifeburn" ||
                        std::string_view(spell->Name) == "Improved Harm Touch"))
      kind = FocusPreview::CritKind::None;
    if (kind != FocusPreview::CritKind::None) {
      const auto crit = FocusPreview::critical_chance(kind, focus);
      const char *name = kind == FocusPreview::CritKind::Direct ? "Total spell critical chance" :
                         kind == FocusPreview::CritKind::Dot ? "DoT critical chance (per tick)" :
                         "Direct heal critical chance";
      const auto rgb = FocusPreview::valid_rgb_or_default(display->setting_spell_focus_color.get());
      std::string detail = std::format("AA {}%", crit.aa);
      if (kind == FocusPreview::CritKind::Direct && focus.caster_class == Zeal::GameEnums::ClassTypes::Wizard && focus.caster_level >= 12)
        detail += crit.innate_known ? std::format(" | Innate {:.2f}% (second roll)", crit.innate) : " | Innate unavailable";
      wnd->DisplayText.Append(std::format("<BR>{}: <c \"#{:06X}\">{:.2f}%</c>{} ({})<BR>",
          name, rgb, crit.total, crit.innate_known ? "" : " known", detail).c_str());
      if (kind == FocusPreview::CritKind::Direct) {
        for (int i = 0; i < FocusPreview::kEffects; ++i) {
          if (preview.effect[i] != FocusPreview::kCurrentHP || preview.base[i] >= 0) continue;
          const int hp = spell->CalculateAffectChange(
              char_info, static_cast<BYTE>(char_info->Level), static_cast<BYTE>(i));
          if (hp >= 0) break;
          const auto damage = FocusPreview::direct_crit_damage(preview, focus, -hp);
          if (damage.ordinary_available)
            wnd->DisplayText.Append(std::format("AA critical damage: <c \"#{:06X}\">{}</c><BR>",
                rgb, FormatFocusBounds(damage.ordinary)).c_str());
          if (damage.innate_available)
            wnd->DisplayText.Append(std::format("Innate critical damage: <c \"#{:06X}\">{}</c><BR>",
                rgb, FormatFocusBounds(damage.innate)).c_str());
          break;
        }
      }
      focus_shown = true;
    }
  }
  if (gear_preview && focus_shown)
    wnd->DisplayText.Append("<BR><c \"#A0A0A0\">Estimate: gear, supported AAs, specialization and active focus buffs. Excludes resists and target effects.</c><BR>");
  if (periodic_shown)
    wnd->DisplayText.Append("<c \"#A0A0A0\">Periodic totals use displayed ticks per target, before crits or overhealing. Actual tick count may vary.</c><BR>");
  if (gear_preview) {
    std::vector<std::string> unresolved_names;
    auto append_names = [&](const FocusPreview::Selections &pool) {
      for (const auto &selection : pool) {
        if (!selection.unresolved) continue;
        for (const auto &name : selection.unresolved_names)
          if (std::find(unresolved_names.begin(), unresolved_names.end(), name) == unresolved_names.end())
            unresolved_names.push_back(name);
      }
    };
    append_names(focus.gear);
    append_names(focus.buffs);
    if (!unresolved_names.empty()) {
      std::string unresolved;
      for (const auto &name : unresolved_names) {
        if (!unresolved.empty()) unresolved += ", ";
        // Spell names are client data, not STML markup.
        for (char c : name) {
          if (c == '<') unresolved += "&lt;";
          else if (c == '>') unresolved += "&gt;";
          else if (c == '&') unresolved += "&amp;";
          else unresolved += c;
        }
      }
      wnd->DisplayText.Append(std::format("<c \"#C0C000\">Unverified focus: {}.</c><BR>", unresolved));
    }
  }

  return true;
}

// Appends the meal or drink duration if applicable.
static void ApplyMealTime(Zeal::GameStructures::_GAMEITEMINFO *item, std::string &s) {
  const BYTE kSkillMeal = 0xe;
  const BYTE kSkillDrink = 0xf;
  if (item->Type != 0 || (item->Common.Skill != kSkillMeal && item->Common.Skill != kSkillDrink)) return;

  static constexpr std::array<const char *, 7> kSuffixes = {" snack.",  " meal.",  " feast!", " meal!",
                                                            " wetter.", " drink.", " drink!"};
  for (const auto suffix : kSuffixes) {
    if (s.ends_with(suffix)) {
      s += std::format(" ({})", item->Common.CastTime);
      return;
    }
  }
}

// Generate our customized item description text.
void UpdateSetItemText(Zeal::GameUI::ItemDisplayWnd *wnd, Zeal::GameStructures::_GAMEITEMINFO *item) {
  if (!item || wnd->DisplayText.Data == nullptr) return;

  // Split the existing text into separate lines, release it, and then update line by line.
  const std::string stml_line_break = "<BR>";
  auto strings = Zeal::String::split_text(std::string(wnd->DisplayText), stml_line_break);
  wnd->DisplayText.Set("");
  for (auto &s : strings) {
    // Perform partial iteminfo filtering in combination with substrings.
    ApplySpellInfo(item, s);
    ApplyInstrumentModifiers(item, s);
    ApplyWeaponRatio(item, s);
    ApplyMealTime(item, s);
    ApplyRestictionHighlight(item, s);
    s += stml_line_break;
    wnd->DisplayText.Append(s.c_str());
  }
  if (item->NoDrop != 0) wnd->DisplayText.Append("Value: " + CopperToAll(item->Cost) + stml_line_break);

  append_item_effect_info(wnd, item);
  append_item_focus_info(wnd, item);
}

void __fastcall SetItem(Zeal::GameUI::ItemDisplayWnd *wnd, int unused, Zeal::GameStructures::_GAMEITEMINFO *item,
                        bool show) {
  ZealService::get_instance()->hooks->hook_map["SetItem"]->original(SetItem)(wnd, unused, item, show);

  if (ZealService::get_instance() && ZealService::get_instance()->item_displays) {
    ZealService::get_instance()->item_displays->add_to_cache(item);
    ZealService::get_instance()->item_displays->handle_set_item(item);
  }

  // The callers of SetItem always call Activate() on it immediately after which includes
  // a call to update the window text, so we just need to update the DisplayText here.
  UpdateSetItemText(wnd, item);
}

static std::string get_target_type_string(int target_type) {
  const char *type = nullptr;
  switch (target_type) {
    case 3:
    case 41:  // Bard songs at least.
      type = "Group";
      break;
    case 4:
      type = "Area of effect (Point blank)";
      break;
    case 5:
      type = "Single";
      break;
    case 6:
      type = "Self";
      break;
    case 8:
      type = "Area of effect (Targeted)";
      break;
    case 9:
      type = "Animal";
      break;
    case 10:
      type = "Undead";
      break;
    case 11:
      type = "Summoned";
      break;
    case 14:
      type = "Pet";
      break;
    case 16:
      type = "Plant";
      break;
    default:
      break;
  }
  if (!type) return std::format("Target: Unknown ({})", target_type);
  return std::string("Target: ") + std::string(type);
}

// Optional last line with the spell id, which buff blockers and other id-based tools need.
static void AppendSpellId(Zeal::GameUI::ItemDisplayWnd *wnd, int spell_id) {
  if (ZealService::get_instance()->item_displays->setting_show_spell_id.get() && wnd->DisplayText.Data)
    wnd->DisplayText.Append(std::format("Spell ID: {}<BR>", spell_id));
}

void UpdateSetSpellText(Zeal::GameUI::ItemDisplayWnd *wnd, int spell_id, bool buff) {
  if (UpdateSetSpellTextEnhanced(wnd, spell_id, buff)) {
    AppendSpellId(wnd, spell_id);
    return;
  }

  auto *spell_mgr = Zeal::Game::get_spell_mgr();
  if (!spell_mgr || spell_id < 1 || spell_id >= GAME_NUM_SPELLS || wnd->DisplayText.Data == nullptr) return;

  const auto *sp_data = Zeal::Game::get_spell_mgr()->Spells[spell_id];
  if (!sp_data) return;

  const std::string stml_line_break = "<BR>";
  wnd->DisplayText.Append(get_target_type_string(sp_data->TargetType) + stml_line_break);

  if (sp_data->Resist >= 0 && sp_data->Resist < 6) {
    const char *resist_lut[6] = {"Unresistable", "Magic", "Fire", "Cold", "Poison", "Disease"};  // No chromatic yet
    std::string resist_type(resist_lut[sp_data->Resist]);
    // std::string resist_adj = std::format(" ({:+d})", sp_data->ResistAdj);  // Unexpected values.
    wnd->DisplayText.Append("Resist: " + resist_type + stml_line_break);
  }
  if (sp_data->SpellType == 0) wnd->DisplayText.Append(std::string("Detrimental") + stml_line_break);
  if (sp_data->Location > 0 && sp_data->Location < 3)
    wnd->DisplayText.Append(std::string("Location: ") +
                            std::string((sp_data->Location == 1) ? "Outdoors" : "Dungeons") + stml_line_break);
  AppendSpellId(wnd, spell_id);
}

void __fastcall SetSpell(Zeal::GameUI::ItemDisplayWnd *wnd, int unused, int spell_id, bool show, int unknown) {
  ZealService *zeal = ZealService::get_instance();
  bool buff = !show;  // Buff bar sets show to false.
  if (!show)          // Allow enhanced spell info to enable show (else blank).
    show = ZealService::get_instance()->item_displays->setting_enhanced_spell_info.get();
  zeal->hooks->hook_map["SetSpell"]->original(SetSpell)(wnd, unused, spell_id, show, unknown);
  UpdateSetSpellText(wnd, spell_id, buff);
}

void ItemDisplay::CleanUI() {
  mouseover_clean_ui();  // Releases the borrowed mouseover_window pointer before we destroy it.

  for (auto &w : windows) {
    if (w) {
      if (w->IsVisible)  // Should never happen.
        w->Deactivate();

      if (reinterpret_cast<uint32_t>(w->vtbl) != Zeal::GameUI::ItemDisplayWnd::kDefaultVTableAddr)
        w->DeleteCustomVTable();
      w->Destroy();
    }
  }
  windows.clear();

  if (mouseover_window) {
    if (mouseover_window->IsVisible) mouseover_window->Deactivate();
    if (reinterpret_cast<uint32_t>(mouseover_window->vtbl) != Zeal::GameUI::ItemDisplayWnd::kDefaultVTableAddr)
      mouseover_window->DeleteCustomVTable();
    mouseover_window->Destroy();
    mouseover_window = nullptr;
  }

  item_cache.clear();
}

void ItemDisplay::DeactivateUI() {
  for (auto &w : windows) {
    if (w && w->IsVisible) w->Deactivate();  // Calls show(0) and clears IsActivated.
  }
  mouseover_deactivate_ui();
}

// Response handler for OP_LinkRequest that calls SetItem and Activate().
void __cdecl msg_request_inspect_item(Zeal::GameStructures::_GAMEITEMINFO *item) {
  auto *default_item_display_wnd = Zeal::Game::Windows->ItemWnd;  // Cache the default.
  auto *wnd = ZealService::get_instance()->item_displays->get_available_window(item);
  if (!wnd) {
    ZealService::get_instance()->hooks->hook_map["msg_request_inspect_item"]->original(msg_request_inspect_item)(item);
    return;
  }
  Zeal::Game::Windows->ItemWnd = wnd;
  if (Zeal::Game::Windows->ItemWnd->IsVisible) Zeal::Game::Windows->ItemWnd->Deactivate();   // Avoid double activation.

  ZealService::get_instance()->hooks->hook_map["msg_request_inspect_item"]->original(msg_request_inspect_item)(item);
  Zeal::Game::Windows->ItemWnd = default_item_display_wnd;  // Restore.
}

// Replaces the default vtable callback to allow temporarily replacing the global pointer.
static int __fastcall InvSlotWnd_HandleLButtonUp(Zeal::GameUI::InvSlotWnd *wnd, int unused_edx, int mouse_x,
                                                 int mouse_y, unsigned int flags) {
  // If there is an item, modify the ItemWnd global pointer to point to one of our windows.
  auto *default_item_display_wnd = Zeal::Game::Windows->ItemWnd;

  if (wnd->IsActive && wnd->invSlot && wnd->invSlot->Item) {
    auto *display_wnd = ZealService::get_instance()->item_displays->get_available_window(wnd->invSlot->Item);
    if (display_wnd) Zeal::Game::Windows->ItemWnd = display_wnd;
  }

  if (Zeal::Game::Windows->ItemWnd && Zeal::Game::Windows->ItemWnd->IsVisible)
    Zeal::Game::Windows->ItemWnd->Deactivate();  // Avoid double activation.

  int result = wnd->HandleLButtonUp(mouse_x, mouse_y, flags);

  Zeal::Game::Windows->ItemWnd = default_item_display_wnd;
  return result;
}

static int __fastcall CastSpellWnd_WndNotification(Zeal::GameUI::CastSpellWnd *wnd, int unused_edx,
                                                   Zeal::GameUI::BasicWnd *src_wnd, int param_2, void *param_3) {
  // Forward all messages except for left mouse click messages with the alt key depressed.
  if (param_2 != 1 || !Zeal::Game::get_wnd_manager() || !Zeal::Game::get_wnd_manager()->AltKeyState)
    return wnd->WndNotification(src_wnd, param_2, param_3);

  // Temporarily modify the ItemWnd global pointer to point to one of our windows.
  auto *default_item_display_wnd = Zeal::Game::Windows->ItemWnd;
  auto *display_wnd = ZealService::get_instance()->item_displays->get_available_window();
  if (!display_wnd) return wnd->WndNotification(src_wnd, param_2, param_3);

  Zeal::Game::Windows->ItemWnd = display_wnd;
  // The HandleSpellInfoDisplay() will toggle off a visible window, so deactivate it if needed.
  if (display_wnd->IsVisible) display_wnd->Deactivate();
  wnd->HandleSpellInfoDisplay(src_wnd);

  Zeal::Game::Windows->ItemWnd = default_item_display_wnd;
  return 0;
}

static int __fastcall SpellBookWnd_WndNotification(Zeal::GameUI::SpellBookWnd *wnd, int unused_edx,
                                                   Zeal::GameUI::BasicWnd *src_wnd, int param_2, void *param_3) {
  // Forward all messages except for left mouse click messages with the alt key depressed.
  if (param_2 != 1 || !Zeal::Game::get_wnd_manager() || !Zeal::Game::get_wnd_manager()->AltKeyState)
    return wnd->WndNotification(src_wnd, param_2, param_3);

  // Temporarily modify the ItemWnd global pointer to point to one of our windows.
  auto *default_item_display_wnd = Zeal::Game::Windows->ItemWnd;
  auto *display_wnd = ZealService::get_instance()->item_displays->get_available_window();

  if (!display_wnd) return wnd->WndNotification(src_wnd, param_2, param_3);
  Zeal::Game::Windows->ItemWnd = display_wnd;

  // The DisplaySpellInfo() will toggle off a visible window, so deactivate it if needed.
  if (display_wnd->IsVisible) display_wnd->Deactivate();

  // Invoke CSpellBookWnd::DisplaySpellInfo() which calls SetSpell() and activates.
  wnd->DisplaySpellInfo(src_wnd);

  Zeal::Game::Windows->ItemWnd = default_item_display_wnd;
  return 0;
}

ItemDisplay::ItemDisplay(ZealService *zeal) {
  if (!Zeal::Game::is_new_ui()) return;  // Old UI not supported.

  windows.clear();
  zeal->hooks->Add("SetItem", 0x423640, SetItem, hook_type_detour);    // CItemDisplayWnd::SetItem
  zeal->hooks->Add("SetSpell", 0x425957, SetSpell, hook_type_detour);  // CItemDisplayWnd::SetSpell
  zeal->hooks->Add("msg_request_inspect_item", 0x004e81c6, msg_request_inspect_item, hook_type_detour);
  zeal->callbacks->AddGeneric([this]() { InitUI(); }, callback_type::InitUI);
  zeal->callbacks->AddGeneric([this]() { CleanUI(); }, callback_type::CleanUI);
  zeal->callbacks->AddGeneric([this]() { DeactivateUI(); }, callback_type::DeactivateUI);
  zeal->commands_hook->Add("/spellid", {}, "Toggles (or sets on / off) the spell id line in spell info windows.",
                           [this](std::vector<std::string> &args) {
                             if (args.size() == 1)
                               setting_show_spell_id.toggle();
                             else if (args.size() == 2 && (args[1] == "on" || args[1] == "off"))
                               setting_show_spell_id.set(args[1] == "on");
                             else {
                               Zeal::Game::print_chat("Usage: /spellid [on|off]");
                               return true;
                             }
                             Zeal::Game::print_chat("Spell ID in spell info: %s",
                                                    setting_show_spell_id.get() ? "on" : "off");
                             return true;
                           });
  zeal->commands_hook->Add("/spellfocus", {}, "Toggles caster-focused estimates in spell information.",
      [this](std::vector<std::string> &args) {
        if (args.size() >= 2 && Zeal::String::compare_insensitive(args[1], "color")) {
          int rgb = FocusPreview::valid_rgb_or_default(setting_spell_focus_color.get());
          bool valid = false;
          if (args.size() == 2) valid = true;
          else if (args.size() == 3 && Zeal::String::compare_insensitive(args[2], "reset")) {
            rgb = FocusPreview::kDefaultRgb;
            valid = true;
          } else if (args.size() == 3) valid = FocusPreview::parse_hex(args[2], rgb);
          else if (args.size() == 5) valid = FocusPreview::parse_rgb(args[2], args[3], args[4], rgb);
          if (!valid) {
            Zeal::Game::print_chat("Usage: /spellfocus color [R G B | RRGGBB | reset]");
            return true;
          }
          if (args.size() > 2) setting_spell_focus_color.set(rgb);
          Zeal::Game::print_chat("Spell focus color: #%06X (RGB %d %d %d); reopen spell info.",
              static_cast<unsigned int>(rgb), (rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
          return true;
        }
        if (args.size() == 1) setting_spell_focus_preview.toggle();
        else if (args.size() == 2 && Zeal::String::compare_insensitive(args[1], "on")) setting_spell_focus_preview.set(true);
        else if (args.size() == 2 && Zeal::String::compare_insensitive(args[1], "off")) setting_spell_focus_preview.set(false);
        else {
          Zeal::Game::print_chat("Usage: /spellfocus [on|off|color]");
          return true;
        }
        Zeal::Game::print_chat("Spell focus preview: %s; reopen spell info.",
                               setting_spell_focus_preview.get() ? "ON" : "OFF");
        return true;
      });
  zeal->callbacks->AddGeneric(
      [this]() {
        if (!windows.empty()) {
          // Zoning: CleanUI/InitUI won't fire, so manually re-run mouseover hooks.
          mouseover_clean_ui();
          mouseover_init_ui();
        }
      },
      callback_type::EnterZone);

  // Modify the Alt + Left Mouse click SetItem() related callback of CInvSlotWnd.
  auto *inv_slot_wnd_vtable = Zeal::GameUI::InvSlotWnd::default_vtable;
  mem::unprotect_memory(inv_slot_wnd_vtable, sizeof(*inv_slot_wnd_vtable));
  inv_slot_wnd_vtable->HandleLButtonUp = InvSlotWnd_HandleLButtonUp;
  mem::reset_memory_protection(inv_slot_wnd_vtable);

  // Modify the Alt + Left Mouse click SetItem() related callback of CastSpellWnd.
  auto *spell_gems_wnd_vtable = Zeal::GameUI::CastSpellWnd::default_vtable;
  mem::unprotect_memory(spell_gems_wnd_vtable, sizeof(*spell_gems_wnd_vtable));
  spell_gems_wnd_vtable->WndNotification = CastSpellWnd_WndNotification;
  mem::reset_memory_protection(spell_gems_wnd_vtable);

  // Modify the Alt + Left Mouse click SetItem() related callback of SpellBookWnd.
  auto *spell_book_wnd_vtable = Zeal::GameUI::SpellBookWnd::default_vtable;
  mem::unprotect_memory(spell_book_wnd_vtable, sizeof(*spell_book_wnd_vtable));
  spell_book_wnd_vtable->WndNotification = SpellBookWnd_WndNotification;
  mem::reset_memory_protection(spell_book_wnd_vtable);

  // Mouseover: /mouseover command, InvSlotWnd hooks and per-frame check.
  mouseover_init_hooks(zeal);

  // Not bothering to modify these windows (Retain default behavior using the default ItemDisplayWnd).
  // CBuffWindow: Alt + Left click toggles persistent one at a time, Right click is temporary.
  // CHotButtonWnd: Right click does a temporary pop-up.
}

ItemDisplay::~ItemDisplay() {}

// Notes:
//  - Besides CInvSlotWnd, the global ItemDisplayWnd is accessed in:
//   - CBuffWindow::HandleSpellInfoDisplay: InvSlotWnd sends 0x17 or 0x19 to WndNotification (probably)
//   - CCastSpellWnd::WndNotification responding to Alt+1 or 0x17 and 0x19. CSpellGemWnd::HandleLButtonUp
//   - CCastSpellWnd::HandleSpellInfoDisplay called by WndNotification
//   - CDisplay::NewUIProcessEscape
//   - CHotButtonWnd::WndNotification: Responding to 0x17 or 0x19.
//   - CSpellBookWnd::DisplaySpellInfo: Through WndNotification of Alt+1, 0x17, or 0x19.

// Deprecated patches:
//
// Setting spell was toggling the item display window unlike items. These disable that.
// mem::write<BYTE>(0x4090AB, 0xEB);
// mem::write<BYTE>(0x40a4c4, 0xEB);

// There are three separate calls to SetItem() in the client and each of those feed in the
// Zeal::Game::Windows->ItemWnd to both SetItem() and an Activate() immediately after.
// The patches below disable the Activate() call afterwards.
// mem::set(0x421EBF, 0x90, 14); // Disables in CInvSlotWnd::HandleLButtonUp.
// mem::set(0x4229BE, 0x90, 14); // Disables in CInvSlot::HandleRButtonHeld().
// mem::set(0x4e81e0, 0x90, 14); // Disables in OP_ItemLinkResponse message from the server.
