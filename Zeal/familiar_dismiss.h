#pragma once

#include <string>

#include "familiar_dismiss_policy.h"
#include "zeal_settings.h"

class FamiliarDismiss {
 public:
  explicit FamiliarDismiss(class ZealService* zeal);

 private:
  ZealSetting<bool> enabled_{false, "Zeal", "AutoDismissFamiliar", true};
  Zeal::FamiliarDismissPolicy::Window window_;
  std::string previous_character_;
  int previous_buff_ = 0;
  bool login_pending_ = true;  // Consumed on the first ready wizard frame after character select.
  std::uint64_t next_poll_ = 0;

  void reset();
  void enter_zone();
  void tick();
  void status() const;
};
