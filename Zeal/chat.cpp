#include "chat.h"

#include <algorithm>
#include <format>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <unordered_set>

#include "binds.h"
#include "callbacks.h"
#include "chatfilter.h"
#include "commands.h"
#include "entity_manager.h"
#include "game_addresses.h"
#include "game_functions.h"
#include "game_packets.h"
#include "game_structures.h"
#include "game_ui.h"
#include "hook_wrapper.h"
#include "labels.h"
#include "memory.h"
#include "nameplate.h"
#include "string_util.h"
#include "zeal.h"

std::map<std::string, std::string> channelPrefixes = {
    {"guild", "G"},             // Guild
    {"party", "P"},             // Group (Received)
    {"group", "P"},             // Group (Sent)
    {"shout", "Sh"},            // Shout
    {"auction", "A"},           // Auction
    {"out of character", "O"},  // OOC
    {"BROADCAST", "B"},         // Broadcast
    {"tell", "Fr"},             // Tell (Received)
    {"say", "S"},               // Say
    {"told", "To"},             // TellEcho (Sent)
    {"raid", "R"},              // Raid
};

std::string autoInvitePassword;  // Non-persistent
std::string playerRolling;

std::string ReadFromClipboard() {
  std::string text;
  if (OpenClipboard(nullptr)) {
    HANDLE hData = GetClipboardData(CF_TEXT);
    if (hData != nullptr) {
      char *pszText = static_cast<char *>(GlobalLock(hData));
      if (pszText != nullptr) {
        text = pszText;
        GlobalUnlock(hData);
      }
    }
    CloseClipboard();
  }
  return text;
}

void SetClipboardText(const std::string &text) {
  if (OpenClipboard(nullptr)) {
    EmptyClipboard();
    HGLOBAL hClipboardData = GlobalAlloc(GMEM_MOVEABLE, text.length() + 1);
    if (hClipboardData != nullptr) {
      char *buffer = static_cast<char *>(GlobalLock(hClipboardData));
      if (buffer != nullptr) {
        memcpy(buffer, text.c_str(), text.length());
        buffer[text.length()] = '\0';  // Null-terminate the string
        GlobalUnlock(hClipboardData);
        SetClipboardData(CF_TEXT, hClipboardData);
      } else {
        std::cerr << "Failed to lock clipboard memory." << std::endl;
      }
    } else {
      std::cerr << "Failed to allocate memory for clipboard data." << std::endl;
    }
    CloseClipboard();
  } else {
    std::cerr << "Failed to open clipboard." << std::endl;
  }
}

std::string StripSpecialCharacters(const std::string &input) {
  std::string result = input;
  result.erase(std::remove_if(result.begin(), result.end(), [](char c) { return c == '\n' || c == '\r'; }),
               result.end());
  return result;
}

std::string abbreviateChat(const std::string &original_message) {
  // Pattern to look for chat messages
  static const std::regex chat_pattern(
      R"(^([\w ]+) (?:(?:say to your |says? |tells the |tell your |(told|tell)s? )(say)?(?:\w+:)?([\w\d: ]+)|(auction|say|shout|BROADCAST)[sS]?),?[^']+'(.*)'\s*$)");

  static const std::regex roll_player_pattern(R"(^\*\*A Magic Die is rolled by (\w+)\.$)");
  static const std::regex roll_result_pattern(
      R"(^\*\*It could have been any number from (\d+) to (\d+), but this time it turned up a (\d+)\.$)");

  std::smatch match;

  if (std::regex_search(original_message, match, chat_pattern)) {
    // match[1] is always the sender
    // match[6] is always the message
    // The channel can be one of the folllowing
    //   match[5] if it exists
    //   match[4] if it's a number (e.g. 1 from 'General:1')
    //   match[4] if it's a known (e.g. 'party', 'guild')
    //   otherwise, match[2] is the channel

    std::string sender = match[1].str();
    std::string message = match[6].str();
    std::string channel;
    std::string channel_prefix;
    if (match[5].matched) {
      channel = match[5].str();
    } else if (match[4].matched) {
      if (std::regex_match(match[4].str(), std::regex(R"(\d+)"))) {
        channel = match[4].str();
        channel_prefix = channel;  // Use the number for the prefix
        // Could be a channel or a player, so need to be specific
      } else if (match[4].str() == "party" || match[4].str() == "group" || match[4].str() == "guild" ||
                 match[4].str() == "raid" || match[4].str() == "out of character") {
        channel = match[4].str();
      } else {
        channel = match[2].str();
      }
    }

    // Match known channels with prefixes (if not already set)
    if (channel_prefix.empty() && channelPrefixes.count(channel)) {
      channel_prefix = channelPrefixes[channel];
    }

    // Abort if a prefix wasn't found
    if (channel_prefix.empty()) {
      return original_message;
    }

    if (channel == "told") {
      // For told, match[4] is the sender
      sender = match[4].str();
    }

    // Replace you with your actual name
    if (sender == "You") {
      Zeal::GameStructures::Entity *self = Zeal::Game::get_self();
      if (self) {
        sender = self->Name;
      }
    }

    std::string newMessage = "[" + channel_prefix + "] [" + sender + "]: " + message;
    return newMessage;
  }

  if (std::regex_search(original_message, match, roll_player_pattern)) {
    playerRolling = match[1].str();  // Player will be used when the actual roll result is printed
    return std::string();            // Prevent this line from being printed
  }

  if (std::regex_search(original_message, match, roll_result_pattern)) {
    if (playerRolling.length() == 0)  // Just in case
      playerRolling = "?????";
    std::string rollMin = match[1].str();
    std::string rollMax = match[2].str();
    std::string rollResult = match[3].str();
    std::string newMessage = "[" + rollMin + "-" + rollMax + "]: " + rollResult + " rolled by " + playerRolling + ".";
    playerRolling = std::string();  // Clear it for the next person
    return newMessage;
  }

  // If there were no matches, return the original message
  return original_message;
}

DWORD get_class_color(std::string character_name, short channel) {
  static const std::unordered_set<int> valid_channels_you = {
      USERCOLOR_SPELLS,         USERCOLOR_YOU_HIT_OTHER,   USERCOLOR_OTHER_HIT_YOU,  USERCOLOR_YOU_MISS_OTHER,
      USERCOLOR_OTHER_MISS_YOU, USERCOLOR_DISCIPLINES,     USERCOLOR_YOUR_DEATH,     USERCOLOR_OTHER_DEATH,
      USERCOLOR_NON_MELEE,      USERCOLOR_MONEY_SPLIT,     USERCOLOR_LOOT,           USERCOLOR_OTHERS_SPELLS,
      USERCOLOR_SPELL_FAILURE,  USERCOLOR_MELEE_CRIT,      USERCOLOR_SPELL_CRIT,     USERCOLOR_NPC_RAMPAGE,
      USERCOLOR_NPC_FURRY,      USERCOLOR_NPC_ENRAGE,      CHANNEL_OTHERPETDMG,      CHANNEL_MYPETSAY,
      CHANNEL_MYMELEESPECIAL,   CHANNEL_OTHERMELEESPECIAL, CHANNEL_OTHER_MELEE_CRIT, CHANNEL_OTHER_DAMAGE_SHIELD,
  };

  // Set class color for self
  Zeal::GameStructures::GAMECHARINFO *char_info = Zeal::Game::get_char_info();
  if ((character_name == "You" || character_name == "Your") && valid_channels_you.count(channel) &&
      char_info != nullptr)
    return Zeal::Game::get_raid_class_color(char_info->Class);

  // Check Zone Entities for a match
  auto entity = ZealService::get_instance()->entity_manager->Get(character_name);
  if (entity) {
    if (entity->Type == 0 && !entity->AnonymousState) return Zeal::Game::get_raid_class_color(entity->Class);
  }

  // Check raid members for a match
  Zeal::GameStructures::RaidInfo *raid_info = Zeal::Game::RaidInfo;
  if (raid_info->is_in_raid()) {
    for (int i = 0; i < Zeal::GameStructures::RaidInfo::kRaidMaxMembers; ++i) {
      const auto &member = raid_info->MemberList[i];
      if (character_name == member.Name) return Zeal::Game::get_raid_class_color(member.ClassValue);
    }
  }

  // No match, return 0 (0x00000000)
  return 0;
}

