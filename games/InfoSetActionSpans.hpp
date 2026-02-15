#pragma once

#include <vector>

#include <games/ExtensiveGame.hpp>
#include <games/IndexSpan.hpp>

namespace games {

/// @brief A simple index remembering index spans for each information set. This
/// index is used for indexing into PerInfoSetActionTable
class InfoSetActionSpans {
public:
  /// @brief Build index for a game
  /// @param game Game to build an index for
  InfoSetActionSpans(const ExtensiveGame &game);

  /// @brief Get index span for a given information set
  IndexSpan operator[](InformationSetId id) const {
    return _infoSetSpans[static_cast<size_t>(id)];
  }

  size_t totalActionsAtAllInfoSets() const {
    return _totalActionsAtAllInfoSets;
  }

  /// @brief Return action index spans for all information sets
  std::span<const IndexSpan> allSpans() const { return _infoSetSpans; }

private:
  /// @brief Offsets into _table for each information set
  std::vector<IndexSpan> _infoSetSpans;

  /// @brief Total number of actions at all information sets
  size_t _totalActionsAtAllInfoSets;
};

}; // namespace games
