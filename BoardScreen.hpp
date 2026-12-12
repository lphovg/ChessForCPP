#pragma once
#include <iostream>
#include <string>

#include "Game.hpp"
#include "Terminal.hpp"

const size_t PAGE = 8;

size_t LastPage(const Game& g) {
  const auto page_count = g.GetHistory().PageCount(2 * PAGE);
  return page_count == 0 ? 0 : page_count - 1;
}

const std::string ColorToStr(Color c) {
  return c == Color::kWhite ? "белые" : "чёрные";
}

void Print(const Game& g) {
  const Board& b = g.GetBoard();
  const std::string winner = ColorToStr(OpositeColor(b.GetCurColor()));
  const Result res = g.GetResult();

  if (res == Result::kPlaying) {
    std::cout << "Ходят " << ColorToStr(b.GetCurColor());
    if (b.InCheck(b.GetCurColor())) std::cout << ". Шах!";
  } else if (res == Result::kMate) {
    std::cout << "Мат. Победили " << winner << '.';
  } else if (res == Result::kStalemate) {
    std::cout << "Пат. Ничья.";
  } else if (res == Result::kAgreement) {
    std::cout << "Ничья по соглашению.";
  } else if (res == Result::kResigned) {
    std::cout << "Игрок сдался. Победили " << winner << '.';
  }
  std::cout << "\n\n";
}

void PrintSquare(const Terminal& t, const Piece* p, bool light) {
  Kind k;
  if (p == nullptr) {
    k = Kind::kEmpty;
  } else {
    k = p->GetKind();
  }
  bool white = (p == nullptr) || p->GetColor() == Color::kWhite;
  int idx = static_cast<int>(k);

  const char* black_sym[] = {"·", "♔", "♕", "♖", "♗", "♘", "♙"};
  const char* white_sym[] = {"·", "♚", "♛", "♜", "♝", "♞", "♙"};

  if (!t.Ansi()) {
    if (k == Kind::kPawn && !white)
      std::cout << " ♙*";
    else {
      const std::string s = white ? black_sym[idx] : white_sym[idx];
      std::cout << ' ' << s << ' ';
    }
    return;
  }

  const std::string board_color =
      light ? "\x1b[48;2;128;128;128m" : "\x1b[48;2;110;110;110m";
  const std::string piece_color =
      white ? "\x1b[38;2;255;255;255m" : "\x1b[38;2;16;16;16m";
  std::cout << board_color << piece_color << ' ' << white_sym[idx] << ' '
            << "\x1b[0m";
}

void PrintHistory(const Game& g, const size_t turn) {
  const auto& history = g.GetHistory();
  const std::size_t first = turn * 2;
  const auto white = history.TryGet(first);
  if (white != history.end()) {
    std::cout << turn + 1 << ". " << MoveToStr(*white);
    const auto black = history.TryGet(first + 1);
    if (black != history.end()) {
      std::cout << "  " << MoveToStr(*black);
    }
  } else if (turn == 0) {
    std::cout << "Ходов пока нет";
  }
}

void Show(const Terminal& t, const Game& g, const size_t page,
          const std::string& msg) {
  t.Clear();
  Print(g);

  bool flip = g.GetMode() == Mode::kBlackVsBot;
  std::cout << "   +------------------------+     Журнал " << page + 1 << '/'
            << LastPage(g) + 1 << '\n';

  for (int i = 0; i < 8; i++) {
    int r = flip ? i : 7 - i;
    std::cout << ' ' << r + 1 << " |";
    for (int j = 0; j < 8; j++) {
      int c = flip ? 7 - j : j;
      PrintSquare(t, g.GetBoard().At({r, c}), (r + c) % 2 != 0);
    }
    std::cout << "|     ";
    PrintHistory(g, page * PAGE + i);
    std::cout << '\n';
  }

  std::cout << "   +------------------------+\n    ";
  for (int i = 0; i < 8; i++) {
    std::cout << ' ' << static_cast<char>((flip ? 'h' - i : 'a' + i)) << ' ';
  }
  std::cout << "\n\n";

  if (g.IsBotTurn()) {
    std::cout << "Бот выбирает ход...\n";
    return;
  }
  if (g.GetResult() == Result::kPlaying) {
    std::cout << "e2e4  resign";
    if (g.GetMode() == Mode::kTwoPlayers && g.GetHistory().size() >= 2) {
      std::cout << "  agree";
    }
    std::cout << '\n';
  }
  std::cout << "save  menu  help";
  if (LastPage(g) > 0) std::cout << "  prev  next";
  if (!msg.empty()) std::cout << '\n' << msg;
  std::cout << "\n> ";
}
