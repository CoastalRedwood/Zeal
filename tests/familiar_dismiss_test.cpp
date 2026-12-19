#include "../Zeal/familiar_dismiss_policy.h"
#include <cassert>

using namespace Zeal::FamiliarDismissPolicy;

int main() {
  assert(is_familiar_name("Anarky", "Anarky`s_familiar000"));
  assert(is_familiar_name("Anarky", "ANARKY'S FAMILIAR"));
  assert(is_familiar_name("ABCDEFGHIJKLMNOPQRSTUV", "ABCDEFGHIJKLMNOPQRS`s_familiar"));
  assert(!is_familiar_name("Anarky", "Someone`s_familiar"));
  assert(!is_familiar_name("Anarky", "Anarky`s_pet"));
  assert(!is_familiar_name("Anarky", "Anarky`s_familiar_corpse"));
  assert(!is_familiar_name("", "'s familiar"));
  assert(matches_pet(true, true, 45, 45, 2553, 2553, "Anarky", "Anarky`s_familiar001"));
  assert(!matches_pet(false, true, 45, 45, 2553, 2553, "Anarky", "Anarky`s_familiar001"));
  assert(!matches_pet(true, false, 45, 45, 2553, 2553, "Anarky", "Anarky`s_familiar001"));
  assert(!matches_pet(true, true, 45, 46, 2553, 2553, "Anarky", "Anarky`s_familiar001"));
  assert(!matches_pet(true, true, 45, 45, 2553, 2560, "Anarky", "Anarky`s_familiar001"));
  assert(!matches_pet(true, true, 45, 45, 0, 0, "Anarky", "Anarky`s_familiar001"));

  Window window;
  window.arm(0, 0);  // No active buff observed before zoning/login.
  assert(!window.active());
  window.arm_login(100);
  assert(window.active() && window.login() && window.buff() == 0);
  assert(window.expected_buff(0) == 0);
  assert(!matches_pet(true, true, 45, 45, window.expected_buff(0), 0, "Anarky", "Anarky`s_familiar001"));
  assert(window.expected_buff(2553) == 2553);
  assert(matches_pet(true, true, 45, 45, window.expected_buff(2553), 2553, "Anarky", "Anarky`s_familiar001"));
  assert(!matches_pet(true, true, 45, 46, window.expected_buff(2553), 2553, "Anarky", "Anarky`s_familiar001"));
  assert(!window.step(200, false, true)); // Not ready during login.
  assert(!window.step(1000, true, false));
  assert(!window.step(1999, true, true));
  assert(window.step(2000, true, true));
  assert(!window.active() && !window.login());
  assert(!window.step(3000, true, true));
  window.arm_login(100);
  assert(!window.step(200, true, false));
  assert(!window.step(10200, true, true));
  assert(!window.active());
  window.arm_login(100);
  assert(!window.step(45100, false, false));
  window.arm_login(100);
  window.cancel();
  assert(!window.login() && !window.step(5000, true, true));
  window.arm(100, 2553);
  assert(!window.login());
  assert(window.expected_buff(2560) == 2553); // Normal zone still requires same ID.
  assert(window.active() && window.buff() == 2553);
  assert(!window.step(200, false, true));
  assert(!window.step(10000, true, true));
  assert(!window.step(10999, true, true));
  assert(!window.step(11000, true, false));
  assert(window.step(12000, true, true));
  assert(!window.active() && !window.step(13000, true, true));  // One shot.
  window.arm(100, 2553);
  assert(!window.step(45100, true, true));  // Expired.
  window.arm(100, 2553);
  assert(!window.step(200, true, true));
  assert(!window.step(300, false, true));  // Game readiness lost.
  assert(!window.step(1500, true, true));
  assert(window.step(2500, true, true));
  window.arm(100, 2553);
  assert(!window.step(200, true, false));
  assert(!window.step(10200, true, true));  // Ready-state timeout.
  window.arm(100, 2553);
  window.cancel();
  assert(!window.step(10000, true, true));
}
