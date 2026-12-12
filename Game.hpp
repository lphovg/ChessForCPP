#pragma once
#include <memory>
#include <utility>

#include "Board.hpp"
#include "Bot.hpp"
#include "Journal.hpp"

enum class Mode { kTwoPlayers, kWhiteVsBot, kBlackVsBot };
enum class BotKind { kStockfishAtHome, kBlunderMaster };

enum class Result { kPlaying, kMate, kStalemate, kAgreement, kResigned };

class Game {
 private:
  Board board_;
  Mode mode_;
  BotKind bot_kind_;
  Journal<Move> history_;
  std::unique_ptr<Bot> bot_;
  Result result_ = Result::kPlaying;

 public:
  explicit Game(Mode mode = Mode::kTwoPlayers,
                BotKind bot_kind = BotKind::kStockfishAtHome)
      : mode_(mode), bot_kind_(bot_kind) {
    if (mode_ == Mode::kTwoPlayers) return;
    if (bot_kind_ == BotKind::kBlunderMaster) {
      bot_ = std::make_unique<BlunderMaster>();
    } else {
      bot_ = std::make_unique<StockfishAtHome>();
    }
  }

  const Board& GetBoard() const { return board_; }
  Mode GetMode() const { return mode_; }
  BotKind GetBotKind() const { return bot_kind_; }
  Result GetResult() const { return result_; }
  const Journal<Move>& GetHistory() const { return history_; }

  bool IsBotTurn() const {
    if (result_ != Result::kPlaying) return false;
    if (mode_ == Mode::kWhiteVsBot && board_.GetCurColor() == Color::kBlack)
      return true;
    if (mode_ == Mode::kBlackVsBot && board_.GetCurColor() == Color::kWhite)
      return true;
    return false;
  }

  void Play(Move m) {
    if (result_ != Result::kPlaying) {
      throw MoveError("Партия уже закончилась.");
    };
    if (!board_.IsLegal(m)) {
      throw MoveError("Недопустимый ход");
    }

    Board next = board_;
    next.Play(m);

    Result res = Result::kPlaying;
    if (!next.HasLegalMove()) {
      if (next.InCheck(next.GetCurColor()))
        res = Result::kMate;
      else
        res = Result::kStalemate;
    }

    history_.Add(std::move(m));
    board_ = std::move(next);
    result_ = res;
  }

  void PlayBot() {
    Move m;
    if (!IsBotTurn()) {
      throw BotError("Сейчас не бот хода");
    }
    if (!bot_->ChooseMove(board_, m)) {
      throw BotError("Бот не нашел ход");
    }
    Play(m);
  }

  void AgreeDraw() {
    if (mode_ != Mode::kTwoPlayers) {
      throw MoveError("Соглашение о ничьей доступно только в игре вдвоём");
    }
    if (result_ != Result::kPlaying) {
      throw MoveError("Партия уже закончилась");
    }
    if (GetHistory().size() < 2) {
      throw MoveError("Слишком рано для ничьей");
    }
    result_ = Result::kAgreement;
  }

  void Resign() {
    if (result_ != Result::kPlaying) {
      throw MoveError("Партия уже закончилась");
    }
    result_ = Result::kResigned;
  }
};
