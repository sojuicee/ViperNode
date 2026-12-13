#pragma once
#include <array>
#include <cassert>
#include <cstddef>
#include <type_traits>

// LIFO history. When full, overwrite only the oldest record.
template<class T, std::size_t Capacity>
class BoundedStack {
    static_assert(Capacity > 0 && std::is_trivially_copyable_v<T>);
    std::array<T, Capacity> data_{};
    std::size_t next_ = 0;
    std::size_t size_ = 0;
public:
    bool empty() const noexcept { return size_ == 0; }
    std::size_t size() const noexcept { return size_; }
    void push(const T& value) noexcept {
        data_[next_] = value;
        next_ = (next_ + 1) % Capacity;
        if (size_ < Capacity) ++size_;
    }
    T pop() noexcept {
        assert(!empty());
        next_ = (next_ + Capacity - 1) % Capacity;
        --size_;
        return data_[next_];
    }
    void clear() noexcept { next_ = size_ = 0; }
};
