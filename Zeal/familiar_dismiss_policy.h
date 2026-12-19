#pragma once

#include <cstdint>
#include <string_view>

namespace Zeal::FamiliarDismissPolicy {
constexpr int kFamiliarEffect = 108;
constexpr std::uint64_t kTimeoutMs = 45000;
constexpr std::uint64_t kReadyGraceMs = 1000;
constexpr std::uint64_t kReadyTimeoutMs = 10000;

inline char normalized(char c) {
  if (c >= 'A' && c <= 'Z') return static_cast<char>(c + ('a' - 'A'));
  if (c == '`') return '\'';
  if (c == '_') return ' ';
  return c;
}

// Server-generated names are <owner>`s_familiar, with the owner truncated to
// 19 characters. The spawn list may append numeric uniqueness suffixes.
inline bool is_familiar_name(std::string_view owner, std::string_view pet) {
  owner = owner.substr(0, 19);
  while (!pet.empty() && pet.back() >= '0' && pet.back() <= '9') pet.remove_suffix(1);
  constexpr std::string_view suffix = "'s familiar";
  if (owner.empty() || pet.size() != owner.size() + suffix.size()) return false;
  for (std::size_t i = 0; i < owner.size(); ++i)
    if (normalized(owner[i]) != normalized(pet[i])) return false;
  for (std::size_t i = 0; i < suffix.size(); ++i)
    if (normalized(pet[owner.size() + i]) != suffix[i]) return false;
  return true;
}

inline bool matches_pet(bool wizard, bool npc, unsigned self_id, unsigned pet_owner_id,
                        int original_buff, int current_buff, std::string_view owner, std::string_view pet) {
  return wizard && npc && self_id != 0 && self_id == pet_owner_id && original_buff > 0 &&
         original_buff == current_buff && is_familiar_name(owner, pet);
}

// One-shot window for a zone entry with a previously observed buff, or initial login.
class Window {
 public:
  void arm(std::uint64_t now, int previous_buff) {
    cancel();
    if (previous_buff > 0) {
      active_ = true;
      started_ = now;
      buff_ = previous_buff;
    }
  }
  void arm_login(std::uint64_t now) {
    cancel();
    active_ = true;
    login_ = true;
    started_ = now;
  }
  void cancel() { active_ = false; ready_ = false; login_ = false; buff_ = 0; }
  bool login() const { return active_ && login_; }
  // During initial login the only available buff is the currently loaded one.
  // A normal zone entry must still match the pre-zone buff ID.
  int expected_buff(int loaded_buff) const { return login() ? loaded_buff : buff_; }
  bool active() const { return active_; }
  int buff() const { return buff_; }

  bool step(std::uint64_t now, bool ready, bool matching_pet) {
    if (!active_) return false;
    if (now - started_ >= kTimeoutMs) { cancel(); return false; }
    if (!ready) { ready_ = false; return false; }
    if (!ready_) { ready_ = true; ready_since_ = now; return false; }
    if (now - ready_since_ >= kReadyTimeoutMs) { cancel(); return false; }
    if (now - ready_since_ < kReadyGraceMs || !matching_pet) return false;
    cancel();  // Disarm before issuing any game command.
    return true;
  }

 private:
  bool active_ = false;
  bool ready_ = false;
  bool login_ = false;
  int buff_ = 0;
  std::uint64_t started_ = 0;
  std::uint64_t ready_since_ = 0;
};
}  // namespace Zeal::FamiliarDismissPolicy
