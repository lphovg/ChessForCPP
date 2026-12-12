#pragma once
#include <windows.h>

#include <iostream>

class Terminal final {
 private:
  bool ansi = false;
  HANDLE out = INVALID_HANDLE_VALUE;
  DWORD old_mode = 0;
  UINT old_cp = 0;

 public:
  Terminal() {
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (GetConsoleMode(out, &old_mode)) {
      old_cp = GetConsoleOutputCP();
      SetConsoleOutputCP(CP_UTF8);
      ansi = SetConsoleMode(out, old_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
  }

  ~Terminal() {
    if (old_cp != 0) {
      SetConsoleOutputCP(old_cp);
      SetConsoleMode(out, old_mode);
    }
  }

  Terminal(const Terminal&) = delete;
  Terminal& operator=(const Terminal&) = delete;
  Terminal(Terminal&&) = delete;
  Terminal& operator=(Terminal&&) = delete;

  void Clear() const {
    if (ansi) std::cout << "\x1b[2J\x1b[H";
  }

  bool Ansi() const { return ansi; }
};