std::string add_class_colors(std::string message, short channel) {
  auto entity_manager = ZealService::get_instance()->entity_manager.get();
  if (!entity_manager) return message;  // Abort if entity manager unavailable

  // Pattern to find STML tags or possible names
  static const std::regex tags_or_names_pattern(R"((<[^>]*>)|(\b(?:[a-zA-Z]{4,}|Your?)\b))", std::regex::icase);

  // Find matches
  auto words_begin = std::sregex_iterator(message.cbegin(), message.cend(), tags_or_names_pattern);
  auto words_end = std::sregex_iterator();

  // Return original message if no matches were found
  if (words_begin == words_end) {
    return message;
  }

  // Modified string for output
  std::string result;
  result.reserve(message.length() * 2);

  // Keep track of the last match postion
  std::string::const_iterator last_match_pos = message.cbegin();

  for (std::sregex_iterator i = words_begin; i != words_end; ++i) {
    std::smatch match = *i;

    // Append non-matched data up to the current match
    result.append(last_match_pos, match[0].first);
    last_match_pos = match[0].second;

    // If this matches a STML tag, no modifications are needed
    if (match[1].matched) {
      result.append(match.str());
    }
    // Possible name, if it matches an entiy, add color tags
    else if (match[2].matched) {
      std::string possible_name = match.str();
      std::string possible_name_lower = possible_name;
      std::transform(possible_name_lower.begin(), possible_name_lower.end(), possible_name_lower.begin(), ::tolower);
      std::string possible_name_capitalized = possible_name_lower;
      possible_name_capitalized[0] = std::toupper(possible_name_capitalized[0]);

      // Try to find class color for name
      DWORD class_color = get_class_color(possible_name_capitalized, channel);

      // Add color tags if a match was found
      if (class_color) {
        std::string replacement_name = std::format("<c \"#{:06x}\">{}</c>", class_color & 0x00ffffff, possible_name);
        result.append(replacement_name);
      } else {
        result.append(possible_name);
      }
    }
  }
  // Append remaining message
  result.append(last_match_pos, message.cend());

  return result;
}

std::string generateTimestampedString(const std::string &message, int timestamp_style) {
  time_t rawtime;
  struct tm timeinfo;
  time(&rawtime);
  localtime_s(&timeinfo, &rawtime);

  std::ostringstream oss;
  if (timestamp_style == 1) {
    oss << "[" << std::setw(2) << std::setfill('0') << ((timeinfo.tm_hour % 12 == 0) ? 12 : timeinfo.tm_hour % 12)
        << ":" << std::setw(2) << std::setfill('0') << timeinfo.tm_min << ":" << std::setw(2) << std::setfill('0')
        << timeinfo.tm_sec << " " << ((timeinfo.tm_hour >= 12) ? "PM" : "AM") << "] " << message;
  } else if (timestamp_style == 2) {
    oss << "[" << std::setw(2) << std::setfill('0') << timeinfo.tm_hour << ":" << std::setw(2) << std::setfill('0')
        << timeinfo.tm_min << "] " << message;
  } else {
    oss << "[" << std::setw(2) << std::setfill('0') << timeinfo.tm_hour << ":" << std::setw(2) << std::setfill('0')
        << timeinfo.tm_min << ":" << std::setw(2) << std::setfill('0') << timeinfo.tm_sec << "] " << message;
  }
  return oss.str();
}

// Function to replace underscores with spaces in a word
std::string replaceUnderscores(const std::smatch &match) {
  std::string word = match[1].str();                 // Get the word part
  std::replace(word.begin(), word.end(), '_', ' ');  // Replace underscores with spaces
  return word + match[2].str();                      // Append the three digits
}

UINT32 __fastcall GetRGBAFromIndex(int t, int u, USHORT index) {
  auto zeal = ZealService::get_instance();
  Chat *c = zeal->chat_hook.get();
  if (!c->get_color_callback) return zeal->hooks->hook_map["GetRGBAFromIndex"]->original(GetRGBAFromIndex)(t, u, index);

  switch (index) {
    case 4:  // Update the blue color in chat, track, etc.
    case 0x10:
      if (c->UseBlueCon.get()) {
        return c->get_color_callback(14);
      }
      break;
    case CHANNEL_MYPETDMG:
      return c->get_color_callback(19);
    case CHANNEL_OTHERPETDMG:
      return c->get_color_callback(20);
    case CHANNEL_MYPETSAY:
      return c->get_color_callback(21);
    case CHANNEL_OTHERPETSAY:
      return c->get_color_callback(22);
    case CHANNEL_MYMELEESPECIAL:
      return c->get_color_callback(23);
    case CHANNEL_OTHERMELEESPECIAL:
      return c->get_color_callback(24);
    case CHANNEL_MYSTATS:
      return 0xffffffff;  // Just hard-code to white.
    case CHANNEL_ITEMSPEECH:
      index = USERCOLOR_SPELLS;  // Just hard-code to spells.
      break;
    case CHANNEL_OTHER_MELEE_CRIT:
      return c->get_color_callback(25);
    case CHANNEL_OTHER_DAMAGE_SHIELD:
      return c->get_color_callback(26);
    case CHANNEL_ZEAL_SPAM:
      return c->get_color_callback(27);
    case CHANNEL_BANDOLIER:
      index = 0;  // The same color bandolier messages always had (print_chat default).
      break;
    case CHANNEL_BANDOLIER_FAILURE:
      index = USERCOLOR_SPELL_FAILURE;  // Failed swaps stand out in red inside the Bandolier window.
      break;
    default:
      break;
  }
  return zeal->hooks->hook_map["GetRGBAFromIndex"]->original(GetRGBAFromIndex)(t, u, index);
}

void Chat::handle_print_chat(const char *data, int color_index) {
  for (const auto &callback : print_chat_callbacks) callback(data, color_index);
}

// Note that the client PrintChat does modify the data parameter (percent converts) so it is not
// a const char* parameter, but we are adding internal buffer copies in this calls so that this
// wrapper effectively treats it like it is and makes print_chat safer to use in general.
static void __fastcall PrintChat(int t, int unused, char *data, short color_index, bool add_log) {
  if (!data || strlen(data) == 0)  // Skip phantom prints like the client does.
    return;

  // Also suppress local raid chat echoes that do not pass through MsgNewText.
  // Incoming ZT: raid payloads are dispatched only from the raw packet hook.
  if (color_index == USERCOLOR_RAID_SAY && Zeal::ChatProtocol::is_reserved_display(data)) {
    const auto* tags = ZealService::get_instance()->nameplate.get();
    if (tags && tags->setting_tag_suppress.get()) return;
  }

  ZealService::get_instance()->chat_hook->handle_print_chat(data, color_index);

  const auto &abbreviated_chat = ZealService::get_instance()->chat_hook->UseAbbreviatedChat;

  std::string abbreviated_buffer = (abbreviated_chat.get() > 0) ? abbreviateChat(data) : "";
  const char *chat_buffer = (abbreviated_chat.get() > 0) ? abbreviated_buffer.c_str() : data;
  const char *log_buffer = (abbreviated_chat.get() == 2) ? abbreviated_buffer.c_str() : data;

  // Perform extra copies to protect unwary callers against the potential buffer size growth.
  char buffer[2048];  // Client maximum buffer size for print chat calls.
  const auto &timestamp_style = ZealService::get_instance()->chat_hook->TimeStampsStyle;
  bool log_is_different = timestamp_style.get() || (chat_buffer != log_buffer);
  if (timestamp_style.get()) {
    std::string timestamp_buffer = generateTimestampedString(chat_buffer, timestamp_style.get());
    strncpy_s(buffer, timestamp_buffer.c_str(), sizeof(buffer));
  } else {
    strncpy_s(buffer, chat_buffer, sizeof(buffer));
  }

  if (std::strlen(chat_buffer) > 0)
    ZealService::get_instance()->hooks->hook_map["PrintChat"]->original(PrintChat)(t, unused, buffer, color_index,
                                                                                   add_log && !log_is_different);

  if (add_log && log_is_different && std::strlen(log_buffer) > 0 && *Zeal::Game::is_logging_enabled) {
    strncpy_s(buffer, log_buffer, sizeof(buffer));
    Zeal::Game::GameInternal::DoPercentConvert(t, unused, buffer, 0);
    Zeal::Game::log(buffer);
  }
}

