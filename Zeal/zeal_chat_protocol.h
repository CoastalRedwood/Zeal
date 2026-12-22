#pragma once

#include <string_view>

namespace Zeal::ChatProtocol {

inline constexpr int kChannelCount = 10;
inline constexpr std::string_view kPrefix = "ZT:";

// ASCII case-insensitive reserved prefix; legacy "ZT |" is intentionally distinct.
constexpr bool has_prefix(std::string_view payload) {
  return payload.size() >= 3 && (payload[0] == 'Z' || payload[0] == 'z') &&
         (payload[1] == 'T' || payload[1] == 't') && payload[2] == ':';
}

constexpr bool is_tag_channel(std::string_view name) {
  return name.size() > 2 && (name[0] == 'Z' || name[0] == 'z') &&
         (name[1] == 'T' || name[1] == 't');
}

enum class ChannelKind { Other, Incoming, Echo };

constexpr ChannelKind channel_kind(int slot, int color, int incoming_base, int echo_base) {
  if (slot < 0 || slot >= kChannelCount) return ChannelKind::Other;
  if (color == incoming_base + slot) return ChannelKind::Incoming;
  if (color == echo_base + slot) return ChannelKind::Echo;
  return ChannelKind::Other;
}

struct Message {
  bool reserved = false;
  std::string_view sender;
  std::string_view payload;
};

// The raw chat hook receives e.g. "Alice tells ZtExample:1, 'ZT: FEATURE 1 ...'".
// Inspect only the beginning of the quoted message body, not the sender or
// substrings of ordinary speech. Views are valid for the duration of the hook.
constexpr Message parse(std::string_view line) {
  const auto quote = line.find('\'');
  const auto space = line.find(' ');
  if (quote == std::string_view::npos || space == std::string_view::npos ||
      space == 0 || space >= quote || quote + 1 >= line.size() || line.back() != '\'')
    return {};
  auto body = line.substr(quote + 1, line.size() - quote - 2);
  if (!has_prefix(body)) return {};
  body.remove_prefix(kPrefix.size());
  while (!body.empty() && body.front() == ' ') body.remove_prefix(1);
  return {true, line.substr(0, space), body};
}

// Only dispatch remote messages; never re-apply our own channel echoes.
constexpr bool dispatch(const Message& message, ChannelKind kind) {
  return message.reserved && !message.payload.empty() && kind == ChannelKind::Incoming;
}

constexpr bool suppress(const Message& message, ChannelKind kind, bool tag_suppress) {
  return message.reserved && kind != ChannelKind::Other && tag_suppress;
}

// The output filter receives either normal quoted chat or Zeal's abbreviated
// "[1] [Alice]: message" form, possibly preceded by a timestamp. Check the
// body boundary, not an occurrence of the prefix later in ordinary speech.
constexpr bool is_reserved_display(std::string_view line) {
  const auto abbreviated = line.find("]: ");
  const auto quote = line.find('\'');
  if (abbreviated != std::string_view::npos &&
      (quote == std::string_view::npos || abbreviated < quote))
    return has_prefix(line.substr(abbreviated + 3));
  return parse(line).reserved;
}

constexpr bool route_to_spam(bool reserved, ChannelKind kind, bool tag_filter) {
  return reserved && kind != ChannelKind::Other && tag_filter;
}

}  // namespace Zeal::ChatProtocol
