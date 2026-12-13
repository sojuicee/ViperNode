#pragma once

class Point {
  int x_ = 0;
  int y_ = 0;

public:
  constexpr Point() noexcept = default;
  constexpr Point(int x, int y) noexcept : x_(x), y_(y) {
  }
  constexpr int X() const noexcept {
    return x_;
  }
  constexpr int Y() const noexcept {
    return y_;
  }
  constexpr Point operator+(Point p) const noexcept {
    return {x_ + p.x_, y_ + p.y_};
  }
  constexpr bool operator==(Point p) const noexcept {
    return x_ == p.x_ && y_ == p.y_;
  }
  constexpr bool operator!=(Point p) const noexcept {
    return !(*this == p);
  }
};