char *__fastcall StripName(int t, int unused, char *data) {
  if (ZealService::get_instance()->hooks && ZealService::get_instance()->hooks->hook_map.count("StripName")) {
    if (ZealService::get_instance()->chat_hook->UseUniqueNames.get())
      return data;
    else
      return ZealService::get_instance()->hooks->hook_map["StripName"]->original(StripName)(t, unused, data);
  }
  return data;
}

void __fastcall RezConfirmationDialogActivate(int t, int u, int unknown1, int unknown2, const char *message) {
  if (message) Zeal::Game::print_chat(message);
  return ZealService::get_instance()->hooks->hook_map["RezConfirmationDialogActivate"]->original(
      RezConfirmationDialogActivate)(t, u, unknown1, unknown2, message);
}

enum class caret_dir : int { none, left, right };

enum class game_modifier_keys : int { none = 0, shift = 1, ctrl = 2, alt = 4 };

void move_caret(Zeal::GameUI::EditWnd *active_edit, caret_dir dir) {
  static caret_dir highlight_direction = dir;
  int move_index = 0;
  DWORD *caret = &active_edit->Caret_End;

  if (Zeal::Game::KeyMods->Shift && active_edit->Caret_End == active_edit->Caret_Start)
    highlight_direction = dir;
  else if (!Zeal::Game::KeyMods->Shift)
    highlight_direction = caret_dir::none;

  if (dir == caret_dir::left) {
    caret = &active_edit->Caret_Start;
    if (highlight_direction == caret_dir::right && Zeal::Game::KeyMods->Shift) caret = &active_edit->Caret_End;

    move_index = *caret - 1;
    if (move_index < 0) move_index = 0;
  } else {
    caret = &active_edit->Caret_End;
    if (highlight_direction == caret_dir::left && Zeal::Game::KeyMods->Shift) caret = &active_edit->Caret_Start;
    move_index = *caret + 1;
    if (move_index > active_edit->GetInputLength()) move_index = active_edit->GetInputLength();
  }

  for (DWORD i = 0; i < active_edit->item_link_count; i++) {
    if ((dir == caret_dir::left && active_edit->LinkEndIndex[i] - 1 == move_index) ||
        (dir == caret_dir::right && active_edit->LinkStartIndex[i] + 1 == move_index)) {
      move_index = (dir == caret_dir::left) ? active_edit->LinkStartIndex[i] : active_edit->LinkEndIndex[i];
      break;
    }
  }

  if (dir == caret_dir::left) {
    *caret = move_index;
    if (!Zeal::Game::KeyMods->Shift) active_edit->Caret_End = move_index;
  } else {
    *caret = move_index;
    if (!Zeal::Game::KeyMods->Shift) active_edit->Caret_Start = move_index;
  }
}

static std::string get_tab_completion_target(const std::string &text, const std::string &prefix_with_space) {
  // Only process if the correct prefix and some characters after the prefix's trailing space.
  int length = prefix_with_space.length();
  if (text.starts_with(prefix_with_space) && text.length() > length) {
    // Valid tab completion target fragment if no second space.
    if (text.find(' ', length) == std::string::npos) return text.substr(length);  // Return just the target phrase.
  }
  return std::string();
}

// Search the client's tell list, which is a most recent first sorted list of other players that
// have sent tells to the client.
static std::vector<std::string> get_tell_list_matches(const std::string &start_of_name) {
  std::vector<std::string> result;
  const int tell_list_size = 31;  // Stores most recent 31 tell names.
  const char(*tell_list)[64] = reinterpret_cast<const char(*)[64]>(0x007CE45C);
  for (int i = 0; i < tell_list_size; ++i) {
    if (tell_list[i][0] == 0)  // Rest of list is empty.
      break;
    if (start_of_name.empty() || _strnicmp(tell_list[i], start_of_name.c_str(), start_of_name.length()) == 0)
      result.push_back(tell_list[i]);
  }
  return result;
}

// Search the client's raid list for matches.
static std::vector<std::string> get_raid_list_matches(const std::string &start_of_name) {
  std::vector<std::string> result;
  const Zeal::GameStructures::RaidInfo *raid_info = Zeal::Game::RaidInfo;
  if (!raid_info->is_in_raid()) return result;

  const int kRaidMaxMembers = Zeal::GameStructures::RaidInfo::kRaidMaxMembers;
  for (int i = 0; i < kRaidMaxMembers; ++i) {
    const auto &member = raid_info->MemberList[i];
    if (_strnicmp(member.Name, start_of_name.c_str(), start_of_name.length()) == 0) result.push_back(member.Name);
  }
  return result;
}

// Assembles a list of all tell list, raid, and local zone name matches
static std::vector<std::string> get_all_matches(const std::string &start_of_name) {
  auto matches = get_tell_list_matches(start_of_name);
  auto raid_matches = get_raid_list_matches(start_of_name);
  for (const auto &name : raid_matches)
    if (std::find(matches.begin(), matches.end(), name) == matches.end()) matches.push_back(name);

  auto entity_manager = ZealService::get_instance()->entity_manager.get();  // Short-term ptr.
  if (entity_manager) {
    auto ent_matches = entity_manager->GetPlayerPartialMatches(start_of_name);
    for (const auto &name : ent_matches)
      if (std::find(matches.begin(), matches.end(), name) == matches.end()) matches.push_back(name);
  }
  if (Zeal::Game::get_self()) std::erase(matches, std::string(Zeal::Game::get_self()->Name));
  return matches;
}

