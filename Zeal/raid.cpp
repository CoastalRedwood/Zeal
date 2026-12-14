#include "raid.h"

#include <algorithm>
#include <cctype>

#include "callbacks.h"
#include "commands.h"
#include "game_addresses.h"
#include "game_functions.h"
#include "game_structures.h"
#include "hook_wrapper.h"
#include "memory.h"
#include "string_util.h"
#include "zeal.h"

void Raid::callback_main() {
  if (pending_moves.empty()) return;

  if (!Zeal::Game::is_in_game() || !Zeal::Game::get_self() || !Zeal::Game::RaidInfo->is_in_raid()) {
    Zeal::Game::print_chat("Raid moves cancelled with %d not sent.", static_cast<int>(pending_moves.size()));
    pending_moves.clear();
    return;
  }

  const ULONGLONG current_time_ms = GetTickCount64();
  if (current_time_ms < next_move_time_ms) return;
  next_move_time_ms = current_time_ms + kMoveIntervalMs;

  Zeal::Game::do_say(true, "%s", pending_moves.front().c_str());
  pending_moves.pop_front();
  ++moves_sent;
  if (pending_moves.empty()) Zeal::Game::print_chat("Raid moves done: %d sent.", moves_sent);
}

Raid::~Raid() {}

void __fastcall SetLootTypeResponse(void *t, int unused, int p1) {
  ZealService *zeal = ZealService::get_instance();
  int new_loot_type = *(int *)(p1 + 0x84);
  if (new_loot_type == 4) {
    Zeal::Game::print_chat("The loot type is now - free for all");
    return;
  } else {
    zeal->hooks->hook_map["SetLootTypeResponse"]->original(SetLootTypeResponse)(t, unused, p1);
  }
}

static bool handle_raidmove(std::vector<std::string> &args) {
  auto target = Zeal::Game::get_target();
  if (!target) {
    Zeal::Game::print_chat("/raidmove requires a target.");
    return true;
  }  

  int group_number = 0;
  if (args.size() == 2 && Zeal::String::tryParse(args[1], &group_number, true)) {
      Zeal::Game::do_say(true, "#raidmove %s %d", target->Name, group_number);
  } else {
    Zeal::Game::print_chat("Usage: /raidmove [groupnumber]");
  }

  return true;
}

// Several #raidmove and #raidpromote commands from one line: /raidmoves <name> <group|lead> [...], group 0 being
// ungrouped. The whole line is checked first, so a mistyped or cut off one moves nobody. The commands are queued and
// sent one at a time in the order given. /raidmoves stop drops any not yet sent.
void Raid::handle_raidmoves(const std::vector<std::string> &args) {
  if (args.size() == 2 && args[1] == "stop") {
    Zeal::Game::print_chat("Raid moves stopped with %d not sent.", static_cast<int>(pending_moves.size()));
    pending_moves.clear();
    return;
  }

  static constexpr int kPromote = -1;
  std::vector<std::pair<std::string, int>> moves;
  bool valid = args.size() >= 3 && args.size() % 2 == 1;
  for (size_t i = 1; valid && i + 1 < args.size(); i += 2) {
    int group_number = kPromote;
    const std::string &name = args[i];
    valid = std::all_of(name.begin(), name.end(), [](unsigned char c) { return std::isalpha(c); }) &&
            (args[i + 1] == "lead" ||
             (Zeal::String::tryParse(args[i + 1], &group_number, true) && group_number >= 0 && group_number <= 12));
    if (valid) moves.emplace_back(name, group_number);
  }

  if (!valid) {
    Zeal::Game::print_chat("Usage: /raidmoves <name> <group 0-12 or lead> [<name> <group or lead> ...]");
    Zeal::Game::print_chat("Usage: /raidmoves stop");
    return;
  }

  if (!Zeal::Game::RaidInfo->is_in_raid()) {
    Zeal::Game::print_chat("/raidmoves requires being in a raid.");
    return;
  }

  if (pending_moves.empty()) moves_sent = 0;

  for (const auto &[name, group_number] : moves) {
    if (group_number == kPromote)
      pending_moves.push_back("#raidpromote " + name);
    else
      pending_moves.push_back("#raidmove " + name + " " + std::to_string(group_number));
  }
  Zeal::Game::print_chat("Queued %d raid commands, sending one per second.", static_cast<int>(moves.size()));
}

static bool handle_raidpromote() {
  auto target = Zeal::Game::get_target();
  if (!target) {
    Zeal::Game::print_chat("/raidpromote requires a target.");
    return true;
  }
  Zeal::Game::do_say(true, "#raidpromote %s", target->Name);
  return true;
}

Raid::Raid(ZealService *zeal) {
  mem::write<BYTE>(0x49E182, 4);  // allow for 4 types in setloottype
  mem::write<BYTE>(0x42FAB3, 4);  // allow for 4 types being set from the options window
  zeal->hooks->Add("SetLootTypeResponse", 0x49dbc1, SetLootTypeResponse,
                   hook_type_detour);  // add extra prints for new loot types
  zeal->callbacks->AddGeneric([this]() { callback_main(); });
  zeal->commands_hook->Add("/raidmove", {"/rm"}, "Moves your current target in the raid. Usage: /raidmove [groupnumber]",
                           [](std::vector<std::string> &args) { return handle_raidmove(args); });
  zeal->commands_hook->Add(
      "/raidmoves", {}, "Moves and promotes several raid members at once. Usage: /raidmoves <name> <group|lead> [...]",
      [this](std::vector<std::string> &args) {
        handle_raidmoves(args);
        return true;
      });
  zeal->commands_hook->Add("/raidpromote", {"/rp"}, "Promotes your current target to raid leader. Usage: /raidpromote",
                           [](std::vector<std::string> &args) { return handle_raidpromote(); });
}
