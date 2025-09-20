#pragma once

#include <functional>

namespace poker {

struct Combo {
  Combo(Card c1, Card c2) {
    if (c1 > c2) {
      first = c1;
      second = c2;
    } else {
      first = c2;
      second = c1;
    }
  }

  Card1 first;
  Card2 second;

  bool operator==(const Combo &other) const {
    return first == other.first && second == other.second;
  }
};

} // namespace poker

namespace std {
template <> struct hash<poker::Combo> {
  std::size_t operator()(const poker::Combo &h) const {
    std::size_t h1 = std::hash<decltype(h.first)>{}(h.first);
    std::size_t h2 = std::hash<decltype(h.second)>{}(h.second);
    // Combine hashes
    std::size_t seed = h1;
    seed ^= h2 + 0x9e3779b9 + (seed << 6) + (seed >> 2);
    return seed;
  }
};
} // namespace std