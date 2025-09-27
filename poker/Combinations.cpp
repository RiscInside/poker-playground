#pragma once

#include <cstdint>
#include <poker/Combinations.hpp>
#include <stdexcept>
#include <vector>

namespace poker {
int evaluateHighCard(const Combo &combo, const CardSet &board) {
  return static_cast<int>(combo.first.rank());
}
} // namespace poker
