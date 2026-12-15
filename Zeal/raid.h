#pragma once
#include <Windows.h>

#include <deque>
#include <string>
#include <vector>

class Raid {
 public:
  Raid(class ZealService *zeal);
  ~Raid();

 private:
  static constexpr ULONGLONG kMoveIntervalMs = 1000;  // Gap between queued commands to not spam the server.

  void callback_main();  // Sends the next queued raid command when it is due.
  void handle_raidmoves(const std::vector<std::string> &args);

  std::deque<std::string> pending_moves;  // #raidmove and #raidpromote commands waiting to be sent.
  ULONGLONG next_move_time_ms = 0;
  int moves_sent = 0;
};
