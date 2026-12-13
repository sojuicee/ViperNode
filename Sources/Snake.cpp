#include "Snake.h"

Point directionOffset(Direction d) noexcept {
    switch (d) {
        case Direction::Up: return {0, -1};
        case Direction::Down: return {0, 1};
        case Direction::Left: return {-1, 0};
        case Direction::Right: return {1, 0};
    }
    return {};
}
bool opposite(Direction a, Direction b) noexcept {
    const auto x = directionOffset(a), y = directionOffset(b);
    return x.X() + y.X() == 0 && x.Y() + y.Y() == 0;
}
void Snake::reset(Point head, std::size_t length) {
    body_.clear();
    for (std::size_t i = 0; i < length; ++i)
        body_.push_back({{head.X() - static_cast<int>(i), head.Y()}});
    direction_ = Direction::Right;
}
void Snake::move(Point next, Direction direction, bool grow) {
    if (grow) {
        body_.push_front({next});
    } else {
        // Reuse the old tail node. No traversal or allocation on normal moves.
        body_.back().position = next;
        body_.moveBackToFront();
    }
    direction_ = direction;
}

void Snake::undoMove(Point oldTail, Direction previous, bool grew) noexcept {
    if (grew) body_.pop_front();
    else {
        body_.front().position = oldTail;
        body_.moveFrontToBack();
    }
    direction_ = previous;
}
