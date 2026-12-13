#pragma once
#include "Point.h"

struct Food {
    static constexpr int PointsPerFood = 50;
    Point position;
    int remainingMs;
    // Blink visually in the final three seconds, but remain edible.
    bool visible() const noexcept {
        return remainingMs > 3000 || (remainingMs / 250) % 2 == 0;
    }
};
