#pragma once

#include <functional>
#include <games/ExtensiveGame.hpp>
#include <poker/Card.hpp>
#include <poker/Range.hpp>
#include <vector>

namespace poker {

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

struct StateInfo {
  Street street;
  CardSet board;
  float pot;
  float stacks[2]; // effective stacks of both players
  float toCall;
  PokerPlayer toAct;
};

struct StartConfig {
  StateInfo initialState;
  Range opRange;
  Range ipRange;
};

std::vector<int> getActionIndices(const StateInfo &state,
                                  const ActionsConfig &cfg);
} // namespace poker