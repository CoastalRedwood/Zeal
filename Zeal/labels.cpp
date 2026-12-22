#include "labels.h"

#include "commands.h"
#include "bonus_stats.h"
#include "experience.h"
#include "game_addresses.h"
#include "game_functions.h"
#include "game_structures.h"
#include "game_ui.h"
#include "hook_wrapper.h"
#include "memory.h"
#include "string_util.h"
#include "stat_caps.h"
#include "tick.h"
#include "zeal.h"

void default_empty(Zeal::GameUI::CXSTR *str, bool *override_color, ULONG *color) {
  *override_color = 1;
  *color = 0xffc0c0c0;
  Zeal::Game::CXStr_PrintString(str, "");
}

// Returns horizontal target distance if <= 250.
static int get_target_distance() {
  auto self = Zeal::Game::get_self();
  auto target = Zeal::Game::get_target();
  if (!self || !target) return 0;
  int distance = static_cast<int>(self->Position.Dist2D(Zeal::Game::get_target()->Position));
  return (distance < 250) ? distance : 0;
}

namespace Bonus = Zeal::BonusStats;
namespace {
struct BonusSnapshot {
  Bonus::Effects worn, buffs;
  Bonus::Attack atk;
  Bonus::DamageShield ds;
  Zeal::Game::Mod2Totals mod2;
  int level = 0, hp_base = 0, hp_aa = 0, ft_aa = 0, mana_base = 0;
  int med_trained = 0, med_mod = 0, med_effective = 0, med_level_cap = 0;
  bool mount_entity = false, mount_buff = false, regen_sitting = false;
  int innate = 0, natural = 0, mental = 0, body = 0;
  bool mana_user = false, has_mana = false, valid = false;
};

void add_bonus_spell(Bonus::Effects &effects, Zeal::GameStructures::GAMECHARINFO *chr,
                     Zeal::GameStructures::SPELL *spell, int level,
                     Zeal::GameStructures::_GAMEBUFFINFO *buff = nullptr) {
  if (!spell || level <= 0 || level > 255) return;
  for (int index = 0; index < 12; ++index) {
    int attr = spell->Attrib[index];
    if (attr != 0 && attr != 15 && attr != 11 && attr != 98 && attr != 119) continue;
    int value = spell->CalculateAffectChange(chr, static_cast<BYTE>(level), static_cast<BYTE>(index));
    if (buff && buff->Modifier > 10 && spell->IsInstrumentModdableSpellEffect(static_cast<BYTE>(attr)))
      value = value * buff->Modifier / 10;
    effects.add(attr, value);
  }
}

BonusSnapshot read_bonuses() {
  BonusSnapshot out;
  auto *chr = Zeal::Game::get_char_info();
  auto *mgr = Zeal::Game::get_spell_mgr();
  if (!Zeal::Game::is_in_game() || !chr || !mgr || chr->Level < 1 || chr->Level > 65) return out;
  out.level = chr->Level;
  int count = chr->GetMaxBuffs();
  if (count < 1 || count > 30) return out;
  using namespace Zeal::GameEnums;
  // A hidden horse model can remove the mount entity without removing
  // the active horse buff or the server's stationary mount regen.
  const auto *self = Zeal::Game::get_self();
  const auto *mount = self && self->ActorInfo ? self->ActorInfo->Mount : nullptr;
  out.mount_entity = mount != nullptr;
  const auto *movement = mount ? mount : self;
  // Server mounted regeneration checks horizontal movement at the regen tick.
  // Client samples velocity for the preview; vertical drift alone is not movement.
  const bool moving = !movement ||
      Bonus::horizontal_movement(movement->MovementSpeedX, movement->MovementSpeedY);
  const auto stance = self ? self->StandingState : chr->StandingState;
  out.mana_user = chr->Class >= ClassTypes::Warrior && chr->Class <= ClassTypes::Beastlord &&
                  chr->Class != ClassTypes::Warrior && chr->Class != ClassTypes::Monk &&
                  chr->Class != ClassTypes::Rogue;
  out.has_mana = out.mana_user && chr->max_mana() > 0;
  out.med_trained = chr->Skills[SkillMeditate];
  out.mod2 = Zeal::Game::get_mod2_totals();
  for (int i = 0; i < GAME_NUM_INVENTORY_SLOTS; ++i) {
    if (i == EquipSlot::Ammo) continue;
    const auto *item = chr->InventoryItem[i];
    if (!item || item->Type != 0 || item->Common.RequiredLevel > out.level) continue;
    // Quarm sends SkillModType/Value directly in its Mac item packet.
    if (item->Common.SkillModType == SkillMeditate)
      out.med_mod = Bonus::select_skill_mod(out.med_mod, item->Common.SkillModValue);
    // The server duplicates the exposed worn effect in both item fields.
    // Never count both copies; clickies/procs aren't passive worn effects.
    int id = 0, level = 0;
    if (item->Common.IsStackableEx == ItemEffectWorn) {
      id = item->Common.SpellIdEx;
      level = item->Common.CastingLevelEx;
    } else if (item->Common.EffectType == ItemEffectWorn) {
      id = item->Common.SpellId;
      level = item->Common.CastingLevel;
    }
    if (id > 0 && id < GAME_NUM_SPELLS)
      add_bonus_spell(out.worn, chr, mgr->Spells[id], level > 0 ? level : out.level);
  }
  for (int slot = 0; slot < count; ++slot) {
    auto *buff = chr->GetBuff(static_cast<WORD>(slot));
    if (!buff || !buff->BuffType || buff->SpellId < 1 || buff->SpellId >= GAME_NUM_SPELLS) continue;
    auto *spell = mgr->Spells[buff->SpellId];
    if (spell) {
      for (int effect = 0; effect < 12; ++effect)
        if (spell->Attrib[effect] == Bonus::kSummonHorseEffect) out.mount_buff = true;
    }
    add_bonus_spell(out.buffs, chr, spell, buff->CasterLevel, buff);
  }
  out.regen_sitting = Bonus::sitting_for_regen(stance == Zeal::GameEnums::Stance::Sitting,
      Bonus::mounted_for_regen(out.mount_entity, out.mount_buff),
      Zeal::Game::is_autoattacking(), moving);
  out.hp_base = Bonus::base_hp_regen(out.level, out.regen_sitting,
      chr->Class == ClassTypes::Monk && stance == Zeal::GameEnums::Stance::Feigned,
      chr->Hunger == 0 || chr->Thirst == 0,
      chr->Race == RaceTypes::Iksar || chr->Race == RaceTypes::Troll);
  out.med_level_cap = Bonus::meditate_level_cap(chr->Class, out.level);
  out.med_effective = Bonus::effective_meditate_at_level(out.med_trained, out.med_mod, chr->Class, out.level);
  out.mana_base = Bonus::base_mana_regen(out.level, out.has_mana, out.regen_sitting,
      chr->Class == ClassTypes::Bard, chr->Hunger == 0 || chr->Thirst == 0, out.med_effective);
  out.innate = Bonus::alias_rank(chr->GetAbility(Bonus::kInnateRegenMacId), chr->GetAbility(Bonus::kLegacyInnateRegenMacId));
  out.natural = chr->GetAbility(Bonus::kNaturalHealingMacId);
  out.mental = Bonus::alias_rank(chr->GetAbility(Bonus::kMentalClarityMacId), chr->GetAbility(Bonus::kLegacyMentalClarityMacId));
  out.body = chr->GetAbility(Bonus::kBodyMindMacId);
  out.hp_aa = Bonus::regen_aa(out.innate, out.natural, out.body);
  out.ft_aa = Bonus::mana_aa(out.mental, out.body);
  // Native client totals already account for active spell effects and equipped worn
  // spell effects. Reuse the same ATK logic as Zeal's existing offense calculation.
  out.atk = Bonus::attack(chr->total_item_spell_affects(2),
      chr->total_spell_affects(2, false, nullptr),
      chr->is_spell_affecting_pc(Bonus::kPrimalAvatarSpellId));
  out.ds = Bonus::damage_shield(chr->total_item_spell_affects(59), out.mod2.damage_shield,
      chr->total_spell_affects(59, false, nullptr));
  out.valid = true;
  return out;
}

const BonusSnapshot &cached_bonuses() {
  static BonusSnapshot snapshot;
  static ULONGLONG last = 0;
  static const Zeal::GameStructures::GAMECHARINFO *last_chr = nullptr;
  auto now = GetTickCount64();
  auto *chr = Zeal::Game::get_char_info();
  if (chr != last_chr || now - last >= 250 || !snapshot.valid) {
    snapshot = read_bonuses();
    last = now;
    last_chr = chr;
  }
  return snapshot;
}

bool bonus_label(int type, Zeal::GameUI::CXSTR *str, bool *override_color, ULONG *color) {
  if (type < 150 || type > 188) return false;
  if (!str || !override_color || !color) return false;
  const auto &s = cached_bonuses();
  if (!s.valid) { default_empty(str, override_color, color); return true; }
  const auto h = Bonus::haste(s.level, s.worn, s.buffs);
  const auto cap_rgb = Zeal::StatCaps::argb(ZealService::get_instance()->labels_hook->setting_stat_cap_color.get());
  *override_color = true;
  *color = 0xffc0c0c0;
  auto capped = [&](int amount, int cap, bool percent, bool raw = false) {
    int shown = raw ? amount : Bonus::smaller(amount, cap);
    *color = cap > 0 && amount >= cap ? cap_rgb : (shown > 0 ? 0xff22dd22 : shown < 0 ? 0xffff7777 : 0xffc0c0c0);
    Zeal::Game::CXStr_PrintString(str, percent ? "%d/%d%%" : "%d/%d", shown, cap);
  };
  auto extra = [&](int value, bool percent = false) {
    *color = value > 0 ? 0xff22dd22 : value < 0 ? 0xffff7777 : 0xff808080;
    Zeal::Game::CXStr_PrintString(str, percent ? "%d%%" : "%d", value);
  };
  if (((type >= 153 && type <= 155) || type == 159) && !s.mana_user) {
    if (type == 153 || type == 159) Zeal::Game::CXStr_PrintString(str, "--");
    else default_empty(str, override_color, color);
    return true;
  }
  auto total = [&](int value, bool percent = false) {
    *color = value > 0 ? 0xffeeeeee : value < 0 ? 0xffff7777 : 0xffc0c0c0;
    Zeal::Game::CXStr_PrintString(str, percent ? "%d%%" : "%d", value);
  };
  // Optional class-aware label groups for compact windows; regular labels retain their meaning.
  if (type == 177 || type == 182) {
    const char *name = type == 177 ? (s.mana_user ? "FT" : "ATK") : (s.mana_user ? "ATK" : "DS");
    Zeal::Game::CXStr_PrintString(str, "%s", name);
    return true;
  }
  // Base mana label belongs only to the mana-user FT row. The same XML row
  // shows ATK on non-mana classes, so do not insert a mana number there.
  if (type == 188 && !s.mana_user) {
    Zeal::Game::CXStr_PrintString(str, "-");
    return true;
  }
  type = Bonus::contextual_type(type, s.mana_user);
  switch (type) {
    case 0: extra(0); break;  // Inapplicable AA column in a class-aware group.
    case 150: capped(s.worn.hp, Bonus::regen_cap(s.level), false, true); break;
    case 151: extra(s.hp_aa); break;
    case 152: extra(s.buffs.hp); break;
    case 153: capped(s.worn.mana, Bonus::kFtCap, false, true); break;
    case 154: extra(s.ft_aa); break;
    case 155: extra(s.buffs.mana); break;
    case 156: capped(h.normal, Bonus::haste_cap(s.level), true); break;
    case 157: extra(h.over, true); break;
    case 187: extra(s.hp_base); break;
    case 188: extra(s.mana_base); break;
    case 158: total(Bonus::hp_regen_total(s.hp_base, s.worn.hp, s.level, s.hp_aa, s.buffs.hp)); break;
    case 159: total(Bonus::mana_regen_total(s.has_mana, s.mana_base, s.worn.mana, s.ft_aa, s.buffs.mana)); break;
    case 160:
      total(h.normal + h.over, true);
      if (Bonus::normal_haste_capped(s.level, h)) *color = cap_rgb;
      break;
    case 161: extra(s.worn.haste1, true); break;
    case 162: extra(Bonus::haste_buff(s.level, s.buffs)); break;
    case 163: total(s.atk.total()); break;
    case 164: capped(s.atk.worn, Bonus::kWornAtkCap, false, true); break;
    case 165: extra(s.atk.buff); break;
    case 166: total(s.ds.total()); break;
    case 167: extra(s.ds.gear()); break;
    case 168: extra(s.ds.buff); break;
    // Raw worn Mod2 totals / reference server caps, not authoritative server values.
    case 169: capped(s.mod2.shielding, Bonus::kShieldingCap, true, true); break;
    case 170: capped(s.mod2.spell_shield, Bonus::kSpellShieldCap, true, true); break;
    case 171: capped(s.mod2.stun_resist, Bonus::kStunResistCap, true, true); break;
    case 172: capped(s.mod2.strikethrough, Bonus::kStrikethroughCap, true, true); break;
    case 173: capped(s.mod2.accuracy, Bonus::kAccuracyCap, false, true); break;
    case 174: capped(s.mod2.avoidance, Bonus::kAvoidanceCap, false, true); break;
    case 175: capped(s.mod2.combat_effects, Bonus::kCombatEffectsCap, false, true); break;
    case 176: capped(s.mod2.damage_shield, Bonus::kItemDamageShieldCap, false, true); break;
  }
  return true;
}
}  // namespace

