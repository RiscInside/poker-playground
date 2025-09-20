#include <games/GameDump.hpp>

namespace games {

void GameDump::printNode(std::ostream &out, NodeId nodeId, int depth,
                         std::optional<Probability> prob) const {
  for (int i = 0; i < depth; ++i)
    out << " ";

  out << "* ";
  if (prob)
    out << "[P = " << *prob << "] ";

  out << "Node #" << static_cast<size_t>(nodeId);
  const Node &node = _game[nodeId];

  if (node.isTerminal()) {
    out << " (Rewards: [";
    bool needsComma = false;
    for (Reward r : _game.rewards(node)) {
      if (needsComma) {
        out << ", ";
      }
      needsComma = true;
      out << r;
    }
    out << "])\n";
    return;
  }

  if (node.isChance()) {
    out << " (Chance node with " << _game.alternatives(node).size()
        << " children)\n";
    for (ChanceAlternative alt : _game.alternatives(node)) {
      printNode(out, alt.childIndex, depth + 1, alt.probability);
    }
    return;
  }

  out << " (Internal node with " << _game.children(node).size()
      << " children, info set #" << static_cast<size_t>(node.infoSetID)
      << ", player #" << static_cast<size_t>(_game[node.infoSetID].player)
      << "\'s turn)\n";

  // If strategy tuple exists, display probabilities of selecting the branch
  // according to the strategy
  if (_strategyTuple) {
    std::span<const Probability> probs =
        _strategyTuple->probabilities(node.infoSetID);
    std::span<const NodeId> children = _game.children(node);
    for (size_t i = 0; i < children.size(); ++i) {
      printNode(out, children[i], depth + 1, probs[i]);
    }
  } else {
    for (NodeId child : _game.children(node)) {
      printNode(out, child, depth + 1, {});
    }
  }
}

std::ostream &operator<<(std::ostream &out, const GameDump &gd) {
  gd.printNode(out, NodeId::Root, 0, {});
  return out;
}

} // namespace games
