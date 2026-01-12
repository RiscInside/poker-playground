#pragma once

#include <algorithm>
#include <array>
#include <cassert>
#include <execution>
#include <mutex>
#include <poker/Combinations.hpp>
#include <poker/PokerGame.hpp>
#include <thread>
#include <unordered_map>
#include <unordered_set>

namespace poker {

std::unordered_map<std::pair<Combo, Combo>, Probability, ComboPairHash>
combineSuitMapping(
    std::unordered_map<std::pair<Combo, Combo>, Probability, ComboPairHash>
        hands,
    std::unordered_map<Suit, Suit> &suitMapping);
std::unordered_set<Combo>
getPossibleHands(const std::unordered_map<std::pair<Combo, Combo>, Probability,
                                          ComboPairHash> &handProbs,
                 const games::PlayerId &player);
std::unordered_set<Combo> getPossibleOpponentHands(
    const std::unordered_map<std::pair<Combo, Combo>, Probability,
                             ComboPairHash> &handProbs,
    const games::PlayerId &player, const Combo &hand);

struct InfoSetKey {
  Combo hand;                          // acting player's private hand
  std::vector<uint8_t> actionHistory;  // sequence of chosen action indices
  std::vector<uint8_t> turnRiverCards; // raw card ids for turn/river (sorted)

