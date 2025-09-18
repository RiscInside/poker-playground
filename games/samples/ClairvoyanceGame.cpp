#include <games/samples/ClairvoyanceGame.hpp>

namespace games::samples {

ExtensiveGame clairvoyanceGame(float betSize) {
  ExtensiveGame result(2); // two players

  auto Opal = static_cast<PlayerId>(0);
  auto Ivan = static_cast<PlayerId>(1);

  NodeId AceQueenChoice =
      result.newChanceNode(2); // Root node, choice between A or Q

  InformationSetId GameStart = result.newInformationSetFor(Opal, 2);
  NodeId IvanHasA = result.newInternalNode(GameStart);
  NodeId IvanHasQ = result.newInternalNode(GameStart);
  result.alternatives(AceQueenChoice)[0] = {IvanHasA, 0.5};
  result.alternatives(AceQueenChoice)[1] = {IvanHasQ, 0.5};

  { // Opal chooses to bet (dumb Opal)
    NodeId IvanHasA_OpalBets = result.newInternalNode(Ivan, 2);
    NodeId IvanHasQ_OpalBets = result.newInternalNode(Ivan, 2);

    result.children(IvanHasA)[0] = IvanHasA_OpalBets;
    result.children(IvanHasQ)[0] = IvanHasQ_OpalBets;

    { // Ivan folds after Opal bets
      NodeId OpalBets_IvanFolds =
          result.newTerminalNodeWithRewards<2>({2.0, 0.0});

      result.children(IvanHasA_OpalBets)[0] = OpalBets_IvanFolds;
      result.children(IvanHasQ_OpalBets)[0] = OpalBets_IvanFolds;
    }

    { // Ivan calls the bet
      NodeId IvanHasA_OpalBets_IvanCalls =
          result.newTerminalNodeWithRewards<2>({-betSize, 2.0f + betSize});
      NodeId IvanHasQ_OpalBets_IvanCalls =
          result.newTerminalNodeWithRewards<2>({2.0f + betSize, -betSize});

      result.children(IvanHasA_OpalBets)[1] = IvanHasA_OpalBets_IvanCalls;
      result.children(IvanHasQ_OpalBets)[1] = IvanHasQ_OpalBets_IvanCalls;
    }
  }

  { // Opal chooses to check (slightly less dumb Opal)
    NodeId IvanHasA_OpalChecks = result.newInternalNode(Ivan, 2);
    NodeId IvanHasQ_OpalChecks = result.newInternalNode(Ivan, 2);

    result.children(IvanHasA)[1] = IvanHasA_OpalChecks;
    result.children(IvanHasQ)[1] = IvanHasQ_OpalChecks;

    { // Ivan checks
      NodeId IvanHasA_OpalChecks_IvanChecks =
          result.newTerminalNodeWithRewards<2>({0.0, 2.0});
      NodeId IvanHasQ_OpalChecks_IvanChecks =
          result.newTerminalNodeWithRewards<2>({2.0, 0.0});

      result.children(IvanHasA_OpalChecks)[0] = IvanHasA_OpalChecks_IvanChecks;
      result.children(IvanHasQ_OpalChecks)[0] = IvanHasQ_OpalChecks_IvanChecks;
    }

    { // Ivan bets
      InformationSetId OpalChecks_IvanBets =
          result.newInformationSetFor(Opal, 2);
      NodeId IvanHasA_OpalChecks_IvanBets =
          result.newInternalNode(OpalChecks_IvanBets);
      NodeId IvanHasQ_OpalChecks_IvanBets =
          result.newInternalNode(OpalChecks_IvanBets);

      result.children(IvanHasA_OpalChecks)[1] = IvanHasA_OpalChecks_IvanBets;
      result.children(IvanHasQ_OpalChecks)[1] = IvanHasQ_OpalChecks_IvanBets;

      { // Opal folds
        NodeId OpalChecks_IvanBets_OpalFolds =
            result.newTerminalNodeWithRewards<2>({0.0, 2.0});
        result.children(IvanHasA_OpalChecks_IvanBets)[0] =
            OpalChecks_IvanBets_OpalFolds;
        result.children(IvanHasQ_OpalChecks_IvanBets)[0] =
            OpalChecks_IvanBets_OpalFolds;
      }

      { // Opal calls
        NodeId IvanHasA_OpalChecks_IvanBets_OpalCalls =
            result.newTerminalNodeWithRewards<2>({-betSize, 2.0f + betSize});
        NodeId IvanHasQ_OpalChecks_IvanBets_OpalCalls =
            result.newTerminalNodeWithRewards<2>({2.0f + betSize, -betSize});

        result.children(IvanHasA_OpalChecks_IvanBets)[1] =
            IvanHasA_OpalChecks_IvanBets_OpalCalls;
        result.children(IvanHasQ_OpalChecks_IvanBets)[1] =
            IvanHasQ_OpalChecks_IvanBets_OpalCalls;
      }
    }
  }

  return result;
}

} // namespace games::samples
