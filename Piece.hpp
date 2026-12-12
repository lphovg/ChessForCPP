#pragma once
#include <cstdlib>
#include <memory>

#include "Move.hpp"
#include "PieceType.hpp"

class Piece {
 private:
  Color color_;
  Kind kind_;

 protected:
  Piece(Color c, Kind k) : color_(c), kind_(k) {}

 public:
  virtual ~Piece() = default;

  Kind GetKind() const { return kind_; }
  Color GetColor() const { return color_; }

  virtual bool CanMove(Square from, Square to, bool capture) const = 0;

  virtual bool Attacks(Square from, Square to) const {
    return CanMove(from, to, false);
  }

  virtual bool NeedsClearPath() const { return false; }
};

class Pawn : public Piece {
 public:
  explicit Pawn(Color c) : Piece(c, Kind::kPawn) {}

  bool Attacks(Square from, Square to) const override {
    int dif_row = to.row - from.row;
    int dif_col = std::abs(to.col - from.col);
    int direct = (GetColor() == Color::kWhite ? 1 : -1);
    return dif_col == 1 && dif_row == direct;
  }

  bool CanMove(Square from, Square to, bool capture) const override {
    if (capture) return Attacks(from, to);
    if (from.col != to.col) return false;
    int direct = (GetColor() == Color::kWhite ? 1 : -1);
    int start = (GetColor() == Color::kWhite ? 1 : 6);
    int dif_row = to.row - from.row;
    if (dif_row == direct) return true;
    if (from.row == start && dif_row == 2 * direct) return true;
    return false;
  }

  bool NeedsClearPath() const override { return true; }
};

class Rook : public Piece {
 public:
  explicit Rook(Color c) : Piece(c, Kind::kRook) {}

  bool CanMove(Square from, Square to, bool fict) const override {
    if (from == to) return false;
    return from.row == to.row || from.col == to.col;
  }

  bool NeedsClearPath() const override { return true; }
};

class Knight : public Piece {
 public:
  explicit Knight(Color c) : Piece(c, Kind::kKnight) {}

  bool CanMove(Square from, Square to, bool fict) const override {
    int dif_row = std::abs(to.row - from.row);
    int dif_col = std::abs(to.col - from.col);
    return (dif_row == 1 && dif_col == 2) || (dif_row == 2 && dif_col == 1);
  }
};

class Bishop : public Piece {
 public:
  explicit Bishop(Color c) : Piece(c, Kind::kBishop) {}

  bool CanMove(Square from, Square to, bool fict) const override {
    int dif_row = std::abs(to.row - from.row);
    int dif_col = std::abs(to.col - from.col);
    return dif_row != 0 && dif_row == dif_col;
  }

  bool NeedsClearPath() const override { return true; }
};

class Queen : public Piece {
 public:
  explicit Queen(Color c) : Piece(c, Kind::kQueen) {}

  bool CanMove(Square from, Square to, bool fict) const override {
    if (from == to) return false;
    int dif_row = std::abs(to.row - from.row);
    int dif_col = std::abs(to.col - from.col);
    return dif_row == 0 || dif_col == 0 || dif_row == dif_col;
  }

  bool NeedsClearPath() const override { return true; }
};

class King : public Piece {
 public:
  explicit King(Color c) : Piece(c, Kind::kKing) {}

  bool CanMove(Square from, Square to, bool fict) const override {
    if (from == to) return false;
    int dif_row = std::abs(to.row - from.row);
    int dif_col = std::abs(to.col - from.col);
    return dif_row <= 1 && dif_col <= 1;
  }
};

std::unique_ptr<Piece> MakePiece(Kind k, Color c) {
  if (k == Kind::kPawn) return std::make_unique<Pawn>(c);
  if (k == Kind::kRook) return std::make_unique<Rook>(c);
  if (k == Kind::kKnight) return std::make_unique<Knight>(c);
  if (k == Kind::kBishop) return std::make_unique<Bishop>(c);
  if (k == Kind::kQueen) return std::make_unique<Queen>(c);
  if (k == Kind::kKing) return std::make_unique<King>(c);
  return nullptr;
}