// Enhance the /tell tab completion to include the raid and zone player list and also enable
// it for /t and /consent.
static bool handle_tell_tab_completion(Zeal::GameUI::EditWnd *active_edit, int modifier,
                                       std::vector<std::string> &matches) {
  // First check if there is an in-progress /command match list.
  if (!matches.empty() && matches.front().starts_with("/")) return false;  // Not targets, so bail out.

  // First check if the start of the text is one that supports tab completion.
  // We cycle through this even if we already have matches just to re-use code.
  std::vector<const char *> prefix_list = {"/tell", "/t", "/consent"};
  std::string text = std::string(active_edit->InputText);
  for (const char *prefix : prefix_list) {
    std::string prefix_with_space = std::string(prefix) + " ";
    if (text != prefix && !text.starts_with(prefix_with_space)) continue;  // Not a valid tab-triggered command.

    if (matches.empty()) {
      auto target = get_tab_completion_target(text, prefix_with_space);
      if (!target.empty()) {
        matches = get_all_matches(target);
        if (matches.size() > 1) {
          Zeal::Game::print_chat("Possible matches:");
          for (const auto &match : matches) Zeal::Game::print_chat("  %s", match.c_str());
        } else if (matches.empty())
          Zeal::Game::print_chat("No matching targets found for %s", target.c_str());
      }

      // Add the tell list to the back.
      if (matches.empty())
        matches = get_tell_list_matches("");
      else {
        std::vector tell_list = get_tell_list_matches("");
        for (const auto &name : tell_list)
          if (std::find(matches.begin(), matches.end(), name) == matches.end())
            matches.push_back(name);  // Add only new names.
      }

      if (matches.size() > 1 && target == matches.front())
        std::rotate(matches.begin(), matches.begin() + 1, matches.end());
    } else if (matches.size() > 1) {
      if (modifier == 0)  // Shift not down, cycle forwards
        std::rotate(matches.begin(), matches.begin() + 1, matches.end());
      else
        std::rotate(matches.rbegin(), matches.rbegin() + 1, matches.rend());
    }
    if (matches.empty())
      Zeal::Game::print_chat("Tab cycle list empty");
    else  // Update the text with the first match in the list.
    {
      const char *end_space = strcmp(prefix, "/consent") ? " " : "";
      std::string updated_text = prefix_with_space + matches.front() + end_space;
      active_edit->InputText.Set(updated_text);
      active_edit->Caret_End = active_edit->GetInputLength();
      active_edit->Caret_Start = active_edit->Caret_End;
    }
    return true;  // Break and ignore further processing of the tab key.
  }
  return false;
}

// Utility method for finding the common prefix for command tab completion.
static std::string find_common_prefix(const std::vector<std::string> &strings) {
  if (strings.empty()) return "";

  std::string prefix = strings[0];
  for (size_t i = 1; i < strings.size(); ++i) {
    while (!strings[i].starts_with(prefix)) {
      prefix = prefix.substr(0, prefix.size() - 1);
      if (prefix.empty()) return "";
    }
  }
  return prefix;
}

// Tab command completion works more like bash shell completion.
static bool handle_command_tab_completion(Zeal::GameUI::EditWnd *active_edit, int modifier,
                                          std::vector<std::string> &matches) {
  std::string text = std::string(active_edit->InputText);
  if (text.size() < 2 || text[0] != '/' || (std::find(text.begin(), text.end(), ' ') != text.end())) return false;

  std::string prefix;
  if (matches.empty()) {
    matches = Zeal::Game::get_command_matches(text);
    const auto &command_map = ZealService::get_instance()->commands_hook->CommandFunctions;
    for (const auto &entry : command_map) {
      if (entry.first.starts_with(text) && std::find(matches.begin(), matches.end(), entry.first) == matches.end())
        matches.push_back(entry.first);
      const auto &aliases = entry.second.aliases;
      for (const auto &alias : aliases)
        if (alias.starts_with(text) && std::find(matches.begin(), matches.end(), alias) == matches.end())
          matches.push_back(alias);
    }
    if (matches.size() > 1) {
      Zeal::Game::print_chat("Possible matches:");
      for (const auto &match : matches) Zeal::Game::print_chat("  %s", match.c_str());
      prefix = find_common_prefix(matches);
    }
  } else if (matches.size() > 1 && text == matches.front()) {
    if (modifier == 0)  // Shift not down, cycle forwards
      std::rotate(matches.begin(), matches.begin() + 1, matches.end());
    else
      std::rotate(matches.rbegin(), matches.rbegin() + 1, matches.rend());
  }

  if (matches.empty())
    Zeal::Game::print_chat("No matches");
  else  // Update the text with the first match in the list.
  {
    std::string updated_text = prefix.empty() ? matches.front() : prefix;
    active_edit->InputText.Set(updated_text);
    active_edit->Caret_End = active_edit->GetInputLength();
    active_edit->Caret_Start = active_edit->Caret_End;
  }
  return !matches.empty();
}

// Handles tab completion logic for tell targets and commands.
static bool check_for_tab_completion(Zeal::GameUI::EditWnd *active_edit, UINT32 key, int modifier, char keydown) {
  static std::vector<std::string> matches;  // Cache state for cycling through the list.

  bool not_a_tab_down = (key != 0xf || !keydown || (modifier != 0 && modifier != 1));
  if (not_a_tab_down || !active_edit->InputText.Data || active_edit->item_link_count ||
      active_edit->InputText.Data->Length < 2) {
    // Clear the cache if keydown is not a shift key (DIK_LSHIFT or DIK_RSHIFT).
    if (keydown && (key != 0x2a && key != 0x36))
      matches.clear();  // Flush the cached list (if any) for any other keydown press.
    return false;
  }

  if (handle_tell_tab_completion(active_edit, modifier, matches)) return true;

  if (handle_command_tab_completion(active_edit, modifier, matches)) return true;

  matches.clear();
  return false;
}

bool Chat::handle_key_press(int key, bool down, int modifier) {
  if (key_press_callback) return key_press_callback(key, down, modifier);
  return false;
}

int __fastcall EditWndHandleKey(Zeal::GameUI::EditWnd *active_edit, int u, UINT32 key, int modifier, char keydown) {
  if (!ZealService::get_instance()->chat_hook->UseZealInput.get())
    return ZealService::get_instance()->hooks->hook_map["EditWndHandleKey"]->original(EditWndHandleKey)(
        active_edit, u, key, modifier, keydown);
  // Zeal::Game::print_chat("EditWnd: 0x%x key: %x modifier: %i state: %i", active_edit, key, modifier, keydown);
  if (ZealService::get_instance()->chat_hook->handle_key_press(key, keydown, modifier)) return 0;
  if (check_for_tab_completion(active_edit, key, modifier, keydown)) {
    return 0;
  }
  // you can use a bitwise & operator on the modifier with game_modifier_keys to check key states
  if (keydown) {
    if (!active_edit->InputText.Data) active_edit->InputText.Assure(32, 0);

    static caret_dir last_highlight_dir = caret_dir::none;

    switch (key) {
      case 0x1:  // escape
      {
        Zeal::Game::get_wnd_manager()->Focused = active_edit->ParentWnd;
        return 0;
      }
      case 0xC7:  // home
      {
        active_edit->Caret_Start = 0;
        if (!Zeal::Game::KeyMods->Shift) active_edit->Caret_End = 0;
        last_highlight_dir = caret_dir::left;
        return 0;
      }
      case 0xCF:  // end
      {
        active_edit->Caret_End = active_edit->GetInputLength();
        if (!Zeal::Game::KeyMods->Shift) active_edit->Caret_Start = active_edit->Caret_End;
        last_highlight_dir = caret_dir::right;
        return 0;
      }
      case 0xCB:  // left arrow
        move_caret(active_edit, caret_dir::left);
        return 0;
      case 0xCD:  // right arrow
        move_caret(active_edit, caret_dir::right);
        return 0;
    }

    if (!Zeal::Game::KeyMods->Shift) last_highlight_dir = caret_dir::none;

    if (Zeal::Game::KeyMods->Ctrl) {
      switch (key) {
        case 0xCB:  // left arrow
        {
          move_caret(active_edit, caret_dir::left);
          return 0;
        }
        case 0xCD:  // right arrow
        {
          move_caret(active_edit, caret_dir::right);
          return 0;
        }
        case 0x2F:  // v (paste)//025595 Doljonijiarnimorinar
        {
          std::string temp_text = StripSpecialCharacters(ReadFromClipboard());
          int links_in_paste = std::count(temp_text.begin(), temp_text.end(), '');
          if (links_in_paste > 0) links_in_paste /= 2;

          if (active_edit->item_link_count + links_in_paste < 10) {
            active_edit->InputText.Assure(temp_text.length() + active_edit->InputText.Data->Length + 1, 0);
            active_edit->ReplaceSelection(temp_text.c_str(), false);
          } else {
            Zeal::Game::print_chat_wnd(Zeal::Game::Windows->ChatManager->GetActiveChatWindow(), 0,
                                       "<c \"#FF0000\">Too many item links to paste</c>");
          }
          return 0;
        }
        case 0x1E:  // a (select all)
        {
          active_edit->Caret_Start = 0;
          active_edit->Caret_End = active_edit->GetInputLength();
          return 0;
        }
        case 0x2D:  // x (cut)
        case 0x2E:  // c (copy)
        {
          if (active_edit->Caret_End - active_edit->Caret_Start > 0) {
            int len_highlighted = active_edit->Caret_End - active_edit->Caret_Start;
            int highlighted_link_count = 0;
            int links_prior = 0;
            for (DWORD i = 0; i < active_edit->item_link_count; i++) {
              if (active_edit->LinkStartIndex[i] < active_edit->Caret_Start) links_prior++;
              if (active_edit->LinkEndIndex[i] <= active_edit->Caret_End &&
                  active_edit->LinkStartIndex[i] >= active_edit->Caret_Start)
                highlighted_link_count++;
            }

            int new_caret_start = active_edit->Caret_Start + (links_prior * 9);
            int new_caret_end = active_edit->Caret_End + (links_prior * 9);
            std::string highlighted_text(
                active_edit->InputText.Data->Text + new_caret_start,
                active_edit->InputText.Data->Text + new_caret_end + (highlighted_link_count * 9));
            SetClipboardText(highlighted_text);
          }
          if (key == 0x2D) active_edit->ReplaceSelection("", false);
          return 0;
        }
      }
    }
  }
  return ZealService::get_instance()->hooks->hook_map["EditWndHandleKey"]->original(EditWndHandleKey)(
      active_edit, u, key, modifier, keydown);
}

