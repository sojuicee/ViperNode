#pragma once
#include "Food.h"
#include "GridMap.h"
#include "Snake.h"
#include "BoundedQueue.h"
#include "BoundedStack.h"
#include "Leaderboard.h"
#include "Pathfinding.h"
#include <cstdint>
#include <optional>
#include <random>

enum class GameStatus { Playing, Paused, GameOver, Won };
enum class Collision { None, Wall, Body };
struct GameConfig {
  int width = 45;
  int height = 21;
  int initialLength = 4; // Original head + three body pieces.
  int foodLifetimeMs = 10000;
  bool portals = true;
  // Optional deterministic starting food (useful for tests and tutorials).
  std::optional<Point> initialFood;
};
struct StepResult {
  bool moved = false;
  bool ate = false;
  bool teleported = false;
  bool foodRespawned = false;
  Collision collision = Collision::None;
};

// Pure game engine: no terminal, real-time clock, sleeping or global state.
class Game {
  GameConfig config_;
  GridMap grid_;
  Snake snake_;
  std::mt19937 rng_;
  std::optional<Food> food_;
  BoundedQueue<Direction, 2> pendingDirections_;
  struct UndoRecord {
    Point oldTail;
    Direction previousDirection;
    std::optional<Food> food;
    int score;
    bool grew;
  };
  BoundedStack<UndoRecord, 32> history_;
  Leaderboard leaderboard_;
  bool practice_ = false;
  bool autopilot_ = false;
  bool roundRecorded_ = false;
  GameStatus status_ = GameStatus::Playing;
  int score_ = 0;
  int highScore_ = 0;
  Collision collision_ = Collision::None;
  void spawnFood();

public:
  explicit Game(GameConfig config = {}, std::uint32_t seed = std::random_device{}());
  void reset(); // Preserves session high score and PRNG state.
  bool queueDirection(Direction direction) noexcept;
  void togglePause() noexcept;
  bool undo();
  void finishRound() noexcept;
  bool setAutopilot(bool enabled) noexcept;
  bool autopilot() const noexcept {
    return autopilot_;
  }
  RoutePlan route() const;
  void restoreScore(int score) noexcept {
    leaderboard_.record(score);
  }
  void clearScores() noexcept {
    leaderboard_ = Leaderboard{};
  }
  bool practice() const noexcept {
    return practice_;
  }
  std::size_t undoCount() const noexcept {
    return history_.size();
  }
  const Leaderboard &leaderboard() const noexcept {
    return leaderboard_;
  }
  StepResult step(); // Exactly one logical movement tick; paused/finished = no-op.
  int tickIntervalMs() const noexcept;
  int level() const noexcept;
  const Snake &snake() const noexcept {
    return snake_;
  }
  const GridMap &grid() const noexcept {
    return grid_;
  }
  const std::optional<Food> &food() const noexcept {
    return food_;
  }
  GameStatus status() const noexcept {
    return status_;
  }
  Collision collision() const noexcept {
    return collision_;
  }
  int score() const noexcept {
    return score_;
  }
  int highScore() const noexcept {
    return highScore_;
  }
  bool portalsEnabled() const noexcept {
    return config_.portals;
  }
};