bool GetLabelFromEq(int type, Zeal::GameUI::CXSTR *str, bool *override_color, ULONG *color) {
  ZealService *zeal = ZealService::get_instance();
  if (!Zeal::Game::is_in_game())
    return ZealService::get_instance()->hooks->hook_map["GetLabel"]->original(GetLabelFromEq)(type, str, override_color,
                                                                                              color);
  if (zeal->labels_hook && bonus_label(type, str, override_color, color)) return true;
  // Let the native client compute the actual displayed stat and its normal color.
  // Only replace the color of a capped stat, never the text or original result.
  if (Zeal::StatCaps::is_stat_label(type) && zeal->labels_hook &&
      zeal->labels_hook->setting_show_stat_caps.get()) {
    const bool result = zeal->hooks->hook_map["GetLabel"]->original(GetLabelFromEq)(type, str, override_color, color);
    auto *character = Zeal::Game::get_char_info();
    if (result && character && str && str->Data && override_color && color) {
      const int max_stat = Zeal::StatCaps::cap(type, character->Level,
          character->GetAbility(Zeal::StatCaps::kPlanarPowerMacId),
          character->GetAbility(Zeal::StatCaps::kInnateEnlightenmentMacId));
      const char *value = str->CastToCharPtr();
      if (value && Zeal::StatCaps::at_cap(value, max_stat)) {
        *override_color = true;
        *color = Zeal::StatCaps::argb(zeal->labels_hook->setting_stat_cap_color.get());
      }
    }
    return result;
  }
  switch (type) {
    case 28:
      if (str && Zeal::Game::get_target()) {
        bool show_spawn_id = zeal->labels_hook->setting_show_target_spawn_id.get();  // Append the spawn ID.
        bool show_distance = zeal->labels_hook->setting_show_target_distance.get();  // Append the distance.
        int distance = show_distance ? get_target_distance() : 0;
        show_distance = show_distance && distance > 0;
        if (show_spawn_id || show_distance) {
          const char *name = Zeal::Game::trim_name(Zeal::Game::get_target()->Name);
          char *global_target_buffer = reinterpret_cast<char *>(0x00630884);  // Hard-coded 0x100 global buffer.
          if (show_spawn_id && show_distance)
            snprintf(global_target_buffer, 0x100, "%s (%d, %d)", name, Zeal::Game::get_target()->SpawnId, distance);
          else if (show_spawn_id)
            snprintf(global_target_buffer, 0x100, "%s (%d)", name, Zeal::Game::get_target()->SpawnId);
          else
            snprintf(global_target_buffer, 0x100, "%s (%d)", name, distance);
          str->Set(global_target_buffer);  // Native client code copies to the global buffer then does the set.
          if (override_color) *override_color = false;
          return true;
        }
      }
      break;
    case 29:
      if (str && (!Zeal::Game::get_target() || Zeal::Game::get_target()->Type > 1)) {
        str->Set("");  // Clear the "0" when there is no target or a corpse.
        if (override_color) *override_color = false;
        *reinterpret_cast<int *>(0x00630984) = 0;  // Value is written to a global.
        return true;
      }
      break;
    case 80: {
      if (!zeal->experience && Zeal::Game::get_char_info()) return true;
      int max_mana = Zeal::Game::get_char_info()
                         ->max_mana();  //  Zeal::Game::GameInternal::get_max_mana(*Zeal::Game::ptr_LocalPC, 0);
      int mana =
          Zeal::Game::get_char_info()->mana();  // Zeal::Game::GameInternal::get_cur_mana(*Zeal::Game::ptr_LocalPC, 0);
      Zeal::Game::CXStr_PrintString(str, "%d/%d", mana, max_mana);
      *override_color = false;
      return true;
    }
    case 81: {
      if (!zeal->experience) return true;
      Zeal::Game::CXStr_PrintString(str, "%.f", zeal->experience->get_exp_per_hour_pct());
      *override_color = false;
      return true;
    }
    case 82: {
      Zeal::GameStructures::Entity *target = Zeal::Game::get_target();
      if (target && target->PetOwnerSpawnId > 0) {
        Zeal::GameStructures::Entity *owner = Zeal::Game::get_entity_by_id(target->PetOwnerSpawnId);
        if (owner) {
          Zeal::Game::CXStr_PrintString(str, "%s", owner->Name);
          *override_color = false;
        }
      } else {
        default_empty(str, override_color, color);
      }
      return true;
    }
    case 83:  // Number of empty inventory slots.
    {
      int num_empty = Zeal::Game::get_num_empty_inventory_slots();
      Zeal::Game::CXStr_PrintString(str, "%d", num_empty);
      *override_color = true;
      *color = (num_empty <= 0) ? 0xffff0000 : ((num_empty == 1) ? 0xffffff00 : 0xffc0c0c0);
      return true;
    }
    case 84:  // Total number of inventory slots.
      Zeal::Game::CXStr_PrintString(str, "%d", Zeal::Game::get_num_inventory_slots());
      *override_color = false;
      return true;
    case 85:  // Number of filled inventory slots.
    {
      int total_num = Zeal::Game::get_num_inventory_slots();
      int num_empty = Zeal::Game::get_num_empty_inventory_slots();
      Zeal::Game::CXStr_PrintString(str, "%d", total_num - num_empty);
      *override_color = true;
      *color = (num_empty <= 0) ? 0xffff0000 : ((num_empty == 1) ? 0xffffff00 : 0xffc0c0c0);
      return true;
    }
    case 86: {
      if (!zeal->experience) return true;
      Zeal::Game::CXStr_PrintString(str, "%.f", zeal->experience->get_aa_exp_per_hour_pct());
      *override_color = false;
      return true;
    }
    case 87: {  // Distance to the target. Blank beyond 250 units, the same limit as the pipe's target_loc.
      auto *self = Zeal::Game::get_self();
      auto *target = Zeal::Game::get_target();
      double distance = (self && target && target != self) ? target->Position.Dist2D(self->Position) : -1;
      if (distance < 0 || distance >= 250) {
        default_empty(str, override_color, color);
        return true;
      }
      Zeal::Game::CXStr_PrintString(str, "%.0f", distance);
      *override_color = false;
      return true;
    }
    case 88:    // Target level.
    case 89: {  // Target class, short form (WAR, CLR, ...).
      // Blank for corpses, and for /anonymous or /roleplay players, whose level and class /who hides.
      auto *target = Zeal::Game::get_target();
      if (!target || target->Type > 1 || (target->Type == 0 && target->AnonymousState)) {
        default_empty(str, override_color, color);
        return true;
      }
      if (type == 88)
        Zeal::Game::CXStr_PrintString(str, "%d", target->Level);
      else
        Zeal::Game::CXStr_PrintString(str, "%s", Zeal::Game::class_name_short(target->Class).c_str());
      *override_color = false;
      return true;
    }
    case 124: {
      if (Zeal::Game::get_char_info()) Zeal::Game::CXStr_PrintString(str, "%d", Zeal::Game::get_char_info()->mana());
      *override_color = false;
      return true;
    }
    case 125: {
      if (Zeal::Game::get_char_info())
        Zeal::Game::CXStr_PrintString(str, "%d", Zeal::Game::get_char_info()->max_mana());
      *override_color = false;
      return true;
    }
    case 134: {
      auto controlled = Zeal::Game::get_controlled();
      auto actor = controlled ? controlled->ActorInfo : nullptr;
      if (actor && actor->Rider && controlled->Race == 0xd8)  // Horse with a rider.
        actor = actor->Rider->ActorInfo;
      if (actor && actor->CastingSpellId) {
        int spell_id = actor->CastingSpellId;
        if (spell_id == kInvalidSpellId) spell_id = 0;  // avoid crash while player is not casting a spell
        Zeal::GameStructures::SPELL *casting_spell = Zeal::Game::get_spell_mgr()->Spells[spell_id];
        Zeal::Game::CXStr_PrintString(str, "%s", casting_spell->Name);
        *override_color = false;
      }
      return true;
    }
    case 135:  // Buff 16
    case 136:  // Buff 17
    case 137:  // Buff 18
    case 138:  // Buff 19
    case 139:  // Buff 20
    case 140:  // Buff 21
    case 141:  // Buff 22
    case 142:  // Buff 23
    case 143:  // Buff 24
    case 144:  // Buff 25
    case 145:  // Buff 26
    case 146:  // Buff 27
    case 147:  // Buff 28
    case 148:  // Buff 29
    case 149:  // Buff 30
      break;   // Reserved - These labels are supported by the game.dll
    case 255:  // debug label
    {
      Zeal::Game::CXStr_PrintString(str, "%s", ZealService::get_instance()->labels_hook->debug_info.c_str());
      ZealService::get_instance()->labels_hook->debug_info = "";
      *override_color = false;
      return true;
    }
    default:
      break;
  }
  return ZealService::get_instance()->hooks->hook_map["GetLabel"]->original(GetLabelFromEq)(type, str, override_color,
                                                                                            color);
}