void __fastcall DoPercentConvert(int *t, int u, char *data, int u2) {
  if (!data || !ZealService::get_instance()) return;  // Early exit if data is null or ZealService instance is invalid

  std::string str_data = data;

  // Check if there's a '%' character; if not, exit early
  if (str_data.find('%') == std::string::npos) {
    return;
  }

  if (Zeal::Game::is_in_game()) {
    try {
      auto chat_hook = ZealService::get_instance()->chat_hook.get();  // Temporary raw pointer.
      if (chat_hook) {
        chat_hook->DoPercentReplacements(str_data);
        size_t new_len = str_data.length();
        std::memcpy(data, str_data.c_str(), new_len);
        data[new_len] = '\0';  // Ensure null-termination
      }
    } catch (const std::exception &e) {
      Zeal::Game::print_chat(USERCOLOR_SHOUT, "Error in DoPercentConvert: %s", e.what());
      return;
    }
  }

  // Call original function using the stored hook
  auto hook = ZealService::get_instance()->hooks->hook_map.find("DoPercentConvert");
  if (hook != ZealService::get_instance()->hooks->hook_map.end())
    hook->second->original(DoPercentConvert)(t, u, data, u2);
}

void Chat::DoPercentReplacements(std::string &str_data) {
  for (auto &fn : percent_replacements) fn(str_data);
}

// Returns a player name if the tell message matches the AutoInvitePassword
std::string GetAutoRaidInviteName(const std::string &data) {
  // Regex string that will match normal or abbreviated chat
  std::string autoInviteMatch_string =
      std::format(R"((?:\[.*\] ?)*(?:(\w+) tells you, '{0}'|\[Fr\] \[(\w+)\]: {0}))", autoInvitePassword);
  std::regex autoInviteMatch_pattern(autoInviteMatch_string);
  std::smatch match;

  if (std::regex_match(data, match, autoInviteMatch_pattern)) {
    if (match[1].matched)
      // Return name for normal formatted messages
      return match[1].str();
    else if (match[2].matched)
      // Return name for abbreviated chat messages
      return match[2].str();
  }

  // Always return a blank name if none was found
  return "";
}

// ASCII case-insensitive char compare
static bool iequals_char(unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); }

// ASCII case-insensitive ends_with for string_view
static bool iends_with(std::string_view text, std::string_view suffix) {
  if (suffix.size() > text.size()) {
    return false;
  }

  auto start = text.end() - static_cast<std::ptrdiff_t>(suffix.size());
  return std::equal(start, text.end(), suffix.begin(), suffix.end(),
                    [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); });
}

// Returns a player name if the tell matches the expected /tc format.
std::string GetConsentMeTellName(const std::string &data) {
  static constexpr std::string_view consent_ending_regular = " tells you, 'Consent me'";
  static constexpr std::string_view consent_ending_abbreviated = "]: Consent me";

  char name_prefix = '\0';
  std::size_t consent_ending_len = 0;

  if (iends_with(data, consent_ending_regular)) {
    name_prefix = ' ';
    consent_ending_len = consent_ending_regular.size();
  } else if (iends_with(data, consent_ending_abbreviated)) {
    name_prefix = '[';
    consent_ending_len = consent_ending_abbreviated.size();
  } else {
    return "";
  }

  // Strip the matched suffix, but preserve original case in the extracted name.
  std::string_view truncated(data.data(), data.size() - consent_ending_len);

  // Extract the name. Normally it is the first word but we go backwards just in case.
  std::size_t name_prefix_pos = truncated.find_last_of(name_prefix);
  std::string_view name =
      (name_prefix_pos == std::string_view::npos) ? truncated : truncated.substr(name_prefix_pos + 1);

  // Optional: reject empty names
  if (name.empty()) {
    return "";
  }

  return std::string(name);
}

// Checks if the character name is eligible to grant immediate consent permission.
static bool CheckForImmediateConsentPermission(const std::string &name) {
  // Most likely a raid so scan that first for a name match.
  Zeal::GameStructures::RaidInfo *raid_info = Zeal::Game::RaidInfo;
  if (raid_info->is_in_raid()) {
    for (int i = 0; i < Zeal::GameStructures::RaidInfo::kRaidMaxMembers; ++i) {
      const auto &member = raid_info->MemberList[i];
      if (member.Name == name) return true;
    }
  }

  // Next might be a group member.
  const auto *group_info = Zeal::Game::GroupInfo;
  for (int i = 0; i < GAME_NUM_GROUP_MEMBERS; ++i) {
    if (group_info->IsValidList[i] && group_info->Names[i] == name) return true;
  }

  // Check if players is in a guild to see if that is a possible permissions match.
  const auto self = Zeal::Game::get_self();
  if (!self || self->GuildId == -1) return false;  // Not in a guild so done.

  // Do the quick local zone guild member check here in this immediate call.
  if (ZealService::get_instance()->entity_manager) {
    const auto entity = ZealService::get_instance()->entity_manager->Get(std::string(name));
    if (self && entity) return (entity->GuildId && entity->GuildId == self->GuildId);
  }

  return false;
}

// Send a who all query to check if the consent target is in the same guild.
bool Chat::SendWhoQueryForConsentCheck(const std::string &name) {
  // First confirm in a guild so worth performing the query.
  const auto self = Zeal::Game::get_self();
  if (!self || self->GuildId == -1) return false;  // Not in a guild so done.

  if (ZealService::get_instance()->entity_manager) {
    const auto entity = ZealService::get_instance()->entity_manager->Get(std::string(name));
    if (entity) return false;  // The player is in zone and already failed, skip check.
  }

  pending_consent_name = "";
  pending_consent_timeout_ms = 0;

  auto display = Zeal::Game::get_display();
  if (display) {
    pending_consent_timeout_ms = display->GameTimeMs + 1000;  // Allow up to a 1 sec response.
    pending_consent_name = name;

    std::string query = std::string("all ") + name;
    Zeal::Game::do_who(query.c_str());
  }
  return true;
}

