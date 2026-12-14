#include "Terminal.h"
#include <algorithm>
#include <stdexcept>
#ifdef _WIN32
#include <array>
#include <limits>
#include <string_view>
#else
#include <cerrno>
#include <cstdio>
#include <iostream>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

std::vector<Key> KeyDecoder::feed(const std::string &bytes) {
  std::vector<Key> keys;
  for (const char c : bytes) {
    if (c == '\x1b') {
      state_ = 1;
      continue;
    }
    if (state_ == 1) {
      state_ = 0;
      if (c == '[' || c == 'O') {
        state_ = 2;
        continue;
      }
    } else if (state_ == 2) {
      // Allow CSI parameters (e.g. modified arrow keys).
      if ((c >= '0' && c <= '9') || c == ';' || c == '?')
        continue;
      state_ = 0;
      switch (c) {
      case 'A':
        keys.push_back(Key::Up);
        break;
      case 'B':
        keys.push_back(Key::Down);
        break;
      case 'C':
        keys.push_back(Key::Right);
        break;
      case 'D':
        keys.push_back(Key::Left);
        break;
      default:
        break;
      }
      continue;
    }
    switch (c) {
    case 'w':
    case 'W':
      keys.push_back(Key::Up);
      break;
    case 's':
    case 'S':
      keys.push_back(Key::Down);
      break;
    case 'a':
    case 'A':
      keys.push_back(Key::Left);
      break;
    case 'd':
    case 'D':
      keys.push_back(Key::Right);
      break;
    case '\r':
    case '\n':
      keys.push_back(Key::Enter);
      break;
    case 'p':
    case 'P':
    case ' ':
      keys.push_back(Key::Pause);
      break;
    case 'q':
    case 'Q':
      keys.push_back(Key::Quit);
      break;
    case 'r':
    case 'R':
      keys.push_back(Key::Restart);
      break;
    case 'u':
    case 'U':
      keys.push_back(Key::Undo);
      break;
    case '\x04':
      keys.push_back(Key::End);
      break;
    default:
      break;
    }
  }
  return keys;
}
#ifdef _WIN32
namespace {
// Console output is ASCII, including the VT escape sequences. Explicit CRLF
// keeps line positioning independent of the C runtime's text-mode translation.
bool writeConsole(HANDLE output, std::string_view text) noexcept {
  if (text.size() > std::numeric_limits<DWORD>::max())
    return false;
  DWORD written = 0;
  return WriteConsoleA(output, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) &&
         written == static_cast<DWORD>(text.size());
}
} // namespace

Terminal::Terminal() {
  input_ = GetStdHandle(STD_INPUT_HANDLE);
  output_ = GetStdHandle(STD_OUTPUT_HANDLE);
  if (!GetConsoleMode(input_, &savedInput_) || !GetConsoleMode(output_, &savedOutput_))
    throw std::runtime_error(
        "Run ViperNode in an interactive Windows terminal (PowerShell or Command Prompt).");
  const DWORD outputMode = savedOutput_ | ENABLE_PROCESSED_OUTPUT |
                           ENABLE_VIRTUAL_TERMINAL_PROCESSING | ENABLE_WRAP_AT_EOL_OUTPUT;
  if (!SetConsoleMode(output_, outputMode))
    throw std::runtime_error(
        "This console does not support VT output. Use Windows 10/11 with an updated terminal.");
  // Read native key events, not line-buffered text. Disable Quick Edit so
  // selecting text cannot freeze the game's input loop. Ctrl+C is a key event.
  const DWORD inputMode = (savedInput_ | ENABLE_EXTENDED_FLAGS) &
                          ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_PROCESSED_INPUT |
                            ENABLE_QUICK_EDIT_MODE | ENABLE_VIRTUAL_TERMINAL_INPUT);
  if (!SetConsoleMode(input_, inputMode)) {
    SetConsoleMode(output_, savedOutput_);
    throw std::runtime_error("Cannot configure Windows console input.");
  }
  if (!writeConsole(output_, "\x1b[?1049h\x1b[?25l\x1b[2J\x1b[H")) {
    writeConsole(output_, "\x1b[0m\x1b[?25h\x1b[?1049l");
    SetConsoleMode(input_, savedInput_);
    SetConsoleMode(output_, savedOutput_);
    throw std::runtime_error("Cannot initialize Windows console output.");
  }
  active_ = true;
}

Terminal::~Terminal() {
  if (active_) {
    writeConsole(output_, "\x1b[0m\x1b[?25h\x1b[?1049l");
    SetConsoleMode(input_, savedInput_);
    SetConsoleMode(output_, savedOutput_);
  }
}

std::pair<int, int> Terminal::size() const noexcept {
  CONSOLE_SCREEN_BUFFER_INFO info{};
  if (GetConsoleScreenBufferInfo(output_, &info)) {
    return {info.srWindow.Right - info.srWindow.Left + 1,
            info.srWindow.Bottom - info.srWindow.Top + 1};
  }
  return {80, 24};
}

