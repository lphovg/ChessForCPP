#pragma once
#include <cstddef>
#include <iostream>
#include <string>
#include <utility>

#include "BoardScreen.hpp"
#include "Errors.hpp"
#include "Game.hpp"
#include "Move.hpp"
#include "Save.hpp"
#include "Terminal.hpp"

class Console {
 private:
  Terminal term_;
  Game game_;
  bool has_game_ = false;

  static bool ReadInput(std::string& s) {
    if (!std::getline(std::cin, s)) return false;
    int first = -1, last = -1;
    for (int i = 0; i < (int)s.size(); i++) {
      if (s[i] != ' ' && s[i] != '\t' && s[i] != '\r') {
        if (first == -1) first = i;
        last = i;
      }
    }
    if (first == -1) {
      s = "";
    } else {
      s = s.substr(first, last - first + 1);
    }
    return true;
  }

  static bool Yes() {
    std::string a;
    return ReadInput(a) && (a == "y" || a == "Y");
  }

  bool ConfirmReplace() const {
    if (!has_game_) return true;
    if (game_.GetResult() != Result::kPlaying) return true;
    if (game_.GetHistory().empty()) return true;
    std::cout << "Заменить текущую партию? [y/N]: ";
    return Yes();
  }

  bool ChooseBot(BotKind& bot_kind) const {
    term_.Clear();
    std::cout << "1. StockfishAtHome\n2. BlunderMaster\n0. Назад\nВыбор бота: ";
    std::string cmd;
    while (ReadInput(cmd) && cmd != "0") {
      if (cmd == "1") {
        bot_kind = BotKind::kStockfishAtHome;
        return true;
      }
      if (cmd == "2") {
        bot_kind = BotKind::kBlunderMaster;
        return true;
      }
      std::cout << "Введите 1, 2 или 0: ";
    }
    return false;
  }

  bool ChooseSide(Mode& mode) const {
    term_.Clear();
    std::cout << "1. За белых\n2. За чёрных\n0. Назад\nВыбор: ";
    std::string cmd;
    while (ReadInput(cmd) && cmd != "0") {
      if (cmd == "1") {
        mode = Mode::kWhiteVsBot;
        return true;
      }
      if (cmd == "2") {
        mode = Mode::kBlackVsBot;
        return true;
      }
      std::cout << "Введите 1, 2 или 0: ";
    }
    return false;
  }

  bool Help() const {
    term_.Clear();
    std::cout << "Ход: e2e4 или e2 e4 (латиница).\n"
                 "Рокировка: e1g1 / e1c1 (белые), e8g8 / e8c8 (чёрные).\n"
                 "Превращение: e7e8q (q/r/b/n).\n"
                 "Команды: save, menu, help, prev, next, resign, agree.\n"
                 "\nНажмите Enter для возврата: ";
    std::string s;
    return ReadInput(s);
  }

  std::string MakeMove(const std::string& line) {
    if (game_.GetResult() != Result::kPlaying) {
      return "Партия уже закончилась.";
    }

    Move m;
    try {
      ReadMove(line, m);
    } catch (const ParseError& e) {
      return e.what();
    }

    const Piece* p = game_.GetBoard().At(m.from);
    if (m.promotion == Kind::kEmpty && p != nullptr &&
        p->GetKind() == Kind::kPawn) {
      Move test = m;
      test.promotion = Kind::kQueen;
      if (game_.GetBoard().IsLegal(test)) {
        return "Укажите фигуру для превращения: q, r, b или n.";
      }
    }

    try {
      game_.Play(m);
    } catch (const ChessError& e) {
      return e.what();
    }
    return "";
  }

  bool PlayGame() {
    std::size_t page = LastPage(game_);
    std::string msg;
    std::string input;

    while (true) {
      if (game_.IsBotTurn()) {
        Show(term_, game_, page, msg);
        try {
          game_.PlayBot();
        } catch (const ChessError& e) {
          std::cout << "Ошибка бота: " << e.what() << "\n";
          return false;
        }
        page = LastPage(game_);
        msg = "Ход бота " + MoveToStr(game_.GetHistory().back());
      }

      Show(term_, game_, page, msg);
      if (!ReadInput(input)) return false;
      msg.clear();

      if (input == "menu") {
        return true;
      } else if (input == "save") {
        try {
          SaveGame(game_);
          msg = "Сохранено в chess.save.";
        } catch (const ChessError& e) {
          msg = e.what();
        }
      } else if (input == "help") {
        if (!Help()) return false;
      } else if (input == "prev") {
        if (page > 0) page--;
      } else if (input == "next") {
        if (page < LastPage(game_)) page++;
      } else if (input == "resign") {
        try {
          game_.Resign();
        } catch (const ChessError& e) {
          msg = e.what();
        }
      } else if (input == "agree") {
        if (game_.GetMode() != Mode::kTwoPlayers) {
          msg = "Соглашение о ничьей доступно только в игре вдвоём.";
        } else {
          std::cout << "Соперник согласен на ничью? [y/N]: ";
          if (Yes()) {
            try {
              game_.AgreeDraw();
            } catch (const ChessError& e) {
              msg = e.what();
            }
          }
        }
      } else {
        msg = MakeMove(input);
        if (msg.empty()) page = LastPage(game_);
      }
    }
  }

 public:
  void Run() {
    std::string msg;
    while (true) {
      term_.Clear();
      std::cout << "1. Играть вдвоём\n"
                   "2. Играть против бота\n"
                   "3. Загрузить сохранение\n"
                   "4. Продолжить текущую партию\n"
                   "5. Как играть\n"
                   "0. Выход\n";
      if (!msg.empty()) std::cout << '\n' << msg << '\n';
      std::cout << "\nВыбор: ";

      std::string cmd;
      if (!ReadInput(cmd) || cmd == "0") return;
      msg.clear();

      if (cmd == "1" || cmd == "2") {
        Mode mode = Mode::kTwoPlayers;
        BotKind bot_kind = BotKind::kStockfishAtHome;
        if (cmd == "2" && (!ChooseBot(bot_kind) || !ChooseSide(mode))) {
          continue;
        }
        if (!ConfirmReplace()) {
          continue;
        }
        game_ = Game(mode, bot_kind);
        has_game_ = true;
      } else if (cmd == "3") {
        Game loaded;
        try {
          LoadGame(loaded);
        } catch (const ChessError& e) {
          msg = e.what();
          continue;
        }
        if (!ConfirmReplace()) continue;
        game_ = std::move(loaded);
        has_game_ = true;
      } else if (cmd == "4") {
        if (!has_game_) {
          msg = "Сначала создайте или загрузите партию.";
          continue;
        }
      } else if (cmd == "5") {
        if (!Help()) return;
        continue;
      } else {
        msg = "Выберите пункт от 0 до 5.";
        continue;
      }

      if (!PlayGame()) return;
    }
  }
};