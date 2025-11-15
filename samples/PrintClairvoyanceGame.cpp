#include <iostream>

#include <games/GameDump.hpp>
#include <games/samples/ClairvoyanceGame.hpp>

int main() {
  games::ExtensiveGame clairvoyanceGame = games::samples::clairvoyanceGame(1.0);
  std::cout << games::GameDump(clairvoyanceGame);
}
