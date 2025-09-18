#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <span>
#include <vector>

namespace games {

/// @brief Index of a node in the extensive game.
enum class NodeId : size_t {
  Root = 0,
};

/// @brief Index of a player
enum class PlayerId : uint8_t {};

/// @brief Type for storing rewards
using Reward = float;

/// @brief Type for storing probabilities
using Probability = float;

/// @brief Index of the information set associated with the node. There are two
/// sentinel values
/// * `Terminal` for when node is a terminal node
/// * `Chance` for when node is a chance node
enum class InformationSetId : size_t {
  /// @brief Terminal node in the game tree. A reward must be available.
  Terminal = (uint8_t)-1,
  /// @brief Chance node in the game tree where a random decision takes place.
  Chance = (uint8_t)-2,
};

/// @brief Indexed span (similar to a normal pointer + size span, but uses
/// indices as memory locations aren't fixed)
struct IndexSpan {
  size_t startIndex;
  size_t size;
};

/// @brief One of the alternative branches at chance node
struct ChanceAlternative {
  /// @brief Children
  NodeId childIndex;
  /// @brief Probability of chance node selecting this child
  Probability probability;
};

/// @brief Fixed-size node data structure
struct Node {
  /// @brief Index of the information set or one of the sentinel values
  /// for choice/set nodes
  InformationSetId infoSetID;
  /// @brief Index span for additional information.
  /// * For non-terminal, non-chance nodes, this is an index span into
  /// `children` array returning IDs of children nodes
  /// * For terminal nodes, this is an index span into `rewards` array returning
  /// Reward values for each player
  /// * For chance nodes, this is an index span into `probabilities` array
  IndexSpan span;

  /// @brief Returns true if this is a terminal node
  bool isTerminal() const { return infoSetID == InformationSetId::Terminal; }

  /// @brief Returns true if this is a chance node
  bool isChance() const { return infoSetID == InformationSetId::Chance; }

  /// @brief Returns true if this is an internal node
  bool isInternal() const { return !isTerminal() && !isChance(); }
};

/// @brief Fixed-size data structure with info about information set
struct InformationSet {
  /// @brief Player in charge of making decisions at this information set
  PlayerId player;
  /// @brief Number of actions available in this information set
  uint8_t actionsCount;
};

class ExtensiveGame {
public:
  ExtensiveGame(uint8_t playersCount) : _playersCount(playersCount) {}

  Node &operator[](NodeId id) { return _nodes[static_cast<size_t>(id)]; }
  const Node &operator[](NodeId id) const {
    return _nodes[static_cast<size_t>(id)];
  }

  InformationSet &operator[](InformationSetId id) {
    return _infoSets[static_cast<size_t>(id)];
  }
  const InformationSet &operator[](InformationSetId id) const {
    return _infoSets[static_cast<size_t>(id)];
  }

#define RANGE_ACCESSORS(TYPE, VECTOR, NAME)                                    \
  std::span<TYPE> NAME(IndexSpan span) {                                       \
    return {VECTOR.data() + span.startIndex, span.size};                       \
  }                                                                            \
  std::span<const TYPE> NAME(IndexSpan span) const {                           \
    return {VECTOR.data() + span.startIndex, span.size};                       \
  }                                                                            \
  std::span<TYPE> NAME(const Node &node) { return NAME(node.span); }           \
  std::span<const TYPE> NAME(const Node &node) const {                         \
    return NAME(node.span);                                                    \
  }                                                                            \
  std::span<TYPE> NAME(const NodeId nodeId) { return NAME((*this)[nodeId]); }  \
  std::span<const TYPE> NAME(const NodeId nodeId) const {                      \
    return NAME((*this)[nodeId]);                                              \
  }

  RANGE_ACCESSORS(NodeId, _children, children)
  RANGE_ACCESSORS(Reward, _rewards, rewards)
  RANGE_ACCESSORS(ChanceAlternative, _alternatives, alternatives)

#undef RANGE_ACCESSORS
  /// @brief Create a new information set
  InformationSetId newInformationSetFor(PlayerId player, uint8_t actionsCount) {
    auto result = static_cast<InformationSetId>(_infoSets.size());
    _infoSets.push_back({player, actionsCount});
    return result;
  }

  /// @brief Create a new choice node with a given number of alternatives.
  NodeId newChanceNode(size_t alterantivesCount) {
    auto nodeIndex = _nodes.size();
    auto alternativesStartIndex = _alternatives.size();
    _nodes.push_back({
        InformationSetId::Chance,
        {alternativesStartIndex, alterantivesCount},
    });
    _alternatives.resize(_alternatives.size() + alterantivesCount);
    return static_cast<NodeId>(nodeIndex);
  }

  /// @brief Create a new terminal node
  NodeId newTerminalNode() {
    auto nodeIndex = _nodes.size();
    auto rewardsStartIndex = _rewards.size();
    _nodes.push_back({
        InformationSetId::Terminal,
        {rewardsStartIndex, _playersCount},
    });
    _rewards.resize(_rewards.size() + _playersCount);
    return static_cast<NodeId>(nodeIndex);
  }

  /// @brief Create a new terminal node and copy rewards over
  template <size_t Players>
  NodeId newTerminalNodeWithRewards(std::array<Reward, Players> rewardTuple) {
    NodeId result = newTerminalNode();
    std::copy(rewardTuple.begin(), rewardTuple.end(), rewards(result).data());
    return result;
  }

  /// @brief Create a new internal node
  NodeId newInternalNode(InformationSetId infoSetId) {
    auto nodeIndex = _nodes.size();
    auto childrenStartIndex = _children.size();
    auto actionsCount = (*this)[infoSetId].actionsCount;

    _nodes.push_back({infoSetId, {childrenStartIndex, actionsCount}});
    _children.resize(_children.size() + actionsCount);
    return static_cast<NodeId>(nodeIndex);
  }

  /// @brief Create a new internal node
  NodeId newInternalNode(PlayerId playerId, size_t actions) {
    return newInternalNode(newInformationSetFor(playerId, actions));
  }

  friend std::ostream &operator<<(std::ostream &out, const ExtensiveGame &game);

private:
  /// @brief Set of all nodes
  std::vector<Node> _nodes;
  /// @brief Set of all information sets
  std::vector<InformationSet> _infoSets;
  /// @brief Set of all child IDs (as referred to by NodeActions vector)
  std::vector<NodeId> _children;
  /// @brief Set of rewards for all players
  std::vector<Reward> _rewards;
  /// @brief Set of chance alterantives
  std::vector<ChanceAlternative> _alternatives;
  /// @brief Number of players (excluding choice and terminal)
  uint8_t _playersCount;
};

}; // namespace games
