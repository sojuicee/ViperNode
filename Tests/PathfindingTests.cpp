#include "Game.h"
#include "Pathfinding.h"
#include <cstdlib>
#include <iostream>
void check(bool value, const char *msg) {
  if (!value) {
    std::cerr << msg << '\n';
    std::exit(1);
  }
}
int main() {
  GridMap g(7, 5);
  g.occupy({3, 0});
  g.occupy({2, 0});
  auto p = planRoute(g, {3, 0}, {2, 0}, Direction::Right, Point{3, 4}, true);
  check(p.reachesFood && p.direction == Direction::Up && p.path.size() == 1, "portal shortcut");
  p = planRoute(g, {3, 0}, {2, 0}, Direction::Right, Point{3, 4}, false);
  check(p.reachesFood && p.path.size() == 4 && p.direction == Direction::Down,
        "ordinary shortest path");
  p = planRoute(g, {3, 0}, {2, 0}, Direction::Right, Point{1, 0}, false);
  check(p.reachesFood && p.direction != Direction::Left, "no reverse");
  GridMap trapped(5, 3);
  for (int y = 0; y < 3; ++y)
    for (int x = 0; x < 5; ++x)
      if (Point{x, y} != Point{4, 2})
        trapped.occupy({x, y});
  p = planRoute(trapped, {2, 1}, {0, 0}, Direction::Right, Point{4, 2}, false);
  check(!p.direction && !p.reachesFood, "trapped");
  GridMap split(7, 5);
  split.occupy({1, 2});
  split.occupy({0, 2});
  for (int y = 0; y < 5; ++y)
    split.occupy({3, y});
  p = planRoute(split, {1, 2}, {0, 2}, Direction::Right, Point{5, 2}, false);
  check(p.direction.has_value() && !p.reachesFood, "fallback legal move");
  GameConfig config;
  config.initialFood = Point{24, 10};
  Game game(config, 42);
  check(game.setAutopilot(true) && game.practice() && !game.queueDirection(Direction::Up),
        "practice and input lock");
  game.step();
  game.step();
  check(game.score() == 50, "autopilot eats food");
  check(game.setAutopilot(false) && game.practice(), "practice remains");
  game.reset();
  check(!game.autopilot() && !game.practice(), "reset mode");
  for (unsigned seed = 0; seed < 12; ++seed) {
    Game sim({}, seed);
    sim.setAutopilot(true);
    for (int i = 0; i < 500 && sim.status() == GameStatus::Playing; ++i) {
      const auto plan = sim.route();
      const auto result = sim.step();
      if (plan.direction)
        check(result.moved && result.collision == Collision::None, "planned move legal");
      check(sim.grid().freeCount() + sim.snake().size() == 945, "occupancy invariant");
    }
    sim.finishRound();
    check(sim.leaderboard().size() == 0, "no assisted ranks");
  }
  std::cout << "BFS, portals, no reverse, fallback, trapped state and assisted rounds passed.\n";
}
