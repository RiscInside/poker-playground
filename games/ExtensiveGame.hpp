/**
 * @brief ExtensiveGame.hpp - a representation of any extensive game (which is a
 * generalization of game trees to allow for games with incomplete information).
 * This only includes full description of the game, not any calculations derived
 * from it (e.g. strategy or beliefs). These should be stored elsewhere in
 * arrays indexed by node or information set IDs.
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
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
  /// @brief Terminal node in the game tree. Set of rewards must be available at
  /// this node.
  Terminal = (uint8_t)-1,
  /// @brief Chance node in the game tree where a random decision takes place.
  Chance = (uint8_t)-2,
};

/// @brief Indexed span (similar to a normal pointer + size span, but uses
/// indices as memory locations aren't fixed)
struct IndexSpan {
  size_t startIndex;
  size_t size;

  template <class T> std::span<T> asSpanIn(std::span<T> outer) const {
    return std::span{outer.data() + startIndex, size};
  }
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
  ExtensiveGame(uint8_t playersCount);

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

#define RANGE_ACCESSORS(TYPE, VECTOR, GETTER, SETTER)                          \
  std::span<TYPE> GETTER(IndexSpan span) {                                     \
    return {VECTOR.data() + span.startIndex, span.size};                       \
  }                                                                            \
  std::span<const TYPE> GETTER(IndexSpan span) const {                         \
    return {VECTOR.data() + span.startIndex, span.size};                       \
  }                                                                            \
  std::span<TYPE> GETTER(const Node &node) { return GETTER(node.span); }       \
  std::span<const TYPE> GETTER(const Node &node) const {                       \
    return GETTER(node.span);                                                  \
  }                                                                            \
  std::span<TYPE> GETTER(const NodeId nodeId) {                                \
    return GETTER((*this)[nodeId]);                                            \
  }                                                                            \
  std::span<const TYPE> GETTER(const NodeId nodeId) const {                    \
    return GETTER((*this)[nodeId]);                                            \
  }                                                                            \
  void SETTER(IndexSpan indices, std::span<const TYPE> values) {               \
    std::copy(values.begin(), values.end(), GETTER(indices).begin());          \
  }                                                                            \
  void SETTER(IndexSpan indices, std::initializer_list<const TYPE> values) {   \
    std::copy(values.begin(), values.end(), GETTER(indices).begin());          \
  }                                                                            \
  void SETTER(const Node &node, std::span<const TYPE> values) {                \
    std::copy(values.begin(), values.end(), GETTER(node).begin());             \
  }                                                                            \
  void SETTER(const Node &node, std::initializer_list<const TYPE> values) {    \
    std::copy(values.begin(), values.end(), GETTER(node).begin());             \
  }                                                                            \
  void SETTER(const NodeId nodeId, std::span<const TYPE> values) {             \
    std::copy(values.begin(), values.end(), GETTER(nodeId).begin());           \
  }                                                                            \
  void SETTER(const NodeId nodeId, std::initializer_list<const TYPE> values) { \
    std::copy(values.begin(), values.end(), GETTER(nodeId).begin());           \
  }

  RANGE_ACCESSORS(NodeId, _children, children, setChildren)
  RANGE_ACCESSORS(Reward, _rewards, rewards, setRewards)
  RANGE_ACCESSORS(ChanceAlternative, _alternatives, alternatives,
                  setAlternatives)

  size_t infoSetsCount() const { return _infoSets.size(); }

#undef RANGE_ACCESSORS
  /// @brief Create a new information set
  InformationSetId newInformationSetFor(PlayerId player, uint8_t actionsCount);

  /// @brief Create a new choice node with a given number of alternatives.
  NodeId newChanceNode(size_t alterantivesCount);

  /// @brief Create a new terminal node
  NodeId newTerminalNode();

  /// @brief Create a new terminal node and copy rewards over
  NodeId newTerminalNode(std::span<const Reward> rewardsTuple);

  /// @brief Create a new terminal node and copy rewards over
  NodeId newTerminalNode(std::initializer_list<Reward> rewardsTuple);

  /// @brief Create a new internal node
  NodeId newInternalNode(InformationSetId infoSetId);

  /// @brief Create a new internal node
  NodeId newInternalNode(PlayerId playerId, size_t actions);

  /// @brief Add as a child node and return node ID back
  NodeId putAsNthChild(NodeId parent, size_t idx, NodeId node) {
    children(parent)[idx] = node;
    return node;
  }

  /// @brief Add new choice alternative
  NodeId putAsNthChoice(NodeId parent, size_t idx, Probability prob,
                        NodeId node) {
    alternatives(parent)[idx] = {node, prob};
    return node;
  }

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
