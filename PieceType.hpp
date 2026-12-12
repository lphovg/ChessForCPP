#pragma once

enum class Color { kWhite, kBlack };
enum class Kind { kEmpty, kKing, kQueen, kRook, kBishop, kKnight, kPawn };

Color OpositeColor(Color color) {
  if (color == Color::kWhite) {
    return Color::kBlack;
  }
  return Color::kWhite;
}