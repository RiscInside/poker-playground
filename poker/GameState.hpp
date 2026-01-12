#pragma once

#include <array>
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

  StreetActions() = default;
  StreetActions(bool allin_, const std::vector<double> &donk_,
                const std::vector<double> &bet_,
                const std::vector<double> &raise_)
      : allin(allin_), donk(donk_), bet(bet_), raise(raise_) {}

  ~StreetActions() = default;
};

struct ActionsConfig {
  StreetActions flop;
  StreetActions turn;
  StreetActions river;

  ActionsConfig() = default;
  ActionsConfig(const StreetActions &flop_, const StreetActions &turn_,
                const StreetActions &river_)
      : flop(flop_), turn(turn_), river(river_) {}

  ~ActionsConfig() = default;
};

struct StateInfo {
  Street street;
  CardSet board;
  double pot;
  double stacks[2]; // effective stacks of both players
  double toCall;
  PokerPlayer toAct;

  StateInfo(Street street_, CardSet board_, double pot_,
            std::array<double, 2> stacks_, double toCall_, PokerPlayer toAct_)
      : street(street_), board(board_), pot(pot_),
        stacks{stacks_[0], stacks_[1]}, toCall(toCall_), toAct(toAct_) {}

  ~StateInfo() = default;
};

struct RakeConfig {
  float rake = 0.0f;
  float rakeCap = 0.0f;
  bool isRakeEnabled() const { return rake > 0.0f; }
  RakeConfig() = default;
  RakeConfig(float rake_, float rakeCap_) : rake(rake_), rakeCap(rakeCap_) {}
  ~RakeConfig() = default;
};

struct StartConfig {
  StateInfo initialState;
  Range opRange;
  Range ipRange;
  RakeConfig rakeConfig;

  StartConfig() = default;
  StartConfig(const StateInfo &initialState_, const Range &opRange_,
              const Range &ipRange_)
      : initialState(initialState_), opRange(opRange_), ipRange(ipRange_) {}
  StartConfig(const StateInfo &initialState_, const Range &opRange_,
              const Range &ipRange_, const RakeConfig &rakeConfig_)
      : initialState(initialState_), opRange(opRange_), ipRange(ipRange_),
        rakeConfig(rakeConfig_) {}

  ~StartConfig() = default;
};

StateInfo progressState(const StateInfo &state, int actionIdx,
                        const ActionsConfig &cfg);

StateInfo nextStreet(const StateInfo &state, const Card &nextCard);

std::vector<int> getActionIndices(const StateInfo &state,
                                  const ActionsConfig &cfg);
} // namespace poker
