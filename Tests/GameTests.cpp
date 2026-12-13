#include "Game.h"
#include <algorithm>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
int checks = 0;
#define CHECK(expr)                                                                                \
  do {                                                                                             \
    ++checks;                                                                                      \
    if (!(expr))                                                                                   \
      throw std::runtime_error(std::string(#expr) + " failed at line " +                           \
                               std::to_string(__LINE__));                                          \
  } while (false)
GameConfig fixture(int length = 4) {
  GameConfig c;
  c.width = 9;
  c.height = 7;
  c.initialLength = length;
  c.initialFood = Point{8, 6};
  c.foodLifetimeMs = 100000;
  return c;
}
void verify(const Game &g) {
  const auto &map = g.grid();
  std::vector<bool> seen(static_cast<std::size_t>(map.width() * map.height()));
  for (const auto &b : g.snake().body()) {
    CHECK(map.contains(b.position));
    const auto i = static_cast<std::size_t>(b.position.Y() * map.width() + b.position.X());
    CHECK(!seen[i]);
    seen[i] = true;
    CHECK(map.occupied(b.position));
  }
  CHECK(map.freeCount() + g.snake().size() == seen.size());
  for (int y = 0; y < map.height(); ++y)
    for (int x = 0; x < map.width(); ++x)
      CHECK(map.occupied({x, y}) == seen[static_cast<std::size_t>(y * map.width() + x)]);
  if (g.food()) {
    CHECK(map.contains(g.food()->position));
    CHECK(!map.occupied(g.food()->position));
    CHECK(g.food()->remainingMs > 0);
  } else
    CHECK(g.status() == GameStatus::Won);
  CHECK(g.highScore() >= g.score());
}
void testMovement() {
  Game g(fixture(), 1);
  CHECK(g.snake().size() == 4);
  CHECK(g.snake().head() == Point(4, 3));
  CHECK(g.tickIntervalMs() == 260);
  CHECK(g.level() == 1);
  CHECK(!g.queueDirection(Direction::Left));
  CHECK(!g.queueDirection(static_cast<Direction>(999)));
  CHECK(g.step().moved);
  CHECK(g.snake().head() == Point(5, 3));
  CHECK(g.queueDirection(Direction::Up));
  CHECK(g.queueDirection(Direction::Left));
  CHECK(!g.queueDirection(Direction::Down)); // queue full
  CHECK(g.step().moved);
  CHECK(g.snake().head() == Point(5, 2));
  CHECK(g.step().moved);
  CHECK(g.queueDirection(Direction::Down));
  CHECK(g.step().moved); // move into departing tail
  CHECK(g.snake().head() == Point(4, 3));
  verify(g);
}
void testCollisions() {
  Game g(fixture(5), 1);
  g.step();
  g.queueDirection(Direction::Up);
  g.step();
  g.queueDirection(Direction::Left);
  g.step();
  g.queueDirection(Direction::Down);
  const auto before = g.snake().head();
  const auto r = g.step();
  CHECK(r.collision == Collision::Body);
  CHECK(!r.moved);
  CHECK(g.snake().head() == before);
  CHECK(g.status() == GameStatus::GameOver);
  CHECK(!g.step().moved);
  verify(g);
  g.reset();
  for (int i = 0; i < 4; ++i)
    CHECK(g.step().moved);
  CHECK(g.step().collision == Collision::Wall);
  CHECK(g.status() == GameStatus::GameOver);
  verify(g);
}
void testPortals() {
  Game g(fixture(), 1);
  g.queueDirection(Direction::Up);
  for (int i = 0; i < 3; ++i)
    CHECK(g.step().moved);
  CHECK(g.step().teleported);
  CHECK(g.snake().head() == Point(4, 6));
  verify(g);
  g.reset();
  g.queueDirection(Direction::Down);
  for (int i = 0; i < 3; ++i)
    CHECK(g.step().moved);
  CHECK(g.step().teleported);
  CHECK(g.snake().head() == Point(4, 0));
  verify(g);
  auto c = fixture();
  c.portals = false;
  Game noPortal(c, 1);
  noPortal.queueDirection(Direction::Up);
  for (int i = 0; i < 3; ++i)
    noPortal.step();
  CHECK(noPortal.step().collision == Collision::Wall);
  Game nonCenter(fixture(), 1);
  nonCenter.step();
  nonCenter.queueDirection(Direction::Up);
  for (int i = 0; i < 3; ++i)
    nonCenter.step();
  CHECK(nonCenter.step().collision == Collision::Wall);
}
void testFoodAndPause() {
  auto c = fixture();
  c.initialFood = Point{5, 3};
  Game g(c, 7);
  const auto r = g.step();
  CHECK(r.ate && r.foodRespawned);
  CHECK(g.score() == 50);
  CHECK(g.highScore() == 50);
  CHECK(g.snake().size() == 5);
  verify(g);
  g.togglePause();
  const auto remaining = g.food()->remainingMs;
  const auto head = g.snake().head();
  CHECK(g.status() == GameStatus::Paused);
  CHECK(!g.queueDirection(Direction::Up));
  CHECK(!g.step().moved);
  CHECK(g.food()->remainingMs == remaining);
  CHECK(g.snake().head() == head);
  g.togglePause();
  CHECK(g.status() == GameStatus::Playing);
  g.reset();
  CHECK(g.score() == 0);
  CHECK(g.highScore() == 50);
  CHECK(g.snake().size() == 4);
  verify(g);
  c = fixture();
  c.foodLifetimeMs = 500;
  Game expiry(c, 1);
  CHECK(!expiry.step().foodRespawned);
  CHECK(expiry.food()->remainingMs == 240);
  CHECK(expiry.step().foodRespawned);
  CHECK(expiry.food()->remainingMs == 500);
  CHECK(expiry.score() == 0);
  verify(expiry);
  CHECK((Food{{0, 0}, 3500}.visible()));
  CHECK((!Food{{0, 0}, 2750}.visible()));
  CHECK((Food{{0, 0}, 2500}.visible()));
  // Food on the last tick is still edible, even if it is in the blink phase.
  c.initialFood = Point{5, 3};
  c.foodLifetimeMs = 250;
  Game blinking(c, 1);
  CHECK(!blinking.food()->visible());
  CHECK(blinking.step().ate);
  verify(blinking);
}
void testWinAndLevels() {
  GameConfig c;
  c.width = 6;
  c.height = 4;
  c.initialLength = 3;
  c.foodLifetimeMs = 1000000;
  c.portals = false;
  Game g(c, 4);
  // Hamiltonian cycle covers every cell, consistent with initial snake direction.
  const std::vector<Point> cycle{{0, 0}, {1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {5, 1}, {4, 1},
                                 {3, 1}, {2, 1}, {1, 1}, {1, 2}, {2, 2}, {3, 2}, {4, 2}, {5, 2},
                                 {5, 3}, {4, 3}, {3, 3}, {2, 3}, {1, 3}, {0, 3}, {0, 2}, {0, 1}};
  std::size_t i = 13;
  for (int step = 0; step < 24 * 24 && g.status() == GameStatus::Playing; ++step) {
    const auto current = cycle[i];
    i = (i + 1) % cycle.size();
    const auto next = cycle[i];
    const auto d = next.X() > current.X()   ? Direction::Right
                   : next.X() < current.X() ? Direction::Left
                   : next.Y() > current.Y() ? Direction::Down
                                            : Direction::Up;
    g.queueDirection(d);
    CHECK(g.step().moved);
    CHECK(g.snake().head() == next);
    verify(g);
    if (g.score() >= 300 && g.score() < 600) {
      CHECK(g.level() == 2);
      CHECK(g.tickIntervalMs() == 225);
    }
  }
  CHECK(g.status() == GameStatus::Won);
  CHECK(g.snake().size() == 24);
  CHECK(g.score() == 1050);
  CHECK(g.grid().freeCount() == 0);
  CHECK(!g.food());
  CHECK(g.level() == 4);
  CHECK(!g.step().moved);
  const auto finalDirection = g.snake().direction();
  CHECK(g.undo());
  CHECK(g.status() == GameStatus::Paused);
  CHECK(g.snake().size() == 23);
  CHECK(g.score() == 1000 && g.food().has_value());
  verify(g);
  g.togglePause();
  g.queueDirection(finalDirection);
  CHECK(g.step().ate);
  CHECK(g.status() == GameStatus::Won);
  g.reset();
  CHECK(g.highScore() == 1050);
  CHECK(g.status() == GameStatus::Playing);
  CHECK(g.leaderboard().size() == 0);
  verify(g);
}
void testSpeedCap() {
  GameConfig c;
  c.width = 12;
  c.height = 12;
  c.foodLifetimeMs = 10000000;
  c.portals = false;
  Game g(c, 9);
  std::vector<Point> cycle{{0, 0}};
  for (int y = 0; y < c.height; ++y) {
    if (y % 2 == 0)
      for (int x = 1; x < c.width; ++x)
        cycle.emplace_back(x, y);
    else
      for (int x = c.width - 1; x >= 1; --x)
        cycle.emplace_back(x, y);
  }
  for (int y = c.height - 1; y >= 1; --y)
    cycle.emplace_back(0, y);
  auto i = static_cast<std::size_t>(std::find(cycle.begin(), cycle.end(), g.snake().head()) -
                                    cycle.begin());
  const int intervals[]{260, 225, 190, 160, 130, 110, 90, 80, 70, 63, 56, 51, 46, 43, 40, 39, 38};
  for (int step = 0;
       step < c.width * c.height * c.width * c.height && g.status() == GameStatus::Playing;
       ++step) {
    const auto current = cycle[i];
    i = (i + 1) % cycle.size();
    const auto next = cycle[i];
    const auto d = next.X() > current.X()   ? Direction::Right
                   : next.X() < current.X() ? Direction::Left
                   : next.Y() > current.Y() ? Direction::Down
                                            : Direction::Up;
    g.queueDirection(d);
    CHECK(g.step().moved);
    CHECK(g.level() == std::min(17, g.score() / 300 + 1));
    CHECK(g.tickIntervalMs() == intervals[g.level() - 1]);
  }
  CHECK(g.status() == GameStatus::Won);
  CHECK(g.score() == 7000);
  CHECK(g.level() == 17);
  CHECK(g.tickIntervalMs() == 38);
  verify(g);
}
void testGridAndValidation() {
  GridMap grid(5, 3);
  std::mt19937 rng(42);
  for (int y = 0; y < 3; ++y)
    for (int x = 0; x < 5; ++x)
      grid.occupy({x, y});
  CHECK(!grid.randomFree(rng));
  grid.release({2, 1});
  CHECK(grid.randomFree(rng) == Point(2, 1));
  grid.occupy({2, 1});
  CHECK(!grid.randomFree(rng));
  grid.reset();
  CHECK(grid.freeCount() == 15);
  bool rejected = false;
  try {
    GridMap invalid(0, 3);
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  CHECK(rejected);
  auto c = fixture();
  c.initialFood = Point{4, 3};
  rejected = false;
  try {
    Game invalid(c, 1);
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  CHECK(rejected);
  c = fixture();
  c.foodLifetimeMs = 0;
  rejected = false;
  try {
    Game invalid(c, 1);
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  CHECK(rejected);
}
void testRandomInvariants() {
  std::mt19937 rng(17);
  const Direction dirs[]{Direction::Up, Direction::Down, Direction::Left, Direction::Right};
  auto c = fixture();
  c.initialFood.reset();
  c.foodLifetimeMs = 900;
  Game g(c, 45);
  for (int i = 0; i < 15000; ++i) {
    if (g.status() != GameStatus::Playing)
      g.reset();
    if (rng() % 3 != 0)
      g.queueDirection(dirs[rng() % 4]);
    g.step();
    verify(g);
  }
}
} // namespace
int main() {
  try {
    testMovement();
    testCollisions();
    testPortals();
    testFoodAndPause();
    testWinAndLevels();
    testSpeedCap();
    testGridAndValidation();
    testRandomInvariants();
    std::cout << "8 test groups passed; " << checks << " invariant/behavior checks.\n";
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
