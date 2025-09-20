#pragma once
#include "Card.hpp"
#include "ExtensiveGame.hpp"
#include "GameState.hpp"
#include <map>

namespace poker {

struct Range {
  // Each unique hand (unordered pair of cards) maps to a probability
  std::map<Combo, games::Probability> handProbabilities;

  // Adds or updates a hand with its probability
  void setHandProbability(const Combo &hand, games::Probability prob) {
    handProbabilities[hand] = prob;
  }

  // Gets the probability for a hand, returns 0 if not present
  games::Probability getHandProbability(const Combo &hand) const {
    auto it = handProbabilities.find(hand);
    if (it != handProbabilities.end()) {
      return it->second;
    }
    return 0.0;
  }
};

} // namespace poker