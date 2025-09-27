#pragma once

#include <poker/Card.hpp>
#include <poker/GameState.hpp>

namespace poker {
int evaluateHighCard(const Combo &combo, const CardSet &board);
}
