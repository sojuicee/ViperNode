#include "Terminal.h"
#include <iostream>
#include <vector>
int main() {
  KeyDecoder decoder;
  if (!decoder.feed("\x1b").empty() || !decoder.feed("[").empty() ||
      decoder.feed("A") != std::vector<Key>{Key::Up})
    return 1;
  if (decoder.feed("\x1b[1;5D\x1bOC") != std::vector<Key>{Key::Left, Key::Right})
    return 1;
  if (decoder.feed("wSaD\rP ruUq") !=
      std::vector<Key>{Key::Up, Key::Down, Key::Left, Key::Right, Key::Enter, Key::Pause,
                       Key::Pause, Key::Restart, Key::Undo, Key::Undo, Key::Quit})
    return 1;
  if (decoder.feed("\x1b[99~q") != std::vector<Key>{Key::Quit})
    return 1;
  std::cout << "4 keyboard decoding scenarios passed.\n";
}
