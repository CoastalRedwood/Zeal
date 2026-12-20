#pragma once

#include <array>
#include <utility>
#include <cstdint>
#include <string_view>
#include <charconv>
#include <string>
#include <vector>

namespace Zeal::SpellFocusPreview {
// Color validation for the spell tooltip setting, independent of other UI features.
constexpr int kDefaultRgb = 0x54baff;
constexpr int valid_rgb_or_default(int value) {
  return value >= 0 && value <= 0xffffff ? value : kDefaultRgb;
}

inline bool parse_channel(std::string_view text, int &channel) {
  if (text.empty()) return false;
  int value = 0;
  const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
  if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size() || value < 0 || value > 255)
    return false;
  channel = value;
  return true;
}
inline bool parse_rgb(std::string_view r, std::string_view g, std::string_view b, int &rgb) {
  int red = 0, green = 0, blue = 0;
  if (!parse_channel(r, red) || !parse_channel(g, green) || !parse_channel(b, blue)) return false;
  rgb = (red << 16) | (green << 8) | blue;
  return true;
}
inline bool parse_hex(std::string_view hex, int &rgb) {
  if (hex.starts_with("#")) hex.remove_prefix(1);
  else if (hex.starts_with("0x") || hex.starts_with("0X")) hex.remove_prefix(2);
  if (hex.size() != 6) return false;
  int value = 0;
  const auto parsed = std::from_chars(hex.data(), hex.data() + hex.size(), value, 16);
  if (parsed.ec != std::errc{} || parsed.ptr != hex.data() + hex.size() || value < 0 || value > 0xffffff)
    return false;
  rgb = value;
  return true;
}

constexpr int kEffects = 12;
constexpr int kCurrentHP = 0;
constexpr int kCurrentHPOnce = 79;
constexpr int kHealOverTime = 100;
constexpr int kBlank = 254;
enum Kind { Damage, Heal, Haste, Duration, Range, Mana, Count };
enum class Match { No, Yes, Unverified };

struct Spell {
  int id = 0, level = 0, resist = 0, target = 0, type = 0;
  std::string_view name{};
  int cast_ms = 0, ticks = 0;
  // Raw DB buffduration (client DurationValue1), separate from formula-derived ticks.
  // -1 preserves synthetic callers which supply only has_duration.
  int base_duration = -1;
  bool has_duration = false, bard_song = false, splurt = false, special_summon = false;
  std::array<int, kEffects> effect{};
  std::array<int, kEffects> base{};
  std::array<int, kEffects> formula{};
  // Server base2 for max-level slots; -1 means absent from the client/verified data.
  std::array<int, kEffects> level_decay = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
};

struct Selection {
  int percent = 0;
  bool unresolved = false;
  int min_percent = -1;
  std::vector<std::string> unresolved_names;
  int min_roll() const { return percent > 0 ? (min_percent < 0 ? 1 : min_percent) : 0; }
  void mark_unresolved(const Spell &focus) {
    unresolved = true;
    std::string name = focus.name.empty() ? "Focus spell #" + std::to_string(focus.id) : std::string(focus.name);
    for (const auto &existing : unresolved_names)
      if (existing == name) return;
    unresolved_names.push_back(std::move(name));
  }
  int usable_percent() const { return unresolved ? 0 : percent; }
};
using Selections = std::array<Selection, Count>;

