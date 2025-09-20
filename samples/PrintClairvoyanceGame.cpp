#include <iostream>

#include <games/GameDump.hpp>
#include <games/StrategyTuple.hpp>
#include <games/samples/ClairvoyanceGame.hpp>

int main() {
  games::ExtensiveGame clairvoyanceGame = games::samples::clairvoyanceGame(1.0);
  games::StrategyTuple strategy(clairvoyanceGame);

  std::cout << games::GameDump(clairvoyanceGame).withStrategyTuple(strategy);
}
