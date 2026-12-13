#include "Game.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace {
// Original speed table, ordered from slowest to fastest (milliseconds).
constexpr std::array<int, 17> speedTimes{260, 225, 190, 160, 130, 110, 90, 80, 70,
                                         63,  56,  51,  46,  43,  40,  39, 38};
constexpr int pointsPerLevel = 300;
} // namespace
Game::Game(GameConfig config, std::uint32_t seed)
    : config_(config), grid_(config.width, config.height), rng_(seed) {
  if (config_.initialLength < 1 || config_.initialLength >= config_.width ||
      config_.foodLifetimeMs <= 0)
    throw std::invalid_argument("Invalid initial length or food lifetime");
  reset();
}
void Game::reset() {
  finishRound();
  grid_.reset();
  const Point head{std::max(config_.width / 2, config_.initialLength - 1), config_.height / 2};
  snake_.reset(head, static_cast<std::size_t>(config_.initialLength));
  for (const auto &piece : snake_.body())
    grid_.occupy(piece.position);
  status_ = GameStatus::Playing;
  collision_ = Collision::None;
  score_ = 0;
  pendingDirections_.clear();
  history_.clear();
  practice_ = false;
  autopilot_ = false;
  roundRecorded_ = false;
  if (config_.initialFood) {
    const auto p = *config_.initialFood;
    if (!grid_.contains(p) || grid_.occupied(p))
      throw std::invalid_argument("Initial food must be on a free cell");
    food_ = Food{p, config_.foodLifetimeMs};
  } else
    spawnFood();
}
void Game::spawnFood() {
  if (const auto p = grid_.randomFree(rng_))
    food_ = Food{*p, config_.foodLifetimeMs};
  else {
    food_.reset();
    status_ = GameStatus::Won;
  }
}
bool Game::queueDirection(Direction d) noexcept {
  if (autopilot_ || status_ != GameStatus::Playing || directionOffset(d) == Point{})
    return false;
  const auto last = pendingDirections_.empty() ? snake_.direction() : pendingDirections_.back();
  if (d == last || opposite(d, last))
    return false;
  return pendingDirections_.push(d);
}
void Game::togglePause() noexcept {
  if (status_ == GameStatus::Playing) {
    status_ = GameStatus::Paused;
    pendingDirections_.clear();
  } else if (status_ == GameStatus::Paused)
    status_ = GameStatus::Playing;
}
int Game::level() const noexcept {
  return std::min(score_ / pointsPerLevel, static_cast<int>(speedTimes.size()) - 1) + 1;
}
int Game::tickIntervalMs() const noexcept {
  return speedTimes[static_cast<std::size_t>(level() - 1)];
}
StepResult Game::step() {
  StepResult result;
  if (status_ != GameStatus::Playing)
    return result;
  const int elapsed = tickIntervalMs();
  const auto d = autopilot_
                     ? route().direction.value_or(snake_.direction())
                     : (pendingDirections_.empty() ? snake_.direction() : pendingDirections_.pop());
  const auto raw = snake_.head() + directionOffset(d);
  const auto next = config_.portals ? grid_.resolvePortal(raw) : raw;
  const bool grow = food_ && next == food_->position;
  if (!grid_.contains(next))
    result.collision = Collision::Wall;
  else if (grid_.occupied(next) && (grow || next != snake_.tail()))
    result.collision = Collision::Body;
  if (result.collision != Collision::None) {
    collision_ = result.collision;
    status_ = GameStatus::GameOver;
    pendingDirections_.clear();
    return result; // Do not corrupt the last valid board.
  }
  // Change the list first, so a growth allocation failure leaves the grid intact.
  const auto oldTail = snake_.tail();
  const UndoRecord previous{oldTail, snake_.direction(), food_, score_, grow};
  snake_.move(next, d, grow);
  if (!grow)
    grid_.release(oldTail);
  grid_.occupy(next);
  history_.push(previous);
  result.moved = true;
  result.teleported = raw != next;
  if (grow) {
    result.ate = true;
    score_ += Food::PointsPerFood;
    highScore_ = std::max(score_, highScore_);
    spawnFood();
    result.foodRespawned = food_.has_value();
  } else if (food_) {
    food_->remainingMs -= elapsed;
    if (food_->remainingMs <= 0) {
      spawnFood();
      result.foodRespawned = food_.has_value();
    }
  }
  return result;
}

void Game::finishRound() noexcept {
  if (status_ != GameStatus::GameOver && status_ != GameStatus::Won)
    return;
  if (roundRecorded_)
    return;
  if (!practice_)
    leaderboard_.record(score_);
  roundRecorded_ = true;
  history_.clear();
}
bool Game::undo() {
  if (history_.empty() || roundRecorded_)
    return false;
  const auto previous = history_.pop();
  const auto head = snake_.head();
  grid_.release(head);
  if (!previous.grew)
    grid_.occupy(previous.oldTail);
  snake_.undoMove(previous.oldTail, previous.previousDirection, previous.grew);
  food_ = previous.food;
  score_ = previous.score;
  collision_ = Collision::None;
  pendingDirections_.clear();
  status_ = GameStatus::Paused;
  practice_ = true;
  return true;
}

RoutePlan Game::route() const {
  return planRoute(grid_, snake_.head(), snake_.tail(), snake_.direction(),
                   food_ ? std::optional<Point>{food_->position} : std::nullopt, config_.portals);
}
bool Game::setAutopilot(bool enabled) noexcept {
  if (status_ != GameStatus::Playing && status_ != GameStatus::Paused)
    return false;
  autopilot_ = enabled;
  pendingDirections_.clear();
  if (enabled)
    practice_ = true;
  return true;
}
