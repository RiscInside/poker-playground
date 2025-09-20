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
  result.setAlternatives(AceQueenChoice, {{IvanHasA, 0.5}, {IvanHasQ, 0.5}});

  { // Opal chooses to bet (dumb Opal)
    NodeId IvanHasA_OpalBets =
        result.putAsNthChild(IvanHasA, 0, result.newInternalNode(Ivan, 2));
    NodeId IvanHasQ_OpalBets =
        result.putAsNthChild(IvanHasQ, 0, result.newInternalNode(Ivan, 2));

    { // Ivan folds after Opal bets
      NodeId OpalBets_IvanFolds = result.newTerminalNode({2.0, 0.0});

      result.children(IvanHasA_OpalBets)[0] = OpalBets_IvanFolds;
      result.children(IvanHasQ_OpalBets)[0] = OpalBets_IvanFolds;
    }

    { // Ivan calls the bet
      result.putAsNthChild(IvanHasA_OpalBets, 1,
                           result.newTerminalNode({-betSize, 2.0f + betSize}));
      result.putAsNthChild(IvanHasQ_OpalBets, 1,
                           result.newTerminalNode({-betSize, 2.0f + betSize}));
    }
  }

  { // Opal chooses to check (slightly less dumb Opal)
    NodeId IvanHasA_OpalChecks =
        result.putAsNthChild(IvanHasA, 1, result.newInternalNode(Ivan, 2));
    NodeId IvanHasQ_OpalChecks =
        result.putAsNthChild(IvanHasQ, 1, result.newInternalNode(Ivan, 2));

    { // Ivan checks
      result.putAsNthChild(IvanHasA_OpalChecks, 0,
                           result.newTerminalNode({0.0, 2.0}));
      result.putAsNthChild(IvanHasQ_OpalChecks, 0,
                           result.newTerminalNode({2.0, 0.0}));
    }

    { // Ivan bets
      InformationSetId OpalChecks_IvanBets =
          result.newInformationSetFor(Opal, 2);
      NodeId IvanHasA_OpalChecks_IvanBets = result.putAsNthChild(
          IvanHasA_OpalChecks, 1, result.newInternalNode(OpalChecks_IvanBets));
      NodeId IvanHasQ_OpalChecks_IvanBets = result.putAsNthChild(
          IvanHasQ_OpalChecks, 1, result.newInternalNode(OpalChecks_IvanBets));

      { // Opal folds
        NodeId OpalChecks_IvanBets_OpalFolds =
            result.newTerminalNode({0.0, 2.0});
        result.children(IvanHasA_OpalChecks_IvanBets)[0] =
            OpalChecks_IvanBets_OpalFolds;
        result.children(IvanHasQ_OpalChecks_IvanBets)[0] =
            OpalChecks_IvanBets_OpalFolds;
      }

      { // Opal calls
        result.putAsNthChild(
            IvanHasA_OpalChecks_IvanBets, 1,
            result.newTerminalNode({-betSize, 2.0f + betSize}));
        result.putAsNthChild(
            IvanHasQ_OpalChecks_IvanBets, 1,
            result.newTerminalNode({-betSize, 2.0f + betSize}));
      }
    }
  }

  return result;
}

} // namespace games::samples
