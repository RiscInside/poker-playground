#include <games/ExtensiveGame.hpp>

namespace games {

ExtensiveGame::ExtensiveGame(uint8_t playerCount)
    : _playersCount(playerCount) {}

InformationSetId ExtensiveGame::newInformationSetFor(PlayerId player,
                                                     uint8_t actionsCount) {
  auto result = static_cast<InformationSetId>(_infoSets.size());
  _infoSets.push_back({player, actionsCount});
  return result;
}

NodeId ExtensiveGame::newChanceNode(size_t alterantivesCount) {
  auto nodeIndex = _nodes.size();
  auto alternativesStartIndex = _alternatives.size();
  _nodes.push_back({
      InformationSetId::Chance,
      {alternativesStartIndex, alterantivesCount},
  });
  _alternatives.resize(_alternatives.size() + alterantivesCount);
  return static_cast<NodeId>(nodeIndex);
}

NodeId ExtensiveGame::newTerminalNode() {
  auto nodeIndex = _nodes.size();
  auto rewardsStartIndex = _rewards.size();
  _nodes.push_back({
      InformationSetId::Terminal,
      {rewardsStartIndex, _playersCount},
  });
  _rewards.resize(_rewards.size() + _playersCount);
  return static_cast<NodeId>(nodeIndex);
}

NodeId ExtensiveGame::newTerminalNode(std::span<const Reward> rewardsTuple) {
  auto nodeIndex = newTerminalNode();
  setRewards(nodeIndex, rewardsTuple);
  return nodeIndex;
}

NodeId
ExtensiveGame::newTerminalNode(std::initializer_list<Reward> rewardsTuple) {
  return newTerminalNode(std::span{rewardsTuple.begin(), rewardsTuple.size()});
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
