#include "../Zeal/bonus_stats.h"
#include <cassert>
using namespace Zeal::BonusStats;
int main() {
  static_assert(contextual_type(178,true)==159 && contextual_type(178,false)==163);
  static_assert(contextual_type(179,true)==153 && contextual_type(179,false)==164);
  static_assert(contextual_type(180,true)==154 && contextual_type(180,false)==0);
  static_assert(contextual_type(181,true)==155 && contextual_type(181,false)==165);
  static_assert(contextual_type(183,true)==163 && contextual_type(183,false)==166);
  static_assert(contextual_type(184,true)==164 && contextual_type(184,false)==167);
  static_assert(contextual_type(185,true)==0 && contextual_type(185,false)==0);
  static_assert(contextual_type(186,true)==165 && contextual_type(186,false)==168);
  static_assert(contextual_type(169,true)==169);
  static_assert(kShieldingCap==35 && kAccuracyCap==150 && kItemDamageShieldCap==30);
  static_assert(attack(45,41,false).total()==86);
  static_assert(attack(45,141,true).worn==145 && attack(45,141,true).buff==41);
  static_assert(attack(200,141,true).total()==291);
  static_assert(attack(270,41,false).total()==291);
  static_assert(damage_shield(-5,8,-24).total()==37);
  static_assert(damage_shield(-5,40,-24).gear()==45);
  static_assert(damage_shield(-5,40,-24).total()==59);
  static_assert(damage_shield(0,0,0).total()==0);
  static_assert(alias_rank(3, 0) == 3 && alias_rank(0, 3) == 3 && alias_rank(3, 3) == 3);
  assert(effective_total(19,15,3,45)==63);
  assert(effective_total(12,15,3,45)==60);
  assert(effective_total(15,15,3,45)==63);
  assert(effective_total(40,35,3,9)==47);
  assert(effective_total(0,15,0,0)==0);
  assert(regen_cap(60)==30 && regen_cap(65)==35 && kFtCap==15);
  // Quarm server LevelRegen breakpoints; normal and Iksar/Troll, standing and sitting.
  struct RegenCase {int level, stand, sit, racial_stand, racial_sit;};
  constexpr RegenCase cases[] = {
    {1,1,2,2,4}, {19,1,2,2,4}, {20,1,3,2,6}, {49,1,3,2,6},
    {50,1,4,2,8}, {51,2,5,6,12}, {55,2,5,6,12}, {56,3,6,10,16},
    {59,3,6,10,16}, {60,4,7,12,18}, {61,5,8,14,20}, {62,5,8,14,20},
    {63,6,9,16,22}, {64,6,9,16,22}, {65,7,10,18,24},
  };
  for (auto c : cases) {
    assert(base_hp_regen(c.level,false,false,false,false)==c.stand);
    assert(base_hp_regen(c.level,true,false,false,false)==c.sit);
    assert(base_hp_regen(c.level,false,false,false,true)==c.racial_stand);
    assert(base_hp_regen(c.level,true,false,false,true)==c.racial_sit);
  }
  static_assert(base_hp_regen(65,false,true,false,true)==20);
  static_assert(base_hp_regen(50,false,true,false,true)==2);
  static_assert(base_hp_regen(65,true,false,true,true)==16);
  static_assert(base_hp_regen(1,true,false,true,false)==0);
  static_assert(!horizontal_movement(0.0f, 0.0f));
  static_assert(horizontal_movement(0.0f, -0.1f));
  static_assert(horizontal_movement(0.1f, 0.0f));
  static_assert(sitting_for_regen(true,false,false,false));
  static_assert(sitting_for_regen(false,true,false,false));
  static_assert(!sitting_for_regen(false,true,true,false));
  static_assert(!sitting_for_regen(false,true,false,true));
  static_assert(!sitting_for_regen(false,false,false,false));
  static_assert(hp_regen_total(18,40,65,3,9)==65);
  static_assert(hp_regen_total(24,40,65,3,9)==71);
  static_assert(hp_regen_total(14,0,61,0,0)==14);
  static_assert(contextual_type(187,true)==187 && contextual_type(187,false)==187);
  // Mana regen: sitting/meditation replaces standing regen; level bonuses
  // apply even if famished. Never apply meditation to bards.
  static_assert(base_mana_regen(1,true,false,false,false,0)==1);
  static_assert(base_mana_regen(1,true,true,false,false,0)==2);
  static_assert(base_mana_regen(8,true,true,false,false,1)==3);
  static_assert(base_mana_regen(8,true,true,false,false,2)==4);
  static_assert(base_mana_regen(61,true,false,false,false,252)==1);
  static_assert(base_mana_regen(62,true,false,false,false,252)==2);
  static_assert(base_mana_regen(63,true,false,false,false,252)==2);
  static_assert(base_mana_regen(64,true,false,false,false,252)==3);
  static_assert(base_mana_regen(65,true,true,false,false,252)==22);
  static_assert(base_mana_regen(65,true,true,true,false,252)==4);
  static_assert(base_mana_regen(65,true,true,false,true,252)==2);
  static_assert(base_mana_regen(65,false,true,false,false,252)==0);
  static_assert(effective_meditate(200,10)==220);
  static_assert(effective_meditate(240,10)==252);
  static_assert(effective_meditate(252,15)==252);
  static_assert(effective_meditate(0,10)==0 && effective_meditate(255,10)==0);
  static_assert(effective_meditate(200,-10)==200);
  static_assert(select_skill_mod(select_skill_mod(0,10),5)==10);
  static_assert(select_skill_mod(select_skill_mod(0,5),10)==10);
  static_assert(base_mana_regen(65,true,true,false,false,effective_meditate(200,10))==20);
  static_assert(base_mana_regen(65,true,true,false,false,effective_meditate(200,0))==19);
  static_assert(mana_regen_total(true,22,20,3,15)==55);
  static_assert(mana_regen_total(true,3,20,3,15)==36);
  static_assert(mana_regen_total(false,22,20,3,15)==0);
  static_assert(contextual_type(188,true)==188 && contextual_type(188,false)==188);
  static_assert(meditate_level_cap(11,12)==65);
  static_assert(meditate_level_cap(11,65)==252);
  static_assert(meditate_level_cap(15,65)==226);
  static_assert(meditate_level_cap(6,50)==240);
  static_assert(meditate_level_cap(2,7)==0);
  static_assert(effective_meditate_at_level(252,0,11,12)==65);
  static_assert(effective_meditate_at_level(252,10,11,12)==71);
  static_assert(effective_meditate_at_level(252,20,11,12)==78);
  static_assert(effective_meditate_at_level(252,10,11,65)==252);
  static_assert(effective_meditate_at_level(255,10,11,12)==0);
  static_assert(mounted_for_regen(false,true));
  static_assert(!mounted_for_regen(false,false));
  static_assert(sitting_for_regen(false,mounted_for_regen(false,true),false,false));
  static_assert(!sitting_for_regen(false,mounted_for_regen(false,true),false,true));
  static_assert(!sitting_for_regen(false,mounted_for_regen(false,true),true,false));
  static_assert(base_mana_regen(12,true,true,false,false,effective_meditate_at_level(252,0,11,12))==8);
  static_assert(mana_regen_total(true,8,0,1,3)==12);
  // Beta 23 in-game diagnostic snapshots: stationary/moving Gnome wizard
  // and Iksar NG+ necromancer, plus standing/sitting unmounted warrior.
  static_assert(hp_regen_total(base_hp_regen(65,true,false,false,false),3,65,3,9)==25);
  static_assert(hp_regen_total(base_hp_regen(65,false,false,false,false),3,65,3,9)==22);
  static_assert(mana_regen_total(true,base_mana_regen(65,true,true,false,false,
      effective_meditate_at_level(252,1,12,65)),19,3,43)==83);
  static_assert(mana_regen_total(true,base_mana_regen(65,true,false,false,false,252),19,3,43)==64);
  static_assert(effective_meditate_at_level(252,0,11,18)==95);
  static_assert(mana_regen_total(true,base_mana_regen(18,true,true,false,false,95),0,1,14)==25);
  static_assert(mana_regen_total(true,base_mana_regen(18,true,false,false,false,95),0,1,14)==16);
  static_assert(hp_regen_total(base_hp_regen(18,true,false,false,true),0,18,3,0)==7);
  static_assert(hp_regen_total(base_hp_regen(18,false,false,false,true),0,18,3,0)==5);
  static_assert(hp_regen_total(base_hp_regen(65,false,false,false,false),7,65,3,20)==37);
  static_assert(hp_regen_total(base_hp_regen(65,true,false,false,false),7,65,3,20)==40);

  assert(regen_aa(3,0,0)==3 && regen_aa(3,3,1)==7 && mana_aa(3,1)==4);
  Effects worn, buffs;
  worn.add(0,3); worn.add(15,10); worn.add(15,8); worn.add(11,141); worn.add(11,125);
  buffs.add(0,9); buffs.add(0,-100); buffs.add(15,27); buffs.add(15,18);
  buffs.add(11,170); buffs.add(98,115); buffs.add(119,30); buffs.add(119,25);
  assert(worn.hp==3 && worn.mana==18 && worn.haste1==41);
  assert(buffs.hp==9 && buffs.mana==45);
  assert(haste(65,worn,buffs).normal==100 && haste(65,worn,buffs).over==25);
  assert(haste_buff(65,buffs)==105);
  assert(haste(55,worn,buffs).normal==85);
  static_assert(normal_haste_capped(65, {100, 0}));
  static_assert(normal_haste_capped(65, {100, 25}));
  static_assert(!normal_haste_capped(65, {80, 20}));
  static_assert(!normal_haste_capped(65, {-70, 0}));
  static_assert(normal_haste_capped(55, {85, 0}));
  assert(haste(20,worn,Effects{}).normal==10);
  buffs.add(11,30);
  assert(haste(65,worn,buffs).normal==-70 && haste(65,worn,buffs).over==0);
  assert(haste_buff(65,buffs)==-70);
}