constexpr int kind_for(int effect) {
  switch (effect) {
    case 124: return Damage;
    case 125: return Heal;
    case 127: return Haste;
    case 128: return Duration;
    case 129: return Range;
    case 132: return Mana;
    default: return -1;
  }
}
inline bool has_raw_duration(const Spell &spell) {
  return spell.base_duration < 0 ? spell.has_duration : spell.base_duration != 0;
}
inline bool has_effect(const Spell &spell, int effect) {
  for (int v : spell.effect)
    if (v == effect) return true;
  return false;
}
// The October 25, 2026 Project Quarm spells_new snapshot had 175 max-level
// limits on supported focus spells; all 175 had base2=0 (hard cutoff).
// This table covers all 78 limits below 65, which can be exceeded in PoP.
// Guard the lookup against visible changes to the focus record. Unknown
// spell IDs/changed records remain unverified, rather than silently assuming 0.
struct VerifiedLimit { int id, slot, cap, attr, base, decay; };
inline constexpr VerifiedLimit kVerifiedLimits[] = {
    {2185,1,55,129,10,0},
    {2189,2,60,125,80,0},
    {2217,1,16,128,15,0},
    {2218,1,49,128,15,0},
    {2219,1,60,128,15,0},
    {2220,1,34,124,20,0},
    {2221,1,52,124,20,0},
    {2222,1,60,124,20,0},
    {2223,1,29,127,15,0},
    {2224,1,51,127,15,0},
    {2225,1,60,127,15,0},
    {2226,1,24,132,15,0},
    {2227,1,50,132,15,0},
    {2228,1,60,132,15,0},
    {2229,1,5,124,2000,0},
    {2333,1,20,128,15,0},
    {2334,1,44,128,15,0},
    {2335,1,60,128,15,0},
    {2336,1,20,124,20,0},
    {2337,1,44,124,20,0},
    {2338,1,60,124,20,0},
    {2339,1,20,127,15,0},
    {2340,1,44,127,15,0},
    {2341,1,60,127,15,0},
    {2342,1,20,132,10,0},
    {2343,1,44,132,10,0},
    {2344,1,60,132,10,0},
    {2345,1,20,125,20,0},
    {2346,1,44,125,20,0},
    {2347,1,60,125,20,0},
    {2348,1,20,129,15,0},
    {2349,1,44,129,15,0},
    {2350,1,60,129,15,0},
    {2351,1,20,127,30,0},
    {2352,1,44,127,30,0},
    {2353,1,60,127,30,0},
    {2354,1,20,132,25,0},
    {2355,1,44,132,25,0},
    {2356,1,60,132,25,0},
    {2357,1,20,127,30,0},
    {2358,1,44,127,30,0},
    {2359,1,60,127,30,0},
    {2360,1,20,127,33,0},
    {2361,1,44,127,33,0},
    {2362,1,60,127,33,0},
    {2363,1,20,132,25,0},
    {2364,1,44,132,25,0},
    {2365,1,60,132,25,0},
    {2366,1,20,124,20,0},
    {2367,1,44,124,20,0},
    {2368,1,60,124,20,0},
    {2369,1,20,127,30,0},
    {2370,1,44,127,30,0},
    {2371,1,60,127,30,0},
    {2372,1,20,132,25,0},
    {2373,1,44,132,25,0},
    {2374,1,60,132,25,0},
    {3337,4,60,124,30,0},
    {3575,1,39,127,10,0},
    {3576,1,61,127,10,0},
    {3717,1,20,132,5,0},
    {3718,1,44,132,5,0},
    {3719,1,60,132,5,0},
    {3721,1,20,132,5,0},
    {3722,1,44,132,5,0},
    {3723,1,60,132,5,0},
    {3725,1,20,132,5,0},
    {3726,1,44,132,5,0},
    {3727,1,60,132,5,0},
    {3729,1,20,132,5,0},
    {3730,1,44,132,5,0},
    {3731,1,60,132,5,0},
    {3733,1,20,132,5,0},
    {3734,1,44,132,5,0},
    {3735,1,60,132,5,0},
    {3737,1,20,132,5,0},
    {3738,1,44,132,5,0},
    {3739,1,60,132,5,0},
};
inline int verified_level_decay(const Spell &focus, int slot) {
  if (slot < 0 || slot >= kEffects || focus.effect[slot] != 134) return -1;
  for (const auto &entry : kVerifiedLimits)
    if (entry.id == focus.id && entry.slot == slot && entry.cap == focus.base[slot] &&
        entry.attr == focus.effect[0] && entry.base == focus.base[0]) return entry.decay;
  return -1;
}
inline Match matches(const Spell &spell, const Spell &focus, Kind kind, int *level_modifier = nullptr) {
  if (level_modifier) *level_modifier = 100;
  int level_scale = 100;
  if (spell.bard_song || spell.level < 1 || spell.level > 65 || focus.base[0] <= 0 ||
      kind_for(focus.effect[0]) != kind) return Match::No;
  if (kind == Damage && (spell.target == 6 || !has_effect(spell, kCurrentHP))) return Match::No;
  if (kind == Heal && (spell.has_duration || !has_effect(spell, kCurrentHP))) return Match::No;
  if (kind == Duration && (!spell.has_duration || spell.ticks <= 0 || spell.splurt)) return Match::No;
  bool unknown = false;
  bool dot_restriction = false;
  // Positive filters within each category are ORed, negative ones reject independently.
  std::array<bool, 4> requires_match{}, matched{};
  auto filter = [&](int group, int value, bool equal) {
    if (value < 0) return !equal;
    requires_match[group] = true;
    matched[group] = matched[group] || equal;
    return true;
  };
  auto absval = [](int v) { return v < 0 ? -v : v; };
  for (int i = 1; i < kEffects; ++i) {
    const int attr = focus.effect[i], value = focus.base[i];
    switch (attr) {
      case kBlank: break;
      case 134: {  // Quarm CalcFocusEffect: hard cap or linear base2 decay.
        if (value <= 0) { unknown = true; break; }
        if (spell.level <= value) break;
        int decay = focus.level_decay[i];
        if (decay < 0) decay = verified_level_decay(focus, i);
        if (decay < 0) { unknown = true; break; }
        if (decay == 0) return Match::No;
        const auto remaining = static_cast<std::int64_t>(level_scale) -
            static_cast<std::int64_t>(decay) * (spell.level - value);
        if (remaining < 1) return Match::No;
        level_scale = static_cast<int>(remaining);
        break;
      }
      case 135: if (!filter(0, value, spell.resist == absval(value))) return Match::No; break;
      case 136: if (!filter(1, value, spell.target == absval(value))) return Match::No; break;
      case 137: {
        bool found = has_effect(spell, absval(value));
        // Quarm special case: positive CurrentHP limit for haste/mana is always fulfilled.
        if (value == kCurrentHP && (kind == Haste || kind == Mana)) found = true;
        if (!filter(2, value, found)) return Match::No;
        break;
      }
      case 138: if (spell.type != value) return Match::No; break;
      case 139: if (!filter(3, value, spell.id == absval(value))) return Match::No; break;
      case 140:
        dot_restriction = true;
        if (spell.ticks < value) return Match::No;
        break;
      case 141:
        dot_restriction = true;
        if ((value == 1 && has_raw_duration(spell)) || (value == 0 && !has_raw_duration(spell))) return Match::No;
        if (value != 0 && value != 1) unknown = true;
        break;
      case 142: if (spell.level < value) return Match::No; break;
      case 143: if (spell.cast_ms < value) return Match::No; break;
      case 144: if (spell.cast_ms > value) return Match::No; break;
      default: unknown = true; break;
    }
  }
  for (int i = 0; i < 4; ++i)
    if (requires_match[i] && !matched[i]) return Match::No;
  // Server does not apply generic direct damage foci to DoT ticks unless
  // an instant/duration restriction is present.
  if (kind == Damage && has_raw_duration(spell) && !dot_restriction) return Match::No;
  if (level_modifier) *level_modifier = level_scale;
  return unknown ? Match::Unverified : Match::Yes;
}

