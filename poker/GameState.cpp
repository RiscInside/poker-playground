#pragma once

#include <poker/GameState.hpp>

namespace poker {
std::vector<int> getActionIndices(const StateInfo &state,
                                  const ActionsConfig &cfg) {
  std::vector<int> indices;

  // Always allow fold/check
  indices.push_back(0);

  // Get the actions for the current street
  const StreetActions *streetActs = nullptr;
  switch (state.street) {
  case Street::Flop:
    streetActs = &cfg.flop;
    break;
  case Street::Turn:
    streetActs = &cfg.turn;
    break;
  case Street::River:
    streetActs = &cfg.river;
    break;
  default:
    return indices; // no actions for invalid street
  }

  int nextIndex = 1;

  // All-in option
  if (streetActs->allin) {
    indices.push_back(nextIndex);
    ++nextIndex;
  }

  // Standard donk options
  if (state.toCall == 0.0f && state.toAct == PokerPlayer::OP) {
    for (auto donkSize : streetActs->donk) {
      if (state.pot * donkSize > state.stacks[0]) {
        return indices;
      }
      indices.push_back(nextIndex);
      ++nextIndex;
    }
  }

  // Standard bet options
  if (state.toCall == 0.0f && state.toAct == PokerPlayer::IP) {
    for (auto betSize : streetActs->bet) {
      if (state.pot * betSize > state.stacks[1]) {
        return indices;
      }
      indices.push_back(nextIndex);
      ++nextIndex;
    }
  }

  // Raise options
  if (state.toCall > 0.0f) {
    for (auto raiseSize : streetActs->raise) {
      if (state.pot * raiseSize >
          state.stacks[static_cast<uint8_t>(state.toAct)]) {
        return indices;
      }
      indices.push_back(nextIndex);
      ++nextIndex;
    }
  }

  return indices;
}
} // namespace poker