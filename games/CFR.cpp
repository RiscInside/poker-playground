#include <algorithm>
#include <cassert>
#include <limits>
#include <numeric>
#include <random>

#include <games/CFR.hpp>

namespace games {

namespace {

/// @brief Cutoff point for regret matcher to assign equal probabilities
/// to all actions
constexpr static double kEqualProbabilityCutoff = 0.0000001;

/// @brief Sample a uniform discrete probability distribution for N actions
/// (simplex, aka $\Delta^n$)
/// @param gen Generator to generate probabilities
/// @param probabilities Span with probabilities to write new probability
/// distribution into
/// @note We have to use exponential distribution here, otherwise it's not
/// uniform
void sampleUniformSimplex(std::mt19937 &gen,
                          std::span<Probability> probabilities) {
  std::exponential_distribution<Probability> dist(1.0);
  std::for_each(probabilities.begin(), probabilities.end(),
                [&](Probability &val) { val = dist(gen); });
  Probability sum =
      std::accumulate(probabilities.begin(), probabilities.end(), 0.0);
  std::for_each(probabilities.begin(), probabilities.end(),
                [&](Probability &val) { val /= sum; });
}

} // namespace

CFR::CFR(const ExtensiveGame &game, uint32_t seed)
    : _game(game), _infoSetActionSpans(game),
      _currentStrategy(_game, _infoSetActionSpans, "p"),
      _strategySum(_game, _infoSetActionSpans, "sum"),
      _regrets(_game, _infoSetActionSpans, "regret"),
      _rewardsBuffer(_game, _infoSetActionSpans, "reward"), _iterationIndex(0) {
  std::mt19937 gen(seed);
  // Assign random probabilities to actions within each information set
  for (size_t infoSetIdx = 0; infoSetIdx < _game.infoSetsCount();
       ++infoSetIdx) {
    const auto infoSetId = static_cast<InformationSetId>(infoSetIdx);
    sampleUniformSimplex(gen, _currentStrategy[infoSetId]);
  }
  // Zero fill everything else
  std::fill(_strategySum.allValues().begin(), _strategySum.allValues().end(),
            0);
  std::fill(_regrets.allValues().begin(), _regrets.allValues().end(), 0);
  std::fill(_rewardsBuffer.allValues().begin(),
            _rewardsBuffer.allValues().end(), 0);
}

void CFR::updateStrategyWithRegretMatchingPlus() {
  for (size_t infoSetIdx = 0; infoSetIdx < _game.infoSetsCount();
       ++infoSetIdx) {
    const auto infoSet = static_cast<InformationSetId>(infoSetIdx);
    const std::span<Regret> regretsAtInfoSet = _regrets[infoSet];

    assert(!regretsAtInfoSet.empty() &&
           "Information sets need to have at least one action");

    // Regret-matching+ step - reset all regrets to be non-negative
    std::for_each(
        regretsAtInfoSet.begin(), regretsAtInfoSet.end(),
        [](Regret &regret) { regret = std::max<Regret>(0.0, regret); });

    std::span<Probability> actionProbabilitiesAtInfoSet =
        _currentStrategy[infoSet];

    Regret totalRegret =
        std::accumulate(regretsAtInfoSet.begin(), regretsAtInfoSet.end(), 0.0);
    if (totalRegret < kEqualProbabilityCutoff) {
      // No meaningful regrets for any of the actions, just assign 1/N to each
      // one
      std::fill(actionProbabilitiesAtInfoSet.begin(),
                actionProbabilitiesAtInfoSet.end(),
                1.0 / actionProbabilitiesAtInfoSet.size());
      continue;
    }

    // Normalize regrets to probabilities
    std::transform(
        regretsAtInfoSet.begin(), regretsAtInfoSet.end(),
        actionProbabilitiesAtInfoSet.begin(),
        [totalRegret](Regret regret) { return regret / totalRegret; });
  }
}

void CFR::updateStrategySum() {
  /// CFR+ weighing: multiply by iteration index to make later strategies weigh
  /// more
  std::transform(
      _strategySum.allValues().begin(), _strategySum.allValues().end(),
      _currentStrategy.allValues().begin(), _strategySum.allValues().begin(),
      [this](Probability actionProbSum, Probability currentActionProb) {
        return actionProbSum + currentActionProb * _iterationIndex;
      });
}

Reward CFR::visitGameState(NodeId nodeId, double p1Prob, double p2Prob,
                           double cProb) {
  const Node &node = _game[nodeId];
  if (node.isTerminal()) {
    return node.reward;
  } else if (node.isChance()) {
    std::span<const ChanceAlternative> alternatives = _game.alternatives(node);
    return std::accumulate(
        alternatives.begin(), alternatives.end(), 0.0,
        [this, p1Prob, p2Prob, cProb](Reward sum,
                                      ChanceAlternative alternative) {
          return sum + alternative.probability *
                           visitGameState(alternative.childIndex, p1Prob,
                                          p2Prob,
                                          cProb * alternative.probability);
        });
  }

  const InformationSetId infoSetId = node.infoSetID;
  const InformationSet &infoSet = _game[infoSetId];
  const PlayerId player = infoSet.player;
  const std::span<const NodeId> children = _game.children(node);
  const std::span<const Probability> strategyAtInfoSet =
      _currentStrategy[infoSetId];
  const std::span<Reward> regretsAtInfoSet = _regrets[infoSetId];
  const std::span<Reward> rewardsScratchPadAtInfoSet =
      _rewardsBuffer[infoSetId];

  // Calculate rewards for each action (and update regrets for child nodes) and
  // reward for the strategy
  Reward p1RewardFromStrategy = 0.0;
  for (size_t actionIdx = 0; actionIdx < strategyAtInfoSet.size();
       ++actionIdx) {
    const double actionProb = strategyAtInfoSet[actionIdx];
    rewardsScratchPadAtInfoSet[actionIdx] = visitGameState(
        children[actionIdx],
        (player == PlayerId::First ? p1Prob * actionProb : p1Prob),
        (player == PlayerId::Second ? p2Prob * actionProb : p2Prob), cProb);
    p1RewardFromStrategy += actionProb * rewardsScratchPadAtInfoSet[actionIdx];
  }

  // Accumulate regrets for each action.
  for (size_t actionIdx = 0; actionIdx < strategyAtInfoSet.size();
       ++actionIdx) {
    const Regret p1UnweighedActionRegret =
        rewardsScratchPadAtInfoSet[actionIdx] - p1RewardFromStrategy;
    const Regret actionRegret =
        cProb * (player == PlayerId::First ? p1UnweighedActionRegret * p2Prob
                                           : -p1UnweighedActionRegret * p1Prob);
    regretsAtInfoSet[actionIdx] += actionRegret;
  }

  return p1RewardFromStrategy;
}

void CFR::runIteration() {
  _iterationIndex++;
  // Accumulate regrets for each node
  visitGameState(NodeId::Root, 1.0, 1.0, 1.0);
  // Accumulate average strategies
  updateStrategySum();
  // Compute a new strategy via regret matching
  updateStrategyWithRegretMatchingPlus();
}

StrategyTuple CFR::averageStrategy() {
  StrategyTuple result(_game, _infoSetActionSpans, "p_avg");
  // Copy strategy sum and normalize probabilities at all information set
  // (mixing all strategy CFR+ came up with)
  std::copy(_strategySum.allValues().begin(), _strategySum.allValues().end(),
            result.allValues().begin());

  for (std::span<Probability> strategySumAtInfoSet :
       result.informationSetSpans()) {
    Probability sum = std::accumulate(strategySumAtInfoSet.begin(),
                                      strategySumAtInfoSet.end(), 0.0);
    if (sum < kEqualProbabilityCutoff) {
      double uniform = 1.0 / strategySumAtInfoSet.size();
      std::fill(strategySumAtInfoSet.begin(), strategySumAtInfoSet.end(),
                uniform);
      continue;
    }
    std::for_each(strategySumAtInfoSet.begin(), strategySumAtInfoSet.end(),
                  [sum](Probability &val) { val /= sum; });
  }

  return result;
}

GameDump CFR::gameDump() {
  return GameDump(_game)
      .withInfoSetActionTable(_currentStrategy)
      .withInfoSetActionTable(_strategySum)
      .withInfoSetActionTable(_regrets)
      .withInfoSetActionTable(_rewardsBuffer);
}

CFRSolutionSummary CFR::solutionSummary() {
  NodesInInfoSet nodeInInfoSet(_game);
  StrategyTuple avgStrategy = averageStrategy();
  ReachProbabilities reachProbs(_game, avgStrategy);

  ExploitabilityReport report =
      analyzeExploitability(_game, avgStrategy, nodeInInfoSet, reachProbs);

  CFRSolutionSummary summary{.averageStrategy{std::move(avgStrategy)},
                             .exploitabilityReport{report}};
  return summary;
}

} // namespace games
