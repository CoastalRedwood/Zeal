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
constexpr int haste_cap(int level) { return level >= 60 ? 100 : level >= 51 ? 85 : level + 25; }
constexpr int regen_aa(int innate, int natural, int body) {
  return rank(innate, 3) + rank(natural, 3) + rank(body, 1);
}
constexpr int mana_aa(int mental, int body) { return rank(mental, 3) + rank(body, 1); }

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
