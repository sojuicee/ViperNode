#include "WebBridge.h"
#include "Game.h"
#include <cstdio>
#include <exception>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
std::unique_ptr<Game> game;
std::string snapshot;
char error[256]{};
void report(const char *message) noexcept {
  std::snprintf(error, sizeof(error), "%s", message);
}
Game &engine() {
  if (!game)
    throw std::logic_error("Engine not initialized");
  return *game;
}
template <class F> int guard(F action) noexcept {
  error[0] = '\0';
  try {
    return action() ? 1 : 0;
  } catch (const std::exception &e) {
    report(e.what());
  } catch (...) {
    report("Unknown engine error");
  }
  return -1;
}
const char *statusName(GameStatus status) noexcept {
  switch (status) {
  case GameStatus::Playing:
    return "playing";
  case GameStatus::Paused:
    return "paused";
  case GameStatus::GameOver:
    return "gameover";
  case GameStatus::Won:
    return "won";
  }
  return "unknown";
}
void point(std::ostringstream &out, Point p) {
  out << '[' << p.X() << ',' << p.Y() << ']';
}
} // namespace
extern "C" int vn_init(std::uint32_t seed) noexcept {
  return guard([&] {
    game = std::make_unique<Game>(GameConfig{}, seed);
    return true;
  });
}
extern "C" int vn_reset() noexcept {
  return guard([] {
    engine().reset();
    return true;
  });
}
extern "C" int vn_turn(int d) noexcept {
  return guard([&] {
    switch (d) {
    case 0:
      return engine().queueDirection(Direction::Up);
    case 1:
      return engine().queueDirection(Direction::Down);
    case 2:
      return engine().queueDirection(Direction::Left);
    case 3:
      return engine().queueDirection(Direction::Right);
    default:
      return false;
    }
  });
}
extern "C" int vn_step() noexcept {
  return guard([] {
    if (engine().status() != GameStatus::Playing)
      return false;
    engine().step();
    return true;
  });
}
extern "C" int vn_pause() noexcept {
  return guard([] {
    auto &g = engine();
    if (g.status() != GameStatus::Playing && g.status() != GameStatus::Paused)
      return false;
    g.togglePause();
    return true;
  });
}
extern "C" int vn_undo() noexcept {
  return guard([] { return engine().undo(); });
}
extern "C" int vn_finish() noexcept {
  return guard([] {
    auto &g = engine();
    if (g.status() != GameStatus::GameOver && g.status() != GameStatus::Won)
      return false;
    g.finishRound();
    return true;
  });
}
extern "C" int vn_auto(int enabled) noexcept {
  return guard(
      [&] { return (enabled == 0 || enabled == 1) && engine().setAutopilot(enabled == 1); });
}
extern "C" int vn_restore_score(int score) noexcept {
  return guard([&] {
    if (score < 0 || score % 50 != 0 || score > 47050)
      return false;
    engine().restoreScore(score);
    return true;
  });
}
extern "C" int vn_clear_scores() noexcept {
  return guard([] {
    engine().clearScores();
    return true;
  });
}
extern "C" const char *vn_error() noexcept {
  return error;
}
extern "C" const char *vn_state() noexcept {
  const auto result = guard([] {
    const auto &g = engine();
    const auto &grid = g.grid();
    std::ostringstream out;
    out << std::boolalpha << "{\"width\":" << grid.width() << ",\"height\":" << grid.height()
        << ",\"status\":\"" << statusName(g.status()) << "\",\"score\":" << g.score()
        << ",\"best\":" << g.highScore() << ",\"level\":" << g.level()
        << ",\"interval\":" << g.tickIntervalMs() << ",\"practice\":" << g.practice()
        << ",\"autopilot\":" << g.autopilot() << ",\"undoCount\":" << g.undoCount()
        << ",\"portalX\":" << (g.portalsEnabled() ? grid.portalX() : -1) << ",\"collision\":\""
        << (g.collision() == Collision::Wall   ? "wall"
            : g.collision() == Collision::Body ? "body"
                                               : "none")
        << "\",\"body\":[";
    bool first = true;
    for (const auto &segment : g.snake().body()) {
      if (!first)
        out << ',';
      first = false;
      point(out, segment.position);
    }
    out << "],\"food\":";
    if (const auto &f = g.food()) {
      out << "{\"position\":";
      point(out, f->position);
      out << ",\"remainingMs\":" << f->remainingMs << ",\"visible\":" << f->visible() << '}';
    } else
      out << "null";
    out << ",\"route\":[";
    const auto route =
        g.autopilot() && (g.status() == GameStatus::Playing || g.status() == GameStatus::Paused)
            ? g.route()
            : RoutePlan{};
    for (std::size_t i = 0; i < route.path.size(); ++i) {
      if (i)
        out << ',';
      point(out, route.path[i]);
    }
    out << "],\"visited\":" << route.visited << ",\"reachesFood\":" << route.reachesFood;
    out << ",\"leaderboard\":[";
    for (std::size_t i = 0; i < g.leaderboard().size(); ++i) {
      if (i)
        out << ',';
      out << g.leaderboard()[i];
    }
    out << "]}";
    snapshot = out.str();
    return true;
  });
  return result == 1 ? snapshot.c_str() : nullptr;
}
