#include <games/GameDump.hpp>

namespace games {

void GameDump::dumpPlayerActionMetadata(std::ostream &out,
                                        InformationSetId infoSetId,
                                        size_t actionIdx) const {
  if (_floatInfoSetTables.empty() && _doubleInfoSetTables.empty())
    return;

  out << "[";
  bool first = true;
  for (const auto *floatTable : _floatInfoSetTables) {
    if (!first) {
      out << ", ";
    }
    first = false;

    out << floatTable->debugName() << " = "
        << (*floatTable)[infoSetId][actionIdx];
  }

  for (const auto *doubleTable : _doubleInfoSetTables) {
    if (!first) {
      out << ", ";
    }
    first = false;

    out << doubleTable->debugName() << " = "
        << (*doubleTable)[infoSetId][actionIdx];
  }
  out << "] ";
}

void GameDump::dumpParentRef(std::ostream &out, const ParentRef &ref) const {
  if (std::holds_alternative<ViaChance>(ref)) {
    out << "[p_c = " << std::get<ViaChance>(ref).probability << "] ";
  } else if (std::holds_alternative<ViaPlayerAction>(ref)) {
    const auto &playerAction = std::get<ViaPlayerAction>(ref);
    dumpPlayerActionMetadata(out, playerAction.parentInfoSet,
                             playerAction.parentActionIndex);
  }
}

void GameDump::printNode(std::ostream &out, NodeId nodeId, int depth,
                         ParentRef parentRef) const {
  for (int i = 0; i < depth; ++i)
    out << " ";

  const Node &node = _game[nodeId];

  out << "* ";
  dumpParentRef(out, parentRef);

  out << "Node #" << static_cast<size_t>(nodeId);

  if (node.isTerminal()) {
    out << " (Rewards: [" << node.reward << ", " << -node.reward << "])\n";
    return;
  }

  if (node.isChance()) {
    out << " (Chance node with " << _game.alternatives(node).size()
        << " children)\n";
    for (ChanceAlternative alt : _game.alternatives(node)) {
      printNode(out, alt.childIndex, depth + 1,
                ViaChance{.probability = alt.probability});
    }
    return;
  }

  out << " (Internal node with " << _game.children(node).size()
      << " children, info set #" << static_cast<size_t>(node.infoSetID)
      << ", player #" << (static_cast<size_t>(_game[node.infoSetID].player) + 1)
      << "\'s turn)\n";

  std::span<const NodeId> children = _game.children(node);
  for (size_t i = 0; i < children.size(); ++i) {
    printNode(out, children[i], depth + 1,
              ViaPlayerAction{.parentInfoSet = node.infoSetID,
                              .parentActionIndex = i});
  }
}

std::ostream &operator<<(std::ostream &out, const GameDump &gd) {
  gd.printNode(out, NodeId::Root, 0, {});
  return out;
}

} // namespace games
