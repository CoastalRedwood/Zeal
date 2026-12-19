#include "../Zeal/bonus_stats.h"
#include <cassert>
using namespace Zeal::BonusStats;
int main() {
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
  assert(haste(20,worn,Effects{}).normal==10);
  buffs.add(11,30);
  assert(haste(65,worn,buffs).normal==-70 && haste(65,worn,buffs).over==0);
  assert(haste_buff(65,buffs)==-70);
}
