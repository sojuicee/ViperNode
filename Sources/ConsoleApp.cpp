#include "ConsoleApp.h"
#include "Game.h"
#include "Terminal.h"
#include <algorithm>
#include <chrono>
#include <csignal>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;
using Ms = std::chrono::milliseconds;
volatile std::sig_atomic_t interrupted = 0;
#ifndef _WIN32
void onSignal(int) {
  interrupted = 1;
}

// Restore previous handlers on scope exit, just as Terminal restores settings.
class SignalGuard {
  using Handler = void (*)(int);
  Handler oldInt_;
  Handler oldTerm_;
  Handler oldHup_;
  Handler oldTstp_;

public:
  SignalGuard()
      : oldInt_(std::signal(SIGINT, onSignal)), oldTerm_(std::signal(SIGTERM, onSignal)),
        oldHup_(std::signal(SIGHUP, onSignal)), oldTstp_(std::signal(SIGTSTP, onSignal)) {
  }
  ~SignalGuard() {
    if (oldInt_ != SIG_ERR)
      std::signal(SIGINT, oldInt_);
    if (oldTerm_ != SIG_ERR)
      std::signal(SIGTERM, oldTerm_);
    if (oldHup_ != SIG_ERR)
      std::signal(SIGHUP, oldHup_);
    if (oldTstp_ != SIG_ERR)
      std::signal(SIGTSTP, oldTstp_);
  }
};
#endif

std::string menu(int selection, int high) {
  std::ostringstream out;
  out << "\x1b[1;36mVIPERNODE v1.4.1\x1b[0m\x1b[K\n\x1b[K\n";
  const char *options[]{"Start game", "Leaderboard", "Exit"};
  for (int i = 0; i < 3; ++i)
    out << (selection == i ? "> " : "  ") << options[i] << "\x1b[K\n";
  out << "\x1b[K\nSession high score: " << high << "\x1b[K\n"
      << "W/S or arrows | Enter to select | Q quit\x1b[K\n"
      << "Based on ConsoleSnake by SmartBoy-BR\x1b[K\n";
  return out.str();
}
std::string leaderboardFrame(const Leaderboard &board) {
  std::ostringstream out;
  out << "\x1b[1;36mSESSION LEADERBOARD\x1b[0m\x1b[K\n";
  if (board.size() == 0)
    out << "No completed ranked rounds yet.\x1b[K\n";
  for (std::size_t i = 0; i < board.size(); ++i)
    out << i + 1 << ". " << board[i] << " points\x1b[K\n";
  out << "Enter: menu | Q: quit\x1b[K\n";
  return out.str();
}
std::string gameFrame(const Game &game) {
  const auto &grid = game.grid();
  std::vector<std::string> cells(static_cast<std::size_t>(grid.height()),
                                 std::string(static_cast<std::size_t>(grid.width()), ' '));
  for (const auto &piece : game.snake().body())
    cells[static_cast<std::size_t>(piece.position.Y())]
         [static_cast<std::size_t>(piece.position.X())] = 'o';
  const auto head = game.snake().head();
  cells[static_cast<std::size_t>(head.Y())][static_cast<std::size_t>(head.X())] = '@';
  if (const auto &food = game.food(); food && food->visible())
    cells[static_cast<std::size_t>(food->position.Y())]
         [static_cast<std::size_t>(food->position.X())] = '*';
  auto border = std::string(static_cast<std::size_t>(grid.width()), '-');
  if (game.portalsEnabled())
    border[static_cast<std::size_t>(grid.portalX())] = 'O';
  std::ostringstream out;
  out << "\x1b[1;36mVIPERNODE\x1b[0m\x1b[K\n"
      << "Score " << game.score() << " | Best " << game.highScore() << " | Level " << game.level()
      << (game.practice() ? " | Practice" : "") << "\x1b[K\n"
      << '+' << border << "+\x1b[K\n";
  for (const auto &row : cells) {
    out << '|';
    for (const char c : row) {
      switch (c) {
      case '@':
        out << "\x1b[1;36m@\x1b[0m";
        break;
      case 'o':
        out << "\x1b[32mo\x1b[0m";
        break;
      case '*':
        out << "\x1b[1;33m*\x1b[0m";
        break;
      default:
        out << c;
        break;
      }
    }
    out << "|\x1b[K\n";
  }
  out << '+' << border << "+\x1b[K\n";
  if (game.status() == GameStatus::GameOver || game.status() == GameStatus::Won) {
    if (game.status() == GameStatus::Won)
      out << "\x1b[1;32mYOU WIN!\x1b[0m";
    else
      out << "\x1b[1;31mGAME OVER\x1b[0m: "
          << (game.collision() == Collision::Wall ? "wall" : "self collision");
    out << "\x1b[K\nU undo | R replay | Enter menu | Q quit\x1b[K\n";
  } else {
    out << (game.status() == GameStatus::Paused ? "PAUSED" : "WASD/arrows move | P pause | Q quit")
        << "\x1b[K\n";
    out << "R restart | U undo (" << game.undoCount() << ") | " << game.tickIntervalMs() << "ms";
    if (game.food())
      out << " | Food " << (game.food()->remainingMs + 999LL) / 1000 << 's';
    out << "\x1b[K\n";
  }
  return out.str();
}
} // namespace

