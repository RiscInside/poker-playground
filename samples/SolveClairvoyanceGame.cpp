#include <games/samples/CFRSolverDemo.hpp>
#include <games/samples/ClairvoyanceGame.hpp>

int main() {
  const auto clairvoyanceGame = games::samples::clairvoyanceGame(1.0);
  games::cfrSolveDemo(clairvoyanceGame);
}