static int get_remaining_cast_recovery_time() {
  auto self = Zeal::Game::get_self();
  auto actor_info = self ? self->ActorInfo : nullptr;
  auto display = Zeal::Game::get_display();
  if (!self || !actor_info || !display) return 0;

  DWORD game_time = display->GameTimeMs;
  if (actor_info->FizzleTimeout <= game_time) return 0;  // Idle state.
  return actor_info->FizzleTimeout - game_time;
}

static int get_attack_timer_gauge(Zeal::GameUI::CXSTR *str) {
  // Logic for the attack recovery timer was copied from DoProcessTime() which sets 0x007cd844.
  auto self = Zeal::Game::get_self();
  auto actor_info = self ? self->ActorInfo : nullptr;
  auto char_info = Zeal::Game::get_char_info();
  bool ready_to_attack = *reinterpret_cast<bool *>(0x007cd844);  // 0 = attacking, 1 = ready.
  if (!self || !actor_info || !char_info || ready_to_attack) {
    if (str) str->Set("");
    return 0;
  }

  UINT range_delay = 0;
  bool is_bow = false;
  if (actor_info->LastAttack == 11) {  // Ranged.
    // Calculate ranged time.
    auto range_item = char_info->InventoryItem[10];  // Ranged slot.
    if (range_item && range_item->Common.AttackDelay) {
      if (range_item->Common.Skill < 6 || range_item->Common.Skill == 0xd)
        range_delay = range_item->Common.AttackDelay * 100;
      else if (range_item->Common.Skill == 0x16)
        range_delay = reinterpret_cast<UINT **>(0x007f7aec)[range_item->Common.AttackDelay][1];
      is_bow = range_delay && (range_item->Common.Skill == 5);
    }
  }

  UINT attack_delay = range_delay;  // Use range_delay if it was set non-zero above.
  if (attack_delay == 0) {
    auto primary_item = char_info->InventoryItem[12];        // Primary slot.
    if (!primary_item || !primary_item->Common.AttackDelay)  // No weapon or not a weapon.
      attack_delay = Zeal::Game::get_hand_to_hand_delay() * 100;
    else if (primary_item->Common.Skill < 6 || primary_item->Common.Skill == 0x2d)  // Uses patched 0x2d, not 0xd.
      attack_delay = primary_item->Common.AttackDelay * 100;
    else if (primary_item->Common.Skill == 0x16)  // Hand-to-hand skilldict lookup.
      attack_delay = reinterpret_cast<UINT **>(0x007f7aec)[primary_item->Common.AttackDelay][1];
  }

  if (attack_delay) attack_delay = self->ModifyAttackSpeed(attack_delay, is_bow);

  UINT delay_time = Zeal::Game::get_game_time() - actor_info->AttackTimer;
  if (attack_delay == 0 || attack_delay <= delay_time) {
    if (str) str->Set("");
    return 0;
  }

  int time_left = attack_delay - delay_time;
  if (str) {
    int secs_left = (time_left + 999) / 1000;  // Show 3, 2, 1, 0 countdown effectively.
    Zeal::Game::CXStr_PrintString(str, "%i", secs_left);
  }

  const int full_duration = attack_delay;  // Use 4 seconds as the normalization factor.
  return max(0, min(1000, 1000 * time_left / attack_delay));
}