std::vector<Key> Terminal::readKeys(int timeoutMs) {
  const DWORD ready = WaitForSingleObject(input_, static_cast<DWORD>(std::max(0, timeoutMs)));
  if (ready == WAIT_TIMEOUT)
    return {};
  if (ready != WAIT_OBJECT_0)
    throw std::runtime_error("Windows console input wait failed.");
  std::array<INPUT_RECORD, 64> events{};
  DWORD count = 0;
  if (!ReadConsoleInputW(input_, events.data(), static_cast<DWORD>(events.size()), &count))
    throw std::runtime_error("Windows console input read failed.");
  std::vector<Key> keys;
  for (DWORD i = 0; i < count; ++i) {
    const auto &event = events[i];
    if (event.EventType != KEY_EVENT || !event.Event.KeyEvent.bKeyDown)
      continue;
    const auto &key = event.Event.KeyEvent;
    switch (key.wVirtualKeyCode) {
    case VK_UP:
      keys.push_back(Key::Up);
      continue;
    case VK_DOWN:
      keys.push_back(Key::Down);
      continue;
    case VK_LEFT:
      keys.push_back(Key::Left);
      continue;
    case VK_RIGHT:
      keys.push_back(Key::Right);
      continue;
    case VK_RETURN:
      keys.push_back(Key::Enter);
      continue;
    default:
      break;
    }
    const auto c = key.uChar.UnicodeChar;
    if (c == 3 || (key.wVirtualKeyCode == 'C' &&
                   (key.dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)))) {
      keys.push_back(Key::End);
    } else if (c >= 32 && c <= 126) {
      auto decoded = decoder_.feed(std::string(1, static_cast<char>(c)));
      keys.insert(keys.end(), decoded.begin(), decoded.end());
    }
  }
  return keys;
}

void Terminal::draw(const std::string &frame) const {
  std::string output = "\x1b[H";
  output.reserve(frame.size() + 64);
  for (char c : frame) {
    if (c == '\n')
      output += '\r';
    output += c;
  }
  output += "\x1b[J";
  if (!writeConsole(output_, output))
    throw std::runtime_error("Windows console output failed.");
}
#else
Terminal::Terminal() {
  if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO))
    throw std::runtime_error("Run ViperNode in an interactive terminal.");
  if (tcgetattr(STDIN_FILENO, &saved_) != 0)
    throw std::runtime_error("Cannot read terminal settings");
  auto raw = saved_;
  raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
  raw.c_cc[VMIN] = 0;
  raw.c_cc[VTIME] = 0;
  if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0)
    throw std::runtime_error("Cannot configure terminal");
  active_ = true;
  std::cout << "\x1b[?1049h\x1b[?25l\x1b[2J\x1b[H" << std::flush;
}
Terminal::~Terminal() {
  if (active_) {
    // Discard queued gameplay input and avoid Darwin's PENDIN flag when
    // switching back to canonical mode. Retry if a signal interrupts cleanup.
    int result;
    do {
      result = tcsetattr(STDIN_FILENO, TCSAFLUSH, &saved_);
    } while (result == -1 && errno == EINTR);
    if (result == -1) {
      // Best-effort immediate restoration if draining the terminal fails.
      do {
        result = tcsetattr(STDIN_FILENO, TCSANOW, &saved_);
      } while (result == -1 && errno == EINTR);
      if (result == -1)
        std::perror("ViperNode: cannot restore terminal settings");
    }
    std::cout << "\x1b[0m\x1b[?25h\x1b[?1049l" << std::flush;
  }
}
std::pair<int, int> Terminal::size() const noexcept {
  winsize ws{};
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col && ws.ws_row)
    return {ws.ws_col, ws.ws_row};
  return {80, 24};
}
std::vector<Key> Terminal::readKeys(int timeoutMs) {
  pollfd fd{STDIN_FILENO, POLLIN, 0};
  const int ready = poll(&fd, 1, timeoutMs);
  if (ready < 0) {
    if (errno == EINTR)
      return {};
    throw std::runtime_error("Terminal polling failed");
  }
  if (ready == 0)
    return {};
  if (fd.revents & (POLLHUP | POLLERR | POLLNVAL))
    return {Key::End};
  if (!(fd.revents & POLLIN))
    return {};
  char buffer[256];
  const auto n = read(STDIN_FILENO, buffer, sizeof(buffer));
  if (n < 0) {
    if (errno == EINTR || errno == EAGAIN)
      return {};
    throw std::runtime_error("Terminal input failed");
  }
  if (n == 0)
    return {};
  return decoder_.feed(std::string(buffer, static_cast<std::size_t>(n)));
}
void Terminal::draw(const std::string &frame) const {
  // One buffered frame, with line clearing to avoid stale content.
  std::cout << "\x1b[H" << frame << "\x1b[J" << std::flush;
}

#endif
