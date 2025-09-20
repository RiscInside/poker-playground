#include <games/StrategyTuple.hpp>

namespace games {

StrategyTuple::StrategyTuple(const ExtensiveGame &source) {
  _actionIndices.reserve(source.infoSetsCount());

  for (size_t i = 0; i < source.infoSetsCount(); ++i) {
    const auto &infoSet = source[static_cast<InformationSetId>(i)];

    auto probsIndexSpan = IndexSpan{_actionProbs.size(), infoSet.actionsCount};
    _actionIndices.push_back(probsIndexSpan);
    _actionProbs.resize(_actionProbs.size() + infoSet.actionsCount);

    std::span<Probability> probsSpan =
        probsIndexSpan.asSpanIn(std::span{_actionProbs});
    if (!probsSpan.empty()) {
      std::fill(probsSpan.begin(), probsSpan.end(),
                (Probability)1 / (Probability)probsSpan.size());
    }
  }
}

} // namespace games
