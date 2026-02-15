#include <games/InfoSetActionSpans.hpp>

namespace games {

InfoSetActionSpans::InfoSetActionSpans(const ExtensiveGame &game) {
  _infoSetSpans.reserve(game.infoSetsCount());
  _totalActionsAtAllInfoSets = 0;

  for (size_t i = 0; i < game.infoSetsCount(); ++i) {
    const auto &infoSet = game[static_cast<InformationSetId>(i)];

    auto probsIndexSpan =
        IndexSpan{_totalActionsAtAllInfoSets, infoSet.actionsCount};
    _infoSetSpans.push_back(probsIndexSpan);
    _totalActionsAtAllInfoSets += infoSet.actionsCount;
  }
}

} // namespace games
