#include "Pathfinding.h"
#include <algorithm>
#include <array>

namespace {
constexpr std::array<Direction, 4> directions{Direction::Up, Direction::Down, Direction::Left,
                                              Direction::Right};
}
RoutePlan planRoute(const GridMap &grid, Point head, Point tail, Direction heading,
                    std::optional<Point> food, bool portals) {
  const int w = grid.width(), h = grid.height(), n = w * h;
  const auto id = [w](Point p) { return p.Y() * w + p.X(); };
  const auto point = [w](int i) { return Point{i % w, i / w}; };
  const auto neighbor = [&](Point p, Direction d) {
    const auto raw = p + directionOffset(d);
    return portals ? grid.resolvePortal(raw) : raw;
  };
  const auto legalFirst = [&](Direction d, Point p) {
    return !opposite(heading, d) && grid.contains(p) &&
           (!grid.occupied(p) || (p == tail && (!food || p != *food)));
  };
  RoutePlan plan;
  std::vector<int> parent(static_cast<std::size_t>(n), -1), queue;
  std::vector<Direction> edge(static_cast<std::size_t>(n));
  queue.reserve(static_cast<std::size_t>(n));
  const auto start = id(head);
  parent[static_cast<std::size_t>(start)] = start;
  queue.push_back(start);
  for (std::size_t i = 0; i < queue.size(); ++i) {
    const int current = queue[i];
    ++plan.visited;
    if (food && point(current) == *food && current != start) {
      int at = current;
      while (at != start) {
        plan.path.push_back(point(at));
        plan.direction = edge[static_cast<std::size_t>(at)];
        at = parent[static_cast<std::size_t>(at)];
      }
      std::reverse(plan.path.begin(), plan.path.end());
      plan.reachesFood = true;
      return plan;
    }
    for (const auto d : directions) {
      const auto next = neighbor(point(current), d);
      if (!grid.contains(next))
        continue;
      if (current == start ? !legalFirst(d, next) : grid.occupied(next))
        continue;
      const auto index = static_cast<std::size_t>(id(next));
      if (parent[index] != -1)
        continue;
      parent[index] = current;
      edge[index] = d;
      queue.push_back(id(next));
    }
  }
  // No static route: choose the legal immediate move with the largest reachable area.
  // This is a heuristic, not a proof of future survival.
  std::size_t best = 0;
  for (const auto d : directions) {
    const auto next = neighbor(head, d);
    if (!legalFirst(d, next))
      continue;
    std::vector<unsigned char> seen(static_cast<std::size_t>(n), 0);
    queue.clear();
    queue.push_back(id(next));
    seen[static_cast<std::size_t>(id(next))] = 1;
    for (std::size_t i = 0; i < queue.size(); ++i) {
      for (const auto turn : directions) {
        const auto p = neighbor(point(queue[i]), turn);
        if (!grid.contains(p) || grid.occupied(p))
          continue;
        const auto index = static_cast<std::size_t>(id(p));
        if (seen[index])
          continue;
        seen[index] = 1;
        queue.push_back(id(p));
      }
    }
    if (queue.size() > best) {
      best = queue.size();
      plan.direction = d;
      plan.path = {next};
    }
  }
  return plan;
}
