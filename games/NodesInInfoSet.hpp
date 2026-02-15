#pragma once

#include <games/ExtensiveGame.hpp>

namespace games {

/// @brief An index of all nodes in each information set. Can be used for bottom
/// up information set traversal
class NodesInInfoSet {
public:
  /// @brief Build an infoset -> nodes lookup map from an extensive game
  /// @param game Game to index
  NodesInInfoSet(const ExtensiveGame &game);

  /// @brief Indexing operator
  /// @param id Information set index
  /// @return Span with indices of all nodes in this information set
  std::span<const NodeId> operator[](InformationSetId id) const {
    return _infoSetIndexRanges[static_cast<size_t>(id)].asSpanIn(_nodes);
  }

private:
  /// @brief Index spans into _nodes for all information sets
  std::vector<IndexSpan> _infoSetIndexRanges;
  /// @brief Contigious array with all node indices
  std::vector<NodeId> _nodes;
};

} // namespace games
