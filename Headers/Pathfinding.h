#pragma once
#include "GridMap.h"
#include "Snake.h"
#include <optional>
#include <vector>

struct RoutePlan {
  std::optional<Direction> direction;
  std::vector<Point> path; // Excludes the head, includes the destination.
  std::size_t visited = 0;
  bool reachesFood = false;
};
// BFS on the implicit grid graph, with portal edges and conservative body obstacles.
RoutePlan planRoute(const GridMap &grid, Point head, Point tail, Direction heading,
                    std::optional<Point> food, bool portals);
