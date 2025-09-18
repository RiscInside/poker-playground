#include <games/ExtensiveGame.hpp>

namespace games {

static void traverse(std::ostream &out, const ExtensiveGame &game,
                     NodeId nodeId, int depth, float probability) {
  for (int i = 0; i < depth; ++i)
    out << " ";

  out << "* ";
  if (probability != 1.0)
    out << "[Probability: " << probability << "] ";

  out << "Node #" << static_cast<size_t>(nodeId);
  const Node &node = game[nodeId];

  if (node.isTerminal()) {
    out << " (Rewards: [";
    bool needsComma = false;
    for (Reward r : game.rewards(node)) {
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
    out << " (Chance node with " << game.alternatives(node).size()
        << " children)\n";
    for (ChanceAlternative alt : game.alternatives(node)) {
      traverse(out, game, alt.childIndex, depth + 1, alt.probability);
    }
    return;
  }

  out << " (Internal node with " << game.children(node).size()
      << " children, info set #" << static_cast<size_t>(node.infoSetID)
      << ", player #" << static_cast<size_t>(game[node.infoSetID].player)
      << "\'s turn)\n";
  for (NodeId child : game.children(node)) {
    traverse(out, game, child, depth + 1, 1.0);
  }
}

std::ostream &operator<<(std::ostream &out, const ExtensiveGame &game) {
  traverse(out, game, NodeId::Root, 0, 1.0f);
  return out;
}

} // namespace games
