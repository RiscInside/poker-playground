#pragma once

#include <algorithm>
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

  if (state.stacks[static_cast<uint8_t>(state.toAct)] == 0.0) {
    return indices;
  }

  bool stackLess1 = state.stacks[static_cast<uint8_t>(state.toAct)] < 1;

  int nextIndex = 2;

  // Standard donk options
  if (state.toCall == 0.0 && state.toAct == PokerPlayer::OP) {
    for (auto donkSize : streetActs->donk) {
      if (state.pot * donkSize > state.stacks[0] || stackLess1) {
        indices.push_back(1);
        return indices;
      }
      indices.push_back(nextIndex);
      ++nextIndex;
    }
  }

  // Standard bet options
  if (state.toCall == 0.0 && state.toAct == PokerPlayer::IP) {
    for (auto betSize : streetActs->bet) {
      if (state.pot * betSize > state.stacks[1] || stackLess1) {
        indices.push_back(1);
        return indices;
      }
      indices.push_back(nextIndex);
      ++nextIndex;
    }
  }

  // Raise options
  if (state.toCall > 0.0) {
    // Call option
    indices.push_back(nextIndex);
    ++nextIndex;

    // if call is all-in, no more raises possible
    if (state.toCall == state.stacks[static_cast<uint8_t>(state.toAct)]) {
      return indices;
    }

    for (auto raiseSize : streetActs->raise) {
      if (state.pot * raiseSize >
              state.stacks[static_cast<uint8_t>(state.toAct)] ||
          stackLess1) {
        indices.push_back(1);
        return indices;
      }
      indices.push_back(nextIndex);
      ++nextIndex;
    }
  }

  // All-in option
  if (streetActs->allin) {
    indices.push_back(1);
  }

  return indices;
}

StateInfo progressState(const StateInfo &state, int actionIdx,
                        const ActionsConfig &cfg) {
  if (state.toAct == PokerPlayer::Chance ||
      state.toAct == PokerPlayer::Terminal) {
    throw std::runtime_error("Cannot progress state when it's chance's turn");
  }
  StateInfo newState = state;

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
    throw std::runtime_error("invalid street in state");
  }

  // Donk bet
  if (state.toCall == 0.0 && state.toAct == PokerPlayer::OP) {
    if (actionIdx == 0) {
      // Check
      newState.toAct = PokerPlayer::IP;
      return newState;
    }
    --actionIdx; // Adjust for check action
    if (actionIdx == 0) {
      // All-in
      double sizing = state.stacks[0];
      newState.pot += sizing;
      newState.stacks[0] = 0.0;
      newState.toCall = sizing;
      newState.toAct = PokerPlayer::IP;
      return newState;
    }
    --actionIdx; // Adjust for all-in action
    for (auto donkSize : streetActs->donk) {
      if (actionIdx == 0) {
        double sizing = std::max(1.0, state.pot * donkSize);
        newState.pot += sizing;
        newState.stacks[0] -= sizing;
        newState.toCall = sizing;
        newState.toAct = PokerPlayer::IP;
        return newState;
      }
      --actionIdx; // Adjust for this donk action
    }
  }

  // Standard bet
  if (state.toCall == 0.0 && state.toAct == PokerPlayer::IP) {
    if (actionIdx == 0) {
      // Check
      if (state.street == Street::River) {
        newState.toAct = PokerPlayer::Terminal;
      } else {
        newState.toAct = PokerPlayer::Chance;
      }
      return newState;
    }
    --actionIdx; // Adjust for check action
    if (actionIdx == 0) {
      // All-in
      double sizing = state.stacks[1];
      newState.pot += sizing;
      newState.stacks[1] = 0.0;
      newState.toCall = sizing;
      newState.toAct = PokerPlayer::OP;
      return newState;
    }
    --actionIdx; // Adjust for all-in action
    for (auto betSize : streetActs->bet) {
      if (actionIdx == 0) {
        double sizing = std::max(1.0, state.pot * betSize);
        newState.pot += sizing;
        newState.stacks[1] -= sizing;
        newState.toCall = sizing;
        newState.toAct = PokerPlayer::OP;
        return newState;
      }
      --actionIdx; // Adjust for this bet action
    }
  }

  // Standard Raise
  if (state.toCall > 0.0) {
    uint8_t curPlayer = static_cast<uint8_t>(state.toAct);
    if (actionIdx == 0) {
      // Fold
      newState.toAct = PokerPlayer::Terminal;
      newState.stacks[1 - curPlayer] += state.pot;
      newState.pot = 0.0;
      return newState;
    }
    --actionIdx; // Adjust for fold action
    if (actionIdx == 0) {
      // All-in
      double sizing = state.stacks[curPlayer];
      newState.pot += sizing;
      newState.stacks[curPlayer] = 0.0;
      newState.toCall = sizing - state.toCall;
      newState.toAct = static_cast<PokerPlayer>(1 - curPlayer);
      return newState;
    }
    --actionIdx; // Adjust for all-in action
    if (actionIdx == 0) {
      // Call
      double callAmount = state.toCall;
      newState.pot += callAmount;
      newState.stacks[curPlayer] -= callAmount;
      newState.toCall = 0.0;
      if (state.street == Street::River) {
        newState.toAct = PokerPlayer::Terminal;
      } else {
        newState.toAct = PokerPlayer::Chance;
      }
      return newState;
    }
    --actionIdx; // Adjust for call action
    for (auto raiesSize : streetActs->bet) {
      if (actionIdx == 0) {
        double sizing = std::max(1.0, state.pot * raiesSize);
        newState.pot += sizing;
        newState.stacks[curPlayer] -= sizing;
        newState.toCall = sizing - state.toCall;
        newState.toAct = static_cast<PokerPlayer>(1 - curPlayer);
        return newState;
      }
      --actionIdx; // Adjust for this bet action
    }
  }

  throw std::runtime_error("Cannot progress state, not a valid action index");
}

StateInfo nextStreet(const StateInfo &state, const Card &nextCard) {
  StateInfo newState = state;
  newState.toAct = PokerPlayer::OP;
  newState.street = static_cast<Street>(static_cast<uint8_t>(state.street) + 1);

  newState.board.insertCard(nextCard);
  newState.toCall = 0.0;
  return newState;
}
} // namespace poker
