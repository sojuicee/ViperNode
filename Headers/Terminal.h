#pragma once
#include <string>
#include <termios.h>
#include <utility>
#include <vector>

enum class Key { Up, Down, Left, Right, Enter, Pause, Quit, Restart, End };

// Stateful decoder handles ANSI arrow sequences split across reads.
class KeyDecoder {
    int state_ = 0;
public:
    std::vector<Key> feed(const std::string& bytes);
};
class Terminal {
    termios saved_{};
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