// Returns true if there is an active pending who check request.
bool Chat::IsConsentWhoPending() {
  if (pending_consent_name.empty() || pending_consent_timeout_ms == 0) return false;

  auto display = Zeal::Game::get_display();
  if (display && display->GameTimeMs < pending_consent_timeout_ms) return true;

  pending_consent_name = "";  // Timer expired so reset the pending status.
  pending_consent_timeout_ms = 0;
  return false;
}

// Scans who response (line by line) looking for a match of name and guild. If
// requestor is not in the guild the request will just time out and not grant.
static bool CheckForConsentWhoMatch(const std::string name, std::string &who, short &channel) {
  // Check for unexpected errors / missing information and bail out if so.
  auto self = Zeal::Game::get_self();
  if (!self || self->GuildId == -1 || who.empty() || name.empty()) return false;
  const std::string self_guild = Zeal::Game::get_player_guild_name(self->GuildId);
  if (self_guild.empty()) return false;  // Need a self guild name to compare against.

  // [60 Bard] Sherra (Wood Elf) <A Guild> ZONE: crushbone
  // Regex matches [level_class] name (race) <guild> for name and guild.
  static const std::regex pattern(R"(\[.*?\]\s+(.*?)\s+\(.*?\)\s+(?:<|&LT;)(.*?)(?:>|&GT;))");
  std::smatch matches;
  if (!std::regex_search(who, matches, pattern) || matches[1] != name) {
    who = "";  // Snuff the message.
    return false;
  }

  // It's a name match so return success if in the same guild and snuff the message or
  // modify the output text to inform them it failed.
  bool guild_match = (matches[2] == self_guild);
  channel = CHATCOLOR_DEFAULT;
  who = guild_match ? "" : "Guild permissions check failed. Use manual /rc if desired.";
  return guild_match;
}

void Chat::AddOutputText(Zeal::GameUI::ChatWnd *wnd, std::string &msg, short &channel) {

  // Add an auto-handler to fix when the /tellconsent toggles consent off instead of on.
  if (channel == CHATCOLOR_WHITE && EnableAutoConsent.get() && !consented_name.empty()) {
    if (msg.starts_with("You have given ") && msg.ends_with( consented_name + " permission to drag your corpse.") ) {
      consented_name = ""; // Granted, clear so doesn't toggle off.
    } else if (msg.starts_with("You have denied ") && msg.ends_with( consented_name + " permission to drag your corpse.") ) {
      Zeal::Game::do_consent(consented_name.c_str());  // Retry to attempt to toggle back on.
      consented_name = "";
    }
  }

  if (channel == USERCOLOR_TELL && EnableAutoConsent.get()) {
    std::string name = GetConsentMeTellName(msg);
    if (!name.empty()) {
      if (CheckForImmediateConsentPermission(name)) {
        consented_name = name;
        Zeal::Game::do_consent(name.c_str());
        channel = CHATCOLOR_DEFAULT;
        msg = name + " sent a tell that triggered Zeal auto-consent.";
      } else if (SendWhoQueryForConsentCheck(name)) {
        channel = CHATCOLOR_DEFAULT;
        msg = name + " sent a tell that triggered an out of zone Zeal auto-consent permissions check.";
      }
    }
  }

  if (channel == USERCOLOR_WHO && EnableAutoConsent.get() && IsConsentWhoPending()) {
    // Note: The call will modify the msg (suppress or update) and channel based on matching.
    if (CheckForConsentWhoMatch(pending_consent_name, msg, channel)) {
      consented_name = pending_consent_name;
      Zeal::Game::do_consent(pending_consent_name.c_str());
    }
  }

  if (channel == USERCOLOR_TELL && !autoInvitePassword.empty()) {
    std::string name = GetAutoRaidInviteName(msg);
    if (!name.empty()) {
      const bool bEnableRaidLeaderCheck = false;  // Maybe make this an option someday if someone cares.
      const Zeal::GameStructures::RaidInfo *raid_info = Zeal::Game::RaidInfo;
      if (!bEnableRaidLeaderCheck || (raid_info->is_in_raid() && raid_info->IsLeader)) {
        Zeal::Game::do_say(true, "#raidinvite %s", name.c_str());
        channel = CHATCOLOR_DEFAULT;  // Keep the invites from cluttering tell windows.
        msg = name + " sent a tell that triggered a #raidinvite.";
      } else {
        channel = CHATCOLOR_YELLOW;  // Make the message more prominent but still not tell window clutter.
        msg = name + " sent a tell with the raid invite password (but you aren't the leader).";
      }
    }
  }

  if (UseClassChatColors.get() && !msg.empty()) {
    msg = add_class_colors(msg, channel);
  }
}

void Chat::InitPercentReplacements() {
  percent_replacements.push_back([](std::string &str_data) {
    std::string mana;
    ZealService::get_instance()->labels_hook->GetLabel(20, mana);
    Zeal::String::replace(str_data, "%mana", mana + "%");
    Zeal::String::replace(str_data, "%n", mana + "%");
  });
  percent_replacements.push_back([](std::string &str_data) {
    std::string hp;
    ZealService::get_instance()->labels_hook->GetLabel(19, hp);
    Zeal::String::replace(str_data, "%hp", hp + "%");
    Zeal::String::replace(str_data, "%h", hp + "%");
  });
  percent_replacements.push_back([](std::string &str_data) {
    std::stringstream ss;
    ss << std::fixed << std::setprecision(2) << std::ceil(Zeal::Game::get_self()->Position.x * 100) / 100 << ", "
       << std::ceil(Zeal::Game::get_self()->Position.y * 100) / 100 << ", "
       << std::ceil(Zeal::Game::get_self()->Position.z * 100) / 100;
    Zeal::String::replace(str_data, "%loc", ss.str());
  });
  percent_replacements.push_back([](std::string &str_data) {
    std::string target_hp;
    ZealService::get_instance()->labels_hook->GetLabel(29, target_hp);
    Zeal::String::replace(str_data, "%targethp", target_hp + "%");
    Zeal::String::replace(str_data, "%th", target_hp + "%");
  });
}

void Chat::handle_incoming_gsay(const char *msg) {
  for (const auto &callback : gsay_callbacks) callback(msg);
}

bool Chat::handle_incoming_rsay(const char *msg, const char *sender) {
  using namespace Zeal::ChatProtocol;
  if (msg && has_prefix(msg)) {
    // ChannelMessage_Struct::sender is a fixed 64-byte server-attributed field.
    // Use raw raid data, not a display line, to dispatch exactly once.
    size_t sender_len = 0;
    if (sender)
      while (sender_len < 64 && sender[sender_len]) ++sender_len;
    const auto name = sender_len > 0 && sender_len < 64 ? std::string_view(sender, sender_len) : std::string_view{};
    const auto message = parse_raid(name, msg);
    const auto* self = Zeal::Game::get_char_info();
    const auto* raid = Zeal::Game::RaidInfo;
    if (Zeal::Game::is_in_game() && raid && raid->is_in_raid() && self &&
        dispatch_raid(message, self->Name))
      for (const auto& callback : zeal_message_callbacks) callback(message);

    // Suppress before handing the packet to the client (independent of the
    // Zeal Spam filter), but do not consume ordinary raid/nameplate messages.
    const auto* tags = ZealService::get_instance()->nameplate.get();
    return tags && tags->setting_tag_suppress.get();
  }
  for (const auto &callback : rsay_callbacks) callback(msg);
  return false;
}

