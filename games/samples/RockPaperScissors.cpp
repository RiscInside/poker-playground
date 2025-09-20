#include <games/samples/RockPaperScissors.hpp>

namespace games::samples {

ExtensiveGame rockPaperScissors() {
  ExtensiveGame result(2); // two players

  auto Player1 = static_cast<PlayerId>(0);
  auto Player2 = static_cast<PlayerId>(1);

  NodeId Player1Move = result.newInternalNode(Player1, 3);

  // Second player is making their choice before first player's choice is known,
  // so all three nodes must share one information set with 3 actions
  InformationSetId Player2Move = result.newInformationSetFor(Player2, 3);

  {
    NodeId Player1R_Player2Move = result.putAsNthChild(
        Player1Move, 0, result.newInternalNode(Player2Move));
    result.setChildren(Player1R_Player2Move,
                       {/* RR */ result.newTerminalNode({0.0f, 0.0f}),
                        /* RP */ result.newTerminalNode({-1.0f, 1.0f}),
                        /* RS */ result.newTerminalNode({1.0f, -1.0f})});
  }

  {
    NodeId Player1P_Player2Move = result.putAsNthChild(
        Player1Move, 1, result.newInternalNode(Player2Move));
    result.setChildren(Player1P_Player2Move,
                       {/* PR */ result.newTerminalNode({1.0f, -0.0f}),
                        /* PP */ result.newTerminalNode({0.0f, 0.0f}),
                        /* PS */ result.newTerminalNode({-1.0f, 1.0f})});
  }

  {
    NodeId Player1S_Player2Move = result.putAsNthChild(
        Player1Move, 2, result.newInternalNode(Player2Move));
    result.setChildren(Player1S_Player2Move,
                       {/* SR */ result.newTerminalNode({-1.0f, 1.0f}),
                        /* SP */ result.newTerminalNode({1.0f, -1.0f}),
                        /* SS */ result.newTerminalNode({0.0f, 0.0f})});
  }

  return result;
}

} // namespace games::samples