static int get_recast_time_gauge(int index, Zeal::GameUI::CXSTR *str) {
  bool invalid_index = index < 0 || index >= GAME_NUM_SPELL_GEMS;

  auto self = Zeal::Game::get_self();
  auto actor_info = self ? self->ActorInfo : nullptr;
  auto char_info = Zeal::Game::get_char_info();
  auto display = Zeal::Game::get_display();
  if (invalid_index || !self || !actor_info || !char_info || !display) {
    if (str) str->Set("0");
    return 0;
  }

  // Empty gauge if recast timeout is < current game time or the fizzle timeout (GCD).
  int game_time = display->GameTimeMs;
  int spell_id = char_info->MemorizedSpell[index];
  if (!Zeal::Game::Spells::IsValidSpellIndex(spell_id) || actor_info->CastingSpellId == spell_id ||
      actor_info->RecastTimeout[index] <= game_time) {
    if (str) str->Set("0");
    return 0;
  }

  int time_left = actor_info->RecastTimeout[index] - game_time;
  if (str) {
    int secs_left = (time_left + 500) / 1000;
    Zeal::Game::CXStr_PrintString(str, "%i", secs_left);
  }

  auto sp_mgr = Zeal::Game::get_spell_mgr();
  int full_duration = sp_mgr ? sp_mgr->Spells[spell_id]->RecastTime : 0;
  full_duration = max(1000, full_duration);  // Ensure non-zero and reasonable number.
  return max(0, min(1000, 1000 * time_left / full_duration));
}

