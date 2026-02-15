#pragma once

#include <games/ExploitabilityAnalysis.hpp>
#include <games/ExtensiveGame.hpp>
#include <games/GameDump.hpp>
#include <games/InfoSetActionSpans.hpp>
#include <games/PerInfoSetActionTable.hpp>

namespace games {

/// @brief Summary of current CFR state. Computed periodically to check for
/// convergence
struct CFRSolutionSummary {
  /// @brief Average (Nash converging) strategy for both players
  StrategyTuple averageStrategy;
  /// @brief Exploitability report for the average strategy
  ExploitabilityReport exploitabilityReport;
};

/// @brief Implementation of a CFR+ algorithm. This class keeps all interemdiate
/// CFR+ state (regrets, strategies, etc)
class CFR {
public:
  /// @brief Initialize state of CFR algorithm with a randomly sampled strategy
  /// @param game Game to solve with CFR
  /// @param seed Seed for generating initial strategy probabilities
  CFR(const ExtensiveGame &game, uint32_t seed = 0);

  /// @brief Perform one complete iteration of CFR
  void runIteration();

  /// @brief Compute average strategy (converging to Nash)
  StrategyTuple averageStrategy();

  /// @brief Return game dump with all attached tables
  GameDump gameDump();

  /// @brief Get current solution summary. Solution summary can be used to
  /// determine how close is current solution to convergence
  CFRSolutionSummary solutionSummary();

private:
  /// @brief Compute new strategy via regret matching
  void updateStrategyWithRegretMatchingPlus();

  /// @brief Update strategy sum using current strategy and iteration index
  void updateStrategySum();

  /// @brief Visit a node in the game tree and return reward for the first
  /// player. This also does regret accumulation (though it does not reset to 0
  /// - this is done once at the end).
  /// @param nodeId ID of the node to visit
  /// @param p1Prob Probability of all actions by player 1 needed to reach this
  /// game state
  /// @param p2Prob Probability of all actions by player 2 needed to reach this
  /// game state
  /// @param cProb Probability of all chance events needed to reach this game
  /// state
  Reward visitGameState(NodeId nodeId, double p1Prob, double p2Prob,
                        double cProb);

  /// @brief Game we are solving
  const ExtensiveGame &_game;
  /// @brief Index set -> action span index used by tables below
  InfoSetActionSpans _infoSetActionSpans;
  /// @brief Snapshot of the current strategy computed by regret matching
  /// @note This strategy does not converge to Nash
  StrategyTuple _currentStrategy;
  /// @brief Strategy sum for computing Nash-converging (weighed) average
  /// strategy
  CumulativeStrategyTuple _strategySum;
  /// @brief Regret for each action at each information set
  AccumulatedRegrets _regrets;
  /// @brief Buffer to write rewards into when doing CFR
  /// @todo Reconsider the neccessity of this buffer
  PerInfoSetActionTable<Reward> _rewardsBuffer;
  /// @brief Current iteration index (for weighing strategies before
  /// accumulation)
  size_t _iterationIndex;
};

} // namespace games
