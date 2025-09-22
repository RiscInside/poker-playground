#pragma once

#include <functional>
#include <games/ExtensiveGame.hpp>
#include <poker/Card.hpp>
#include <poker/Range.hpp>
#include <vector>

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

  Combo() {}

  Card first;
  Card second;

  bool operator==(const Combo &other) const {
    return first == other.first && second == other.second;
  }
};

enum class Street : uint8_t { Flop = 0, Turn = 1, River = 2 };
enum class PokerPlayer : uint8_t { OP = 0, IP = 1, Chance = 2 };

struct StreetActions {
  bool allin = true;

  // actions sorted in increasing order of size
  std::vector<float> donk;  // donk bet fractions
  std::vector<float> bet;   // standard bet fractions
  std::vector<float> raise; // raise pot fractions
};

struct ActionsConfig {
  StreetActions flop;
  StreetActions turn;
  StreetActions river;
};

struct StartConfig {
  StateInfo initialState;
  Range opRange;
  Range ipRange;
};

struct StateInfo {
  Street street;
  CardSet board;
  float pot;
  float stacks[2]; // effective stacks of both players
  float toCall;
  PokerPlayer toAct;
};

std::vector<int> getActionIndices(const StateInfo &state,
                                  const ActionsConfig &cfg);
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