int GetGaugeFromEq(int type, Zeal::GameUI::CXSTR *str) {
  ZealService *zeal = ZealService::get_instance();
  switch (type) {
    case 23: {
      if (!zeal->experience)  // possible nullptr crash (race condition)
        return 0;
      float fpct = zeal->experience->get_exp_per_hour_pct() / 100.f;
      return (int)(std::clamp(1000.f * fpct, 0.f, 1000.f));
    }
    case 24:  // Server Tick
    {
      if (zeal->tick) return zeal->tick->GetTickGauge(str);
      return 0;
    }
    case 25:  // Global cast recovery gauge.
    {
      static constexpr int kNominalMaxRecoveryTime = 2500;  // In milliseconds.
      int recovery_time = get_remaining_cast_recovery_time();
      int value = max(0, min(1000, recovery_time * 1000 / kNominalMaxRecoveryTime));
      Zeal::Game::CXStr_PrintString(str, "%i", (recovery_time + 500) / 1000);
      return value;
    }
    case 26:  // Spell0 recast time.
    case 27:  // Spell1 recast time.
    case 28:  // Spell2 recast time.
    case 29:  // Spell3 recast time.
    case 30:  // Spell4 recast time.
    case 31:  // Spell5 recast time.
    case 32:  // Spell6 recast time.
    case 33:  // Spell7 recast time.
      return get_recast_time_gauge(type - 26, str);
    case 34:  // Attack recovery timer.
      return get_attack_timer_gauge(str);
    case 35: {
      if (!zeal->experience)  // possible nullptr crash (race condition)
        return 0;
      float fpct = zeal->experience->get_aa_exp_per_hour_pct() / 100.f;
      return (int)(std::clamp(1000.f * fpct, 0.f, 1000.f));
    }
    default:
      break;
  }

  int result = ZealService::get_instance()->hooks->hook_map["GetGauge"]->original(GetGaugeFromEq)(type, str);

  switch (type) {
    case 11:  // Intercept the player HP gauges (group window typically) to tag the leader.
    case 12:
    case 13:
    case 14:
    case 15: {
      const Zeal::GameStructures::GroupInfo *group_info = Zeal::Game::GroupInfo;
      if (group_info->is_in_group() && strcmp(str->CastToCharPtr(), group_info->LeaderName) == 0) {
        std::string name = std::string(*str) + "*";
        str->Set(name.c_str());
      }
    } break;
    default:
      break;
  }
  return result;
}