  bool operator==(const InfoSetKey &other) const noexcept {
    return hand == other.hand && actionHistory == other.actionHistory &&
           turnRiverCards == other.turnRiverCards;
  }
};

struct InfoSetKeyHash {
  std::size_t operator()(const InfoSetKey &k) const noexcept {
    auto hash_combine = [](std::size_t &seed, std::size_t v) {
      seed ^= v + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
    };

    std::size_t seed = 0;
    hash_combine(seed, std::hash<poker::Combo>{}(k.hand));
    for (uint8_t a : k.actionHistory) {
      hash_combine(seed, std::hash<uint8_t>{}(a));
    }
    for (uint8_t c : k.turnRiverCards) {
      hash_combine(seed, std::hash<uint8_t>{}(c));
    }
    return seed;
  }
};

struct GameLocks {
  std::mutex gameMutex;
};

static games::NodeId processNode(
    games::ExtensiveGame &game, const StateInfo &state,
    const ActionsConfig &cfg, const Combo &opHand, const Combo &ipHand,
    std::unordered_map<InfoSetKey, games::InformationSetId, InfoSetKeyHash>
        &infoSets,
    std::vector<uint8_t> &turnRiverCards, std::vector<uint8_t> &actionHistory,
    const double &initialPot, const RakeConfig &rakeConfig,
    std::mutex &infoSetMutex, GameLocks &gameLock) {

  // Terminal: compute payoff
  if (state.toAct == PokerPlayer::Terminal) {
    double pot = state.pot;
    // Default: split equally if unknown
    double opPay;
    double ipPay;
    double initialStack =
        (pot + state.stacks[0] + state.stacks[1] - initialPot) / 2.0;
    double rakeAmount = 0.0;
    double potBeforeFold = pot + std::abs(state.stacks[0] - state.stacks[1]);

    if (rakeConfig.isRakeEnabled()) {
      rakeAmount = potBeforeFold * static_cast<double>(rakeConfig.rake);
      if (rakeConfig.rakeCap > 0.0f) {
        rakeAmount =
            std::min(rakeAmount, static_cast<double>(rakeConfig.rakeCap));
      }
    }

    if (state.pot == 0) { // Folded
      if (state.stacks[0] > state.stacks[1]) {
        opPay = (state.stacks[0] - initialStack - rakeAmount);
        ipPay = (state.stacks[1] - initialStack);
      } else {
        opPay = (state.stacks[0] - initialStack);
        ipPay = (state.stacks[1] - initialStack - rakeAmount);
      }
    } else { // Showdown
      unsigned int opScore = evaluateWithSevenEval(opHand, state.board);
      unsigned int ipScore = evaluateWithSevenEval(ipHand, state.board);
      if (opScore > ipScore) {
        opPay = pot + state.stacks[0] - initialStack - rakeAmount;
        ipPay = state.stacks[1] - initialStack;
      } else if (ipScore > opScore) {
        opPay = state.stacks[0] - initialStack;
        ipPay = pot + state.stacks[1] - initialStack - rakeAmount;
      } else {
        opPay = pot / 2.0 + state.stacks[0] - initialStack - rakeAmount / 2.0;
        ipPay = pot / 2.0 + state.stacks[1] - initialStack - rakeAmount / 2.0;
      }
    }

    games::NodeId t;
    {
      std::unique_lock<std::mutex> lock(gameLock.gameMutex);
      t = game.newTerminalNode();
      game.setRewards(t, {static_cast<games::Reward>(opPay),
                          static_cast<games::Reward>(ipPay)});
    }
    return t;
  }

  // Chance: deal next card with suit symmetry
  if (state.toAct == PokerPlayer::Chance) {
    // Enumerate all remaining cards not in board or either player's hand
    CardSet deck = CardSet::FULL();
    deck.removeSet(state.board);
    deck.removeHand(opHand);
    deck.removeHand(ipHand);
    std::vector<Card> avail = deck.toVector();

    // Compute which suits are already seen on board or in private hands
    std::array<bool, 4> seen{};
    for (const Card &c : state.board.toVector()) {
      seen[static_cast<uint8_t>(c.suit())] = true;
    }
    seen[static_cast<uint8_t>(opHand.first.suit())] = true;
    seen[static_cast<uint8_t>(opHand.second.suit())] = true;
    seen[static_cast<uint8_t>(ipHand.first.suit())] = true;
    seen[static_cast<uint8_t>(ipHand.second.suit())] = true;
    uint8_t seenCount = 0;

    for (auto const &i : seen) {
      if (i) {
        seenCount++;
      }
    }

    // Group available cards by suit
    std::unordered_map<Card, uint8_t> groups;

    for (const Card &c : avail) {
      uint8_t r = static_cast<uint8_t>(c.rank());
      uint8_t s = static_cast<uint8_t>(c.suit());
      Suit suit = static_cast<Suit>(seen[s] ? s : seenCount);
      Card curCard(c.rank(), suit);
      auto it = groups.find(curCard);
      if (it == groups.end()) {
        groups.emplace(curCard, 1);
      } else {
        it->second += 1;
      }
    }

    // Create chance node with one child per equivalence class
    games::NodeId chance;
    {
      std::unique_lock<std::mutex> lock(gameLock.gameMutex);
      chance = game.newChanceNode(groups.size());
    }

    size_t altIdx = 0;
    for (const auto &it : groups) {
      assert(it.first.raw < 64);
      games::Probability p = static_cast<games::Probability>(
          static_cast<double>(it.second) / static_cast<double>(avail.size()));

      StateInfo ns = nextStreet(state, it.first);
      turnRiverCards.push_back(it.first.raw);
      auto child = processNode(game, ns, cfg, opHand, ipHand, infoSets,
                               turnRiverCards, actionHistory, initialPot,
                               rakeConfig, infoSetMutex, gameLock);
      {
        std::unique_lock<std::mutex> lock(gameLock.gameMutex);
        game.putAsNthChoice(chance, altIdx++, p, child);
      }
      turnRiverCards.pop_back();
    }

    return chance;
  }

  // Internal decision node for OP or IP
  auto indices = getActionIndices(state, cfg);
  auto playerId =
      static_cast<games::PlayerId>(state.toAct == PokerPlayer::OP ? 0 : 1);

  // Build information set key: action history, private hand, and turn/river
  Combo myHand = static_cast<uint8_t>(playerId) == 0 ? opHand : ipHand;
  InfoSetKey key{myHand, actionHistory, turnRiverCards};

  games::InformationSetId infoId;
  {
    std::scoped_lock both(gameLock.gameMutex, infoSetMutex);
    auto itInfo = infoSets.find(key);
    if (itInfo == infoSets.end()) {
      infoId = game.newInformationSetFor(playerId,
                                         static_cast<uint8_t>(indices.size()));
      infoSets.emplace(key, infoId);
    } else {
      infoId = itInfo->second;
      assert(indices.size() == game[infoId].actionsCount);
    }
  }

  games::NodeId node;
  {
    std::unique_lock<std::mutex> lock(gameLock.gameMutex);
    node = game.newInternalNode(infoId);
  }

  for (size_t i = 0; i < indices.size(); ++i) {
    int actionIdx = indices[i];
    StateInfo ns = progressState(state, actionIdx, cfg);

    // Continue recursion (either next player action or chance)
    actionHistory.push_back(indices[i]);
    auto child = processNode(game, ns, cfg, opHand, ipHand, infoSets,
                             turnRiverCards, actionHistory, initialPot,
                             rakeConfig, infoSetMutex, gameLock);
    actionHistory.pop_back();
    {
      std::unique_lock<std::mutex> lock(gameLock.gameMutex);
      game.putAsNthChild(node, i, child);
    }
  }

  return node;
}
games::ExtensiveGame poker(StartConfig startState, ActionsConfig actions) {
  double initialPot = startState.initialState.pot;
  RakeConfig rakeConfig = startState.rakeConfig;
  std::unordered_map<Suit, Suit> suitMapping;
  std::vector<Card> boardCards = startState.initialState.board.toVector();
  std::sort(
      boardCards.begin(), boardCards.end(),
      [](const Card &c1, const Card c2) { return c1.rank() > c2.rank(); });

  // Map board suits to FirstSeen, SecondSeen, ...
  for (auto c : boardCards) {
    auto it = suitMapping.find(c.suit());
    if (it == suitMapping.end()) {
      suitMapping[c.suit()] = static_cast<Suit>(suitMapping.size());
    }
  }

  std::unordered_map<std::pair<Combo, Combo>, Probability, ComboPairHash>
      handProbs =
          computeJointProbabilities(startState.initialState.board,
                                    startState.opRange, startState.ipRange);

  handProbs = combineSuitMapping(handProbs, suitMapping);

  games::ExtensiveGame result(2); // two players
  GameLocks locks;

  auto op = static_cast<games::PlayerId>(0);
  auto ip = static_cast<games::PlayerId>(1);

  StateInfo currentState = startState.initialState;

  std::unordered_map<InfoSetKey, games::InformationSetId, InfoSetKeyHash>
      infoSets;
  std::mutex infoSetMutex;

  games::PlayerId currentPlayerId =
      static_cast<games::PlayerId>(currentState.toAct);

  auto curHands = getPossibleHands(handProbs, currentPlayerId);

  std::vector<std::tuple<Combo, Combo, Probability, size_t>> workItems;
  workItems.reserve(handProbs.size());
  size_t idx = 0;
  for (const auto &hand : curHands) {
    auto opponentHands =
        getPossibleOpponentHands(handProbs, currentPlayerId, hand);
    for (const auto &opponentHand : opponentHands) {
      Probability prob = static_cast<uint8_t>(currentPlayerId) == 0
                             ? handProbs.at({hand, opponentHand})
                             : handProbs.at({opponentHand, hand});
      workItems.emplace_back(hand, opponentHand, prob, idx++);
    }
  }

  // Create root chance node sized to actual number of work items
  games::NodeId root;
  {
    std::unique_lock<std::mutex> lock(locks.gameMutex);
    root = result.newChanceNode(static_cast<uint32_t>(workItems.size()));
  }

  std::vector<Choice> computed(workItems.size());

  std::for_each(
      std::execution::par, workItems.begin(), workItems.end(),
      [&](const auto &item) {
        auto [hand, opponentHand, prob, myIdx] = item;

        std::vector<uint8_t> actionHistory;
        std::vector<uint8_t> turnRiverCards;

        Combo opHandActual =
            static_cast<uint8_t>(currentPlayerId) == 0 ? hand : opponentHand;
        Combo ipHandActual =
            static_cast<uint8_t>(currentPlayerId) == 0 ? opponentHand : hand;

        games::NodeId currNode =
            processNode(result, currentState, actions, opHandActual,
                        ipHandActual, infoSets, turnRiverCards, actionHistory,
                        initialPot, rakeConfig, infoSetMutex, locks);

        computed[myIdx] = {static_cast<games::Probability>(prob), currNode};
      });
  {
    std::unique_lock<std::mutex> lock(locks.gameMutex);
    size_t altIdx = 0;
    for (const auto &it : computed) {
      result.putAsNthChoice(root, altIdx++, it.prob, it.node);
    }
  }
  return result;
}

std::unordered_map<std::pair<Combo, Combo>, Probability, ComboPairHash>
combineSuitMapping(
    std::unordered_map<std::pair<Combo, Combo>, Probability, ComboPairHash>
        hands,
    std::unordered_map<Suit, Suit> &suitMapping) {
  std::unordered_map<std::pair<Combo, Combo>, Probability, ComboPairHash>
      result;
  for (const auto &[handPair, prob] : hands) {
    Combo handA = handPair.first;
    Combo handB = handPair.second;
    Card newA1 = handA.first;
    Card newA2 = handA.second;
    Card newB1 = handB.first;
    Card newB2 = handB.second;
    auto it = suitMapping.find(newA1.suit());
    if (it != suitMapping.end()) {
      newA1.setSuit(it->second);
    } else {
      suitMapping[newA1.suit()] = static_cast<Suit>(suitMapping.size());
      newA1.setSuit(suitMapping[newA1.suit()]);
    }
    it = suitMapping.find(newA2.suit());
    if (it != suitMapping.end()) {
      newA2.setSuit(it->second);
    } else {
      suitMapping[newA2.suit()] = static_cast<Suit>(suitMapping.size());
      newA2.setSuit(suitMapping[newA2.suit()]);
    }
    it = suitMapping.find(newB1.suit());
    if (it != suitMapping.end()) {
      newB1.setSuit(it->second);
    } else {
      suitMapping[newB1.suit()] = static_cast<Suit>(suitMapping.size());
      newB1.setSuit(suitMapping[newB1.suit()]);
    }
    it = suitMapping.find(newB2.suit());
    if (it != suitMapping.end()) {
      newB2.setSuit(it->second);
    } else {
      suitMapping[newB2.suit()] = static_cast<Suit>(suitMapping.size());
      newB2.setSuit(suitMapping[newB2.suit()]);
    }
    result[{Combo(newA1, newA2), Combo(newB1, newB2)}] += prob;
  }
  return result;
}

std::unordered_set<Combo>
getPossibleHands(const std::unordered_map<std::pair<Combo, Combo>, Probability,
                                          ComboPairHash> &handProbs,
                 const games::PlayerId &player) {
  std::unordered_set<Combo> hands;

  if (static_cast<uint8_t>(player) == 0) {
    for (const auto &[handPair, prob] : handProbs) {
      hands.insert(handPair.first);
    }
  } else {

    for (const auto &[handPair, prob] : handProbs) {
      hands.insert(handPair.second);
    }
  }

  return hands;
}

std::unordered_set<Combo> getPossibleOpponentHands(
    const std::unordered_map<std::pair<Combo, Combo>, Probability,
                             ComboPairHash> &handProbs,
    const games::PlayerId &player, const Combo &hand) {
  std::unordered_set<Combo> hands;

  if (static_cast<uint8_t>(player) == 0) {
    for (const auto &[handPair, prob] : handProbs) {
      if (handPair.first == hand) {
        hands.insert(handPair.second);
      }
    }
  } else {
    for (const auto &[handPair, prob] : handProbs) {
      if (handPair.second == hand) {
        hands.insert(handPair.first);
      }
    }
  }

  return hands;
}

} // namespace poker