bool Chat::handle_incoming_chat(const char *msg, int color_index) {
  using namespace Zeal::ChatProtocol;
  // Limit processing to numbered chat channels and exact reserved payloads,
  // so ordinary chat does not incur a channel lookup or any allocation.
  const bool numbered = (color_index >= USERCOLOR_CHAT_1 && color_index <= USERCOLOR_CHAT_10) ||
                        (color_index >= USERCOLOR_ECHO_CHAT_1 && color_index <= USERCOLOR_ECHO_CHAT_10);
  if (msg && numbered) {
    const auto message = parse(msg);
    if (message.reserved && Zeal::Game::is_in_game()) {
      const auto* tags = ZealService::get_instance()->nameplate.get();
      const auto channel = tags ? tags->setting_tag_channel.get() : std::string{};
      if (is_tag_channel(channel)) {
        // Resolve the current slot, never a cached slot that could have been
        // reassigned after leaving or joining a channel.
        const auto slot = Zeal::Game::get_channel_number(channel.c_str());
        const auto kind = channel_kind(slot, color_index, USERCOLOR_CHAT_1, USERCOLOR_ECHO_CHAT_1);
        if (kind != ChannelKind::Other) {
          if (dispatch(message, kind))
            for (const auto& callback : zeal_message_callbacks) callback(message);
          // Reserved traffic is owned by this layer, not a legacy tag handler.
          return suppress(message, kind, tags->setting_tag_suppress.get());
        }
      }
    }
  }

  for (const auto &callback : chat_callbacks) {
    if (callback(msg, color_index)) return true;
  }
  return false;
}

// Intercepts incoming chat channel messages from the server (replaces a specific print chat call).
static void __fastcall chatPrintChat(int t, int unused, const char *data, short color_index, bool u) {
  // Allow the handler to suppress the chat from printing if it returns a true.
  ZealService *zeal = ZealService::get_instance();
  if (data && zeal->chat_hook && zeal->chat_hook->handle_incoming_chat(data, color_index)) return;

  ZealService::get_instance()->hooks->hook_map["chatPrintChat"]->original(chatPrintChat)(t, unused, data, color_index,
                                                                                         u);
}

// Intercepts incoming channel messages from the server.
static void msg_new_text(char *msg_data) {
  if (!Zeal::Game::get_self()) return;  // Self is null, drop text to avoid potential crashes.

  static constexpr int kGroupTextChannel = 2;  // For chan_num in ChannelMessage_Struct.
  static constexpr int kRaidTextChannel = 15;  // For chan_num in ChannelMessage_Struct.

  ZealService *zeal = ZealService::get_instance();
  auto msg = reinterpret_cast<Zeal::Packets::ChannelMessage_Struct *>(msg_data);
  if (msg && msg->chan_num == kGroupTextChannel) zeal->chat_hook->handle_incoming_gsay(msg->message);
  if (msg && msg->chan_num == kRaidTextChannel &&
      zeal->chat_hook->handle_incoming_rsay(msg->message, msg->sender)) return;

  zeal->hooks->hook_map["MsgNewText"]->original(msg_new_text)(msg_data);
}

