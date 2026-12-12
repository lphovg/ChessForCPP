#pragma once
#include <cstdlib>
#include <memory>
#include <utility>
#include <vector>

#include "Move.hpp"
#include "Piece.hpp"

class Board {
 private:
  std::unique_ptr<Piece> sqrs_[8][8];
  Color cur_color_ = Color::kWhite;
  bool castle_[4] = {true, true, true, true};
  Square enpassant_;

  static int Step(int a, int b) {
    if (a < b) return 1;
    if (a > b) return -1;
    return 0;
  }

  static int HomeRow(Color c) {
    if (c == Color::kWhite) {
      return 0;
    }
    return 7;
  }

  static int CastleIndex(Color c, bool direct) {
    int ans = 0;
    if (c == Color::kBlack) {
      ans += 2;
    }
    if (direct == true) {
      ++ans;
    }
    return ans;
  }

  bool CheckPromotion(const Move& m, Kind kind) const {
    if (kind == Kind::kPawn && m.to.row == HomeRow(OpositeColor(cur_color_))) {
      return m.promotion == Kind::kQueen || m.promotion == Kind::kRook ||
             m.promotion == Kind::kBishop || m.promotion == Kind::kKnight;
    }
    return m.promotion == Kind::kEmpty;
  }

  bool CheckClearPath(Square from, Square to) const {
    int dif_row = Step(from.row, to.row);
    int dif_col = Step(from.col, to.col);
    Square sq{from.row + dif_row, from.col + dif_col};
    while (!(sq == to)) {
      if (At(sq) != nullptr) {
        return false;
      }
      sq.row += dif_row;
      sq.col += dif_col;
    }
    return true;
  }

  bool IsAttacked(Square sq, Color bw) const {
    for (int r = 0; r < 8; ++r) {
      for (int c = 0; c < 8; ++c) {
        Square from{r, c};
        const Piece* p = At(from);
        if (p == nullptr || p->GetColor() != bw) continue;
        if (!p->Attacks(from, sq)) continue;
        if (p->NeedsClearPath() && !CheckClearPath(from, sq)) continue;
        return true;
      }
    }
    return false;
  }

  template <class Evaluate>
  auto EvaluateAfterMove(const Move& move, Evaluate evaluate) const {
    Board next = *this;
    next.Play(move);
    return evaluate(next);
  }

  bool CheckCastle(const Move& m) const {
    const int hrow = HomeRow(cur_color_);
    if (!(m.from == Square{hrow, 4})) return false;
    if (m.to.row != hrow) return false;
    if (m.to.col != 2 && m.to.col != 6) return false;

    bool right = (m.to.col == 6);
    Square rook{hrow, right ? 7 : 0};
    const Piece* p = At(rook);
    if (!castle_[CastleIndex(cur_color_, right)]) return false;
    if (p == nullptr || p->GetKind() != Kind::kRook) return false;
    if (p->GetColor() != cur_color_) return false;
    if (!CheckClearPath(m.from, rook)) return false;
    if (InCheck(cur_color_)) return false;

    const Square middle{hrow, right ? 5 : 3};
    return EvaluateAfterMove({m.from, middle}, [this](const Board& next) {
      return !next.InCheck(cur_color_);
    });
  }

  void LoseCastle(Square sq) {
    for (int i = 0; i < 2; ++i) {
      Color color;
      if (i == 0) {
        color = Color::kWhite;
      } else {
        color = Color::kBlack;
      }
      if (sq == Square{HomeRow(color), 0}) {
        castle_[CastleIndex(color, false)] = false;
      } else if (sq == Square{HomeRow(color), 7}) {
        castle_[CastleIndex(color, true)] = false;
      }
    }
  }

 public:
  Board() {
    Kind back[8] = {Kind::kRook, Kind::kKnight, Kind::kBishop, Kind::kQueen,
                    Kind::kKing, Kind::kBishop, Kind::kKnight, Kind::kRook};
    for (int c = 0; c < 8; ++c) {
      sqrs_[0][c] = MakePiece(back[c], Color::kWhite);
      sqrs_[1][c] = std::make_unique<Pawn>(Color::kWhite);
      sqrs_[6][c] = std::make_unique<Pawn>(Color::kBlack);
      sqrs_[7][c] = MakePiece(back[c], Color::kBlack);
    }
  }

  Board(const Board& other) {
    cur_color_ = other.cur_color_;
    enpassant_ = other.enpassant_;
    for (int r = 0; r < 8; ++r) {
      for (int c = 0; c < 8; ++c) {
        const Piece* p = other.sqrs_[r][c].get();
        if (p != nullptr) {
          sqrs_[r][c] = MakePiece(p->GetKind(), p->GetColor());
        }
      }
    }
    for (int i = 0; i < 4; ++i) {
      castle_[i] = other.castle_[i];
    }
  }

  Board& operator=(const Board& other) {
    if (this != &other) {
      Board tmp(other);
      *this = std::move(tmp);
    }
    return *this;
  }

