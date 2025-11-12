#include <cassert>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <poker/Card.hpp>
#include <poker/GameState.hpp>
#include <poker/Range.hpp>

using namespace poker;

int main() {
  // ----- Setup board -----
  CardSet board;
  board.insertCard(Card(Rank::Ace, Suit::Spades));
  board.insertCard(Card(Rank::King, Suit::Diamonds));
  board.insertCard(Card(Rank::Two, Suit::Hearts));

  // ----- Player ranges -----
  Range rangeA;
  rangeA.setHandProbability(
      Combo(Card(Rank::Ace, Suit::Hearts), Card(Rank::King, Suit::Hearts)),
      0.9);
  rangeA.setHandProbability(
      Combo(Card(Rank::Seven, Suit::Clubs), Card(Rank::Seven, Suit::Diamonds)),
      0.6);

  Range rangeB;
  rangeB.setHandProbability(
      Combo(Card(Rank::Ace, Suit::Diamonds), Card(Rank::King, Suit::Clubs)),
      0.4);
  rangeB.setHandProbability(
      Combo(Card(Rank::Seven, Suit::Hearts), Card(Rank::Seven, Suit::Spades)),
      0.1);
  rangeB.setHandProbability(
      Combo(Card(Rank::Queen, Suit::Spades), Card(Rank::Jack, Suit::Spades)),
      0.5);

  // ----- Compute joint probabilities -----
  auto joint = computeJointProbabilities(board, rangeA, rangeB);

  // ----- Check normalization -----
  double total = 0.0;
  for (const auto &kv : joint)
    total += kv.second;
  std::cout << std::fixed << std::setprecision(6);
  std::cout << "Total probability = " << total << "\n";
  assert(std::fabs(total - 1.0) < 1e-9 && "Probabilities should sum to 1");

  // ----- Print results -----
  std::cout << "Valid joint hand pairs:\n";
  for (const auto &[pair, prob] : joint) {
    std::cout << pair.first << "  vs  " << pair.second << "  =>  " << prob
              << "\n";
  }

  std::cout << "\nTest finished successfully.\n";
  return 0;
}