Chat::Chat(ZealService *zeal) {
  // zeal->callbacks->add_packet([this](UINT opcode, char* buffer, UINT size) {

  //
  //    if (opcode == 0x4058 || opcode == 0x404A)
  //    {
  //        Zeal::Game::print_chat("Opcode: 0x%x Size: %i Buffer: %s", opcode, size,
  //        Zeal::String::bytes_to_hex(buffer, size).c_str());
  //    }
  // if (opcode == 0x4236)
  //{
  //    Zeal::Game::print_chat("Opcode: 0x%x Size: %i Buffer: %s", opcode, size, Zeal::String::bytes_to_hex(buffer,
  //    size).c_str());
  //}
  //
  // return false;
  //}, callback_type::WorldMessage);
  zeal->commands_hook->Add(
      "/abbreviatedchat", {"/abc"}, "Abbreviates chat messages.", [this](std::vector<std::string> &args) {
        // 0 = Off
        // 1 = Chat Only
        // 2 = Chat and Log
        if (args.size() > 1) {
          int abbreviated_option;
          if (Zeal::String::tryParse(args[1], &abbreviated_option)) {
            abbreviated_option = std::clamp(abbreviated_option, 0, 2);
            UseAbbreviatedChat.set(abbreviated_option);
          }

        } else {
          UseAbbreviatedChat.set(UseAbbreviatedChat.get() > 0 ? 0 : 1);
        }
        Zeal::Game::print_chat(
            "Abbreviated chat set to %d (%s)", UseAbbreviatedChat.get(),
            UseAbbreviatedChat.get() == 0 ? "Off" : (UseAbbreviatedChat.get() == 1 ? "Chat only" : "Chat and Log"));
        return true;  // return true to stop the game from processing any further on this command,
                      // false if you want to just add features to an existing cmd
      });
  zeal->commands_hook->Add(
      "/autoraidinvite", {"/ari"}, "Will raid-invite anyone who sends you a tell with a matching password.",
      [this](std::vector<std::string> &args) {
        if (args.size() == 2) {
          if (args[1] == "off")
            autoInvitePassword.clear();
          else
            autoInvitePassword = args[1];
          Zeal::Game::print_chat("Auto-Raid invite %s.", autoInvitePassword.empty() ? "disabled" : "enabled");
        } else {
          Zeal::Game::print_chat("Use \"/autoraidinvite <password>\" to enable or \"/autoraidinvite off\" to disable.");
        }
        return true;
      });
  zeal->commands_hook->Add(
      "/timestamp", {"/tms"}, "Toggles/sets timestamps on chat windows: 0:Off, 1:Long, 2:Short, 3:Short+Secs.",
      [this](std::vector<std::string> &args) {
        if (args.size() == 2) {
          int style = 0;
          if (Zeal::String::tryParse(args[1], &style, true) && style >= 0 && style <= 3) {
            TimeStampsStyle.set(style);
            Zeal::Game::print_chat("Timestamps style set to: %d", TimeStampsStyle.get());
            return true;
          }
        }
        Zeal::Game::print_chat(
            "Usage: /timestamp <style> where <style> = 0 (Off), 1 (Long), 2 (Short), 3 (Short+Secs)");
        return true;  // No existing cmd.
      });
  zeal->commands_hook->Add("/zealinput", {"/zinput"}, "Toggles zeal input which gives you a more modern input feel.",
                           [this](std::vector<std::string> &args) {
                             UseZealInput.toggle();
                             return true;  // return true to stop the game from processing any further on this
                                           // command, false if you want to just add features to an existing cmd
                           });
  zeal->commands_hook->Add("/classchatcolors", {"/clc"},
                           "Toggles class-colorization of names in chat. Uses colors set in raid window options.",
                           [this](std::vector<std::string> &args) {
                             UseClassChatColors.toggle();
                             if (UseClassChatColors.get()) {
                               Zeal::Game::print_chat("Class Chat Colors enabled");
                             } else {
                               Zeal::Game::print_chat("Class Chat Colors disabled");
                             }
                             return true;  // return true to stop the game from processing any further on this
                                           // command, false if you want to just add features to an existing cmd
                           });
  zeal->commands_hook->Add("/classicclasses", {"/cc"},
                           "Toggles classic classes only (no longer showing vicar for a 50+ cleric for example).",
                           [this](std::vector<std::string> &args) {
                             UseClassicClassNames.toggle();
                             if (UseClassicClassNames.get()) {
                               Zeal::Game::print_chat("Classic Class Names enabled");
                             } else {
                               Zeal::Game::print_chat("Classic Class Names disabled");
                             }
                             return true;  // return true to stop the game from processing any further on this
                                           // command, false if you want to just add features to an existing cmd
                           });
  zeal->commands_hook->Add("/bluecon", {}, "Toggles the custom color for blue con that you can adjust in options.",
                           [this](std::vector<std::string> &args) {
                             UseBlueCon.toggle();
                             return true;  // return true to stop the game from processing any further on this
                                           // command, false if you want to just add features to an existing cmd
                           });
  zeal->commands_hook->Add("/loc", {}, "Adds noprint arguments to /loc to not log the location to your chat.",
                           [this](std::vector<std::string> &args) {
                             if (args.size() > 1 && args[1] == "noprint") {
                               std::stringstream ss;
                               ss << "Your Location is " << std::fixed << std::setprecision(2)
                                  << std::ceil(Zeal::Game::get_self()->Position.x * 100) / 100 << ", "
                                  << std::ceil(Zeal::Game::get_self()->Position.y * 100) / 100 << ", "
                                  << std::ceil(Zeal::Game::get_self()->Position.z * 100) / 100;
                               std::string result = ss.str();
                               Zeal::Game::log(result);
                               return true;
                             }
                             return false;  // return true to stop the game from processing any further on this
                                            // command, false if you want to just add features to an existing cmd
                           });
  zeal->commands_hook->Add("/log", {}, "Toggles log on/off or adds something directly to your log",
                           [this, zeal](std::vector<std::string> &args) {
                             std::string full_str;
                             if (args.size() == 2 && (Zeal::String::compare_insensitive(args[1], "on") ||
                                                      Zeal::String::compare_insensitive(args[1], "off"))) {
                               return false;
                             }
                             if (args.size() > 1) {
                               for (size_t i = 1; i < args.size(); ++i) {
                                 if (i < args.size() - 1)
                                   full_str += args[i] + " ";
                                 else
                                   full_str += args[i];
                               }
                               Zeal::Game::DoPercentConvert(full_str);
                               Zeal::Game::log(full_str);
                               return true;
                             }
                             return false;
                           });
  zeal->commands_hook->Add(
      "/autoconsent", {}, "Toggles autoconsent response on/off", [this](std::vector<std::string> &args) {
        EnableAutoConsent.toggle();
        Zeal::Game::print_chat("Auto-consent response is %s", EnableAutoConsent.get() ? "ON" : "OFF");
        return true;
      });

  zeal->commands_hook->Add("/optchat", {}, "Optionally broadcasts to raid or group if in one",
                           [this](std::vector<std::string> &args) {
                             handle_opt_chat(args);
                             return true;
                           });

  /*  zeal->commands_hook->Add("/uniquenaming", {}, "Toggles off the stripping of mob id and other identifiers from
     name of npc's (log only)", [this, ini](std::vector<std::string>& args) { uniquenames = !uniquenames;
            Zeal::Game::print_chat("Unique naming is %s", uniquenames ? "Enabled" : "Disabled");
            return true;
        });*/

  // zeal->hooks->Add("StripName", 0x529A8b, StripName, hook_type_replace_call);
  // zeal->hooks->Add("StripName1", 0x529B1D, StripName, hook_type_replace_call);
  // zeal->hooks->Add("StripName2", 0x529b6d, StripName, hook_type_replace_call);
  // zeal->hooks->Add("StripName3", 0x529b89, StripName, hook_type_replace_call);
  // zeal->hooks->Add("StripName4", 0x529A55, StripName, hook_type_replace_call);
  // zeal->hooks->Add("StripName5", 0x4EDBE5, StripName, hook_type_replace_call); //killed msg
  // zeal->hooks->Add("StripName6", 0x4EDBDA, StripName, hook_type_replace_call);//killed msg
  // zeal->hooks->Add("StripName7", 0x529371, StripName, hook_type_replace_call);//killed msg
  // zeal->hooks->Add("StripName8", 0x52933D, StripName, hook_type_replace_call);//killed msg
  // zeal->hooks->Add("StripName9", 0x5293EB, StripName, hook_type_replace_call);//killed msg
  // zeal->hooks->Add("StripName10", 0x529407, StripName, hook_type_replace_call);//killed msg
  // zeal->hooks->Add("StripName11", 0x529423, StripName, hook_type_replace_call);//killed msg
  // zeal->hooks->Add("StripName12", 0x5293CF, StripName, hook_type_replace_call);//killed msg
  // zeal->hooks->Add("StripName13", 0x5293B3, StripName, hook_type_replace_call);//killed msg
  // zeal->hooks->Add("StripName14", 0x5293A6, StripName, hook_type_replace_call);//killed msg
  zeal->hooks->Add("DoPercentConvert", 0x538110, DoPercentConvert,
                   hook_type_detour);                                    // add extra prints for new loot types
  zeal->hooks->Add("PrintChat", 0x537f99, PrintChat, hook_type_detour);  // add extra prints for new loot types
  zeal->hooks->Add("EditWndHandleKey", 0x5A3010, EditWndHandleKey,
                   hook_type_detour);  // this makes more sense than the hook I had previously
  zeal->hooks->Add("RezConfirmationDialogActivate", 0x004e206a, RezConfirmationDialogActivate,
                   hook_type_replace_call);  // add rez dialog to chat

  // My function for getting instruction length was failing on this function, couldn't be bothered to look into it too
  // deeply atm so just replaced all the calls to it
  zeal->hooks->Add("GetRGBAFromIndex", 0x406b02, GetRGBAFromIndex,
                   hook_type_replace_call);  // this is for modifying blue con color everywhere including chat
  zeal->hooks->Add("GetRGBAFromIndex1", 0x406b12, GetRGBAFromIndex, hook_type_replace_call);
  zeal->hooks->Add("GetRGBAFromIndex2", 0x406cdf, GetRGBAFromIndex, hook_type_replace_call);
  zeal->hooks->Add("GetRGBAFromIndex3", 0x407d90, GetRGBAFromIndex, hook_type_replace_call);
  zeal->hooks->Add("GetRGBAFromIndex4", 0x407da2, GetRGBAFromIndex, hook_type_replace_call);
  zeal->hooks->Add("GetRGBAFromIndex5", 0x4139eb, GetRGBAFromIndex, hook_type_replace_call);
  zeal->hooks->Add("GetRGBAFromIndex6", 0x438719, GetRGBAFromIndex, hook_type_replace_call);
  InitPercentReplacements();

  // Hook incoming text messages (raid, gsay, chat) to intercept messages.
  zeal->hooks->Add("MsgNewText", 0x004e25a1, msg_new_text, hook_type_detour);
  zeal->hooks->Add("chatPrintChat", 0x00524ca2, chatPrintChat, hook_type_replace_call);

  // Disable the cycle reply forwards and backwards if ZealInput enabled
  zeal->binds_hook->replace_cmd(
      0x3c, [this](int state) { return ZealService::get_instance()->chat_hook->UseZealInput.get(); });
  zeal->binds_hook->replace_cmd(
      0x3d, [this](int state) { return ZealService::get_instance()->chat_hook->UseZealInput.get(); });

  // Callbacks
  zeal->callbacks->AddOutputText([this](Zeal::GameUI::ChatWnd *&wnd, std::string &msg, short &channel) {
    this->AddOutputText(wnd, msg, channel);
  });
}

void Chat::set_classes() {
  if (UseClassicClassNames.get()) {
    mem::write<BYTE>(0x4bc090, 66);  // this just changes the if statement to check if the player is > 65 rather than
                                     // > 50
  } else {
    mem::write<BYTE>(0x4bc090, 51);
  }
}

Chat::~Chat() {}

void Chat::handle_opt_chat(std::vector<std::string> &args) {
  if (args.size() > 2) {
    bool rsay = (args[1] == "rs" || args[1] == "rsgs");
    bool gsay = (args[1] == "rsgs" || args[1] == "gs");
    bool do_rsay = rsay && Zeal::Game::RaidInfo->is_in_raid();
    bool do_gsay = !do_rsay && gsay && Zeal::Game::GroupInfo->is_in_group();
    if (do_rsay || do_gsay) {
      std::string message = args[2];
      for (int i = 3; i < args.size(); ++i) message += " " + args[i];
      if (do_rsay)
        Zeal::Game::send_raid_chat(message);
      else if (do_gsay)
        Zeal::Game::do_gsay(message);
    }
    if (rsay || gsay) return;
  }

  Zeal::Game::print_chat("Usage: /optchat <rs | gs | rsgs> <message>");
}
