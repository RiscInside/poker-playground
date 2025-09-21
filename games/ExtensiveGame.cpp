#include <games/ExtensiveGame.hpp>

namespace games {

InformationSetId ExtensiveGame::newInformationSetFor(PlayerId player,
                                                     uint8_t actionsCount) {
  auto result = static_cast<InformationSetId>(_infoSets.size());
  _infoSets.push_back({player, actionsCount});
  return result;
}

NodeId ExtensiveGame::newChanceNode(size_t alterantivesCount) {
  auto nodeIndex = _nodes.size();
  auto alternativesStartIndex = _alternatives.size();
  _nodes.push_back(Node{
      .infoSetID = InformationSetId::Chance,
      .span = {alternativesStartIndex, alterantivesCount},
  });
  _alternatives.resize(_alternatives.size() + alterantivesCount);
  return static_cast<NodeId>(nodeIndex);
}

NodeId ExtensiveGame::newTerminalNode(Reward reward) {
  auto nodeIndex = _nodes.size();
  _nodes.push_back(Node{
      .infoSetID = InformationSetId::Terminal,
      .reward = reward,
  });
  return static_cast<NodeId>(nodeIndex);
}

NodeId ExtensiveGame::newInternalNode(InformationSetId infoSetId) {
  auto nodeIndex = _nodes.size();
  auto childrenStartIndex = _children.size();
  auto actionsCount = (*this)[infoSetId].actionsCount;

  _nodes.push_back({infoSetId, {childrenStartIndex, actionsCount}});
  _children.resize(_children.size() + actionsCount);
  return static_cast<NodeId>(nodeIndex);
}

NodeId ExtensiveGame::newInternalNode(PlayerId playerId, size_t actions) {
  return newInternalNode(newInformationSetFor(playerId, actions));
}

} // namespace games
