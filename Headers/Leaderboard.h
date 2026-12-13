#pragma once
#include <array>
#include <cassert>
#include <cstddef>

// Keep ten best completed scores using an insertion-sort pass on each entry.
class Leaderboard {
    std::array<int, 10> scores_{};
    std::size_t size_ = 0;
public:
    std::size_t size() const noexcept { return size_; }
    int operator[](std::size_t i) const noexcept { assert(i < size_); return scores_[i]; }
    void record(int score) noexcept {
        if (score < 0) return;
        if (size_ == scores_.size() && score <= scores_[size_ - 1]) return;
        if (size_ < scores_.size()) ++size_;
        auto i = size_ - 1;
        while (i > 0 && scores_[i - 1] < score) {
            scores_[i] = scores_[i - 1];
            --i;
        }
        scores_[i] = score;
    }
};
