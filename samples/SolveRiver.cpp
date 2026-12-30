#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <vector>

#include <games/CFR.hpp>
#include <poker/PokerGame.hpp>

int main() {
  using namespace poker;

  CardSet board;
  board.insertCard(Card(Rank::Two, Suit::Clubs));
  board.insertCard(Card(Rank::Seven, Suit::Diamonds));
  board.insertCard(Card(Rank::Eight, Suit::Hearts));
  board.insertCard(Card(Rank::Nine, Suit::Spades));
  board.insertCard(Card(Rank::Ten, Suit::Clubs));

  Range oop;
  oop.setHandProbability(
      Combo(Card(Rank::Jack, Suit::Clubs), Card(Rank::Queen, Suit::Diamonds)),
      0.5);
  oop.setHandProbability(
      Combo(Card(Rank::Ace, Suit::Hearts), Card(Rank::King, Suit::Diamonds)),
      0.5);
  Range ip;
  ip.setHandProbability(
      Combo(Card(Rank::Jack, Suit::Hearts), Card(Rank::Six, Suit::Spades)),
      0.5);
  ip.setHandProbability(
      Combo(Card(Rank::Six, Suit::Diamonds), Card(Rank::Five, Suit::Spades)),
      0.5);

  const StateInfo state(Street::River, board, 10.0, {100.0, 100.0}, 0.0,
                        PokerPlayer::OP);
  const StreetActions river(false, {0.5}, {0.5}, {});
  const games::ExtensiveGame game = poker::poker({state, oop, ip}, {{}, {}, river});
  constexpr unsigned seed = 42;
  constexpr std::array checkpoints{1, 10, 100, 1000, 10000, 100000};
  games::CFR solver(game, seed);

  std::cout << "Heads-up hold'em river | Board: 2c 7d 8h 9s Tc\n"
            << "OOP: JcQd / AhKd | IP: Jh6s / 6d5s (equal weights)\n"
            << "Starting pot: 10 | Stacks: 100 each | Bet: 5 | Raises: off\n"
            << "Nodes: " << game.nodesCount()
            << " | Information sets: " << game.infoSetsCount()
            << " | CFR seed: " << seed << "\n\n"
            << "Iterations    Best-response gap (payoff units)\n"
            << std::fixed << std::setprecision(6);

  int iterations = 0;
  for (int checkpoint : checkpoints) {
    for (; iterations < checkpoint; ++iterations) {
      solver.runIteration();
    }
    const auto summary = solver.solutionSummary();
    const auto gap = summary.exploitabilityReport.totalExploitability();
    std::cout << std::setw(10) << checkpoint << "    " << gap << '\n';
    if (!std::isfinite(gap) || gap < -1e-4f ||
        (checkpoint == checkpoints.back() && gap > 0.10f)) {
      std::cerr << "Best-response gap outside the expected range\n";
      return 1;
    }
  }

  // Identify the four decision spots in this fixed tree. The chance branches
  // differ in private hands, so multiple information sets can share a label.
  struct Decision {
    std::string_view spot;
    std::string_view first;
    std::string_view second;
  };
  std::vector<Decision> decisions(game.infoSetsCount());
  auto label = [&](games::NodeId node, Decision decision) {
    decisions[static_cast<std::size_t>(game[node].infoSetID)] = decision;
  };
  for (const auto &deal : game.alternatives(games::NodeId::Root)) {
    const auto opening = deal.childIndex;
    const auto ipAfterCheck = game.children(opening)[0];
    label(opening, {"OOP opens", "check", "bet"});
    label(ipAfterCheck, {"IP after check", "check", "bet"});
    label(game.children(opening)[1], {"IP facing bet", "fold", "call"});
    label(game.children(ipAfterCheck)[1], {"OOP facing bet", "fold", "call"});
  }

  const auto strategy = solver.averageStrategy();
  std::cout << "\nWeighted average strategy (one row per private-hand "
               "information set)\n";
  for (std::size_t i = 0; i < decisions.size(); ++i) {
    const auto &[spot, first, second] = decisions[i];
    const auto probabilities = strategy[static_cast<games::InformationSetId>(i)];
    if (spot.empty() || probabilities.size() != 2 ||
        !std::isfinite(probabilities[0]) || !std::isfinite(probabilities[1]) ||
        probabilities[0] < 0 || probabilities[1] < 0 ||
        std::abs(probabilities[0] + probabilities[1] - 1.0f) > 1e-5f) {
      std::cerr << "Invalid strategy at information set " << i << '\n';
      return 1;
    }
    std::cout << '#' << i << ' ' << spot << " | " << first << ' '
              << probabilities[0] << " | " << second << ' '
              << probabilities[1] << '\n';
  }
}
