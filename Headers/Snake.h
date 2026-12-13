#pragma once
#include "BodyPiece.h"
#include <list>
#include <cstddef>

enum class Direction { Up, Down, Left, Right };
Point directionOffset(Direction direction) noexcept;
bool opposite(Direction a, Direction b) noexcept;

class Snake {
    friend class Game;
    std::list<BodyPiece> body_; // Head at front, tail at back.
    Direction direction_ = Direction::Right;
    Snake() = default;
    void reset(Point head, std::size_t length);
    void move(Point next, Direction direction, bool grow);
public:
    const std::list<BodyPiece>& body() const noexcept { return body_; }
    Point head() const noexcept { return body_.front().position; }
    Point tail() const noexcept { return body_.back().position; }
    std::size_t size() const noexcept { return body_.size(); }
    Direction direction() const noexcept { return direction_; }
};
