#include <games/ExtensiveGame.hpp>
#include <games/PerInfoSetActionTable.hpp>

namespace games {

/// @brief Reach probabilities for each node according to a strategy. This can
/// also be used to derive beliefs if neccessary (not the case currently)
class ReachProbabilities {
public:
  /// @brief Compute reach probabilities for each game node according to a
  /// strategy
  /// @param game Game to solve
  /// @param strategy Strategy tuple
  ReachProbabilities(const ExtensiveGame &game, const StrategyTuple &strategy);

  /// @brief Probability of player taking all actions needed to reach the node
  double playerReachProbability(PlayerId player, NodeId nodeId) const {
    return player == PlayerId::First ? _p1Prob[static_cast<size_t>(nodeId)]
                                     : _p2Prob[static_cast<size_t>(nodeId)];
  }

  /// @brief Probability of chance events needed to reach a given node
  double chanceProbability(NodeId node) const {
    return _cProb[static_cast<size_t>(node)];
  }

  /// @brief "Counter-factual" probability of reaching a given node -
  /// probability of opponents and chance taking all the actions needed
  /// (player's own actions are excluded. This is referred to in papers as
  /// $\pi_{-p}(h)$
  double counterPlayerProbability(PlayerId player, NodeId node) const {
    return chanceProbability(node) *
           playerReachProbability(getOpponent(player), node);
  }

private:
  /// @brief Recursively (starting at node) compute reach probabilities for all
  /// nodes in the subtree
  /// @param nodeId ID of the root of the subtree to compute reach probabilities
  /// for
  /// @param game Game to compute reach probabiltiies for
  /// @param strategy Strategy tuple to use to determine probabilities of
  /// actions at information sets
  /// @param p1Prob Probability of all actions P1 took to reach this point
  /// @param p2Prob Probability of all actions P2 took to reach this point
  /// @param cProb Chance probability
  void visitNode(NodeId nodeId, const ExtensiveGame &game,
                 const StrategyTuple &strategy, Probability p1Prob,
                 Probability p2Prob, Probability cProb);

  std::vector<Probability> _p1Prob;
  std::vector<Probability> _p2Prob;
  std::vector<Probability> _cProb;
};

} // namespace games
