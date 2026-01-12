#pragma once

#include <games/ExtensiveGame.hpp>
#include <poker/GameState.hpp>

namespace poker {

games::ExtensiveGame poker(StartConfig startState, ActionsConfig actions);

struct Choice {
  games::Probability prob;
  games::NodeId node;
};

}; // namespace poker