void Labels::print_debug_info(std::string data) { debug_info = data; }

void Labels::print_debug_info(const char *format, ...) {
  va_list argptr;
  char buffer[512];
  va_start(argptr, format);
  // printf()
  vsnprintf(buffer, 511, format, argptr);
  va_end(argptr);
  if (debug_info.length() > 0)
    debug_info += "\n" + std::string(buffer);
  else
    debug_info += std::string(buffer);
}

void Labels::callback_main() {}

bool Labels::GetLabel(int type, std::string &str) {
  Zeal::GameUI::CXSTR tmp("");
  bool override = false;
  ULONG color = 0;
  bool val = GetLabelFromEq(type, (Zeal::GameUI::CXSTR *)&tmp, &override, &color);
  if (tmp.Data) {
    str = std::string(tmp);
    tmp.FreeRep();
  }
  return val;
}

int Labels::GetGauge(int type, std::string &str) {
  Zeal::GameUI::CXSTR tmp("");
  int value = GetGaugeFromEq(type, (Zeal::GameUI::CXSTR *)&tmp);
  if (tmp.Data) {
    str = std::string(tmp);
    tmp.FreeRep();
  }
  return value;
}

Labels::~Labels() {}

Labels::Labels(ZealService *zeal) {
  zeal->commands_hook->Add("/labels", {}, "prints all labels", [this](std::vector<std::string> &args) {
    if (args.size() == 2 && Zeal::String::compare_insensitive(args[1], "showtargetspawnid")) {
      setting_show_target_spawn_id.toggle();
      Zeal::Game::print_chat("Show target spawn id: %s", setting_show_target_spawn_id.get() ? "ON" : "OFF");
      return true;
    }
    if (args.size() == 2 && Zeal::String::compare_insensitive(args[1], "showtargetdistance")) {
      setting_show_target_distance.toggle();
      Zeal::Game::print_chat("Show target distance (if < 250): %s", setting_show_target_distance.get() ? "ON" : "OFF");
      return true;
    }
    if (args.size() == 2 && Zeal::String::compare_insensitive(args[1], "showstatcaps")) {
      setting_show_stat_caps.toggle();
      Zeal::Game::print_chat("Show stat caps: %s", setting_show_stat_caps.get() ? "ON" : "OFF");
      return true;
    }
    if (args.size() >= 2 && Zeal::String::compare_insensitive(args[1], "statcapcolor")) {
      int rgb = Zeal::StatCaps::valid_rgb_or_default(setting_stat_cap_color.get());
      bool valid = false;
      if (args.size() == 2) {  // Report the current color without changing it.
        valid = true;
      } else if (args.size() == 3 && Zeal::String::compare_insensitive(args[2], "reset")) {
        rgb = Zeal::StatCaps::kDefaultRgb;
        valid = true;
      } else if (args.size() == 3) {
        valid = Zeal::StatCaps::parse_hex(args[2], rgb);
      } else if (args.size() == 5) {
        valid = Zeal::StatCaps::parse_rgb(args[2], args[3], args[4], rgb);
      }
      if (!valid) {
        Zeal::Game::print_chat("Usage: /labels statcapcolor [R G B | RRGGBB | reset] (RGB 0-255)");
        return true;
      }
      if (args.size() > 2) setting_stat_cap_color.set(rgb);
      Zeal::Game::print_chat("Stat cap color: #%06X (RGB %d %d %d)",
          static_cast<unsigned int>(rgb), (rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
      return true;
    }
    if (args.size() == 2 && Zeal::String::compare_insensitive(args[1], "statcaps")) {
      auto *character = Zeal::Game::get_char_info();
      if (!Zeal::Game::is_in_game() || !character) {
        Zeal::Game::print_chat("Stat caps: enter the world first.");
        return true;
      }
      const int pp = character->GetAbility(Zeal::StatCaps::kPlanarPowerMacId);
      const int ie = character->GetAbility(Zeal::StatCaps::kInnateEnlightenmentMacId);
      Zeal::Game::print_chat("Stat caps: level %d, Planar Power %d, Innate Enlightenment %d",
          character->Level, pp, ie);
      Zeal::Game::print_chat("Stat caps: STR/STA/DEX/AGI/CHA %d, INT/WIS %d",
          Zeal::StatCaps::cap(5, character->Level, pp, ie),
          Zeal::StatCaps::cap(10, character->Level, pp, ie));
      return true;
    }
    if (args.size() == 2 && Zeal::String::compare_insensitive(args[1], "bonuses")) {
      const auto s = read_bonuses();
      if (!s.valid) { Zeal::Game::print_chat("Bonus stats: enter the world first."); return true; }
      const auto h = Bonus::haste(s.level, s.worn, s.buffs);
      Zeal::Game::print_chat("Regen: total %d; base %d, worn %d/%d, AA +%d, buffs +%d", Bonus::hp_regen_total(s.hp_base, s.worn.hp, s.level, s.hp_aa, s.buffs.hp), s.hp_base, s.worn.hp, Bonus::regen_cap(s.level), s.hp_aa, s.buffs.hp);
      Zeal::Game::print_chat("FT: mana regen total %d; base %d, worn %d/%d, AA +%d, buffs %+d (mana user %s)",
          Bonus::mana_regen_total(s.has_mana, s.mana_base, s.worn.mana, s.ft_aa, s.buffs.mana),
          s.mana_base, s.worn.mana, s.mana_user ? Bonus::kFtCap : 0, s.ft_aa, s.buffs.mana, s.mana_user ? "yes" : "no");
      if (s.mana_user)
        Zeal::Game::print_chat("Meditate: trained %d, level cap %d, worn modifier %+d%%, effective %d (hard cap 252)",
            s.med_trained <= 252 ? s.med_trained : 0, s.med_level_cap, s.med_mod, s.med_effective);
      Zeal::Game::print_chat("Regen posture: %s; mount entity %s, mount buff %s",
          s.regen_sitting ? "sitting/mounted idle" : "standing/moving",
          s.mount_entity ? "yes" : "no", s.mount_buff ? "yes" : "no");
      Zeal::Game::print_chat("Haste: worn %d%%, buff v1 %d%%, v2 %d%%, v3 %d%%; effective %d/%d%% %+d%%",
          s.worn.haste1, s.buffs.haste1, s.buffs.haste2, s.buffs.haste3, h.normal, Bonus::haste_cap(s.level), h.over);
      Zeal::Game::print_chat("Bonus ATK: total %d; worn %d/%d, spell %+d (raw offense, not displayed ATK)",
          s.atk.total(), s.atk.worn, Bonus::kWornAtkCap, s.atk.buff);
      Zeal::Game::print_chat("DS estimate: total %d; gear %d (worn spell %d, mod2 %d/%d), buffs %+d",
          s.ds.total(), s.ds.gear(), s.ds.worn_spell, s.ds.mod2, Bonus::kItemDamageShieldCap, s.ds.buff);
      Zeal::Game::print_mod2_stats(USERCOLOR_DEFAULT);
      Zeal::Game::print_chat("AA ranks: Innate Regeneration %d, Natural Healing %d, Mental Clarity %d, Body and Mind %d",
          s.innate, s.natural, s.mental, s.body);
      return true;
    }
    if (args.size() == 2 && Zeal::String::compare_insensitive(args[1], "print")) {
      for (int i = 0; i < 200; i++) {
        Zeal::GameUI::CXSTR tmp("");
        bool override = false;
        ULONG color = 0;
        GetLabelFromEq(i, (Zeal::GameUI::CXSTR *)&tmp, &override, &color);
        if (tmp.Data) {
          Zeal::Game::print_chat("label: %i value: %s", i, tmp.CastToCharPtr());
          tmp.FreeRep();
        }
      }
      return true;
    }

    Zeal::Game::print_chat("Usage: /labels print (prints out all labels and values)");
    Zeal::Game::print_chat("       /labels showtargetspawnid (toggles the spawn id visibility)");
    Zeal::Game::print_chat("       /labels showtargetdistance (toggles the target distance visibility)");
    Zeal::Game::print_chat("       /labels showstatcaps (toggles colored capped stats - beta)");
    Zeal::Game::print_chat("       /labels statcapcolor [R G B | RRGGBB | reset] (sets or reports cap color)");
    Zeal::Game::print_chat("       /labels statcaps (prints detected AA ranks and stat caps)");
    Zeal::Game::print_chat("       /labels bonuses (prints regen, haste, bonus ATK and DS estimates)");
    return true;
  });

  zeal->hooks->Add("GetLabel", Zeal::Game::GameInternal::fn_GetLabelFromGame, GetLabelFromEq, hook_type_detour);
  zeal->hooks->Add("GetGauge", Zeal::Game::GameInternal::fn_GetGaugeLabelFromGame, GetGaugeFromEq, hook_type_detour);
}
