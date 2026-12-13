#include "WebBridge.h"
#include <cstdlib>
#include <iostream>
#include <string>

void check(bool value, const char *description) {
  if (!value) {
    std::cerr << "FAIL: " << description << '\n';
    std::exit(1);
  }
}
std::string state() {
  const char *s = vn_state();
  check(s != nullptr, "snapshot");
  return s;
}
bool has(const std::string &s, const char *text) {
  return s.find(text) != std::string::npos;
}
int main() {
  check(vn_step() == -1, "uninitialized engine");
  check(vn_error()[0] != '\0', "error available");
  check(vn_init(42) == 1, "initialize");
  const auto initial = state();
  check(has(initial, "\"body\":[[22,10],[21,10],[20,10],[19,10]]"), "body order");
  check(has(initial, "\"width\":45,\"height\":21"), "dimensions");
  check(vn_turn(-1) == 0 && vn_turn(2) == 0, "invalid/reverse turn");
  check(vn_turn(0) == 1 && vn_turn(2) == 1 && vn_turn(1) == 0, "bounded queue");
  check(vn_step() == 1 && has(state(), "\"body\":[[22,9]"), "first turn");
  check(vn_step() == 1 && has(state(), "\"body\":[[21,9]"), "second turn");
  check(vn_undo() == 1 && has(state(), "\"status\":\"paused\"") &&
            has(state(), "\"practice\":true"),
        "undo");
  check(vn_step() == 0 && vn_turn(3) == 0, "paused blocks step/turn");
  check(vn_pause() == 1 && vn_reset() == 1 && has(state(), "\"practice\":false"), "resume/reset");
  for (int i = 0; i < 23; ++i)
    check(vn_step() == 1, "wall approach");
  check(has(state(), "\"status\":\"gameover\""), "wall collision");
  check(vn_step() == 0 && vn_finish() == 1 && vn_finish() == 1, "finalize idempotent");
  check(vn_undo() == 0 && vn_reset() == 1, "finalized round cannot undo");
  check(!has(state(), "\"leaderboard\":[]"), "rank retained");
  check(vn_init(42) == 1 && state() == initial, "deterministic new session");
  check(vn_restore_score(500) == 1 && vn_restore_score(300) == 1 && vn_restore_score(500) == 1,
        "restore scores");
  check(vn_restore_score(-50) == 0 && vn_restore_score(51) == 0 && vn_restore_score(50000) == 0,
        "invalid stored scores");
  check(has(state(), "\"leaderboard\":[500,500,300]"), "C++ sorts restored scores");
  check(vn_auto(1) == 1 && has(state(), "\"autopilot\":true") && has(state(), "\"practice\":true"),
        "autopilot bridge");
  check(vn_turn(0) == 0 && vn_step() == 1, "autopilot step");
  check(vn_auto(0) == 1 && has(state(), "\"practice\":true"), "autopilot practice sticky");
  check(vn_clear_scores() == 1 && has(state(), "\"leaderboard\":[]"), "clear scores");
  std::cout << "Web bridge lifecycle, snapshot, queue, undo and leaderboard passed.\n";
}
