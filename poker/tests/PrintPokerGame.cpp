#include <iostream>

#include <poker/Card.hpp>
#include <poker/PokerGame.hpp>

int main() {
  using namespace poker;

  // Build a simple river situation
  CardSet board;
  board.insertCard(Card(Rank::Two, Suit::Clubs));
  board.insertCard(Card(Rank::Seven, Suit::Diamonds));
  board.insertCard(Card(Rank::Eight, Suit::Hearts));
  board.insertCard(Card(Rank::Nine, Suit::Spades));
  board.insertCard(Card(Rank::Ten, Suit::Clubs));

  RakeConfig rakeConfig(0.05f, 3.0f); // 5% rake up to 3bb

  StateInfo state(Street::River,                       // street
                  board,                               // board
                  10.0,                                // pot
                  std::array<double, 2>{100.0, 100.0}, // stacks OP/IP
                  0.0,                                 // toCall
                  PokerPlayer::OP                      // toAct
  );

  // Define very small ranges: one combo each, disjoint from the board
  Range opRange;
  Range ipRange;
  opRange.setHandProbability(
      Combo(Card(Rank::Ace, Suit::Hearts), Card(Rank::King, Suit::Diamonds)),
      0.5);
  opRange.setHandProbability(
      Combo(Card(Rank::Ace, Suit::Diamonds), Card(Rank::King, Suit::Diamonds)),
      0.5);
  ipRange.setHandProbability(
      Combo(Card(Rank::Queen, Suit::Clubs), Card(Rank::Jack, Suit::Hearts)),
      0.5);
  ipRange.setHandProbability(
      Combo(Card(Rank::Queen, Suit::Hearts), Card(Rank::Jack, Suit::Hearts)),
      0.5);

  // Actions: keep it simple on the river (allow a half-pot bet and all-in)
  StreetActions flopActs(/*allin*/ true, /*donk*/ {}, /*bet*/ {0.25, 0.75},
                         /*raise*/ {2.0});
  StreetActions turnActs(/*allin*/ true, /*donk*/ {0.3}, /*bet*/ {0.75},
                         /*raise*/ {2.0});
  StreetActions riverActs(/*allin*/ true, /*donk*/ {}, /*bet*/ {1.0},
                          /*raise*/ {2.0});
  ActionsConfig actions(flopActs, turnActs, riverActs);

  StartConfig start(state, opRange, ipRange, rakeConfig);

  games::ExtensiveGame pokerGame = poker::poker(start, actions);
  std::cout << pokerGame;
}
