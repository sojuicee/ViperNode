#include "Terminal.h"
#include <array>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
void require(bool result, const char *message) {
  if (!result)
    throw std::runtime_error(message);
}

INPUT_RECORD key(WORD code, wchar_t character = 0, bool down = true, DWORD modifiers = 0) {
  INPUT_RECORD record{};
  record.EventType = KEY_EVENT;
  record.Event.KeyEvent.bKeyDown = down ? TRUE : FALSE;
  record.Event.KeyEvent.wRepeatCount = 1;
  record.Event.KeyEvent.wVirtualKeyCode = code;
  record.Event.KeyEvent.uChar.UnicodeChar = character;
  record.Event.KeyEvent.dwControlKeyState = modifiers;
  return record;
}

class PrivateConsole {
public:
  HANDLE input = INVALID_HANDLE_VALUE;
  HANDLE output = INVALID_HANDLE_VALUE;
  bool available = false;
  PrivateConsole() {
    // Never change the modes of the shell or CI runner's own console.
    FreeConsole();
    if (!AllocConsole())
      return;
    input = CreateFileW(L"CONIN$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                        nullptr, OPEN_EXISTING, 0, nullptr);
    output = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE,
                         FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    available = input != INVALID_HANDLE_VALUE && output != INVALID_HANDLE_VALUE &&
                SetStdHandle(STD_INPUT_HANDLE, input) && SetStdHandle(STD_OUTPUT_HANDLE, output);
  }
  ~PrivateConsole() {
    if (input != INVALID_HANDLE_VALUE)
      CloseHandle(input);
    if (output != INVALID_HANDLE_VALUE)
      CloseHandle(output);
    FreeConsole();
  }
};
} // namespace

int main() {
  PrivateConsole console;
  if (!console.available) {
    std::cerr << "Skipped: no private Windows console available.\n";
    return 77;
  }
  try {
    DWORD inputBefore = 0, outputBefore = 0;
    require(GetConsoleMode(console.input, &inputBefore) != 0, "Read initial input mode");
    require(GetConsoleMode(console.output, &outputBefore) != 0, "Read initial output mode");
    {
      Terminal terminal;
      const auto [width, height] = terminal.size();
      require(width > 0 && height > 0, "Console dimensions");
      DWORD inputMode = 0, outputMode = 0;
      require(GetConsoleMode(console.input, &inputMode) != 0, "Read configured input mode");
      require((inputMode & (ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_PROCESSED_INPUT |
                            ENABLE_QUICK_EDIT_MODE)) == 0,
              "Raw input mode");
      require(GetConsoleMode(console.output, &outputMode) != 0, "Read configured output mode");
      require((outputMode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0, "VT output mode");
      require(FlushConsoleInputBuffer(console.input) != 0, "Flush console input");
      terminal.draw("ViperNode test\nSecond line\n");
      std::array<INPUT_RECORD, 16> events{key(VK_UP),
                                          key(VK_DOWN),
                                          key(VK_LEFT),
                                          key(VK_RIGHT),
                                          key(VK_RETURN, L'\r'),
                                          key('W', L'w'),
                                          key('A', L'A'),
                                          key('S', L's'),
                                          key('D', L'd'),
                                          key('P', L'p'),
                                          key(VK_SPACE, L' '),
                                          key('R', L'R'),
                                          key('U', L'u'),
                                          key('Q', L'q', false),
                                          key('Q', L'q'),
                                          key('C', 3, true, LEFT_CTRL_PRESSED)};
      DWORD written = 0;
      require(WriteConsoleInputW(console.input, events.data(), static_cast<DWORD>(events.size()),
                                 &written) != 0 &&
                  written == static_cast<DWORD>(events.size()),
              "Inject key events");
      const std::vector<Key> expected{Key::Up,    Key::Down,    Key::Left, Key::Right, Key::Enter,
                                      Key::Up,    Key::Left,    Key::Down, Key::Right, Key::Pause,
                                      Key::Pause, Key::Restart, Key::Undo, Key::Quit,  Key::End};
      std::vector<Key> actual;
      for (int i = 0; i < 10 && actual.size() < expected.size(); ++i) {
        const auto keys = terminal.readKeys(100);
        actual.insert(actual.end(), keys.begin(), keys.end());
      }
      require(actual == expected, "Native key mapping, key-up filtering and Ctrl+C");
      require(FlushConsoleInputBuffer(console.input) != 0, "Flush console input again");
      require(terminal.readKeys(10).empty(), "Input timeout");
    }
    DWORD inputAfter = 0, outputAfter = 0;
    require(GetConsoleMode(console.input, &inputAfter) != 0 && inputAfter == inputBefore,
            "Restore input mode");
    require(GetConsoleMode(console.output, &outputAfter) != 0 && outputAfter == outputBefore,
            "Restore output mode");
    std::cerr << "Windows native console tests passed.\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
