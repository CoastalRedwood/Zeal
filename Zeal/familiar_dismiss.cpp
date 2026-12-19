#include "familiar_dismiss.h"

#include "callbacks.h"
#include "commands.h"
#include "game_functions.h"
#include "zeal.h"

namespace {
using namespace Zeal::GameStructures;
namespace Policy = Zeal::FamiliarDismissPolicy;

template <std::size_t N>
std::string_view bounded_name(const char (&name)[N]) {
  std::size_t size = 0;
  while (size < N && name[size]) ++size;
  return std::string_view(name, size);
}

int familiar_buff(GAMECHARINFO* chr, int required = 0) {
  if (!chr || chr->Class != Zeal::GameEnums::ClassTypes::Wizard) return 0;
  const int max_buffs = chr->GetMaxBuffs();
  if (max_buffs < 1 || max_buffs > 30) return 0;
  for (int slot = 0; slot < max_buffs; ++slot) {
    const auto* buff = chr->GetBuff(static_cast<WORD>(slot));
    if (!buff || !buff->BuffType || (required && buff->SpellId != required)) continue;
    const auto* spell = Zeal::Game::get_spell_from_id(buff->SpellId);
    if (!spell) continue;
    for (auto effect : spell->Attrib)
      if (effect == Policy::kFamiliarEffect) return buff->SpellId;
  }
  return 0;
}

bool wizard_ready(const Entity* self, const GAMECHARINFO* chr) {
  return Zeal::Game::is_in_game() && self && self->ActorInfo && chr && self->SpawnId &&
         chr->Class == Zeal::GameEnums::ClassTypes::Wizard &&
         self->Class == Zeal::GameEnums::ClassTypes::Wizard &&
         bounded_name(chr->Name) == bounded_name(self->Name);
}
}  // namespace

void FamiliarDismiss::reset() {
  window_.cancel();
  previous_character_.clear();
  previous_buff_ = 0;
  next_poll_ = 0;
}

void FamiliarDismiss::enter_zone() {
  // The first world entry has no pre-zone snapshot; tick() handles it once
  // player and saved per-character settings are ready. Preserve its bounded
  // window if EnterZone happens after the first ready main-loop callback.
  if (login_pending_ || window_.login()) {
    next_poll_ = 0;
    return;
  }
  window_.cancel();
  if (enabled_.get() && !previous_character_.empty())
    window_.arm(GetTickCount64(), previous_buff_);
  previous_buff_ = 0;
  next_poll_ = 0;
}

void FamiliarDismiss::tick() {
  if (!enabled_.get()) return;
  const auto now = GetTickCount64();
  if (now < next_poll_) return;
  next_poll_ = now + 250;
  const bool in_game = Zeal::Game::is_in_game();
  const auto* self = in_game ? Zeal::Game::get_self() : nullptr;
  auto* chr = in_game ? Zeal::Game::get_char_info() : nullptr;
  const bool ready = wizard_ready(self, chr);

  if (login_pending_ && ready && Zeal::Game::get_game()) {
    login_pending_ = false;
    previous_character_ = bounded_name(chr->Name);
    previous_buff_ = 0;
    window_.arm_login(now);
  }

  if (window_.active()) {
    const bool same_character = ready && bounded_name(chr->Name) == previous_character_;
    const int buff = same_character ? familiar_buff(chr, window_.buff()) : 0;
    const auto* pet = buff ? Zeal::Game::get_pet() : nullptr;
    const bool matches = pet && pet->SpawnId != self->SpawnId && Policy::matches_pet(
        true, pet->Type == Zeal::GameEnums::EntityTypes::NPC, self->SpawnId, pet->PetOwnerSpawnId,
        window_.expected_buff(buff), buff, bounded_name(chr->Name), bounded_name(pet->Name));
    if (window_.step(now, same_character && Zeal::Game::get_game(), matches)) {
      Zeal::Game::pet_command(Zeal::GameEnums::PetCommand::GoAway, 0);
      Zeal::Game::print_chat("Auto familiar: dismissal requested, familiar buff left alone.");
    }
    return;
  }
  if (!ready) return;
  previous_character_ = bounded_name(chr->Name);
  previous_buff_ = familiar_buff(chr);
}

void FamiliarDismiss::status() const {
  auto* chr = Zeal::Game::get_char_info();
  const auto* self = Zeal::Game::get_self();
  const auto* pet = Zeal::Game::get_pet();
  Zeal::Game::print_chat("Auto familiar: %s (%s).", enabled_.get() ? "ON" : "OFF",
                        window_.login() ? "waiting after login" : window_.active() ? "waiting after zone" : "idle");
  Zeal::Game::print_chat("Familiar buff ID: %d; pet: %.*s; owner ID: %u; self ID: %u.",
                        familiar_buff(chr), pet ? static_cast<int>(bounded_name(pet->Name).size()) : 4,
                        pet ? pet->Name : "none", pet ? static_cast<unsigned>(pet->PetOwnerSpawnId) : 0u,
                        self ? static_cast<unsigned>(self->SpawnId) : 0u);
}

FamiliarDismiss::FamiliarDismiss(ZealService* zeal) {
  zeal->callbacks->AddGeneric([this]() { reset(); login_pending_ = true; }, callback_type::CharacterSelect);
  zeal->callbacks->AddGeneric([this]() { enter_zone(); }, callback_type::EnterZone);
  zeal->callbacks->AddGeneric([this]() { tick(); }, callback_type::MainLoop);
  zeal->commands_hook->Add("/autofamiliar", {}, "Dismiss a wizard familiar after login or zoning (on, off, status).",
    [this](std::vector<std::string>& args) {
      if (!Zeal::Game::is_in_game()) return true;
      if (args.size() == 2 && args[1] == "on") {
        const auto* chr = Zeal::Game::get_char_info();
        if (!chr || chr->Class != Zeal::GameEnums::ClassTypes::Wizard) {
          Zeal::Game::print_chat("Auto familiar is available only to wizards.");
          return true;
        }
        reset();
        login_pending_ = false;  // Enabling mid-session must not simulate a fresh login.
        enabled_.set(true);
        tick();
      } else if (args.size() == 2 && args[1] == "off") {
        reset();
        login_pending_ = false;
        enabled_.set(false);
      } else if (args.size() > 2 || (args.size() == 2 && args[1] != "status")) {
        Zeal::Game::print_chat("Usage: /autofamiliar on | off | status");
        return true;
      }
      status();
      return true;
    });
}
