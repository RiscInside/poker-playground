#pragma once

#include <optional>
#include <ostream>

#include <games/ExtensiveGame.hpp>
#include <games/StrategyTuple.hpp>

namespace games {

/// @brief A single class containing reference to a game and pointers to all
/// side tables to display all of them together
class GameDump {
public:
  GameDump(const ExtensiveGame &game) : _game(game) {}

  GameDump withStrategyTuple(const StrategyTuple &strategy) {
    GameDump result = *this;
    result._strategyTuple = &strategy;
    return result;
  }

private:
  friend std::ostream &operator<<(std::ostream &out, const GameDump &dump);

  void printNode(std::ostream &out, NodeId id, int depth,
                 std::optional<Probability> prob) const;

  const ExtensiveGame &_game;
  const StrategyTuple *_strategyTuple = nullptr;
};

} // namespace games
