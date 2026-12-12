#include <cstdlib>
#include <ctime>
#include <exception>
#include <iostream>

#include "Board.hpp"
#include "BoardScreen.hpp"
#include "Bot.hpp"
#include "Console.hpp"
#include "Game.hpp"
#include "Journal.hpp"
#include "Move.hpp"
#include "Piece.hpp"
#include "PieceType.hpp"
#include "Save.hpp"
#include "Terminal.hpp"

int main() {
  std::srand(static_cast<unsigned>(std::time(nullptr)));
  try {
    Console console;
    console.Run();
  } catch (const std::exception& error) {
    std::cerr << "Ошибка: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
