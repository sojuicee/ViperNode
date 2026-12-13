#pragma once
#include "Point.h"
#include <cstddef>
#include <optional>
#include <random>
#include <vector>

// A dense indexed free-cell set. Each cell stores its index in free_, or
// occupiedMarker. Swap-and-pop gives constant-time occupy/release.
class GridMap {
    int width_;
    int height_;
    static constexpr std::size_t occupiedMarker = static_cast<std::size_t>(-1);
    std::vector<std::size_t> index_;
    std::vector<Point> free_;
    std::size_t id(Point p) const noexcept;
public:
    GridMap(int width, int height);
    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }
    std::size_t freeCount() const noexcept { return free_.size(); }
    bool contains(Point p) const noexcept;
    bool occupied(Point p) const;
    void reset();
    void occupy(Point p);
    void release(Point p);
    std::optional<Point> randomFree(std::mt19937& rng) const;
    // Portal entry lies just outside the top/bottom center. Side walls kill.
    Point resolvePortal(Point next) const noexcept;
    int portalX() const noexcept { return width_ / 2; }
};
