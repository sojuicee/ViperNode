#pragma once
#include <cstdint>

// Single engine instance per WebAssembly module. Return 1 for success,
// 0 for a rejected operation, -1 for an exception. Copy strings immediately.
extern "C" {
int vn_init(std::uint32_t seed) noexcept;
int vn_reset() noexcept;
int vn_turn(int direction) noexcept; // 0 up, 1 down, 2 left, 3 right
int vn_step() noexcept;
int vn_pause() noexcept;
int vn_undo() noexcept;
int vn_finish() noexcept;
int vn_auto(int enabled) noexcept;
int vn_restore_score(int score) noexcept;
int vn_clear_scores() noexcept;
const char *vn_state() noexcept;
const char *vn_error() noexcept;
}
