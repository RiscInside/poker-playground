#include <games/ReachProbabilities.hpp>

namespace games {

ReachProbabilities::ReachProbabilities(const ExtensiveGame &game,
                                       const StrategyTuple &strategy)
    : _p1Prob(game.nodesCount()), _p2Prob(game.nodesCount()),
      _cProb(game.nodesCount()) {
  visitNode(NodeId::Root, game, strategy, 1.0, 1.0, 1.0);
}

void ReachProbabilities::visitNode(NodeId nodeId, const ExtensiveGame &game,
                                   const StrategyTuple &strategy,
                                   Probability p1Prob, Probability p2Prob,
                                   Probability cProb) {
  const size_t nodeIndex = static_cast<size_t>(nodeId);
  _p1Prob[nodeIndex] = p1Prob;
  _p2Prob[nodeIndex] = p2Prob;
  _cProb[nodeIndex] = cProb;

  const Node &node = game[nodeId];

  if (node.isTerminal()) {
    return;
  } else if (node.isChance()) {
    for (ChanceAlternative alt : game.alternatives(node)) {
      visitNode(alt.childIndex, game, strategy, p1Prob, p2Prob,
                cProb * alt.probability);
    }
    return;
  }

  const PlayerId playerAtNode = game[node.infoSetID].player;
  const std::span<const NodeId> children = game.children(node);
  const std::span<const Probability> strategyAtInfoSet =
      strategy[node.infoSetID];
  for (size_t i = 0; i < children.size(); ++i) {
    const double newP1Prob = (playerAtNode == PlayerId::First)
                                 ? p1Prob * strategyAtInfoSet[i]
                                 : p1Prob;
    const double newP2Prob = (playerAtNode == PlayerId::Second)
                                 ? p2Prob * strategyAtInfoSet[i]
                                 : p2Prob;
    visitNode(children[i], game, strategy, newP1Prob, newP2Prob, cProb);
  }
}

} // namespace games
