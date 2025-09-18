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
    NodeId Player1R_Player2Move = result.newInternalNode(Player2Move);
    result.children(Player1Move)[0] = Player1R_Player2Move;
    result.children(Player1R_Player2Move)[0] = // RR
        result.newTerminalNodeWithRewards<2>({0.0f, 0.0f});
    result.children(Player1R_Player2Move)[1] = // RP
        result.newTerminalNodeWithRewards<2>({-1.0f, 1.0f});
    result.children(Player1R_Player2Move)[2] = // RS
        result.newTerminalNodeWithRewards<2>({1.0f, -1.0f});
  }

  {
    NodeId Player1P_Player2Move = result.newInternalNode(Player2Move);
    result.children(Player1Move)[1] = Player1P_Player2Move;
    result.children(Player1P_Player2Move)[0] = // PR
        result.newTerminalNodeWithRewards<2>({1.0f, -1.0f});
    result.children(Player1P_Player2Move)[1] = // PP
        result.newTerminalNodeWithRewards<2>({0.0f, 0.0f});
    result.children(Player1P_Player2Move)[2] = // PS
        result.newTerminalNodeWithRewards<2>({-1.0f, 1.0f});
  }

  {
    NodeId Player1S_Player2Move = result.newInternalNode(Player2Move);
    result.children(Player1Move)[2] = Player1S_Player2Move;
    result.children(Player1S_Player2Move)[0] = // SR
        result.newTerminalNodeWithRewards<2>({-1.0f, 1.0f});
    result.children(Player1S_Player2Move)[1] = // SP
        result.newTerminalNodeWithRewards<2>({1.0f, -1.0f});
    result.children(Player1S_Player2Move)[2] = // SS
        result.newTerminalNodeWithRewards<2>({0.0f, 0.0f});
  }

  return result;
}

} // namespace games::samples
