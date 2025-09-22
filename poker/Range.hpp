#pragma once
#include <algorithm>
#include <cmath>
#include <games/ExtensiveGame.hpp>
#include <map>
#include <optional>
#include <poker/Card.hpp>
#include <poker/GameState.hpp>
#include <unordered_map>
#include <utility>
#include <vector>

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

struct ComboPairHash {
  std::size_t operator()(const std::pair<Combo, Combo> &p) const noexcept {
    std::size_t h1 = std::hash<Combo>{}(p.first);
    std::size_t h2 = std::hash<Combo>{}(p.second);
    // standard hash-combine
    return h1 ^ (h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2));
  }
};

inline bool shareCard(const Combo &a, const Combo &b);
std::vector<Combo> allCombosExcluding(const CardSet &exclude);
std::unordered_map<std::pair<Combo, Combo>, games::Probability, ComboPairHash>
computeJointProbabilities(const CardSet &board, const Range &rangeA,
                          const Range &rangeB);

} // namespace poker