int runConsoleApp() {
  interrupted = 0;
#ifndef _WIN32
  SignalGuard signals;
#endif
  Terminal terminal;
  auto [columns, rows] = terminal.size();
  if (columns < 48 || rows < 14)
    throw std::runtime_error("Resize terminal to at least 48 columns by 14 rows and try again.");
  GameConfig config;
  config.width = std::min(config.width, columns - 2);
  config.height = std::min(config.height, rows - 7);
  Game game(config);
  bool inMenu = true, showingLeaderboard = false, dirty = true, quit = false;
  int selection = 0;
  auto next = Clock::now() + Ms(game.tickIntervalMs());
  while (!interrupted && !quit) {
    if (dirty) {
      terminal.draw(showingLeaderboard ? leaderboardFrame(game.leaderboard())
                    : inMenu           ? menu(selection, game.highScore())
                                       : gameFrame(game));
      dirty = false;
    }
    const bool playing = !inMenu && game.status() == GameStatus::Playing;
    const auto remaining = std::chrono::ceil<Ms>(next - Clock::now()).count();
    const int timeout = playing ? static_cast<int>(std::clamp(remaining, decltype(remaining){0},
                                                              decltype(remaining){100}))
                                : 100;
    for (const auto key : terminal.readKeys(timeout)) {
      if (key == Key::Quit || key == Key::End) {
        quit = true;
        break;
      }
      if (showingLeaderboard) {
        if (key == Key::Enter) {
          showingLeaderboard = false;
          dirty = true;
          break;
        }
        continue;
      }
      if (inMenu) {
        if (key == Key::Up) {
          selection = (selection + 2) % 3;
          dirty = true;
        } else if (key == Key::Down) {
          selection = (selection + 1) % 3;
          dirty = true;
        } else if (key == Key::Enter) {
          if (selection == 2) {
            quit = true;
            break;
          }
          if (selection == 1) {
            showingLeaderboard = true;
            dirty = true;
            break;
          }
          game.reset();
          inMenu = false;
          dirty = true;
          next = Clock::now() + Ms(game.tickIntervalMs());
          break;
        }
        continue;
      }
      if (key == Key::Undo) {
        if (game.undo()) {
          dirty = true;
          next = Clock::now() + Ms(game.tickIntervalMs());
        }
        continue;
      }
      if (key == Key::Restart) {
        game.reset();
        dirty = true;
        next = Clock::now() + Ms(game.tickIntervalMs());
        break;
      }
      if (game.status() == GameStatus::GameOver || game.status() == GameStatus::Won) {
        if (key == Key::Enter) {
          game.finishRound();
          inMenu = true;
          selection = 0;
          dirty = true;
          break;
        }
        continue;
      }
      if (key == Key::Pause) {
        game.togglePause();
        dirty = true;
        next = Clock::now() + Ms(game.tickIntervalMs());
        continue;
      }
      switch (key) {
      case Key::Up:
        game.queueDirection(Direction::Up);
        break;
      case Key::Down:
        game.queueDirection(Direction::Down);
        break;
      case Key::Left:
        game.queueDirection(Direction::Left);
        break;
      case Key::Right:
        game.queueDirection(Direction::Right);
        break;
      default:
        break;
      }
    }
    if (!quit && !interrupted && !inMenu && game.status() == GameStatus::Playing &&
        Clock::now() >= next) {
      game.step();
      dirty = true;
      // Never run a burst of queued movement after a long stall.
      next += Ms(game.tickIntervalMs());
      if (next <= Clock::now())
        next = Clock::now() + Ms(game.tickIntervalMs());
    }
  }
  return 0;
}