inline void consider(Selections &best, const Spell &spell, const Spell &focus) {
  const int k = kind_for(focus.effect[0]);
  if (k < 0) return;
  auto &candidate = best[k];
  if (focus.base[0] < 0) { candidate.mark_unresolved(focus); return; }
  int scale = 100;
  Match match = matches(spell, focus, static_cast<Kind>(k), &scale);
  if (match == Match::Unverified) candidate.mark_unresolved(focus);
  if (match != Match::Yes) return;
  // Server chooses the strongest scaled maximum, then scales the individual
  // random roll (1..base). A partially degraded roll may truncate to zero.
  const int maximum = static_cast<int>(static_cast<std::int64_t>(focus.base[0]) * scale / 100);
  if (maximum > candidate.percent) {
    candidate.percent = maximum;
    candidate.min_percent = scale / 100;
  }
}
struct Bounds { int low, high; };
inline int mana_at(int base, int percent) {
  if (base <= 0 || percent <= 0) return base;
  int saved = static_cast<int>(static_cast<std::int64_t>(base) * percent / 100);
  if (saved < 1) saved = 1;
  return saved >= base ? 0 : base - saved;
}
inline Bounds mana_bounds(int base, int percent) {
  return {mana_at(base, percent), mana_at(base, percent > 0 ? 1 : 0)};
}
inline int boost(int base, int percent) {
  return static_cast<int>(static_cast<std::int64_t>(base) * (100 + percent) / 100);
}
inline Bounds power_bounds(int base, int percent) {
  return {boost(base, percent > 0 ? 1 : 0), boost(base, percent)};
}
inline int cast_time(int base_ms, int percent) {
  // Gear haste alone, truncated reduction; server enforces a 50% floor.
  int reduced = base_ms - static_cast<int>(static_cast<std::int64_t>(base_ms) * percent / 100);
  return reduced < base_ms / 2 ? base_ms / 2 : reduced;
}
inline double range(double base, int percent) { return base * (100 + percent) / 100.0; }
// Quarm effects.cpp: GetActSpellCost, GetAACastingTimeModifier,
// GetActSpellCasttime; spells.cpp: CastedSpellFinished, CalcBuffDuration.
// Item and spell focus pools are selected independently; AA focus is fixed.
struct Modifiers {
  Selections gear{}, buffs{};
  int spec = 0, mastery = 0, deftness = 0, quick_buff = 0, quick_damage = 0;
  int quick_evac = 0, quick_summon = 0, fury = 0, reinforcement = 0, reinforcement_mastery = 0;
  int healing_adept = 0, advanced_healing_adept = 0;
  int fury_mastery = 0, fury_magic = 0, fury_magic_mastery = 0;
  int caster_class = 0, caster_level = 0;
  int caster_int = -1, caster_dex = -1;
  int healing_gift = 0, advanced_healing_gift = 0;
  // The verified Oct 25 Quarm data has no worn/buff critical chance SPAs.
  // Keep independent pools so future database-derived bonuses can be added.
  int gear_direct_crit = 0, buff_direct_crit = 0;
  int gear_dot_crit = 0, buff_dot_crit = 0;
  int gear_heal_crit = 0, buff_heal_crit = 0;
  bool epoch_conviction = false;
  bool illusion_persistence = false; // Permanent Illusion AA, self-cast estimate only.
  bool unresolved(Kind k) const { return gear[k].unresolved || buffs[k].unresolved; }
  int total(Kind k) const { return gear[k].percent + buffs[k].percent; }
  int random_min(Kind k) const { return gear[k].min_roll() + buffs[k].min_roll(); }
};
inline int rank_value(int rank, int a, int b, int c) {
  return rank == 1 ? a : rank == 2 ? b : rank == 3 ? c : 0;
}
inline int specialized_cost(int base, int skill, int mastery) {
  if (skill <= 0 || base <= 0) return base;
  float reduction = 1.0f + skill / 20.0f;
  if (mastery == 1) reduction += 2.5f;
  else if (mastery == 2) reduction += 5.0f;
  else if (mastery == 3) reduction += 10.0f;
  // Compound assignment in server truncates final cost, not the amount saved.
  int cost = static_cast<int>(base - base * (reduction / 100.0f));
  return cost < 0 ? 0 : cost;
}
inline Bounds combined_mana(int base, const Modifiers &m) {
  int cost = specialized_cost(base, m.spec, m.mastery);
  auto after_focus = [cost](int pct) {
    if (cost <= 0 || pct <= 0) return cost;
    int saved = static_cast<int>(cost * (static_cast<float>(pct) / 100.0f));
    if (saved == 0) saved = 1;
    return saved > cost ? 0 : cost - saved;
  };
  return {after_focus(m.total(Mana)), after_focus(m.random_min(Mana))};
}
inline Bounds combined_power(int base, Kind kind, const Modifiers &m, int fixed = 0) {
  return {boost(base, m.random_min(kind) + fixed), boost(base, m.total(kind) + fixed)};
}
inline int duration_aa(const Spell &spell, const Modifiers &m) {
  return spell.type != 0 && m.reinforcement > 0 ?
      rank_value(m.reinforcement, 5, 15, 30) + (m.reinforcement_mastery > 0 ? 20 : 0) : 0;
}
// Quarm IsPlayerIllusionSpell: self-only SE_Illusion except Minor Illusion
// (287) and Illusion: Tree (601). The 100-tick gate uses raw DB duration,
// not level-scaled duration. Reinforcement is applied before the floor;
// ApplyDurationFocus applies worn/buff focus after it.
inline bool is_self_illusion(const Spell &spell) {
  return spell.target == 6 && has_effect(spell, 58);
}
inline bool qualifies_illusion_floor(const Spell &spell) {
  return is_self_illusion(spell) && !spell.bard_song &&
         spell.id != 287 && spell.id != 601 && spell.base_duration >= 100;
}
// Suppress only an exact duplicate of the fixed duration in spell_info.txt.
// Keep level-dependent ranges and any correction to the displayed base ticks.
inline bool show_level_duration(std::string_view line, int ticks) {
  if (ticks <= 0) return false;
  constexpr std::string_view prefix = "Duration: ";
  if (!line.starts_with(prefix)) return true;
  line.remove_prefix(prefix.size());
  int base_ticks = 0;
  const auto parsed = std::from_chars(line.data(), line.data() + line.size(), base_ticks);
  if (parsed.ec != std::errc{} || base_ticks != ticks) return true;
  const std::string_view suffix(parsed.ptr, line.data() + line.size() - parsed.ptr);
  // A fixed duration is N ticks (time); a range uses brackets and level labels.
  return !suffix.starts_with(" ticks (") || !suffix.ends_with(")") ||
         suffix.find(" to ") != std::string_view::npos || suffix.find("(L") != std::string_view::npos;
}

