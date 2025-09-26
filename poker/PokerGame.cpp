#pragma once

#include <poker/Combinations.hpp>
#include <poker/PokerGame.hpp>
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
  games::PlayerId player;
  Combo hand; // acting player's private hand
  Street street;
  CardSet board; // public board
  double pot;
  double toCall;
  double stacks[2];

  bool operator==(const InfoSetKey &other) const noexcept {
    return player == other.player && hand == other.hand &&
           street == other.street && board.raw == other.board.raw &&
           pot == other.pot && toCall == other.toCall &&
           stacks[0] == other.stacks[0] && stacks[1] == other.stacks[1];
  }
};

struct InfoSetKeyHash {
  std::size_t operator()(const InfoSetKey &k) const noexcept {
    auto hash_combine = [](std::size_t &seed, std::size_t v) {
      seed ^= v + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
    };

    std::size_t seed = 0;
    hash_combine(seed, std::hash<uint8_t>{}(static_cast<uint8_t>(k.player)));
    hash_combine(seed, std::hash<poker::Combo>{}(k.hand));
    hash_combine(seed, std::hash<uint8_t>{}(static_cast<uint8_t>(k.street)));
    hash_combine(seed, std::hash<uint64_t>{}(k.board.raw));
    hash_combine(seed, std::hash<double>{}(k.pot));
    hash_combine(seed, std::hash<double>{}(k.toCall));
    hash_combine(seed, std::hash<double>{}(k.stacks[0]));
    hash_combine(seed, std::hash<double>{}(k.stacks[1]));
    return seed;
  }
};

static games::NodeId processNode(
    games::ExtensiveGame &game, const StateInfo &state,
    const ActionsConfig &cfg, const Combo &opHand, const Combo &ipHand,
    std::unordered_map<InfoSetKey, games::InformationSetId, InfoSetKeyHash>
        &infoSets,
    const double &initialPot) {
  // Terminal: compute payoff
  if (state.toAct == PokerPlayer::Terminal) {
    double pot = state.pot;
    // Default: split equally if unknown
    double opPay;
    double ipPay;
    double initialStack =
        (pot + state.stacks[0] + state.stacks[1] - initialPot) / 2.0;

    if (state.pot == 0) { // Folded
      opPay = (state.stacks[0] - initialStack);
      ipPay = (state.stacks[1] - initialStack);
    } else { // Showdown
      int opScore = evaluateHighCard(opHand, state.board);
      int ipScore = evaluateHighCard(ipHand, state.board);
      if (opScore > ipScore) {
        opPay = pot + state.stacks[0] - initialStack;
        ipPay = state.stacks[1] - initialStack;
      } else if (ipScore > opScore) {
        opPay = state.stacks[0] - initialStack;
        ipPay = pot + state.stacks[1] - initialStack;
      } else {
        opPay = pot / 2.0;
        ipPay = pot / 2.0;
      }
    }

    auto t = game.newTerminalNode();
    game.setRewards(t, {static_cast<games::Reward>(opPay),
                        static_cast<games::Reward>(ipPay)});
    return t;
  }

  // Chance: deal next card
  if (state.toAct == PokerPlayer::Chance) {
    // Enumerate all remaining cards not in board or either player's hand
    CardSet deck = CardSet::FULL();
    deck.removeSet(state.board);
    deck.removeHand(opHand);
    deck.removeHand(ipHand);
    std::vector<Card> avail = deck.toVector();
    avail.reserve(deck.size());

    auto chance = game.newChanceNode(avail.size());
    games::Probability p = static_cast<games::Probability>(
        1.0f / static_cast<float>(avail.size()));
    for (size_t i = 0; i < avail.size(); ++i) {
      StateInfo ns = nextStreet(state, avail[i]);
      auto child =
          processNode(game, ns, cfg, opHand, ipHand, infoSets, initialPot);
      game.putAsNthChoice(chance, i, p, child);
    }
    return chance;
  }

  // Internal decision node for OP or IP
  auto indices = getActionIndices(state, cfg);
  auto playerId =
      static_cast<games::PlayerId>(state.toAct == PokerPlayer::OP ? 0 : 1);

  // Build information set key based on what the acting player observes
  Combo myHand = static_cast<uint8_t>(playerId) == 0 ? opHand : ipHand;
  InfoSetKey key{playerId,
                 myHand,
                 state.street,
                 state.board,
                 state.pot,
                 state.toCall,
                 {state.stacks[0], state.stacks[1]}};

  games::InformationSetId infoId;
  auto itInfo = infoSets.find(key);
  if (itInfo == infoSets.end()) {
    infoId = game.newInformationSetFor(playerId,
                                       static_cast<uint8_t>(indices.size()));
    infoSets.emplace(key, infoId);
  } else {
    infoId = itInfo->second;
  }

  auto node = game.newInternalNode(infoId);

  for (size_t i = 0; i < indices.size(); ++i) {
    int actionIdx = indices[i];
    StateInfo ns = progressState(state, actionIdx, cfg);

    // Continue recursion (either next player action or chance)
    auto child =
        processNode(game, ns, cfg, opHand, ipHand, infoSets, initialPot);
    game.putAsNthChild(node, i, child);
  }

  return node;
}
games::ExtensiveGame poker(StartConfig startState, ActionsConfig actions) {
  double initialPot = startState.initialState.pot;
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

  auto op = static_cast<games::PlayerId>(0);
  auto ip = static_cast<games::PlayerId>(1);

  StateInfo currentState = startState.initialState;

  std::unordered_map<InfoSetKey, games::InformationSetId, InfoSetKeyHash>
      infoSets;

  games::NodeId root =
      result.newChanceNode(static_cast<uint32_t>(handProbs.size()));

  games::InformationSetId GameStartOP = result.newInformationSetFor(
      op, startState.opRange.handProbabilities.size());

  games::InformationSetId GameStartIP = result.newInformationSetFor(
      ip, startState.ipRange.handProbabilities.size());

  games::PlayerId currentPlayerId =
      static_cast<games::PlayerId>(currentState.toAct);

  auto curHands = getPossibleHands(handProbs, currentPlayerId);
  size_t altIdx = 0;

  for (const auto &hand : curHands) {
    auto opponentHands =
        getPossibleOpponentHands(handProbs, currentPlayerId, hand);
    games::InformationSetId currentInfoSetId =
        result.newInformationSetFor(currentPlayerId, opponentHands.size());

    for (const auto &opponentHand : opponentHands) {
      Combo opHandActual =
          static_cast<uint8_t>(currentPlayerId) == 0 ? hand : opponentHand;
      Combo ipHandActual =
          static_cast<uint8_t>(currentPlayerId) == 0 ? opponentHand : hand;
      games::NodeId currNode =
          processNode(result, currentState, actions, opHandActual, ipHandActual,
                      infoSets, initialPot);
      Probability prob = static_cast<uint8_t>(currentPlayerId) == 0
                             ? handProbs[{hand, opponentHand}]
                             : handProbs[{opponentHand, hand}];
      result.putAsNthChoice(root, altIdx++,
                            static_cast<games::Probability>(prob), currNode);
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