#include <games/samples/CFRSolverDemo.hpp>
#include <games/samples/RockPaperScissors.hpp>

int main() {
  const auto rps = games::samples::rockPaperScissors();
  games::cfrSolveDemo(rps);
}
