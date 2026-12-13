#include "GridMap.h"
#include <stdexcept>

GridMap::GridMap(int width, int height) : width_(width), height_(height) {
    if (width < 5 || height < 3 || width > 200 || height > 200)
        throw std::invalid_argument("Grid must be 5..200 columns and 3..200 rows");
    const auto count = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    index_.resize(count);
    free_.reserve(count);
    reset();
}
std::size_t GridMap::id(Point p) const noexcept {
    return static_cast<std::size_t>(p.Y()) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(p.X());
}
bool GridMap::contains(Point p) const noexcept {
    return p.X() >= 0 && p.X() < width_ && p.Y() >= 0 && p.Y() < height_;
}
bool GridMap::occupied(Point p) const {
    if (!contains(p)) throw std::out_of_range("Grid position outside board");
    return index_[id(p)] == occupiedMarker;
}
void GridMap::reset() {
    free_.clear();
    for (int y = 0; y < height_; ++y)
        for (int x = 0; x < width_; ++x) {
            const Point p{x, y};
            index_[id(p)] = free_.size();
            free_.push_back(p);
        }
}
void GridMap::occupy(Point p) {
    if (occupied(p)) throw std::logic_error("Cell already occupied");
    const auto slot = index_[id(p)];
    const auto last = free_.back();
    free_[slot] = last;
    index_[id(last)] = slot;
    free_.pop_back();
    index_[id(p)] = occupiedMarker;
}
void GridMap::release(Point p) {
    if (!occupied(p)) throw std::logic_error("Cell already free");
    index_[id(p)] = free_.size();
    free_.push_back(p);
}
std::optional<Point> GridMap::randomFree(std::mt19937& rng) const {
    if (free_.empty()) return std::nullopt;
    std::uniform_int_distribution<std::size_t> pick(0, free_.size() - 1);
    return free_[pick(rng)];
}
Point GridMap::resolvePortal(Point next) const noexcept {
    if (next.X() == portalX()) {
        if (next.Y() == -1) return {portalX(), height_ - 1};
        if (next.Y() == height_) return {portalX(), 0};
    }
    return next;
}
