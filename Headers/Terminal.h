#pragma once
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <termios.h>
#endif
#include <utility>
#include <vector>

enum class Key { Up, Down, Left, Right, Enter, Pause, Quit, Restart, Undo, End };

// Stateful decoder handles ANSI arrow sequences split across reads.
class KeyDecoder {
    int state_ = 0;
public:
    std::vector<Key> feed(const std::string& bytes);
};
class Terminal {
#ifdef _WIN32
    HANDLE input_ = INVALID_HANDLE_VALUE;
    HANDLE output_ = INVALID_HANDLE_VALUE;
    DWORD savedInput_ = 0;
    DWORD savedOutput_ = 0;
#else
    termios saved_{};
#endif
    bool active_ = false;
    KeyDecoder decoder_;
public:
    Terminal();
    ~Terminal();
    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;
    std::pair<int,int> size() const noexcept;
    std::vector<Key> readKeys(int timeoutMs);
    void draw(const std::string& frame) const;
};
