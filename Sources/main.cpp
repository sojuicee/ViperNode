#include "ConsoleApp.h"
#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char **argv) {
  if (argc > 1) {
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
      std::cout << "ViperNode 1.4.2\nRun in an interactive terminal.\nWASD/arrows: move | P/space: "
                   "pause | R: restart | U: undo | Q: quit\nBased on ConsoleSnake by "
                   "SmartBoy-BR\nhttps://github.com/SmartBoy-BR/ConsoleSnake\n";
      return 0;
    }
    std::cerr << "Unknown argument. Use --help.\n";
    return 1;
  }
  try {
    return runConsoleApp();
  } catch (const std::exception &error) {
    std::cerr << "ViperNode: " << error.what() << '\n';
    return 1;
  }
}
