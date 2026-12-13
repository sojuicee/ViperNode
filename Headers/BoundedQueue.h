#pragma once
#include <array>
#include <cassert>
#include <cstddef>
#include <type_traits>

// FIFO circular buffer. A full queue rejects new entries.
template<class T, std::size_t Capacity>
class BoundedQueue {
    static_assert(Capacity > 0 && std::is_trivially_copyable_v<T>);
    std::array<T, Capacity> data_{};
    std::size_t head_ = 0;
    std::size_t size_ = 0;
public:
    bool empty() const noexcept { return size_ == 0; }
    std::size_t size() const noexcept { return size_; }
    bool push(T value) noexcept {
        if (size_ == Capacity) return false;
        data_[(head_ + size_) % Capacity] = value;
        ++size_;
        return true;
    }
    T back() const noexcept { assert(!empty()); return data_[(head_ + size_ - 1) % Capacity]; }
    T pop() noexcept {
        assert(!empty());
        const auto value = data_[head_];
        head_ = (head_ + 1) % Capacity;
        --size_;
        return value;
    }
    void clear() noexcept { head_ = size_ = 0; }
};
