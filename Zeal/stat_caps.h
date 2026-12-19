// Stat cap and color logic, shared by the label hook and tests.
#pragma once
#include <charconv>
#include <string_view>

namespace Zeal::StatCaps {
constexpr int kPlanarPowerMacId = 142;
constexpr int kInnateEnlightenmentMacId = 144;
constexpr int kDefaultRgb = 0x54baff;
constexpr int valid_rgb_or_default(int value) {
  return value >= 0 && value <= 0xffffff ? value : kDefaultRgb;
}
constexpr unsigned long argb(int rgb) {
  return 0xff000000UL | static_cast<unsigned long>(valid_rgb_or_default(rgb));
}

inline bool parse_channel(std::string_view text, int &channel) {
  if (text.empty()) return false;
  int value = 0;
  const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
  if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size() || value < 0 || value > 255)
    return false;
  channel = value;
  return true;
}
inline bool parse_rgb(std::string_view r, std::string_view g, std::string_view b, int &rgb) {
  int red = 0, green = 0, blue = 0;
  if (!parse_channel(r, red) || !parse_channel(g, green) || !parse_channel(b, blue)) return false;
  rgb = (red << 16) | (green << 8) | blue;
  return true;
}
inline bool parse_hex(std::string_view hex, int &rgb) {
  if (hex.starts_with("#")) hex.remove_prefix(1);
  else if (hex.starts_with("0x") || hex.starts_with("0X")) hex.remove_prefix(2);
  if (hex.size() != 6) return false;
  int value = 0;
  const auto parsed = std::from_chars(hex.data(), hex.data() + hex.size(), value, 16);
  if (parsed.ec != std::errc{} || parsed.ptr != hex.data() + hex.size() || value < 0 || value > 0xffffff)
    return false;
  rgb = value;
  return true;
}

constexpr bool is_stat_label(int type) { return type >= 5 && type <= 11; }
constexpr int capped_rank(int rank) { return rank < 0 ? 0 : (rank > 5 ? 5 : rank); }

constexpr int cap(int type, int level, int planar_power, int innate_enlightenment) {
  if (!is_stat_label(type) || level < 1 || level > 65) return 0;
  if (level <= 60) return 255;
  const int pp = capped_rank(planar_power);
  const int ie = capped_rank(innate_enlightenment);
  return 255 + (level - 60) * 5 + pp * 5 + ((type == 9 || type == 10) ? ie * 10 : 0);
}

// Native stat labels use decimal integers; fail closed for any unexpected label format.
inline bool at_cap(std::string_view label, int maximum) {
  if (maximum <= 0) return false;
  while (!label.empty() && (label.front() == ' ' || label.front() == '\t')) label.remove_prefix(1);
  while (!label.empty() && (label.back() == ' ' || label.back() == '\t')) label.remove_suffix(1);
  if (label.empty()) return false;
  int value = 0;
  const auto result = std::from_chars(label.data(), label.data() + label.size(), value);
  return result.ec == std::errc{} && result.ptr == label.data() + label.size() && value >= maximum;
}
}  // namespace Zeal::StatCaps
