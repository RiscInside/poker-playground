#include <games/NodesInInfoSet.hpp>

namespace games {

NodesInInfoSet::NodesInInfoSet(const ExtensiveGame &game) {
  std::vector<size_t> nodesInInformationSets(game.infoSetsCount(), 0);
  for (size_t i = 0; i < game.nodesCount(); ++i) {
    const auto nodeId = static_cast<NodeId>(i);
    const Node &node = game[nodeId];
    if (!node.isInternal())
      continue;
    nodesInInformationSets[static_cast<size_t>(node.infoSetID)]++;
  }

  size_t lastAllocatedNodesIndex = 0;
  _infoSetIndexRanges.reserve(game.infoSetsCount());
  for (size_t i = 0; i < game.infoSetsCount(); ++i) {
    _infoSetIndexRanges.push_back(
        IndexSpan{.startIndex = lastAllocatedNodesIndex,
                  .size = nodesInInformationSets[i]});
    lastAllocatedNodesIndex += nodesInInformationSets[i];
  }

  _nodes.resize(game.nodesCount());
  std::vector<size_t> infoSetCursors(game.infoSetsCount(), 0);
  for (size_t i = 0; i < game.nodesCount(); ++i) {
    const auto nodeId = static_cast<NodeId>(i);
    const Node &node = game[nodeId];
    if (!node.isInternal())
      continue;
    const InformationSetId infoSetId = node.infoSetID;
    const size_t infoSetIndex = static_cast<size_t>(infoSetId);
    const IndexSpan targetSpan = _infoSetIndexRanges[infoSetIndex];
    _nodes[targetSpan.startIndex + infoSetCursors[infoSetIndex]] = nodeId;
    infoSetCursors[infoSetIndex]++;
  }
}

} // namespace games
