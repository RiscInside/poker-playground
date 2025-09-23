#pragma once

#include <functional>
#include <games/ExtensiveGame.hpp>
#include <poker/Card.hpp>
#include <poker/Range.hpp>
#include <vector>

namespace poker {

enum class Street : uint8_t { Flop = 0, Turn = 1, River = 2 };
enum class PokerPlayer : uint8_t { OP = 0, IP = 1, Chance = 2, Terminal = 3 };

struct StreetActions {
  bool allin = true;

  // actions sorted in increasing order of size
  std::vector<double> donk; // donk bet fractions
  std::vector<double> bet;  // standard bet fractions
  std::vector<double>
      raise; // raise pot fractions, call will be index 2 but not included here

  ~StreetActions() = default;
};

struct ActionsConfig {
  StreetActions flop;
  StreetActions turn;
  StreetActions river;

  ~ActionsConfig() = default;
};

struct StateInfo {
  Street street;
  CardSet board;
  double pot;
  double stacks[2]; // effective stacks of both players
  double toCall;
  bool isPrevAllin{false};
  PokerPlayer toAct;

  ~StateInfo() = default;
};

struct StartConfig {
  StateInfo initialState;
  Range opRange;
  Range ipRange;

  ~StartConfig() = default;
};

StateInfo progressState(const StateInfo &state, int actionIdx,
                        const ActionsConfig &cfg);

StateInfo nextStreet(const StateInfo &state, const Card &nextCard);

std::vector<int> getActionIndices(const StateInfo &state,
                                  const ActionsConfig &cfg);
} // namespace poker