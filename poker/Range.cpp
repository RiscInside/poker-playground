#pragma once

#include <poker/Range.hpp>

namespace poker {
inline bool shareCard(const Combo &a, const Combo &b) {
  return a.first == b.first || a.first == b.second || a.second == b.first ||
         a.second == b.second;
}

/// Generate all 2-card combos from FULL deck excluding cards in `exclude`
std::vector<Combo> allCombosExcluding(const CardSet &exclude) {
  std::vector<Card> deck = CardSet::FULL().toVector();
  std::vector<Card> avail;
  avail.reserve(deck.size());
  for (const Card &c : deck)
    if ((exclude.raw & (1ull << c.raw)) == 0)
      avail.push_back(c);

  std::vector<Combo> combos;
  for (std::size_t i = 0; i < avail.size(); ++i) {
    for (std::size_t j = i + 1; j < avail.size(); ++j) {
      combos.emplace_back(avail[i], avail[j]);
    }
  }
  return combos;
}

std::unordered_map<std::pair<Combo, Combo>, games::Probability, ComboPairHash>
computeJointProbabilities(const CardSet &board, const Range &rangeA,
                          const Range &rangeB) {
  std::vector<Combo> combos = allCombosExcluding(board);

  struct Item {
    Combo combo;
    games::Probability weight;
  };
  std::vector<Item> validA, validB;
  for (const Combo &c : combos) {
    games::Probability p = rangeA.getHandProbability(c);
    if (p > 0.0)
      validA.push_back({c, p});
  }
  for (const Combo &c : combos) {
    games::Probability p = rangeB.getHandProbability(c);
    if (p > 0.0)
      validB.push_back({c, p});
  }

  std::unordered_map<std::pair<Combo, Combo>, games::Probability, ComboPairHash>
      joint;
  games::Probability totalWeight = 0.0;

  for (const auto &a : validA) {
    for (const auto &b : validB) {
      if (!shareCard(a.combo, b.combo)) {
        games::Probability w = a.weight * b.weight;
        if (w > 0.0) {
          joint[{a.combo, b.combo}] = w;
          totalWeight += w;
        }
      }
    }
  }

  if (totalWeight > 0.0) {
    for (auto &kv : joint) {
      kv.second /= totalWeight;
    }
  }

  return joint;
}
} // namespace poker