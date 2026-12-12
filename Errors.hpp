#pragma once
#include <stdexcept>
#include <string>

class ChessError : public std::runtime_error {
 public:
  explicit ChessError(const std::string& msg) : std::runtime_error(msg) {}
};

class ParseError : public ChessError {
 public:
  explicit ParseError(const std::string& msg) : ChessError(msg) {}
};

class MoveError : public ChessError {
 public:
  explicit MoveError(const std::string& msg) : ChessError(msg) {}
};

class SaveError : public ChessError {
 public:
  explicit SaveError(const std::string& msg) : ChessError(msg) {}
};

class BotError : public ChessError {
 public:
  explicit BotError(const std::string& msg) : ChessError(msg) {}
};