  Board(Board&&) noexcept = default;
  Board& operator=(Board&&) noexcept = default;
  ~Board() = default;

  const Piece* At(Square sq) const {
    if (!sq.InBoard()) return nullptr;
    return sqrs_[sq.row][sq.col].get();
  }

  Color GetCurColor() const { return cur_color_; }

  bool InCheck(Color color) const {
    for (int r = 0; r < 8; ++r) {
      for (int c = 0; c < 8; ++c) {
        const Piece* p = At({r, c});
        if (p != nullptr && p->GetKind() == Kind::kKing &&
            p->GetColor() == color) {
          return IsAttacked({r, c}, OpositeColor(color));
        }
      }
    }
    return false;
  }

  bool IsLegal(const Move& m) const {
    if (!m.from.InBoard() || !m.to.InBoard() || m.from == m.to) return false;

    const Piece* ptr_from = At(m.from);
    const Piece* ptr_to = At(m.to);
    if (ptr_from == nullptr || ptr_from->GetColor() != cur_color_) return false;
    if (ptr_to != nullptr && ptr_to->GetColor() == cur_color_) return false;

    if (!CheckPromotion(m, ptr_from->GetKind())) return false;

    if (ptr_from->GetKind() == Kind::kKing &&
        std::abs(m.to.col - m.from.col) == 2) {
      if (!CheckCastle(m)) return false;
    } else {
      bool capture = ptr_to != nullptr ||
                     (ptr_from->GetKind() == Kind::kPawn && m.to == enpassant_);
      if (!ptr_from->CanMove(m.from, m.to, capture)) return false;
      if (ptr_from->NeedsClearPath() && !CheckClearPath(m.from, m.to))
        return false;
    }

    return EvaluateAfterMove(m, [this](const Board& next) {
      return !next.InCheck(cur_color_);
    });
  }

  bool GivesMate(const Move& legal_move) const {
    return EvaluateAfterMove(legal_move, [](const Board& next) {
      const Color opponent = next.GetCurColor();
      return next.InCheck(opponent) && !next.HasLegalMove();
    });
  }

  std::vector<Move> LegalMoves() const {
    std::vector<Move> moves;
    for (int r = 0; r < 8; ++r) {
      for (int c = 0; c < 8; ++c) {
        const Piece* p = At({r, c});
        if (p == nullptr || p->GetColor() != cur_color_) continue;
        for (int row = 0; row < 8; ++row) {
          for (int col = 0; col < 8; ++col) {
            Move m{{r, c}, {row, col}};
            if (p->GetKind() == Kind::kPawn &&
                row == HomeRow(OpositeColor(cur_color_))) {
              Kind promo[] = {Kind::kQueen, Kind::kRook, Kind::kBishop,
                                Kind::kKnight};
              for (int k = 0; k < 4; k++) {
                m.promotion = promo[k];
                if (IsLegal(m)) moves.push_back(m);
              }
            } else if (IsLegal(m)) {
              moves.push_back(m);
            }
          }
        }
      }
    }
    return moves;
  }

  bool HasLegalMove() const { return !LegalMoves().empty(); }

  Kind CapturedKind(const Move& m) const {
    const Piece* ptr_from = At(m.from);
    const Piece* ptr_to = At(m.to);
    if (ptr_from != nullptr && ptr_from->GetKind() == Kind::kPawn && m.to == enpassant_) {
      ptr_to = At({m.from.row, m.to.col});
    }
    if (ptr_to == nullptr) return Kind::kEmpty;
    return ptr_to->GetKind();
  }

  void Play(const Move& m) {
    std::unique_ptr<Piece>& src = sqrs_[m.from.row][m.from.col];
    std::unique_ptr<Piece>& dst = sqrs_[m.to.row][m.to.col];
    Kind kind = src->GetKind();

    std::unique_ptr<Piece> promo;
    if (m.promotion != Kind::kEmpty) {
      promo = MakePiece(m.promotion, cur_color_);
    }

    if (kind == Kind::kKing) {
      castle_[CastleIndex(cur_color_, false)] = false;
      castle_[CastleIndex(cur_color_, true)] = false;
      if (std::abs(m.to.col - m.from.col) == 2) {
        bool right = (m.to.col == 6);
        auto& row = sqrs_[m.from.row];
        row[right ? 5 : 3] = std::move(row[right ? 7 : 0]);
      }
    }
    LoseCastle(m.from);
    LoseCastle(m.to);

    Square next_enp;
    if (kind == Kind::kPawn) {
      if (m.to == enpassant_) sqrs_[m.from.row][m.to.col].reset();
      if (std::abs(m.to.row - m.from.row) == 2) {
        next_enp = {(m.from.row + m.to.row) / 2, m.from.col};
      }
    }
    enpassant_ = next_enp;
    if (promo != nullptr) src = std::move(promo);
    dst = std::move(src);
    cur_color_ = OpositeColor(cur_color_);
  }
};
