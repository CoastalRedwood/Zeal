#pragma once

namespace Zeal::BonusStats {
constexpr int kFtCap = 15;
// Cap only the equipment contribution; AA and active buffs are additional.
constexpr int effective_total(int gear, int cap, int aa, int buff) {
  return (gear < cap ? gear : cap) + aa + buff;
}
constexpr int kInnateRegenMacId = 225;
constexpr int kLegacyInnateRegenMacId = 14;
constexpr int kMentalClarityMacId = 224;
constexpr int kLegacyMentalClarityMacId = 22;
constexpr int kNaturalHealingMacId = 29;
constexpr int kBodyMindMacId = 119;
constexpr int smaller(int a, int b) { return a < b ? a : b; }
constexpr int larger(int a, int b) { return a > b ? a : b; }
constexpr int alias_rank(int current, int legacy) { return larger(current, legacy); }
constexpr int rank(int value, int highest) { return smaller(larger(value, 0), highest); }
constexpr int regen_cap(int level) { return larger(30, level - 30); }
// EQMacEmu zone/client_mods.cpp: Client::LevelRegen and CalcHPRegen.
// True racial bonus uses the character's persistent race, never its illusion.
constexpr bool horizontal_movement(float x, float y) { return x != 0.0f || y != 0.0f; }
constexpr bool sitting_for_regen(bool sitting, bool mounted, bool attacking, bool moving) {
  return sitting || (mounted && !attacking && !moving);
}
constexpr int base_hp_regen(int level, bool sitting, bool feigned_monk, bool famished, bool racial_bonus) {
  int hp = 1;
  if (sitting) hp += 1 + (level >= 20) + (level >= 50);
  if (feigned_monk && level > 50) ++hp;
  if (famished) hp = 0;
  hp += (level >= 51) + (level >= 56) + (level >= 60) + (level >= 61) +
        (level >= 63) + (level >= 65);
  if (racial_bonus) hp = 2 * (hp + (level >= 51) + (level >= 56));
  return hp;
}
constexpr int hp_regen_total(int base, int gear, int level, int aa, int buff) {
  return base + effective_total(gear, regen_cap(level), aa, buff);
}
// EQMacEmu Client::GetSkill: positive worn skill modifiers are not additive,
// and effective skills cannot exceed the era's hard cap of 252.
constexpr int select_skill_mod(int previous, int candidate) {
  return (candidate > 0 && candidate > previous) ||
         (candidate < 0 && candidate < previous) ? candidate : previous;
}
// Quarm skill_caps (Oct 25 2026 database), skill_id 31. A retained
// trained value above the ordinary class/level cap is a de-level estimate;
// the client does not expose a verified highest-level record here.
constexpr int meditate_level_cap(int cls, int level) {
  if (level < 1 || level > 65) return 0;
  if (cls == 8) return level >= 10 ? 1 : 0; // Bard cannot meditate.
  if (cls == 3 || cls == 4 || cls == 5 || cls == 15) {
    if (level < 12) return 0;
    return level <= 50 ? smaller(185, 5 * (level + 1)) :
                         smaller(226, 185 + 5 * (level - 50));
  }
  if (cls == 6) {
    if (level < 8) return 0;
    return level <= 50 ? smaller(240, 5 * (level + 1)) :
                         smaller(252, 240 + 2 * (level - 50));
  }
  if (cls == 2 || cls == 10 || (cls >= 11 && cls <= 14)) {
    if (level < (cls == 2 || cls == 10 ? 8 : 4)) return 0;
    return level <= 50 ? smaller(245, 5 * (level + 1)) :
                         smaller(252, 245 + 2 * (level - 50));
  }
  return 0;
}
constexpr int kSummonHorseEffect = 113; // SE_SummonHorse.
constexpr bool mounted_for_regen(bool mount_entity, bool active_mount_buff) {
  return mount_entity || active_mount_buff;
}
constexpr int effective_meditate(int trained, int worn_percent) {
  if (trained < 1 || trained > 252) return 0; // Includes unavailable client skill sentinels.
  return smaller(252, trained * (100 + larger(0, worn_percent)) / 100);
}
constexpr int effective_meditate_at_level(int trained, int worn_percent, int cls, int level) {
  if (trained < 1 || trained > 252) return 0;
  return effective_meditate(smaller(trained, meditate_level_cap(cls, level)), worn_percent);
}
// EQMacEmu Client::CalcManaRegen. Sitting/mounted med replaces passive
// regen, rather than adding to it. Bards never get the meditation component.
constexpr int base_mana_regen(int level, bool has_mana, bool sitting, bool bard,
                             bool famished, int meditate_skill) {
  if (!has_mana) return 0;
  int mana = 0;
  if (!famished) {
    mana = sitting ? 2 : 1;
    if (sitting && !bard && meditate_skill > 0)
      mana = meditate_skill == 1 ? 3 : 4 + meditate_skill / 15;
  }
  return mana + (level > 61) + (level > 63);
}
constexpr int mana_regen_total(bool has_mana, int base, int gear, int aa, int buff) {
  return has_mana ? base + effective_total(gear, kFtCap, aa, buff) : 0;
}
constexpr int haste_cap(int level) { return level >= 60 ? 100 : level >= 51 ? 85 : level + 25; }
constexpr int regen_aa(int innate, int natural, int body) {
  return rank(innate, 3) + rank(natural, 3) + rank(body, 1);
}
constexpr int mana_aa(int mental, int body) { return rank(mental, 3) + rank(body, 1); }

// Raw offense bonuses, distinct from the character's displayed ATK.
constexpr int kWornAtkCap = 250;
// Quarm-era server rule defaults; the legacy client does not receive these caps.
constexpr int kShieldingCap = 35, kSpellShieldCap = 35, kStunResistCap = 35, kStrikethroughCap = 35;
constexpr int kAccuracyCap = 150, kAvoidanceCap = 100, kCombatEffectsCap = 100;
constexpr int kItemDamageShieldCap = 30; // Quarm default mod2 cap; worn spell DS is separate.
// Generic contextual labels for limited-space UIs, separate from the individual stat EQTypes.
// Return the underlying EQType, or 0 for an inapplicable AA component.
constexpr int contextual_type(int type, bool mana_user) {
  constexpr int mana_primary[] = {159, 153, 154, 155};
  constexpr int melee_primary[] = {163, 164, 0, 165};
  constexpr int melee_secondary[] = {166, 167, 0, 168};
  if (type >= 178 && type <= 181)
    return (mana_user ? mana_primary : melee_primary)[type - 178];
  if (type >= 183 && type <= 186)
    return (mana_user ? melee_primary : melee_secondary)[type - 183];
  return type;
}
constexpr int kPrimalAvatarSpellId = 0x982;
struct Attack {
  int worn = 0, buff = 0;
  constexpr int total() const { return smaller(worn, kWornAtkCap) + buff; }
};
constexpr Attack attack(int worn, int buff, bool primal_avatar) {
  // Same cap allocation as the existing Zeal offense calculation.
  return {worn + (primal_avatar ? 100 : 0), buff - (primal_avatar ? 100 : 0)};
}
struct DamageShield {
  int worn_spell = 0, mod2 = 0, buff = 0;
  constexpr int gear() const { return worn_spell + mod2; }
  constexpr int total() const { return worn_spell + smaller(mod2, kItemDamageShieldCap) + buff; }
};
constexpr DamageShield damage_shield(int worn_spell_effect, int mod2, int buff_spell_effect) {
  // Ordinary damage shields use negative SPA 59 values in the spell data.
  return {-worn_spell_effect, mod2, -buff_spell_effect};
}

struct Effects {
  int hp = 0, mana = 0, haste1 = 0, haste2 = 0, haste3 = 0;
  static constexpr int combine_haste(int old_value, int value) {
    return value < 0 || old_value < 0 ? smaller(old_value, value) : larger(old_value, value);
  }
  void add(int effect, int value) {
    switch (effect) {
      case 0: hp += larger(0, value); break;
      case 15: mana += value; break;
      case 11: haste1 = combine_haste(haste1, value - 100); break;
      case 98: haste2 = combine_haste(haste2, value - 100); break;
      case 119: haste3 = combine_haste(haste3, value); break;
    }
  }
};
struct Haste { int normal; int over; };
constexpr bool normal_haste_capped(int level, Haste h) {
  return haste_cap(level) > 0 && h.normal >= haste_cap(level);
}
constexpr int haste_buff(int level, const Effects& buffs) {
  if (buffs.haste1 < 0) return buffs.haste1;
  int secondary = level > 49 ? smaller(buffs.haste2, 10) : 0;
  return buffs.haste1 + secondary + smaller(buffs.haste3, level > 50 ? 25 : 10);
}
constexpr Haste haste(int level, const Effects& worn, const Effects& buffs) {
  if (buffs.haste1 < 0) return {buffs.haste1, 0};
  int gear = level > 25 ? worn.haste1 : smaller(worn.haste1, 10);
  int secondary = level > 49 ? smaller(buffs.haste2, 10) : 0;
  return {smaller(gear + buffs.haste1 + secondary, haste_cap(level)),
          smaller(buffs.haste3, level > 50 ? 25 : 10)};
}
}  // namespace Zeal::BonusStats
