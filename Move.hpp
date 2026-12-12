#pragma once
#include <string>

#include "PieceType.hpp"
#include "Errors.hpp"

struct Square {
  int row = -1;
  int col = -1;

  bool InBoard() const { return row >= 0 && row < 8 && col >= 0 && col < 8; }

  bool operator==(Square sq) const { return row == sq.row && col == sq.col; }
};

struct Move {
  Square from;
  Square to;
  Kind promotion = Kind::kEmpty;
};

char PieceLetter(Kind k) {
  const char s[] = ".kqrbnp";
  return s[static_cast<int>(k)];
}

std::string SquareToStr(Square sq) {
  std::string s;
  s += static_cast<char>('a' + sq.col);
  s += static_cast<char>('1' + sq.row);
  return s;
}

void ReadMove(const std::string& line, Move& mv) {
  std::string s;
  for (size_t i = 0; i < line.size(); ++i) {
    char ch = line[i];
    if (ch == ' ') {
      continue;
    }
    if (ch >= 'A' && ch <= 'Z') {
      ch = ch - 'A' + 'a';
    }
    s += ch;
  }
  if (s.size() != 4 && s.size() != 5) {
    throw ParseError("Нужен ход формата e2e4");
  }
  Move m;
  m.from.row = s[1] - '1';
  m.from.col = s[0] - 'a';
  m.to.row = s[3] - '1';
  m.to.col = s[2] - 'a';
  if (!m.from.InBoard() || !m.to.InBoard()) {
    throw ParseError("Клетка вне доски");
  }
  if (s.size() == 5) {
    if (s[4] == 'q') {
      m.promotion = Kind::kQueen;
    } else if (s[4] == 'r') {
      m.promotion = Kind::kRook;
    } else if (s[4] == 'b') {
      m.promotion = Kind::kBishop;
    } else if (s[4] == 'n') {
      m.promotion = Kind::kKnight;
    } else {
      throw ParseError("Неправильная фигура для превращения");
    }
  }
  mv = m;
}

std::string MoveToStr(const Move& m) {
  std::string s = SquareToStr(m.from) + SquareToStr(m.to);
  if (m.promotion != Kind::kEmpty) {
    s += PieceLetter(m.promotion);
  }
  return s;
}
