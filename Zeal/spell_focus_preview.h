#pragma once

#include <array>
#include <utility>
#include <cstdint>
#include <string_view>
#include <charconv>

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
constexpr int kBlank = 254;
enum Kind { Damage, Heal, Haste, Duration, Range, Mana, Count };
enum class Match { No, Yes, Unverified };

struct Spell {
  int id = 0, level = 0, resist = 0, target = 0, type = 0;
  int cast_ms = 0, ticks = 0;
  bool has_duration = false, bard_song = false, splurt = false, special_summon = false;
  std::array<int, kEffects> effect{};
  std::array<int, kEffects> base{};
};

struct Selection {
  int percent = 0;
  bool unresolved = false;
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
inline bool has_effect(const Spell &spell, int effect) {
  for (int v : spell.effect)
    if (v == effect) return true;
  return false;
}
inline Match matches(const Spell &spell, const Spell &focus, Kind kind) {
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
      case 134:  // Max spell level. The old client lacks server base2 (falloff).
        if (value <= 0 || spell.level > value) unknown = true;
        break;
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
        if ((value == 1 && spell.has_duration) || (value == 0 && !spell.has_duration)) return Match::No;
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
  if (kind == Damage && spell.has_duration && !dot_restriction) return Match::No;
  return unknown ? Match::Unverified : Match::Yes;
}

inline void consider(Selections &best, const Spell &spell, const Spell &focus) {
  const int k = kind_for(focus.effect[0]);
  if (k < 0) return;
  auto &candidate = best[k];
  if (focus.base[0] < 0) { candidate.unresolved = true; return; }
  Match match = matches(spell, focus, static_cast<Kind>(k));
  if (match == Match::Unverified) candidate.unresolved = true;
  if (match == Match::Yes && focus.base[0] > candidate.percent) candidate.percent = focus.base[0];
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
  bool unresolved(Kind k) const { return gear[k].unresolved || buffs[k].unresolved; }
  int total(Kind k) const { return gear[k].percent + buffs[k].percent; }
  int random_min(Kind k) const { return (gear[k].percent > 0) + (buffs[k].percent > 0); }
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
inline int combined_duration(const Spell &spell, const Modifiers &m) {
  return boost(boost(spell.ticks, duration_aa(spell, m)), m.total(Duration));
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
  if (spell.type != 0 && base >= 4000 && spell.has_duration) {
    modified = modified * (100 - rank_value(m.deftness, 5, 15, 25)) / 100;
    modified = modified * (100 - rank_value(m.quick_buff, 10, 25, 50)) / 100;
  }
  if (spell.type == 0 && base >= 4000 && !spell.has_duration &&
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
    if (buff.base[slot] < 0) { best[k].unresolved = true; continue; }
    Spell f = buff;
    for (int i = 0; i < kEffects; ++i)
      if (i != slot && (f.effect[i] < 124 || kind_for(f.effect[i]) >= 0))
        f.effect[i] = kBlank;
    std::swap(f.effect[0], f.effect[slot]);
    std::swap(f.base[0], f.base[slot]);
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
