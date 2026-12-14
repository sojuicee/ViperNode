#include "Game.h"
#include <algorithm>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
#define CHECK(expr)                                                                                \
  do {                                                                                             \
    if (!(expr))                                                                                   \
      throw std::runtime_error(std::string(#expr) + " failed at line " +                           \
                               std::to_string(__LINE__));                                          \
  } while (false)
void listTests() {
  DoublyLinkedList<int> list;
  CHECK(list.empty());
  list.moveBackToFront();
  list.moveFrontToBack();
  list.push_back(1);
  list.moveBackToFront();
  list.moveFrontToBack();
  CHECK(list.front() == 1 && list.back() == 1);
  list.push_front(0);
  list.push_back(2);
  const int *tail = &list.back();
  list.moveBackToFront();
  CHECK(&list.front() == tail);
  CHECK((std::vector<int>(list.begin(), list.end()) == std::vector<int>{2, 0, 1}));
  list.moveFrontToBack();
  CHECK(&list.back() == tail);
  CHECK((std::vector<int>(list.begin(), list.end()) == std::vector<int>{0, 1, 2}));
  list.pop_front();
  list.pop_front();
  list.pop_front();
  CHECK(list.empty() && list.begin() == list.end());
  list.push_front(4);
  list.clear();
  list.push_back(5);
  CHECK(list.size() == 1 && list.front() == 5 && list.back() == 5);
}
void queueTests() {
  BoundedQueue<int, 2> queue;
  CHECK(queue.empty());
  CHECK(queue.push(1));
  CHECK(queue.push(2));
  CHECK(!queue.push(3));
  CHECK(queue.back() == 2);
  CHECK(queue.pop() == 1);
  CHECK(queue.push(3));
  CHECK(queue.pop() == 2);
  CHECK(queue.pop() == 3);
  CHECK(queue.empty());
  queue.push(4);
  queue.clear();
  CHECK(queue.empty());
  Game game({}, 4);
  CHECK(!game.queueDirection(Direction::Left));
  CHECK(game.queueDirection(Direction::Up));
  CHECK(!game.queueDirection(Direction::Down));
  CHECK(game.queueDirection(Direction::Left));
  CHECK(!game.queueDirection(Direction::Down));
  game.step();
  CHECK(game.snake().direction() == Direction::Up);
  game.step();
  CHECK(game.snake().direction() == Direction::Left);
  CHECK(game.queueDirection(Direction::Up));
  game.togglePause();
  game.togglePause();
  game.step();
  CHECK(game.snake().direction() == Direction::Left);
}
void stackTests() {
  BoundedStack<int, 3> stack;
  CHECK(stack.empty());
  for (int i = 1; i <= 5; ++i)
    stack.push(i);
  CHECK(stack.size() == 3);
  CHECK(stack.pop() == 5);
  CHECK(stack.pop() == 4);
  stack.push(6);
  CHECK(stack.pop() == 6);
  CHECK(stack.pop() == 3);
  CHECK(stack.empty());
  stack.push(9);
  stack.clear();
  CHECK(stack.empty());
}
void rankingTests() {
  Leaderboard board;
  for (int v : {50, 0, 150, 100, 100, 25, 200, 250, 75, 300, 500, 10})
    board.record(v);
  const int expected[]{500, 300, 250, 200, 150, 100, 100, 75, 50, 25};
  CHECK(board.size() == 10);
  for (std::size_t i = 0; i < board.size(); ++i)
    CHECK(board[i] == expected[i]);
  board.record(-1);
  CHECK(board[9] == 25);
  GameConfig c;
  c.width = 9;
  c.height = 7;
  c.initialFood = Point{5, 3};
  Game game(c, 4);
  CHECK(game.step().ate);
  while (game.status() == GameStatus::Playing)
    game.step();
  CHECK(game.leaderboard().size() == 0);
  game.finishRound();
  game.finishRound();
  CHECK(game.leaderboard().size() == 1 && game.leaderboard()[0] == 50);
  CHECK(!game.undo());
  game.reset();
  CHECK(game.leaderboard().size() == 1);
  game.step();
  CHECK(game.undo());
  game.togglePause();
  while (game.status() == GameStatus::Playing)
    game.step();
  game.reset();
  CHECK(game.leaderboard().size() == 1 && !game.practice());
}
struct Snapshot {
  std::vector<Point> body;
  Direction direction;
  std::optional<Food> food;
  int score;
};
Snapshot snapshot(const Game &g) {
  Snapshot s{{}, g.snake().direction(), g.food(), g.score()};
  for (const auto &part : g.snake().body())
    s.body.push_back(part.position);
  return s;
}
void sameBoard(const Game &g, const Snapshot &s) {
  const auto actual = snapshot(g);
  CHECK(actual.body == s.body && actual.direction == s.direction && actual.score == s.score);
  CHECK(actual.food.has_value() == s.food.has_value());
  if (s.food)
    CHECK(actual.food->position == s.food->position &&
          actual.food->remainingMs == s.food->remainingMs);
  const auto &grid = g.grid();
  for (int y = 0; y < grid.height(); ++y)
    for (int x = 0; x < grid.width(); ++x)
      CHECK(grid.occupied({x, y}) ==
            (std::find(s.body.begin(), s.body.end(), Point{x, y}) != s.body.end()));
  CHECK(grid.freeCount() + s.body.size() == static_cast<std::size_t>(grid.width() * grid.height()));
}
void undoTests() {
  GameConfig c;
  c.width = 9;
  c.height = 7;
  c.initialFood = Point{5, 3};
  Game game(c, 3);
  CHECK(!game.undo());
  const auto initial = snapshot(game);
  CHECK(game.step().ate);
  const auto grown = snapshot(game);
  game.queueDirection(Direction::Up);
  game.step();
  CHECK(game.undo());
  sameBoard(game, grown);
  CHECK(game.undo());
  sameBoard(game, initial);
  CHECK(game.practice() && game.status() == GameStatus::Paused && !game.undo());
  game.togglePause();
  CHECK(game.step().ate);
  game.reset();
  CHECK(!game.undo());
  c.initialLength = 1;
  c.initialFood = Point{8, 6};
  c.foodLifetimeMs = 260;
  Game single(c, 5);
  const auto before = snapshot(single);
  CHECK(single.step().foodRespawned);
  CHECK(single.undo());
  sameBoard(single, before);
  c.initialLength = 4;
  c.foodLifetimeMs = 100000;
  Game portal(c, 3);
  portal.queueDirection(Direction::Up);
  for (int i = 0; i < 3; ++i)
    portal.step();
  const auto prePortal = snapshot(portal);
  CHECK(portal.step().teleported);
  CHECK(portal.undo());
  sameBoard(portal, prePortal);
  Game departing(c, 1);
  departing.step();
  departing.queueDirection(Direction::Up);
  departing.step();
  departing.queueDirection(Direction::Left);
  departing.step();
  const auto preTail = snapshot(departing);
  departing.queueDirection(Direction::Down);
  CHECK(departing.step().moved);
  CHECK(departing.undo());
  sameBoard(departing, preTail);
  Game crash(c, 2);
  for (int i = 0; i < 3; ++i)
    crash.step();
  const auto beforeLast = snapshot(crash);
  crash.step();
  CHECK(crash.step().collision == Collision::Wall);
  CHECK(crash.undo());
  sameBoard(crash, beforeLast);
  c.width = 100;
  c.initialFood = Point{0, 0};
  Game longRun(c, 6);
  for (int i = 0; i < 40; ++i)
    CHECK(longRun.step().moved);
  CHECK(longRun.undoCount() == 32);
  for (int i = 0; i < 32; ++i)
    CHECK(longRun.undo());
  CHECK(!longRun.undo() && longRun.snake().head() == Point(58, 3));
}
void randomizedUndo() {
  GameConfig c;
  c.width = 9;
  c.height = 7;
  c.foodLifetimeMs = 500;
  std::mt19937 rng(27);
  Game game(c, 11);
  const Direction dirs[]{Direction::Up, Direction::Down, Direction::Left, Direction::Right};
  std::vector<Snapshot> history;
  for (int i = 0; i < 4000; ++i) {
    if (rng() % 4 == 0 && !history.empty()) {
      CHECK(game.undo());
      sameBoard(game, history.back());
      history.pop_back();
      game.togglePause();
    } else if (game.status() != GameStatus::Playing) {
      game.reset();
      history.clear();
    } else {
      game.queueDirection(dirs[rng() % 4]);
      const auto s = snapshot(game);
      if (game.step().moved) {
        if (history.size() == 32)
          history.erase(history.begin());
        history.push_back(s);
      }
    }
    CHECK(game.undoCount() == history.size());
  }
}
} // namespace
int main() {
  try {
    listTests();
    queueTests();
    stackTests();
    rankingTests();
    undoTests();
    randomizedUndo();
    std::cout << "6 DSA test groups passed (including 4,000 randomized undo/move iterations).\n";
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
