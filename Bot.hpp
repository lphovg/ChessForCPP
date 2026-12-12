#pragma once
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <vector>

#include "Board.hpp"

class Bot {
 public:
  virtual ~Bot() = default;
  virtual bool ChooseMove(const Board& board, Move& move) = 0;
};

inline int PieceValue(Kind kind) {
  if (kind == Kind::kPawn) return 1;
  if (kind == Kind::kKnight || kind == Kind::kBishop) return 3;
  if (kind == Kind::kRook) return 5;
  if (kind == Kind::kQueen) return 9;
  return 0;
}

struct ScoredMove {
  Move move;
  bool mate;
  int material;
};

template <class Compare>
bool ChooseByScore(const Board& board, Compare compare, Move& chosen) {
  const std::vector<Move> moves = board.LegalMoves();
  if (moves.empty()) {
    return false;
  }
  std::vector<ScoredMove> scored;
  for (const Move& move : moves) {
    const int material =
        10 * PieceValue(board.CapturedKind(move)) + PieceValue(move.promotion);
    scored.push_back({move, board.GivesMate(move), material});
  }
  const auto best =
      std::max_element(scored.begin(), scored.end(),
                       [&](const ScoredMove& a, const ScoredMove& b) {
                         if (a.mate != b.mate) return !a.mate;
                         return compare(a.material, b.material);
                       });
  const auto has_best_score = [&](const ScoredMove& candidate) {
    return candidate.mate == best->mate && candidate.material == best->material;
  };
  const auto count =
      std::count_if(scored.begin(), scored.end(), has_best_score);
  auto pick = std::rand() % count;
  for (const ScoredMove& candidate : scored) {
    if (!has_best_score(candidate)) {
      continue;
    }
    if (pick == 0) {
      chosen = candidate.move;
      return true;
    }
    --pick;
  }
  return false;
}

// https://drive.google.com/file/d/18FlpgTHR2hHSR-A6wcRmfWjGFuG0gbJK/view?usp=drivesdk
class StockfishAtHome : public Bot {
 public:
  bool ChooseMove(const Board& board, Move& move) override {
    return ChooseByScore(board, std::less<>{}, move);
  }
};

class BlunderMaster : public Bot {
 public:
  bool ChooseMove(const Board& board, Move& move) override {
    return ChooseByScore(board, std::greater<>{}, move);
  }
};
