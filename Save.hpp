#pragma once
#include <windows.h>

#include <cstdio>
#include <fstream>
#include <string>

#include "Errors.hpp"
#include "Game.hpp"

const char SAVE[] = "chess.save";

class Temp {
 public:
  Temp() { name = "chess.save.tmp"; }
  ~Temp() { std::remove(name.c_str()); }
  Temp(const Temp&) = delete;
  Temp& operator=(const Temp&) = delete;
  std::string name;
};

bool ReadLine(std::istream& in, std::string& str) {
  if (!std::getline(in, str)) {
    return false;
  }
  return true;
}

void SaveGame(const Game& g) {
  Temp tmp;
  std::ofstream out(tmp.name);

  if (!out) {
    throw SaveError("Не удалось открыть файл для записи");
  };

  const Mode mode = g.GetMode();
  if (mode == Mode::kWhiteVsBot) {
    out << "white";
  } else if (mode == Mode::kBlackVsBot) {
    out << "black";
  } else {
    out << "local";
  }
  if (mode != Mode::kTwoPlayers) {
    out << (g.GetBotKind() == BotKind::kBlunderMaster
                ? " BlunderMaster"
                : " StockfishAtHome");
  }
  out << '\n';
  for (const Move& m : g.GetHistory()) {
    out << "move " << MoveToStr(m) << '\n';
  }
  Result r = g.GetResult();
  if (r == Result::kResigned) {
    out << "resign\n";
  } else if (r == Result::kAgreement) {
    out << "agree\n";
  } else {
    out << "end\n";
  }

  out.close();
  if (!out) {
    throw SaveError("Не удалось записать файл сохранения");
  };
  if (MoveFileExA(tmp.name.c_str(), SAVE, MOVEFILE_REPLACE_EXISTING) == 0) {
    throw SaveError("Не удалось заменить chess.save");
  }
}

void LoadGame(Game& g) {
  std::ifstream in(SAVE);
  if (!in) {
    throw SaveError("Не удалось открыть chess.save");
  }

  std::string line;
  if (!ReadLine(in, line)) {
    throw SaveError("Обрезанное сохранение");
  }

  const auto separator = line.find(' ');
  const std::string mode_name = line.substr(0, separator);
  Mode mode = Mode::kTwoPlayers;
  if (mode_name == "white") {
    mode = Mode::kWhiteVsBot;
  } else if (mode_name == "black") {
    mode = Mode::kBlackVsBot;
  } else if (mode_name != "local") {
    throw SaveError("Неизвестный режим в сохранении");
  }

  BotKind bot_kind = BotKind::kStockfishAtHome;
  if (separator != std::string::npos) {
    const std::string bot_name = line.substr(separator + 1);
    if (bot_name == "BlunderMaster") {
      bot_kind = BotKind::kBlunderMaster;
    } else if (bot_name != "StockfishAtHome") {
      throw SaveError("Неизвестный тип бота в сохранении");
    }
  }

  Game loaded(mode, bot_kind);
  while (ReadLine(in, line) && line.compare(0, 5, "move ") == 0) {
    Move m;
    try {
      ReadMove(line.substr(5), m);
    } catch (const ChessError&) {
      throw SaveError("Неверный ход в сохранении: " + line.substr(5));
    }
    try {
      loaded.Play(m);
    } catch (const ChessError&) {
      throw SaveError("Неверный ход в сохранении: " + line.substr(5));
    }
  }

  g = std::move(loaded);
}