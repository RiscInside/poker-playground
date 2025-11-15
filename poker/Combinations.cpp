#pragma once

#include <cassert>
#include <cstdint>
#include <extern/SKPokerEval-develop/src/SevenEval.h>
#include <poker/Combinations.hpp>
#include <stdexcept>
#include <vector>

namespace poker {
int evaluateHighCard(const Combo &combo, const CardSet &board) {
  return static_cast<int>(combo.first.rank());
}

uint8_t toSevenEvalInt(const Card &c) {
  // Convert your Rank/Suit into the 0..51 encoding that SevenEval expects.
  uint8_t rankIndex =
      12 - static_cast<uint8_t>(c.rank());            // 12 = Two ... 0 = Ace
  uint8_t suitIndex = static_cast<uint8_t>(c.suit()); // 0 ... 3
  return rankIndex * 4 + suitIndex;
}

unsigned int evaluateWithSevenEval(const Combo &combo, const CardSet &board) {
  std::vector<Card> boardCards = board.toVector();
  assert(boardCards.size() == 5 && "Board has to have 5 cards");
  uint8_t cards[7];
  cards[0] = toSevenEvalInt(combo.first);
  cards[1] = toSevenEvalInt(combo.second);
  for (size_t i = 0; i < boardCards.size(); ++i) {
    cards[2 + i] = toSevenEvalInt(boardCards[i]);
  }
  return SevenEval::GetRank(cards[0], cards[1], cards[2], cards[3], cards[4],
                            cards[5], cards[6]);
}
} // namespace poker
