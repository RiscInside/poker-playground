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

  StateInfo state(Street::River,                       // street
                  board,                               // board
                  20.0,                                // pot
                  std::array<double, 2>{100.0, 100.0}, // stacks OP/IP
                  0.0,                                 // toCall
                  PokerPlayer::IP                      // toAct
  );

  // Define very small ranges: one combo each, disjoint from the board
  Range opRange;
  Range ipRange;
  opRange.setHandProbability(
      Combo(Card(Rank::Ace, Suit::Hearts), Card(Rank::King, Suit::Diamonds)),
      1.0);
  ipRange.setHandProbability(
      Combo(Card(Rank::Queen, Suit::Clubs), Card(Rank::Jack, Suit::Hearts)),
      1.0);

  // Actions: keep it simple on the river (allow a half-pot bet and all-in)
  StreetActions flopActs; // defaults
  StreetActions turnActs; // defaults
  StreetActions riverActs(/*allin*/ true, /*donk*/ {}, /*bet*/ {1.0},
                          /*raise*/ {});
  ActionsConfig actions(flopActs, turnActs, riverActs);

  StartConfig start(state, opRange, ipRange);

  games::ExtensiveGame pokerGame = poker::poker(start, actions);
  std::cout << pokerGame;
}
