#pragma once

#include <games/ExtensiveGame.hpp>

namespace games {

/// @brief Tuple of strategies for all players, represented as a probability
/// of each action at each information set
class StrategyTuple {
public:
  /// @brief Create a strategy tuple large enough to hold strategies for all
  /// info sets in a given game
  /// @param game Game this strategy tuple is meant for
  StrategyTuple(const ExtensiveGame &game);

  /// @brief Return constant span of probabilites of each action for a given
  /// info set
  /// @param id Information set ID
  /// @return Span with probabilities for each action
  std::span<const Probability> probabilities(InformationSetId id) const {
    return _actionIndices[static_cast<size_t>(id)].asSpanIn(
        std::span(_actionProbs));
  }

  /// @brief Return span of probabilites of each action for a given
  /// info set
  /// @param id Information set ID
  /// @return Span with probabilities for each action
  std::span<Probability> probabilities(InformationSetId id) {
    return _actionIndices[static_cast<size_t>(id)].asSpanIn(
        std::span(_actionProbs));
  }

private:
  /// @brief Offset in _actionProbs for each information set
  std::vector<IndexSpan> _actionIndices;

  /// @brief Probabilities of each action
  std::vector<Probability> _actionProbs;
};

} // namespace games
