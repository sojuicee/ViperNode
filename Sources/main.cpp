#include "ConsoleApp.h"
#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    if (argc > 1) {
        if (argc == 2 && std::string_view(argv[1]) == "--help") {
            std::cout << "ConsoleSnake 1.1\nRun in an interactive terminal.\nWASD/arrows: move | P/space: pause | R: restart | Q: quit\n";
            return 0;
        }
        std::cerr << "Unknown argument. Use --help.\n";
        return 1;
    }
    try { return runConsoleApp(); }
    catch (const std::exception& error) { std::cerr << "ConsoleSnake: " << error.what() << '\n'; return 1; }
}
