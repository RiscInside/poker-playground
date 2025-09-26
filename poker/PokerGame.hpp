#pragma once

#include <games/ExtensiveGame.hpp>
#include <poker/GameState.hpp>

namespace poker {

games::ExtensiveGame poker(StartConfig startState, ActionsConfig actions);

}; // namespace poker
