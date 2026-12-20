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
