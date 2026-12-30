# Poker Playground

Poker Playground is a collaborative C++ prototype for studying imperfect-information games. It turns a heads-up Hold'em spot into a two-player, zero-sum game tree and uses counterfactual regret minimization with regret matching+ to compute a weighted average strategy. The river demo runs the poker model and solver together.

## Quick start

From the repository root, use CMake 3.20 or newer and a C++23 compiler. The commands below use a single-configuration generator and were verified with GCC 15.2 on Linux. The hand evaluator is bundled, so this build requires no downloads.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build --target SolveRiver --parallel
./build/SolveRiver
```

The demo uses a fixed river board, two equally weighted private hands per player, a 10-chip pot, a single half-pot bet size, and no raises. It prints the 37-node tree size, eight information sets, and average action probabilities for each information set. Each strategy row identifies the public decision and its actions. Two private hands can have separate rows for the same public decision. OOP is the player out of position, who acts first on the river. IP is the player in position, who acts second.

```text
#0 OOP opens | check 0.665623 | bet 0.334377
#3 IP facing bet | fold 0.333428 | call 0.666572
```

The seed is 42, with checkpoints through 100,000 iterations. One GCC 15.2 run reported the following values.

| Iterations | Best-response gap |
| ---: | ---: |
| 1 | 6.167875 |
| 10 | 2.926693 |
| 100 | 0.122910 |
| 1,000 | 0.124233 |
| 10,000 | 0.025341 |
| 100,000 | 0.006172 |

The gap is the sum of the two players' best-response values against the other player's average strategy, in the game's payoff units. The target is zero for this zero-sum model. Individual checkpoints can move up or down. The demo also checks the final gap and the validity of each action distribution. Exact values and information-set IDs can vary across standard library implementations because the solver uses standard distributions and the poker tree uses hash containers.

## Architecture

| Area | Responsibility |
| --- | --- |
| [Poker model](poker/PokerGame.cpp) | Expands weighted private ranges into compatible deals, builds decisions and public-card chance nodes, groups decision nodes by private hand and visible history, and evaluates showdowns with the bundled SKPokerEval. |
| [Betting state](poker/GameState.cpp) | Computes legal actions for configured bet sizes, updates stacks and the pot, and advances postflop streets. |
| [Game representation](games/ExtensiveGame.hpp) | Stores decision, chance, and terminal nodes, plus information sets, in indexed vectors. |
| [Solver](games/CFR.cpp) | Traverses the tree, accumulates counterfactual regrets, applies regret matching+, and tracks an iteration-weighted average strategy. |
| [Analysis](games/ExploitabilityAnalysis.cpp) | Computes best responses for each player against the opposing fixed strategy, using chance and opponent reach probabilities. |
| [River demo](samples/SolveRiver.cpp) | Defines a fixed river spot and reports convergence checkpoints and strategy probabilities. |

The other solver samples use the same game representation for rock-paper-scissors and a small clairvoyance game.

## Checks

Run the existing checks and the river demo through CTest. Debug keeps the assertions in the game-state and range checks enabled.

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug --parallel
ctest --test-dir build/debug --output-on-failure
```

## Scope and limitations

This is an educational, heads-up postflop prototype. It explicitly materializes the tree, and each CFR iteration traverses it. The demo covers one small river spot with hand-picked ranges and a discrete action set. Broader ranges, more bet sizes, and earlier streets can produce much larger trees. Preflop play, multiway pots, and performance at full Hold'em scale are outside this demo. The printed gap is specific to the modeled tree and its payoff convention.

## Credits and licensing

The [original project](https://github.com/RiscInside/poker-playground) was developed by Vladimir Volgin and Iurii Zamiatin. Vladimir implemented the [poker game model](https://github.com/RiscInside/poker-playground/commit/501ddfa), [range loading](https://github.com/RiscInside/poker-playground/commit/417c6ef), and [hand evaluation integration](https://github.com/RiscInside/poker-playground/commit/20902cb). Iurii implemented the [core CFR solver and exploitability analysis](https://github.com/RiscInside/poker-playground/commit/da0679f).

The upstream revision has no repository-wide license file. The bundled [SKPokerEval](https://github.com/kennethshackleton/SKPokerEval) library by Kenneth Shackleton carries its own [GNU GPL v3 license](extern/SKPokerEval-develop/LICENSE.md).
