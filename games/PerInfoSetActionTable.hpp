#pragma once

#include <optional>
#include <ostream>
#include <ranges>
#include <string>

#include <games/ExtensiveGame.hpp>
#include <games/InfoSetActionSpans.hpp>

namespace games {

/// @brief Class with a value recorded for each action/info set pair, along with
/// metadata for which actions belong to each information set.
/// @note This is currently used for regrets, strategy probabilities, and
/// cumulative strategies
template <class T> class PerInfoSetActionTable {
public:
  /// @brief Construct an appropriately sized `PerInfoSetActionTable` for a
  /// specific extensive game
  /// @param game Game the table will be used for
  /// @param infoSetActionSpans Pre-build info set action spans index
  /// @param name Name of the table (to print in game dumps)
  PerInfoSetActionTable(const ExtensiveGame &game,
                        const InfoSetActionSpans &infoSetActionSpans,
                        std::string name = "")
      : _debugName(name), _infoSetActionSpans(infoSetActionSpans),
        _table(infoSetActionSpans.totalActionsAtAllInfoSets()) {}

  /// @brief Get name of the table for displaying in game dumps
  /// @return Name of the table
  const std::string &debugName() const { return _debugName; }

  /// @brief Get span of recorded values (e.g. all strategy probabilities or all
  /// regrets) for the information set
  /// @param id Informatino set ID
  /// @return Mutable span of values
  std::span<T> operator[](InformationSetId id) {
    return _infoSetActionSpans[id].asSpanIn(_table);
  }

  /// @brief Get span of recorded values (e.g. all strategy probabilities or all
  /// regrets) for the information set
  /// @param id Informatino set ID
  /// @return Const span of values
  std::span<const T> operator[](InformationSetId id) const {
    return _infoSetActionSpans[id].asSpanIn(_table);
  }

  /// @brief Return span containing whole value. Useful when doing bulk
  /// operations that apply action-wise
  /// @return Span with values for all actions at all information sets
  std::span<T> allValues() { return std::span<T>(_table); }

  /// @brief Return span containing whole value. Useful when doing bulk
  /// operations that apply action-wise
  /// @return Span with values for all actions at all information sets
  std::span<const T> allValues() const { return std::span<const T>(_table); }

  /// @brief Get a view of mutable information set spans
  auto informationSetSpans() {
    return _infoSetActionSpans.allSpans() |
           std::views::transform(
               [this](IndexSpan indices) { return indices.asSpanIn(_table); });
  }

  /// @brief Get a view of immutable information set spans
  auto informationSetSpans() const {
    return _infoSetActionSpans.allSpans() |
           std::views::transform(
               [this](IndexSpan indices) { return indices.asSpanIn(_table); });
  }

  /// @brief Info set -> action span index for looking up spans in _table
  const InfoSetActionSpans &_infoSetActionSpans;

  /// @brief Recorded values
  std::vector<T> _table;

  /// @brief Name to output in game dump
  std::string _debugName;
};

/// @brief Strategy tuple (probabilities of each action at each info set)
using StrategyTuple = PerInfoSetActionTable<Probability>;

/// @brief Cumulative strategy (which converges to Nash)
using CumulativeStrategyTuple = StrategyTuple;

/// @brief Type used for storing regrets
using Regret = Reward;

/// @brief Accumulated regrets
using AccumulatedRegrets = PerInfoSetActionTable<Regret>;

} // namespace games
