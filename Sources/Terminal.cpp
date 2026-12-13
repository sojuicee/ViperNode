#include "Terminal.h"
#include <cerrno>
#include <iostream>
#include <poll.h>
#include <stdexcept>
#include <sys/ioctl.h>
#include <unistd.h>

std::vector<Key> KeyDecoder::feed(const std::string& bytes) {
    std::vector<Key> keys;
    for (const char c : bytes) {
        if (c == '\x1b') { state_ = 1; continue; }
        if (state_ == 1) {
            state_ = 0;
            if (c == '[' || c == 'O') { state_ = 2; continue; }
        } else if (state_ == 2) {
            // Allow CSI parameters (e.g. modified arrow keys).
            if ((c >= '0' && c <= '9') || c == ';' || c == '?') continue;
            state_ = 0;
            switch (c) {
                case 'A': keys.push_back(Key::Up); break;
                case 'B': keys.push_back(Key::Down); break;
                case 'C': keys.push_back(Key::Right); break;
                case 'D': keys.push_back(Key::Left); break;
                default: break;
            }
            continue;
        }
        switch (c) {
            case 'w': case 'W': keys.push_back(Key::Up); break;
            case 's': case 'S': keys.push_back(Key::Down); break;
            case 'a': case 'A': keys.push_back(Key::Left); break;
            case 'd': case 'D': keys.push_back(Key::Right); break;
            case '\r': case '\n': keys.push_back(Key::Enter); break;
            case 'p': case 'P': case ' ': keys.push_back(Key::Pause); break;
            case 'q': case 'Q': keys.push_back(Key::Quit); break;
            case 'r': case 'R': keys.push_back(Key::Restart); break;
            case '\x04': keys.push_back(Key::End); break;
            default: break;
        }
    }
    return keys;
}
Terminal::Terminal() {
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO))
        throw std::runtime_error("Run ConsoleSnake in an interactive terminal.");
    if (tcgetattr(STDIN_FILENO, &saved_) != 0) throw std::runtime_error("Cannot read terminal settings");
    auto raw = saved_;
    raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0) throw std::runtime_error("Cannot configure terminal");
    active_ = true;
    std::cout << "\x1b[?1049h\x1b[?25l\x1b[2J\x1b[H" << std::flush;
}
Terminal::~Terminal() {
    if (active_) {
        tcsetattr(STDIN_FILENO, TCSANOW, &saved_);
        std::cout << "\x1b[0m\x1b[?25h\x1b[?1049l" << std::flush;
    }
}
std::pair<int,int> Terminal::size() const noexcept {
    winsize ws{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col && ws.ws_row)
        return {ws.ws_col, ws.ws_row};
    return {80, 24};
}
std::vector<Key> Terminal::readKeys(int timeoutMs) {
    pollfd fd{STDIN_FILENO, POLLIN, 0};
    const int ready = poll(&fd, 1, timeoutMs);
    if (ready < 0) {
        if (errno == EINTR) return {};
        throw std::runtime_error("Terminal polling failed");
    }
    if (ready == 0) return {};
    if (fd.revents & (POLLHUP | POLLERR | POLLNVAL)) return {Key::End};
    if (!(fd.revents & POLLIN)) return {};
    char buffer[256];
    const auto n = read(STDIN_FILENO, buffer, sizeof(buffer));
    if (n < 0) {
        if (errno == EINTR || errno == EAGAIN) return {};
        throw std::runtime_error("Terminal input failed");
    }
    if (n == 0) return {};
    return decoder_.feed(std::string(buffer, static_cast<std::size_t>(n)));
}
void Terminal::draw(const std::string& frame) const {
    // One buffered frame, with line clearing to avoid stale content.
    std::cout << "\x1b[H" << frame << "\x1b[J" << std::flush;
}
