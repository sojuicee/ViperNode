#pragma once
#include "BodyPiece.h"
#include "DoublyLinkedList.h"
#include <cstddef>

enum class Direction { Up, Down, Left, Right };
Point directionOffset(Direction direction) noexcept;
bool opposite(Direction a, Direction b) noexcept;

class Snake {
  friend class Game;
  DoublyLinkedList<BodyPiece> body_; // Head at front, tail at back.
  Direction direction_ = Direction::Right;
  Snake() = default;
  void reset(Point head, std::size_t length);
  void move(Point next, Direction direction, bool grow);
  void undoMove(Point oldTail, Direction previous, bool grew) noexcept;

public:
  const DoublyLinkedList<BodyPiece> &body() const noexcept {
    return body_;
  }
  Point head() const noexcept {
    return body_.front().position;
  }
  Point tail() const noexcept {
    return body_.back().position;
  }
  std::size_t size() const noexcept {
    return body_.size();
  }
  Direction direction() const noexcept {
    return direction_;
  }
};
