#include <iostream>

#include <games/GameDump.hpp>
#include <games/samples/RockPaperScissors.hpp>

int main() {
  games::ExtensiveGame rps = games::samples::rockPaperScissors();
  std::cout << games::GameDump(rps);
}