inline bool supports_duration_preview(const Spell &spell) {
  return spell.has_duration && spell.ticks > 0 && !spell.bard_song && !spell.splurt;
}
inline int duration_before_focus(const Spell &spell, const Modifiers &m) {
  int ticks = boost(spell.ticks, duration_aa(spell, m));
  // Self-only illusion tooltip is explicitly a self-cast estimate, not a
  // Project Illusion cast. Targeted spells keep ordinary other-target duration.
  if (qualifies_illusion_floor(spell) && ticks > 0 && ticks < 600) ticks = 600;
  if (is_self_illusion(spell) && m.illusion_persistence) ticks = 10000;
  return ticks;
}
inline int combined_duration(const Spell &spell, const Modifiers &m) {
  return boost(duration_before_focus(spell, m), m.total(Duration));
}
// Clickies can be used by classes that cannot learn the spell, and duration
// focus eligibility depends on server ItemCastsUseFocus and class spell level.
// Show only the verified pre-focus self-cast illusion duration here.
inline int click_illusion_duration(const Spell &spell, const Modifiers &m) {
  if (!is_self_illusion(spell) || !supports_duration_preview(spell)) return 0;
  return duration_before_focus(spell, m);
}
// Full-duration, per-target, noncritical estimates based on the same nominal
// ticks shown in the tooltip. Quarm's server can add a tick on buff application
// and may change duration through server/zone rules; those are not predicted.
struct PeriodicTotal {
  std::int64_t base = 0, low = 0, high = 0;
  bool focused_known = true;
  bool periodic_only = false;
  bool changed() const { return focused_known && (base != low || base != high); }
};
struct PeriodicTotals { PeriodicTotal damage{}, healing{}; };
inline bool constant_tick_formula(int f) {
  // Level-dependent formulas still have constant magnitude during the cast.
  // Exclude varying tick formulas, random formula 123 and unverified codes.
  return (f >= 0 && f <= 106) || (f >= 109 && f <= 119) || f == 121 ||
         (f >= 124 && f <= 131);
}
inline PeriodicTotals periodic_totals(const Spell &spell, const Modifiers &m,
                                      const std::array<int, kEffects> &hp) {
  PeriodicTotals result;
  if (!spell.has_duration || spell.ticks <= 0 || spell.bard_song || spell.splurt ||
      spell.target == 13 || spell.target == 20 || spell.id == 1292 || has_effect(spell, 58) ||
      has_effect(spell, 101) || has_effect(spell, 147)) return result;
  const int ticks = combined_duration(spell, m);
  bool damage_supported = true, healing_supported = true;
  for (int i = 0; i < kEffects; ++i) {
    const int value = hp[i];
    // Positive CurrentHP on a buff is regeneration (bonuses), not a direct HoT.
    const bool damage = spell.effect[i] == kCurrentHP && spell.type == 0 && spell.target != 6;
    const bool heal = spell.effect[i] == kHealOverTime && spell.type != 0;
    if (!damage && !heal) continue;
    if (!constant_tick_formula(spell.formula[i])) {
      if (damage) damage_supported = false;
      if (heal) healing_supported = false;
      continue;
    }
    if (damage && value < 0) {
      auto &r = result.damage;
      const int base = -value;
      const auto bounds = combined_power(base, Damage, m);
      r.base += static_cast<std::int64_t>(base) * spell.ticks;
      r.low += static_cast<std::int64_t>(bounds.low) * ticks;
      r.high += static_cast<std::int64_t>(bounds.high) * ticks;
      r.focused_known = !m.unresolved(Duration) && !m.unresolved(Damage);
    } else if (heal && value > 0) {
      auto &r = result.healing;
      // Server GetActSpellHealing(hot=true) does not apply Improved Healing
      // or direct-heal critical/AA bonuses. Only the duration affects totals.
      r.base += static_cast<std::int64_t>(value) * spell.ticks;
      r.low += static_cast<std::int64_t>(value) * ticks;
      r.high = r.low;
      r.focused_known = !m.unresolved(Duration);
    }
  }
  if (!damage_supported) result.damage = {};
  if (!healing_supported) result.healing = {};
  // SPA 79 is a one-time component; it is not included in periodic totals.
  result.damage.periodic_only = has_effect(spell, kCurrentHPOnce);
  result.healing.periodic_only = has_effect(spell, kCurrentHPOnce);
  return result;
}
inline int heal_aa(const Spell &spell, const Modifiers &m) {
  if (spell.has_duration || spell.id == 6232 || spell.id == 6264 ||
      !has_effect(spell, kCurrentHP)) return 0;
  int basic = rank_value(m.healing_adept, 2, 5, 10);
  int advanced = rank_value(m.advanced_healing_adept, 13, 16, 19);
  return basic > advanced ? basic : advanced;
}
constexpr bool eligible(int cls, unsigned mask) {
  return cls >= 1 && cls <= 15 && (mask & (1u << cls)) != 0;
}
inline int aa_crit_chance(const Modifiers &m) {
  return (eligible(m.caster_class, 64892) ? rank_value(m.fury, 2, 4, 7) : 0) +
         (m.caster_class == 12 ? rank_value(m.fury_mastery, 2, 4, 6) +
                                  rank_value(m.fury_magic_mastery, 1, 2, 3) : 0) +
         (eligible(m.caster_class, (1u<<2)|(1u<<6)|(1u<<10)|(1u<<11)|(1u<<13)|(1u<<14)) ?
          rank_value(m.fury_magic, 2, 4, 6) : 0);
}
inline int aa_heal_crit_chance(const Modifiers &m) {
  return rank_value(m.healing_gift, 3, 6, 10) + rank_value(m.advanced_healing_gift, 2, 4, 6);
}
enum class CritKind { None, Direct, Dot, Healing };
inline CritKind crit_kind(const Spell &s) {
  // Do not predict special heals, HoTs, taps' healing component or self damage.
  if (s.bard_song || s.splurt || s.id == 13 || s.id == 2697 || s.id == 6232 || s.id == 6264 ||
      has_effect(s, 101) || has_effect(s, 147)) return CritKind::None;
  for (int i = 0; i < kEffects; ++i) {
    if (s.effect[i] != kCurrentHP) continue;
    if (s.type == 0 && s.target != 6 && s.base[i] < 0) return s.has_duration ? CritKind::Dot : CritKind::Direct;
    if (s.type != 0 && !s.has_duration && s.base[i] > 0) return CritKind::Healing;
  }
  return CritKind::None;
}
struct CritChance {
  int aa = 0, gear = 0, buff = 0;
  double innate = 0, total = 0;
  bool innate_known = true;
};
inline int percent_clamp(int p) { return p < 0 ? 0 : p > 100 ? 100 : p; }
inline CritChance critical_chance(CritKind kind, const Modifiers &m) {
  CritChance c;
  if (kind == CritKind::Direct) {
    c.aa = aa_crit_chance(m); c.gear = m.gear_direct_crit; c.buff = m.buff_direct_crit;
    if (m.caster_class == 12 && m.caster_level >= 12) {
      c.innate_known = m.caster_int >= 0 && m.caster_dex >= 0;
      if (c.innate_known) {
        const int intel = m.caster_int > 255 ? 255 : m.caster_int;
        const int dex = m.caster_dex > 255 ? 255 : m.caster_dex;
        c.innate = ((intel + dex) / 2.0 + 32.0) / 100.0;
      }
    }
  } else if (kind == CritKind::Dot) {
    c.gear = m.gear_dot_crit; c.buff = m.buff_dot_crit;
  } else if (kind == CritKind::Healing) {
    c.aa = aa_heal_crit_chance(m); c.gear = m.gear_heal_crit; c.buff = m.buff_heal_crit;
  }
  // GetActSpellDamage: innate wizard crit is a second roll only if the
  // ordinary AA/item/buff percentage roll fails.
  const int ordinary = percent_clamp(c.aa + c.gear + c.buff);
  c.total = ordinary + (1.0 - ordinary / 100.0) * c.innate;
  return c;
}
// Direct-damage crit bonus applies to base damage only. Focus is added
// separately, with its own integer truncation. The innate wizard bonus
// varies from 1 to 50 percent; ordinary crits use the trained SCF rank.
struct DirectCritDamage {
  bool ordinary_available = false, innate_available = false;
  Bounds ordinary{}, innate{};
};
inline int direct_crit_hit(int base, int crit_percent, int focus_percent) {
  const auto damage = static_cast<std::int64_t>(base);
  return static_cast<int>(damage + damage * crit_percent / 100 + damage * focus_percent / 100);
}
inline DirectCritDamage direct_crit_damage(const Spell &spell, const Modifiers &m, int base) {
  DirectCritDamage result;
  // A single ordinary direct HP effect only. Skip Shadowknight-specific
  // Soul Abrasion and lifetaps, which require additional server rules.
  if (base <= 0 || crit_kind(spell) != CritKind::Direct || spell.target == 13 ||
      m.caster_class == 5 || m.fury < 0 || m.fury > 3 || m.unresolved(Damage))
    return result;
  int hp_effects = 0;
  for (auto e : spell.effect)
    if (e == kCurrentHP) ++hp_effects;
  if (hp_effects != 1) return result;
  const auto chance = critical_chance(CritKind::Direct, m);
  const int min_focus = m.random_min(Damage), max_focus = m.total(Damage);
  const int ordinary = percent_clamp(chance.aa + chance.gear + chance.buff);
  if (ordinary > 0) {
    const int bonus = m.fury == 1 ? 33 : m.fury == 2 ? 66 : 100;
    result.ordinary_available = true;
    result.ordinary = {direct_crit_hit(base, bonus, min_focus),
                       direct_crit_hit(base, bonus, max_focus)};
  }
  if (ordinary < 100 && chance.innate_known && chance.innate > 0) {
    result.innate_available = true;
    result.innate = {direct_crit_hit(base, 1, min_focus),
                     direct_crit_hit(base, 50, max_focus)};
  }
  return result;
}
inline int read_stat(std::string_view value) {
  while (!value.empty() && value.front() == ' ') value.remove_prefix(1);
  while (!value.empty() && value.back() == ' ') value.remove_suffix(1);
  if (value.empty()) return -1;
  int stat = -1;
  auto r = std::from_chars(value.data(), value.data()+value.size(), stat);
  return r.ec == std::errc{} && r.ptr == value.data()+value.size() && stat >= 0 ? stat : -1;
}
inline int combined_cast(const Spell &spell, const Modifiers &m) {
  const int base = spell.cast_ms;
  int modified = base;
  if (spell.type != 0 && base >= 4000 && has_raw_duration(spell)) {
    modified = modified * (100 - rank_value(m.deftness, 5, 15, 25)) / 100;
    modified = modified * (100 - rank_value(m.quick_buff, 10, 25, 50)) / 100;
  }
  if (spell.type == 0 && base >= 4000 && !has_raw_duration(spell) &&
      has_effect(spell, kCurrentHP) && m.fury == 3)
    modified = modified * (100 - rank_value(m.quick_damage, 2, 5, 10)) / 100;
  if (has_effect(spell, 88))
    modified = modified * (100 - rank_value(m.quick_evac, 10, 25, 50)) / 100;
  if (m.caster_class == 13 && (has_effect(spell, 32) || has_effect(spell, 33) ||
       spell.special_summon))
    modified = modified * (100 - rank_value(m.quick_summon, 10, 25, 50)) / 100;
  // Epoch Conviction's custom formula rounds each source differently.
  auto delta = [&](int pct) { return m.epoch_conviction ?
      base * (100 - pct) / 100 - base : -(base * pct / 100); };
  modified += delta(m.gear[Haste].percent) + delta(m.buffs[Haste].percent);
  if (modified < base / 2) modified = base / 2;
  // spells.cpp: innate hybrid detrimental haste is applied after other modifiers.
  if (m.caster_level > 50 && m.caster_level <= 65 && base >= 3000 && spell.type == 0 &&
      (m.caster_class == 3 || m.caster_class == 4 || m.caster_class == 5 || m.caster_class == 15)) {
    modified = static_cast<int>(modified * (100.0 - (m.caster_level - 50) * 3.0) / 100.0);
    if (modified < base / 2) modified = base / 2;
  }
  return modified;
}
// Buff focus effects can occur alongside ordinary buff effects. Preserve all
// restriction slots, ignore unrelated ordinary effects, and keep haste slot-0 only.
inline void consider_buff(Selections &best, const Spell &spell, const Spell &buff) {
  for (int slot = 0; slot < kEffects; ++slot) {
    int k = kind_for(buff.effect[slot]);
    if (k < 0 || (k == Haste && slot != 0)) continue;
    if (buff.base[slot] < 0) { best[k].mark_unresolved(buff); continue; }
    Spell f = buff;
    for (int i = 0; i < kEffects; ++i)
      if (i != slot && (f.effect[i] < 124 || kind_for(f.effect[i]) >= 0))
        f.effect[i] = kBlank;
    std::swap(f.effect[0], f.effect[slot]);
    std::swap(f.base[0], f.base[slot]);
    std::swap(f.level_decay[0], f.level_decay[slot]);
    consider(best, spell, f);
  }
}
inline int effect_index(std::string_view line) {
  if (line.empty() || line.front() != ' ') return -1;
  while (!line.empty() && line.front() == ' ') line.remove_prefix(1);
  int index = 0;
  const auto result = std::from_chars(line.data(), line.data() + line.size(), index);
  if (result.ec != std::errc{} || result.ptr == line.data() + line.size() ||
      *result.ptr != ':' || index < 1 || index > kEffects) return -1;
  return index - 1;
}
}  // namespace Zeal::SpellFocusPreview
