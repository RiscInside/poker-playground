#include <climits>
#include <iostream>

#include <games/CFR.hpp>

#include <games/samples/CFRSolverDemo.hpp>

namespace games {

void cfrSolveDemo(const ExtensiveGame &game, Reward convergenceTarget) {
  CFR solver(game);
  std::cout << "\n=========================== Initial solver state "
               "===========================\n\n";
  std::cout << solver.gameDump();

  size_t totalIterationsCount = 0;
  for (int batchIdx = 0;; batchIdx++) {
    for (int i = 0; i < 50; ++i) {
      totalIterationsCount++;
      solver.runIteration();
    }

    auto solutionSummary = solver.solutionSummary();

    std::cout << "\n=========================== Solver state after "
              << (batchIdx + 1) * 50
              << " iterations ===========================\n\n";
    StrategyTuple averageStrategy = solver.averageStrategy();
    std::cout << solver.gameDump().withInfoSetActionTable(averageStrategy)
              << "\n\n";
    std::cout << "----------------------------------------- \n";
    std::cout << "P1 exploitability upper bound: "
              << solutionSummary.exploitabilityReport.p1Exploitability << "\n";
    std::cout << "P2 exploitability upper bound: "
              << solutionSummary.exploitabilityReport.p2Exploitability << "\n";
    std::cout << "Total exploitability upper bound: "
              << solutionSummary.exploitabilityReport.totalExploitability()
              << "\n";

    // Stop if exploitability is below convergence target
    if (solutionSummary.exploitabilityReport.totalExploitability() <
        convergenceTarget) {
      break;
    }
  }

  std::cout << "\n=========================== Final solver state "
               "===========================\n\n";
  StrategyTuple averageStrategy = solver.averageStrategy();
  std::cout << GameDump(game).withInfoSetActionTable(averageStrategy);
  std::cout << "\n";
}

} // namespace games
