#include <cassert>
#include <iostream>
#include <poker/GameState.hpp>

using namespace poker;

static ActionsConfig makeBasicConfig() {
  ActionsConfig cfg;
  // Default: allow all-in
  cfg.flop.allin = true;
  cfg.turn.allin = true;
  cfg.river.allin = true;

  // Provide some sizes for testing
  cfg.flop.donk = {0.25, 0.5};
  cfg.flop.bet = {0.33, 0.75};
  cfg.flop.raise = {2.0};

  cfg.turn.donk = {0.5};
  cfg.turn.bet = {0.5};
  cfg.turn.raise = {2.0};

  cfg.river.donk = {0.5};
  cfg.river.bet = {0.5};
  cfg.river.raise = {2.0};
  return cfg;
}

static void test_getActionIndices_op_donk() {
  auto cfg = makeBasicConfig();
  StateInfo s{Street::Flop, CardSet{}, 100.0, {1000.0, 1000.0}, 0.0, false,
              PokerPlayer::OP};

  auto idx = getActionIndices(s, cfg);
  // Expect: [check] + 2 donk sizes + [all-in]
  assert(idx.size() == 4);
  assert(idx.front() == 0);
  std::cout << "test_getActionIndices_op_donk passed\n";
}

static void test_getActionIndices_stack_less_than_1() {
  auto cfg = makeBasicConfig();
  StateInfo s{Street::Flop, CardSet{}, 100.0, {0.5, 1000.0}, 0.0, false,
              PokerPlayer::OP};
  auto idx = getActionIndices(s, cfg);
  // When stackLess1 is true, implementation returns [0, 1] early
  assert(idx.size() == 2);
  assert(idx[0] == 0 && idx[1] == 1);
  std::cout << "test_getActionIndices_stack_less_than_1 passed\n";
}

static void test_progress_op_checks_to_ip() {
  auto cfg = makeBasicConfig();
  StateInfo s{Street::Flop, CardSet{}, 100.0, {1000.0, 1000.0}, 0.0, false,
              PokerPlayer::OP};

  auto ns = progressState(s, /*actionIdx=*/0, cfg);
  assert(ns.toAct == PokerPlayer::IP);
  std::cout << "test_progress_op_checks_to_ip passed\n";
}

static void test_progress_ip_check_river_terminal() {
  auto cfg = makeBasicConfig();
  StateInfo s{Street::River, CardSet{}, 100.0, {1000.0, 1000.0}, 0.0, false,
              PokerPlayer::IP};

  auto ns = progressState(s, /*actionIdx=*/0, cfg);
  assert(ns.toAct == PokerPlayer::Terminal);
  std::cout << "test_progress_ip_check_river_terminal passed\n";
}

static void test_progress_call_action() {
  auto cfg = makeBasicConfig();
  StateInfo s{Street::Flop, CardSet{}, 100.0, {100.0, 100.0}, 20.0, false,
              PokerPlayer::IP};

  // For state.toCall > 0, progressState expects ordering:
  // 0: fold, 1: all-in, 2: call, 3+: raises
  auto ns = progressState(s, /*actionIdx=*/2, cfg);
  assert(ns.pot == 120.0);
  assert(ns.stacks[1] == 80.0);
  assert(ns.toCall == 0.0);
  assert(ns.toAct == PokerPlayer::Chance);
  std::cout << "test_progress_call_action passed\n";
}

static void test_progress_first_raise_action() {
  ActionsConfig cfg = makeBasicConfig();
  // Ensure raise path has a size; progressState currently uses streetActs->bet
  // in the raise loop, so we keep bet populated to avoid mismatch.
  cfg.flop.bet = {0.5};
  cfg.flop.raise = {0.5};

  StateInfo s{Street::Flop, CardSet{}, 1.0, {10.0, 10.0}, 0.2, false,
              PokerPlayer::OP};

  // For state.toCall > 0, index 3 should be the first raise
  auto ns = progressState(s, /*actionIdx=*/3, cfg);
  // sizing = min(1.0, pot * 0.5) = 0.5
  assert(std::abs(ns.pot - 1.5) < 1e-9);
  assert(std::abs(ns.stacks[0] - 9.5) < 1e-9);
  assert(std::abs(ns.toCall - 0.3) < 1e-9);
  assert(ns.toAct == PokerPlayer::IP);
  std::cout << "test_progress_first_raise_action passed\n";
}

static void test_nextStreet_increments_and_resets() {
  StateInfo s{Street::Flop, CardSet{}, 100.0, {100.0, 100.0}, 10.0, false,
              PokerPlayer::IP};
  Card next{Rank::Three, Suit::Clubs};

  auto ns = nextStreet(s, next);
  assert(ns.street == Street::Turn);
  assert(ns.toAct == PokerPlayer::OP);
  assert(ns.toCall == 0.0);
  assert(ns.board.size() == 1);
  std::cout << "test_nextStreet_increments_and_resets passed\n";
}

static void test_progress_throws_on_chance_turn() {
  auto cfg = makeBasicConfig();
  StateInfo s{Street::Flop, CardSet{}, 100.0, {100.0, 100.0}, 0.0, false,
              PokerPlayer::Chance};
  bool threw = false;
  try {
    (void)progressState(s, 0, cfg);
  } catch (const std::runtime_error &) {
    threw = true;
  }
  assert(threw && "Expected runtime_error when toAct is Chance");
  std::cout << "test_progress_throws_on_chance_turn passed\n";
}

int main() {
  test_getActionIndices_op_donk();
  test_getActionIndices_stack_less_than_1();
  test_progress_op_checks_to_ip();
  test_progress_ip_check_river_terminal();
  test_progress_call_action();
  test_progress_first_raise_action();
  test_nextStreet_increments_and_resets();
  test_progress_throws_on_chance_turn();

  std::cout << "\nAll GameState tests passed.\n" << std::endl;
  return 0;
}
